#include "fileparser.h"
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QThread>
#include <QDebug>
#include <QMutexLocker>

FileParser::FileParser(const QString &path, QSharedPointer<ParserData> data)
    : m_path(path), m_data(data)
{
}

void FileParser::parse()
{
    qDebug() << "[WORKER] parse thread" << QThread::currentThreadId();
    QFileInfo info(m_path);
    QFile file(m_path);
    if (!info.exists()) {
        emit errorOccurred(QStringLiteral("Файл не найден"));
        return;
    }
    if (!info.isFile()) {
        emit errorOccurred(QStringLiteral("Путь не является файлом"));
        return;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        emit errorOccurred(file.errorString());
        return;
    }

    QRegularExpression word(QStringLiteral("[\\p{L}\\p{N}]+"));
    int previous = -1;
    qint64 size = file.size();
    while (!file.atEnd()) {
        if (QThread::currentThread()->isInterruptionRequested()) {
            qDebug() << "[WORKER] cancelled at" << previous;
            emit finished(true);
            return;
        }

        QString line = QString::fromUtf8(file.readLine()).toLower();
        if (file.error() != QFileDevice::NoError) {
            emit errorOccurred(file.errorString());
            return;
        }
        auto matches = word.globalMatch(line);
        QHash<QString, qint64> local;
        qint64 count = 0;
        while (matches.hasNext()) {
            ++local[matches.next().captured()];
            ++count;
            if (QThread::currentThread()->isInterruptionRequested()) {
                emit finished(true);
                return;
            }
        }
        {
            QMutexLocker lock(&m_data->mutex);
            for (auto it = local.cbegin(); it != local.cend(); ++it)
                m_data->words[it.key()] += it.value();
            m_data->total += count;
        }
        int percent = size == 0 ? 100 : int(file.pos() * 100 / size);
        if (percent != previous) {
            previous = percent;
            emit progressChanged(percent);
        }
    }
    emit progressChanged(100);
    qDebug() << "[WORKER] finished";
    emit finished(false);
}
