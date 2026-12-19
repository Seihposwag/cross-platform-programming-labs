#include <QApplication>
#include "formwindow.h"

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    if (GetConsoleOutputCP() != 0)
        SetConsoleOutputCP(CP_UTF8);
#endif
    QApplication app(argc, argv);
    FormWindow window;
    window.show();
    return app.exec();
}
