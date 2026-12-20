#pragma once
#include <QtSql>
#include <functional>

// Соединение принадлежит потоку, из которого вызвана операция.
namespace Library {
enum Column { Id, Title, Year, Genre, Rating, Status, Description, Poster };
QString folder();
QString open(QSqlDatabase db);
QString write(QSqlDatabase db, QJsonArray rows, std::function<void(int)> progress = {});
QString remove(QSqlDatabase db, QString id);
QJsonObject object(QSqlRecord row);
QByteArray snapshot(QSqlDatabase db, QString &error);
void installLogger();
void log(QString action);
}
