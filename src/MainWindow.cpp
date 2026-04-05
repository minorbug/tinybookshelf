#include "MainWindow.h"
#include "BookmarkDialog.h"
#include "Theme.h"
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QCloseEvent>
#include <QTimer>
#include <QIcon>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QListView>

class ComboItemDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override
    {
        Q_UNUSED(option) Q_UNUSED(index)
        return QSize(200, 48);
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        painter->save();

        // Background
        if (option.state & QStyle::State_MouseOver)
            painter->fillRect(option.rect, QColor(Theme::SurfaceHover));
        else
            painter->fillRect(option.rect, QColor(Theme::Surface));

        // Icon
        QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
        if (!icon.isNull()) {
            QRect iconRect(option.rect.left() + 12, option.rect.top() + 12, 24, 24);
            icon.paint(painter, iconRect);
        }

        // Text
        painter->setPen(QColor(Theme::TextPrimary));
        QFont font = painter->font();
        font.setPixelSize(16);
        painter->setFont(font);
        QRect textRect(option.rect.left() + 44, option.rect.top(),
                       option.rect.width() - 56, option.rect.height());
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                          index.data(Qt::DisplayRole).toString());

        painter->restore();
    }
};

MainWindow::MainWindow(ApiClient *api, QWidget *parent)
    : QMainWindow(parent)
    , m_api(api)
    , m_engine(new AudioEngine(this, api))
    , m_sync(new ProgressSync(this, api, m_engine))
    , m_model(new LibraryModel(this))
    , m_bookmarks(new BookmarkManager(BookmarkManager::defaultPath()))
    , m_coverCache(new CoverCache(CoverCache::defaultCacheDir()))
{
    setWindowTitle("tinybookshelf");
    resize(1024, 600);

    setupToolbar();
    setupCentralWidget();

    connect(m_api, &ApiClient::loginComplete, this, &MainWindow::onLoginComplete);
    connect(m_api, &ApiClient::librariesReady, this, &MainWindow::onLibrariesReady);
    connect(m_api, &ApiClient::libraryItemsReady, this, &MainWindow::onLibraryItemsReady);
    connect(m_api, &ApiClient::itemDetailReady, this, &MainWindow::onItemDetailReady);
    connect(m_api, &ApiClient::playbackSessionReady, this, &MainWindow::onPlaybackSessionReady);
    connect(m_api, &ApiClient::coverReady, this, &MainWindow::onCoverReady);
    connect(m_api, &ApiClient::networkError, this, &MainWindow::onNetworkError);

    connect(m_engine, &AudioEngine::playbackFinished, this, [this]() {
        m_sync->closeCurrentSession();
        m_playerBar->hide();
    });

    m_api->login();
}

void MainWindow::setupToolbar()
{
    m_toolbar = new QToolBar(this);
    m_toolbar->setMovable(false);
    m_toolbar->setFloatable(false);
    addToolBar(Qt::TopToolBarArea, m_toolbar);

    m_backBtn = new QPushButton("< Back", this);
    m_backBtn->setMinimumSize(70, 26);
    m_backBtn->setStyleSheet(
        QString("QPushButton { color: %1; background: %2; border: 1px solid %3; "
                "border-radius: 4px; padding: 4px 12px; font-size: 12px; }"
                "QPushButton:hover { background: %3; }")
            .arg(Theme::Accent, Theme::Surface, Theme::SurfaceHover));
    connect(m_backBtn, &QPushButton::clicked, this, &MainWindow::navigateBack);
    m_backAction = m_toolbar->addWidget(m_backBtn);
    m_backAction->setVisible(false);

    m_libraryCombo = new QComboBox(this);
    m_libraryCombo->setMinimumWidth(200);
    m_libraryCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_libraryCombo->setIconSize(QSize(24, 24));
    m_libraryCombo->setItemDelegate(new ComboItemDelegate(m_libraryCombo));
    connect(m_libraryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onLibraryChanged);
    m_toolbar->addWidget(m_libraryCombo);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setStyleSheet(QString("color: %1; font-size: 10px; padding: 0 8px;").arg(Theme::TextSecondary));
    m_toolbar->addWidget(m_statusLabel);

    auto *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolbar->addWidget(spacer);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("Search library...");
    m_searchEdit->setMinimumWidth(200);
    m_searchEdit->setMaximumWidth(300);
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setStyleSheet(
        QString("QLineEdit { background-color: %1; color: %2; border: 1px solid %3; "
                "border-radius: 4px; padding: 4px 8px; font-size: 12px; }"
                "QLineEdit:focus { border: 1px solid %4; }")
            .arg(Theme::Surface, Theme::TextPrimary, Theme::TextSecondary, Theme::Accent));
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);
    m_toolbar->addWidget(m_searchEdit);

    m_searchBtn = new QToolButton(this);
    m_searchBtn->setIcon(QIcon(":/icons/close"));
    m_searchBtn->setVisible(false);
    connect(m_searchBtn, &QToolButton::clicked, this, &MainWindow::onSearchCleared);
    m_toolbar->addWidget(m_searchBtn);
}

void MainWindow::setupCentralWidget()
{
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_stack = new QStackedWidget(this);

    m_libraryView = new LibraryView(m_coverCache, this);
    m_libraryView->setModel(m_model);
    connect(m_libraryView, &LibraryView::itemActivated, this, &MainWindow::onItemActivated);
    connect(m_libraryView, &LibraryView::nearBottom, this, [this]() {
        if (!m_searchActive) { m_currentPage++; loadLibraryItems(); }
    });

    m_detailView = new ItemDetailView(m_coverCache, this);
    connect(m_detailView, &ItemDetailView::playRequested, this, &MainWindow::onPlayRequested);
    connect(m_detailView, &ItemDetailView::chapterSeekRequested, this, [this](double pos) {
        if (!m_engine->sessionId().isEmpty()) m_engine->seekAbsolute(pos);
    });
    connect(m_detailView, &ItemDetailView::playFromPositionRequested,
            this, [this](const QString &itemId, double position) {
        // Start playback, then seek once session is ready
        m_pendingSeekPosition = position;
        onPlayRequested(itemId, QString());
    });

    m_stack->addWidget(m_libraryView);
    m_stack->addWidget(m_detailView);

    layout->addWidget(m_stack, 1);

    m_playerBar = new PlayerBar(m_engine, this);
    m_playerBar->setVisible(false);
    layout->addWidget(m_playerBar);

    setCentralWidget(central);
}

void MainWindow::onLoginComplete(bool success, const QString &error)
{
    if (success) {
        m_statusLabel->setText("Connected");
        m_model->setProgress(m_api->mediaProgress());
        m_api->fetchLibraries();
    } else {
        m_statusLabel->setText("Login failed: " + error);
        m_statusLabel->setStyleSheet(QString("color: %1; font-size: 10px; padding: 0 8px;").arg(Theme::Error));
    }
}

void MainWindow::onLibrariesReady(const QVector<LibraryInfo> &libraries, const QString &defaultId)
{
    m_libraries = libraries;
    m_libraryCombo->blockSignals(true);
    m_libraryCombo->clear();
    int defaultIdx = 0;
    for (int i = 0; i < libraries.size(); ++i) {
        QIcon libIcon(libraries[i].mediaType == "podcast"
                      ? ":/icons/microphone" : ":/icons/book");
        m_libraryCombo->addItem(libIcon, libraries[i].name, libraries[i].id);
        if (libraries[i].id == defaultId) defaultIdx = i;
    }
    m_libraryCombo->setCurrentIndex(defaultIdx);
    m_libraryCombo->blockSignals(false);
    onLibraryChanged(defaultIdx);
}

void MainWindow::onLibraryChanged(int index)
{
    if (index < 0 || index >= m_libraries.size()) return;
    m_currentPage = 0;
    m_model->clear();
    m_stack->setCurrentIndex(0);
    m_backAction->setVisible(false);
    loadLibraryItems();
}

void MainWindow::loadLibraryItems()
{
    QString libId = m_libraryCombo->currentData().toString();
    if (!libId.isEmpty()) m_api->fetchLibraryItems(libId, m_currentPage);
}

void MainWindow::onLibraryItemsReady(const QVector<LibraryItem> &items, int page)
{
    // Don't overwrite search results with in-flight library responses
    if (m_searchActive) return;

    if (page == 0) m_model->setItems(items);
    else m_model->appendItems(items);
    for (const auto &item : items) {
        if (item.hasCover && !m_coverCache->hasCover(item.id))
            m_api->fetchCover(item.id);
    }
}

void MainWindow::onItemActivated(const QString &itemId)
{
    m_api->fetchItemDetail(itemId);
    m_statusLabel->setText("Loading...");
}

void MainWindow::onItemDetailReady(const ItemDetail &detail)
{
    m_searchEdit->clear();
    m_detailView->showItem(detail, m_api->mediaProgress());
    m_stack->setCurrentIndex(1);
    m_backAction->setVisible(true);
    m_statusLabel->setText("");
    m_searchEdit->setPlaceholderText(
        detail.mediaType == "podcast" ? "Filter episodes..." : "Filter chapters...");
    if (!m_coverCache->hasCover(detail.id)) m_api->fetchCover(detail.id);
}

void MainWindow::onPlayRequested(const QString &itemId, const QString &episodeId)
{
    if (!m_engine->sessionId().isEmpty()) {
        m_sync->closeCurrentSession();
        m_engine->stop();
    }
    m_currentPlayingItemId = itemId;
    m_api->startPlayback(itemId, episodeId);
}

void MainWindow::onPlaybackSessionReady(const PlaybackSession &session)
{
    m_engine->loadSession(session);
    m_playerBar->setVisible(true);
    m_sync->start();

    // If a chapter double-click triggered this, seek to that position
    if (m_pendingSeekPosition >= 0) {
        QTimer::singleShot(500, this, [this]() {
            m_engine->seekAbsolute(m_pendingSeekPosition);
            m_pendingSeekPosition = -1;
        });
    }
}


void MainWindow::onCoverReady(const QString &itemId, const QByteArray &data)
{
    if (!data.isEmpty()) {
        m_coverCache->storeCover(itemId, data);
        m_libraryView->viewport()->update();
    }
}

void MainWindow::onNetworkError(const QString &message)
{
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(QString("color: %1; font-size: 10px; padding: 0 8px;").arg(Theme::Error));
    QTimer::singleShot(30000, this, [this]() {
        m_statusLabel->setText("Retrying...");
        m_api->login();
    });
}

void MainWindow::showSearch()
{
    m_searchActive = true;
    m_searchEdit->setFocus();
}

void MainWindow::hideSearch()
{
    m_searchActive = false;
}

void MainWindow::onSearchTextChanged(const QString &text)
{
    QString query = text.trimmed();
    m_searchActive = !query.isEmpty();
    m_searchBtn->setVisible(m_searchActive);

    if (m_stack->currentIndex() == 1 && m_detailView->isPodcast()) {
        // On podcast detail page: filter episodes
        m_detailView->filterList(query);
    } else {
        // On library grid: filter items by title/author
        m_model->setFilter(query);
    }
}

void MainWindow::onSearchCleared()
{
    m_searchEdit->clear();
    // setFilter("") and filterList("") already called via textChanged
}

void MainWindow::navigateBack()
{
    if (m_stack->currentIndex() == 1) {
        m_searchEdit->clear();
        m_searchEdit->setPlaceholderText("Search library...");
        m_stack->setCurrentIndex(0);
        m_backAction->setVisible(false);
        m_detailView->clear();
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_engine->sessionId().isEmpty()) {
        m_sync->syncNow();
        m_sync->closeCurrentSession();
    }
    event->accept();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    bool ctrl = event->modifiers() & Qt::ControlModifier;
    switch (event->key()) {
    case Qt::Key_Space:
        if (!m_engine->sessionId().isEmpty()) m_engine->togglePlayPause();
        break;
    case Qt::Key_Left:
        if (ctrl) m_engine->prevChapter();
        else if (!m_engine->sessionId().isEmpty()) m_engine->seekRelative(-10);
        break;
    case Qt::Key_Right:
        if (ctrl) m_engine->nextChapter();
        else if (!m_engine->sessionId().isEmpty()) m_engine->seekRelative(30);
        break;
    case Qt::Key_F:
        if (ctrl) showSearch();
        break;
    case Qt::Key_B:
        break;
    case Qt::Key_Escape:
        if (m_searchActive) onSearchCleared();
        else navigateBack();
        break;
    default:
        QMainWindow::keyPressEvent(event);
    }
}
