#pragma once
#include <QWidget>
#include "database.h"
class QSqlTableModel;
class QTableView;
class QLineEdit;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QCloseEvent;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow();
    ~MainWindow() override;
protected:
    void closeEvent(QCloseEvent *event) override;
private slots:
    void addContact();
    void removeSelected();
    void submitChanges();
    void revertChanges();
    void refresh();
    void applyFilter();
    void bulkInsertDemo();
    void rollbackDemo();
    void schemaErrorDemo();
private:
    void refreshGroups();
    void refreshStatus();
    void log(const QString &message);
    void warn(const QString &message);
    bool clean();
    bool submit();
    Database m_database;
    QSqlTableModel *m_model=nullptr;
    QTableView *m_view;
    QLineEdit *m_search;
    QComboBox *m_group;
    QLabel *m_status;
    QPlainTextEdit *m_log;
};
