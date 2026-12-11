#include "console.h"
#include "core/catalog.h"

#include <QStringConverter>
#include <QTextStream>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

int runConsole()
{
#ifdef Q_OS_WIN
    if (GetConsoleOutputCP() != 0) {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    }
#endif

    QTextStream in(stdin);
    QTextStream out(stdout);
    in.setEncoding(QStringConverter::Utf8);
    out.setEncoding(QStringConverter::Utf8);

    Catalog catalog;
    QObject::connect(&catalog, &Catalog::changed, &catalog, [&out] {
        out << "Каталог изменён." << Qt::endl;
    });
    QObject::connect(&catalog, &Catalog::errorOccurred, &catalog, [&out](const QString &message) {
        out << "Ошибка: " << message << Qt::endl;
    });

    out << "Команды: add, list, find, remove, quit" << Qt::endl;
    QString line;
    while (true) {
        out << "> " << Qt::flush;
        if (!in.readLineInto(&line))
            break;
        const QString command = line.trimmed().toLower();
        if (command == "quit")
            break;

        if (command == "add") {
            QString title, year, genre, rating;
            out << "Название: " << Qt::flush;
            if (!in.readLineInto(&title))
                break;
            out << "Год: " << Qt::flush;
            if (!in.readLineInto(&year))
                break;
            out << "Жанр: " << Qt::flush;
            if (!in.readLineInto(&genre))
                break;
            out << "Рейтинг: " << Qt::flush;
            if (!in.readLineInto(&rating))
                break;
            bool validYear = false;
            bool validRating = false;
            Film film{title, year.toInt(&validYear), genre, rating.toDouble(&validRating)};
            if (validYear && validRating)
                catalog.addFilm(film);
            else
                out << "Ошибка: год и рейтинг должны быть числами." << Qt::endl;
        } else if (command == "list" || command == "find") {
            QString query;
            if (command == "find") {
                out << "Поиск по названию: " << Qt::flush;
                if (!in.readLineInto(&query))
                    break;
                query = query.trimmed();
            }
            bool found = false;
            for (int i = 0; i < catalog.films().size(); ++i) {
                const Film &film = catalog.films()[i];
                if (!query.isEmpty() && !film.title.contains(query, Qt::CaseInsensitive))
                    continue;
                found = true;
                out << i + 1 << ". " << film.title << " (" << film.year << "), "
                    << film.genre << ", " << film.rating << "/10" << Qt::endl;
            }
            if (!found)
                out << "Фильмы не найдены." << Qt::endl;
        } else if (command == "remove") {
            out << "Номер фильма: " << Qt::flush;
            if (!in.readLineInto(&line))
                break;
            bool ok = false;
            const int number = line.toInt(&ok);
            catalog.removeFilm(ok && number > 0 ? number - 1 : -1);
        } else if (!command.isEmpty()) {
            out << "Неизвестная команда." << Qt::endl;
        }
    }
    return 0;
}
