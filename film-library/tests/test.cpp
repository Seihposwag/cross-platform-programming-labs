#include "windows/systeminfo.h"
#include "windows/keydialog.h"
#include <QtTest>
#include "windows/mainwindow.h"
#include "windows/editor.h"

using namespace Library;

// Каждый прогон работает в собственном каталоге и не меняет фильмы пользователя.
class FilmTest : public QObject
{
    Q_OBJECT
    QTemporaryDir m_temp;
    QSqlDatabase m_db;
    QJsonArray m_rows;

    void shot(QWidget &window, QString name)
    {
        if (!qEnvironmentVariableIsSet("FILM_SHOTS"))
            return;
        QTest::qWait(150);
        QVERIFY(window.grab().save(name + ".png"));
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qApp->setStyle("Fusion");
        qApp->setApplicationName("FilmTest-" + QUuid::createUuid().toString(QUuid::Id128));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_temp.path());
        m_db = QSqlDatabase::addDatabase("QSQLITE");
        QCOMPARE(Library::open(m_db), QString());
        QFile file("films.json");
        QVERIFY(file.open(QFile::ReadOnly));
        m_rows = QJsonDocument::fromJson(file.readAll()).array();
        QVERIFY(m_rows.size() >= 5);
    }

    void journal()
    {
        auto previous = qInstallMessageHandler(nullptr);
        Library::installLogger();
        qInfo() << "Проверка UTF-8";
        qWarning() << "Неверная оценка";
        qInstallMessageHandler(previous);
        QFile file(folder() + "/log.txt");
        QVERIFY(file.open(QFile::ReadOnly));
        QString log = QString::fromUtf8(file.readAll());
        QVERIFY(log.contains("[INFO] Проверка UTF-8"));
        QVERIFY(log.contains("[WARNING] Неверная оценка"));
        QVERIFY(log.contains("test.cpp:"));
    }

    void database()
    {
        QCOMPARE(write(m_db, m_rows), QString());
        QString error;
        auto before = snapshot(m_db, error);
        QVERIFY(error.isEmpty());
        auto row = m_rows.first().toObject();
        row["title"] = "Изменено";
        QVERIFY(!write(m_db, {row, QJsonObject{}}).isEmpty());
        QCOMPARE(snapshot(m_db, error), before);
        QCOMPARE(write(m_db, {row}), QString());
        QVERIFY(snapshot(m_db, error) != before);
        QCOMPARE(Library::remove(m_db, "demo-0"), QString());
        QCOMPARE(QJsonDocument::fromJson(snapshot(m_db, error)).array().size(), m_rows.size() - 1);
        QCOMPARE(write(m_db, QJsonDocument::fromJson(before).array()), QString());
        m_db.close();
        QVERIFY(m_db.open());
        QCOMPARE(snapshot(m_db, error), before);
        for (auto key : {"title", "genre", "year", "rating", "poster"}) {
            row = m_rows.first().toObject();
            row[key] = QString(" ");
            if (QString(key) == "rating")
                row[key] = 11;
            QVERIFY(!write(m_db, {row}).isEmpty());
        }
    }

    void interface()
    {
        MainWindow w;
        w.show();
        QTest::qWait(200);
        QCOMPARE(w.m_filter.rowCount(), m_rows.size());
        QVERIFY(!w.m_table->mask().isEmpty());
        w.m_genre->showPopup();
        QTest::qWait(60);
        QVERIFY(!w.m_genre->view()->window()->mask().isEmpty());
        w.m_genre->hidePopup();
        auto menu = w.menuBar()->actions().at(1)->menu();
        menu->popup(w.mapToGlobal(QPoint(50, 40)));
        QTest::qWait(60);
        QVERIFY(!menu->mask().isEmpty());
        for (auto action : menu->actions())
            QVERIFY(action->icon().isNull() || !action->isIconVisibleInMenu());
        shot(*menu, "menu");
        menu->hide();
        SystemInfo info(&w);
        info.show();
        shot(info, "system");
        info.close();
        w.refresh("demo-0");
        QCOMPARE(w.current().value("id").toString(), "demo-0");
        w.m_table->setFocus();
        shot(w, "library");
        Editor editor(w.current(), &w);
        editor.show();
        shot(editor, "editor");
        auto title = editor.findChild<QLineEdit *>(QString(), Qt::FindDirectChildrenOnly);
        QVERIFY(title);
        title->setText("   ");
        QVERIFY(!title->hasAcceptableInput());
        title->setText("Ёлки 2");
        QVERIFY(title->hasAcceptableInput());
        editor.close();
        w.m_search->setText("АМЕЛИ");
        QCOMPARE(w.m_filter.rowCount(), 1);
        w.m_search->clear();
        w.m_genre->setCurrentText("Анимация");
        w.m_status->setCurrentIndex(1);
        QCOMPARE(w.m_filter.rowCount(), 1);
        shot(w, "filter");
        w.m_search->setText("Унес");
        QCOMPARE(w.m_filter.rowCount(), 1);
        w.m_search->setText("абвгд");
        QVERIFY(w.current().isEmpty());
        QVERIFY(!w.m_remove->isEnabled());
        w.m_search->clear();
        w.m_genre->setCurrentIndex(0);
        w.m_status->setCurrentIndex(0);
        w.m_table->sortByColumn(Rating, Qt::DescendingOrder);
        w.m_table->selectRow(0);
        QCOMPARE(w.current().value("rating").toDouble(), 9.5);
        w.theme(true);
        w.resize(1080, 715);
        shot(w, "dark");
        w.refresh("demo-9");
        w.resize(980, 560);
        QTest::qWait(100);
        QVERIFY(w.m_cover->geometry().bottom() < w.m_title->geometry().top());
        QVERIFY(w.m_title->geometry().bottom() < w.m_meta->geometry().top());
        QVERIFY(w.m_table->horizontalHeader()->defaultAlignment().testFlag(Qt::AlignLeft));
        QVERIFY(!QPixmap(":/icons/up.svg").isNull());
        QVERIFY(!QPixmap(":/icons/down.svg").isNull());
        for (int i = 0; i < 50; ++i)
            w.m_table->selectRow(i % m_rows.size());
        QTimer::singleShot(100, &w, [&] {
            auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (box)
                box->done(QMessageBox::No);
        });
        w.erase();
        QCOMPARE(w.m_filter.rowCount(), m_rows.size());
        w.close();
    }

    // Проходим форму так же, как при добавлении и правке с клавиатуры.
    void actions()
    {
        MainWindow w;
        w.show();
        auto fill = [] {
            auto dialog = QApplication::activeModalWidget();
            auto fields = dialog->findChildren<QLineEdit *>(QString(), Qt::FindDirectChildrenOnly);
            fields.at(0)->setText("Новый фильм");
            fields.at(1)->setText("Комедия");
            dialog->findChild<QPushButton *>("primary")->click();
        };
        QTimer::singleShot(100, &w, fill);
        w.edit(true);
        QCOMPARE(w.m_filter.rowCount(), m_rows.size() + 1);
        QCOMPARE(w.current().value("title").toString(), "Новый фильм");
        QTimer::singleShot(100, &w, [] {
            auto dialog = QApplication::activeModalWidget();
            dialog->findChild<QSpinBox *>()->setValue(2007);
            dialog->findChild<QPushButton *>("primary")->click();
        });
        w.edit(false);
        QCOMPARE(w.current().value("year").toInt(), 2007);
        QTimer::singleShot(100, &w, [] {
            auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (box)
                box->button(QMessageBox::Yes)->click();
        });
        w.erase();
        QCOMPARE(w.m_filter.rowCount(), m_rows.size());
        w.close();
    }

    void background()
    {
        Transfer task;
        QString path = m_temp.filePath("backup.json");
        task.begin(path, true);
        QVERIFY(task.wait(30000));
        QVERIFY(task.error().isEmpty());
        QVERIFY(m_db.transaction());
        QSqlQuery clear(m_db);
        QVERIFY(clear.exec("DELETE FROM films"));
        QVERIFY(m_db.commit());
        QSignalSpy progress(&task, &Transfer::progress);
        task.begin(path, false);
        QVERIFY(task.wait(30000));
        QVERIFY(task.error().isEmpty());
        QCOMPARE(progress.last().first().toInt(), 100);
        QString error;
        QFile file(path);
        QVERIFY(file.open(QFile::ReadOnly));
        QCOMPARE(snapshot(m_db, error), file.readAll());
    }

    void tcp()
    {
        Exchange a(this), b(this);
        QSignalSpy spy(&b, &Exchange::incoming);
        a.send(b.serverPort(), m_rows.first().toObject());
        QVERIFY(spy.wait(5000));
        QCOMPARE(spy.first().first().toJsonObject(), m_rows.first().toObject());
    }

    void keyStorage()
    {
        QVERIFY(qApp->applicationName().startsWith("FilmTest-"));
        QVERIFY(KeyDialog::store("test-only"));
        QCOMPARE(KeyDialog::read(), "test-only");
        QVERIFY(KeyDialog::store("other-test"));
        QCOMPARE(KeyDialog::read(), "other-test");
        QVERIFY(KeyDialog::store({}));
        QVERIFY(KeyDialog::read().isEmpty());
    }

    void api()
    {
        const auto rows = Kinopoisk::parse(R"({"films":[{"nameRu":"Дюна","year":"2021","genres":[{"genre":"фантастика"}],"posterUrl":"poster.jpg"},{"nameEn":"Unknown"}]})");
        QCOMPARE(rows.size(), 1);
        auto film = rows.first().toObject();
        QCOMPARE(film.value("year").toInt(), 2021);
        QCOMPARE(film.value("genre").toString(), "Фантастика");
        QCOMPARE(film.value("nameRu").toString(), "Дюна");
        QVERIFY(!film.value("posterUrl").toString().isEmpty());
        QVERIFY(Kinopoisk::parse("invalid").isEmpty());
    }

    // Проверяем, что при импорте работает цикл событий главного потока.
    void largeFile()
    {
        QJsonArray rows;
        auto row = m_rows.first().toObject();
        row.remove("poster");
        for (int i = 0; i < 10000; ++i) {
            row["id"] = QString::number(i);
            rows.append(row);
        }
        QFile file(m_temp.filePath("large.json"));
        QVERIFY(file.open(QFile::WriteOnly));
        file.write(QJsonDocument(rows).toJson());
        file.close();
        Transfer task;
        QSignalSpy progress(&task, &Transfer::progress);
        int ticks = 0;
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&ticks] { ++ticks; });
        timer.start(1);
        task.begin(file.fileName(), false);
        QTRY_VERIFY_WITH_TIMEOUT(!task.isRunning(), 30000);
        QVERIFY(task.error().isEmpty());
        QVERIFY(ticks > 0);
        QVERIFY(progress.count() >= 100);
        QSqlQuery query("SELECT COUNT(*) FROM films", m_db);
        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 10000 + m_rows.size());
    }

    void cleanupTestCase()
    {
        m_db.close();
        if (QFileInfo(folder()).fileName() == qApp->applicationName())
            QDir(folder()).removeRecursively();
    }
};

QTEST_MAIN(FilmTest)
#include "test.moc"
