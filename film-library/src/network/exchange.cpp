#include "exchange.h"

constexpr int MAX_BYTES = 8 * 1024 * 1024;
constexpr int TIMEOUT_MS = 10000;

// Один пакет JSON на соединение. Читаем после получения всей карточки.
Exchange::Exchange(QObject *parent) : QTcpServer(parent)
{
    connect(this, &QTcpServer::newConnection, this, [this] {
        auto socket = nextPendingConnection();
        if (!socket)
            return;
        socket->setReadBufferSize(MAX_BYTES + 1);
        QTimer::singleShot(TIMEOUT_MS, socket, &QTcpSocket::abort);
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
            socket->deleteLater();
            auto film = QJsonDocument::fromJson(socket->readAll()).object();
            if (!film.isEmpty())
                emit incoming(film);
        });
    });
    listen(QHostAddress::LocalHost);
}

void Exchange::send(quint16 port, QJsonObject film)
{
    auto bytes = QJsonDocument(film).toJson(QJsonDocument::Compact);
    if (bytes.size() > MAX_BYTES || port == serverPort()) {
        emit message("Проверьте размер постера и порт другого окна");
        return;
    }
    auto socket = new QTcpSocket(this);
    connect(socket, &QTcpSocket::connected, this, [this, socket, bytes] {
        socket->write(bytes);
        socket->disconnectFromHost();
        emit message("Карточка отправлена");
    });
    connect(socket, &QTcpSocket::errorOccurred, this, [this, socket] {
        emit message(socket->errorString());
        socket->deleteLater();
    });
    connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    socket->connectToHost(QHostAddress::LocalHost, port);
}
