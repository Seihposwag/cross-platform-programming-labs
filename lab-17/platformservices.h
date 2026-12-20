#pragma once
#include <QObject>
#include <QKeySequence>
#include <QSystemTrayIcon>
#include <QMenu>

// Системные функции, доступность которых зависит от окружения.
class PlatformServices : public QObject
{
    Q_OBJECT
public:
    QString platformName() const;
    QString runtimeInfo() const;
    QString pathReport() const;
    QString encodingReport() const;
    QKeySequence quitKey() const;
    QString hotkeyHint() const;
    void initTray();
    bool hasTray() const;
    void notify();
signals:
    void showRequested();
    void quitRequested();
    void logLine(QString text);
private:
    QMenu m_menu;
    QSystemTrayIcon m_tray;
};
