#pragma once
#include <QWidget>
#include <QColor>
#include <QPropertyAnimation>

class SpinnerWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int angle READ angle WRITE setAngle)
    Q_PROPERTY(QColor spinColor READ spinColor WRITE setSpinColor)
public:
    explicit SpinnerWidget(QWidget *parent);
    int angle() const { return m_angle; }
    QColor spinColor() const { return m_color; }
    void setAngle(int angle);
    void setSpinColor(const QColor &color);
    bool spinning() const;
    void toggle();
protected:
    void paintEvent(QPaintEvent *) override;
private:
    int m_angle = 0;
    QColor m_color = QColor("#3498db");
    QPropertyAnimation *m_spin;
    QPropertyAnimation *m_fade;
};
