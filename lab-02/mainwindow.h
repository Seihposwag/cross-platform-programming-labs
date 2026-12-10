#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QPointer>
#include <QWidget>

class LogButton;
class LogPanel;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;

class MainWindow : public QWidget
{
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void moveWidget();
    void deletePanel();
    void detachDemo();
    void watch(QWidget *widget, const QString &name);
    void log(const QString &message);

    QVBoxLayout *m_rootLayout = nullptr;
    QVBoxLayout *m_panelLayout = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QPushButton *m_move = nullptr;
    QPushButton *m_delete = nullptr;
    QPointer<LogPanel> m_panel;
    QPointer<LogButton> m_movable;
};

#endif // MAINWINDOW_H
