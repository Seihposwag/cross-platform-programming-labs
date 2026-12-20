#pragma once
#include "models/filmfilter.h"
#include "widgets/chart.h"
#include "threads/transfer.h"
#include "network/exchange.h"

// Главное окно соединяет таблицу, фильтры и действия пользователя.
class MainWindow : public QMainWindow
{
public:
    MainWindow();
    friend class FilmTest;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildView();
    void buildMenu();
    void theme(bool dark);
    void refresh(QString id = {});
    void filter();
    void details();
    QJsonObject current() const;
    void edit(bool adding);
    void erase();
    void share();
    void transfer(bool exporting, QString path = {});
    void notify(QString text);
    bool failed(QString error);

    QSqlTableModel m_model;
    FilmFilter m_filter;
    Transfer m_transfer;
    Exchange m_exchange;
    QTableView *m_table;
    QLineEdit *m_search;
    QComboBox *m_genre, *m_status;
    QLabel *m_title, *m_meta, *m_cover, *m_notes, *m_count, *m_toast;
    QProgressBar *m_progress;
    Chart *m_chart;
    QPropertyAnimation *m_animation;
    QAction *m_edit, *m_remove, *m_share;
#ifdef Q_OS_WIN
    QSystemTrayIcon *m_tray = nullptr;
#endif
    bool m_busy = false;
};
