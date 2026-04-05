#include <QtTest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include "ApiClient.h"

class TestApiClient : public QObject
{
    Q_OBJECT
private slots:
    void parsesLoginResponse()
    {
        QJsonObject user;
        user["id"] = "user123";
        user["username"] = "matt";
        user["token"] = "jwt-token-abc";

        QJsonArray progress;
        QJsonObject prog1;
        prog1["libraryItemId"] = "item1";
        prog1["currentTime"] = 1234.5;
        prog1["duration"] = 50000.0;
        prog1["isFinished"] = false;
        progress.append(prog1);
        user["mediaProgress"] = progress;

        QJsonObject response;
        response["user"] = user;
        response["userDefaultLibraryId"] = "lib-default";

        auto result = ApiClient::parseLoginResponse(QJsonDocument(response).toJson());
        QVERIFY(result.success);
        QCOMPARE(result.token, QString("jwt-token-abc"));
        QCOMPARE(result.userId, QString("user123"));
        QCOMPARE(result.defaultLibraryId, QString("lib-default"));
        QCOMPARE(result.mediaProgress.size(), 1);
        QCOMPARE(result.mediaProgress[0].libraryItemId, QString("item1"));
        QVERIFY(qAbs(result.mediaProgress[0].currentTime - 1234.5) < 0.01);
    }

    void parsesLibrariesResponse()
    {
        QJsonArray libs;
        QJsonObject lib1;
        lib1["id"] = "lib1";
        lib1["name"] = "Audiobooks";
        lib1["mediaType"] = "book";
        libs.append(lib1);

        QJsonObject lib2;
        lib2["id"] = "lib2";
        lib2["name"] = "Podcasts";
        lib2["mediaType"] = "podcast";
        libs.append(lib2);

        QJsonObject response;
        response["libraries"] = libs;

        auto result = ApiClient::parseLibrariesResponse(
            QJsonDocument(response).toJson());
        QCOMPARE(result.size(), 2);
        QCOMPARE(result[0].id, QString("lib1"));
        QCOMPARE(result[0].name, QString("Audiobooks"));
        QCOMPARE(result[0].mediaType, QString("book"));
        QCOMPARE(result[1].id, QString("lib2"));
        QCOMPARE(result[1].mediaType, QString("podcast"));
    }

    void buildsCorrectUrls()
    {
        ApiClient client(nullptr, "http://myserver:13378", "", "");
        QCOMPARE(client.buildUrl("/api/libraries"),
                 QUrl("http://myserver:13378/api/libraries"));
        QCOMPARE(client.buildUrl("/api/items/abc/cover"),
                 QUrl("http://myserver:13378/api/items/abc/cover"));
    }

    void parsesPlaybackSessionResponse()
    {
        QJsonArray tracks;
        QJsonObject t0;
        t0["index"] = 0;
        t0["startOffset"] = 0.0;
        t0["duration"] = 3600.0;
        t0["contentUrl"] = "/api/items/abc/file/track0.mp3";
        t0["mimeType"] = "audio/mpeg";
        tracks.append(t0);

        QJsonObject t1;
        t1["index"] = 1;
        t1["startOffset"] = 3600.0;
        t1["duration"] = 2400.0;
        t1["contentUrl"] = "/api/items/abc/file/track1.mp3";
        t1["mimeType"] = "audio/mpeg";
        tracks.append(t1);

        QJsonArray chapters;
        QJsonObject ch0;
        ch0["id"] = 0;
        ch0["start"] = 0.0;
        ch0["end"] = 1800.0;
        ch0["title"] = "Chapter 1";
        chapters.append(ch0);

        QJsonObject session;
        session["id"] = "session-xyz";
        session["audioTracks"] = tracks;
        session["currentTime"] = 500.0;
        session["duration"] = 6000.0;
        session["chapters"] = chapters;

        auto result = ApiClient::parsePlaybackSession(
            QJsonDocument(session).toJson());
        QCOMPARE(result.id, QString("session-xyz"));
        QCOMPARE(result.audioTracks.size(), 2);
        QVERIFY(qAbs(result.audioTracks[0].startOffset - 0.0) < 0.01);
        QVERIFY(qAbs(result.audioTracks[1].startOffset - 3600.0) < 0.01);
        QCOMPARE(result.audioTracks[1].contentUrl,
                 QString("/api/items/abc/file/track1.mp3"));
        QVERIFY(qAbs(result.currentTime - 500.0) < 0.01);
        QCOMPARE(result.chapters.size(), 1);
        QCOMPARE(result.chapters[0].title, QString("Chapter 1"));
    }
};

QTEST_MAIN(TestApiClient)
#include "test_apiclient.moc"
