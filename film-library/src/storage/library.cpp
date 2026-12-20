#include "library.h"
#include "core/catalog.h"
#include <QImage>

QString Library::folder()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

// Пишем только сообщения приложения. Сетевые данные и ключи в журнал не попадают.
static void logMessage(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (qstrcmp(context.category, "default") != 0)
        return;
    static QMutex mutex;
    QMutexLocker lock(&mutex);
    QString level = "INFO";
    switch (type) {
    case QtDebugMsg: level = "DEBUG"; break;
    case QtWarningMsg: level = "WARNING"; break;
    case QtCriticalMsg: level = "CRITICAL"; break;
    case QtFatalMsg: level = "FATAL"; break;
    default: break;
    }
    QString line = QString("%1 [%2] %3 (%4:%5)\n")
        .arg(QDateTime::currentDateTime().toString(Qt::ISODate), level, message,
             QFileInfo(QString::fromUtf8(context.file ? context.file : "")).fileName())
        .arg(context.line);
    QFile file(Library::folder() + "/log.txt");
    if (file.open(QFile::Append)) {
        file.write(line.toUtf8());
        file.flush();
    }
#ifdef Q_OS_LINUX
    fprintf(stderr, "%s", line.toUtf8().constData());
#endif
}

void Library::installLogger()
{
    if (!folder().isEmpty() && QDir().mkpath(folder()))
        qInstallMessageHandler(logMessage);
}

void Library::log(QString action)
{
    qInfo().noquote() << action;
}

// WAL разрешает чтение во время фонового импорта.
QString Library::open(QSqlDatabase db)
{
    if (folder().isEmpty() || !QDir().mkpath(folder()))
        return "Не удалось создать каталог данных";
    db.setDatabaseName(folder() + "/library.sqlite");
    if (!db.open())
        return db.lastError().text();
    QSqlQuery q(db);
    if (!q.exec("PRAGMA journal_mode=WAL") ||
        !q.exec("CREATE TABLE IF NOT EXISTS films (id TEXT PRIMARY KEY, title TEXT,"
                "year INTEGER, genre TEXT, rating REAL, status TEXT, description TEXT, poster TEXT)"))
        return q.lastError().text();
    return {};
}

// У старых записей нет идентификатора и статуса.
static QString insertFilm(QSqlQuery &q, QJsonObject row, QSet<QString> &ids)
{
    Film film{row.value("title").toString(), row.value("year").toInt(-1),
              row.value("genre").toString(), row.value("rating").toDouble(-1)};
    QString error = Catalog::validationError(film);
    if (!error.isEmpty())
        return error;
    for (QString key : {"id", "status", "description", "poster"})
        if (row.contains(key) && !row.value(key).isString())
            return "Неверный тип поля " + key;
    QString id = row.value("id").toString(QUuid::createUuid().toString());
    QString status = row.value("status").toString("В планах");
    QString poster = row.value("poster").toString("");
    if (id.trimmed().isEmpty() || ids.contains(id))
        return "Пустой или повторный идентификатор";
    if (status != "В планах" && status != "Просмотрено")
        return "Неизвестный статус";
    if (!poster.isEmpty() && QImage::fromData(QByteArray::fromBase64(poster.toLatin1())).isNull())
        return "Повреждён постер";
    ids.insert(id);
    q.bindValue(Library::Id, id);
    q.bindValue(Library::Title, film.title.trimmed());
    q.bindValue(Library::Year, film.year);
    q.bindValue(Library::Genre, film.genre.trimmed());
    q.bindValue(Library::Rating, film.rating);
    q.bindValue(Library::Status, status);
    q.bindValue(Library::Description, row.value("description").toString(""));
    q.bindValue(Library::Poster, poster);
    return q.exec() ? QString() : q.lastError().text();
}

// Ошибка в любой строке отменяет импорт целиком.
QString Library::write(QSqlDatabase db, QJsonArray rows, std::function<void(int)> progress)
{
    if (!db.transaction())
        return db.lastError().text();
    QSqlQuery q(db);
    q.prepare("INSERT OR REPLACE INTO films VALUES(?,?,?,?,?,?,?,?)");
    QSet<QString> ids;
    int previous = -1;
    for (int i = 0; i < rows.size(); ++i) {
        QString error = insertFilm(q, rows.at(i).toObject(), ids);
        if (!error.isEmpty()) {
            db.rollback();
            return QString("Запись %1. %2").arg(i + 1).arg(error);
        }
        int percent = int((i + 1) * 100LL / rows.size());
        if (progress && previous != percent)
            progress(previous = percent);
    }
    if (db.commit())
        return {};
    QString error = db.lastError().text();
    db.rollback();
    return error;
}

QString Library::remove(QSqlDatabase db, QString id)
{
    QSqlQuery q(db);
    q.prepare("DELETE FROM films WHERE id=?");
    q.addBindValue(id);
    return q.exec() ? QString() : q.lastError().text();
}

QJsonObject Library::object(QSqlRecord row)
{
    QJsonObject result;
    for (int i = 0; i < row.count(); ++i)
        result.insert(row.fieldName(i), QJsonValue::fromVariant(row.value(i)));
    return result;
}

// Сохраняем весь каталог независимо от фильтров окна.
QByteArray Library::snapshot(QSqlDatabase db, QString &error)
{
    QSqlQuery q("SELECT * FROM films ORDER BY id", db);
    QJsonArray rows;
    while (q.next())
        rows.append(object(q.record()));
    error = q.lastError().text();
    return QJsonDocument(rows).toJson();
}
