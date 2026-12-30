#include "MainWindow.h"

#include <QApplication>
#include <QSettings>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("PO_App");
    QApplication::setApplicationName("PO_App");
    QApplication::setApplicationVersion("0.2.0");
    // Store settings in an ini file instead of the registry.
    QSettings::setDefaultFormat(QSettings::IniFormat);

    MainWindow window(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                      + "/PO_App");
    window.show();
    return app.exec();
}
