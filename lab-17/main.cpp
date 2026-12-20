#include "mainwindow.h"
#include "check.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("University");
    app.setApplicationName("PlatformDemo");
    app.setApplicationVersion("1.0.0");
    app.setWindowIcon(QIcon(":/icons/app.svg"));
    PlatformServices services;
    MainWindow window(services);
    window.show();
    services.initTray();
    if (app.arguments().contains("--check"))
        return checkWindow(window, services);
    return app.exec();
}
