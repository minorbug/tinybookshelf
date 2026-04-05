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
