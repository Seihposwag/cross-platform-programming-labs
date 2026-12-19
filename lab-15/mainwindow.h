#pragma once
#include <QtWidgets>

class MainWindow : public QWidget
{
public:
    explicit MainWindow(const QString &directory);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    friend int scenario(MainWindow &window);
    void addRecord();
    void removeRecord();
    void saveToFile();
    void openFromFile();
    void showSummary();
    void showLog();
    void refresh();
    void report(const QString &text, bool critical = false);
    int invalidField(const QStringList &values) const;
    QJsonObject record(const QStringList &values) const;

    const QStringList labels{"Имя", "Почта", "Телефон", "Возраст", "Сумма", "Код"};
    const QStringList keys{"name", "email", "phone", "age", "amount", "code"};
    QList<QLineEdit *> fields;
    QJsonArray records;
    QTableWidget *table;
    QLabel *status, *summary;
    QString path;
};
