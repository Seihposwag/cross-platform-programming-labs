#include "mainwindow.h"
#include "drawingcanvas.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QDebug>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("ShapeEditor — редактор фигур"));
    resize(680, 480);

    auto *root = new QVBoxLayout(this);
    auto *tools = new QHBoxLayout;
    root->addLayout(tools);
    tools->addWidget(new QLabel(QStringLiteral("Инструмент"), this));
    auto *group = new QButtonGroup(this);
    group->setExclusive(true);
    auto addTool = [&](const QString &name, Tool tool) {
        auto *button = new QPushButton(name, this);
        button->setCheckable(true);
        group->addButton(button);
        tools->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, tool] {
            selectTool(tool);
        });
        return button;
    };
    addTool(QStringLiteral("Линия"), Tool::Line)->setChecked(true);
    addTool(QStringLiteral("Прямоугольник"), Tool::Rect);
    addTool(QStringLiteral("Эллипс"), Tool::Ellipse);
    tools->addStretch();

    auto *colors = new QHBoxLayout;
    root->addLayout(colors);
    colors->addWidget(new QLabel(QStringLiteral("Цвет"), this));
    auto addColor = [&](const QString &name, const QColor &color) {
        auto *button = new QPushButton(name, this);
        button->setToolTip(color.name());
        colors->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, color] {
            selectColor(color);
        });
    };
    addColor(QStringLiteral("Чёрный"), Qt::black);
    addColor(QStringLiteral("Красный"), QColor("#e74c3c"));
    addColor(QStringLiteral("Зелёный"), QColor("#2ecc71"));
    addColor(QStringLiteral("Синий"), QColor("#3498db"));
    colors->addStretch();

    m_canvas = new DrawingCanvas(this);
    m_canvas->setObjectName(QStringLiteral("drawingCanvas"));
    root->addWidget(m_canvas, 1);

    auto *bottom = new QHBoxLayout;
    root->addLayout(bottom);
    m_aa = new QCheckBox(QStringLiteral("Сглаживание"), this);
    m_aa->setChecked(true);
    bottom->addWidget(m_aa);
    bottom->addStretch();
    auto *clear = new QPushButton(QStringLiteral("Очистить"), this);
    bottom->addWidget(clear);
    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("status"));
    root->addWidget(m_status);

    connect(m_canvas, &DrawingCanvas::shapesChanged, this, &MainWindow::refreshStatus);
    connect(m_aa, &QCheckBox::toggled, this, [this](bool on) {
        m_canvas->setAntialiasing(on);
        refreshStatus();
    });
    connect(clear, &QPushButton::clicked, m_canvas, &DrawingCanvas::clear);
    refreshStatus();
    qDebug() << "[INIT] ShapeEditor";
}

void MainWindow::selectTool(Tool tool)
{
    m_tool = tool;
    m_canvas->setTool(tool);
    refreshStatus();
}

void MainWindow::selectColor(const QColor &color)
{
    m_color = color;
    m_canvas->setColor(color);
    refreshStatus();
}

void MainWindow::refreshStatus()
{
    QString name;
    if (m_tool == Tool::Line)
        name = QStringLiteral("Линия");
    else if (m_tool == Tool::Rect)
        name = QStringLiteral("Прямоугольник");
    else
        name = QStringLiteral("Эллипс");

    m_status->setText(QStringLiteral("Инструмент: %1 | Цвет: %2 | Фигур: %3 | AA: %4")
                       .arg(name, m_color.name())
                       .arg(m_canvas->shapeCount())
                       .arg(m_aa->isChecked() ? QStringLiteral("вкл") : QStringLiteral("выкл")));
}
