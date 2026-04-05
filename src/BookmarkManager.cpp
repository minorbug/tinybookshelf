#include "BookmarkManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>

BookmarkManager::BookmarkManager(const QString &filePath) : m_filePath(filePath) { load(); }

void BookmarkManager::load()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly)) return;
    QJsonArray arr = QJsonDocument::fromJson(file.readAll()).array();
    for (const auto &v : arr) {
        QJsonObject obj = v.toObject();
        Bookmark bm;
        bm.libraryItemId = obj["libraryItemId"].toString();
        bm.position = obj["position"].toDouble();
        bm.title = obj["title"].toString();
        bm.createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODateWithMs);
        m_bookmarks.append(bm);
    }
}

void BookmarkManager::save()
{
    QJsonArray arr;
    for (const auto &bm : m_bookmarks) {
        QJsonObject obj;
        obj["libraryItemId"] = bm.libraryItemId;
        obj["position"] = bm.position;
        obj["title"] = bm.title;
        obj["createdAt"] = bm.createdAt.toString(Qt::ISODateWithMs);
        arr.append(obj);
    }
    QFile file(m_filePath);
    if (file.open(QIODevice::WriteOnly))
        file.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

QVector<Bookmark> BookmarkManager::bookmarksFor(const QString &libraryItemId) const
{
    QVector<Bookmark> result;
    for (const auto &bm : m_bookmarks)
        if (bm.libraryItemId == libraryItemId) result.append(bm);
    return result;
}

void BookmarkManager::addBookmark(const QString &libraryItemId, double position, const QString &title)
{
    Bookmark bm;
    bm.libraryItemId = libraryItemId;
    bm.position = position;
    bm.title = title;
    bm.createdAt = QDateTime::currentDateTimeUtc();
    // Ensure uniqueness: if a bookmark with the same timestamp already exists, advance by 1ms
    while (std::any_of(m_bookmarks.begin(), m_bookmarks.end(),
                       [&](const Bookmark &existing) {
                           return existing.createdAt == bm.createdAt;
                       })) {
        bm.createdAt = bm.createdAt.addMSecs(1);
    }
    m_bookmarks.append(bm);
    save();
}

void BookmarkManager::removeBookmark(const QString &libraryItemId, const QDateTime &createdAt)
{
    m_bookmarks.erase(
        std::remove_if(m_bookmarks.begin(), m_bookmarks.end(),
                        [&](const Bookmark &bm) {
                            return bm.libraryItemId == libraryItemId && bm.createdAt == createdAt;
                        }),
        m_bookmarks.end());
    save();
}

void BookmarkManager::updateBookmarkTitle(const QString &libraryItemId, const QDateTime &createdAt, const QString &newTitle)
{
    for (auto &bm : m_bookmarks) {
        if (bm.libraryItemId == libraryItemId && bm.createdAt == createdAt) {
            bm.title = newTitle;
            break;
        }
    }
    save();
}

QString BookmarkManager::defaultPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
           + "/tinybookshelf/bookmarks.json";
}
