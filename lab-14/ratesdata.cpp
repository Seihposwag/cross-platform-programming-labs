#include "ratesdata.h"
#include <cmath>
#include <QTimeZone>

bool RateTable::parse(const QJsonObject &object,QString &error)
{
    auto values=object.value("rates").toObject();
    QString code=object.value("base_code").toString();
    if(object.value("result").toString()!="success"||code.isEmpty()||values.isEmpty()){
        error=QStringLiteral("Некорректный ответ API");return false;
    }
    QMap<QString,double> parsed;
    for(auto it=values.begin();it!=values.end();++it){
        double value=it.value().toDouble();
        if(it.key().size()!=3||!it.value().isDouble()||!std::isfinite(value)||value<=0)continue;
        parsed.insert(it.key(),value);
    }
    if(!parsed.contains(code)||qAbs(parsed.value(code)-1)>0.000001){
        error=QStringLiteral("Нет корректного базового курса");return false;
    }
    base=code;
    updated=QDateTime::fromSecsSinceEpoch(object.value("time_last_update_unix").toInteger(),QTimeZone::UTC);
    rates=parsed;return true;
}
double RateTable::convert(double amount,const QString &from,const QString &to) const
{
    return amount/rates.value(from)*rates.value(to);
}
