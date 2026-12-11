#include "mainwindow.h"

#include <QAction>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_catalog(new Catalog(this))
{
    setWindowTitle(QStringLiteral("Медиатека фильмов"));
    resize(760, 420);

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *layout = new QHBoxLayout(central);
    m_list = new QListWidget(central);
    m_list->setObjectName(QStringLiteral("films"));
    layout->addWidget(m_list, 3);

    auto *formPanel = new QWidget(central);
    layout->addWidget(formPanel, 2);
    auto *form = new QFormLayout(formPanel);
    m_title = new QLineEdit(formPanel);
    m_title->setObjectName(QStringLiteral("filmTitle"));
    m_year = new QSpinBox(formPanel);
    m_year->setRange(1888, 2100);
    m_genre = new QLineEdit(formPanel);
    m_genre->setObjectName(QStringLiteral("filmGenre"));
    m_rating = new QDoubleSpinBox(formPanel);
    m_rating->setRange(0, 10);
    m_rating->setDecimals(1);
    form->addRow(QStringLiteral("Название"), m_title);
    form->addRow(QStringLiteral("Год"), m_year);
    form->addRow(QStringLiteral("Жанр"), m_genre);
    form->addRow(QStringLiteral("Рейтинг"), m_rating);

    auto *addButton = new QPushButton(QStringLiteral("Добавить"), formPanel);
    auto *editButton = new QPushButton(QStringLiteral("Применить правки"), formPanel);
    form->addRow(addButton, editButton);

    auto *fileMenu = menuBar()->addMenu(QStringLiteral("Файл"));
    auto *filmsMenu = menuBar()->addMenu(QStringLiteral("Фильмы"));
    auto *helpMenu = menuBar()->addMenu(QStringLiteral("Справка"));
    auto *toolbar = addToolBar(QStringLiteral("Фильмы"));

    auto *clearAction = fileMenu->addAction(QStringLiteral("Новая карточка"), this, &MainWindow::clearForm);
    clearAction->setShortcut(QKeySequence::New);
    fileMenu->addAction(QStringLiteral("Выход"), this, &QWidget::close);
    auto *addAction = filmsMenu->addAction(QStringLiteral("Добавить"), this, &MainWindow::addFilm);
    auto *editAction = filmsMenu->addAction(QStringLiteral("Применить правки"), this, &MainWindow::editFilm);
    auto *removeAction = filmsMenu->addAction(QStringLiteral("Удалить"), this, &MainWindow::removeFilm);
    removeAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+D")));
    toolbar->addAction(clearAction);
    toolbar->addAction(addAction);
    toolbar->addAction(editAction);
    toolbar->addAction(removeAction);
    helpMenu->addAction(QStringLiteral("О программе"), this, [this] {
        QMessageBox::information(this, QStringLiteral("Медиатека фильмов"),
                                 QStringLiteral("Заполните карточку и нажмите «Добавить». Выберите фильм в списке, чтобы изменить его."));
    });

    connect(addButton, &QPushButton::clicked, this, &MainWindow::addFilm);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editFilm);
    connect(m_list, &QListWidget::currentRowChanged, this, &MainWindow::showFilm);
    connect(m_catalog, &Catalog::changed, this, &MainWindow::refreshList);
    connect(m_catalog, &Catalog::errorOccurred, this, [this](const QString &message) {
        statusBar()->showMessage(message);
    });
    clearForm();
    statusBar()->showMessage(QStringLiteral("Каталог открыт"));
}

Film MainWindow::formFilm() const
{
    return {m_title->text(), m_year->value(), m_genre->text(), m_rating->value()};
}

void MainWindow::clearForm()
{
    m_list->setCurrentRow(-1);
    m_title->clear();
    m_year->setValue(2026);
    m_genre->clear();
    m_rating->setValue(0);
    m_title->setFocus();
}

void MainWindow::showFilm(int row)
{
    if (row < 0 || row >= m_catalog->films().size())
        return;

    const Film &film = m_catalog->films()[row];
    m_title->setText(film.title);
    m_year->setValue(film.year);
    m_genre->setText(film.genre);
    m_rating->setValue(film.rating);
}

void MainWindow::addFilm()
{
    if (m_catalog->addFilm(formFilm()))
        clearForm();
}

void MainWindow::editFilm()
{
    const int row = m_list->currentRow();
    if (m_catalog->editFilm(row, formFilm()))
        m_list->setCurrentRow(row);
}

void MainWindow::removeFilm()
{
    const int row = m_list->currentRow();
    if (row < 0) {
        statusBar()->showMessage(QStringLiteral("Выберите фильм для удаления."));
        return;
    }
    const auto answer = QMessageBox::question(this, QStringLiteral("Удаление фильма"),
                                               QStringLiteral("Удалить выбранный фильм?"));
    if (answer == QMessageBox::Yes && m_catalog->removeFilm(row))
        clearForm();
}

void MainWindow::refreshList()
{
    m_list->clear();
    for (const Film &film : m_catalog->films()) {
        m_list->addItem(QStringLiteral("%1 (%2) · %3 · %4/10")
                        .arg(film.title).arg(film.year).arg(film.genre).arg(film.rating));
    }
    statusBar()->showMessage(QStringLiteral("Фильмов в каталоге: %1").arg(m_list->count()));
}
