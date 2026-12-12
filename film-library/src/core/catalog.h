#ifndef CATALOG_H
#define CATALOG_H

#include <QList>
#include <QObject>
#include <QString>

// Основные поля фильма для проверки и консольного режима.
struct Film
{
    QString title;
    int year;
    QString genre;
    double rating;
};

// Учебный каталог в памяти и общие правила проверки.
class Catalog : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    const QList<Film> &films() const;
    static QString validationError(const Film &film);

public slots:
    bool addFilm(const Film &film);
    bool editFilm(int index, const Film &film);
    bool removeFilm(int index);

signals:
    void changed();
    void errorOccurred(const QString &message);

private:
    QList<Film> m_films;
};

#endif
