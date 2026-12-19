#pragma once
#include <QString>

namespace Logger {
bool install(const QString &directory, QString *error);
QString filePath();
void uninstall();
}
