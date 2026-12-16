#include "projectdata.h"
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringConverter>
#include <QTextStream>

QString ProjectData::storageDirectory()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(path);
    return path;
}
QString ProjectData::defaultJsonPath()
{
    return QDir(storageDirectory()).filePath("project.json");
}
bool ProjectData::saveJson(const QString &path, QString *error) const
{
    QJsonArray array;
    for (const auto &item : items)
        array.append(QJsonObject{{"title",item.title},{"comment",item.comment},
                                  {"priority",item.priority},{"created",item.created.toString(Qt::ISODate)}});
    QByteArray bytes = QJsonDocument(QJsonObject{{"version",1},{"lastDirectory",lastDirectory},{"items",array}}).toJson();
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        *error = file.errorString();
        return false;
    }
    return true;
}
bool ProjectData::loadJson(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) { *error=file.errorString(); return false; }
    QJsonParseError parse;
    auto doc=QJsonDocument::fromJson(file.readAll(), &parse);
    auto object=doc.object();
    if (parse.error!=QJsonParseError::NoError || object.value("version").toInt()!=1 || !object.value("items").isArray()) {
        *error=QStringLiteral("Некорректный формат JSON"); return false;
    }
    QList<ProjectItem> loaded;
    for (const auto &value : object.value("items").toArray()) {
        auto row=value.toObject();
        ProjectItem item{row.value("title").toString(),row.value("comment").toString(),
                         row.value("priority").toInt(),QDateTime::fromString(row.value("created").toString(),Qt::ISODate)};
        if (item.title.isEmpty() || !item.created.isValid()) {
            *error=QStringLiteral("Некорректная запись JSON"); return false;
        }
        loaded.append(item);
    }
    items=loaded;
    lastDirectory=object.value("lastDirectory").toString();
    return true;
}
bool ProjectData::exportText(const QString &path, QString *error) const
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly|QIODevice::Text)) { *error=file.errorString(); return false; }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out<<"title\tcomment\tpriority\tcreated\n";
    for (const auto &item : items)
        out<<item.title<<"\t"<<item.comment<<"\t"<<item.priority<<"\t"<<item.created.toString(Qt::ISODate)<<"\n";
    out.flush();
    if (out.status()!=QTextStream::Ok || !file.commit()) { *error=file.errorString(); return false; }
    return true;
}
bool ProjectData::importText(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly|QIODevice::Text)) { *error=file.errorString(); return false; }
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    if (in.readLine()!="title\tcomment\tpriority\tcreated") { *error=QStringLiteral("Неверный заголовок TXT"); return false; }
    QList<ProjectItem> loaded;
    while (!in.atEnd()) {
        auto columns=in.readLine().split('\t');
        bool ok=false;
        if (columns.size()!=4) { *error=QStringLiteral("Неверная строка TXT"); return false; }
        int priority=columns[2].toInt(&ok);
        auto date=QDateTime::fromString(columns[3],Qt::ISODate);
        if (!ok || !date.isValid() || columns[0].isEmpty()) { *error=QStringLiteral("Неверные данные TXT"); return false; }
        loaded.append({columns[0],columns[1],priority,date});
    }
    if (in.status()!=QTextStream::Ok) { *error=QStringLiteral("Ошибка чтения TXT"); return false; }
    items=loaded;
    return true;
}
bool ProjectData::saveBinary(const QString &path, QString *error) const
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) { *error=file.errorString(); return false; }
    QDataStream out(&file);
    out.setVersion(QDataStream::Qt_6_0);
    out<<quint32(0x464D4431)<<quint32(1)<<quint32(items.size());
    for (const auto &item : items)
        out<<item.title<<item.comment<<qint32(item.priority)<<item.created;
    if (out.status()!=QDataStream::Ok || !file.commit()) { *error=file.errorString(); return false; }
    return true;
}
bool ProjectData::loadBinary(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) { *error=file.errorString(); return false; }
    QDataStream in(&file);
    in.setVersion(QDataStream::Qt_6_0);
    quint32 magic=0,version=0,count=0;
    in>>magic>>version>>count;
    if (magic!=0x464D4431 || version!=1 || count>100000) { *error=QStringLiteral("Неверное магическое число или версия FMD"); return false; }
    QList<ProjectItem> loaded;
    for (quint32 i=0;i<count;++i) {
        ProjectItem item;
        qint32 priority;
        in>>item.title>>item.comment>>priority>>item.created;
        item.priority=priority;
        if (in.status()!=QDataStream::Ok || item.title.isEmpty() || !item.created.isValid()) {
            *error=QStringLiteral("Повреждённые данные FMD"); return false;
        }
        loaded.append(item);
    }
    if (!in.atEnd()) { *error=QStringLiteral("Лишние данные FMD"); return false; }
    items=loaded;
    return true;
}
