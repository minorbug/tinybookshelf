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

        auto r = AudioEngine::trackForPosition(tracks, 0.0);
        QCOMPARE(r.trackIndex, 0);
        QVERIFY(qAbs(r.offset - 0.0) < 0.01);

        r = AudioEngine::trackForPosition(tracks, 1800.0);
        QCOMPARE(r.trackIndex, 0);
        QVERIFY(qAbs(r.offset - 1800.0) < 0.01);

        r = AudioEngine::trackForPosition(tracks, 3600.0);
        QCOMPARE(r.trackIndex, 1);
        QVERIFY(qAbs(r.offset - 0.0) < 0.01);

        r = AudioEngine::trackForPosition(tracks, 7500.0);
        QCOMPARE(r.trackIndex, 2);
        QVERIFY(qAbs(r.offset - 1500.0) < 0.01);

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

        QVERIFY(qAbs(AudioEngine::nextChapterPosition(chapters, 900.0) - 1800.0) < 0.01);
        QVERIFY(AudioEngine::nextChapterPosition(chapters, 5000.0) < 0);

        QVERIFY(qAbs(AudioEngine::prevChapterPosition(chapters, 4000.0) - 3600.0) < 0.01);
        QVERIFY(qAbs(AudioEngine::prevChapterPosition(chapters, 500.0) - 0.0) < 0.01);
    }

    void absolutePositionCalculation()
    {
        QVector<AudioTrack> tracks;
        tracks.append({0, 0.0, 3600.0, "/t0", "audio/mpeg"});
        tracks.append({1, 3600.0, 2400.0, "/t1", "audio/mpeg"});

        QVERIFY(qAbs(AudioEngine::absolutePosition(tracks, 0, 500.0) - 500.0) < 0.01);
        QVERIFY(qAbs(AudioEngine::absolutePosition(tracks, 1, 200.0) - 3800.0) < 0.01);
    }
};

QTEST_MAIN(TestAudioEngine)
#include "test_audioengine.moc"
