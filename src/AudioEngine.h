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
