#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "core/catalog.h"

class QDoubleSpinBox;
class QLineEdit;
class QListWidget;
class QSpinBox;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void clearForm();
    void showFilm(int row);
    void addFilm();
    void editFilm();
    void removeFilm();
    void refreshList();
    Film formFilm() const;

    Catalog *m_catalog;
    QListWidget *m_list;
    QLineEdit *m_title;
    QSpinBox *m_year;
    QLineEdit *m_genre;
    QDoubleSpinBox *m_rating;
};

#endif
