#pragma once
#include <QtWidgets>

// Доступ к ключу текущего пользователя и настройка из приложения.
namespace KeyDialog {
QString read();
bool store(const QString &key);
bool edit(QWidget *parent);
}
