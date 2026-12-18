#include "udpchat.h"
#include "protocol.h"
#include <QNetworkInterface>
#include <QSet>
#include <QUuid>

UdpChat::UdpChat(QObject *parent):QObject(parent),m_id(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    connect(&m_chat,&QUdpSocket::readyRead,this,[this]{receive(&m_chat);});
    connect(&m_discovery,&QUdpSocket::readyRead,this,[this]{receive(&m_discovery);});
}
bool UdpChat::start(const QString &name,quint16 port,QString &error)
{
    if(running())return true;
    if(name.trimmed().isEmpty()||port==Protocol::DiscoveryPort||port==0){
        error=QStringLiteral("Укажите имя и отдельный порт чата");return false;
    }
    if(!m_chat.bind(QHostAddress::AnyIPv4,port,QUdpSocket::DontShareAddress)){
        error=m_chat.errorString();return false;
    }
    if(!m_discovery.bind(QHostAddress::AnyIPv4,Protocol::DiscoveryPort,QUdpSocket::ShareAddress|QUdpSocket::ReuseAddressHint)){
        error=m_discovery.errorString();m_chat.close();return false;
    }
    m_name=name;m_port=port;
    emit logLine(QStringLiteral("[BIND] чат %1, обнаружение %2").arg(port).arg(Protocol::DiscoveryPort));
    emit logLine("[LOCAL] "+localAddresses().join(", "));
    discover();return true;
}
bool UdpChat::running() const{return m_chat.state()==QAbstractSocket::BoundState;}
void UdpChat::stop()
{
    if(running())broadcast("bye");
    m_chat.close();m_discovery.close();m_port=0;
}
QJsonObject UdpChat::packet(const QString &type) const
{
    return {{"type",type},{"id",m_id},{"name",m_name},{"port",int(m_port)}};
}
QStringList UdpChat::localAddresses()
{
    QStringList result;
    for(const auto &address:QNetworkInterface::allAddresses())
        if(address.protocol()==QAbstractSocket::IPv4Protocol)result.append(address.toString());
    return result;
}
bool UdpChat::send(const QJsonObject &object,const QHostAddress &address,quint16 port,QString &error)
{
    if(!running()){error=QStringLiteral("Сеть не запущена");return false;}
    QByteArray bytes=Protocol::encode(object);
    if(bytes.size()>Protocol::MaxSize){
        error=QStringLiteral("Пакет %1 байт превышает лимит 1400: возможна фрагментация").arg(bytes.size());return false;
    }
    if(m_chat.writeDatagram(bytes,address,port)!=bytes.size()){error=m_chat.errorString();return false;}
    return true;
}
void UdpChat::broadcast(const QString &type)
{
    QSet<QHostAddress> targets;
    for(const auto &interface:QNetworkInterface::allInterfaces()){
        if(!interface.flags().testFlag(QNetworkInterface::IsUp))continue;
        for(const auto &entry:interface.addressEntries())
            if(entry.ip().protocol()==QAbstractSocket::IPv4Protocol&&!entry.broadcast().isNull())targets.insert(entry.broadcast());
    }
    targets.insert(QHostAddress("127.255.255.255"));
    int count=0;
    for(const auto &address:targets){
        QString error;
        if(send(packet(type),address,Protocol::DiscoveryPort,error))++count;
        else emit logLine("[NET] "+error);
    }
    emit logLine(QStringLiteral("[%1] адресов: %2").arg(type=="bye"?"BYE":"DISCOVER").arg(count));
}
void UdpChat::discover(){if(running())broadcast("hello");}
QString UdpChat::sendMessage(const QHostAddress &address,quint16 port,const QString &text,bool ack,QString &error)
{
    if(text.trimmed().isEmpty()){error=QStringLiteral("Пустое сообщение");return {};}
    QString id=QUuid::createUuid().toString(QUuid::WithoutBraces);
    auto object=packet("msg");
    object["messageId"]=id;object["text"]=text;object["ack"]=ack;
    if(!send(object,address,port,error))return {};
    return id;
}
void UdpChat::receive(QUdpSocket *socket)
{
    while(socket->hasPendingDatagrams()){
        QByteArray bytes;
        bytes.resize(int(socket->pendingDatagramSize()));
        QHostAddress address;quint16 senderPort=0;
        if(socket->readDatagram(bytes.data(),bytes.size(),&address,&senderPort)<0)continue;
        QJsonObject object;QString error;
        if(!Protocol::decode(bytes,object,error)){emit logLine("[DROP] "+error);continue;}
        QString id=object.value("id").toString();
        if(id==m_id)continue;
        QString type=object.value("type").toString();
        QString name=object.value("name").toString();
        int port=object.value("port").toInt();
        if(type=="bye"){emit peerLeft(id);emit logLine("[BYE] "+name);continue;}
        if(port<1||port>65535||port!=senderPort)continue;
        if(type=="hello"||type=="reply"){
            emit peerFound(id,name,address,quint16(port));
            emit logLine("["+type.toUpper()+"] "+name);
            if(type=="hello"&&!send(packet("reply"),address,senderPort,error))emit logLine("[NET] "+error);
        }else if(type=="msg"){
            QString messageId=object.value("messageId").toString();
            if(messageId.isEmpty()||!object.value("text").isString())continue;
            emit messageReceived(name,object.value("text").toString(),address,senderPort);
            if(object.value("ack").toBool()){
                auto ack=packet("ack");ack["messageId"]=messageId;
                if(!send(ack,address,senderPort,error))emit logLine("[NET] "+error);
            }
        }else if(type=="ack"){
            emit ackReceived(object.value("messageId").toString(),address,senderPort);
        }
    }
}
