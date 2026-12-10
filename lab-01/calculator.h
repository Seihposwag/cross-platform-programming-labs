#ifndef CALCULATOR_H
#define CALCULATOR_H

#include <QObject>
#include <QString>

class Calculator : public QObject
{
    Q_OBJECT

public:
    explicit Calculator(QObject *parent = nullptr);

public slots:
    void add(double a, double b);
    void subtract(double a, double b);
    void multiply(double a, double b);
    void divide(double a, double b);
    void reset();
    void factorial(int n);
    void reportError(const QString &message);

signals:
    void resultReady(double result);
    void errorOccurred(const QString &message);

private:
    void setResult(double value);

    double m_result = 0.0;
};

#endif // CALCULATOR_H
