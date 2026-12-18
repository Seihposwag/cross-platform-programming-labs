#pragma once
#include "weatherdata.h"
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QDateTime>

class WeatherClient : public QObject
{
    Q_OBJECT
public:
    explicit WeatherClient(QObject *parent=nullptr);
    void requestWeather(const QString &city);
    void cancel();
    bool loadCache(const QString &city,WeatherData &data,QDateTime &saved,QString &error);
    static QString dataDirectory();
    static bool decode(const QByteArray &bytes,QJsonObject &root,QString &error);
signals:
    void weatherReceived(const WeatherData &data,const QDateTime &saved);
    void requestFailed(const QString &message);
    void logLine(const QString &message);
    void stageChanged(const QString &stage);
private:
    void get(const QUrl &url,bool forecast);
    void finished(QNetworkReply *reply,bool forecast);
    QString cachePath(const QString &city) const;
    bool saveCache(const QJsonObject &forecast,QString &error);
    QNetworkAccessManager m_manager;
    QNetworkReply *m_pending=nullptr;
    QString m_city;
    Place m_place;
    QJsonObject m_search;
};
