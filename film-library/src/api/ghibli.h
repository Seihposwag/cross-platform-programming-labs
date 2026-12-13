#pragma once
#include <QtNetwork>

// Загружает каталог Studio Ghibli по HTTPS без ключа.
class Ghibli : public QNetworkAccessManager
{
    Q_OBJECT
public:
    using QNetworkAccessManager::QNetworkAccessManager;
    void fetch();

signals:
    void received(QJsonArray films, QString error);
};
