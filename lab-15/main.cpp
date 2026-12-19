#include "mainwindow.h"
#include "logger.h"
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

int main(int argc, char **argv)
{
#ifdef Q_OS_WIN
    SetConsoleOutputCP(CP_UTF8);
#endif
    QApplication app(argc, argv);
    app.setOrganizationName("University");
    app.setApplicationName("ValidationDemo");
    app.setStyle("Fusion");
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#ifdef RUN_SCENARIO
    QTemporaryDir isolated;
    if (!isolated.isValid())
        return 2;
    dir = isolated.path();
#endif
    QString error;
    if (!Logger::install(dir, &error))
        qCritical() << error;
    else
        qInfo().noquote() << "Журнал открыт" << Logger::filePath();
#ifdef QT_NO_DEBUG
    qDebug() << "Release. Проверки отключены";
#else
    qDebug() << "Debug. Проверки включены";
#endif
    MainWindow window(dir);
    window.show();
#ifdef RUN_SCENARIO
    int scenario(MainWindow &);
    int result = scenario(window);
#else
    int result = app.exec();
#endif
    qInfo() << "Завершение приложения";
    Logger::uninstall();
    return result;
}
