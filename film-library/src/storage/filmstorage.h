#ifndef FILMSTORAGE_H
#define FILMSTORAGE_H

#include "core/catalog.h"

namespace FilmStorage
{
QString path();
QString load(QList<Film> &films);
QString save(const QList<Film> &films);
}

#endif
