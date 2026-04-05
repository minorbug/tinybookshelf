#include "LibraryModel.h"

LibraryModel::LibraryModel(QObject *parent) : QAbstractListModel(parent) {}

int LibraryModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) return 0;
    return m_items.size();
}

QVariant LibraryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size()) return {};
    const auto &item = m_items[index.row()];
    switch (role) {
    case Qt::DisplayRole:
    case TitleRole: return item.title;
    case AuthorRole: return item.author;
    case MediaTypeRole: return item.mediaType;
    case ItemIdRole: return item.id;
    case HasCoverRole: return item.hasCover;
    case HasProgressRole: {
        auto it = m_progress.find(item.id);
        return it != m_progress.end() && it->currentTime > 0;
    }
    case ProgressPercentRole: {
        auto it = m_progress.find(item.id);
        if (it != m_progress.end() && it->duration > 0)
            return it->currentTime / it->duration;
        return 0.0;
    }
    }
    return {};
}

QHash<int, QByteArray> LibraryModel::roleNames() const
{
    return {
        {TitleRole, "title"}, {AuthorRole, "author"},
        {MediaTypeRole, "mediaType"}, {ItemIdRole, "itemId"},
        {HasCoverRole, "hasCover"}, {HasProgressRole, "hasProgress"},
        {ProgressPercentRole, "progressPercent"},
    };
}

void LibraryModel::setItems(const QVector<LibraryItem> &items)
{
    m_allItems = items;
    applyFilter();
}

void LibraryModel::appendItems(const QVector<LibraryItem> &items)
{
    if (items.isEmpty()) return;
    m_allItems.append(items);
    applyFilter();
}

void LibraryModel::clear()
{
    beginResetModel();
    m_allItems.clear();
    m_items.clear();
    m_filter.clear();
    endResetModel();
}

void LibraryModel::setFilter(const QString &query)
{
    m_filter = query.trimmed().toLower();
    applyFilter();
}

void LibraryModel::applyFilter()
{
    beginResetModel();
    if (m_filter.isEmpty()) {
        m_items = m_allItems;
    } else {
        m_items.clear();
        for (const auto &item : m_allItems) {
            if (item.title.toLower().contains(m_filter)
                || item.author.toLower().contains(m_filter)) {
                m_items.append(item);
            }
        }
    }
    endResetModel();
}

void LibraryModel::setProgress(const QVector<MediaProgress> &progress)
{
    m_progress.clear();
    for (const auto &p : progress)
        m_progress[p.libraryItemId] = p;
    if (!m_items.isEmpty())
        emit dataChanged(index(0), index(m_items.size() - 1),
                         {HasProgressRole, ProgressPercentRole});
}

QString LibraryModel::itemIdAt(int row) const
{
    if (row >= 0 && row < m_items.size()) return m_items[row].id;
    return {};
}
