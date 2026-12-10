#ifndef WIDGETS_H
#define WIDGETS_H

#include <QDebug>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

class LogButton : public QPushButton
{
public:
    explicit LogButton(const QString &name, QWidget *parent)
        : QPushButton(name, parent), m_name(name)
    {
        qDebug().noquote() << "[CREATE]" << m_name;
    }

    ~LogButton() override
    {
        qDebug().noquote() << "[DESTROY]" << m_name;
    }

private:
    QString m_name;
};

class LogPanel : public QFrame
{
public:
    explicit LogPanel(const QString &name, QWidget *parent)
        : QFrame(parent)
    {
        setObjectName(name);
        setFrameShape(QFrame::StyledPanel);
        qDebug().noquote() << "[CREATE]" << objectName();
    }

    ~LogPanel() override
    {
        qDebug().noquote() << "[DESTROY]" << objectName();
    }
};

#endif // WIDGETS_H
