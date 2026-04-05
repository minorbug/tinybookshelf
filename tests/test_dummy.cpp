#include <QtTest>

class TestDummy : public QObject
{
    Q_OBJECT
private slots:
    void sanityCheck()
    {
        QCOMPARE(1 + 1, 2);
    }
};

QTEST_MAIN(TestDummy)
#include "test_dummy.moc"
