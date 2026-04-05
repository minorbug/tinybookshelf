#pragma once

#include <QObject>
#include <QPixmap>
#include <QPixmapCache>
#include <QString>

class CoverCache
{
public:
    explicit CoverCache(const QString &cacheDir);
    QPixmap getCover(const QString &itemId) const;
    void storeCover(const QString &itemId, const QByteArray &data);
    bool hasCover(const QString &itemId) const;
    static QPixmap placeholder(const QString &title, int size);
    static QString defaultCacheDir();

private:
    QString pathFor(const QString &itemId) const;
    QString m_cacheDir;
};
