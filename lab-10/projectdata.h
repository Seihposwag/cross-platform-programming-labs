#pragma once
#include <QDateTime>
#include <QList>
#include <QString>

struct ProjectItem
{
    QString title;
    QString comment;
    int priority = 0;
    QDateTime created;
};

class ProjectData
{
public:
    QList<ProjectItem> items;
    QString lastDirectory;
    static QString storageDirectory();
    static QString defaultJsonPath();
    bool saveJson(const QString &path, QString *error) const;
    bool loadJson(const QString &path, QString *error);
    bool exportText(const QString &path, QString *error) const;
    bool importText(const QString &path, QString *error);
    bool saveBinary(const QString &path, QString *error) const;
    bool loadBinary(const QString &path, QString *error);
};
