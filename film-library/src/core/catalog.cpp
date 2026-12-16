#include "catalog.h"

#include <cmath>

const QList<Film> &Catalog::films() const
{
    return m_films;
}

QString Catalog::validationError(const Film &film)
{
    if (film.title.trimmed().isEmpty())
        return QStringLiteral("Укажите название фильма.");
    if (film.year < Film::FIRST_YEAR || film.year > Film::LAST_YEAR)
        return QStringLiteral("Год должен быть от 1888 до 2100.");
    if (film.genre.trimmed().isEmpty())
        return QStringLiteral("Укажите жанр.");
    if (!std::isfinite(film.rating) || film.rating < 0 || film.rating > Film::MAX_RATING)
        return QStringLiteral("Рейтинг должен быть от 0 до 10.");
    return {};
}

bool Catalog::addFilm(const Film &film)
{
    const QString error = validationError(film);
    if (!error.isEmpty()) {
        emit errorOccurred(error);
        return false;
    }

    m_films.append({film.title.trimmed(), film.year, film.genre.trimmed(), film.rating});
    emit changed();
    return true;
}

bool Catalog::editFilm(int index, const Film &film)
{
    if (index < 0 || index >= m_films.size()) {
        emit errorOccurred(QStringLiteral("Выберите фильм для редактирования."));
        return false;
    }

    const QString error = validationError(film);
    if (!error.isEmpty()) {
        emit errorOccurred(error);
        return false;
    }

    m_films[index] = {film.title.trimmed(), film.year, film.genre.trimmed(), film.rating};
    emit changed();
    return true;
}

bool Catalog::removeFilm(int index)
{
    if (index < 0 || index >= m_films.size()) {
        emit errorOccurred(QStringLiteral("Фильм с таким номером не найден."));
        return false;
    }

    m_films.removeAt(index);
    emit changed();
    return true;
}
