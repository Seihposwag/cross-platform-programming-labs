#pragma once
#include "storage/library.h"

// Поток читает и записывает файл через собственное соединение SQLite.
class Transfer : public QThread
{
    Q_OBJECT
public:
    using QThread::QThread;
    void begin(QString path, bool exporting);
    QString error() const { return m_error; }

signals:
    void progress(int percent);

private:
    void run() override;
    QString process(QSqlDatabase db);
    QString m_path, m_error;
    bool m_exporting = false;
};
