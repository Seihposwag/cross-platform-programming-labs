#include "filmstorage.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

QString FilmStorage::path()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return folder.isEmpty() ? QString() : QDir(folder).filePath(QStringLiteral("films.json"));
}

QString FilmStorage::load(QList<Film> &films)
{
    const QString filename = path();
    if (filename.isEmpty())
        return QStringLiteral("Не найден каталог данных приложения.");

    QFile file(filename);
    if (!file.exists()) {
        films.clear();
        return {};
    }
    if (!file.open(QIODevice::ReadOnly))
        return file.errorString();

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray())
        return QStringLiteral("Файл каталога не содержит список фильмов.");

    // Сначала проверяем весь файл. При ошибке исходные данные остаются на диске.
    QList<Film> loaded;
    for (const QJsonValue &value : document.array()) {
        const QJsonObject entry = value.toObject();
        Film film{entry.value(QStringLiteral("title")).toString(),
                  entry.value(QStringLiteral("year")).toInt(-1),
                  entry.value(QStringLiteral("genre")).toString(),
                  entry.value(QStringLiteral("rating")).toDouble(-1)};
        const QString error = Catalog::validationError(film);
        if (!error.isEmpty())
            return error;
        loaded.append(film);
    }
    films = loaded;
    return {};
}

QString FilmStorage::save(const QList<Film> &films)
{
    const QString filename = path();
    if (filename.isEmpty() || !QDir().mkpath(QFileInfo(filename).absolutePath()))
        return QStringLiteral("Не удалось создать каталог данных.");

    QJsonArray rows;
    for (const Film &film : films) {
        rows.append(QJsonObject{{QStringLiteral("title"), film.title},
                                {QStringLiteral("year"), film.year},
                                {QStringLiteral("genre"), film.genre},
                                {QStringLiteral("rating"), film.rating}});
    }

    QSaveFile file(filename);
    if (!file.open(QIODevice::WriteOnly))
        return file.errorString();
    const QByteArray data = QJsonDocument(rows).toJson();
    if (file.write(data) != data.size() || !file.commit())
        return file.errorString();
    return {};
}
