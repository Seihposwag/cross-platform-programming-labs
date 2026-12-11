#ifndef COLORWIDGET_H
#define COLORWIDGET_H

#include <QColor>
#include <QVector>
#include <QWidget>

class ColorWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ColorWidget(QWidget *parent = nullptr);
    QColor color() const;
    void stepColor(int step);
    void randomColor();
    void blink();
    void addColor(const QColor &color);
    void resetPalette();

signals:
    void colorChanged(const QColor &color);
    void mouseAction(const QString &action);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void refresh();
    QVector<QColor> m_colors;
    int m_index = 0;
    bool m_black = false;
};

#endif
