#include <QSslSocket>
#pragma once
#include <QtWidgets>
#include "storage/library.h"

// Проверка среды из распакованного приложения без инструментов разработки.
class SystemInfo : public QDialog
{
public:
    explicit SystemInfo(QWidget *parent) : QDialog(parent)
    {
        setWindowTitle("Диагностика HalaKittyFilms");
        setMinimumWidth(530);
        auto form = new QFormLayout(this);
        form->setContentsMargins(25, 22, 25, 22);
        form->setSpacing(13);
        auto title = new QLabel("Проверка среды", this);
        title->setObjectName("title");
        form->addRow(title);
        auto row = [this, form](QString text, QString value) {
            auto label = new QLabel(value, this);
            label->setTextInteractionFlags(Qt::TextSelectableByMouse);
            label->setWordWrap(true);
            form->addRow(text, label);
        };
        row("Система", QSysInfo::prettyProductName());
        row("Версия Qt", qVersion());
#ifdef QT_DEBUG
        row("Сборка", "Debug");
#else
        row("Сборка", "Release");
#endif
        row("Интерфейс", QGuiApplication::platformName());
        row("База SQLite", QSqlDatabase::database().isOpen() ? "Подключена" : "Нет соединения");
        row("Значки SVG", QPixmap(":/icons/edit.svg").isNull() ? "Ошибка" : "Доступны");
        row("Постеры JPEG", QImageReader::supportedImageFormats().contains("jpeg") ? "Доступны" : "Ошибка");
        row("Защищённое соединение", QSslSocket::supportsSsl() ? "TLS доступен" : "TLS недоступен");
        row("Разделитель пути", QString(QDir::separator()));
        auto journal = new QPushButton("Открыть папку с log.txt", this);
        journal->setToolTip(QDir::toNativeSeparators(Library::folder() + "/log.txt"));
        connect(journal, &QPushButton::clicked, this, [] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(Library::folder()));
        });
        form->addRow("Журнал", journal);
        row("Текст UTF-8", QString::fromUtf8(QString("Съёмки в Москве").toUtf8()));
#ifdef Q_OS_WIN
        row("Уведомления", QSystemTrayIcon::isSystemTrayAvailable() ? "Системный трей" : "В окне приложения");
        row("Ключ Кинопоиска", "Диспетчер учётных данных Windows");
#elif defined(Q_OS_LINUX)
        row("Уведомления", "В окне и терминале");
        row("Ключ Кинопоиска", "До выхода из программы");
#endif
        auto close = new QPushButton("Закрыть", this);
        connect(close, &QPushButton::clicked, this, &QDialog::accept);
        form->addRow(close);
    }
};
