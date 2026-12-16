#pragma once
#include <QObject>
#include <QHash>
#include <QMutex>
#include <QSharedPointer>

struct ParserData
{
    QMutex mutex;
    QHash<QString, qint64> words;
    qint64 total = 0;
};

class FileParser : public QObject
{
    Q_OBJECT
public:
    FileParser(const QString &path, QSharedPointer<ParserData> data);
public slots:
    void parse();
signals:
    void progressChanged(int percent);
    void finished(bool cancelled);
    void errorOccurred(const QString &message);
private:
    QString m_path;
    QSharedPointer<ParserData> m_data;
};
