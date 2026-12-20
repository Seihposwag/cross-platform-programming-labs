#pragma once
#include "mainwindow.h"
#include <QApplication>
#include <QTimer>
#include <QKeyEvent>
#include <QFile>
#include <QPushButton>
#include <QMessageBox>
#include <QStandardPaths>

// Проверка запускается только по флагу --check в отдельном каталоге.
inline int checkWindow(MainWindow &window, PlatformServices &services)
{
    window.activateWindow();
    QApplication::processEvents();
    QString name = services.platformName();
    for (auto button : window.findChildren<QPushButton *>()) {
        if (button->text() == "Пути и разделители" || button->text() == "Кодировки")
            button->click();
    }
    auto log = window.findChild<QPlainTextEdit *>();
    if (!log->toPlainText().contains("UTF-8") || !log->toPlainText().contains("Разделитель"))
        return 1;
    if (!window.grab().save(name + ".png"))
        return 2;
    QStandardPaths::setTestModeEnabled(true);
    QKeyEvent save(QEvent::KeyPress, Qt::Key_S, Qt::ControlModifier);
    QApplication::sendEvent(&window, &save);
    QFile file(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
               + "/platform_report.txt");
    if (!file.open(QIODevice::ReadOnly) || !file.readAll().contains(services.encodingReport().toUtf8())
        || !log->toPlainText().contains("Сохранено"))
        return 3;
    QStandardPaths::setTestModeEnabled(false);
    log->clear();
    services.notify();
    bool tray = services.hasTray();
    QKeyEvent hide(QEvent::KeyPress, Qt::Key_T, Qt::ControlModifier);
    QApplication::sendEvent(&window, &hide);
    if (window.isVisible() == tray)
        return 4;
    if (tray) {
        emit services.showRequested();
        if (!window.isVisible() || window.close() || window.isVisible())
            return 5;
        emit services.showRequested();
    }
    if (!window.grab().save(name + "-tray.png"))
        return 6;
    bool help = false;
    QTimer::singleShot(200, &window, [&] {
        auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (box) {
            help = box->text().contains("модификатор") && box->grab().save(name + "-help.png");
            box->accept();
        }
    });
    QKeyEvent helpKey(QEvent::KeyPress, Qt::Key_F1, Qt::NoModifier);
    QApplication::sendEvent(&window, &helpKey);
    if (!help)
        return 7;
    window.findChild<QCheckBox *>()->setChecked(false);
    return window.close() ? 0 : 8;
}
