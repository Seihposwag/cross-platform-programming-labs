#pragma once
#include <QWidget>
#include "ratesclient.h"
#include "exchangeio.h"
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QTableWidget;
class QPlainTextEdit;
class QCloseEvent;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow();
protected:
    void closeEvent(QCloseEvent *event) override;
private slots:
    void refresh();
    void showCache();
    void demo();
    void convert();
    void compare();
    void clear();
private:
    void display(const RateTable &table,const QString &source);
    bool readCache(bool allowOld);
    void transfer(const QString &format,bool importing);
    void showJournal();
    void saveJournal();
    void log(const QString &text);
    RatesClient m_client;
    RateTable m_rates;
    Records m_records;
    QString m_source;
    QComboBox *m_from;
    QComboBox *m_to;
    QDoubleSpinBox *m_amount;
    QLabel *m_info;
    QLabel *m_result;
    QTableWidget *m_table;
    QTableWidget *m_journal;
    QTableWidget *m_comparison;
    QPlainTextEdit *m_log;
};
