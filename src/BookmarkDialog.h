#pragma once

#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include "BookmarkManager.h"

class BookmarkDialog : public QDialog
{
    Q_OBJECT
public:
    explicit BookmarkDialog(BookmarkManager *mgr, const QString &libraryItemId,
                            double currentPosition, QWidget *parent = nullptr);
signals:
    void seekRequested(double position);
private:
    void refresh();
    QString formatTime(double seconds) const;
    BookmarkManager *m_mgr;
    QString m_libraryItemId;
    double m_currentPosition;
    QListWidget *m_list;
};
