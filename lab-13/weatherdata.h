#pragma once
#include <QJsonObject>
#include <QString>

struct Place
{
    QString name;
    QString country;
    double latitude=0;
    double longitude=0;
    static bool parse(const QJsonObject &root, Place &place, QString &error);
};

struct WeatherData
{
    QString city;
    QString country;
    QString time;
    double temperature=0;
    double apparent=0;
    double humidity=0;
    double pressure=0;
    double wind=0;
    int code=0;
    QString description() const;
    static bool parse(const QJsonObject &root,const Place &place,WeatherData &data,QString &error);
};
