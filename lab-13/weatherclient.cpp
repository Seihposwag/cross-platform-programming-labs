#include "weatherclient.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrlQuery>

WeatherClient::WeatherClient(QObject *parent):QObject(parent){}
QString WeatherClient::dataDirectory()
{
    QString path=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(path);return path;
}
QString WeatherClient::cachePath(const QString &city) const
{
    QString dir=QDir(dataDirectory()).filePath("cache");
    QDir().mkpath(dir);
    QByteArray hash=QCryptographicHash::hash(city.trimmed().toCaseFolded().toUtf8(),QCryptographicHash::Sha256).toHex();
    return QDir(dir).filePath(QString::fromLatin1(hash)+".json");
}
bool WeatherClient::decode(const QByteArray &bytes,QJsonObject &root,QString &error)
{
    QJsonParseError parse;
    auto doc=QJsonDocument::fromJson(bytes,&parse);
    if(parse.error!=QJsonParseError::NoError||!doc.isObject()){
        error=QStringLiteral("Некорректный JSON: %1").arg(parse.errorString());return false;
    }
    root=doc.object();
    if(root.value("error").toBool()){
        error=root.value("reason").toString(QStringLiteral("Ошибка API"));return false;
    }
    return true;
}
void WeatherClient::cancel()
{
    if(!m_pending)return;
    auto *reply=m_pending;
    m_pending=nullptr;
    emit logLine(QStringLiteral("[CANCEL] предыдущий запрос отменён"));
    reply->abort();
}
void WeatherClient::requestWeather(const QString &city)
{
    cancel();m_city=city;
    QUrl url("https://geocoding-api.open-meteo.com/v1/search");
    QUrlQuery query;query.addQueryItem("name",city);query.addQueryItem("count","1");
    query.addQueryItem("language","ru");query.addQueryItem("format","json");url.setQuery(query);
    emit stageChanged(QStringLiteral("Поиск координат города"));
    get(url,false);
}
void WeatherClient::get(const QUrl &url,bool forecast)
{
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent","WeatherDiary/1.0");
    request.setTransferTimeout(8000);
    emit logLine("[HTTP] GET "+url.toString());
    auto *reply=m_manager.get(request);
    m_pending=reply;
    connect(reply,&QNetworkReply::finished,this,[this,reply,forecast]{finished(reply,forecast);});
}
void WeatherClient::finished(QNetworkReply *reply,bool forecast)
{
    reply->deleteLater();
    if(reply!=m_pending)return;
    m_pending=nullptr;
    int status=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    QByteArray bytes;
    if(reply->isOpen())bytes=reply->readAll();
    emit logLine(QStringLiteral("[HTTP] код %1").arg(status));
    if(reply->error()!=QNetworkReply::NoError||status!=200){
        QJsonObject body;QString apiError;
        decode(bytes,body,apiError);
        QString error=reply->error()==QNetworkReply::TimeoutError?QStringLiteral("Таймаут запроса"):reply->errorString();
        if(body.value("error").toBool())error=apiError;
        emit requestFailed(error);return;
    }
    QJsonObject root;QString error;
    if(!decode(bytes,root,error)){emit requestFailed(error);return;}
    if(!forecast){
        if(!Place::parse(root,m_place,error)){emit requestFailed(error);return;}
        m_search=root;
        emit logLine(QStringLiteral("[GEO] %1 (%2, %3)").arg(m_place.name).arg(m_place.latitude).arg(m_place.longitude));
        QUrl url("https://api.open-meteo.com/v1/forecast");
        QUrlQuery query;
        query.addQueryItem("latitude",QString::number(m_place.latitude,'f',4));
        query.addQueryItem("longitude",QString::number(m_place.longitude,'f',4));
        query.addQueryItem("current","temperature_2m,relative_humidity_2m,apparent_temperature,pressure_msl,wind_speed_10m,weather_code");
        query.addQueryItem("timezone","auto");query.addQueryItem("wind_speed_unit","ms");url.setQuery(query);
        emit stageChanged(QStringLiteral("Запрос текущей погоды"));get(url,true);return;
    }
    WeatherData data;
    if(!WeatherData::parse(root,m_place,data,error)){emit requestFailed(error);return;}
    if(saveCache(root,error))emit logLine(QStringLiteral("[CACHE] сохранён ответ для %1").arg(m_city));
    else emit logLine("[CACHE] "+error);
    emit weatherReceived(data,QDateTime::currentDateTime());
}
bool WeatherClient::saveCache(const QJsonObject &forecast,QString &error)
{
    QSaveFile file(cachePath(m_city));
    QByteArray bytes=QJsonDocument(QJsonObject{{"search",m_search},{"forecast",forecast},{"saved",QDateTime::currentDateTime().toString(Qt::ISODate)}}).toJson();
    if(!file.open(QIODevice::WriteOnly)||file.write(bytes)!=bytes.size()||!file.commit()){
        error=file.errorString();return false;
    }
    return true;
}
bool WeatherClient::loadCache(const QString &city,WeatherData &data,QDateTime &saved,QString &error)
{
    QFile file(cachePath(city));
    if(!file.open(QIODevice::ReadOnly)){error=QStringLiteral("Кэш города не найден");return false;}
    QJsonObject root;
    if(!decode(file.readAll(),root,error))return false;
    Place place;
    saved=QDateTime::fromString(root.value("saved").toString(),Qt::ISODate);
    if(!saved.isValid()){error=QStringLiteral("Некорректное время кэша");return false;}
    return Place::parse(root.value("search").toObject(),place,error)&&WeatherData::parse(root.value("forecast").toObject(),place,data,error);
}
