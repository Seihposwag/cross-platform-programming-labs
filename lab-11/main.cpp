#include "mainwindow.h"
#include <QApplication>
int main(int argc,char **argv)
{
    QApplication app(argc,argv);
    QCoreApplication::setOrganizationName("University");
    QCoreApplication::setApplicationName("PhoneBook");
    MainWindow window;
    window.show();
    return app.exec();
}
