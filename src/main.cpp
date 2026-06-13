#include "ui/MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QString::fromLatin1("NekoCom"));
    QApplication::setOrganizationName(QString::fromLatin1("NekoRain"));

    MainWindow window;
    window.show();

    return app.exec();
}
