#include "PlayerBar.h"
#include "AudioEngine.h"
#include "Theme.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QIcon>

PlayerBar::PlayerBar(AudioEngine *engine, QWidget *parent)
    : QWidget(parent), m_engine(engine)
{
    setupUi();
    connect(engine, &AudioEngine::positionChanged, this, &PlayerBar::onPositionChanged);
    connect(engine, &AudioEngine::playingChanged, this, &PlayerBar::onPlayingChanged);
    connect(engine, &AudioEngine::chapterChanged, this, &PlayerBar::onChapterChanged);
}

static QPushButton *iconButton(const QString &iconPath, int size, QWidget *parent)
{
    auto *btn = new QPushButton(parent);
    btn->setIcon(QIcon(iconPath));
    btn->setIconSize(QSize(size, size));
    btn->setFixedSize(size + 8, size + 8);
    btn->setFlat(true);
    btn->setStyleSheet("QPushButton { border: none; background: transparent; }"
                       "QPushButton:hover { background: #3d3d4d; border-radius: 4px; }");
    return btn;
}

void PlayerBar::setupUi()
{
    setFixedHeight(64);
    setStyleSheet(QString("background-color: %1; border-top: 1px solid %2;")
                      .arg(Theme::Surface, Theme::SurfaceHover));

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 4, 12, 6);
    mainLayout->setSpacing(4);

    // Top row: controls + slider + time
    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(6);

    m_prevBtn = iconButton(":/icons/backward", 20, this);
    connect(m_prevBtn, &QPushButton::clicked, m_engine, &AudioEngine::prevChapter);

    m_playPauseBtn = iconButton(":/icons/play", 24, this);
    m_playPauseBtn->setStyleSheet(
        QString("QPushButton { background-color: %1; border: none; border-radius: 16px; }"
                "QPushButton:hover { background-color: #d4952e; }")
            .arg(Theme::Accent));
    m_playPauseBtn->setFixedSize(36, 36);
    m_playPauseBtn->setIconSize(QSize(20, 20));
    connect(m_playPauseBtn, &QPushButton::clicked, m_engine, &AudioEngine::togglePlayPause);

    m_nextBtn = iconButton(":/icons/forward", 20, this);
    connect(m_nextBtn, &QPushButton::clicked, m_engine, &AudioEngine::nextChapter);

    m_seekSlider = new QSlider(Qt::Horizontal, this);
    m_seekSlider->setRange(0, 1000);
    m_seekSlider->setFixedHeight(20);
    connect(m_seekSlider, &QSlider::sliderPressed, this, [this]() { m_sliderDragging = true; });
    connect(m_seekSlider, &QSlider::sliderReleased, this, [this]() {
        m_sliderDragging = false;
        double fraction = m_seekSlider->value() / 1000.0;
        double target = fraction * m_engine->totalDuration();
        m_engine->seekAbsolute(target);
    });

    m_timeLabel = new QLabel("0:00:00 / 0:00:00", this);
    m_timeLabel->setStyleSheet(QString("color: %1; font-size: 11px; font-family: monospace;").arg(Theme::TextPrimary));

    topRow->addWidget(m_prevBtn);
    topRow->addWidget(m_playPauseBtn);
    topRow->addWidget(m_nextBtn);
    topRow->addSpacing(4);
    topRow->addWidget(m_seekSlider, 1);
    topRow->addWidget(m_timeLabel);

    // Bottom row: chapter info + bookmark
    auto *bottomRow = new QHBoxLayout;
    bottomRow->setSpacing(8);

    m_chapterCountLabel = new QLabel(this);
    m_chapterCountLabel->setStyleSheet(QString("color: %1; font-size: 11px;").arg(Theme::Accent));

    m_chapterLabel = new QLabel(this);
    m_chapterLabel->setStyleSheet(QString("color: %1; font-size: 11px;").arg(Theme::TextSecondary));

    bottomRow->addWidget(m_chapterCountLabel);
    bottomRow->addWidget(m_chapterLabel, 1);

    mainLayout->addLayout(topRow);
    mainLayout->addSpacing(4);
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
    m_playPauseBtn->setIcon(QIcon(playing ? ":/icons/pause" : ":/icons/play"));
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
