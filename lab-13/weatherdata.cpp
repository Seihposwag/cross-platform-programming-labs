#include "weatherdata.h"
#include <QJsonArray>

bool Place::parse(const QJsonObject &root,Place &place,QString &error)
{
    auto results=root.value("results").toArray();
    if(results.isEmpty()){
        error=QStringLiteral("Город не найден");return false;
    }
    auto row=results.first().toObject();
    if(row.value("name").toString().isEmpty()||!row.value("latitude").isDouble()||!row.value("longitude").isDouble()){
        error=QStringLiteral("Некорректные координаты города");return false;
    }
    place.name=row.value("name").toString();
    place.country=row.value("country").toString();
    place.latitude=row.value("latitude").toDouble();
    place.longitude=row.value("longitude").toDouble();
    return true;
}
bool WeatherData::parse(const QJsonObject &root,const Place &place,WeatherData &data,QString &error)
{
    auto current=root.value("current").toObject();
    for(const QString &key:{"temperature_2m","apparent_temperature","relative_humidity_2m","pressure_msl","wind_speed_10m","weather_code"}){
        if(!current.value(key).isDouble()){
            error=QStringLiteral("Нет числового поля %1").arg(key);return false;
        }
    }
    if(current.value("time").toString().isEmpty()){
        error=QStringLiteral("Нет времени наблюдения");return false;
    }
    data.city=place.name;
    data.country=place.country;
    data.time=current.value("time").toString();
    data.temperature=current.value("temperature_2m").toDouble();
    data.apparent=current.value("apparent_temperature").toDouble();
    data.humidity=current.value("relative_humidity_2m").toDouble();
    data.pressure=current.value("pressure_msl").toDouble();
    data.wind=current.value("wind_speed_10m").toDouble();
    data.code=current.value("weather_code").toInt();
    return true;
}
QString WeatherData::description() const
{
    if(code==0)return QStringLiteral("Ясно");
    if(code<=3)return QStringLiteral("Облачно");
    if(code==45||code==48)return QStringLiteral("Туман");
    if(code>=51&&code<=57)return QStringLiteral("Морось");
    if(code>=61&&code<=67)return QStringLiteral("Дождь");
    if(code>=71&&code<=77)return QStringLiteral("Снег");
    if(code>=80&&code<=82)return QStringLiteral("Ливень");
    if(code==85||code==86)return QStringLiteral("Снегопад");
    if(code>=95)return QStringLiteral("Гроза");
    return QStringLiteral("Неизвестный код %1").arg(code);
}
