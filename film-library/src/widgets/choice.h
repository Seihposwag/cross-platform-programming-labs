#pragma once
#include <QtWidgets>

// Обрезаем внешнюю рамку и фон вместе с дочерними виджетами.
class RoundedFrame : public QObject
{
public:
    explicit RoundedFrame(QWidget *target, int radius = 11)
        : QObject(target), m_radius(radius)
    {
        target->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (event->type() == QEvent::Resize || event->type() == QEvent::Show) {
            auto widget = static_cast<QWidget *>(object);
            QPainterPath path;
            path.addRoundedRect(widget->rect(), m_radius, m_radius);
            widget->setMask(QRegion(path.toFillPolygon().toPolygon()));
        }
        return false;
    }

private:
    int m_radius;
};

inline void styleChoice(QComboBox *box)
{
    if (!box)
        return;
    auto list = new QListView(box);
    list->setMouseTracking(true);
    list->setSpacing(2);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    box->setView(list);
    box->setMaxVisibleItems(8);

    // У QComboBox рамка принадлежит отдельному всплывающему окну.
    auto popup = qobject_cast<QFrame *>(list->window());
    if (popup && popup->windowType() == Qt::Popup) {
        popup->setObjectName("choicePopup");
        popup->setFrameShape(QFrame::NoFrame);
        popup->setWindowFlag(Qt::FramelessWindowHint);
        popup->setWindowFlag(Qt::NoDropShadowWindowHint);
        new RoundedFrame(popup);
    }
}
