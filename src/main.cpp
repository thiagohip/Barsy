#include <QApplication>

#include "gui/MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Barsy"));
    QApplication::setApplicationDisplayName(QStringLiteral("Barsy"));

    MainWindow window;
    window.show();

    return app.exec();
}
