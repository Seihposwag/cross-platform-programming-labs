#include "spinner.h"
#include <QPainter>
#include <QGraphicsOpacityEffect>

SpinnerWidget::SpinnerWidget(QWidget *parent) : QWidget(parent)
{
    resize(96, 96);
    auto *effect = new QGraphicsOpacityEffect(this);
    effect->setOpacity(0);
    setGraphicsEffect(effect);
    m_spin = new QPropertyAnimation(this, "angle", this);
    m_spin->setStartValue(0);
    m_spin->setEndValue(360);
    m_spin->setDuration(1000);
    m_spin->setLoopCount(-1);
    m_spin->setEasingCurve(QEasingCurve::Linear);
    m_fade = new QPropertyAnimation(effect, "opacity", this);
    m_fade->setDuration(250);
}
void SpinnerWidget::setAngle(int angle)
{
    m_angle = angle;
    update();
}
void SpinnerWidget::setSpinColor(const QColor &color)
{
    m_color = color;
    update();
}
bool SpinnerWidget::spinning() const
{
    return m_spin->state() == QAbstractAnimation::Running;
}
void SpinnerWidget::toggle()
{
    bool start = !spinning();
    if (start)
        m_spin->start();
    else
        m_spin->stop();
    m_fade->stop();
    m_fade->setStartValue(graphicsEffect()->property("opacity"));
    m_fade->setEndValue(start ? 1.0 : 0.0);
    m_fade->start();
}
void SpinnerWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(width()/2, height()/2);
    painter.rotate(m_angle);
    painter.setPen(Qt::NoPen);
    for (int i = 0; i < 12; ++i) {
        QColor color = m_color;
        color.setAlpha(35 + i * 20);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(0, -34), 5, 5);
        painter.rotate(30);
    }
}
