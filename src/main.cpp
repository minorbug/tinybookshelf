#include <QApplication>
#include "ConfigManager.h"
#include "ApiClient.h"
#include "MainWindow.h"
#include "Theme.h"
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("tinybookshelf");
    app.setApplicationVersion("0.1.0");
    app.setStyleSheet(Theme::globalStylesheet());

    QString configPath = ConfigManager::defaultConfigPath();
    if (argc > 1)
        configPath = argv[1];

    ConfigManager config(configPath);
    if (!config.isValid()) {
        qCritical() << "Config error:" << config.errorString();
        qCritical() << "Expected config at:" << configPath;
        qCritical() << "Format:";
        qCritical() << "  [server]";
        qCritical() << "  url=http://your-server:13378";
        qCritical() << "  username=your-username";
        qCritical() << "  password=your-password";
        return 1;
    }

    auto *api = new ApiClient(nullptr, config.serverUrl(),
                               config.username(), config.password());

    MainWindow window(api);
    window.show();

    return app.exec();
}
