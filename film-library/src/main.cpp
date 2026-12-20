#include <QApplication>
#include <QCoreApplication>

#include "console.h"
#include "windows/mainwindow.h"

int main(int argc, char *argv[])
{
    if (argc > 1 && QByteArray(argv[1]) == "--console") {
        QCoreApplication app(argc, argv);
        return runConsole();
    }

    QApplication app(argc, argv);
    app.setApplicationDisplayName("HalaKittyFilms");
    // Старое внутреннее имя сохраняет путь к SQLite и настройкам.
    app.setApplicationName(QStringLiteral("FilmLibrary"));
    app.setStyle("Fusion");
    if (app.arguments().contains("--guest"))
        app.setApplicationName("FilmLibraryGuest");
    Library::installLogger();
    qDebug() << "Qt" << qVersion() << QSysInfo::prettyProductName();
    auto db = QSqlDatabase::addDatabase("QSQLITE");
    QString error = Library::open(db);
    if (!error.isEmpty()) {
        qCritical() << "Не удалось открыть SQLite";
        QMessageBox::critical(nullptr, "SQLite", error);
        return 1;
    }
    MainWindow window;
    window.show();
    int result = app.exec();
    qInstallMessageHandler(nullptr);
    return result;
}
