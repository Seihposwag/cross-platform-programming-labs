#include "colorwidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QRandomGenerator>

ColorWidget::ColorWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(155);
    resetPalette();
}

QColor ColorWidget::color() const
{
    return m_black ? QColor(Qt::black) : m_colors[m_index];
}

void ColorWidget::refresh()
{
    update();
    emit colorChanged(color());
}

void ColorWidget::resetPalette()
{
    m_colors = {QColor("#355c9a"), QColor("#287c72"), QColor("#a25735"),
                QColor("#93476b"), QColor("#5e588e"), QColor("#658236")};
    m_index = 0;
    m_black = false;
    refresh();
}

void ColorWidget::stepColor(int step)
{
    const int count = m_colors.size();
    m_index = (m_index + step + count) % count;
    m_black = false;
    refresh();
}

void ColorWidget::randomColor()
{
    // Выбираем другой индекс, чтобы смена цвета была заметна.
    stepColor(QRandomGenerator::global()->bounded(1, int(m_colors.size())));
}

void ColorWidget::blink()
{
    m_black = !m_black;
    refresh();
}

void ColorWidget::addColor(const QColor &color)
{
    m_colors.append(color);
    m_index = m_colors.size() - 1;
    m_black = false;
    refresh();
}

void ColorWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), color());
}

void ColorWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        stepColor(1);
        emit mouseAction(QStringLiteral("Левый клик"));
    } else if (event->button() == Qt::RightButton) {
        stepColor(-1);
        emit mouseAction(QStringLiteral("Правый клик"));
    } else {
        QWidget::mousePressEvent(event);
    }
}
