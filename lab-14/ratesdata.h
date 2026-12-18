#pragma once
#include <QDateTime>
#include <QJsonObject>
#include <QMap>

struct RateTable
{
    QString base;
    QDateTime updated;
    QMap<QString,double> rates;
    bool parse(const QJsonObject &object,QString &error);
    double convert(double amount,const QString &from,const QString &to) const;
};
