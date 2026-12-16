#pragma once
#include <QWidget>
#include <QSharedPointer>
#include <QFutureWatcher>
#include "fileparser.h"

class QThread;
class QLineEdit;
class QProgressBar;
class QPlainTextEdit;
class QLabel;
class QPushButton;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow();
    ~MainWindow() override;
protected:
    void closeEvent(QCloseEvent *event) override;
private:
    void start();
    void cancel();
    void generate();
    void snapshot();
    void log(const QString &message);
    void updateButtons();
    QLineEdit *m_path;
    QProgressBar *m_progress;
    QPlainTextEdit *m_result;
    QPlainTextEdit *m_log;
    QPushButton *m_start;
    QPushButton *m_cancel;
    QPushButton *m_generate;
    QPushButton *m_browse;
    QThread *m_thread = nullptr;
    QSharedPointer<ParserData> m_data;
    QFutureWatcher<QString> m_generation;
};
