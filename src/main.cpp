#include <QApplication>
#include <QLabel>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("tinybookshelf");
    app.setApplicationVersion("0.1.0");

    QLabel label("tinybookshelf — building...");
    label.setMinimumSize(400, 200);
    label.setAlignment(Qt::AlignCenter);
    label.show();

    return app.exec();
}
