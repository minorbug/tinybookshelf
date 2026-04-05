#pragma once

#include <QString>
#include <QVector>
#include <QDateTime>

struct Bookmark {
    QString libraryItemId;
    double position = 0;
    QString title;
    QDateTime createdAt;
};

class BookmarkManager
{
public:
    explicit BookmarkManager(const QString &filePath);
    QVector<Bookmark> bookmarksFor(const QString &libraryItemId) const;
    void addBookmark(const QString &libraryItemId, double position, const QString &title);
    void removeBookmark(const QString &libraryItemId, const QDateTime &createdAt);
    void updateBookmarkTitle(const QString &libraryItemId, const QDateTime &createdAt, const QString &newTitle);
    static QString defaultPath();

private:
    void load();
    void save();
    QString m_filePath;
    QVector<Bookmark> m_bookmarks;
};
