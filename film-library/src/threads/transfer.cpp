#include "transfer.h"

void Transfer::begin(QString path, bool exporting)
{
    if (isRunning())
        return;
    m_path = path;
    m_exporting = exporting;
    start();
}

// Освобождаем все ссылки на базу до удаления соединения.
void Transfer::run()
{
    {
        auto db = QSqlDatabase::addDatabase("QSQLITE", "transfer");
        m_error = Library::open(db);
        if (m_error.isEmpty())
            m_error = process(db);
    }
    QSqlDatabase::removeDatabase("transfer");
}

// QSaveFile заменяет старую копию только после полной записи.
QString Transfer::process(QSqlDatabase db)
{
    if (m_exporting) {
        QSaveFile file(m_path);
        QString error;
        QByteArray data = Library::snapshot(db, error);
        if (!error.isEmpty())
            return error;
        if (!file.open(QFile::WriteOnly) || file.write(data) != data.size() || !file.commit())
            return file.errorString();
        emit progress(100);
        return {};
    }
    QFile file(m_path);
    if (!file.open(QFile::ReadOnly))
        return file.errorString();
    auto doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isArray())
        return "Ожидается массив фильмов JSON";
    return Library::write(db, doc.array(), [this](int value) { emit progress(value); });
}
