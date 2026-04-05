# tinybookshelf Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a lightweight Qt5 Widgets audiobookshelf client that runs on a 32-bit Atom netbook with 1GB RAM.

**Architecture:** Single-binary Qt5 Widgets app. ConfigManager reads INI, ApiClient handles REST/JWT auth, LibraryModel backs grid view, AudioEngine wraps QMediaPlayer with multi-track support, ProgressSync polls server. Dark theme with amber accent, 1024x600 optimized layout.

**Tech Stack:** C++17, Qt5 Widgets, QNetworkAccessManager, QMediaPlayer, QTest, CMake

**Spec:** `docs/superpowers/specs/2026-04-04-tinybookshelf-design.md`

---

## Task 1: Project Skeleton + CMake + QTest

**Files:**
- Create: `CMakeLists.txt`
- Create: `src/main.cpp`
- Create: `tests/CMakeLists.txt`
- Create: `tests/test_dummy.cpp`

- [ ] **Step 1: Create CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.16)
project(tinybookshelf VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets Network Multimedia)

add_executable(tinybookshelf
    src/main.cpp
)

target_link_libraries(tinybookshelf PRIVATE
    Qt5::Widgets
    Qt5::Network
    Qt5::Multimedia
)

enable_testing()
add_subdirectory(tests)
```

- [ ] **Step 2: Create src/main.cpp**

```cpp
#include <QApplication>
#include <QLabel>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("tinybookshelf");
    app.setApplicationVersion("0.1.0");

    QLabel label("tinybookshelf — building...");
    label.setMinimumSize(400, 200);
    label.setAlignment(Qt::AlignCenter);
    label.show();

    return app.exec();
}
```

- [ ] **Step 3: Create tests/CMakeLists.txt**

```cmake
find_package(Qt5 REQUIRED COMPONENTS Test)

macro(add_qt_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE Qt5::Test Qt5::Core)
    target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME ${name} COMMAND ${name})
endmacro()
```

- [ ] **Step 4: Create tests/test_dummy.cpp**

```cpp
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
```

Add to `tests/CMakeLists.txt`:

```cmake
add_qt_test(test_dummy test_dummy.cpp)
```

- [ ] **Step 5: Build and run tests**

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_PREFIX_PATH=$(brew --prefix qt@5)
make -j$(sysctl -n hw.ncpu)
ctest --output-on-failure
```

Expected: builds clean, test passes, window appears with placeholder text.

- [ ] **Step 6: Commit**

```bash
git init
git add CMakeLists.txt src/main.cpp tests/CMakeLists.txt tests/test_dummy.cpp docs/
git commit -m "feat: project skeleton with CMake, Qt5, and QTest"
```

---

## Task 2: ConfigManager

**Files:**
- Create: `src/ConfigManager.h`
- Create: `src/ConfigManager.cpp`
- Create: `tests/test_configmanager.cpp`

- [ ] **Step 1: Write failing test**

`tests/test_configmanager.cpp`:

```cpp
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
```

Add to `tests/CMakeLists.txt`:

```cmake
add_qt_test(test_configmanager test_configmanager.cpp
    ${CMAKE_SOURCE_DIR}/src/ConfigManager.cpp)
```

Update the `add_qt_test` macro to accept extra sources:

```cmake
macro(add_qt_test name)
    set(sources ${ARGN})
    add_executable(${name} ${sources})
    target_link_libraries(${name} PRIVATE Qt5::Test Qt5::Core Qt5::Network Qt5::Multimedia Qt5::Widgets)
    target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME ${name} COMMAND ${name})
endmacro()

add_qt_test(test_dummy test_dummy.cpp)
```

- [ ] **Step 2: Run test to verify it fails**

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu) 2>&1
```

Expected: compile error — `ConfigManager.h` not found.

- [ ] **Step 3: Implement ConfigManager**

`src/ConfigManager.h`:

```cpp
#pragma once

#include <QString>

class ConfigManager
{
public:
    explicit ConfigManager(const QString &path);

    bool isValid() const;
    QString errorString() const;

    QString serverUrl() const;
    QString username() const;
    QString password() const;

    static QString defaultConfigPath();

private:
    bool m_valid = false;
    QString m_error;
    QString m_serverUrl;
    QString m_username;
    QString m_password;
};
```

`src/ConfigManager.cpp`:

```cpp
#include "ConfigManager.h"
#include <QSettings>
#include <QFileInfo>
#include <QStandardPaths>

ConfigManager::ConfigManager(const QString &path)
{
    if (!QFileInfo::exists(path)) {
        m_error = "Config file not found: " + path;
        return;
    }

    QSettings settings(path, QSettings::IniFormat);
    settings.beginGroup("server");
    m_serverUrl = settings.value("url").toString().trimmed();
    m_username = settings.value("username").toString().trimmed();
    m_password = settings.value("password").toString().trimmed();
    settings.endGroup();

    // Strip trailing slash
    while (m_serverUrl.endsWith('/'))
        m_serverUrl.chop(1);

    if (m_serverUrl.isEmpty()) {
        m_error = "Missing 'url' in [server] section";
        return;
    }
    if (m_username.isEmpty()) {
        m_error = "Missing 'username' in [server] section";
        return;
    }
    if (m_password.isEmpty()) {
        m_error = "Missing 'password' in [server] section";
        return;
    }

    m_valid = true;
}

bool ConfigManager::isValid() const { return m_valid; }
QString ConfigManager::errorString() const { return m_error; }
QString ConfigManager::serverUrl() const { return m_serverUrl; }
QString ConfigManager::username() const { return m_username; }
QString ConfigManager::password() const { return m_password; }

QString ConfigManager::defaultConfigPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
           + "/tinybookshelf/config.ini";
}
```

- [ ] **Step 4: Run tests**

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu) && ctest --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

```bash
git add src/ConfigManager.h src/ConfigManager.cpp tests/test_configmanager.cpp tests/CMakeLists.txt
git commit -m "feat: ConfigManager reads server config from INI file"
```

---

## Task 3: ApiClient — Authentication + Core HTTP

**Files:**
- Create: `src/ApiClient.h`
- Create: `src/ApiClient.cpp`
- Create: `tests/test_apiclient.cpp`

- [ ] **Step 1: Write failing test for JSON parsing helpers**

The ApiClient is network-bound, but we can test its response parsing and URL construction. We'll test the pure logic: parsing login responses, building URLs, parsing library responses.

`tests/test_apiclient.cpp`:

```cpp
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
```

Add to `tests/CMakeLists.txt`:

```cmake
add_qt_test(test_apiclient test_apiclient.cpp
    ${CMAKE_SOURCE_DIR}/src/ApiClient.cpp)
```

- [ ] **Step 2: Run test to verify it fails**

Expected: compile error — `ApiClient.h` not found.

- [ ] **Step 3: Implement ApiClient**

`src/ApiClient.h`:

```cpp
#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QUrl>
#include <QString>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QVector>

struct MediaProgress {
    QString libraryItemId;
    QString episodeId;
    double currentTime = 0;
    double duration = 0;
    bool isFinished = false;
};

struct LoginResult {
    bool success = false;
    QString token;
    QString userId;
    QString defaultLibraryId;
    QVector<MediaProgress> mediaProgress;
    QString error;
};

struct LibraryInfo {
    QString id;
    QString name;
    QString mediaType;
};

struct AudioTrack {
    int index = 0;
    double startOffset = 0;
    double duration = 0;
    QString contentUrl;
    QString mimeType;
};

struct Chapter {
    int id = 0;
    double start = 0;
    double end = 0;
    QString title;
};

struct PlaybackSession {
    QString id;
    QVector<AudioTrack> audioTracks;
    double currentTime = 0;
    double duration = 0;
    QVector<Chapter> chapters;
};

struct LibraryItem {
    QString id;
    QString title;
    QString author;
    QString mediaType;
    bool hasCover = false;
};

struct PodcastEpisode {
    QString id;
    QString title;
    QString season;
    QString episode;
    QString publishedAt;
    double duration = 0;
};

struct ItemDetail {
    QString id;
    QString title;
    QString author;
    QString mediaType;
    double duration = 0;
    QVector<Chapter> chapters;
    QVector<PodcastEpisode> episodes;
};

struct SearchResults {
    QVector<LibraryItem> books;
    QVector<LibraryItem> podcasts;
};

class ApiClient : public QObject
{
    Q_OBJECT
public:
    explicit ApiClient(QObject *parent, const QString &serverUrl,
                       const QString &username, const QString &password);

    // URL building
    QUrl buildUrl(const QString &path) const;
    QUrl coverUrl(const QString &itemId) const;
    QString streamUrl(const QString &contentUrl) const;

    // Static parsers (testable without network)
    static LoginResult parseLoginResponse(const QByteArray &data);
    static QVector<LibraryInfo> parseLibrariesResponse(const QByteArray &data);
    static PlaybackSession parsePlaybackSession(const QByteArray &data);
    static QVector<LibraryItem> parseLibraryItems(const QByteArray &data);
    static ItemDetail parseItemDetail(const QByteArray &data);
    static SearchResults parseSearchResults(const QByteArray &data);

    // Network operations (async, emit signals on completion)
    void login();
    void fetchLibraries();
    void fetchLibraryItems(const QString &libraryId, int page = 0,
                           const QString &sort = "media.metadata.title");
    void fetchItemDetail(const QString &itemId);
    void search(const QString &libraryId, const QString &query);
    void startPlayback(const QString &itemId,
                       const QString &episodeId = QString());
    void syncProgress(const QString &sessionId, double currentTime,
                      double timeListened, double duration);
    void closeSession(const QString &sessionId, double currentTime,
                      double timeListened, double duration);
    void fetchCover(const QString &itemId);

    QString token() const { return m_token; }
    QVector<MediaProgress> mediaProgress() const { return m_mediaProgress; }

signals:
    void loginComplete(bool success, const QString &error);
    void librariesReady(const QVector<LibraryInfo> &libraries,
                        const QString &defaultId);
    void libraryItemsReady(const QVector<LibraryItem> &items, int page);
    void itemDetailReady(const ItemDetail &detail);
    void searchReady(const SearchResults &results);
    void playbackSessionReady(const PlaybackSession &session);
    void syncComplete(bool success);
    void sessionClosed();
    void coverReady(const QString &itemId, const QByteArray &data);
    void networkError(const QString &message);

private:
    QNetworkReply *get(const QString &path);
    QNetworkReply *post(const QString &path, const QJsonObject &body);
    void handleAuthError();

    QNetworkAccessManager *m_nam;
    QString m_serverUrl;
    QString m_username;
    QString m_password;
    QString m_token;
    QString m_defaultLibraryId;
    QVector<MediaProgress> m_mediaProgress;
    bool m_reAuthInProgress = false;
};
```

`src/ApiClient.cpp`:

```cpp
#include "ApiClient.h"
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

ApiClient::ApiClient(QObject *parent, const QString &serverUrl,
                     const QString &username, const QString &password)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
    , m_serverUrl(serverUrl)
    , m_username(username)
    , m_password(password)
{
}

QUrl ApiClient::buildUrl(const QString &path) const
{
    return QUrl(m_serverUrl + path);
}

QUrl ApiClient::coverUrl(const QString &itemId) const
{
    return QUrl(m_serverUrl + "/api/items/" + itemId
                + "/cover?token=" + m_token + "&width=160");
}

QString ApiClient::streamUrl(const QString &contentUrl) const
{
    return m_serverUrl + contentUrl + "?token=" + m_token;
}

// --- Static parsers ---

LoginResult ApiClient::parseLoginResponse(const QByteArray &data)
{
    LoginResult result;
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        result.error = "Invalid JSON response";
        return result;
    }

    QJsonObject root = doc.object();
    QJsonObject user = root["user"].toObject();
    result.token = user["token"].toString();
    result.userId = user["id"].toString();
    result.defaultLibraryId = root["userDefaultLibraryId"].toString();

    QJsonArray progress = user["mediaProgress"].toArray();
    for (const auto &p : progress) {
        QJsonObject obj = p.toObject();
        MediaProgress mp;
        mp.libraryItemId = obj["libraryItemId"].toString();
        mp.episodeId = obj["episodeId"].toString();
        mp.currentTime = obj["currentTime"].toDouble();
        mp.duration = obj["duration"].toDouble();
        mp.isFinished = obj["isFinished"].toBool();
        result.mediaProgress.append(mp);
    }

    result.success = !result.token.isEmpty();
    if (!result.success)
        result.error = "No token in response";
    return result;
}

QVector<LibraryInfo> ApiClient::parseLibrariesResponse(const QByteArray &data)
{
    QVector<LibraryInfo> result;
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonArray libs = doc.object()["libraries"].toArray();
    for (const auto &l : libs) {
        QJsonObject obj = l.toObject();
        LibraryInfo info;
        info.id = obj["id"].toString();
        info.name = obj["name"].toString();
        info.mediaType = obj["mediaType"].toString();
        result.append(info);
    }
    return result;
}

PlaybackSession ApiClient::parsePlaybackSession(const QByteArray &data)
{
    PlaybackSession session;
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject root = doc.object();

    session.id = root["id"].toString();
    session.currentTime = root["currentTime"].toDouble();
    session.duration = root["duration"].toDouble();

    QJsonArray tracks = root["audioTracks"].toArray();
    for (const auto &t : tracks) {
        QJsonObject obj = t.toObject();
        AudioTrack track;
        track.index = obj["index"].toInt();
        track.startOffset = obj["startOffset"].toDouble();
        track.duration = obj["duration"].toDouble();
        track.contentUrl = obj["contentUrl"].toString();
        track.mimeType = obj["mimeType"].toString();
        session.audioTracks.append(track);
    }

    QJsonArray chapters = root["chapters"].toArray();
    for (const auto &c : chapters) {
        QJsonObject obj = c.toObject();
        Chapter ch;
        ch.id = obj["id"].toInt();
        ch.start = obj["start"].toDouble();
        ch.end = obj["end"].toDouble();
        ch.title = obj["title"].toString();
        session.chapters.append(ch);
    }

    return session;
}

QVector<LibraryItem> ApiClient::parseLibraryItems(const QByteArray &data)
{
    QVector<LibraryItem> result;
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonArray items = doc.object()["results"].toArray();
    for (const auto &i : items) {
        QJsonObject obj = i.toObject();
        LibraryItem item;
        item.id = obj["id"].toString();
        item.mediaType = obj["mediaType"].toString();
        QJsonObject media = obj["media"].toObject();
        QJsonObject metadata = media["metadata"].toObject();
        item.title = metadata["title"].toString();
        item.author = metadata["authorName"].toString();
        item.hasCover = !obj["media"].toObject()["coverPath"].toString().isEmpty();
        result.append(item);
    }
    return result;
}

ItemDetail ApiClient::parseItemDetail(const QByteArray &data)
{
    ItemDetail detail;
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject root = doc.object();

    detail.id = root["id"].toString();
    detail.mediaType = root["mediaType"].toString();

    QJsonObject media = root["media"].toObject();
    QJsonObject metadata = media["metadata"].toObject();
    detail.title = metadata["title"].toString();
    detail.author = metadata["authorName"].toString();
    detail.duration = media["duration"].toDouble();

    // Chapters (for books)
    QJsonArray chapters = media["chapters"].toArray();
    for (const auto &c : chapters) {
        QJsonObject obj = c.toObject();
        Chapter ch;
        ch.id = obj["id"].toInt();
        ch.start = obj["start"].toDouble();
        ch.end = obj["end"].toDouble();
        ch.title = obj["title"].toString();
        detail.chapters.append(ch);
    }

    // Episodes (for podcasts)
    QJsonArray episodes = media["episodes"].toArray();
    for (const auto &e : episodes) {
        QJsonObject obj = e.toObject();
        PodcastEpisode ep;
        ep.id = obj["id"].toString();
        ep.title = obj["title"].toString();
        ep.season = obj["season"].toString();
        ep.episode = obj["episode"].toString();
        ep.publishedAt = obj["publishedAt"].toString();
        ep.duration = obj["duration"].toDouble();
        detail.episodes.append(ep);
    }

    return detail;
}

SearchResults ApiClient::parseSearchResults(const QByteArray &data)
{
    SearchResults results;
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject root = doc.object();

    auto parseItems = [](const QJsonArray &arr) {
        QVector<LibraryItem> items;
        for (const auto &i : arr) {
            QJsonObject wrapper = i.toObject();
            QJsonObject obj = wrapper["libraryItem"].toObject();
            LibraryItem item;
            item.id = obj["id"].toString();
            item.mediaType = obj["mediaType"].toString();
            QJsonObject media = obj["media"].toObject();
            QJsonObject metadata = media["metadata"].toObject();
            item.title = metadata["title"].toString();
            item.author = metadata["authorName"].toString();
            item.hasCover = !media["coverPath"].toString().isEmpty();
            items.append(item);
        }
        return items;
    };

    results.books = parseItems(root["book"].toArray());
    results.podcasts = parseItems(root["podcast"].toArray());
    return results;
}

// --- Network operations ---

QNetworkReply *ApiClient::get(const QString &path)
{
    QNetworkRequest req(buildUrl(path));
    if (!m_token.isEmpty())
        req.setRawHeader("Authorization",
                         ("Bearer " + m_token).toUtf8());
    return m_nam->get(req);
}

QNetworkReply *ApiClient::post(const QString &path, const QJsonObject &body)
{
    QNetworkRequest req(buildUrl(path));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!m_token.isEmpty())
        req.setRawHeader("Authorization",
                         ("Bearer " + m_token).toUtf8());
    return m_nam->post(req, QJsonDocument(body).toJson());
}

void ApiClient::login()
{
    QJsonObject body;
    body["username"] = m_username;
    body["password"] = m_password;

    QNetworkReply *reply = post("/login", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit loginComplete(false, reply->errorString());
            return;
        }
        auto result = parseLoginResponse(reply->readAll());
        if (result.success) {
            m_token = result.token;
            m_defaultLibraryId = result.defaultLibraryId;
            m_mediaProgress = result.mediaProgress;
        }
        emit loginComplete(result.success, result.error);
    });
}

void ApiClient::fetchLibraries()
{
    QNetworkReply *reply = get("/api/libraries");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit networkError(reply->errorString());
            return;
        }
        auto libs = parseLibrariesResponse(reply->readAll());
        emit librariesReady(libs, m_defaultLibraryId);
    });
}

void ApiClient::fetchLibraryItems(const QString &libraryId, int page,
                                   const QString &sort)
{
    QString path = QString("/api/libraries/%1/items?limit=50&page=%2&sort=%3&minified=1")
                       .arg(libraryId).arg(page).arg(sort);
    QNetworkReply *reply = get(path);
    connect(reply, &QNetworkReply::finished, this, [this, reply, page]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit networkError(reply->errorString());
            return;
        }
        auto items = parseLibraryItems(reply->readAll());
        emit libraryItemsReady(items, page);
    });
}

void ApiClient::fetchItemDetail(const QString &itemId)
{
    QString path = "/api/items/" + itemId + "?expanded=1";
    QNetworkReply *reply = get(path);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit networkError(reply->errorString());
            return;
        }
        auto detail = parseItemDetail(reply->readAll());
        emit itemDetailReady(detail);
    });
}

void ApiClient::search(const QString &libraryId, const QString &query)
{
    QString path = "/api/libraries/" + libraryId + "/search?q="
                   + QUrl::toPercentEncoding(query) + "&limit=25";
    QNetworkReply *reply = get(path);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit networkError(reply->errorString());
            return;
        }
        auto results = parseSearchResults(reply->readAll());
        emit searchReady(results);
    });
}

void ApiClient::startPlayback(const QString &itemId, const QString &episodeId)
{
    QString path = "/api/items/" + itemId + "/play";
    if (!episodeId.isEmpty())
        path += "/" + episodeId;

    QJsonObject body;
    QJsonObject deviceInfo;
    deviceInfo["clientName"] = "tinybookshelf";
    deviceInfo["clientVersion"] = "0.1.0";
    body["deviceInfo"] = deviceInfo;
    body["mediaPlayer"] = "tinybookshelf";

    QJsonArray mimes;
    mimes.append("audio/mpeg");
    mimes.append("audio/mp4");
    mimes.append("audio/flac");
    mimes.append("audio/ogg");
    mimes.append("audio/x-m4b");
    body["supportedMimeTypes"] = mimes;

    QNetworkReply *reply = post(path, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit networkError(reply->errorString());
            return;
        }
        auto session = parsePlaybackSession(reply->readAll());
        emit playbackSessionReady(session);
    });
}

void ApiClient::syncProgress(const QString &sessionId, double currentTime,
                              double timeListened, double duration)
{
    QJsonObject body;
    body["currentTime"] = currentTime;
    body["timeListened"] = timeListened;
    body["duration"] = duration;

    QNetworkReply *reply = post("/api/session/" + sessionId + "/sync", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        emit syncComplete(reply->error() == QNetworkReply::NoError);
    });
}

void ApiClient::closeSession(const QString &sessionId, double currentTime,
                              double timeListened, double duration)
{
    QJsonObject body;
    body["currentTime"] = currentTime;
    body["timeListened"] = timeListened;
    body["duration"] = duration;

    QNetworkReply *reply = post("/api/session/" + sessionId + "/close", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        emit sessionClosed();
    });
}

void ApiClient::fetchCover(const QString &itemId)
{
    QNetworkRequest req(coverUrl(itemId));
    if (!m_token.isEmpty())
        req.setRawHeader("Authorization",
                         ("Bearer " + m_token).toUtf8());
    QNetworkReply *reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, itemId]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit coverReady(itemId, QByteArray());
            return;
        }
        emit coverReady(itemId, reply->readAll());
    });
}

void ApiClient::handleAuthError()
{
    if (m_reAuthInProgress)
        return;
    m_reAuthInProgress = true;
    m_token.clear();
    login();
}
```

- [ ] **Step 4: Add ApiClient.cpp to main CMakeLists.txt**

Update the `add_executable` in root `CMakeLists.txt`:

```cmake
add_executable(tinybookshelf
    src/main.cpp
    src/ConfigManager.cpp
    src/ApiClient.cpp
)
```

- [ ] **Step 5: Run tests**

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu) && ctest --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 6: Commit**

```bash
git add src/ApiClient.h src/ApiClient.cpp tests/test_apiclient.cpp tests/CMakeLists.txt CMakeLists.txt
git commit -m "feat: ApiClient with REST auth, parsing, and all endpoint methods"
```

---

## Task 4: Dark Theme Stylesheet

**Files:**
- Create: `src/Theme.h`
- Create: `src/Theme.cpp`

- [ ] **Step 1: Implement Theme**

`src/Theme.h`:

```cpp
#pragma once

#include <QString>
#include <QColor>

namespace Theme {

// Colors
constexpr const char *Base      = "#1e1e2e";
constexpr const char *Surface   = "#2d2d3d";
constexpr const char *SurfaceHover = "#3d3d4d";
constexpr const char *Accent    = "#e5a649";
constexpr const char *TextPrimary   = "#e0e0e0";
constexpr const char *TextSecondary = "#8888a0";
constexpr const char *Error     = "#d94f4f";

// Font sizes
constexpr int FontSmall   = 10;
constexpr int FontNormal  = 11;
constexpr int FontMedium  = 12;
constexpr int FontLarge   = 16;

QString globalStylesheet();

} // namespace Theme
```

`src/Theme.cpp`:

```cpp
#include "Theme.h"

QString Theme::globalStylesheet()
{
    return QStringLiteral(R"(
        QMainWindow, QWidget {
            background-color: %1;
            color: %4;
            font-size: 11px;
        }

        QToolBar {
            background-color: %2;
            border: none;
            spacing: 4px;
            padding: 2px 4px;
            min-height: 28px;
            max-height: 32px;
        }

        QToolBar QToolButton {
            color: %4;
            background: transparent;
            border: none;
            padding: 4px 8px;
            border-radius: 2px;
        }

        QToolBar QToolButton:hover {
            background-color: %3;
        }

        QComboBox {
            background-color: %2;
            color: %4;
            border: 1px solid %5;
            border-radius: 2px;
            padding: 2px 8px;
            min-height: 22px;
        }

        QComboBox::drop-down {
            border: none;
            width: 20px;
        }

        QComboBox QAbstractItemView {
            background-color: %2;
            color: %4;
            selection-background-color: %3;
            border: 1px solid %5;
        }

        QLineEdit {
            background-color: %2;
            color: %4;
            border: 1px solid %5;
            border-radius: 2px;
            padding: 2px 8px;
            min-height: 22px;
            selection-background-color: %6;
        }

        QListView {
            background-color: %1;
            border: none;
            outline: none;
        }

        QListView::item:hover {
            background-color: %3;
        }

        QListView::item:selected {
            background-color: %3;
            border-left: 2px solid %6;
        }

        QScrollBar:vertical {
            background: transparent;
            width: 6px;
            margin: 0;
        }

        QScrollBar::handle:vertical {
            background: %5;
            border-radius: 3px;
            min-height: 20px;
        }

        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }

        QScrollBar:horizontal {
            height: 0;
        }

        QPushButton {
            background-color: %2;
            color: %4;
            border: 1px solid %5;
            border-radius: 2px;
            padding: 4px 12px;
            min-height: 24px;
        }

        QPushButton:hover {
            background-color: %3;
        }

        QPushButton[accent="true"] {
            background-color: %6;
            color: %1;
            border: none;
            font-weight: bold;
        }

        QPushButton[accent="true"]:hover {
            background-color: #d4952e;
        }

        QSlider::groove:horizontal {
            background: %5;
            height: 4px;
            border-radius: 2px;
        }

        QSlider::handle:horizontal {
            background: %6;
            width: 10px;
            height: 10px;
            margin: -3px 0;
            border-radius: 5px;
        }

        QSlider::sub-page:horizontal {
            background: %6;
            border-radius: 2px;
        }

        QDialog {
            background-color: %1;
            color: %4;
        }

        QLabel {
            color: %4;
        }

        QLabel[secondary="true"] {
            color: %5;
        }
    )")
    .arg(Base)       // %1
    .arg(Surface)    // %2
    .arg(SurfaceHover) // %3
    .arg(TextPrimary)  // %4
    .arg(TextSecondary) // %5
    .arg(Accent);    // %6
}
```

- [ ] **Step 2: Apply theme in main.cpp**

Update `src/main.cpp`:

```cpp
#include <QApplication>
#include <QLabel>
#include "Theme.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("tinybookshelf");
    app.setApplicationVersion("0.1.0");
    app.setStyleSheet(Theme::globalStylesheet());

    QLabel label("tinybookshelf — building...");
    label.setMinimumSize(400, 200);
    label.setAlignment(Qt::AlignCenter);
    label.show();

    return app.exec();
}
```

- [ ] **Step 3: Add to CMakeLists.txt, build, verify visually**

Add `src/Theme.cpp` to the `add_executable` in root `CMakeLists.txt`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu) && ./tinybookshelf
```

Expected: dark themed window with off-white text.

- [ ] **Step 4: Commit**

```bash
git add src/Theme.h src/Theme.cpp src/main.cpp CMakeLists.txt
git commit -m "feat: dark theme with amber accent stylesheet"
```

---

## Task 5: AudioEngine — Multi-Track Playback Logic

**Files:**
- Create: `src/AudioEngine.h`
- Create: `src/AudioEngine.cpp`
- Create: `tests/test_audioengine.cpp`

- [ ] **Step 1: Write failing test for track mapping logic**

`tests/test_audioengine.cpp`:

```cpp
#include <QtTest>
#include "AudioEngine.h"

class TestAudioEngine : public QObject
{
    Q_OBJECT
private slots:
    void findTrackForPosition()
    {
        QVector<AudioTrack> tracks;
        tracks.append({0, 0.0, 3600.0, "/t0", "audio/mpeg"});
        tracks.append({1, 3600.0, 2400.0, "/t1", "audio/mpeg"});
        tracks.append({2, 6000.0, 4200.0, "/t2", "audio/mpeg"});

        // Start of first track
        auto r = AudioEngine::trackForPosition(tracks, 0.0);
        QCOMPARE(r.trackIndex, 0);
        QVERIFY(qAbs(r.offset - 0.0) < 0.01);

        // Middle of first track
        r = AudioEngine::trackForPosition(tracks, 1800.0);
        QCOMPARE(r.trackIndex, 0);
        QVERIFY(qAbs(r.offset - 1800.0) < 0.01);

        // Exact boundary of second track
        r = AudioEngine::trackForPosition(tracks, 3600.0);
        QCOMPARE(r.trackIndex, 1);
        QVERIFY(qAbs(r.offset - 0.0) < 0.01);

        // Middle of third track
        r = AudioEngine::trackForPosition(tracks, 7500.0);
        QCOMPARE(r.trackIndex, 2);
        QVERIFY(qAbs(r.offset - 1500.0) < 0.01);

        // Beyond last track -> last track, clamped
        r = AudioEngine::trackForPosition(tracks, 99999.0);
        QCOMPARE(r.trackIndex, 2);
    }

    void findChapterForPosition()
    {
        QVector<Chapter> chapters;
        chapters.append({0, 0.0, 1800.0, "Ch 1"});
        chapters.append({1, 1800.0, 3600.0, "Ch 2"});
        chapters.append({2, 3600.0, 6000.0, "Ch 3"});

        QCOMPARE(AudioEngine::chapterForPosition(chapters, 0.0), 0);
        QCOMPARE(AudioEngine::chapterForPosition(chapters, 900.0), 0);
        QCOMPARE(AudioEngine::chapterForPosition(chapters, 1800.0), 1);
        QCOMPARE(AudioEngine::chapterForPosition(chapters, 5000.0), 2);
    }

    void nextPrevChapter()
    {
        QVector<Chapter> chapters;
        chapters.append({0, 0.0, 1800.0, "Ch 1"});
        chapters.append({1, 1800.0, 3600.0, "Ch 2"});
        chapters.append({2, 3600.0, 6000.0, "Ch 3"});

        // Next from ch 0 -> start of ch 1
        QVERIFY(qAbs(AudioEngine::nextChapterPosition(chapters, 900.0) - 1800.0) < 0.01);
        // Next from ch 2 -> returns -1 (no next)
        QVERIFY(AudioEngine::nextChapterPosition(chapters, 5000.0) < 0);

        // Prev from ch 2 -> start of ch 1
        QVERIFY(qAbs(AudioEngine::prevChapterPosition(chapters, 4000.0) - 3600.0) < 0.01);
        // Prev from ch 0 -> returns 0 (start of book)
        QVERIFY(qAbs(AudioEngine::prevChapterPosition(chapters, 500.0) - 0.0) < 0.01);
    }

    void absolutePositionCalculation()
    {
        QVector<AudioTrack> tracks;
        tracks.append({0, 0.0, 3600.0, "/t0", "audio/mpeg"});
        tracks.append({1, 3600.0, 2400.0, "/t1", "audio/mpeg"});

        // Track 0 at offset 500 -> absolute 500
        QVERIFY(qAbs(AudioEngine::absolutePosition(tracks, 0, 500.0) - 500.0) < 0.01);
        // Track 1 at offset 200 -> absolute 3800
        QVERIFY(qAbs(AudioEngine::absolutePosition(tracks, 1, 200.0) - 3800.0) < 0.01);
    }
};

QTEST_MAIN(TestAudioEngine)
#include "test_audioengine.moc"
```

Add to `tests/CMakeLists.txt`:

```cmake
add_qt_test(test_audioengine test_audioengine.cpp
    ${CMAKE_SOURCE_DIR}/src/AudioEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/ApiClient.cpp)
```

- [ ] **Step 2: Run test to verify it fails**

Expected: compile error — `AudioEngine.h` not found.

- [ ] **Step 3: Implement AudioEngine**

`src/AudioEngine.h`:

```cpp
#pragma once

#include <QObject>
#include <QMediaPlayer>
#include <QTimer>
#include <QVector>
#include "ApiClient.h"

struct TrackPosition {
    int trackIndex = 0;
    double offset = 0;
};

class AudioEngine : public QObject
{
    Q_OBJECT
public:
    explicit AudioEngine(QObject *parent, ApiClient *api);

    // Pure logic — static for testability
    static TrackPosition trackForPosition(const QVector<AudioTrack> &tracks,
                                          double absoluteTime);
    static int chapterForPosition(const QVector<Chapter> &chapters,
                                  double absoluteTime);
    static double nextChapterPosition(const QVector<Chapter> &chapters,
                                      double currentTime);
    static double prevChapterPosition(const QVector<Chapter> &chapters,
                                      double currentTime);
    static double absolutePosition(const QVector<AudioTrack> &tracks,
                                   int trackIndex, double offset);

    // Playback control
    void loadSession(const PlaybackSession &session);
    void play();
    void pause();
    void togglePlayPause();
    void seekAbsolute(double absoluteTime);
    void seekRelative(double deltaSec);
    void nextChapter();
    void prevChapter();
    void stop();

    // State
    bool isPlaying() const;
    double currentAbsoluteTime() const;
    double totalDuration() const;
    int currentChapterIndex() const;
    QString currentChapterTitle() const;
    int chapterCount() const;
    QString sessionId() const;
    QVector<Chapter> chapters() const;
    QVector<AudioTrack> tracks() const;

signals:
    void positionChanged(double absoluteTime);
    void playingChanged(bool playing);
    void chapterChanged(int chapterIndex, const QString &title);
    void trackChanged(int trackIndex);
    void playbackFinished();
    void errorOccurred(const QString &message);

private slots:
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void onPlayerPositionChanged(qint64 posMs);
    void onPlayerError(QMediaPlayer::Error error);

private:
    void loadTrack(int trackIndex, double offsetInTrack);

    ApiClient *m_api;
    QMediaPlayer *m_player;

    PlaybackSession m_session;
    int m_currentTrackIndex = 0;
    bool m_seekPending = false;
    double m_pendingSeekOffset = 0;
    int m_lastChapterIndex = -1;
};
```

`src/AudioEngine.cpp`:

```cpp
#include "AudioEngine.h"
#include <QUrl>
#include <algorithm>

AudioEngine::AudioEngine(QObject *parent, ApiClient *api)
    : QObject(parent)
    , m_api(api)
    , m_player(new QMediaPlayer(this))
{
    connect(m_player, &QMediaPlayer::mediaStatusChanged,
            this, &AudioEngine::onMediaStatusChanged);
    connect(m_player, &QMediaPlayer::positionChanged,
            this, &AudioEngine::onPlayerPositionChanged);
    connect(m_player,
            static_cast<void (QMediaPlayer::*)(QMediaPlayer::Error)>(
                &QMediaPlayer::error),
            this, &AudioEngine::onPlayerError);
    connect(m_player, &QMediaPlayer::stateChanged,
            this, [this](QMediaPlayer::State state) {
        emit playingChanged(state == QMediaPlayer::PlayingState);
    });
}

// --- Static helpers ---

TrackPosition AudioEngine::trackForPosition(const QVector<AudioTrack> &tracks,
                                             double absoluteTime)
{
    TrackPosition pos;
    if (tracks.isEmpty())
        return pos;

    for (int i = 0; i < tracks.size(); ++i) {
        double trackEnd = tracks[i].startOffset + tracks[i].duration;
        if (absoluteTime < trackEnd || i == tracks.size() - 1) {
            pos.trackIndex = i;
            pos.offset = absoluteTime - tracks[i].startOffset;
            if (pos.offset < 0) pos.offset = 0;
            return pos;
        }
    }
    pos.trackIndex = tracks.size() - 1;
    pos.offset = absoluteTime - tracks.last().startOffset;
    return pos;
}

int AudioEngine::chapterForPosition(const QVector<Chapter> &chapters,
                                     double absoluteTime)
{
    for (int i = chapters.size() - 1; i >= 0; --i) {
        if (absoluteTime >= chapters[i].start)
            return i;
    }
    return 0;
}

double AudioEngine::nextChapterPosition(const QVector<Chapter> &chapters,
                                         double currentTime)
{
    int current = chapterForPosition(chapters, currentTime);
    if (current + 1 < chapters.size())
        return chapters[current + 1].start;
    return -1;
}

double AudioEngine::prevChapterPosition(const QVector<Chapter> &chapters,
                                         double currentTime)
{
    int current = chapterForPosition(chapters, currentTime);
    if (current > 0)
        return chapters[current].start;
    return 0;
}

double AudioEngine::absolutePosition(const QVector<AudioTrack> &tracks,
                                      int trackIndex, double offset)
{
    if (trackIndex < 0 || trackIndex >= tracks.size())
        return 0;
    return tracks[trackIndex].startOffset + offset;
}

// --- Playback ---

void AudioEngine::loadSession(const PlaybackSession &session)
{
    m_player->stop();
    m_session = session;
    m_currentTrackIndex = 0;
    m_lastChapterIndex = -1;

    if (session.audioTracks.isEmpty()) {
        emit errorOccurred("No audio tracks in session");
        return;
    }

    auto tp = trackForPosition(session.audioTracks, session.currentTime);
    loadTrack(tp.trackIndex, tp.offset);
}

void AudioEngine::loadTrack(int trackIndex, double offsetInTrack)
{
    if (trackIndex < 0 || trackIndex >= m_session.audioTracks.size())
        return;

    m_currentTrackIndex = trackIndex;
    const auto &track = m_session.audioTracks[trackIndex];
    QString url = m_api->streamUrl(track.contentUrl);

    m_seekPending = offsetInTrack > 0.5;
    m_pendingSeekOffset = offsetInTrack;

    m_player->setMedia(QUrl(url));
    emit trackChanged(trackIndex);
}

void AudioEngine::play()
{
    m_player->play();
}

void AudioEngine::pause()
{
    m_player->pause();
}

void AudioEngine::togglePlayPause()
{
    if (m_player->state() == QMediaPlayer::PlayingState)
        pause();
    else
        play();
}

void AudioEngine::seekAbsolute(double absoluteTime)
{
    if (m_session.audioTracks.isEmpty())
        return;

    auto tp = trackForPosition(m_session.audioTracks, absoluteTime);
    if (tp.trackIndex == m_currentTrackIndex) {
        m_player->setPosition(static_cast<qint64>(tp.offset * 1000));
    } else {
        bool wasPlaying = isPlaying();
        loadTrack(tp.trackIndex, tp.offset);
        if (wasPlaying)
            play();
    }
}

void AudioEngine::seekRelative(double deltaSec)
{
    seekAbsolute(currentAbsoluteTime() + deltaSec);
}

void AudioEngine::nextChapter()
{
    double pos = nextChapterPosition(m_session.chapters, currentAbsoluteTime());
    if (pos >= 0)
        seekAbsolute(pos);
}

void AudioEngine::prevChapter()
{
    double pos = prevChapterPosition(m_session.chapters, currentAbsoluteTime());
    seekAbsolute(pos);
}

void AudioEngine::stop()
{
    m_player->stop();
    m_session = PlaybackSession();
}

bool AudioEngine::isPlaying() const
{
    return m_player->state() == QMediaPlayer::PlayingState;
}

double AudioEngine::currentAbsoluteTime() const
{
    double trackOffset = m_player->position() / 1000.0;
    return absolutePosition(m_session.audioTracks, m_currentTrackIndex,
                            trackOffset);
}

double AudioEngine::totalDuration() const
{
    return m_session.duration;
}

int AudioEngine::currentChapterIndex() const
{
    return chapterForPosition(m_session.chapters, currentAbsoluteTime());
}

QString AudioEngine::currentChapterTitle() const
{
    int idx = currentChapterIndex();
    if (idx >= 0 && idx < m_session.chapters.size())
        return m_session.chapters[idx].title;
    return {};
}

int AudioEngine::chapterCount() const
{
    return m_session.chapters.size();
}

QString AudioEngine::sessionId() const
{
    return m_session.id;
}

QVector<Chapter> AudioEngine::chapters() const
{
    return m_session.chapters;
}

QVector<AudioTrack> AudioEngine::tracks() const
{
    return m_session.audioTracks;
}

// --- Slots ---

void AudioEngine::onMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    if (status == QMediaPlayer::LoadedMedia ||
        status == QMediaPlayer::BufferedMedia) {
        if (m_seekPending) {
            m_seekPending = false;
            m_player->setPosition(
                static_cast<qint64>(m_pendingSeekOffset * 1000));
        }
        if (m_player->state() != QMediaPlayer::PlayingState)
            play();
    } else if (status == QMediaPlayer::EndOfMedia) {
        // Advance to next track
        if (m_currentTrackIndex + 1 < m_session.audioTracks.size()) {
            loadTrack(m_currentTrackIndex + 1, 0);
        } else {
            emit playbackFinished();
        }
    }
}

void AudioEngine::onPlayerPositionChanged(qint64 posMs)
{
    double absTime = absolutePosition(m_session.audioTracks,
                                       m_currentTrackIndex, posMs / 1000.0);
    emit positionChanged(absTime);

    int chapIdx = chapterForPosition(m_session.chapters, absTime);
    if (chapIdx != m_lastChapterIndex) {
        m_lastChapterIndex = chapIdx;
        QString title = (chapIdx >= 0 && chapIdx < m_session.chapters.size())
                            ? m_session.chapters[chapIdx].title
                            : QString();
        emit chapterChanged(chapIdx, title);
    }
}

void AudioEngine::onPlayerError(QMediaPlayer::Error error)
{
    Q_UNUSED(error)
    emit errorOccurred(m_player->errorString());
}
```

- [ ] **Step 4: Add to CMakeLists.txt, run tests**

Add `src/AudioEngine.cpp` to root `CMakeLists.txt` `add_executable`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu) && ctest --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

```bash
git add src/AudioEngine.h src/AudioEngine.cpp tests/test_audioengine.cpp tests/CMakeLists.txt CMakeLists.txt
git commit -m "feat: AudioEngine with multi-track playback and chapter navigation"
```

---

## Task 6: ProgressSync

**Files:**
- Create: `src/ProgressSync.h`
- Create: `src/ProgressSync.cpp`

- [ ] **Step 1: Implement ProgressSync**

`src/ProgressSync.h`:

```cpp
#pragma once

#include <QObject>
#include <QTimer>
#include <QElapsedTimer>

class ApiClient;
class AudioEngine;

class ProgressSync : public QObject
{
    Q_OBJECT
public:
    explicit ProgressSync(QObject *parent, ApiClient *api,
                          AudioEngine *engine);

    void start();
    void stop();
    void syncNow();
    void closeCurrentSession();

private slots:
    void onSyncTimer();

private:
    ApiClient *m_api;
    AudioEngine *m_engine;
    QTimer m_syncTimer;
    QElapsedTimer m_listenTimer;
    double m_lastSyncTime = 0;
};
```

`src/ProgressSync.cpp`:

```cpp
#include "ProgressSync.h"
#include "ApiClient.h"
#include "AudioEngine.h"

ProgressSync::ProgressSync(QObject *parent, ApiClient *api,
                           AudioEngine *engine)
    : QObject(parent)
    , m_api(api)
    , m_engine(engine)
{
    m_syncTimer.setInterval(60000); // 60 seconds
    connect(&m_syncTimer, &QTimer::timeout, this, &ProgressSync::onSyncTimer);
}

void ProgressSync::start()
{
    m_lastSyncTime = 0;
    m_listenTimer.start();
    m_syncTimer.start();
}

void ProgressSync::stop()
{
    m_syncTimer.stop();
}

void ProgressSync::syncNow()
{
    onSyncTimer();
}

void ProgressSync::closeCurrentSession()
{
    QString sessionId = m_engine->sessionId();
    if (sessionId.isEmpty())
        return;

    double currentTime = m_engine->currentAbsoluteTime();
    double listened = m_listenTimer.elapsed() / 1000.0 - m_lastSyncTime;
    if (listened < 0) listened = 0;
    double duration = m_engine->totalDuration();

    m_api->closeSession(sessionId, currentTime, listened, duration);
    stop();
}

void ProgressSync::onSyncTimer()
{
    QString sessionId = m_engine->sessionId();
    if (sessionId.isEmpty() || !m_engine->isPlaying())
        return;

    double currentTime = m_engine->currentAbsoluteTime();
    double elapsed = m_listenTimer.elapsed() / 1000.0;
    double listened = elapsed - m_lastSyncTime;
    if (listened < 0) listened = 0;
    m_lastSyncTime = elapsed;
    double duration = m_engine->totalDuration();

    m_api->syncProgress(sessionId, currentTime, listened, duration);
}
```

- [ ] **Step 2: Add to CMakeLists.txt, build**

Add `src/ProgressSync.cpp` to root `CMakeLists.txt`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu)
```

Expected: compiles clean.

- [ ] **Step 3: Commit**

```bash
git add src/ProgressSync.h src/ProgressSync.cpp CMakeLists.txt
git commit -m "feat: ProgressSync polls server every 60s during playback"
```

---

## Task 7: CoverCache

**Files:**
- Create: `src/CoverCache.h`
- Create: `src/CoverCache.cpp`
- Create: `tests/test_covercache.cpp`

- [ ] **Step 1: Write failing test**

`tests/test_covercache.cpp`:

```cpp
#include <QtTest>
#include <QTemporaryDir>
#include <QPixmap>
#include <QFile>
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

        // Create a small test pixmap
        QPixmap px(80, 80);
        px.fill(Qt::red);
        QByteArray data;
        QBuffer buf(&data);
        buf.open(QIODevice::WriteOnly);
        px.save(&buf, "PNG");

        cache.storeCover("item123", data);

        // File should exist on disk
        QVERIFY(QFile::exists(dir.path() + "/item123.jpg"));

        // Should return from cache
        QPixmap result = cache.getCover("item123");
        QVERIFY(!result.isNull());
        QCOMPARE(result.width(), 80);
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
```

Add to `tests/CMakeLists.txt`:

```cmake
add_qt_test(test_covercache test_covercache.cpp
    ${CMAKE_SOURCE_DIR}/src/CoverCache.cpp)
```

- [ ] **Step 2: Run test to verify it fails**

Expected: compile error — `CoverCache.h` not found.

- [ ] **Step 3: Implement CoverCache**

`src/CoverCache.h`:

```cpp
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
```

`src/CoverCache.cpp`:

```cpp
#include "CoverCache.h"
#include <QDir>
#include <QFile>
#include <QPainter>
#include <QStandardPaths>
#include <QBuffer>

CoverCache::CoverCache(const QString &cacheDir)
    : m_cacheDir(cacheDir)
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
    // Check in-memory cache first
    QPixmap px;
    QString key = "cover_" + itemId;
    if (QPixmapCache::find(key, &px))
        return px;

    // Check disk cache
    QString path = pathFor(itemId);
    if (!QFile::exists(path))
        return {};

    if (px.load(path)) {
        QPixmapCache::insert(key, px);
        return px;
    }
    return {};
}

void CoverCache::storeCover(const QString &itemId, const QByteArray &data)
{
    if (data.isEmpty())
        return;

    QPixmap px;
    if (!px.loadFromData(data))
        return;

    // Scale to 80x80 for grid thumbnails
    if (px.width() > 160 || px.height() > 160)
        px = px.scaled(160, 160, Qt::KeepAspectRatio,
                       Qt::SmoothTransformation);

    // Save to disk
    px.save(pathFor(itemId), "JPEG", 85);

    // Cache in memory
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
```

- [ ] **Step 4: Add to CMakeLists.txt, run tests**

Add `src/CoverCache.cpp` to root `CMakeLists.txt`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu) && ctest --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

```bash
git add src/CoverCache.h src/CoverCache.cpp tests/test_covercache.cpp tests/CMakeLists.txt CMakeLists.txt
git commit -m "feat: CoverCache with disk + memory caching and placeholder generation"
```

---

## Task 8: LibraryModel

**Files:**
- Create: `src/LibraryModel.h`
- Create: `src/LibraryModel.cpp`
- Create: `tests/test_librarymodel.cpp`

- [ ] **Step 1: Write failing test**

`tests/test_librarymodel.cpp`:

```cpp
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

        QCOMPARE(model.data(model.index(0), LibraryModel::TitleRole).toString(),
                 QString("Book One"));
        QCOMPARE(model.data(model.index(0), LibraryModel::AuthorRole).toString(),
                 QString("Author A"));
        QCOMPARE(model.data(model.index(0), LibraryModel::MediaTypeRole).toString(),
                 QString("book"));
        QCOMPARE(model.data(model.index(0), LibraryModel::ItemIdRole).toString(),
                 QString("id1"));

        QCOMPARE(model.data(model.index(1), LibraryModel::TitleRole).toString(),
                 QString("Podcast X"));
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
        QCOMPARE(model.data(model.index(1), LibraryModel::TitleRole).toString(),
                 QString("Book Two"));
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

        QCOMPARE(model.data(model.index(0), LibraryModel::HasProgressRole).toBool(),
                 true);
        double pct = model.data(model.index(0), LibraryModel::ProgressPercentRole).toDouble();
        QVERIFY(qAbs(pct - (1234.5 / 5000.0)) < 0.01);
    }
};

QTEST_MAIN(TestLibraryModel)
#include "test_librarymodel.moc"
```

Add to `tests/CMakeLists.txt`:

```cmake
add_qt_test(test_librarymodel test_librarymodel.cpp
    ${CMAKE_SOURCE_DIR}/src/LibraryModel.cpp
    ${CMAKE_SOURCE_DIR}/src/ApiClient.cpp)
```

- [ ] **Step 2: Run test to verify it fails**

Expected: compile error.

- [ ] **Step 3: Implement LibraryModel**

`src/LibraryModel.h`:

```cpp
#pragma once

#include <QAbstractListModel>
#include <QVector>
#include <QHash>
#include "ApiClient.h"

class LibraryModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles {
        ItemIdRole = Qt::UserRole + 1,
        TitleRole,
        AuthorRole,
        MediaTypeRole,
        HasCoverRole,
        HasProgressRole,
        ProgressPercentRole,
    };

    explicit LibraryModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index,
                  int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setItems(const QVector<LibraryItem> &items);
    void appendItems(const QVector<LibraryItem> &items);
    void clear();
    void setProgress(const QVector<MediaProgress> &progress);

    QString itemIdAt(int row) const;

private:
    QVector<LibraryItem> m_items;
    QHash<QString, MediaProgress> m_progress; // keyed by libraryItemId
};
```

`src/LibraryModel.cpp`:

```cpp
#include "LibraryModel.h"

LibraryModel::LibraryModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int LibraryModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_items.size();
}

QVariant LibraryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};

    const auto &item = m_items[index.row()];
    switch (role) {
    case Qt::DisplayRole:
    case TitleRole:
        return item.title;
    case AuthorRole:
        return item.author;
    case MediaTypeRole:
        return item.mediaType;
    case ItemIdRole:
        return item.id;
    case HasCoverRole:
        return item.hasCover;
    case HasProgressRole: {
        auto it = m_progress.find(item.id);
        return it != m_progress.end() && it->currentTime > 0;
    }
    case ProgressPercentRole: {
        auto it = m_progress.find(item.id);
        if (it != m_progress.end() && it->duration > 0)
            return it->currentTime / it->duration;
        return 0.0;
    }
    }
    return {};
}

QHash<int, QByteArray> LibraryModel::roleNames() const
{
    return {
        {TitleRole, "title"},
        {AuthorRole, "author"},
        {MediaTypeRole, "mediaType"},
        {ItemIdRole, "itemId"},
        {HasCoverRole, "hasCover"},
        {HasProgressRole, "hasProgress"},
        {ProgressPercentRole, "progressPercent"},
    };
}

void LibraryModel::setItems(const QVector<LibraryItem> &items)
{
    beginResetModel();
    m_items = items;
    endResetModel();
}

void LibraryModel::appendItems(const QVector<LibraryItem> &items)
{
    if (items.isEmpty())
        return;
    beginInsertRows(QModelIndex(), m_items.size(),
                    m_items.size() + items.size() - 1);
    m_items.append(items);
    endInsertRows();
}

void LibraryModel::clear()
{
    beginResetModel();
    m_items.clear();
    endResetModel();
}

void LibraryModel::setProgress(const QVector<MediaProgress> &progress)
{
    m_progress.clear();
    for (const auto &p : progress)
        m_progress[p.libraryItemId] = p;

    if (!m_items.isEmpty())
        emit dataChanged(index(0), index(m_items.size() - 1),
                         {HasProgressRole, ProgressPercentRole});
}

QString LibraryModel::itemIdAt(int row) const
{
    if (row >= 0 && row < m_items.size())
        return m_items[row].id;
    return {};
}
```

- [ ] **Step 4: Add to CMakeLists.txt, run tests**

Add `src/LibraryModel.cpp` to root `CMakeLists.txt`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu) && ctest --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

```bash
git add src/LibraryModel.h src/LibraryModel.cpp tests/test_librarymodel.cpp tests/CMakeLists.txt CMakeLists.txt
git commit -m "feat: LibraryModel with pagination, progress tracking, and custom roles"
```

---

## Task 9: BookmarkManager

**Files:**
- Create: `src/BookmarkManager.h`
- Create: `src/BookmarkManager.cpp`
- Create: `tests/test_bookmarkmanager.cpp`

- [ ] **Step 1: Write failing test**

`tests/test_bookmarkmanager.cpp`:

```cpp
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
        QString path = dir.path() + "/bookmarks.json";
        BookmarkManager mgr(path);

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

        // Reload from disk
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
```

Add to `tests/CMakeLists.txt`:

```cmake
add_qt_test(test_bookmarkmanager test_bookmarkmanager.cpp
    ${CMAKE_SOURCE_DIR}/src/BookmarkManager.cpp)
```

- [ ] **Step 2: Run test to verify it fails**

Expected: compile error.

- [ ] **Step 3: Implement BookmarkManager**

`src/BookmarkManager.h`:

```cpp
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
    void addBookmark(const QString &libraryItemId, double position,
                     const QString &title);
    void removeBookmark(const QString &libraryItemId,
                        const QDateTime &createdAt);
    void updateBookmarkTitle(const QString &libraryItemId,
                             const QDateTime &createdAt,
                             const QString &newTitle);

    static QString defaultPath();

private:
    void load();
    void save();

    QString m_filePath;
    QVector<Bookmark> m_bookmarks;
};
```

`src/BookmarkManager.cpp`:

```cpp
#include "BookmarkManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>

BookmarkManager::BookmarkManager(const QString &filePath)
    : m_filePath(filePath)
{
    load();
}

void BookmarkManager::load()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonArray arr = QJsonDocument::fromJson(file.readAll()).array();
    for (const auto &v : arr) {
        QJsonObject obj = v.toObject();
        Bookmark bm;
        bm.libraryItemId = obj["libraryItemId"].toString();
        bm.position = obj["position"].toDouble();
        bm.title = obj["title"].toString();
        bm.createdAt = QDateTime::fromString(obj["createdAt"].toString(),
                                              Qt::ISODate);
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
        obj["createdAt"] = bm.createdAt.toString(Qt::ISODate);
        arr.append(obj);
    }

    QFile file(m_filePath);
    if (file.open(QIODevice::WriteOnly))
        file.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

QVector<Bookmark> BookmarkManager::bookmarksFor(
    const QString &libraryItemId) const
{
    QVector<Bookmark> result;
    for (const auto &bm : m_bookmarks) {
        if (bm.libraryItemId == libraryItemId)
            result.append(bm);
    }
    return result;
}

void BookmarkManager::addBookmark(const QString &libraryItemId,
                                   double position, const QString &title)
{
    Bookmark bm;
    bm.libraryItemId = libraryItemId;
    bm.position = position;
    bm.title = title;
    bm.createdAt = QDateTime::currentDateTimeUtc();
    m_bookmarks.append(bm);
    save();
}

void BookmarkManager::removeBookmark(const QString &libraryItemId,
                                      const QDateTime &createdAt)
{
    m_bookmarks.erase(
        std::remove_if(m_bookmarks.begin(), m_bookmarks.end(),
                        [&](const Bookmark &bm) {
                            return bm.libraryItemId == libraryItemId
                                   && bm.createdAt == createdAt;
                        }),
        m_bookmarks.end());
    save();
}

void BookmarkManager::updateBookmarkTitle(const QString &libraryItemId,
                                           const QDateTime &createdAt,
                                           const QString &newTitle)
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
```

- [ ] **Step 4: Add to CMakeLists.txt, run tests**

Add `src/BookmarkManager.cpp` to root `CMakeLists.txt`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu) && ctest --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

```bash
git add src/BookmarkManager.h src/BookmarkManager.cpp tests/test_bookmarkmanager.cpp tests/CMakeLists.txt CMakeLists.txt
git commit -m "feat: BookmarkManager with JSON persistence and CRUD operations"
```

---

## Task 10: LibraryView (Grid with Custom Delegate)

**Files:**
- Create: `src/LibraryView.h`
- Create: `src/LibraryView.cpp`

- [ ] **Step 1: Implement LibraryItemDelegate and LibraryView**

`src/LibraryView.h`:

```cpp
#pragma once

#include <QListView>
#include <QStyledItemDelegate>
#include "LibraryModel.h"
#include "CoverCache.h"

class LibraryItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit LibraryItemDelegate(CoverCache *cache, QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;

private:
    CoverCache *m_cache;
};

class LibraryView : public QListView
{
    Q_OBJECT
public:
    explicit LibraryView(CoverCache *cache, QWidget *parent = nullptr);

signals:
    void itemActivated(const QString &itemId);
    void nearBottom();

protected:
    void scrollContentsBy(int dx, int dy) override;

private:
    void checkScrollPosition();
};
```

`src/LibraryView.cpp`:

```cpp
#include "LibraryView.h"
#include "Theme.h"
#include <QPainter>
#include <QScrollBar>

// --- Delegate ---

LibraryItemDelegate::LibraryItemDelegate(CoverCache *cache, QObject *parent)
    : QStyledItemDelegate(parent)
    , m_cache(cache)
{
}

QSize LibraryItemDelegate::sizeHint(const QStyleOptionViewItem &option,
                                     const QModelIndex &index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)
    return QSize(190, 130);
}

void LibraryItemDelegate::paint(QPainter *painter,
                                 const QStyleOptionViewItem &option,
                                 const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QRect rect = option.rect;

    // Background
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(rect, QColor(Theme::SurfaceHover));
        painter->fillRect(QRect(rect.left(), rect.top(), 2, rect.height()),
                          QColor(Theme::Accent));
    } else if (option.state & QStyle::State_MouseOver) {
        painter->fillRect(rect, QColor(Theme::SurfaceHover));
    }

    // Cover art (centered, 80x80)
    int coverSize = 80;
    int coverX = rect.left() + (rect.width() - coverSize) / 2;
    int coverY = rect.top() + 4;

    QString itemId = index.data(LibraryModel::ItemIdRole).toString();
    QPixmap cover = m_cache->getCover(itemId);
    if (cover.isNull()) {
        QString title = index.data(LibraryModel::TitleRole).toString();
        cover = CoverCache::placeholder(title, coverSize);
    }

    QRect coverRect(coverX, coverY, coverSize, coverSize);
    painter->drawPixmap(coverRect,
                        cover.scaled(coverSize, coverSize,
                                     Qt::KeepAspectRatio,
                                     Qt::SmoothTransformation));

    // Progress bar at bottom of cover
    bool hasProgress = index.data(LibraryModel::HasProgressRole).toBool();
    if (hasProgress) {
        double pct = index.data(LibraryModel::ProgressPercentRole).toDouble();
        int barWidth = static_cast<int>(coverSize * pct);
        painter->fillRect(QRect(coverX, coverY + coverSize - 2,
                                barWidth, 2),
                          QColor(Theme::Accent));
    }

    // POD badge for podcasts
    QString mediaType = index.data(LibraryModel::MediaTypeRole).toString();
    if (mediaType == "podcast") {
        QFont badgeFont = painter->font();
        badgeFont.setPixelSize(8);
        badgeFont.setBold(true);
        painter->setFont(badgeFont);
        QRect badgeRect(coverX + coverSize - 26, coverY + 2, 24, 12);
        painter->fillRect(badgeRect, QColor(Theme::Accent));
        painter->setPen(QColor(Theme::Base));
        painter->drawText(badgeRect, Qt::AlignCenter, "POD");
    }

    // Title
    QFont titleFont = painter->font();
    titleFont.setPixelSize(Theme::FontNormal);
    titleFont.setBold(true);
    painter->setFont(titleFont);
    painter->setPen(QColor(Theme::TextPrimary));

    QRect titleRect(rect.left() + 4, coverY + coverSize + 4,
                    rect.width() - 8, 16);
    QString title = index.data(LibraryModel::TitleRole).toString();
    QString elidedTitle = painter->fontMetrics().elidedText(
        title, Qt::ElideRight, titleRect.width());
    painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter,
                      elidedTitle);

    // Author
    QFont authorFont = painter->font();
    authorFont.setPixelSize(Theme::FontSmall);
    authorFont.setBold(false);
    painter->setFont(authorFont);
    painter->setPen(QColor(Theme::TextSecondary));

    QRect authorRect(rect.left() + 4, titleRect.bottom() + 1,
                     rect.width() - 8, 14);
    QString author = index.data(LibraryModel::AuthorRole).toString();
    QString elidedAuthor = painter->fontMetrics().elidedText(
        author, Qt::ElideRight, authorRect.width());
    painter->drawText(authorRect, Qt::AlignLeft | Qt::AlignVCenter,
                      elidedAuthor);

    painter->restore();
}

// --- View ---

LibraryView::LibraryView(CoverCache *cache, QWidget *parent)
    : QListView(parent)
{
    setItemDelegate(new LibraryItemDelegate(cache, this));
    setViewMode(QListView::IconMode);
    setResizeMode(QListView::Adjust);
    setGridSize(QSize(190, 130));
    setSpacing(8);
    setUniformItemSizes(true);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setMovement(QListView::Static);
    setWrapping(true);
    setFlow(QListView::LeftToRight);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    connect(this, &QListView::clicked, this, [this](const QModelIndex &idx) {
        QString itemId = idx.data(LibraryModel::ItemIdRole).toString();
        if (!itemId.isEmpty())
            emit itemActivated(itemId);
    });
}

void LibraryView::scrollContentsBy(int dx, int dy)
{
    QListView::scrollContentsBy(dx, dy);
    checkScrollPosition();
}

void LibraryView::checkScrollPosition()
{
    QScrollBar *sb = verticalScrollBar();
    if (sb && sb->value() > sb->maximum() - 200)
        emit nearBottom();
}
```

- [ ] **Step 2: Add to CMakeLists.txt, build**

Add `src/LibraryView.cpp` to root `CMakeLists.txt`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu)
```

Expected: compiles clean.

- [ ] **Step 3: Commit**

```bash
git add src/LibraryView.h src/LibraryView.cpp CMakeLists.txt
git commit -m "feat: LibraryView grid with custom delegate, covers, progress bars"
```

---

## Task 11: PlayerBar

**Files:**
- Create: `src/PlayerBar.h`
- Create: `src/PlayerBar.cpp`

- [ ] **Step 1: Implement PlayerBar**

`src/PlayerBar.h`:

```cpp
#pragma once

#include <QWidget>
#include <QPushButton>
#include <QSlider>
#include <QLabel>

class AudioEngine;

class PlayerBar : public QWidget
{
    Q_OBJECT
public:
    explicit PlayerBar(AudioEngine *engine, QWidget *parent = nullptr);

    void setVisible(bool visible) override;

signals:
    void bookmarkRequested();

public slots:
    void onPositionChanged(double absoluteTime);
    void onPlayingChanged(bool playing);
    void onChapterChanged(int chapterIndex, const QString &title);

private:
    void setupUi();
    QString formatTime(double seconds) const;

    AudioEngine *m_engine;
    QPushButton *m_prevBtn;
    QPushButton *m_playPauseBtn;
    QPushButton *m_nextBtn;
    QSlider *m_seekSlider;
    QLabel *m_timeLabel;
    QLabel *m_chapterLabel;
    QLabel *m_chapterCountLabel;
    QPushButton *m_bookmarkBtn;

    bool m_sliderDragging = false;
};
```

`src/PlayerBar.cpp`:

```cpp
#include "PlayerBar.h"
#include "AudioEngine.h"
#include "Theme.h"
#include <QHBoxLayout>
#include <QVBoxLayout>

PlayerBar::PlayerBar(AudioEngine *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    setupUi();

    connect(engine, &AudioEngine::positionChanged,
            this, &PlayerBar::onPositionChanged);
    connect(engine, &AudioEngine::playingChanged,
            this, &PlayerBar::onPlayingChanged);
    connect(engine, &AudioEngine::chapterChanged,
            this, &PlayerBar::onChapterChanged);
}

void PlayerBar::setupUi()
{
    setFixedHeight(40);
    setStyleSheet(QString("background-color: %1;").arg(Theme::Surface));

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 0, 8, 0);
    mainLayout->setSpacing(0);

    // Top row: controls + slider + time
    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(4);

    m_prevBtn = new QPushButton(QString::fromUtf8("\u23EE"), this); // prev track symbol
    m_prevBtn->setFixedSize(20, 20);
    m_prevBtn->setFlat(true);
    m_prevBtn->setStyleSheet(QString("color: %1; border: none; font-size: 14px;")
                                 .arg(Theme::TextPrimary));
    connect(m_prevBtn, &QPushButton::clicked, m_engine, &AudioEngine::prevChapter);

    m_playPauseBtn = new QPushButton(QString::fromUtf8("\u25B6"), this); // play
    m_playPauseBtn->setFixedSize(28, 28);
    m_playPauseBtn->setStyleSheet(
        QString("background-color: %1; color: %2; border: none; "
                "border-radius: 14px; font-size: 16px; font-weight: bold;")
            .arg(Theme::Accent, Theme::Base));
    connect(m_playPauseBtn, &QPushButton::clicked,
            m_engine, &AudioEngine::togglePlayPause);

    m_nextBtn = new QPushButton(QString::fromUtf8("\u23ED"), this); // next track symbol
    m_nextBtn->setFixedSize(20, 20);
    m_nextBtn->setFlat(true);
    m_nextBtn->setStyleSheet(QString("color: %1; border: none; font-size: 14px;")
                                 .arg(Theme::TextPrimary));
    connect(m_nextBtn, &QPushButton::clicked, m_engine, &AudioEngine::nextChapter);

    m_seekSlider = new QSlider(Qt::Horizontal, this);
    m_seekSlider->setRange(0, 1000);
    connect(m_seekSlider, &QSlider::sliderPressed, this, [this]() {
        m_sliderDragging = true;
    });
    connect(m_seekSlider, &QSlider::sliderReleased, this, [this]() {
        m_sliderDragging = false;
        double fraction = m_seekSlider->value() / 1000.0;
        double target = fraction * m_engine->totalDuration();
        m_engine->seekAbsolute(target);
    });

    m_chapterCountLabel = new QLabel(this);
    m_chapterCountLabel->setStyleSheet(
        QString("color: %1; font-size: 10px;").arg(Theme::TextSecondary));

    m_timeLabel = new QLabel("0:00:00 / 0:00:00", this);
    m_timeLabel->setStyleSheet(
        QString("color: %1; font-size: 10px; font-family: monospace;")
            .arg(Theme::TextPrimary));

    topRow->addWidget(m_prevBtn);
    topRow->addWidget(m_playPauseBtn);
    topRow->addWidget(m_nextBtn);
    topRow->addSpacing(4);
    topRow->addWidget(m_seekSlider, 1);
    topRow->addWidget(m_chapterCountLabel);
    topRow->addWidget(m_timeLabel);

    // Bottom row: chapter title + bookmark
    auto *bottomRow = new QHBoxLayout;
    bottomRow->setSpacing(4);

    m_chapterLabel = new QLabel(this);
    m_chapterLabel->setStyleSheet(
        QString("color: %1; font-size: 11px; font-weight: bold;")
            .arg(Theme::TextPrimary));

    m_bookmarkBtn = new QPushButton(QString::fromUtf8("\u2606"), this); // star outline
    m_bookmarkBtn->setFixedSize(20, 20);
    m_bookmarkBtn->setFlat(true);
    m_bookmarkBtn->setStyleSheet(
        QString("color: %1; border: none; font-size: 14px;")
            .arg(Theme::TextSecondary));
    connect(m_bookmarkBtn, &QPushButton::clicked,
            this, &PlayerBar::bookmarkRequested);

    bottomRow->addWidget(m_chapterLabel, 1);
    bottomRow->addWidget(m_bookmarkBtn);

    mainLayout->addLayout(topRow);
    mainLayout->addLayout(bottomRow);
}

void PlayerBar::onPositionChanged(double absoluteTime)
{
    if (!m_sliderDragging && m_engine->totalDuration() > 0) {
        int pos = static_cast<int>(
            (absoluteTime / m_engine->totalDuration()) * 1000);
        m_seekSlider->setValue(pos);
    }

    m_timeLabel->setText(formatTime(absoluteTime) + " / "
                         + formatTime(m_engine->totalDuration()));
}

void PlayerBar::onPlayingChanged(bool playing)
{
    m_playPauseBtn->setText(playing ? QString::fromUtf8("\u23F8")   // pause
                                   : QString::fromUtf8("\u25B6")); // play
}

void PlayerBar::onChapterChanged(int chapterIndex, const QString &title)
{
    m_chapterLabel->setText(title);
    m_chapterCountLabel->setText(
        QString("Ch %1/%2").arg(chapterIndex + 1)
            .arg(m_engine->chapterCount()));
}

QString PlayerBar::formatTime(double seconds) const
{
    int total = static_cast<int>(seconds);
    int h = total / 3600;
    int m = (total % 3600) / 60;
    int s = total % 60;
    return QString("%1:%2:%3")
        .arg(h)
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}

void PlayerBar::setVisible(bool visible)
{
    QWidget::setVisible(visible);
}
```

- [ ] **Step 2: Add to CMakeLists.txt, build**

Add `src/PlayerBar.cpp` to root `CMakeLists.txt`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu)
```

Expected: compiles clean.

- [ ] **Step 3: Commit**

```bash
git add src/PlayerBar.h src/PlayerBar.cpp CMakeLists.txt
git commit -m "feat: PlayerBar with transport controls, seek slider, chapter display"
```

---

## Task 12: ItemDetailView

**Files:**
- Create: `src/ItemDetailView.h`
- Create: `src/ItemDetailView.cpp`

- [ ] **Step 1: Implement ItemDetailView**

`src/ItemDetailView.h`:

```cpp
#pragma once

#include <QWidget>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include "ApiClient.h"
#include "CoverCache.h"

class ItemDetailView : public QWidget
{
    Q_OBJECT
public:
    explicit ItemDetailView(CoverCache *cache, QWidget *parent = nullptr);

    void showItem(const ItemDetail &detail,
                  const QVector<MediaProgress> &progress);
    void clear();

    QString currentItemId() const { return m_itemId; }

signals:
    void playRequested(const QString &itemId, const QString &episodeId);
    void chapterSeekRequested(double position);

private:
    void setupUi();
    void populateChapters(const ItemDetail &detail);
    void populateEpisodes(const ItemDetail &detail);
    QString formatDuration(double seconds) const;
    QString formatEpisodeBadge(const PodcastEpisode &ep) const;

    CoverCache *m_cache;
    QString m_itemId;
    QString m_mediaType;

    QLabel *m_coverLabel;
    QLabel *m_titleLabel;
    QLabel *m_authorLabel;
    QLabel *m_metaLabel;
    QPushButton *m_playBtn;
    QListWidget *m_listWidget;
};
```

`src/ItemDetailView.cpp`:

```cpp
#include "ItemDetailView.h"
#include "Theme.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScrollBar>

ItemDetailView::ItemDetailView(CoverCache *cache, QWidget *parent)
    : QWidget(parent)
    , m_cache(cache)
{
    setupUi();
}

void ItemDetailView::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 8, 12, 4);
    mainLayout->setSpacing(4);

    // Top section: cover + metadata side by side
    auto *topLayout = new QHBoxLayout;
    topLayout->setSpacing(12);

    m_coverLabel = new QLabel(this);
    m_coverLabel->setFixedSize(120, 120);
    m_coverLabel->setAlignment(Qt::AlignCenter);
    topLayout->addWidget(m_coverLabel);

    auto *infoLayout = new QVBoxLayout;
    infoLayout->setSpacing(4);

    m_titleLabel = new QLabel(this);
    m_titleLabel->setStyleSheet(
        QString("font-size: %1px; font-weight: bold; color: %2;")
            .arg(Theme::FontLarge).arg(Theme::TextPrimary));
    m_titleLabel->setWordWrap(true);

    m_authorLabel = new QLabel(this);
    m_authorLabel->setStyleSheet(
        QString("font-size: %1px; color: %2;")
            .arg(Theme::FontMedium).arg(Theme::TextSecondary));

    m_metaLabel = new QLabel(this);
    m_metaLabel->setStyleSheet(
        QString("font-size: %1px; color: %2;")
            .arg(Theme::FontMedium).arg(Theme::TextSecondary));

    m_playBtn = new QPushButton("Play", this);
    m_playBtn->setProperty("accent", true);
    m_playBtn->setFixedHeight(32);
    m_playBtn->setStyleSheet(
        QString("background-color: %1; color: %2; border: none; "
                "border-radius: 4px; font-weight: bold; font-size: 13px; "
                "padding: 0 20px;")
            .arg(Theme::Accent, Theme::Base));
    connect(m_playBtn, &QPushButton::clicked, this, [this]() {
        emit playRequested(m_itemId, QString());
    });

    infoLayout->addWidget(m_titleLabel);
    infoLayout->addWidget(m_authorLabel);
    infoLayout->addWidget(m_metaLabel);
    infoLayout->addWidget(m_playBtn);
    infoLayout->addStretch();

    topLayout->addLayout(infoLayout, 1);
    mainLayout->addLayout(topLayout);

    // Chapter/episode list
    m_listWidget = new QListWidget(this);
    m_listWidget->setStyleSheet(
        QString("QListWidget { background: %1; border: none; }"
                "QListWidget::item { padding: 4px 8px; color: %2; "
                "font-size: 11px; }"
                "QListWidget::item:hover { background: %3; }"
                "QListWidget::item:selected { background: %3; "
                "border-left: 2px solid %4; }")
            .arg(Theme::Base, Theme::TextPrimary,
                 Theme::SurfaceHover, Theme::Accent));
    mainLayout->addWidget(m_listWidget, 1);
}

void ItemDetailView::showItem(const ItemDetail &detail,
                               const QVector<MediaProgress> &progress)
{
    m_itemId = detail.id;
    m_mediaType = detail.mediaType;

    // Cover
    QPixmap cover = m_cache->getCover(detail.id);
    if (cover.isNull())
        cover = CoverCache::placeholder(detail.title, 120);
    m_coverLabel->setPixmap(
        cover.scaled(120, 120, Qt::KeepAspectRatio,
                     Qt::SmoothTransformation));

    // Text
    m_titleLabel->setText(detail.title);
    m_authorLabel->setText(detail.author);

    // Find resume position
    double resumeTime = 0;
    for (const auto &p : progress) {
        if (p.libraryItemId == detail.id) {
            resumeTime = p.currentTime;
            break;
        }
    }

    if (detail.mediaType == "podcast") {
        m_metaLabel->setText(
            QString("Episodes: %1").arg(detail.episodes.size()));
        m_playBtn->hide(); // play is per-episode for podcasts
        populateEpisodes(detail);
    } else {
        int chCount = detail.chapters.size();
        m_metaLabel->setText(
            QString("Duration: %1  |  Chapters: %2")
                .arg(formatDuration(detail.duration))
                .arg(chCount));
        if (resumeTime > 0) {
            m_playBtn->setText(
                QString("Play from %1").arg(formatDuration(resumeTime)));
        } else {
            m_playBtn->setText("Play");
        }
        m_playBtn->show();
        populateChapters(detail);
    }
}

void ItemDetailView::populateChapters(const ItemDetail &detail)
{
    m_listWidget->clear();
    for (int i = 0; i < detail.chapters.size(); ++i) {
        const auto &ch = detail.chapters[i];
        QString text = QString("%1. %2    %3")
                           .arg(i + 1)
                           .arg(ch.title, -40)
                           .arg(formatDuration(ch.start));
        auto *item = new QListWidgetItem(text, m_listWidget);
        item->setData(Qt::UserRole, ch.start);
    }

    connect(m_listWidget, &QListWidget::itemClicked,
            this, [this](QListWidgetItem *item) {
                double pos = item->data(Qt::UserRole).toDouble();
                emit chapterSeekRequested(pos);
            },
            Qt::UniqueConnection);
}

void ItemDetailView::populateEpisodes(const ItemDetail &detail)
{
    m_listWidget->clear();

    // Sort by season desc, then episode desc (newest first)
    QVector<PodcastEpisode> sorted = detail.episodes;
    std::sort(sorted.begin(), sorted.end(),
              [](const PodcastEpisode &a, const PodcastEpisode &b) {
                  int sa = a.season.toInt();
                  int sb = b.season.toInt();
                  if (sa != sb) return sa > sb;
                  int ea = a.episode.toInt();
                  int eb = b.episode.toInt();
                  return ea > eb;
              });

    for (const auto &ep : sorted) {
        QString badge = formatEpisodeBadge(ep);
        QString text = QString("%1%2    %3")
                           .arg(badge.isEmpty() ? "" : badge + "  ")
                           .arg(ep.title)
                           .arg(formatDuration(ep.duration));
        auto *item = new QListWidgetItem(text, m_listWidget);
        item->setData(Qt::UserRole, ep.id);
    }

    connect(m_listWidget, &QListWidget::itemClicked,
            this, [this](QListWidgetItem *item) {
                QString episodeId = item->data(Qt::UserRole).toString();
                emit playRequested(m_itemId, episodeId);
            },
            Qt::UniqueConnection);
}

QString ItemDetailView::formatEpisodeBadge(const PodcastEpisode &ep) const
{
    QString badge;
    if (!ep.season.isEmpty() && ep.season != "0")
        badge += "S" + ep.season;
    if (!ep.episode.isEmpty() && ep.episode != "0") {
        if (!badge.isEmpty()) badge += " ";
        badge += "E" + ep.episode;
    }
    return badge;
}

void ItemDetailView::clear()
{
    m_itemId.clear();
    m_coverLabel->clear();
    m_titleLabel->clear();
    m_authorLabel->clear();
    m_metaLabel->clear();
    m_listWidget->clear();
}

QString ItemDetailView::formatDuration(double seconds) const
{
    int total = static_cast<int>(seconds);
    int h = total / 3600;
    int m = (total % 3600) / 60;
    int s = total % 60;
    if (h > 0)
        return QString("%1h %2m").arg(h).arg(m);
    return QString("%1:%2").arg(m).arg(s, 2, 10, QChar('0'));
}
```

- [ ] **Step 2: Add to CMakeLists.txt, build**

Add `src/ItemDetailView.cpp` to root `CMakeLists.txt`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu)
```

Expected: compiles clean.

- [ ] **Step 3: Commit**

```bash
git add src/ItemDetailView.h src/ItemDetailView.cpp CMakeLists.txt
git commit -m "feat: ItemDetailView with audiobook chapters and podcast episodes with season badges"
```

---

## Task 13: BookmarkDialog

**Files:**
- Create: `src/BookmarkDialog.h`
- Create: `src/BookmarkDialog.cpp`

- [ ] **Step 1: Implement BookmarkDialog**

`src/BookmarkDialog.h`:

```cpp
#pragma once

#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include "BookmarkManager.h"

class BookmarkDialog : public QDialog
{
    Q_OBJECT
public:
    explicit BookmarkDialog(BookmarkManager *mgr,
                            const QString &libraryItemId,
                            double currentPosition,
                            QWidget *parent = nullptr);

signals:
    void seekRequested(double position);

private:
    void refresh();
    QString formatTime(double seconds) const;

    BookmarkManager *m_mgr;
    QString m_libraryItemId;
    double m_currentPosition;
    QListWidget *m_list;
};
```

`src/BookmarkDialog.cpp`:

```cpp
#include "BookmarkDialog.h"
#include "Theme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QInputDialog>

BookmarkDialog::BookmarkDialog(BookmarkManager *mgr,
                               const QString &libraryItemId,
                               double currentPosition,
                               QWidget *parent)
    : QDialog(parent)
    , m_mgr(mgr)
    , m_libraryItemId(libraryItemId)
    , m_currentPosition(currentPosition)
{
    setWindowTitle("Bookmarks");
    setMinimumSize(400, 300);

    auto *layout = new QVBoxLayout(this);

    // Add bookmark button
    auto *addBtn = new QPushButton(
        QString("Add bookmark at %1").arg(formatTime(currentPosition)), this);
    addBtn->setProperty("accent", true);
    addBtn->setStyleSheet(
        QString("background-color: %1; color: %2; border: none; "
                "border-radius: 4px; font-weight: bold; padding: 6px 12px;")
            .arg(Theme::Accent, Theme::Base));
    connect(addBtn, &QPushButton::clicked, this, [this]() {
        bool ok;
        QString title = QInputDialog::getText(
            this, "Bookmark Title", "Title:",
            QLineEdit::Normal,
            QString("Bookmark at %1").arg(formatTime(m_currentPosition)),
            &ok);
        if (ok && !title.isEmpty()) {
            m_mgr->addBookmark(m_libraryItemId, m_currentPosition, title);
            refresh();
        }
    });
    layout->addWidget(addBtn);

    // Bookmark list
    m_list = new QListWidget(this);
    m_list->setStyleSheet(
        QString("QListWidget { background: %1; border: none; }"
                "QListWidget::item { padding: 6px 8px; color: %2; }"
                "QListWidget::item:hover { background: %3; }")
            .arg(Theme::Base, Theme::TextPrimary, Theme::SurfaceHover));
    layout->addWidget(m_list);

    // Bottom buttons
    auto *bottomLayout = new QHBoxLayout;
    auto *deleteBtn = new QPushButton("Delete", this);
    connect(deleteBtn, &QPushButton::clicked, this, [this]() {
        auto *item = m_list->currentItem();
        if (!item) return;
        QDateTime createdAt = item->data(Qt::UserRole + 1).toDateTime();
        m_mgr->removeBookmark(m_libraryItemId, createdAt);
        refresh();
    });

    auto *goBtn = new QPushButton("Go to", this);
    connect(goBtn, &QPushButton::clicked, this, [this]() {
        auto *item = m_list->currentItem();
        if (!item) return;
        double pos = item->data(Qt::UserRole).toDouble();
        emit seekRequested(pos);
        accept();
    });

    auto *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    bottomLayout->addWidget(deleteBtn);
    bottomLayout->addStretch();
    bottomLayout->addWidget(goBtn);
    bottomLayout->addWidget(closeBtn);
    layout->addLayout(bottomLayout);

    refresh();
}

void BookmarkDialog::refresh()
{
    m_list->clear();
    auto bookmarks = m_mgr->bookmarksFor(m_libraryItemId);
    for (const auto &bm : bookmarks) {
        QString text = QString("%1  —  %2")
                           .arg(bm.title)
                           .arg(formatTime(bm.position));
        auto *item = new QListWidgetItem(text, m_list);
        item->setData(Qt::UserRole, bm.position);
        item->setData(Qt::UserRole + 1, bm.createdAt);
    }
}

QString BookmarkDialog::formatTime(double seconds) const
{
    int total = static_cast<int>(seconds);
    int h = total / 3600;
    int m = (total % 3600) / 60;
    int s = total % 60;
    return QString("%1:%2:%3")
        .arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
}
```

- [ ] **Step 2: Add to CMakeLists.txt, build**

Add `src/BookmarkDialog.cpp` to root `CMakeLists.txt`.

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu)
```

Expected: compiles clean.

- [ ] **Step 3: Commit**

```bash
git add src/BookmarkDialog.h src/BookmarkDialog.cpp CMakeLists.txt
git commit -m "feat: BookmarkDialog with add, delete, go-to, and title editing"
```

---

## Task 14: MainWindow — Full Integration

**Files:**
- Create: `src/MainWindow.h`
- Create: `src/MainWindow.cpp`
- Modify: `src/main.cpp`

This is the wiring task — connects all modules together.

- [ ] **Step 1: Implement MainWindow**

`src/MainWindow.h`:

```cpp
#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QToolBar>
#include <QComboBox>
#include <QLineEdit>
#include <QToolButton>
#include <QLabel>

#include "ApiClient.h"
#include "AudioEngine.h"
#include "ProgressSync.h"
#include "LibraryModel.h"
#include "LibraryView.h"
#include "ItemDetailView.h"
#include "PlayerBar.h"
#include "BookmarkManager.h"
#include "CoverCache.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(ApiClient *api, QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onLoginComplete(bool success, const QString &error);
    void onLibrariesReady(const QVector<LibraryInfo> &libraries,
                          const QString &defaultId);
    void onLibraryItemsReady(const QVector<LibraryItem> &items, int page);
    void onItemActivated(const QString &itemId);
    void onItemDetailReady(const ItemDetail &detail);
    void onPlayRequested(const QString &itemId, const QString &episodeId);
    void onPlaybackSessionReady(const PlaybackSession &session);
    void onSearchReady(const SearchResults &results);
    void onCoverReady(const QString &itemId, const QByteArray &data);
    void onNetworkError(const QString &message);

    void onLibraryChanged(int index);
    void onSearchTriggered();
    void onSearchCleared();
    void onBookmarkRequested();
    void navigateBack();

private:
    void setupToolbar();
    void setupCentralWidget();
    void loadLibraryItems();
    void showSearch();
    void hideSearch();

    ApiClient *m_api;
    AudioEngine *m_engine;
    ProgressSync *m_sync;
    LibraryModel *m_model;
    BookmarkManager *m_bookmarks;
    CoverCache *m_coverCache;

    // Toolbar
    QToolBar *m_toolbar;
    QToolButton *m_backBtn;
    QComboBox *m_libraryCombo;
    QToolButton *m_searchBtn;
    QLineEdit *m_searchEdit;
    QLabel *m_statusLabel;

    // Content
    QStackedWidget *m_stack;
    LibraryView *m_libraryView;
    ItemDetailView *m_detailView;

    // Player
    PlayerBar *m_playerBar;

    // State
    QVector<LibraryInfo> m_libraries;
    int m_currentPage = 0;
    bool m_searchActive = false;
    QString m_currentPlayingItemId;
};
```

`src/MainWindow.cpp`:

```cpp
#include "MainWindow.h"
#include "BookmarkDialog.h"
#include "Theme.h"
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QCloseEvent>
#include <QTimer>

MainWindow::MainWindow(ApiClient *api, QWidget *parent)
    : QMainWindow(parent)
    , m_api(api)
    , m_engine(new AudioEngine(this, api))
    , m_sync(new ProgressSync(this, api, m_engine))
    , m_model(new LibraryModel(this))
    , m_bookmarks(new BookmarkManager(BookmarkManager::defaultPath()))
    , m_coverCache(new CoverCache(CoverCache::defaultCacheDir()))
{
    setWindowTitle("tinybookshelf");
    resize(1024, 600);

    setupToolbar();
    setupCentralWidget();

    // Connect API signals
    connect(m_api, &ApiClient::loginComplete,
            this, &MainWindow::onLoginComplete);
    connect(m_api, &ApiClient::librariesReady,
            this, &MainWindow::onLibrariesReady);
    connect(m_api, &ApiClient::libraryItemsReady,
            this, &MainWindow::onLibraryItemsReady);
    connect(m_api, &ApiClient::itemDetailReady,
            this, &MainWindow::onItemDetailReady);
    connect(m_api, &ApiClient::playbackSessionReady,
            this, &MainWindow::onPlaybackSessionReady);
    connect(m_api, &ApiClient::searchReady,
            this, &MainWindow::onSearchReady);
    connect(m_api, &ApiClient::coverReady,
            this, &MainWindow::onCoverReady);
    connect(m_api, &ApiClient::networkError,
            this, &MainWindow::onNetworkError);

    // Connect engine signals
    connect(m_engine, &AudioEngine::playbackFinished, this, [this]() {
        m_sync->closeCurrentSession();
        m_playerBar->hide();
    });

    // Start login
    m_api->login();
}

void MainWindow::setupToolbar()
{
    m_toolbar = new QToolBar(this);
    m_toolbar->setMovable(false);
    m_toolbar->setFloatable(false);
    addToolBar(Qt::TopToolBarArea, m_toolbar);

    m_backBtn = new QToolButton(this);
    m_backBtn->setText(QString::fromUtf8("\u25C0 Back"));
    m_backBtn->setVisible(false);
    connect(m_backBtn, &QToolButton::clicked, this, &MainWindow::navigateBack);
    m_toolbar->addWidget(m_backBtn);

    m_libraryCombo = new QComboBox(this);
    m_libraryCombo->setMinimumWidth(150);
    connect(m_libraryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onLibraryChanged);
    m_toolbar->addWidget(m_libraryCombo);

    auto *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolbar->addWidget(spacer);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setStyleSheet(
        QString("color: %1; font-size: 10px; padding: 0 8px;")
            .arg(Theme::TextSecondary));
    m_toolbar->addWidget(m_statusLabel);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("Search...");
    m_searchEdit->setFixedWidth(200);
    m_searchEdit->setVisible(false);
    connect(m_searchEdit, &QLineEdit::returnPressed,
            this, &MainWindow::onSearchTriggered);
    m_toolbar->addWidget(m_searchEdit);

    m_searchBtn = new QToolButton(this);
    m_searchBtn->setText(QString::fromUtf8("\U0001F50D")); // magnifying glass
    connect(m_searchBtn, &QToolButton::clicked, this, [this]() {
        if (m_searchActive)
            onSearchCleared();
        else
            showSearch();
    });
    m_toolbar->addWidget(m_searchBtn);
}

void MainWindow::setupCentralWidget()
{
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_stack = new QStackedWidget(this);

    m_libraryView = new LibraryView(m_coverCache, this);
    m_libraryView->setModel(m_model);
    connect(m_libraryView, &LibraryView::itemActivated,
            this, &MainWindow::onItemActivated);
    connect(m_libraryView, &LibraryView::nearBottom, this, [this]() {
        if (!m_searchActive) {
            m_currentPage++;
            loadLibraryItems();
        }
    });

    m_detailView = new ItemDetailView(m_coverCache, this);
    connect(m_detailView, &ItemDetailView::playRequested,
            this, &MainWindow::onPlayRequested);
    connect(m_detailView, &ItemDetailView::chapterSeekRequested,
            this, [this](double pos) {
                if (!m_engine->sessionId().isEmpty())
                    m_engine->seekAbsolute(pos);
            });

    m_stack->addWidget(m_libraryView);  // index 0
    m_stack->addWidget(m_detailView);   // index 1

    layout->addWidget(m_stack, 1);

    m_playerBar = new PlayerBar(m_engine, this);
    m_playerBar->setVisible(false);
    connect(m_playerBar, &PlayerBar::bookmarkRequested,
            this, &MainWindow::onBookmarkRequested);
    layout->addWidget(m_playerBar);

    setCentralWidget(central);
}

void MainWindow::onLoginComplete(bool success, const QString &error)
{
    if (success) {
        m_statusLabel->setText("Connected");
        m_model->setProgress(m_api->mediaProgress());
        m_api->fetchLibraries();
    } else {
        m_statusLabel->setText("Login failed: " + error);
        m_statusLabel->setStyleSheet(
            QString("color: %1; font-size: 10px; padding: 0 8px;")
                .arg(Theme::Error));
    }
}

void MainWindow::onLibrariesReady(const QVector<LibraryInfo> &libraries,
                                    const QString &defaultId)
{
    m_libraries = libraries;
    m_libraryCombo->blockSignals(true);
    m_libraryCombo->clear();
    int defaultIdx = 0;
    for (int i = 0; i < libraries.size(); ++i) {
        m_libraryCombo->addItem(libraries[i].name, libraries[i].id);
        if (libraries[i].id == defaultId)
            defaultIdx = i;
    }
    m_libraryCombo->setCurrentIndex(defaultIdx);
    m_libraryCombo->blockSignals(false);

    onLibraryChanged(defaultIdx);
}

void MainWindow::onLibraryChanged(int index)
{
    if (index < 0 || index >= m_libraries.size())
        return;
    m_currentPage = 0;
    m_model->clear();
    m_stack->setCurrentIndex(0);
    m_backBtn->setVisible(false);
    loadLibraryItems();
}

void MainWindow::loadLibraryItems()
{
    QString libId = m_libraryCombo->currentData().toString();
    if (!libId.isEmpty())
        m_api->fetchLibraryItems(libId, m_currentPage);
}

void MainWindow::onLibraryItemsReady(const QVector<LibraryItem> &items,
                                       int page)
{
    if (page == 0)
        m_model->setItems(items);
    else
        m_model->appendItems(items);

    // Fetch covers for items that need them
    for (const auto &item : items) {
        if (item.hasCover && !m_coverCache->hasCover(item.id))
            m_api->fetchCover(item.id);
    }
}

void MainWindow::onItemActivated(const QString &itemId)
{
    m_api->fetchItemDetail(itemId);
    m_statusLabel->setText("Loading...");
}

void MainWindow::onItemDetailReady(const ItemDetail &detail)
{
    m_detailView->showItem(detail, m_api->mediaProgress());
    m_stack->setCurrentIndex(1);
    m_backBtn->setVisible(true);
    m_statusLabel->setText("");

    // Fetch cover if needed
    if (!m_coverCache->hasCover(detail.id))
        m_api->fetchCover(detail.id);
}

void MainWindow::onPlayRequested(const QString &itemId,
                                   const QString &episodeId)
{
    // Close existing session if playing something else
    if (!m_engine->sessionId().isEmpty()) {
        m_sync->closeCurrentSession();
        m_engine->stop();
    }

    m_currentPlayingItemId = itemId;
    m_api->startPlayback(itemId, episodeId);
}

void MainWindow::onPlaybackSessionReady(const PlaybackSession &session)
{
    m_engine->loadSession(session);
    m_playerBar->setVisible(true);
    m_sync->start();
}

void MainWindow::onSearchReady(const SearchResults &results)
{
    QVector<LibraryItem> combined;
    combined.append(results.books);
    combined.append(results.podcasts);
    m_model->setItems(combined);
    m_stack->setCurrentIndex(0);
    m_statusLabel->setText(
        QString("%1 results").arg(combined.size()));
}

void MainWindow::onCoverReady(const QString &itemId, const QByteArray &data)
{
    if (!data.isEmpty()) {
        m_coverCache->storeCover(itemId, data);
        // Trigger repaint of the list view
        m_libraryView->viewport()->update();
    }
}

void MainWindow::onNetworkError(const QString &message)
{
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(
        QString("color: %1; font-size: 10px; padding: 0 8px;")
            .arg(Theme::Error));

    // Retry connection after 30 seconds
    QTimer::singleShot(30000, this, [this]() {
        m_statusLabel->setText("Retrying...");
        m_api->login();
    });
}

void MainWindow::showSearch()
{
    m_searchActive = true;
    m_searchEdit->setVisible(true);
    m_searchEdit->setFocus();
    m_searchBtn->setText(QString::fromUtf8("\u2715")); // X
}

void MainWindow::hideSearch()
{
    m_searchActive = false;
    m_searchEdit->setVisible(false);
    m_searchEdit->clear();
    m_searchBtn->setText(QString::fromUtf8("\U0001F50D"));
}

void MainWindow::onSearchTriggered()
{
    QString query = m_searchEdit->text().trimmed();
    if (query.isEmpty())
        return;
    QString libId = m_libraryCombo->currentData().toString();
    m_api->search(libId, query);
}

void MainWindow::onSearchCleared()
{
    hideSearch();
    m_currentPage = 0;
    m_model->clear();
    loadLibraryItems();
}

void MainWindow::navigateBack()
{
    if (m_stack->currentIndex() == 1) {
        m_stack->setCurrentIndex(0);
        m_backBtn->setVisible(false);
        m_detailView->clear();
    }
}

void MainWindow::onBookmarkRequested()
{
    if (m_currentPlayingItemId.isEmpty())
        return;
    BookmarkDialog dlg(m_bookmarks, m_currentPlayingItemId,
                       m_engine->currentAbsoluteTime(), this);
    connect(&dlg, &BookmarkDialog::seekRequested,
            m_engine, &AudioEngine::seekAbsolute);
    dlg.exec();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_engine->sessionId().isEmpty()) {
        m_sync->syncNow();
        m_sync->closeCurrentSession();
    }
    event->accept();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    bool ctrl = event->modifiers() & Qt::ControlModifier;

    switch (event->key()) {
    case Qt::Key_Space:
        if (!m_engine->sessionId().isEmpty())
            m_engine->togglePlayPause();
        break;
    case Qt::Key_Left:
        if (ctrl)
            m_engine->prevChapter();
        else if (!m_engine->sessionId().isEmpty())
            m_engine->seekRelative(-10);
        break;
    case Qt::Key_Right:
        if (ctrl)
            m_engine->nextChapter();
        else if (!m_engine->sessionId().isEmpty())
            m_engine->seekRelative(30);
        break;
    case Qt::Key_F:
        if (ctrl) showSearch();
        break;
    case Qt::Key_B:
        if (ctrl) onBookmarkRequested();
        break;
    case Qt::Key_Escape:
        if (m_searchActive)
            onSearchCleared();
        else
            navigateBack();
        break;
    default:
        QMainWindow::keyPressEvent(event);
    }
}
```

- [ ] **Step 2: Update main.cpp**

`src/main.cpp`:

```cpp
#include <QApplication>
#include "ConfigManager.h"
#include "ApiClient.h"
#include "MainWindow.h"
#include "Theme.h"
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("tinybookshelf");
    app.setApplicationVersion("0.1.0");
    app.setStyleSheet(Theme::globalStylesheet());

    // Load config
    QString configPath = ConfigManager::defaultConfigPath();
    if (argc > 1)
        configPath = argv[1];

    ConfigManager config(configPath);
    if (!config.isValid()) {
        qCritical() << "Config error:" << config.errorString();
        qCritical() << "Expected config at:" << configPath;
        qCritical() << "Format:";
        qCritical() << "  [server]";
        qCritical() << "  url=http://your-server:13378";
        qCritical() << "  username=your-username";
        qCritical() << "  password=your-password";
        return 1;
    }

    auto *api = new ApiClient(nullptr, config.serverUrl(),
                               config.username(), config.password());

    MainWindow window(api);
    window.show();

    return app.exec();
}
```

- [ ] **Step 3: Update CMakeLists.txt with all source files**

```cmake
add_executable(tinybookshelf
    src/main.cpp
    src/ConfigManager.cpp
    src/ApiClient.cpp
    src/AudioEngine.cpp
    src/ProgressSync.cpp
    src/CoverCache.cpp
    src/LibraryModel.cpp
    src/BookmarkManager.cpp
    src/LibraryView.cpp
    src/ItemDetailView.cpp
    src/PlayerBar.cpp
    src/BookmarkDialog.cpp
    src/MainWindow.cpp
    src/Theme.cpp
)
```

- [ ] **Step 4: Build and verify**

```bash
cd build && cmake .. && make -j$(sysctl -n hw.ncpu) && ctest --output-on-failure
```

Expected: all tests pass, binary builds. Run `./tinybookshelf` — should show dark-themed window (will show config error if no config file exists, which is expected).

- [ ] **Step 5: Commit**

```bash
git add src/MainWindow.h src/MainWindow.cpp src/main.cpp CMakeLists.txt
git commit -m "feat: MainWindow integrating all modules — app is functional"
```

---

## Task 15: Create Sample Config + .gitignore

**Files:**
- Create: `config.ini.example`
- Create: `.gitignore`

- [ ] **Step 1: Create example config**

`config.ini.example`:

```ini
[server]
url=http://192.168.1.50:13378
username=your-username
password=your-password
```

- [ ] **Step 2: Create .gitignore**

`.gitignore`:

```
build/
*.o
*.moc
moc_*
CMakeFiles/
cmake_install.cmake
CMakeCache.txt
Makefile
compile_commands.json
.DS_Store
config.ini
```

- [ ] **Step 3: Commit**

```bash
git add config.ini.example .gitignore
git commit -m "chore: add example config and .gitignore"
```

---

## Task 16: End-to-End Manual Verification

- [ ] **Step 1: Create a test config**

```bash
mkdir -p ~/.config/tinybookshelf
cp config.ini.example ~/.config/tinybookshelf/config.ini
# Edit with your actual server details
```

- [ ] **Step 2: Build and run**

```bash
cd build && cmake .. -DCMAKE_PREFIX_PATH=$(brew --prefix qt@5) && make -j$(sysctl -n hw.ncpu) && ./tinybookshelf
```

- [ ] **Step 3: Verify checklist**

Manual verification against spec:

- [ ] App launches with dark theme, amber accents
- [ ] Connects to server, shows library dropdown
- [ ] Library grid shows covers with titles and authors
- [ ] Podcast items show "POD" badge
- [ ] Items with progress show amber progress bar
- [ ] Clicking item opens detail view with cover, metadata, chapters
- [ ] Podcast detail shows episodes sorted by season/episode with badges
- [ ] Back button returns to grid
- [ ] Play button starts playback, player bar appears
- [ ] Transport controls work (play/pause, prev/next chapter)
- [ ] Seek slider tracks position
- [ ] Chapter title updates in player bar
- [ ] Keyboard shortcuts work (Space, arrows, Ctrl+F, Ctrl+B, Escape)
- [ ] Search shows results, Escape clears
- [ ] Bookmark dialog opens, can add/delete/go-to bookmarks
- [ ] App close syncs progress and closes session
- [ ] Window fits 1024x600 layout

- [ ] **Step 4: Run all tests one final time**

```bash
cd build && ctest --output-on-failure
```

- [ ] **Step 5: Final commit if any fixes were needed**

```bash
git add -A
git commit -m "fix: post-integration adjustments from manual testing"
```
