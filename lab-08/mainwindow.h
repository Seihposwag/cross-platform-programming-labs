#pragma once
#include <QWidget>
class SpinnerWidget;
class NotificationWidget;
class FadeDialog;
class QComboBox;
class QPlainTextEdit;
class QFrame;
class QAbstractAnimation;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow();
protected:
    void resizeEvent(QResizeEvent *) override;
private:
    void log(const QString &message);
    void geometryDemo();
    void groupDemo();
    QFrame *m_stage;
    QWidget *m_box;
    SpinnerWidget *m_spinner;
    NotificationWidget *m_note;
    FadeDialog *m_dialog;
    QComboBox *m_easing;
    QPlainTextEdit *m_log;
    QAbstractAnimation *m_boxAnimation = nullptr;
    bool m_alternate = false;
};
