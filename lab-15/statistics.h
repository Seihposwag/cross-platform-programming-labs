#pragma once
#include <QList>
#include <QString>

struct Summary
{
    int count = 0;
    double total = 0;
    double average = 0;
    double minimum = 0;
    double maximum = 0;
};

namespace Statistics {
bool summarize(const QList<double> &values, Summary *out, QString *error);
}
