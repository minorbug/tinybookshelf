#include "CoverCache.h"
#include <QDir>
#include <QFile>
#include <QPainter>
#include <QStandardPaths>
#include <QBuffer>

CoverCache::CoverCache(const QString &cacheDir) : m_cacheDir(cacheDir)
{
    QDir().mkpath(cacheDir);
    QPixmapCache::setCacheLimit(5120); // 5MB
}

QString CoverCache::pathFor(const QString &itemId) const
{
    return m_cacheDir + "/" + itemId + ".jpg";
}

bool CoverCache::hasCover(const QString &itemId) const
{
    return QFile::exists(pathFor(itemId));
}

QPixmap CoverCache::getCover(const QString &itemId) const
{
    QPixmap px;
    QString key = "cover_" + itemId;
    if (QPixmapCache::find(key, &px)) return px;
    QString path = pathFor(itemId);
    if (!QFile::exists(path)) return {};
    if (px.load(path)) {
        QPixmapCache::insert(key, px);
        return px;
    }
    return {};
}

void CoverCache::storeCover(const QString &itemId, const QByteArray &data)
{
    if (data.isEmpty()) return;
    QPixmap px;
    if (!px.loadFromData(data)) return;
    if (px.width() > 160 || px.height() > 160)
        px = px.scaled(160, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    px.save(pathFor(itemId), "JPEG", 85);
    QPixmapCache::insert("cover_" + itemId, px);
}

QPixmap CoverCache::placeholder(const QString &title, int size)
{
    QPixmap px(size, size);
    px.fill(QColor("#2d2d3d"));
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QColor("#e5a649"));
    QFont font;
    font.setPixelSize(size / 2);
    font.setBold(true);
    p.setFont(font);
    QString letter = title.isEmpty() ? "?" : title.left(1).toUpper();
    p.drawText(px.rect(), Qt::AlignCenter, letter);
    p.end();
    return px;
}

QString CoverCache::defaultCacheDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
           + "/tinybookshelf/covers";
}
