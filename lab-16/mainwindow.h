#pragma once
#include <QWidget>

class QLabel;
class QTableWidget;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow();
    bool passed() const { return ok; }

public slots:
    void check();
    void showAbout();

private:
    void row(QString name, QString value, bool success = true);
    QString databaseTest();
    QLabel *status;
    QTableWidget *table;
    bool ok = false;
};
