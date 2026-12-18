#include "mainwindow.h"
#include <QApplication>
int main(int argc,char **argv)
{
    QApplication app(argc,argv);
    QCoreApplication::setOrganizationName("University");
    QCoreApplication::setApplicationName("WeatherDiary");
    MainWindow window;
    window.show();
    return app.exec();
}
