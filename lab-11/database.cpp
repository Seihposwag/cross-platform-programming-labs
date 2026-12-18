#include "database.h"
#include <QDir>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDebug>

QString Database::path()
{
    QString dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath("phonebook.sqlite");
}
QSqlDatabase Database::connection() const
{
    return QSqlDatabase::database("phonebook",false);
}
bool Database::open(QString *error)
{
    auto db=QSqlDatabase::addDatabase("QSQLITE","phonebook");
    db.setDatabaseName(path());
    if(!db.open()){*error=db.lastError().text();return false;}
    return true;
}
bool Database::ensureSchema(QString *error)
{
    QSqlQuery query(connection());
    if(!query.exec("CREATE TABLE IF NOT EXISTS contacts ("
                   "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                   "name TEXT NOT NULL, phone TEXT NOT NULL UNIQUE,"
                   "email TEXT, grp TEXT NOT NULL DEFAULT 'Общие')") ||
       !query.exec("CREATE INDEX IF NOT EXISTS idx_contacts_name ON contacts(name)")){
        *error=query.lastError().text();return false;
    }
    return true;
}
int Database::contactCount() const
{
    QSqlQuery query(connection());
    if(query.exec("SELECT COUNT(*) FROM contacts")&&query.next())return query.value(0).toInt();
    return -1;
}
QStringList Database::groups() const
{
    QStringList result;
    QSqlQuery query(connection());
    if(query.exec("SELECT DISTINCT grp FROM contacts ORDER BY grp"))
        while(query.next())result.append(query.value(0).toString());
    return result;
}
bool Database::bulkInsert(const QList<Contact> &contacts, QString *error)
{
    auto db=connection();
    if(!db.transaction()){*error=db.lastError().text();return false;}
    QSqlQuery query(db);
    if(!query.prepare("INSERT INTO contacts(name,phone,email,grp) VALUES(?,?,?,?)")){
        *error=query.lastError().text();db.rollback();return false;
    }
    for(const auto &c:contacts){
        query.bindValue(0,c.name);query.bindValue(1,c.phone);
        query.bindValue(2,c.email);query.bindValue(3,c.group);
        if(!query.exec()){*error=query.lastError().text();db.rollback();return false;}
    }
    query.finish();
    if(!db.commit()){*error=db.lastError().text();db.rollback();return false;}
    return true;
}
bool Database::seedIfEmpty(QString *error)
{
    int count=contactCount();
    if(count<0){*error=QStringLiteral("Ошибка подсчёта контактов");return false;}
    if(count>0)return true;
    return bulkInsert({
        {QStringLiteral("Анна Иванова"),"+79001110001","anna@example.com",QStringLiteral("Друзья")},
        {QStringLiteral("Иван Петров"),"+79001110002","ivan@example.com",QStringLiteral("Работа")},
        {QStringLiteral("Мария Сидорова"),"+79001110003","maria@example.com",QStringLiteral("Семья")},
        {QStringLiteral("Олег Смирнов"),"+79001110004","oleg@example.com",QStringLiteral("Работа")},
        {QStringLiteral("Елена Волкова"),"+79001110005","elena@example.com",QStringLiteral("Друзья")}
    },error);
}
Database::~Database()
{
    if(QSqlDatabase::contains("phonebook")){
        connection().close();
        QSqlDatabase::removeDatabase("phonebook");
        qDebug()<<"[DB] connection closed and removed";
    }
}
