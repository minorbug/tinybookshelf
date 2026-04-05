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
