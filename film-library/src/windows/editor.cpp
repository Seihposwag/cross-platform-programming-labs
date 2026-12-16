#include "editor.h"
#include "core/catalog.h"

// Виджеты ограничивают числа, текст проверяем при сохранении.
Editor::Editor(QJsonObject film, QWidget *parent) : QDialog(parent), m_film(film)
{
    setWindowTitle(film.isEmpty() ? "Новый фильм" : "Изменить фильм");
    setMinimumWidth(470);
    auto form = new QFormLayout(this);
    form->setContentsMargins(24, 24, 24, 24);
    form->setSpacing(12);
    m_online = new QPushButton("Найти в каталоге Studio Ghibli", this);
    m_title = new QLineEdit(film.value("title").toString(), this);
    m_year = new QSpinBox(this);
    m_year->setRange(Film::FIRST_YEAR, Film::LAST_YEAR);
    m_year->setValue(film.value("year").toInt(QDate::currentDate().year()));
    m_genre = new QLineEdit(film.value("genre").toString(), this);
    m_rating = new QDoubleSpinBox(this);
    m_rating->setRange(0, Film::MAX_RATING);
    m_rating->setSingleStep(0.1);
    m_rating->setValue(film.value("rating").toDouble());
    m_status = new QComboBox(this);
    m_status->addItems({"В планах", "Просмотрено"});
    m_status->setCurrentText(film.value("status").toString());
    m_notes = new QTextEdit(this);
    m_notes->setPlainText(film.value("description").toString());
    m_notes->setFixedHeight(100);
    m_poster = new QPushButton(film.value("poster").toString().isEmpty() ?
                                "Выбрать изображение" : "Заменить постер", this);
    form->addRow(m_online);
    form->addRow("Название", m_title);
    form->addRow("Год", m_year);
    form->addRow("Жанр", m_genre);
    form->addRow("Оценка из 10", m_rating);
    form->addRow("Статус", m_status);
    form->addRow("Описание", m_notes);
    form->addRow("Постер", m_poster);
    auto buttons = new QDialogButtonBox(this);
    auto saveButton = buttons->addButton("Сохранить", QDialogButtonBox::AcceptRole);
    saveButton->setObjectName("primary");
    saveButton->setStyleSheet("background: #ba2866; color: white;");
    saveButton->setShortcut(QKeySequence::Save);
    saveButton->setDefault(true);
    buttons->addButton("Отмена", QDialogButtonBox::RejectRole);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &Editor::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &Editor::reject);
    connect(m_poster, &QPushButton::clicked, this, &Editor::choosePoster);
    connect(m_online, &QPushButton::clicked, this, [this] {
        m_online->setEnabled(false);
        m_api.fetch();
    });
    connect(&m_api, &Ghibli::received, this, &Editor::chooseFilm);
    m_title->setFocus();
}

// Сохраняем картинку внутри JSON, чтобы перенос не зависел от пути на диске.
void Editor::choosePoster()
{
    auto path = QFileDialog::getOpenFileName(this, "Постер", {}, "Images (*.jpg *.jpeg *.png)");
    if (path.isEmpty())
        return;
    QImage image(path);
    QBuffer buffer;
    buffer.open(QIODevice::WriteOnly);
    constexpr int WIDTH = 600, HEIGHT = 900;
    if (image.isNull() || !image.scaled(WIDTH, HEIGHT, Qt::KeepAspectRatio,
                                        Qt::SmoothTransformation).save(&buffer, "JPG")) {
        QMessageBox::warning(this, "Постер", "Не удалось прочитать изображение");
        return;
    }
    m_film["poster"] = QString::fromLatin1(buffer.data().toBase64());
    m_poster->setText(QFileInfo(path).fileName());
}

// Пользователь выбирает фильм, личная оценка остаётся прежней.
void Editor::chooseFilm(QJsonArray films, QString error)
{
    m_online->setEnabled(true);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, "Каталог", error);
        return;
    }
    QStringList names;
    for (auto entry : films)
        names << entry.toObject().value("title").toString();
    QString name = QInputDialog::getItem(this, "Studio Ghibli", "Выберите фильм", names, 0, false);
    if (name.isEmpty())
        return;
    auto row = films.at(names.indexOf(name)).toObject();
    m_title->setText(name);
    m_genre->setText("Анимация");
    m_year->setValue(row.value("release_date").toString().toInt());
    m_notes->setPlainText(row.value("description").toString());
}

void Editor::save()
{
    Film film{m_title->text().trimmed(), m_year->value(), m_genre->text().trimmed(), m_rating->value()};
    QString error = Catalog::validationError(film);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, "Проверьте поля", error);
        return;
    }
    m_film["title"] = film.title;
    m_film["year"] = film.year;
    m_film["genre"] = film.genre;
    m_film["rating"] = film.rating;
    m_film["status"] = m_status->currentText();
    m_film["description"] = m_notes->toPlainText();
    accept();
}
