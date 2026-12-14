#ifndef DRAWINGCANVAS_H
#define DRAWINGCANVAS_H

#include <QList>
#include <QWidget>
#include "shape.h"

class DrawingCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit DrawingCanvas(QWidget *parent = nullptr);
    void setTool(Tool tool);
    void setColor(const QColor &color);
    void setAntialiasing(bool on);
    void clear();
    int shapeCount() const { return m_shapes.size(); }

signals:
    void shapesChanged(int count);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void drawShape(QPainter &painter, const Shape &shape) const;
    QList<Shape> m_shapes;
    Shape m_current;
    Tool m_tool = Tool::Line;
    QColor m_color = Qt::black;
    bool m_antialiasing = true;
    bool m_drawing = false;
};

#endif
