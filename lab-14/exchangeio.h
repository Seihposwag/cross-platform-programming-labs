#pragma once
#include <QStringList>
#include <QList>

using Records=QList<QStringList>;
namespace ExchangeIO {
bool save(const QString &path,const QString &format,const Records &records,QString &error);
bool load(const QString &path,const QString &format,Records &records,int &skipped,QString &error);
}
