#pragma once
#include <QtNetwork>

// Передаёт выбранную карточку второму экземпляру на этом компьютере.
class Exchange : public QTcpServer
{
    Q_OBJECT
public:
    explicit Exchange(QObject *parent);
    void send(quint16 port, QJsonObject film);

signals:
    void incoming(QJsonObject film);
    void message(QString text);
};
