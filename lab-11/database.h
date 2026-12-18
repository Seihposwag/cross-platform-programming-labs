#pragma once
#include <QSqlDatabase>
#include <QStringList>
#include <QList>

struct Contact
{
    QString name;
    QString phone;
    QString email;
    QString group;
};

class Database
{
public:
    ~Database();
    bool open(QString *error);
    bool ensureSchema(QString *error);
    bool seedIfEmpty(QString *error);
    bool bulkInsert(const QList<Contact> &contacts, QString *error);
    int contactCount() const;
    QStringList groups() const;
    QSqlDatabase connection() const;
    static QString path();
};
