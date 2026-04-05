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
    beginResetModel();
    m_items = items;
    endResetModel();
}

void LibraryModel::appendItems(const QVector<LibraryItem> &items)
{
    if (items.isEmpty()) return;
    beginInsertRows(QModelIndex(), m_items.size(), m_items.size() + items.size() - 1);
    m_items.append(items);
    endInsertRows();
}

void LibraryModel::clear()
{
    beginResetModel();
    m_items.clear();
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
