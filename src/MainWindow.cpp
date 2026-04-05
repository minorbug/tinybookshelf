#include "MainWindow.h"
#include "BookmarkDialog.h"
#include "Theme.h"
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QCloseEvent>
#include <QTimer>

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
    connect(m_api, &ApiClient::searchReady, this, &MainWindow::onSearchReady);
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

    m_backBtn = new QToolButton(this);
    m_backBtn->setText(QString::fromUtf8("\u25C0 Back"));
    m_backBtn->setVisible(false);
    connect(m_backBtn, &QToolButton::clicked, this, &MainWindow::navigateBack);
    m_toolbar->addWidget(m_backBtn);

    m_libraryCombo = new QComboBox(this);
    m_libraryCombo->setMinimumWidth(150);
    connect(m_libraryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onLibraryChanged);
    m_toolbar->addWidget(m_libraryCombo);

    auto *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolbar->addWidget(spacer);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setStyleSheet(QString("color: %1; font-size: 10px; padding: 0 8px;").arg(Theme::TextSecondary));
    m_toolbar->addWidget(m_statusLabel);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("Search...");
    m_searchEdit->setFixedWidth(200);
    m_searchEdit->setVisible(false);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &MainWindow::onSearchTriggered);
    m_toolbar->addWidget(m_searchEdit);

    m_searchBtn = new QToolButton(this);
    m_searchBtn->setText(QString::fromUtf8("\U0001F50D"));
    connect(m_searchBtn, &QToolButton::clicked, this, [this]() {
        if (m_searchActive) onSearchCleared();
        else showSearch();
    });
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

    m_stack->addWidget(m_libraryView);
    m_stack->addWidget(m_detailView);

    layout->addWidget(m_stack, 1);

    m_playerBar = new PlayerBar(m_engine, this);
    m_playerBar->setVisible(false);
    connect(m_playerBar, &PlayerBar::bookmarkRequested, this, &MainWindow::onBookmarkRequested);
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
        m_libraryCombo->addItem(libraries[i].name, libraries[i].id);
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
    m_backBtn->setVisible(false);
    loadLibraryItems();
}

void MainWindow::loadLibraryItems()
{
    QString libId = m_libraryCombo->currentData().toString();
    if (!libId.isEmpty()) m_api->fetchLibraryItems(libId, m_currentPage);
}

void MainWindow::onLibraryItemsReady(const QVector<LibraryItem> &items, int page)
{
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
    m_detailView->showItem(detail, m_api->mediaProgress());
    m_stack->setCurrentIndex(1);
    m_backBtn->setVisible(true);
    m_statusLabel->setText("");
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
}

void MainWindow::onSearchReady(const SearchResults &results)
{
    QVector<LibraryItem> combined;
    combined.append(results.books);
    combined.append(results.podcasts);
    m_model->setItems(combined);
    m_stack->setCurrentIndex(0);
    m_statusLabel->setText(QString("%1 results").arg(combined.size()));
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
    m_searchEdit->setVisible(true);
    m_searchEdit->setFocus();
    m_searchBtn->setText(QString::fromUtf8("\u2715"));
}

void MainWindow::hideSearch()
{
    m_searchActive = false;
    m_searchEdit->setVisible(false);
    m_searchEdit->clear();
    m_searchBtn->setText(QString::fromUtf8("\U0001F50D"));
}

void MainWindow::onSearchTriggered()
{
    QString query = m_searchEdit->text().trimmed();
    if (query.isEmpty()) return;
    QString libId = m_libraryCombo->currentData().toString();
    m_api->search(libId, query);
}

void MainWindow::onSearchCleared()
{
    hideSearch();
    m_currentPage = 0;
    m_model->clear();
    loadLibraryItems();
}

void MainWindow::navigateBack()
{
    if (m_stack->currentIndex() == 1) {
        m_stack->setCurrentIndex(0);
        m_backBtn->setVisible(false);
        m_detailView->clear();
    }
}

void MainWindow::onBookmarkRequested()
{
    if (m_currentPlayingItemId.isEmpty()) return;
    BookmarkDialog dlg(m_bookmarks, m_currentPlayingItemId,
                       m_engine->currentAbsoluteTime(), this);
    connect(&dlg, &BookmarkDialog::seekRequested, m_engine, &AudioEngine::seekAbsolute);
    dlg.exec();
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
        if (ctrl) onBookmarkRequested();
        break;
    case Qt::Key_Escape:
        if (m_searchActive) onSearchCleared();
        else navigateBack();
        break;
    default:
        QMainWindow::keyPressEvent(event);
    }
}
