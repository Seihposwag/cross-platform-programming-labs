#pragma once
#include <QtNetwork>

// Ключ передаётся только сервису поиска. Для постеров используется отдельный запрос.
class Kinopoisk : public QNetworkAccessManager
{
    Q_OBJECT
public:
    using QNetworkAccessManager::QNetworkAccessManager;
    void search(QString title, QByteArray key, int page);
    void poster(QUrl url);
    static QJsonArray parse(QByteArray data);

signals:
    void results(QJsonArray rows, int pages, QString error);
    void image(QByteArray bytes);
};
