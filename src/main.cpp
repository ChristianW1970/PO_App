#include "MainWindow.h"

#include <QApplication>
#include <QSettings>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("PO_App");
    QApplication::setApplicationName("PO_App");
    QApplication::setApplicationVersion("0.1.0");
    // Store settings in an ini file instead of the registry.
    QSettings::setDefaultFormat(QSettings::IniFormat);

    MainWindow window;
    window.show();
    return app.exec();
}
