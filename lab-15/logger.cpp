#include "logger.h"
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QMutex>
#include <QDebug>
#include <cstdio>

namespace {
QMutex mutex;
QFile file;
QtMessageHandler previous = nullptr;
constexpr qint64 MAX_BYTES = 1024 * 1024;

QString level(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg: return "ОТЛАДКА";
    case QtInfoMsg: return "СВЕДЕНИЕ";
    case QtWarningMsg: return "ПРЕДУПРЕЖДЕНИЕ";
    case QtCriticalMsg: return "ОТКАЗ";
    case QtFatalMsg: return "АВАРИЯ";
    }
    return "НЕИЗВЕСТНО";
}

// Внутри обработчика не вызываем функции логирования Qt.
void writeMessage(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    QMutexLocker lock(&mutex);
    QString source = QFileInfo(QString::fromUtf8(context.file ? context.file : "?")).fileName();
    QString function = QString::fromUtf8(context.function ? context.function : "?");
    QString stamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    QString line = stamp + " [" + level(type) + "] " + message + " | " +
                   source + ":" + QString::number(context.line) + " | " + function + "\n";
    QByteArray bytes = line.toUtf8();
    FILE *stream = type == QtDebugMsg || type == QtInfoMsg ? stdout : stderr;
    fwrite(bytes.constData(), 1, bytes.size(), stream);
    fflush(stream);

    if (file.size() + bytes.size() > MAX_BYTES) {
        QString path = file.fileName();
        file.close();
        QFile::remove(path + ".1");
        QFile::rename(path, path + ".1");
        if (!file.open(QFile::Append))
            fprintf(stderr, "Cannot reopen app.log\n");
    }
    if (file.isOpen() && (file.write(bytes) != bytes.size() || !file.flush()))
        fprintf(stderr, "Cannot write app.log\n");
}
}

bool Logger::install(const QString &directory, QString *error)
{
    if (directory.isEmpty() || !QDir().mkpath(directory)) {
        if (error)
            *error = "Не удалось создать каталог журнала";
        return false;
    }
    file.setFileName(QDir(directory).filePath("app.log"));
    if (!file.open(QFile::Append)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    previous = qInstallMessageHandler(writeMessage);
    return true;
}

QString Logger::filePath()
{
    return file.fileName();
}

void Logger::uninstall()
{
    qInstallMessageHandler(previous);
    file.close();
}
