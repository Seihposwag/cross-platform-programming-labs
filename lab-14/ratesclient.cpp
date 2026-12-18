#include "ratesclient.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QSaveFile>
#include <QStandardPaths>

RatesClient::RatesClient(QObject *parent):QObject(parent){}
QString RatesClient::dataDirectory()
{
    QString path=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);QDir().mkpath(path);return path;
}
void RatesClient::cancel()
{
    if(m_reply){auto *reply=m_reply;m_reply=nullptr;reply->abort();}
}
void RatesClient::request()
{
    cancel();
    QNetworkRequest request(QUrl("https://open.er-api.com/v6/latest/USD"));
    request.setRawHeader("User-Agent","CurrencyConverter/1.0");request.setTransferTimeout(15000);
    emit logLine("[HTTP] GET "+request.url().toString());
    auto *reply=m_manager.get(request);m_reply=reply;
    connect(reply,&QNetworkReply::finished,this,[this,reply]{
        reply->deleteLater();if(reply!=m_reply)return;m_reply=nullptr;
        int code=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QByteArray bytes;if(reply->isOpen())bytes=reply->readAll();
        emit logLine(QStringLiteral("[HTTP] код %1, байт %2").arg(code).arg(bytes.size()));
        if(reply->error()!=QNetworkReply::NoError||code!=200){emit failed(reply->errorString());return;}
        QJsonParseError parse;
        auto doc=QJsonDocument::fromJson(bytes,&parse);
        RateTable table;QString error;
        if(parse.error!=QJsonParseError::NoError||!table.parse(doc.object(),error)){emit failed(QStringLiteral("Ошибка JSON: ")+error);return;}
        QByteArray cached=QJsonDocument(QJsonObject{{"saved",QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},{"response",doc.object()}}).toJson();
        QSaveFile file(QDir(dataDirectory()).filePath("rates_cache.json"));
        if(file.open(QIODevice::WriteOnly)&&file.write(cached)==cached.size()&&file.commit())
            emit logLine(QStringLiteral("[CACHE] сохранено %1 байт").arg(cached.size()));
        else emit logLine("[CACHE] "+file.errorString());
        emit ready(table);
    });
}
bool RatesClient::cache(RateTable &table,qint64 &age,bool allowOld,QString &error)
{
    QFile file(QDir(dataDirectory()).filePath("rates_cache.json"));
    if(!file.open(QIODevice::ReadOnly)){error=file.errorString();return false;}
    auto doc=QJsonDocument::fromJson(file.readAll());
    auto saved=QDateTime::fromString(doc.object().value("saved").toString(),Qt::ISODate);
    if(!saved.isValid()){error=QStringLiteral("Повреждённый кэш");return false;}
    age=saved.secsTo(QDateTime::currentDateTimeUtc());
    if(age<0||(!allowOld&&age>=3600)){
        error=QStringLiteral("Кэш устарел: %1 с, предел 3600 с").arg(age);return false;
    }
    return table.parse(doc.object().value("response").toObject(),error);
}
