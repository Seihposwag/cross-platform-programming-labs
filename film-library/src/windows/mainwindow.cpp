#include "mainwindow.h"
#include "editor.h"

using namespace Library;

MainWindow::MainWindow() : m_exchange(this)
{
    setWindowTitle("Медиатека фильмов");
    setWindowIcon(QIcon(":/icons/heart.svg"));
    resize(1160, 770);
    restoreGeometry(QSettings().value("geometry").toByteArray());
    Q_ASSERT_X(m_model.database().isOpen(), "MainWindow", "SQLite connection required");
    m_model.setTable("films");
    QStringList headers{"ID", "Название", "Год", "Жанр", "Оценка", "Статус"};
    for (int i = 0; i < headers.size(); ++i)
        m_model.setHeaderData(i, Qt::Horizontal, headers[i]);
    m_filter.setSourceModel(&m_model);
    buildView();
    buildMenu();
#ifdef Q_OS_WIN
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_tray = new QSystemTrayIcon(windowIcon(), this);
        m_tray->setToolTip("HalaKittyFilms");
        connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger) {
                showNormal();
                raise();
                activateWindow();
            }
        });
        m_tray->show();
    }
#endif
    statusBar()->addPermanentWidget(new QLabel(
        QString("SQLite   •   TCP %1").arg(m_exchange.serverPort()), this));
    connect(&m_exchange, &Exchange::message, this, &MainWindow::notify);
    connect(&m_exchange, &Exchange::incoming, this, [this](QJsonObject film) {
        if (!m_busy && QMessageBox::question(this, "Получен фильм",
            "Добавить или обновить «" + film.value("title").toString().toHtmlEscaped() + "»?") == QMessageBox::Yes
            && !failed(write(m_model.database(), {film}))) {
            refresh();
            notify("Фильм получен по TCP");
        }
    });
    connect(&m_transfer, &Transfer::progress, m_progress, &QProgressBar::setValue);
    connect(&m_transfer, &QThread::finished, this, [this] {
        m_busy = false;
        menuBar()->setEnabled(true);
        findChild<QToolBar *>()->setEnabled(true);
        m_progress->hide();
        if (!failed(m_transfer.error())) {
            refresh();
            notify("Готово. Каталог сохранён");
#ifdef Q_OS_WIN
            if (m_tray && QSystemTrayIcon::supportsMessages())
                m_tray->showMessage("HalaKittyFilms", "Обработка файла завершена");
#endif
        }
    });
    refresh();
    Library::log("Запуск");
}

// Загружаем все строки, чтобы фильтр видел записи за первой страницей.
void MainWindow::refresh(QString id)
{
    if (!m_model.select()) {
        failed(m_model.lastError().text());
        return;
    }
    while (m_model.canFetchMore())
        m_model.fetchMore();
    QMap<QString, int> counts;
    for (int row = 0; row < m_model.rowCount(); ++row)
        ++counts[m_model.index(row, Genre).data().toString()];
    m_chart->setCounts(counts);
    QString genre = m_genre->currentText();
    QSignalBlocker block(m_genre);
    m_genre->clear();
    m_genre->addItem("Все жанры");
    m_genre->addItems(counts.keys());
    m_genre->setCurrentText(genre);
    filter();
    if (!id.isEmpty()) {
        for (int i = 0; i < m_filter.rowCount(); ++i)
            if (m_filter.index(i, Id).data().toString() == id)
                m_table->selectRow(i);
    }
}

void MainWindow::filter()
{
    m_filter.search(m_search->text(), m_genre->currentIndex() > 0 ? m_genre->currentText() : "",
                    m_status->currentIndex() > 0 ? m_status->currentText() : "");
    m_count->setText(QString("На экране %1 из %2").arg(m_filter.rowCount()).arg(m_model.rowCount()));
    if (m_filter.rowCount())
        m_table->selectRow(0);
    details();
}

// Номер строки после сортировки может отличаться от номера строки модели.
QJsonObject MainWindow::current() const
{
    auto index = m_filter.mapToSource(m_table->currentIndex());
    return index.isValid() ? Library::object(m_model.record(index.row())) : QJsonObject{};
}

void MainWindow::details()
{
    auto film = current();
    for (auto action : {m_edit, m_remove, m_share})
        action->setEnabled(!film.isEmpty());
    QPixmap cover;
    if (!cover.loadFromData(QByteArray::fromBase64(film.value("poster").toString().toLatin1())))
        cover.load(":/images/cover.svg");
    m_cover->setPixmap(cover.scaled(260, m_cover->height(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    QString title = film.value("title").toString("Нет фильмов");
    m_title->setText(m_title->fontMetrics().elidedText(title, Qt::ElideRight, 270));
    m_title->setToolTip(title);
    m_meta->setText(film.isEmpty() ? "" : QString("%1  •  %2/10  •  %3")
        .arg(film.value("year").toInt()).arg(film.value("rating").toDouble())
        .arg(film.value("status").toString()));
    m_notes->setToolTip(film.value("description").toString().toHtmlEscaped());
    m_notes->setText(film.isEmpty() ? "Добавьте фильм или измените фильтры." :
                     film.value("description").toString());
    statusBar()->showMessage(m_model.rowCount() ? "Изменения сохраняются автоматически" :
                             "Начните с кнопки «Добавить фильм»");
}

void MainWindow::edit(bool adding)
{
    if (m_busy || (!adding && current().isEmpty()))
        return;
    Editor dialog(adding ? QJsonObject{} : current(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    auto film = dialog.resultFilm();
    if (adding)
        film["id"] = QUuid::createUuid().toString();
    if (!failed(write(m_model.database(), {film}))) {
        m_search->clear();
        m_genre->setCurrentIndex(0);
        m_status->setCurrentIndex(0);
        refresh(film.value("id").toString());
        notify(adding ? "Фильм добавлен" : "Изменения сохранены");
    }
}

void MainWindow::erase()
{
    auto film = current();
    if (m_busy || film.isEmpty())
        return;
    if (QMessageBox::question(this, "Удаление", "Удалить фильм «" +
            film.value("title").toString().toHtmlEscaped() + "»?", QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) == QMessageBox::Yes &&
        !failed(Library::remove(m_model.database(), film.value("id").toString()))) {
        refresh();
        notify("Фильм удалён");
    }
}

void MainWindow::share()
{
    bool ok;
    int port = QInputDialog::getInt(this, "Передача фильма", "Порт TCP второго окна", 1024, 1, 65535, 1, &ok);
    if (ok && !current().isEmpty())
        m_exchange.send(port, current());
}

void MainWindow::transfer(bool exporting, QString path)
{
    if (m_busy)
        return;
    if (path.isEmpty())
        path = exporting ? QFileDialog::getSaveFileName(this, "Сохранить копию", "films.json", "JSON (*.json)")
                         : QFileDialog::getOpenFileName(this, "Импорт", {}, "JSON (*.json)");
    if (path.isEmpty())
        return;
    if (exporting && QFileInfo(path).absoluteFilePath() == m_model.database().databaseName()) {
        failed("Нельзя заменять рабочую базу файлом JSON");
        return;
    }
    m_busy = true;
    menuBar()->setEnabled(false);
    findChild<QToolBar *>()->setEnabled(false);
    Library::log(exporting ? "Экспорт JSON" : "Импорт JSON");
    m_progress->setRange(0, exporting ? 0 : 100);
    m_progress->setValue(0);
    m_progress->show();
    m_transfer.begin(path, exporting);
}

void MainWindow::notify(QString text)
{
    Library::log(text);
    m_animation->stop();
    m_toast->setText(text);
    m_toast->adjustSize();
    m_toast->move((width() - m_toast->width()) / 2, height() - 92);
    m_toast->show();
    m_toast->raise();
    m_animation->start();
}

bool MainWindow::failed(QString error)
{
    if (error.isEmpty())
        return false;
    qWarning().noquote() << error;
    QMessageBox::warning(this, "Медиатека", error);
    return true;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_busy) {
        event->ignore();
        notify("Дождитесь завершения операции");
        return;
    }
    QSettings().setValue("geometry", saveGeometry());
    Library::log("Закрытие");
    event->accept();
}
