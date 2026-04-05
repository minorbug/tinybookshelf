#pragma once

#include <QString>

class ConfigManager
{
public:
    explicit ConfigManager(const QString &path);

    bool isValid() const;
    QString errorString() const;

    QString serverUrl() const;
    QString username() const;
    QString password() const;

    static QString defaultConfigPath();

private:
    bool m_valid = false;
    QString m_error;
    QString m_serverUrl;
    QString m_username;
    QString m_password;
};
