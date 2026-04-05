#include "PlayerBar.h"
#include "AudioEngine.h"
#include "Theme.h"
#include <QHBoxLayout>
#include <QVBoxLayout>

PlayerBar::PlayerBar(AudioEngine *engine, QWidget *parent)
    : QWidget(parent), m_engine(engine)
{
    setupUi();
    connect(engine, &AudioEngine::positionChanged, this, &PlayerBar::onPositionChanged);
    connect(engine, &AudioEngine::playingChanged, this, &PlayerBar::onPlayingChanged);
    connect(engine, &AudioEngine::chapterChanged, this, &PlayerBar::onChapterChanged);
}

void PlayerBar::setupUi()
{
    setFixedHeight(40);
    setStyleSheet(QString("background-color: %1;").arg(Theme::Surface));

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 0, 8, 0);
    mainLayout->setSpacing(0);

    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(4);

    m_prevBtn = new QPushButton(QString::fromUtf8("\u23EE"), this);
    m_prevBtn->setFixedSize(20, 20);
    m_prevBtn->setFlat(true);
    m_prevBtn->setStyleSheet(QString("color: %1; border: none; font-size: 14px;").arg(Theme::TextPrimary));
    connect(m_prevBtn, &QPushButton::clicked, m_engine, &AudioEngine::prevChapter);

    m_playPauseBtn = new QPushButton(QString::fromUtf8("\u25B6"), this);
    m_playPauseBtn->setFixedSize(28, 28);
    m_playPauseBtn->setStyleSheet(
        QString("background-color: %1; color: %2; border: none; border-radius: 14px; font-size: 16px; font-weight: bold;")
            .arg(Theme::Accent, Theme::Base));
    connect(m_playPauseBtn, &QPushButton::clicked, m_engine, &AudioEngine::togglePlayPause);

    m_nextBtn = new QPushButton(QString::fromUtf8("\u23ED"), this);
    m_nextBtn->setFixedSize(20, 20);
    m_nextBtn->setFlat(true);
    m_nextBtn->setStyleSheet(QString("color: %1; border: none; font-size: 14px;").arg(Theme::TextPrimary));
    connect(m_nextBtn, &QPushButton::clicked, m_engine, &AudioEngine::nextChapter);

    m_seekSlider = new QSlider(Qt::Horizontal, this);
    m_seekSlider->setRange(0, 1000);
    connect(m_seekSlider, &QSlider::sliderPressed, this, [this]() { m_sliderDragging = true; });
    connect(m_seekSlider, &QSlider::sliderReleased, this, [this]() {
        m_sliderDragging = false;
        double fraction = m_seekSlider->value() / 1000.0;
        double target = fraction * m_engine->totalDuration();
        m_engine->seekAbsolute(target);
    });

    m_chapterCountLabel = new QLabel(this);
    m_chapterCountLabel->setStyleSheet(QString("color: %1; font-size: 10px;").arg(Theme::TextSecondary));

    m_timeLabel = new QLabel("0:00:00 / 0:00:00", this);
    m_timeLabel->setStyleSheet(QString("color: %1; font-size: 10px; font-family: monospace;").arg(Theme::TextPrimary));

    topRow->addWidget(m_prevBtn);
    topRow->addWidget(m_playPauseBtn);
    topRow->addWidget(m_nextBtn);
    topRow->addSpacing(4);
    topRow->addWidget(m_seekSlider, 1);
    topRow->addWidget(m_chapterCountLabel);
    topRow->addWidget(m_timeLabel);

    auto *bottomRow = new QHBoxLayout;
    bottomRow->setSpacing(4);

    m_chapterLabel = new QLabel(this);
    m_chapterLabel->setStyleSheet(QString("color: %1; font-size: 11px; font-weight: bold;").arg(Theme::TextPrimary));

    m_bookmarkBtn = new QPushButton(QString::fromUtf8("\u2606"), this);
    m_bookmarkBtn->setFixedSize(20, 20);
    m_bookmarkBtn->setFlat(true);
    m_bookmarkBtn->setStyleSheet(QString("color: %1; border: none; font-size: 14px;").arg(Theme::TextSecondary));
    connect(m_bookmarkBtn, &QPushButton::clicked, this, &PlayerBar::bookmarkRequested);

    bottomRow->addWidget(m_chapterLabel, 1);
    bottomRow->addWidget(m_bookmarkBtn);

    mainLayout->addLayout(topRow);
    mainLayout->addLayout(bottomRow);
}

void PlayerBar::onPositionChanged(double absoluteTime)
{
    if (!m_sliderDragging && m_engine->totalDuration() > 0) {
        int pos = static_cast<int>((absoluteTime / m_engine->totalDuration()) * 1000);
        m_seekSlider->setValue(pos);
    }
    m_timeLabel->setText(formatTime(absoluteTime) + " / " + formatTime(m_engine->totalDuration()));
}

void PlayerBar::onPlayingChanged(bool playing)
{
    m_playPauseBtn->setText(playing ? QString::fromUtf8("\u23F8") : QString::fromUtf8("\u25B6"));
}

void PlayerBar::onChapterChanged(int chapterIndex, const QString &title)
{
    m_chapterLabel->setText(title);
    m_chapterCountLabel->setText(QString("Ch %1/%2").arg(chapterIndex + 1).arg(m_engine->chapterCount()));
}

QString PlayerBar::formatTime(double seconds) const
{
    int total = static_cast<int>(seconds);
    int h = total / 3600;
    int m = (total % 3600) / 60;
    int s = total % 60;
    return QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
}

void PlayerBar::setVisible(bool visible) { QWidget::setVisible(visible); }
