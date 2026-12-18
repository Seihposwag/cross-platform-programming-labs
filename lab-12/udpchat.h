#pragma once
#include <QObject>
#include <QHostAddress>
#include <QUdpSocket>
#include <QJsonObject>

class UdpChat : public QObject
{
    Q_OBJECT
public:
    explicit UdpChat(QObject *parent=nullptr);
    bool start(const QString &name,quint16 port,QString &error);
    void stop();
    bool running() const;
    void discover();
    QString sendMessage(const QHostAddress &address,quint16 port,const QString &text,bool ack,QString &error);
    static QStringList localAddresses();
signals:
    void peerFound(const QString &id,const QString &name,const QHostAddress &address,quint16 port);
    void peerLeft(const QString &id);
    void messageReceived(const QString &name,const QString &text,const QHostAddress &address,quint16 port);
    void ackReceived(const QString &messageId,const QHostAddress &address,quint16 port);
    void logLine(const QString &message);
private:
    QJsonObject packet(const QString &type) const;
    bool send(const QJsonObject &object,const QHostAddress &address,quint16 port,QString &error);
    void broadcast(const QString &type);
    void receive(QUdpSocket *socket);
    QUdpSocket m_chat;
    QUdpSocket m_discovery;
    QString m_id;
    QString m_name;
    quint16 m_port=0;
};
