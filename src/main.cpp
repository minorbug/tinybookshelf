#include <QApplication>
#include <QLabel>
#include "Theme.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("tinybookshelf");
    app.setApplicationVersion("0.1.0");
    app.setStyleSheet(Theme::globalStylesheet());

    QLabel label("tinybookshelf — building...");
    label.setMinimumSize(400, 200);
    label.setAlignment(Qt::AlignCenter);
    label.show();

    return app.exec();
}
