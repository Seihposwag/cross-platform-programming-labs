#include "mainwindow.h"
#include "ui_aboutdialog.h"
#include <QtWidgets>
#include <QtSql>
#include <QNetworkAccessManager>
#include <QSslSocket>
#include <QSvgRenderer>

MainWindow::MainWindow()
{
    setWindowTitle("DeployDemo · Проверка дистрибутива");
    setWindowIcon(QIcon(":/icons/app.svg"));
    resize(920, 680);
    setStyleSheet(R"(
        QWidget {background:#f3f7f8; color:#193442; font-size:14px}
        QLabel#title {font-size:23px; font-weight:bold}
        QPushButton {border:none; border-radius:7px; background:#dcebed; padding:10px 15px}
        QPushButton:hover {background:#c9e2e4}
        QPushButton#check {background:#12565b; color:white}
        QPushButton#check:hover {background:#167377}
        QTableWidget {background:white; alternate-background-color:#f8fbfb; border:1px solid #dce5e8; padding:5px}
        QHeaderView::section {background:#e2edef; border:none; font-weight:bold; padding:9px}
        QDialog {padding:10px}
    )");
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 18, 22, 18);
    layout->setSpacing(14);
    auto top = new QHBoxLayout;
    auto icon = new QLabel(this);
    icon->setPixmap(windowIcon().pixmap(44, 44));
    auto title = new QLabel("DeployDemo", this);
    title->setObjectName("title");
    auto test = new QPushButton("Проверить окружение", this);
    test->setObjectName("check");
    auto about = new QPushButton("О программе", this);
    top->addWidget(icon);
    top->addWidget(title);
    top->addStretch();
    top->addWidget(test);
    top->addWidget(about);
    layout->addLayout(top);
    table = new QTableWidget(0, 2, this);
    table->setHorizontalHeaderLabels({"Параметр", "Результат"});
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->hide();
    table->verticalHeader()->setMinimumSectionSize(35);
    table->setColumnWidth(0, 235);
    table->setShowGrid(false);
    table->setAlternatingRowColors(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(table);
    status = new QLabel("Нажмите «Проверить окружение»", this);
    layout->addWidget(status);
    connect(test, &QPushButton::clicked, this, &MainWindow::check);
    connect(about, &QPushButton::clicked, this, &MainWindow::showAbout);
}

void MainWindow::row(QString name, QString value, bool success)
{
    int i = table->rowCount();
    table->insertRow(i);
    table->setItem(i, 0, new QTableWidgetItem(name));
    auto item = new QTableWidgetItem(value);
    table->setItem(i, 1, item);
    if (!success) {
        item->setForeground(QColor("#b02739"));
        ok = false;
    }
}

// Именованное соединение закрывается до повторной проверки.
QString MainWindow::databaseTest()
{
    if (!QSqlDatabase::isDriverAvailable("QSQLITE"))
        return "Не найден драйвер QSQLITE";
    QString error;
    {
        auto db = QSqlDatabase::addDatabase("QSQLITE", "probe");
        db.setDatabaseName(":memory:");
        if (!db.open()) {
            error = db.lastError().text();
        } else {
            QSqlQuery query(db);
            if (!query.exec("CREATE TABLE probe (name TEXT)") ||
                !query.exec("INSERT INTO probe VALUES ('Анна'), ('Иван')") ||
                !query.exec("SELECT COUNT(*) FROM probe") || !query.next())
                error = "Ошибка SQL. " + query.lastError().text();
            else if (query.value(0).toInt() != 2)
                error = "Неверное количество строк";
        }
    }
    QSqlDatabase::removeDatabase("probe");
    return error;
}

void MainWindow::check()
{
    table->setRowCount(0);
    ok = true;
    row("Qt при сборке", QT_VERSION_STR);
    row("Qt при запуске", qVersion(), QString(qVersion()) == QT_VERSION_STR);
    row("Платформа", QGuiApplication::platformName());
    row("Каталог приложения", QCoreApplication::applicationDirPath());
    row("Путь к плагинам", QLibraryInfo::path(QLibraryInfo::PluginsPath));
    row("Поиск плагинов", QCoreApplication::libraryPaths().join("\n"));
    auto drivers = QSqlDatabase::drivers();
    row("Драйверы SQL", drivers.isEmpty() ? "Нет драйверов" : drivers.join(", "), drivers.contains("QSQLITE"));
    QString error = databaseTest();
    row("Пробная таблица SQLite", error.isEmpty() ? "Запрос выполнен, строк в таблице 2" : error, error.isEmpty());

    bool tls = QSslSocket::supportsSsl();
    row("Поддержка TLS", tls ? "Да" : "Нет", tls);
    QString version = QSslSocket::sslLibraryVersionString();
    row("Библиотека TLS", version.isEmpty() ? QSslSocket::activeBackend() : version);
    QNetworkAccessManager network;
    auto schemes = network.supportedSchemes();
    row("Схемы доступа", schemes.join(", "), schemes.contains("https"));

    QString svg = ":/icons/app.svg";
    bool loaded = QSvgRenderer(svg).isValid() && !QIcon(svg).pixmap(32, 32).isNull();
    row("Значок SVG", loaded ? "Загружен" : "Не удалось загрузить", loaded);
    QFile file(":/text/about.txt");
    int size = file.open(QFile::ReadOnly) ? file.readAll().size() : 0;
    row("Текст из ресурсов", QString("Прочитано байт %1").arg(size), size > 0);
    table->resizeRowsToContents();
    status->setText(ok ? "Все проверки пройдены" : "Обнаружены ошибки. Проверьте выделенные строки");
    status->setStyleSheet(ok ? "color:#126654;font-weight:bold" : "color:#b02739;font-weight:bold");
}

void MainWindow::showAbout()
{
    QDialog dialog(this);
    Ui::AboutDialog form;
    form.setupUi(&dialog);
    QFile file(":/text/about.txt");
    form.textLabel->setText(file.open(QFile::ReadOnly) ?
        QString::fromUtf8(file.readAll()) : "Текст не загружен");
    connect(form.closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}
