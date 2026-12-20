#include "kinopoisk.h"

constexpr int TIMEOUT_MS = 15000;

// Не подставляем иностранное название вместо отсутствующего русского.
QJsonArray Kinopoisk::parse(QByteArray data)
{
    QJsonArray rows;
    auto films = QJsonDocument::fromJson(data).object().value("films").toArray();
    for (auto item : films) {
        auto film = item.toObject();
        if (film.value("nameRu").toString().trimmed().isEmpty())
            continue;
        auto genres = film.value("genres").toArray();
        QString genre = genres.at(0).toObject().value("genre").toString();
        if (!genre.isEmpty())
            genre[0] = genre.at(0).toUpper();
        film["genre"] = genre;
        film["year"] = film.value("year").toVariant().toString().left(4).toInt();
        rows.append(film);
    }
    return rows;
}

void Kinopoisk::search(QString title, QByteArray key, int page)
{
    QUrl url("https://kinopoiskapiunofficial.tech/api/v2.1/films/search-by-keyword");
    QUrlQuery query;
    query.addQueryItem("keyword", QString::fromLatin1(QUrl::toPercentEncoding(title)));
    query.addQueryItem("page", QString::number(page));
    url.setQuery(query);
    QNetworkRequest request(url);
    request.setRawHeader("X-API-KEY", key);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(TIMEOUT_MS);
    auto reply = get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QString error;
        if (status == 401 || status == 403)
            error = "Ключ отклонён. Проверьте ключ и доступ к поиску.";
        else if (status == 402 || status == 429)
            error = "Достигнут лимит запросов. Попробуйте позже.";
        else if (status != 200 || reply->error() != QNetworkReply::NoError)
            error = "Не удалось связаться с каталогом. Проверьте подключение.";
        auto data = reply->readAll();
        auto doc = QJsonDocument::fromJson(data).object();
        if (error.isEmpty() && !doc.value("films").isArray())
            error = "Не удалось прочитать ответ каталога.";
        emit results(parse(data), doc.value("pagesCount").toInt(1), error);
    });
}

void Kinopoisk::poster(QUrl url)
{
    if (url.scheme() != "https" || url.host().isEmpty()) {
        emit image({});
        return;
    }
    QNetworkRequest request(url);
    request.setTransferTimeout(TIMEOUT_MS);
    auto reply = get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        emit image(reply->error() == QNetworkReply::NoError ? reply->readAll() : QByteArray());
    });
}
