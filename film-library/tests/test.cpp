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
        QCOMPARE(m_rows.size(), 8);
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
        QCOMPARE(QJsonDocument::fromJson(snapshot(m_db, error)).array().size(), 7);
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
        QCOMPARE(w.m_filter.rowCount(), 8);
        w.refresh("demo-0");
        QCOMPARE(w.current().value("id").toString(), "demo-0");
        w.m_table->setFocus();
        shot(w, "library");
        Editor editor(w.current(), &w);
        editor.show();
        shot(editor, "editor");
        editor.close();
        w.m_search->setText("АМЕЛИ");
        QCOMPARE(w.m_filter.rowCount(), 1);
        w.m_search->clear();
        w.m_genre->setCurrentText("Анимация");
        w.m_status->setCurrentIndex(1);
        QCOMPARE(w.m_filter.rowCount(), 1);
        shot(w, "filter");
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
        for (int i = 0; i < 50; ++i)
            w.m_table->selectRow(i % 8);
        QTimer::singleShot(100, &w, [&] {
            auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (box)
                box->done(QMessageBox::No);
        });
        w.erase();
        QCOMPARE(w.m_filter.rowCount(), 8);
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

    void api()
    {
        if (!qEnvironmentVariableIsSet("FILM_ONLINE"))
            QSKIP("Set FILM_ONLINE to check HTTPS");
        Ghibli api;
        QSignalSpy spy(&api, &Ghibli::received);
        api.fetch();
        QVERIFY(spy.wait(20000));
        QCOMPARE(spy.first().last().toString(), QString());
        QVERIFY(!spy.first().first().toJsonArray().isEmpty());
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
