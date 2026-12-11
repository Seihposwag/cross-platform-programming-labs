#include "palettebutton.h"

#include <QDebug>

PaletteButton::PaletteButton(const QColor &color, QWidget *parent)
    : QPushButton(color.name(), parent), m_color(color)
{
    setToolTip(QStringLiteral("Добавить цвет в палитру холста"));
    qDebug().noquote() << "[CREATE] PaletteButton" << m_color.name();
}

PaletteButton::~PaletteButton()
{
    qDebug().noquote() << "[DESTROY] PaletteButton" << m_color.name();
}
