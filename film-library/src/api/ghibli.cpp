#include "ghibli.h"

// Сервер возвращает массив фильмов с годом выпуска и описанием.
void Ghibli::fetch()
{
    constexpr int TIMEOUT_MS = 15000;
    QNetworkRequest request(QUrl("https://ghibliapi.vercel.app/films"));
    request.setTransferTimeout(TIMEOUT_MS);
    auto reply = get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        auto films = QJsonDocument::fromJson(reply->readAll()).array();
        QString error;
        if (reply->error() != QNetworkReply::NoError)
            error = reply->errorString();
        else if (films.isEmpty())
            error = "Сервис не вернул фильмы";
        emit received(films, error);
    });
}
