#pragma once
#include <QtWidgets>
#include "api/kinopoisk.h"

// Одна форма для нового фильма и изменения существующей карточки.
class Editor : public QDialog
{
public:
    explicit Editor(QJsonObject film, QWidget *parent);
    QJsonObject resultFilm() const { return m_film; }

private:
    void save();
    void choosePoster();
    void chooseFilm(QJsonArray films, int pages, QString error);
    void search(int page);
    void attachPoster(QImage image, QString label);
    QString m_query;
    int m_page = 1;
    QJsonObject m_film;
    QLineEdit *m_title, *m_genre;
    QSpinBox *m_year;
    QDoubleSpinBox *m_rating;
    QComboBox *m_status;
    QTextEdit *m_notes;
    QPushButton *m_online, *m_poster;
    Kinopoisk m_api;
};
