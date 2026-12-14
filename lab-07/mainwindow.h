#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QLineEdit;
class QPlainTextEdit;
class QLabel;
class DigitFilter;
class HotkeyFilter;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    bool event(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    bool onSave();
    void onNew();
    void onFind();
    void toggleFilter(bool on);

private:
    void log(const QString &line);

    QLineEdit *m_digitEdit;
    QLineEdit *m_plainEdit;
    QPlainTextEdit *m_log;
    QLabel *m_status;
    DigitFilter *m_digitFilter;
    HotkeyFilter *m_hotkeyFilter;
    int m_blockedCount = 0;
};

#endif
