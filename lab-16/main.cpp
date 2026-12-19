#include "mainwindow.h"
#include <QApplication>
#include <QTimer>
#include <QPixmap>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    MainWindow window;
    window.show();

    // Режим проверки пакета без ручного закрытия окна.
    if (app.arguments().contains("--check")) {
        QTimer::singleShot(250, &window, [&] {
            window.check();
            window.check();
            if (app.arguments().contains("--shots")) {
                window.grab().save("report.png");
                QTimer::singleShot(150, &window, [] {
                    auto dialog = QApplication::activeModalWidget();
                    if (dialog) {
                        dialog->grab().save("about.png");
                        dialog->close();
                    }
                });
                window.showAbout();
            }
            app.exit(window.passed() ? 0 : 1);
        });
    }
    return app.exec();
}
