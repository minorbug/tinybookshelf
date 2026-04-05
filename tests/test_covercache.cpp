#include <QtTest>
#include <QTemporaryDir>
#include <QPixmap>
#include <QBuffer>
#include "CoverCache.h"

class TestCoverCache : public QObject
{
    Q_OBJECT
private slots:
    void returnsNullForMissingCover()
    {
        QTemporaryDir dir;
        CoverCache cache(dir.path());
        QVERIFY(cache.getCover("nonexistent").isNull());
    }

    void storesAndRetrievesCover()
    {
        QTemporaryDir dir;
        CoverCache cache(dir.path());
        QPixmap px(80, 80);
        px.fill(Qt::red);
        QByteArray data;
        QBuffer buf(&data);
        buf.open(QIODevice::WriteOnly);
        px.save(&buf, "PNG");
        cache.storeCover("item123", data);
        QVERIFY(QFile::exists(dir.path() + "/item123.jpg"));
        QPixmap result = cache.getCover("item123");
        QVERIFY(!result.isNull());
    }

    void generatesPlaceholder()
    {
        QTemporaryDir dir;
        CoverCache cache(dir.path());
        QPixmap ph = CoverCache::placeholder("The Great Gatsby", 80);
        QVERIFY(!ph.isNull());
        QCOMPARE(ph.width(), 80);
        QCOMPARE(ph.height(), 80);
    }
};

QTEST_MAIN(TestCoverCache)
#include "test_covercache.moc"
