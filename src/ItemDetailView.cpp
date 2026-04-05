#include "ItemDetailView.h"
#include "Theme.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>

ItemDetailView::ItemDetailView(CoverCache *cache, QWidget *parent)
    : QWidget(parent), m_cache(cache) { setupUi(); }

void ItemDetailView::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 8, 12, 4);
    mainLayout->setSpacing(4);

    auto *topLayout = new QHBoxLayout;
    topLayout->setSpacing(12);

    m_coverLabel = new QLabel(this);
    m_coverLabel->setFixedSize(120, 120);
    m_coverLabel->setAlignment(Qt::AlignCenter);
    topLayout->addWidget(m_coverLabel);

    auto *infoLayout = new QVBoxLayout;
    infoLayout->setSpacing(4);

    m_titleLabel = new QLabel(this);
    m_titleLabel->setStyleSheet(QString("font-size: %1px; font-weight: bold; color: %2;")
        .arg(Theme::FontLarge).arg(Theme::TextPrimary));
    m_titleLabel->setWordWrap(true);

    m_authorLabel = new QLabel(this);
    m_authorLabel->setStyleSheet(QString("font-size: %1px; color: %2;")
        .arg(Theme::FontMedium).arg(Theme::TextSecondary));

    m_metaLabel = new QLabel(this);
    m_metaLabel->setStyleSheet(QString("font-size: %1px; color: %2;")
        .arg(Theme::FontMedium).arg(Theme::TextSecondary));

    m_playBtn = new QPushButton("Play", this);
    m_playBtn->setProperty("accent", true);
    m_playBtn->setFixedHeight(32);
    m_playBtn->setStyleSheet(
        QString("background-color: %1; color: %2; border: none; border-radius: 4px; font-weight: bold; font-size: 13px; padding: 0 20px;")
            .arg(Theme::Accent, Theme::Base));
    connect(m_playBtn, &QPushButton::clicked, this, [this]() {
        emit playRequested(m_itemId, QString());
    });

    infoLayout->addWidget(m_titleLabel);
    infoLayout->addWidget(m_authorLabel);
    infoLayout->addWidget(m_metaLabel);
    infoLayout->addWidget(m_playBtn);
    infoLayout->addStretch();
    topLayout->addLayout(infoLayout, 1);
    mainLayout->addLayout(topLayout);

    m_listWidget = new QTreeWidget(this);
    m_listWidget->setRootIsDecorated(false);
    m_listWidget->setAlternatingRowColors(false);
    m_listWidget->setSortingEnabled(true);
    m_listWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listWidget->setStyleSheet(
        QString("QTreeWidget { background: %1; border: none; font-size: 11px; }"
                "QTreeWidget::item { padding: 3px 0; color: %2; }"
                "QTreeWidget::item:hover { background: %3; }"
                "QTreeWidget::item:selected { background: %3; border-left: 2px solid %4; }"
                "QHeaderView::section { background: %5; color: %2; border: none; "
                "padding: 4px 8px; font-size: 10px; font-weight: bold; }")
            .arg(Theme::Base, Theme::TextPrimary, Theme::SurfaceHover,
                 Theme::Accent, Theme::Surface));
    mainLayout->addWidget(m_listWidget, 1);
}

void ItemDetailView::showItem(const ItemDetail &detail, const QVector<MediaProgress> &progress)
{
    m_itemId = detail.id;
    m_mediaType = detail.mediaType;

    QPixmap cover = m_cache->getCover(detail.id);
    if (cover.isNull()) cover = CoverCache::placeholder(detail.title, 120);
    m_coverLabel->setPixmap(cover.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    m_titleLabel->setText(detail.title);
    m_authorLabel->setText(detail.author);

    double resumeTime = 0;
    for (const auto &p : progress) {
        if (p.libraryItemId == detail.id) { resumeTime = p.currentTime; break; }
    }

    if (detail.mediaType == "podcast") {
        m_metaLabel->setText(QString("Episodes: %1").arg(detail.episodes.size()));
        m_playBtn->hide();
        populateEpisodes(detail);
    } else {
        m_metaLabel->setText(QString("Duration: %1  |  Chapters: %2")
            .arg(formatDuration(detail.duration)).arg(detail.chapters.size()));
        m_playBtn->setText(resumeTime > 0 ? QString("Play from %1").arg(formatDuration(resumeTime)) : "Play");
        m_playBtn->show();
        populateChapters(detail);
    }
}

void ItemDetailView::populateChapters(const ItemDetail &detail)
{
    m_listWidget->clear();
    disconnect(m_listWidget, &QTreeWidget::itemClicked, nullptr, nullptr);
    disconnect(m_listWidget, &QTreeWidget::itemDoubleClicked, nullptr, nullptr);

    m_listWidget->setHeaderLabels({"#", "Title", "Start"});
    m_listWidget->header()->setStretchLastSection(false);
    m_listWidget->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_listWidget->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_listWidget->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);

    for (int i = 0; i < detail.chapters.size(); ++i) {
        const auto &ch = detail.chapters[i];
        auto *item = new QTreeWidgetItem(m_listWidget);
        item->setText(0, QString("%1").arg(i + 1, 3, 10, QChar('0')));
        item->setText(1, ch.title);
        item->setText(2, formatDuration(ch.start));
        item->setData(0, Qt::UserRole, ch.start);
        item->setTextAlignment(0, Qt::AlignRight | Qt::AlignVCenter);
        item->setTextAlignment(2, Qt::AlignRight | Qt::AlignVCenter);
    }

    // Single click: seek if already playing
    connect(m_listWidget, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item) {
        emit chapterSeekRequested(item->data(0, Qt::UserRole).toDouble());
    });

    // Double click: start playback from this chapter position
    connect(m_listWidget, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *item) {
        emit playFromPositionRequested(m_itemId, item->data(0, Qt::UserRole).toDouble());
    });
}

void ItemDetailView::populateEpisodes(const ItemDetail &detail)
{
    m_listWidget->clear();
    disconnect(m_listWidget, &QTreeWidget::itemClicked, nullptr, nullptr);

    m_listWidget->setHeaderLabels({"#", "Title", "Duration"});
    m_listWidget->header()->setStretchLastSection(false);
    m_listWidget->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_listWidget->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_listWidget->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);

    QVector<PodcastEpisode> sorted = detail.episodes;
    std::sort(sorted.begin(), sorted.end(),
              [](const PodcastEpisode &a, const PodcastEpisode &b) {
                  int sa = a.season.toInt(), sb = b.season.toInt();
                  if (sa != sb) return sa > sb;
                  return a.episode.toInt() > b.episode.toInt();
              });

    for (const auto &ep : sorted) {
        QString badge = formatEpisodeBadge(ep);
        auto *item = new QTreeWidgetItem(m_listWidget);
        item->setText(0, badge.isEmpty() ? "-" : badge);
        item->setText(1, ep.title);
        item->setText(2, formatDuration(ep.duration));
        item->setData(0, Qt::UserRole, ep.id);
        item->setTextAlignment(0, Qt::AlignRight | Qt::AlignVCenter);
        item->setTextAlignment(2, Qt::AlignRight | Qt::AlignVCenter);
    }

    connect(m_listWidget, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item) {
        emit playRequested(m_itemId, item->data(0, Qt::UserRole).toString());
    });
}

void ItemDetailView::filterList(const QString &query)
{
    QString q = query.trimmed().toLower();
    for (int i = 0; i < m_listWidget->topLevelItemCount(); ++i) {
        auto *item = m_listWidget->topLevelItem(i);
        if (q.isEmpty()) {
            item->setHidden(false);
        } else {
            // Match against badge column (#) and title column
            bool match = item->text(0).toLower().contains(q)
                      || item->text(1).toLower().contains(q);
            item->setHidden(!match);
        }
    }
}

QString ItemDetailView::formatEpisodeBadge(const PodcastEpisode &ep) const
{
    QString badge;
    if (!ep.season.isEmpty() && ep.season != "0")
        badge += QString("S%1").arg(ep.season.toInt(), 2, 10, QChar('0'));
    if (!ep.episode.isEmpty() && ep.episode != "0") {
        if (!badge.isEmpty()) badge += " ";
        badge += QString("E%1").arg(ep.episode.toInt(), 2, 10, QChar('0'));
    }
    return badge;
}

void ItemDetailView::clear()
{
    m_itemId.clear();
    m_coverLabel->clear();
    m_titleLabel->clear();
    m_authorLabel->clear();
    m_metaLabel->clear();
    m_listWidget->clear();
}

QString ItemDetailView::formatDuration(double seconds) const
{
    int total = static_cast<int>(seconds);
    int h = total / 3600, m = (total % 3600) / 60, s = total % 60;
    if (h > 0) return QString("%1h %2m").arg(h).arg(m);
    return QString("%1:%2").arg(m).arg(s, 2, 10, QChar('0'));
}
