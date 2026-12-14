#include "digitfilter.h"

#include <QClipboard>
#include <QDebug>
#include <QEvent>
#include <QGuiApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QMouseEvent>

DigitFilter::DigitFilter(QObject *parent) : QObject(parent)
{
    qDebug() << "[CREATE] DigitFilter";
}

bool DigitFilter::isDigitsOnly(const QString &text)
{
    for (QChar symbol : text) {
        if (!symbol.isDigit())
            return false;
    }
    return true;
}

bool DigitFilter::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        auto *key = static_cast<QKeyEvent *>(event);

        // Navigation and editing keys work as usual.
        switch (key->key()) {
        case Qt::Key_Backspace:
        case Qt::Key_Delete:
        case Qt::Key_Left:
        case Qt::Key_Right:
        case Qt::Key_Home:
        case Qt::Key_End:
        case Qt::Key_Tab:
        case Qt::Key_Backtab:
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Escape:
            return false;
        }

        if (key->matches(QKeySequence::Paste)) {
            const QString text = QGuiApplication::clipboard()->text();
            if (isDigitsOnly(text))
                return false;
            emit inputBlocked(QStringLiteral("вставка из буфера «%1»").arg(text));
            return true;
        }

        if (key->matches(QKeySequence::Copy) ||
            key->matches(QKeySequence::Cut) ||
            key->matches(QKeySequence::SelectAll) ||
            key->matches(QKeySequence::Undo) ||
            key->matches(QKeySequence::Redo))
            return false;

        if (key->text().isEmpty() || isDigitsOnly(key->text()))
            return false;

        emit inputBlocked(QStringLiteral("символ «%1»").arg(key->text()));
        return true;
    }

    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        qDebug() << "[MOUSE] press" << watched->objectName() << mouse->position().toPoint();
        return false;
    }

    if (event->type() == QEvent::ContextMenu) {
        emit inputBlocked(QStringLiteral("контекстное меню"));
        return true;
    }

    if (event->type() == QEvent::DragEnter || event->type() == QEvent::Drop) {
        event->ignore();
        emit inputBlocked(QStringLiteral("drag&drop"));
        return true;
    }

    if (event->type() == QEvent::InputMethod) {
        auto *input = static_cast<QInputMethodEvent *>(event);
        if (!isDigitsOnly(input->commitString())) {
            emit inputBlocked(QStringLiteral("метод ввода"));
            return true;
        }
    }

    return false;
}
