#pragma once
#include <QWidget>
#include <QHash>
#include <QHostAddress>
#include "udpchat.h"
class QLineEdit;
class QSpinBox;
class QListWidget;
class QPlainTextEdit;
class QCheckBox;
class QPushButton;
class QCloseEvent;

struct PendingAck
{
    qint64 time;
    QHostAddress address;
    quint16 port;
};
class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow();
protected:
    void closeEvent(QCloseEvent *event) override;
private slots:
    void toggleNetwork();
    void sendMessage();
    void checkTimeouts();
private:
    void log(const QString &message);
    void problem(const QString &message);
    UdpChat m_chat;
    QLineEdit *m_name;
    QSpinBox *m_port;
    QLineEdit *m_address;
    QSpinBox *m_targetPort;
    QLineEdit *m_text;
    QCheckBox *m_ack;
    QPushButton *m_toggle;
    QListWidget *m_peers;
    QPlainTextEdit *m_out;
    QPlainTextEdit *m_in;
    QPlainTextEdit *m_log;
    QHash<QString,PendingAck> m_pending;
};
