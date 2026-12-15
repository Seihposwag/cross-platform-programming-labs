#include "overlays.h"
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QPushButton>
#include <QVBoxLayout>
#include <QDebug>

FadeDialog::FadeDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Диалог"));
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(QStringLiteral("Плавное появление диалога"), this));
    auto *button = new QPushButton(QStringLiteral("Закрыть"), this);
    layout->addWidget(button);
    connect(button, &QPushButton::clicked, this, &FadeDialog::reject);
    m_fade = new QPropertyAnimation(this, "windowOpacity", this);
    m_fade->setDuration(400);
    connect(m_fade, &QPropertyAnimation::finished, this, [this] {
        if (windowOpacity() < 0.01)
            hide();
    });
}
void FadeDialog::showAnimated()
{
    m_fade->stop();
    setWindowOpacity(0);
    show();
    raise();
    m_fade->setStartValue(0.0);
    m_fade->setEndValue(1.0);
    m_fade->start();
    qDebug() << "[DIALOG] fade in";
}
void FadeDialog::reject()
{
    m_fade->stop();
    m_fade->setStartValue(windowOpacity());
    m_fade->setEndValue(0.0);
    m_fade->start();
    qDebug() << "[DIALOG] fade out";
}
NotificationWidget::NotificationWidget(QWidget *parent) : QLabel(parent)
{
    setText(QStringLiteral("Операция выполнена"));
    setAlignment(Qt::AlignCenter);
    setStyleSheet("background:#287b65;color:white;border-radius:8px;");
    resize(220, 48);
    hide();
}
void NotificationWidget::showAnimated()
{
    if (isVisible())
        return;
    auto *effect = new QGraphicsOpacityEffect(this);
    effect->setOpacity(1);
    setGraphicsEffect(effect);
    auto *sequence = new QSequentialAnimationGroup(this);
    auto *slide = new QPropertyAnimation(this, "pos");
    slide->setStartValue(QPoint(parentWidget()->width(), 12));
    slide->setEndValue(QPoint(parentWidget()->width()-width()-12, 12));
    slide->setDuration(500);
    slide->setEasingCurve(QEasingCurve::OutQuad);
    sequence->addAnimation(slide);
    sequence->addPause(1000);
    auto *fade = new QPropertyAnimation(effect, "opacity");
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    fade->setDuration(500);
    sequence->addAnimation(fade);
    connect(sequence, &QSequentialAnimationGroup::finished, this, [this] {
        hide();
        qDebug() << "[NOTIFY] finished";
    });
    move(parentWidget()->width(), 12);
    show();
    raise();
    sequence->start(QAbstractAnimation::DeleteWhenStopped);
    qDebug() << "[NOTIFY] slide";
}
