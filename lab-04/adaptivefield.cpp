#include "adaptivefield.h"

#include <QDebug>
#include <QResizeEvent>

AdaptiveLineEdit::AdaptiveLineEdit(const QString &name, int preferredWidth, QWidget *parent)
    : QLineEdit(parent), m_preferredWidth(preferredWidth)
{
    setObjectName(name);
    setSizePolicy(QSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed, QSizePolicy::LineEdit));
    qDebug().noquote() << "[CREATE]" << objectName();
}

QSize AdaptiveLineEdit::sizeHint() const
{
    QSize hint = QLineEdit::sizeHint();
    if (m_preferredWidth > 0)
        hint.setWidth(m_preferredWidth);
    return hint;
}

void AdaptiveLineEdit::setHorizontalPolicy(QSizePolicy::Policy policy)
{
    QSizePolicy size = sizePolicy();
    size.setHorizontalPolicy(policy);
    setSizePolicy(size);
    updateGeometry();
}

void AdaptiveLineEdit::resizeEvent(QResizeEvent *event)
{
    QLineEdit::resizeEvent(event);
    qDebug().noquote() << "[RESIZE]" << objectName() << event->size();
}

AdaptiveTextEdit::AdaptiveTextEdit(QWidget *parent) : QPlainTextEdit(parent)
{
    setObjectName(QStringLiteral("Описание"));
    setSizePolicy(QSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding, QSizePolicy::DefaultType));
    qDebug().noquote() << "[CREATE]" << objectName();
}

QSize AdaptiveTextEdit::sizeHint() const
{
    return {280, 112};
}

QSize AdaptiveTextEdit::minimumSizeHint() const
{
    return {160, 72};
}

void AdaptiveTextEdit::setVerticalPolicy(QSizePolicy::Policy policy)
{
    QSizePolicy size = sizePolicy();
    size.setVerticalPolicy(policy);
    setSizePolicy(size);
    updateGeometry();
}

void AdaptiveTextEdit::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    qDebug().noquote() << "[RESIZE]" << objectName() << event->size();
}
