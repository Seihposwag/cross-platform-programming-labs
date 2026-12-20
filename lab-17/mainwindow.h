#pragma once
#include "platformservices.h"
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QCheckBox>

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(PlatformServices &services);
    void saveReport();
    void hideToTray();
    void showHelp();
protected:
    void closeEvent(QCloseEvent *event) override;
private:
    PlatformServices &m_services;
    QPlainTextEdit *m_log;
    QCheckBox *m_close;
};
