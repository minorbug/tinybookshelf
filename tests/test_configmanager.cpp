#include <QtTest>
#include <QTemporaryDir>
#include "ConfigManager.h"

class TestConfigManager : public QObject
{
    Q_OBJECT
private slots:
    void readsValidConfig()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QString path = dir.path() + "/config.ini";

        QSettings settings(path, QSettings::IniFormat);
        settings.beginGroup("server");
        settings.setValue("url", "http://192.168.1.50:13378");
        settings.setValue("username", "matt");
        settings.setValue("password", "hunter2");
        settings.endGroup();
        settings.sync();

        ConfigManager mgr(path);
        QVERIFY(mgr.isValid());
        QCOMPARE(mgr.serverUrl(), QString("http://192.168.1.50:13378"));
        QCOMPARE(mgr.username(), QString("matt"));
        QCOMPARE(mgr.password(), QString("hunter2"));
    }

    void rejectsMissingFile()
    {
        ConfigManager mgr("/tmp/nonexistent_tinybookshelf_config.ini");
        QVERIFY(!mgr.isValid());
        QVERIFY(!mgr.errorString().isEmpty());
    }

    void rejectsMissingUrl()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QString path = dir.path() + "/config.ini";

        QSettings settings(path, QSettings::IniFormat);
        settings.beginGroup("server");
        settings.setValue("username", "matt");
        settings.setValue("password", "hunter2");
        settings.endGroup();
        settings.sync();

        ConfigManager mgr(path);
        QVERIFY(!mgr.isValid());
    }

    void stripsTrailingSlashFromUrl()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QString path = dir.path() + "/config.ini";

        QSettings settings(path, QSettings::IniFormat);
        settings.beginGroup("server");
        settings.setValue("url", "http://192.168.1.50:13378/");
        settings.setValue("username", "matt");
        settings.setValue("password", "hunter2");
        settings.endGroup();
        settings.sync();

        ConfigManager mgr(path);
        QVERIFY(mgr.isValid());
        QCOMPARE(mgr.serverUrl(), QString("http://192.168.1.50:13378"));
    }
};

QTEST_MAIN(TestConfigManager)
#include "test_configmanager.moc"
