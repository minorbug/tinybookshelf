#include "ProgressSync.h"
#include "ApiClient.h"
#include "AudioEngine.h"

ProgressSync::ProgressSync(QObject *parent, ApiClient *api, AudioEngine *engine)
    : QObject(parent), m_api(api), m_engine(engine)
{
    m_syncTimer.setInterval(60000);
    connect(&m_syncTimer, &QTimer::timeout, this, &ProgressSync::onSyncTimer);
}

void ProgressSync::start()
{
    m_lastSyncTime = 0;
    m_listenTimer.start();
    m_syncTimer.start();
}

void ProgressSync::stop() { m_syncTimer.stop(); }

void ProgressSync::syncNow() { onSyncTimer(); }

void ProgressSync::closeCurrentSession()
{
    QString sessionId = m_engine->sessionId();
    if (sessionId.isEmpty()) return;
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
    if (sessionId.isEmpty() || !m_engine->isPlaying()) return;
    double currentTime = m_engine->currentAbsoluteTime();
    double elapsed = m_listenTimer.elapsed() / 1000.0;
    double listened = elapsed - m_lastSyncTime;
    if (listened < 0) listened = 0;
    m_lastSyncTime = elapsed;
    double duration = m_engine->totalDuration();
    m_api->syncProgress(sessionId, currentTime, listened, duration);
}
