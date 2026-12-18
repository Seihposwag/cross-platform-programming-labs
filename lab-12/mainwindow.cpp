#include "mainwindow.h"
#include "protocol.h"
#include <QCheckBox>
#include <QCloseEvent>
#include <QDateTime>
#include <QDebug>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow()
{
    setWindowTitle(QStringLiteral("UdpChat — локальный чат"));
    resize(850,650);
    auto *root=new QVBoxLayout(this);
    auto *settings=new QHBoxLayout;root->addLayout(settings);
    m_name=new QLineEdit(QStringLiteral("Участник"),this);m_name->setObjectName("name");
    m_port=new QSpinBox(this);m_port->setObjectName("port");m_port->setRange(1024,65535);m_port->setValue(Protocol::ChatPort);
    m_toggle=new QPushButton(QStringLiteral("Запустить"),this);
    auto *discover=new QPushButton(QStringLiteral("Найти соседей"),this);
    settings->addWidget(new QLabel(QStringLiteral("Имя:"),this));settings->addWidget(m_name);
    settings->addWidget(new QLabel(QStringLiteral("Порт:"),this));settings->addWidget(m_port);
    settings->addWidget(m_toggle);settings->addWidget(discover);
    root->addWidget(new QLabel(QStringLiteral("Соседи в сети"),this));
    m_peers=new QListWidget(this);m_peers->setMaximumHeight(95);root->addWidget(m_peers);
    auto *target=new QHBoxLayout;root->addLayout(target);
    m_address=new QLineEdit("127.0.0.1",this);m_address->setObjectName("address");
    m_targetPort=new QSpinBox(this);m_targetPort->setObjectName("targetPort");m_targetPort->setRange(1,65535);m_targetPort->setValue(45456);
    m_ack=new QCheckBox(QStringLiteral("Запрашивать ACK"),this);m_ack->setChecked(true);
    target->addWidget(new QLabel(QStringLiteral("Адрес:"),this));target->addWidget(m_address);
    target->addWidget(new QLabel(QStringLiteral("Порт:"),this));target->addWidget(m_targetPort);target->addWidget(m_ack);
    auto *sendRow=new QHBoxLayout;root->addLayout(sendRow);
    m_text=new QLineEdit(this);m_text->setObjectName("message");m_text->setPlaceholderText(QStringLiteral("Сообщение"));
    auto *sendBtn=new QPushButton(QStringLiteral("Отправить"),this);
    sendRow->addWidget(m_text,1);sendRow->addWidget(sendBtn);
    auto *messages=new QGridLayout;root->addLayout(messages,1);
    messages->addWidget(new QLabel(QStringLiteral("Отправленные"),this),0,0);
    messages->addWidget(new QLabel(QStringLiteral("Полученные"),this),0,1);
    m_out=new QPlainTextEdit(this);m_out->setObjectName("outgoing");m_out->setReadOnly(true);
    m_in=new QPlainTextEdit(this);m_in->setObjectName("incoming");m_in->setReadOnly(true);
    messages->addWidget(m_out,1,0);messages->addWidget(m_in,1,1);
    root->addWidget(new QLabel(QStringLiteral("Журнал сети"),this));
    m_log=new QPlainTextEdit(this);m_log->setObjectName("log");m_log->setReadOnly(true);root->addWidget(m_log,1);
    connect(m_toggle,&QPushButton::clicked,this,&MainWindow::toggleNetwork);
    connect(discover,&QPushButton::clicked,&m_chat,&UdpChat::discover);
    connect(sendBtn,&QPushButton::clicked,this,&MainWindow::sendMessage);
    connect(m_text,&QLineEdit::returnPressed,this,&MainWindow::sendMessage);
    connect(&m_chat,&UdpChat::logLine,this,&MainWindow::log);
    connect(&m_chat,&UdpChat::peerFound,this,[this](const QString &id,const QString &name,const QHostAddress &address,quint16 port){
        QListWidgetItem *item=nullptr;
        for(int i=0;i<m_peers->count();++i)
            if(m_peers->item(i)->data(Qt::UserRole).toString()==id){item=m_peers->item(i);break;}
        if(!item)item=new QListWidgetItem(m_peers);
        item->setText(QStringLiteral("%1 (%2:%3)").arg(name,address.toString()).arg(port));
        item->setData(Qt::UserRole,id);item->setData(Qt::UserRole+1,address.toString());item->setData(Qt::UserRole+2,port);
    });
    connect(&m_chat,&UdpChat::peerLeft,this,[this](const QString &id){
        for(int i=0;i<m_peers->count();++i)
            if(m_peers->item(i)->data(Qt::UserRole).toString()==id){delete m_peers->takeItem(i);break;}
    });
    connect(m_peers,&QListWidget::itemClicked,this,[this](QListWidgetItem *item){
        m_address->setText(item->data(Qt::UserRole+1).toString());m_targetPort->setValue(item->data(Qt::UserRole+2).toInt());
    });
    connect(&m_chat,&UdpChat::messageReceived,this,[this](const QString &name,const QString &text,const QHostAddress &address,quint16 port){
        m_in->appendPlainText(QStringLiteral("[%1] %2 (%3:%4): %5").arg(QTime::currentTime().toString("HH:mm:ss"),name,address.toString()).arg(port).arg(text));
        log("[RECV] "+name);
    });
    connect(&m_chat,&UdpChat::ackReceived,this,[this](const QString &id,const QHostAddress &address,quint16 port){
        if(!m_pending.contains(id))return;
        auto pending=m_pending.value(id);
        if(pending.address!=address||pending.port!=port)return;
        m_pending.remove(id);m_out->appendPlainText(QStringLiteral("    доставлено (ACK) %1").arg(id.left(8)));log("[ACK] "+id.left(8));
    });
    auto *timer=new QTimer(this);connect(timer,&QTimer::timeout,this,&MainWindow::checkTimeouts);timer->start(200);
    log(QStringLiteral("Укажите имя и порт, затем запустите сеть."));
}
void MainWindow::log(const QString &message){m_log->appendPlainText(message);qDebug().noquote()<<message;}
void MainWindow::problem(const QString &message){log("[ERROR] "+message);QMessageBox::warning(this,QStringLiteral("Ошибка"),message);}
void MainWindow::toggleNetwork()
{
    if(m_chat.running()){
        m_chat.stop();m_peers->clear();m_pending.clear();m_toggle->setText(QStringLiteral("Запустить"));
        m_name->setEnabled(true);m_port->setEnabled(true);return;
    }
    QString error;
    if(!m_chat.start(m_name->text(),quint16(m_port->value()),error)){problem(error);return;}
    m_toggle->setText(QStringLiteral("Остановить"));m_name->setEnabled(false);m_port->setEnabled(false);
}
void MainWindow::sendMessage()
{
    QHostAddress address;
    if(!address.setAddress(m_address->text())||address.protocol()!=QAbstractSocket::IPv4Protocol){problem(QStringLiteral("Неверный IPv4-адрес"));return;}
    quint16 port=quint16(m_targetPort->value());
    QString error;
    QString id=m_chat.sendMessage(address,port,m_text->text(),m_ack->isChecked(),error);
    if(id.isEmpty()){problem(error);return;}
    m_out->appendPlainText(QStringLiteral("[%1] %2:%3 — %4").arg(QTime::currentTime().toString("HH:mm:ss"),address.toString()).arg(port).arg(m_text->text()));
    if(m_ack->isChecked())m_pending.insert(id,{QDateTime::currentMSecsSinceEpoch(),address,port});
    log("[SEND] "+id.left(8));m_text->clear();
}
void MainWindow::checkTimeouts()
{
    qint64 now=QDateTime::currentMSecsSinceEpoch();
    const auto ids=m_pending.keys();
    for(const auto &id:ids)
        if(now-m_pending.value(id).time>=3000){
            m_pending.remove(id);m_out->appendPlainText(QStringLiteral("    подтверждение не получено %1").arg(id.left(8)));log("[TIMEOUT] "+id.left(8));
        }
}
void MainWindow::closeEvent(QCloseEvent *event){m_chat.stop();event->accept();}
