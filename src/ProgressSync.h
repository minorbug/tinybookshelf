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
    explicit ProgressSync(QObject *parent, ApiClient *api, AudioEngine *engine);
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
