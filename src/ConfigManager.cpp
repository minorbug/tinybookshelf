#include "ConfigManager.h"
#include <QSettings>
#include <QFileInfo>
#include <QStandardPaths>

ConfigManager::ConfigManager(const QString &path)
{
    if (!QFileInfo::exists(path)) {
        m_error = "Config file not found: " + path;
        return;
    }

    QSettings settings(path, QSettings::IniFormat);
    settings.beginGroup("server");
    m_serverUrl = settings.value("url").toString().trimmed();
    m_username = settings.value("username").toString().trimmed();
    m_password = settings.value("password").toString().trimmed();
    settings.endGroup();

    // Strip trailing slash
    while (m_serverUrl.endsWith('/'))
        m_serverUrl.chop(1);

    if (m_serverUrl.isEmpty()) {
        m_error = "Missing 'url' in [server] section";
        return;
    }
    if (m_username.isEmpty()) {
        m_error = "Missing 'username' in [server] section";
        return;
    }
    if (m_password.isEmpty()) {
        m_error = "Missing 'password' in [server] section";
        return;
    }

    m_valid = true;
}

bool ConfigManager::isValid() const { return m_valid; }
QString ConfigManager::errorString() const { return m_error; }
QString ConfigManager::serverUrl() const { return m_serverUrl; }
QString ConfigManager::username() const { return m_username; }
QString ConfigManager::password() const { return m_password; }

QString ConfigManager::defaultConfigPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
           + "/tinybookshelf/config.ini";
}
