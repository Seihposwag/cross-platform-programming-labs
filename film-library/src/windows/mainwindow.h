#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>

#include "core/catalog.h"

class QCloseEvent;
class QDoubleSpinBox;
class QLineEdit;
class QListWidget;
class QSpinBox;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void clearForm();
    void showFilm(int row);
    void addFilm();
    void editFilm();
    void removeFilm();
    void refreshList();
    Film formFilm() const;
    void setAutosave(bool enabled);
    bool saveCatalog();

    QTimer m_saveTimer;
    QMetaObject::Connection m_saveConnection;
    bool m_dirty = false;
    bool m_canSave = true;

    Catalog *m_catalog;
    QListWidget *m_list;
    QLineEdit *m_title;
    QSpinBox *m_year;
    QLineEdit *m_genre;
    QDoubleSpinBox *m_rating;
};

#endif
