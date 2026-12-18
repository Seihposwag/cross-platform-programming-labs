#include "protocol.h"
#include <QJsonDocument>

QByteArray Protocol::encode(const QJsonObject &packet)
{
    return QJsonDocument(packet).toJson(QJsonDocument::Compact);
}

bool Protocol::decode(const QByteArray &bytes, QJsonObject &packet, QString &error)
{
    if(bytes.isEmpty()||bytes.size()>MaxSize){
        error=QStringLiteral("Недопустимый размер пакета");return false;
    }
    QJsonParseError parse;
    auto doc=QJsonDocument::fromJson(bytes,&parse);
    if(parse.error!=QJsonParseError::NoError||!doc.isObject()){
        error=QStringLiteral("Некорректный JSON");return false;
    }
    packet=doc.object();
    if(packet.value("type").toString().isEmpty()||packet.value("id").toString().isEmpty()){
        error=QStringLiteral("Нет полей type и id");return false;
    }
    return true;
}
