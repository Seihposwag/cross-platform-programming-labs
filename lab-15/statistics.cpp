#include "statistics.h"
#include <QtGlobal>

bool Statistics::summarize(const QList<double> &values, Summary *out, QString *error)
{
    Q_ASSERT_X(out != nullptr, "Statistics::summarize", "Missing output");
    if (!out || values.isEmpty()) {
        if (error)
            *error = out ? "Нет записей для расчёта" : "Не задан результат";
        return false;
    }

    Summary result;
    result.minimum = result.maximum = values.first();
    for (double value : values) {
        result.total += value;
        result.minimum = qMin(result.minimum, value);
        result.maximum = qMax(result.maximum, value);
        ++result.count;
    }
    Q_ASSERT(result.count == values.size());
    result.average = result.total / result.count;
    *out = result;
    return true;
}
