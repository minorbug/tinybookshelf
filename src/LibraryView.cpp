#include "LibraryView.h"
#include "Theme.h"
#include <QPainter>
#include <QScrollBar>

LibraryItemDelegate::LibraryItemDelegate(CoverCache *cache, QObject *parent)
    : QStyledItemDelegate(parent), m_cache(cache) {}

QSize LibraryItemDelegate::sizeHint(const QStyleOptionViewItem &option,
                                     const QModelIndex &index) const
{
    Q_UNUSED(option) Q_UNUSED(index)
    return QSize(190, 130);
}

void LibraryItemDelegate::paint(QPainter *painter,
                                 const QStyleOptionViewItem &option,
                                 const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    QRect rect = option.rect;

    if (option.state & QStyle::State_Selected) {
        painter->fillRect(rect, QColor(Theme::SurfaceHover));
        painter->fillRect(QRect(rect.left(), rect.top(), 2, rect.height()),
                          QColor(Theme::Accent));
    } else if (option.state & QStyle::State_MouseOver) {
        painter->fillRect(rect, QColor(Theme::SurfaceHover));
    }

    int coverSize = 80;
    int coverX = rect.left() + (rect.width() - coverSize) / 2;
    int coverY = rect.top() + 4;

    QString itemId = index.data(LibraryModel::ItemIdRole).toString();
    QPixmap cover = m_cache->getCover(itemId);
    if (cover.isNull()) {
        QString title = index.data(LibraryModel::TitleRole).toString();
        cover = CoverCache::placeholder(title, coverSize);
    }

    QRect coverRect(coverX, coverY, coverSize, coverSize);
    painter->drawPixmap(coverRect,
                        cover.scaled(coverSize, coverSize,
                                     Qt::KeepAspectRatio,
                                     Qt::SmoothTransformation));

    bool hasProgress = index.data(LibraryModel::HasProgressRole).toBool();
    if (hasProgress) {
        double pct = index.data(LibraryModel::ProgressPercentRole).toDouble();
        int barWidth = static_cast<int>(coverSize * pct);
        painter->fillRect(QRect(coverX, coverY + coverSize - 2, barWidth, 2),
                          QColor(Theme::Accent));
    }

    QString mediaType = index.data(LibraryModel::MediaTypeRole).toString();
    if (mediaType == "podcast") {
        QFont badgeFont = painter->font();
        badgeFont.setPixelSize(8);
        badgeFont.setBold(true);
        painter->setFont(badgeFont);
        QRect badgeRect(coverX + coverSize - 26, coverY + 2, 24, 12);
        painter->fillRect(badgeRect, QColor(Theme::Accent));
        painter->setPen(QColor(Theme::Base));
        painter->drawText(badgeRect, Qt::AlignCenter, "POD");
    }

    QFont titleFont = painter->font();
    titleFont.setPixelSize(Theme::FontNormal);
    titleFont.setBold(true);
    painter->setFont(titleFont);
    painter->setPen(QColor(Theme::TextPrimary));
    QRect titleRect(rect.left() + 4, coverY + coverSize + 4, rect.width() - 8, 16);
    QString title = index.data(LibraryModel::TitleRole).toString();
    painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter,
                      painter->fontMetrics().elidedText(title, Qt::ElideRight, titleRect.width()));

    QFont authorFont = painter->font();
    authorFont.setPixelSize(Theme::FontSmall);
    authorFont.setBold(false);
    painter->setFont(authorFont);
    painter->setPen(QColor(Theme::TextSecondary));
    QRect authorRect(rect.left() + 4, titleRect.bottom() + 1, rect.width() - 8, 14);
    QString author = index.data(LibraryModel::AuthorRole).toString();
    painter->drawText(authorRect, Qt::AlignLeft | Qt::AlignVCenter,
                      painter->fontMetrics().elidedText(author, Qt::ElideRight, authorRect.width()));

    painter->restore();
}

LibraryView::LibraryView(CoverCache *cache, QWidget *parent)
    : QListView(parent)
{
    setItemDelegate(new LibraryItemDelegate(cache, this));
    setViewMode(QListView::IconMode);
    setResizeMode(QListView::Adjust);
    setGridSize(QSize(190, 130));
    setSpacing(8);
    setUniformItemSizes(true);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setMovement(QListView::Static);
    setWrapping(true);
    setFlow(QListView::LeftToRight);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    connect(this, &QListView::clicked, this, [this](const QModelIndex &idx) {
        QString itemId = idx.data(LibraryModel::ItemIdRole).toString();
        if (!itemId.isEmpty()) emit itemActivated(itemId);
    });
}

void LibraryView::scrollContentsBy(int dx, int dy)
{
    QListView::scrollContentsBy(dx, dy);
    checkScrollPosition();
}

void LibraryView::checkScrollPosition()
{
    QScrollBar *sb = verticalScrollBar();
    if (sb && sb->value() > sb->maximum() - 200)
        emit nearBottom();
}
