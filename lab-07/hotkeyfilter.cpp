#include "hotkeyfilter.h"

#include <QDebug>
#include <QKeyEvent>

HotkeyFilter::HotkeyFilter(QObject *parent) : QObject(parent)
{
    qDebug() << "[CREATE] HotkeyFilter";
}

bool HotkeyFilter::eventFilter(QObject *, QEvent *event)
{
    if (event->type() != QEvent::KeyPress)
        return false;

    auto *key = static_cast<QKeyEvent *>(event);
    if (key->modifiers() == Qt::ControlModifier && key->key() == Qt::Key_F) {
        qDebug() << "[HOTKEY] Ctrl+F";
        emit findRequested();
        return true;
    }
    return false;
}
