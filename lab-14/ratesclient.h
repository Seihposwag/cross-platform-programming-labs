#pragma once
#include "ratesdata.h"
#include <QObject>
#include <QNetworkAccessManager>

class RatesClient : public QObject
{
    Q_OBJECT
public:
    explicit RatesClient(QObject *parent=nullptr);
    void request();
    void cancel();
    bool cache(RateTable &table,qint64 &age,bool allowOld,QString &error);
    static QString dataDirectory();
signals:
    void ready(const RateTable &table);
    void failed(const QString &error);
    void logLine(const QString &message);
private:
    QNetworkAccessManager m_manager;
    QNetworkReply *m_reply=nullptr;
};
