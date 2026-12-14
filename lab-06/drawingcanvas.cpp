#include "drawingcanvas.h"

#include <QDebug>
#include <QMouseEvent>
#include <QPainter>

DrawingCanvas::DrawingCanvas(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(480, 360);
    qDebug() << "[CREATE] DrawingCanvas";
}

void DrawingCanvas::setTool(Tool tool)
{
    m_tool = tool;
    qDebug() << "[TOOL]" << int(tool);
}

void DrawingCanvas::setColor(const QColor &color)
{
    m_color = color;
    qDebug().noquote() << "[COLOR]" << color.name();
}

void DrawingCanvas::setAntialiasing(bool on)
{
    m_antialiasing = on;
    update();
    qDebug() << "[AA]" << on;
}

void DrawingCanvas::clear()
{
    m_shapes.clear();
    m_drawing = false;
    update();
    emit shapesChanged(0);
    qDebug() << "[CLEAR] Canvas cleared";
}

void DrawingCanvas::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::white);
    painter.setRenderHint(QPainter::Antialiasing, m_antialiasing);
    for (const Shape &shape : m_shapes)
        drawShape(painter, shape);
    if (m_drawing)
        drawShape(painter, m_current);
    qDebug() << "[PAINT] shapes:" << m_shapes.size() << "preview:" << m_drawing;
}

void DrawingCanvas::drawShape(QPainter &painter, const Shape &shape) const
{
    painter.setPen(QPen(shape.penColor, shape.penWidth));
    const QRect bounds = QRect(shape.start, shape.end).normalized();
    if (shape.tool == Tool::Line) {
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(shape.start, shape.end);
    } else {
        painter.setBrush(shape.fillColor);
        if (shape.tool == Tool::Rect)
            painter.drawRect(bounds);
        else
            painter.drawEllipse(bounds);
    }
}

void DrawingCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;

    m_drawing = true;
    m_current.tool = m_tool;
    m_current.penColor = m_color;
    m_current.fillColor = m_color;
    m_current.fillColor.setAlpha(60);
    m_current.start = event->position().toPoint();
    m_current.end = m_current.start;
    qDebug() << "[MOUSE] press" << m_current.start;
    update();
}

void DrawingCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_drawing)
        return;

    m_current.end = event->position().toPoint();
    update();
}

void DrawingCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_drawing || event->button() != Qt::LeftButton)
        return;

    m_current.end = event->position().toPoint();
    m_shapes.append(m_current);
    m_drawing = false;
    qDebug() << "[MOUSE] release" << m_current.end << "shapes:" << m_shapes.size();
    update();
    emit shapesChanged(m_shapes.size());
}
