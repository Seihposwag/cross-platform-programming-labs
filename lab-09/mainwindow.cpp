#include "mainwindow.h"
#include <QThread>
#include <QCloseEvent>
#include <QDebug>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtConcurrent>
#include <algorithm>

MainWindow::MainWindow()
{
    setWindowTitle(QStringLiteral("FileParserDemo — фоновый парсинг"));
    resize(760, 580);
    auto *root = new QVBoxLayout(this);
    auto *row = new QHBoxLayout;
    root->addLayout(row);
    m_path = new QLineEdit(this);
    m_path->setObjectName("path");
    m_path->setPlaceholderText(QStringLiteral("Путь к текстовому файлу"));
    m_browse = new QPushButton(QStringLiteral("Обзор"), this);
    m_generate = new QPushButton(QStringLiteral("Создать тестовый файл"), this);
    row->addWidget(m_path, 1);
    row->addWidget(m_browse);
    row->addWidget(m_generate);
    auto *actions = new QHBoxLayout;
    root->addLayout(actions);
    m_start = new QPushButton(QStringLiteral("Старт"), this);
    m_cancel = new QPushButton(QStringLiteral("Отмена"), this);
    auto *snap = new QPushButton(QStringLiteral("Снимок топ-слов"), this);
    actions->addWidget(m_start);
    actions->addWidget(m_cancel);
    actions->addWidget(snap);
    m_progress = new QProgressBar(this);
    root->addWidget(m_progress);
    auto *probe = new QLineEdit(this);
    probe->setObjectName("probe");
    probe->setPlaceholderText(QStringLiteral("Печатайте здесь во время парсинга"));
    root->addWidget(probe);
    root->addWidget(new QLabel(QStringLiteral("Топ-10 слов"), this));
    m_result = new QPlainTextEdit(this);
    m_result->setObjectName("result");
    m_result->setReadOnly(true);
    root->addWidget(m_result);
    root->addWidget(new QLabel(QStringLiteral("Журнал работы"), this));
    m_log = new QPlainTextEdit(this);
    m_log->setObjectName("log");
    m_log->setReadOnly(true);
    root->addWidget(m_log);
    connect(m_browse, &QPushButton::clicked, this, [this] {
        QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Выберите файл"));
        if (!path.isEmpty())
            m_path->setText(path);
    });
    connect(m_generate, &QPushButton::clicked, this, &MainWindow::generate);
    connect(m_start, &QPushButton::clicked, this, &MainWindow::start);
    connect(m_cancel, &QPushButton::clicked, this, &MainWindow::cancel);
    connect(snap, &QPushButton::clicked, this, &MainWindow::snapshot);
    connect(&m_generation, &QFutureWatcher<QString>::finished, this, [this] {
        QString error = m_generation.result();
        if (error.isEmpty()) {
            m_path->setText(QFileInfo("sample_big.txt").absoluteFilePath());
            log(QStringLiteral("[GEN] готово: %1 МБ").arg(QFileInfo("sample_big.txt").size()/1048576.0, 0, 'f', 1));
        } else {
            log("[GEN] " + error);
        }
        updateButtons();
    });
    updateButtons();
    log(QStringLiteral("Готово. Выберите текстовый файл."));
}

void MainWindow::log(const QString &message)
{
    m_log->appendPlainText(message);
    qDebug().noquote() << message;
}

void MainWindow::updateButtons()
{
    bool busy = m_thread != nullptr || m_generation.isRunning();
    m_start->setEnabled(!busy);
    m_generate->setEnabled(!busy);
    m_browse->setEnabled(!busy);
    m_path->setEnabled(!busy);
    m_cancel->setEnabled(m_thread != nullptr);
}

void MainWindow::generate()
{
    log(QStringLiteral("[GEN] генерация тестового файла"));
    m_generation.setFuture(QtConcurrent::run([]() -> QString {
        QFile file("sample_big.txt");
        if (!file.open(QIODevice::WriteOnly))
            return file.errorString();
        QByteArray line = "Qt thread parser data Qt event data signal worker Qt progress signal\n";
        QByteArray block;
        for (int i = 0; i < 1000; ++i)
            block += line;
        for (int i = 0; i < 200; ++i) {
            if (file.write(block) != block.size())
                return file.errorString();
        }
        if (!file.flush())
            return file.errorString();
        return {};
    }));
    updateButtons();
}

void MainWindow::start()
{
    if (m_thread || m_generation.isRunning())
        return;
    m_data = QSharedPointer<ParserData>::create();
    m_result->clear();
    m_progress->setValue(0);
    m_thread = new QThread(this);
    auto *worker = new FileParser(m_path->text(), m_data);
    worker->moveToThread(m_thread);
    connect(m_thread, &QThread::started, worker, &FileParser::parse);
    connect(worker, &FileParser::progressChanged, this, [this](int percent) {
        m_progress->setValue(percent);
        if (percent % 10 == 0)
            log(QStringLiteral("[GUI] progress %1% thread 0x%2").arg(percent).arg(quintptr(QThread::currentThreadId()), 0, 16));
    }, Qt::QueuedConnection);
    connect(worker, &FileParser::finished, this, [this](bool cancelled) {
        snapshot();
        log(cancelled ? QStringLiteral("[GUI] задача отменена") : QStringLiteral("[GUI] парсинг завершён"));
    }, Qt::QueuedConnection);
    connect(worker, &FileParser::errorOccurred, this, [this](const QString &message) {
        log("[GUI] " + message);
        QMessageBox::warning(this, QStringLiteral("Ошибка"), message);
    }, Qt::QueuedConnection);
    connect(worker, &FileParser::finished, m_thread, &QThread::quit, Qt::DirectConnection);
    connect(worker, &FileParser::errorOccurred, m_thread, &QThread::quit, Qt::DirectConnection);
    connect(m_thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(m_thread, &QThread::finished, this, [this] {
        m_thread->deleteLater();
        m_thread = nullptr;
        updateButtons();
    });
    updateButtons();
    log(QStringLiteral("[GUI] запуск рабочего потока"));
    m_thread->start();
}

void MainWindow::cancel()
{
    if (m_thread) {
        m_thread->requestInterruption();
        log(QStringLiteral("[GUI] запрос отмены"));
    }
}

void MainWindow::snapshot()
{
    if (!m_data)
        return;
    QHash<QString, qint64> words;
    qint64 total;
    {
        QMutexLocker lock(&m_data->mutex);
        words = m_data->words;
        total = m_data->total;
    }
    auto keys = words.keys();
    std::sort(keys.begin(), keys.end(), [&words](const QString &a, const QString &b) {
        if (words.value(a) == words.value(b))
            return a < b;
        return words.value(a) > words.value(b);
    });
    QString result = QStringLiteral("Всего слов: %1; уникальных: %2\n").arg(total).arg(words.size());
    for (int i = 0; i < qMin(10, keys.size()); ++i)
        result += QStringLiteral("%1. %2 — %3\n").arg(i+1).arg(keys[i]).arg(words.value(keys[i]));
    m_result->setPlainText(result);
    log(QStringLiteral("[GUI] снимок словаря под QMutex"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_thread) {
        log("[SHUTDOWN] cancel -> quit -> wait");
        m_thread->requestInterruption();
        m_thread->quit();
        m_thread->wait();
    }
    m_generation.waitForFinished();
    event->accept();
}

MainWindow::~MainWindow()
{
    if (m_thread) {
        m_thread->requestInterruption();
        m_thread->quit();
        m_thread->wait();
    }
    m_generation.waitForFinished();
}
