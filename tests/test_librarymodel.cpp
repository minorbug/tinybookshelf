#include <QtTest>
#include "LibraryModel.h"

class TestLibraryModel : public QObject
{
    Q_OBJECT
private slots:
    void startsEmpty()
    {
        LibraryModel model;
        QCOMPARE(model.rowCount(), 0);
    }

    void storesItems()
    {
        LibraryModel model;
        QVector<LibraryItem> items;
        items.append({"id1", "Book One", "Author A", "book", true});
        items.append({"id2", "Podcast X", "Host B", "podcast", false});
        model.setItems(items);
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.data(model.index(0), LibraryModel::TitleRole).toString(), QString("Book One"));
        QCOMPARE(model.data(model.index(0), LibraryModel::AuthorRole).toString(), QString("Author A"));
        QCOMPARE(model.data(model.index(0), LibraryModel::MediaTypeRole).toString(), QString("book"));
        QCOMPARE(model.data(model.index(0), LibraryModel::ItemIdRole).toString(), QString("id1"));
        QCOMPARE(model.data(model.index(1), LibraryModel::TitleRole).toString(), QString("Podcast X"));
    }

    void appendsItems()
    {
        LibraryModel model;
        QVector<LibraryItem> page1;
        page1.append({"id1", "Book One", "Author A", "book", true});
        model.setItems(page1);
        QCOMPARE(model.rowCount(), 1);
        QVector<LibraryItem> page2;
        page2.append({"id2", "Book Two", "Author B", "book", false});
        model.appendItems(page2);
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.data(model.index(1), LibraryModel::TitleRole).toString(), QString("Book Two"));
    }

    void clearsItems()
    {
        LibraryModel model;
        QVector<LibraryItem> items;
        items.append({"id1", "Book One", "Author A", "book", true});
        model.setItems(items);
        QCOMPARE(model.rowCount(), 1);
        model.clear();
        QCOMPARE(model.rowCount(), 0);
    }

    void tracksProgress()
    {
        LibraryModel model;
        QVector<MediaProgress> progress;
        progress.append({"id1", "", 1234.5, 5000.0, false});
        model.setProgress(progress);
        QVector<LibraryItem> items;
        items.append({"id1", "Book One", "Author A", "book", true});
        model.setItems(items);
        QCOMPARE(model.data(model.index(0), LibraryModel::HasProgressRole).toBool(), true);
        double pct = model.data(model.index(0), LibraryModel::ProgressPercentRole).toDouble();
        QVERIFY(qAbs(pct - (1234.5 / 5000.0)) < 0.01);
    }
};

QTEST_MAIN(TestLibraryModel)
#include "test_librarymodel.moc"
