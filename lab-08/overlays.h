#pragma once
#include <QDialog>
#include <QLabel>
class QPropertyAnimation;

class FadeDialog : public QDialog
{
public:
    explicit FadeDialog(QWidget *parent);
    void showAnimated();
    void reject() override;
private:
    QPropertyAnimation *m_fade;
};

class NotificationWidget : public QLabel
{
public:
    explicit NotificationWidget(QWidget *parent);
    void showAnimated();
};
