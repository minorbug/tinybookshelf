#pragma once

#include <QAbstractListModel>
#include <QVector>
#include <QHash>
#include "ApiClient.h"

class LibraryModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles {
        ItemIdRole = Qt::UserRole + 1,
        TitleRole, AuthorRole, MediaTypeRole,
        HasCoverRole, HasProgressRole, ProgressPercentRole,
    };

    explicit LibraryModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setItems(const QVector<LibraryItem> &items);
    void appendItems(const QVector<LibraryItem> &items);
    void clear();
    void setProgress(const QVector<MediaProgress> &progress);
    QString itemIdAt(int row) const;

private:
    QVector<LibraryItem> m_items;
    QHash<QString, MediaProgress> m_progress;
};
