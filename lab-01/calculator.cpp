#include "calculator.h"

#include <QtNumeric>

Calculator::Calculator(QObject *parent) : QObject(parent)
{
}

void Calculator::setResult(double value)
{
    m_result = value;
    emit resultReady(m_result);
}

void Calculator::reportError(const QString &message)
{
    emit errorOccurred(message);
}

void Calculator::add(double a, double b) { setResult(a + b); }
void Calculator::subtract(double a, double b) { setResult(a - b); }
void Calculator::multiply(double a, double b) { setResult(a * b); }
void Calculator::reset() { setResult(0.0); }

void Calculator::divide(double a, double b)
{
    if (qFuzzyIsNull(b)) {
        reportError(QStringLiteral("Деление на ноль"));
        return;
    }
    setResult(a / b);
}

void Calculator::factorial(int n)
{
    // До 18! включительно результат представим точно в double.
    if (n < 0 || n > 18) {
        reportError(QStringLiteral("Факториал принимает целое число от 0 до 18"));
        return;
    }

    quint64 value = 1;
    for (int i = 2; i <= n; ++i)
        value *= i;
    setResult(static_cast<double>(value));
}
