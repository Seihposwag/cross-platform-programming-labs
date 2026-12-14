#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include "shape.h"

class DrawingCanvas;
class QLabel;
class QCheckBox;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void selectTool(Tool tool);
    void selectColor(const QColor &color);
    void refreshStatus();

    DrawingCanvas *m_canvas;
    QLabel *m_status;
    QCheckBox *m_aa;
    Tool m_tool = Tool::Line;
    QColor m_color = Qt::black;
};

#endif
