#include <QtTest>
#include <QTemporaryDir>
#include "BookmarkManager.h"

class TestBookmarkManager : public QObject
{
    Q_OBJECT
private slots:
    void startsEmpty()
    {
        QTemporaryDir dir;
        BookmarkManager mgr(dir.path() + "/bookmarks.json");
        QCOMPARE(mgr.bookmarksFor("item1").size(), 0);
    }

    void addsAndRetrievesBookmark()
    {
        QTemporaryDir dir;
        BookmarkManager mgr(dir.path() + "/bookmarks.json");
        mgr.addBookmark("item1", 1234.5, "Good part");
        auto bm = mgr.bookmarksFor("item1");
        QCOMPARE(bm.size(), 1);
        QCOMPARE(bm[0].title, QString("Good part"));
        QVERIFY(qAbs(bm[0].position - 1234.5) < 0.01);
    }

    void persistsToDisk()
    {
        QTemporaryDir dir;
        QString path = dir.path() + "/bookmarks.json";
        {
            BookmarkManager mgr(path);
            mgr.addBookmark("item1", 100.0, "Bookmark A");
            mgr.addBookmark("item1", 200.0, "Bookmark B");
            mgr.addBookmark("item2", 50.0, "Other");
        }
        BookmarkManager mgr2(path);
        QCOMPARE(mgr2.bookmarksFor("item1").size(), 2);
        QCOMPARE(mgr2.bookmarksFor("item2").size(), 1);
        QCOMPARE(mgr2.bookmarksFor("item2")[0].title, QString("Other"));
    }

    void removesBookmark()
    {
        QTemporaryDir dir;
        BookmarkManager mgr(dir.path() + "/bookmarks.json");
        mgr.addBookmark("item1", 100.0, "A");
        mgr.addBookmark("item1", 200.0, "B");
        QCOMPARE(mgr.bookmarksFor("item1").size(), 2);
        auto bm = mgr.bookmarksFor("item1");
        mgr.removeBookmark("item1", bm[0].createdAt);
        QCOMPARE(mgr.bookmarksFor("item1").size(), 1);
        QCOMPARE(mgr.bookmarksFor("item1")[0].title, QString("B"));
    }

    void updatesBookmarkTitle()
    {
        QTemporaryDir dir;
        BookmarkManager mgr(dir.path() + "/bookmarks.json");
        mgr.addBookmark("item1", 100.0, "Old Title");
        auto bm = mgr.bookmarksFor("item1");
        mgr.updateBookmarkTitle("item1", bm[0].createdAt, "New Title");
        bm = mgr.bookmarksFor("item1");
        QCOMPARE(bm[0].title, QString("New Title"));
    }
};

QTEST_MAIN(TestBookmarkManager)
#include "test_bookmarkmanager.moc"
