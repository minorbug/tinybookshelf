#include "AudioEngine.h"
#include <QUrl>
#include <algorithm>
#include <QDebug>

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

    qDebug() << "loadSession: id=" << session.id << "duration=" << session.duration
             << "tracks=" << session.audioTracks.size() << "currentTime=" << session.currentTime;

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

void AudioEngine::play() { m_player->play(); }
void AudioEngine::pause() { m_player->pause(); }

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
    qDebug() << "seekAbsolute:" << absoluteTime << "-> track" << tp.trackIndex
             << "offset" << tp.offset << "currentTrack" << m_currentTrackIndex
             << "totalDuration" << m_session.duration;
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
    return absolutePosition(m_session.audioTracks, m_currentTrackIndex, trackOffset);
}

double AudioEngine::totalDuration() const { return m_session.duration; }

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

int AudioEngine::chapterCount() const { return m_session.chapters.size(); }
QString AudioEngine::sessionId() const { return m_session.id; }
QVector<Chapter> AudioEngine::chapters() const { return m_session.chapters; }
QVector<AudioTrack> AudioEngine::tracks() const { return m_session.audioTracks; }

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
