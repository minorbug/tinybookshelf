#pragma once

#include <QListView>
#include <QStyledItemDelegate>
#include "LibraryModel.h"
#include "CoverCache.h"

class LibraryItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit LibraryItemDelegate(CoverCache *cache, QObject *parent = nullptr);
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;
private:
    CoverCache *m_cache;
};

class LibraryView : public QListView
{
    Q_OBJECT
public:
    explicit LibraryView(CoverCache *cache, QWidget *parent = nullptr);
signals:
    void itemActivated(const QString &itemId);
    void nearBottom();
protected:
    void scrollContentsBy(int dx, int dy) override;
private:
    void checkScrollPosition();
};
