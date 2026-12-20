#include "mainwindow.h"
#include <QCloseEvent>
#include <QApplication>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QShortcut>
#include <QMessageBox>
#include <QSaveFile>
#include <QDir>
#include <QStandardPaths>

MainWindow::MainWindow(PlatformServices &services) : m_services(services)
{
    setWindowTitle("PlatformDemo | Системные службы");
    resize(790, 585);
    auto panel = new QWidget(this);
    setCentralWidget(panel);
    auto layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 22, 24, 22);
    layout->setSpacing(12);
    setStyleSheet(R"(
        QWidget { background:#f2f6fa; color:#19314a; font-size:14px; }
        QLabel#title { font-size:26px; font-weight:bold; }
        QLabel#info { background:#193952; color:white; padding:16px; border-radius:10px; }
        QPushButton { background:#fff; border:1px solid #cbd9e3; border-radius:7px; padding:10px; }
        QPushButton#save { background:#08786e; color:white; border:none; }
        QPushButton:hover, QPushButton#save:hover { background:#10625f; color:white; }
        QPlainTextEdit { background:white; border:1px solid #cbd9e3; border-radius:9px; padding:10px; }
    )");
    auto title = new QLabel("PlatformDemo   /   " + services.platformName());
    title->setObjectName("title");
    layout->addWidget(title);
    auto info = new QLabel(services.runtimeInfo() + "\n\n" + services.hotkeyHint());
    info->setObjectName("info");
    layout->addWidget(info);

    m_log = new QPlainTextEdit;
    m_log->setReadOnly(true);
    auto row = new QHBoxLayout;
    layout->addLayout(row);
    auto paths = new QPushButton("Пути и разделители");
    auto encoding = new QPushButton("Кодировки");
    auto notify = new QPushButton("Уведомление");
    auto tray = new QPushButton("Скрыть в трей");
    auto help = new QPushButton("Справка");
    for (auto button : {paths, encoding, notify, tray, help})
        row->addWidget(button);
    layout->addWidget(new QLabel("Журнал проверок"));
    layout->addWidget(m_log);
    auto bottom = new QHBoxLayout;
    layout->addLayout(bottom);
    m_close = new QCheckBox("Сворачивать в трей при закрытии окна");
    m_close->setChecked(true);
    bottom->addWidget(m_close);
    bottom->addStretch();
    auto save = new QPushButton("Сохранить отчёт");
    save->setObjectName("save");
    auto quit = new QPushButton("Выход");
    bottom->addWidget(save);
    bottom->addWidget(quit);

    connect(paths, &QPushButton::clicked, this, [this] {
        m_log->appendPlainText(m_services.pathReport());
    });
    connect(encoding, &QPushButton::clicked, this, [this] {
        m_log->appendPlainText(m_services.encodingReport());
    });
    connect(notify, &QPushButton::clicked, &services, &PlatformServices::notify);
    connect(tray, &QPushButton::clicked, this, &MainWindow::hideToTray);
    connect(help, &QPushButton::clicked, this, &MainWindow::showHelp);
    connect(save, &QPushButton::clicked, this, &MainWindow::saveReport);
    auto exitApp = [this] {
        m_close->setChecked(false);
        QApplication::quit();
    };
    connect(quit, &QPushButton::clicked, this, exitApp);
    connect(&services, &PlatformServices::logLine, m_log, &QPlainTextEdit::appendPlainText);
    connect(&services, &PlatformServices::quitRequested, this, exitApp);
    connect(&services, &PlatformServices::showRequested, this, [this] {
        m_log->appendPlainText("Окно восстановлено из трея.");
        showNormal();
        raise();
        activateWindow();
    });
    new QShortcut(QKeySequence::Save, this, this, &MainWindow::saveReport);
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_T), this, this, &MainWindow::hideToTray);
    new QShortcut(QKeySequence(Qt::Key_F1), this, this, &MainWindow::showHelp);
    new QShortcut(services.quitKey(), this, exitApp);
}

void MainWindow::saveReport()
{
    QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    QSaveFile file(dir.filePath("platform_report.txt"));
    QByteArray data = (m_services.platformName() + "\n" + m_services.runtimeInfo()
        + "\n" + m_services.hotkeyHint() + "\n" + m_log->toPlainText()).toUtf8();
    if (!dir.mkpath(".") || !file.open(QIODevice::WriteOnly)
        || file.write(data) != data.size() || !file.commit()) {
        m_log->appendPlainText("Ошибка сохранения в " + dir.path());
        return;
    }
    m_log->appendPlainText("Сохранено   " + QDir::toNativeSeparators(file.fileName()));
}

void MainWindow::showHelp()
{
    QFile file(":/text/hotkeys.txt");
    if (file.open(QIODevice::ReadOnly))
        QMessageBox::information(this, "Горячие клавиши",
                                 QString::fromUtf8(file.readAll()));
    else
        m_log->appendPlainText("Не удалось прочитать справку.");
}

void MainWindow::hideToTray()
{
    if (m_services.hasTray()) {
        m_log->appendPlainText("Окно скрыто в трей.");
        hide();
    } else
        m_log->appendPlainText("Скрытие отменено. В системе нет трея.");
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_close->isChecked() && m_services.hasTray()) {
        event->ignore();
        hideToTray();
        m_services.notify();
    } else {
        event->accept();
    }
}
