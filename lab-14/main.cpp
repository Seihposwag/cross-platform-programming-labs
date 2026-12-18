#include "mainwindow.h"
#include <QApplication>
int main(int argc,char **argv)
{
    QApplication app(argc,argv);
    QCoreApplication::setOrganizationName("University");
    QCoreApplication::setApplicationName("CurrencyConverter");
    MainWindow window;
    window.show();
    return app.exec();
}
