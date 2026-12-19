#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QListView;
class QPushButton;
class QStringListModel;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addItem();
    void removeSelected();
    void clearAll();
    void refreshStatus();

private:
    QStringListModel *m_model;
    QListView *m_view;
    QLineEdit *m_input;
    QPushButton *m_remove;
    QLabel *m_status;
};

#endif
