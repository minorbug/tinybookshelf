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

    QUrl buildUrl(const QString &path) const;
    QUrl coverUrl(const QString &itemId) const;
    QString streamUrl(const QString &contentUrl) const;

    static LoginResult parseLoginResponse(const QByteArray &data);
    static QVector<LibraryInfo> parseLibrariesResponse(const QByteArray &data);
    static PlaybackSession parsePlaybackSession(const QByteArray &data);
    static QVector<LibraryItem> parseLibraryItems(const QByteArray &data);
    static ItemDetail parseItemDetail(const QByteArray &data);
    static SearchResults parseSearchResults(const QByteArray &data);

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
