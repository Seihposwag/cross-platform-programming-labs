#include "platformservices.h"
#include <QApplication>
#include <QDir>
#include <QStandardPaths>
#include <QLocale>
#include <QDebug>
#ifdef USE_DBUS_NOTIFICATIONS
#include <QDBusInterface>
#include <QDBusReply>
#endif

QString PlatformServices::platformName() const
{
#ifdef Q_OS_WIN
    return "Windows";
#elif defined(Q_OS_MACOS)
    return "macOS";
#elif defined(Q_OS_LINUX)
    return "Linux";
#elif defined(Q_OS_UNIX)
    return "Unix";
#else
    return "Неизвестная ОС";
#endif
}

QString PlatformServices::runtimeInfo() const
{
    return QSysInfo::prettyProductName() + "   /   " + QSysInfo::currentCpuArchitecture()
        + "   /   Qt " + qVersion() + "\nЯдро   " + QSysInfo::kernelType()
        + " " + QSysInfo::kernelVersion();
}

QString PlatformServices::pathReport() const
{
    using Paths = QStandardPaths;
    QString path = QDir::toNativeSeparators("папка/подпапка/файл.txt");
    return "Разделитель   " + QString(QDir::separator())
        + "\nВ системе   " + path + "\nВ Qt   " + QDir::fromNativeSeparators(path)
        + "\nДанные   " + QDir::toNativeSeparators(Paths::writableLocation(Paths::AppDataLocation))
        + "\nНастройки   " + QDir::toNativeSeparators(Paths::writableLocation(Paths::AppConfigLocation))
        + "\nВременные файлы   " + QDir::toNativeSeparators(Paths::writableLocation(Paths::TempLocation))
        + "\nДокументы   " + QDir::toNativeSeparators(Paths::writableLocation(Paths::DocumentsLocation));
}

QString PlatformServices::encodingReport() const
{
    QString sample = "Проверка кодировки: ёж, номер 5";
    QByteArray utf = sample.toUtf8();
    QByteArray local = sample.toLocal8Bit();
    return QString("Локаль   %1\nUTF-8   %2 байт   %3\nЛокальная   %4 байт   %5")
        .arg(QLocale::system().name()).arg(utf.size()).arg(QString::fromUtf8(utf))
        .arg(local.size()).arg(QString::fromLocal8Bit(local));
}

QKeySequence PlatformServices::quitKey() const
{
    QKeySequence key(QKeySequence::Quit);
    if (key.isEmpty())
        return QKeySequence(Qt::CTRL | Qt::Key_Q);
    return key;
}

QString PlatformServices::hotkeyHint() const
{
    return QKeySequence(QKeySequence::Save).toString(QKeySequence::NativeText)
        + "   сохранить      " + QKeySequence(Qt::CTRL | Qt::Key_T).toString(QKeySequence::NativeText)
        + "   в трей      " + quitKey().toString(QKeySequence::NativeText) + "   выход      F1   справка";
}

void PlatformServices::initTray()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        emit logLine("Трей недоступен. Окно останется на экране при попытке скрытия.");
        return;
    }
    m_menu.addAction("Показать", this, &PlatformServices::showRequested);
    m_menu.addAction("Уведомление", this, &PlatformServices::notify);
    m_menu.addAction("Выход", this, &PlatformServices::quitRequested);
    m_tray.setContextMenu(&m_menu);
    m_tray.setIcon(QApplication::windowIcon());
    m_tray.setToolTip("PlatformDemo");
    connect(&m_tray, &QSystemTrayIcon::activated, this, [this](auto reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
            emit showRequested();
    });
    m_tray.show();
    emit logLine("Трей доступен. Для возврата нажмите значок приложения.");
}

bool PlatformServices::hasTray() const
{
    return m_tray.isVisible() && QSystemTrayIcon::isSystemTrayAvailable();
}

void PlatformServices::notify()
{
    QString text = "Приложение работает на " + platformName();
#ifdef Q_OS_WIN
    if (hasTray() && QSystemTrayIcon::supportsMessages()) {
        m_tray.showMessage("PlatformDemo", text);
        emit logLine("Уведомление передано в системный трей.");
        return;
    }
#elif defined(USE_DBUS_NOTIFICATIONS)
    QDBusInterface service("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                           "org.freedesktop.Notifications", QDBusConnection::sessionBus());
    if (service.isValid()) {
        service.setTimeout(2000);
        QDBusReply<uint> reply = service.call("Notify", "PlatformDemo", uint(0), "",
            "PlatformDemo", text, QStringList(), QVariantMap(), 3000);
        if (reply.isValid()) {
            emit logLine("Уведомление принято службой D-Bus.");
            return;
        }
    }
#endif
    QString message = "Уведомления недоступны. " + text;
    qInfo().noquote() << message;
    emit logLine(message);
}
