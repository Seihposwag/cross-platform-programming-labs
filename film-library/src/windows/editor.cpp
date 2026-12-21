#include "keydialog.h"
#include "widgets/choice.h"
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
    m_online = new QPushButton("Найти на Кинопоиске", this);
    m_title = new QLineEdit(film.value("title").toString(), this);
    m_year = new QSpinBox(this);
    m_year->setRange(Film::FIRST_YEAR, Film::LAST_YEAR);
    m_year->setValue(film.value("year").toInt(QDate::currentDate().year()));
    m_genre = new QLineEdit(film.value("genre").toString(), this);
    m_rating = new QDoubleSpinBox(this);
    m_rating->setRange(0, Film::MAX_RATING);
    m_rating->setLocale(QLocale(QLocale::Russian));
    m_rating->setSingleStep(0.1);
    m_rating->setValue(film.value("rating").toDouble());
    const QRegularExpression textRule(R"([^\p{Cc}]*\S[^\p{Cc}]*)");
    for (auto field : {m_title, m_genre})
        field->setValidator(new QRegularExpressionValidator(textRule, field));
    m_status = new QComboBox(this);
    styleChoice(m_status);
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

    saveButton->setShortcut(QKeySequence::Save);
    saveButton->setDefault(true);
    buttons->addButton("Отмена", QDialogButtonBox::RejectRole);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &Editor::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &Editor::reject);
    connect(m_poster, &QPushButton::clicked, this, &Editor::choosePoster);
    connect(m_online, &QPushButton::clicked, this, [this] {
        m_query = QInputDialog::getText(this, "Кинопоиск", "Название фильма", QLineEdit::Normal, m_title->text()).trimmed();
        if (m_query.isEmpty())
            return;
        if (KeyDialog::read().isEmpty() && !KeyDialog::edit(this))
            return;
        search(1);
    });
    connect(&m_api, &Kinopoisk::results, this, &Editor::chooseFilm);
    connect(&m_api, &Kinopoisk::image, this, [this, buttons](QByteArray data) {
        buttons->setEnabled(true);
        m_online->setEnabled(true);
        m_poster->setEnabled(true);
        QImage image = QImage::fromData(data);
        if (image.isNull()) {
            m_poster->setText("Выбрать изображение");
            QMessageBox::information(this, "Постер", "Постер недоступен. Выберите файл вручную.");
        } else {
            attachPoster(image, "Постер загружен · Заменить");
        }
    });
    m_title->setFocus();
}

// Сохраняем картинку внутри JSON, чтобы перенос не зависел от пути на диске.
void Editor::choosePoster()
{
    auto path = QFileDialog::getOpenFileName(this, "Постер", {}, "Images (*.jpg *.jpeg *.png)");
    if (path.isEmpty())
        return;
    attachPoster(QImage(path), QFileInfo(path).fileName());
}

void Editor::attachPoster(QImage image, QString label)
{
    QBuffer buffer;
    buffer.open(QIODevice::WriteOnly);
    constexpr int WIDTH = 600, HEIGHT = 900;
    if (image.isNull() || !image.scaled(WIDTH, HEIGHT, Qt::KeepAspectRatio,
                                        Qt::SmoothTransformation).save(&buffer, "JPG")) {
        QMessageBox::warning(this, "Постер", "Не удалось прочитать изображение");
        return;
    }
    m_film["poster"] = QString::fromLatin1(buffer.data().toBase64());
    m_poster->setText(label);
}

void Editor::search(int page)
{
    m_page = page;
    m_online->setEnabled(false);
    m_online->setText("Ищем фильмы…");
    m_api.search(m_query, KeyDialog::read().toUtf8(), page);
}

// Выбираем по индексу, чтобы различать одноимённые фильмы.
void Editor::chooseFilm(QJsonArray films, int pages, QString error)
{
    m_online->setEnabled(true);
    m_online->setText("Найти на Кинопоиске");
    if (!error.isEmpty()) {
        if (error.startsWith("Ключ отклонён")) {
            if (QMessageBox::question(this, "Кинопоиск", error + " Заменить ключ?") == QMessageBox::Yes && KeyDialog::edit(this))
                search(m_page);
            return;
        }
        QMessageBox::warning(this, "Кинопоиск", error);
        return;
    }
    QStringList names;
    for (auto item : films) {
        auto film = item.toObject();
        int year = film.value("year").toInt();
        names << QString("%1   ·   %2   %3").arg(film.value("nameRu").toString(),
            year ? QString::number(year) : "Год неизвестен", film.value("genre").toString());
    }
    if (m_page < pages)
        names << "Следующая страница";
    if (m_page > 1)
        names << "Предыдущая страница";
    if (names.isEmpty()) {
        QMessageBox::information(this, "Кинопоиск", "Нет совпадений с русским названием");
        return;
    }
    QInputDialog dialog(this);
    dialog.setWindowTitle("Кинопоиск");
    dialog.setLabelText(QString("Выберите фильм · Страница %1 из %2").arg(m_page).arg(pages));
    dialog.setComboBoxItems(names);
    dialog.setOption(QInputDialog::UseListViewForComboBoxItems);
    dialog.setOkButtonText("Выбрать");
    dialog.setCancelButtonText("Отмена");
    dialog.resize(510, 420);
    if (dialog.exec() != QDialog::Accepted)
        return;
    auto list = dialog.findChild<QListView *>();
    int index = list ? list->currentIndex().row() : -1;
    if (index < 0 || names.value(index) != dialog.textValue())
        index = names.indexOf(dialog.textValue());
    if (index < 0)
        return;
    if (index >= films.size()) {
        search(m_page + (dialog.textValue() == "Следующая страница" ? 1 : -1));
        return;
    }
    auto film = films.at(index).toObject();
    m_title->setText(film.value("nameRu").toString());
    m_genre->setText(film.value("genre").toString());
    int year = film.value("year").toInt();
    if (year >= Film::FIRST_YEAR && year <= Film::LAST_YEAR)
        m_year->setValue(year);
    else
        QMessageBox::information(this, "Год выпуска", "Укажите год вручную.");
    m_notes->setPlainText(film.value("description").toString());
    m_film.remove("poster");
    m_poster->setText("Загружаем постер…");
    m_poster->setEnabled(false);
    m_online->setEnabled(false);
    findChild<QDialogButtonBox *>()->setEnabled(false);
    m_api.poster(QUrl(film.value("posterUrl").toString()));
}

void Editor::save()
{
    Film film{m_title->text().trimmed(), m_year->value(), m_genre->text().trimmed(), m_rating->value()};
    Q_ASSERT(m_title && m_genre && m_year && m_rating);
    QString error = Catalog::validationError(film);
    if (error.isEmpty() && (!m_title->hasAcceptableInput() || !m_genre->hasAcceptableInput()))
        error = "Проверьте название и жанр";
    if (!m_year->hasAcceptableInput() || !m_rating->hasAcceptableInput())
        error = "Проверьте год и оценку";
    if (!error.isEmpty()) {
        qWarning().noquote() << error;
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
