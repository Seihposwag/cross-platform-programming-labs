#include "calculator.h"

#include <QCoreApplication>
#include <QFile>
#include <QRegularExpression>
#include <QStringConverter>
#include <QStringList>
#include <QTextStream>
#include <QtNumeric>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
#ifdef Q_OS_WIN
    // QTextStream writes UTF-8 bytes, so use the same code page in the console.
    if (GetConsoleOutputCP() != 0)
        SetConsoleOutputCP(CP_UTF8);
#endif

    QTextStream in(stdin);
    QTextStream out(stdout);
    in.setEncoding(QStringConverter::Utf8);
    out.setEncoding(QStringConverter::Utf8);
    out.setRealNumberPrecision(17);

    const QString help = QStringLiteral(
        "Команды: add a b, sub a b, mul a b, div a b, factorial n, reset, help, quit\n");
    QFile history(QStringLiteral("history.txt"));
    QTextStream historyStream(&history);
    historyStream.setEncoding(QStringConverter::Utf8);
    historyStream.setRealNumberPrecision(17);

    Calculator calculator;
    QObject::connect(&calculator, &Calculator::resultReady, &app, [&out](double result) {
        out << "Результат: " << result << Qt::endl;
    });
    QObject::connect(&calculator, &Calculator::errorOccurred, &app, [&out](const QString &message) {
        out << "Ошибка: " << message << Qt::endl;
    });

    // Один сигнал результата одновременно выводит значение и сохраняет историю.
    if (history.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        QObject::connect(&calculator, &Calculator::resultReady, &app, [&historyStream](double result) {
            historyStream << result << Qt::endl;
        });
    } else {
        calculator.reportError(QStringLiteral("Не удалось открыть history.txt"));
    }

    const QRegularExpression whitespace(QStringLiteral("\\s+"));
    out << help;
    QString line;
    while (true) {
        out << "> " << Qt::flush;
        if (!in.readLineInto(&line))
            break;
        const QStringList words = line.split(whitespace, Qt::SkipEmptyParts);
        if (words.isEmpty())
            continue;

        const QString command = words.first().toLower();
        if (command == "quit" || command == "exit" || command == "help" || command == "reset") {
            if (words.size() != 1) {
                calculator.reportError(QStringLiteral("Эта команда не принимает аргументы"));
                continue;
            }
            if (command == "quit" || command == "exit")
                break;
            if (command == "help")
                out << help;
            else
                calculator.reset();
            continue;
        }

        if (command == "factorial") {
            bool valid = false;
            const int n = words.value(1).toInt(&valid);
            if (words.size() != 2 || !valid)
                calculator.reportError(QStringLiteral("Формат команды: factorial n, где n целое"));
            else
                calculator.factorial(n);
            continue;
        }

        if (command != "add" && command != "sub" && command != "mul" && command != "div") {
            calculator.reportError(QStringLiteral("Неизвестная команда"));
            continue;
        }

        if (words.size() != 3) {
            calculator.reportError(QStringLiteral("Ожидаются два операнда"));
            continue;
        }

        bool validA = false;
        bool validB = false;
        const double a = words[1].toDouble(&validA);
        const double b = words[2].toDouble(&validB);
        if (!validA || !validB || !qIsFinite(a) || !qIsFinite(b)) {
            calculator.reportError(QStringLiteral("Операнды должны быть конечными числами"));
            continue;
        }

        if (command == "add")
            calculator.add(a, b);
        else if (command == "sub")
            calculator.subtract(a, b);
        else if (command == "mul")
            calculator.multiply(a, b);
        else
            calculator.divide(a, b);
    }
}
