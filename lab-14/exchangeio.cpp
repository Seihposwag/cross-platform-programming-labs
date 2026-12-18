#include "exchangeio.h"
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <cmath>

namespace {
const QStringList columns={"time","from","to","amount","result","source"};
bool valid(const QStringList &row)
{
    if(row.size()!=6||!QDateTime::fromString(row[0],Qt::ISODateWithMs).isValid()||row[1].size()!=3||row[2].size()!=3||row[5].isEmpty())return false;
    for(const auto &field:row)if(field.contains(',')||field.contains('\n')||field.contains('\r'))return false;
    bool a=false,b=false;
    double amount=row[3].toDouble(&a),result=row[4].toDouble(&b);
    return a&&b&&std::isfinite(amount)&&std::isfinite(result)&&amount>=0&&result>=0;
}
}
bool ExchangeIO::save(const QString &path,const QString &format,const Records &records,QString &error)
{
    QByteArray bytes;
    if(format=="json"){
        QJsonArray rows;
        for(const auto &row:records){
            QJsonObject item;
            for(int i=0;i<columns.size();++i)item.insert(columns[i],row[i]);
            rows.append(item);
        }
        bytes=QJsonDocument(QJsonObject{{"version",1},{"records",rows}}).toJson();
    }else if(format=="xml"){
        QXmlStreamWriter writer(&bytes);
        writer.setAutoFormatting(true);writer.writeStartDocument();writer.writeStartElement("records");writer.writeAttribute("version","1");
        for(const auto &row:records){
            writer.writeStartElement("record");
            for(int i=0;i<columns.size();++i)writer.writeTextElement(columns[i],row[i]);
            writer.writeEndElement();
        }
        writer.writeEndElement();writer.writeEndDocument();
    }else if(format=="csv"){
        bytes="version,1\n"+columns.join(',').toUtf8()+"\n";
        for(const auto &row:records)bytes+=row.join(',').toUtf8()+"\n";
    }else{error=QStringLiteral("Неизвестный формат");return false;}
    QSaveFile file(path);
    if(!file.open(QIODevice::WriteOnly)||file.write(bytes)!=bytes.size()||!file.commit()){
        error=file.errorString();return false;
    }
    return true;
}
bool ExchangeIO::load(const QString &path,const QString &format,Records &records,int &skipped,QString &error)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)){error=file.errorString();return false;}
    QByteArray bytes=file.readAll();
    Records parsed;skipped=0;
    auto append=[&](const QStringList &row){
        if(!valid(row)){++skipped;return;}
        if(!parsed.contains(row))parsed.append(row);
    };
    if(format=="json"){
        QJsonParseError parse;
        auto doc=QJsonDocument::fromJson(bytes,&parse);
        auto root=doc.object();
        if(parse.error!=QJsonParseError::NoError||root.value("version").toInt()!=1||!root.value("records").isArray()){
            error=QStringLiteral("Неверный JSON");return false;
        }
        for(const auto &value:root.value("records").toArray()){
            QStringList row;
            for(const auto &key:columns)row.append(value.toObject().value(key).toString());
            append(row);
        }
    }else if(format=="xml"){
        QXmlStreamReader reader(bytes);
        if(!reader.readNextStartElement()||reader.name()!=QStringLiteral("records")||reader.attributes().value("version")!=QStringLiteral("1")){
            error=QStringLiteral("Неверный XML");return false;
        }
        while(reader.readNextStartElement()){
            if(reader.name()!=QStringLiteral("record")){reader.skipCurrentElement();++skipped;continue;}
            QMap<QString,QString> fields;
            while(reader.readNextStartElement()){
                QString key=reader.name().toString();
                fields[key]=reader.readElementText();
            }
            if(reader.hasError())break;
            QStringList row;
            for(const auto &key:columns)row.append(fields.value(key));
            append(row);
        }
        if(reader.hasError()){
            if(parsed.isEmpty()){error=reader.errorString();return false;}
            ++skipped;
        }
    }else if(format=="csv"){
        QStringList lines=QString::fromUtf8(bytes).split('\n');
        if(lines.size()<2||lines[0].trimmed()!="version,1"||lines[1].trimmed()!=columns.join(',')){
            error=QStringLiteral("Неверный заголовок CSV");return false;
        }
        for(int i=2;i<lines.size();++i)if(!lines[i].trimmed().isEmpty())append(lines[i].trimmed().split(','));
    }else{error=QStringLiteral("Неизвестный формат");return false;}
    records=parsed;return true;
}
