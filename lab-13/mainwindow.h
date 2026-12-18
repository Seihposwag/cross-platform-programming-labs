#pragma once
#include <QWidget>
#include "weatherclient.h"
class QLineEdit;
class QLabel;
class QTableWidget;
class QPlainTextEdit;
class QCloseEvent;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow();
protected:
    void closeEvent(QCloseEvent *event) override;
private slots:
    void fetch();
    void showCache();
    void demo();
    void clearDiary();
private:
    void display(const WeatherData &data,const QString &source,const QDateTime &saved);
    void addEntry(const WeatherData &data,const QString &source);
    void saveDiary();
    void loadDiary();
    void log(const QString &message);
    void failed(const QString &message);
    bool readCache(const QString &city);
    WeatherClient m_client;
    QString m_requestedCity;
    QLineEdit *m_city;
    QLabel *m_headline;
    QLabel *m_details;
    QLabel *m_status;
    QTableWidget *m_diary;
    QPlainTextEdit *m_log;
};
