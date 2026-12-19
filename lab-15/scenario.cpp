#include "mainwindow.h"
#include "logger.h"
#include <QTest>

// Включается только при CONFIG+=scenario. Работает с временным каталогом.
int scenario(MainWindow &w)
{
    auto check = [](bool ok, const char *step) {
        if (!ok)
            qFatal("Failed: %s", step);
    };
    auto shot = [&](QString name) {
        QTest::qWait(70);
        check(w.grab().save(name + ".png"), "screenshot");
    };
    auto fill = [&](QString name, QString amount, QString code) {
        QStringList data{name, "demo@example.org", "+79000000000", "21", amount, code};
        for (int i = 0; i < data.size(); ++i)
            w.fields[i]->setText(data[i]);
    };

    w.showSummary();
    check(w.status->text().contains("Нет записей"), "empty");
    shot("empty");
    QTest::keyClicks(w.fields[3], "x");
    check(w.fields[3]->text().isEmpty(), "age");
    fill("Анна", "1250", "");
    QTest::keyClicks(w.fields[4], ",");
    check(w.fields[4]->text() == "1250", "comma");
    shot("comma");
    QTest::keyClicks(w.fields[4], ".50");
    QTest::keyClicks(w.fields[5], "ab-12");
    check(w.fields[5]->text() == "AB-12" && !w.fields[5]->hasAcceptableInput(), "partial");
    w.addRecord();
    check(w.records.isEmpty(), "incomplete code");
    shot("partial");
    QTest::keyClicks(w.fields[5], "34");
    check(w.fields[5]->text() == "AB-1234", "uppercase");
    w.fields[1]->setText("wrong");
    w.addRecord();
    check(w.records.isEmpty(), "email");
    shot("invalid");
    w.fields[1]->setText("anna@example.org");
    w.addRecord();
    fill("Иван", "749.50", "CD-5678");
    shot("form");
    w.addRecord();
    check(w.records.size() == 2, "add");
    w.showSummary();
    check(w.summary->text().contains("2000.00") && w.summary->text().contains("1000.00")
          && w.summary->text().contains("749.50") && w.summary->text().contains("1250.50"), "summary");
    shot("summary");
    w.saveToFile();
    shot("saved");
    auto remove = [&](QMessageBox::StandardButton answer) {
        w.table->selectRow(1);
        QTimer::singleShot(60, &w, [answer] {
            auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (box)
                box->button(answer)->click();
        });
        w.removeRecord();
    };
    remove(QMessageBox::No);
    check(w.records.size() == 2, "cancel");
    remove(QMessageBox::Yes);
    check(w.records.size() == 1, "remove");
    shot("deleted");
    w.openFromFile();
    check(w.records.size() == 2, "restore");

    QFile file(w.path);
    check(file.open(QFile::ReadOnly), "read");
    auto root = QJsonDocument::fromJson(file.readAll()).object();
    file.close();
    auto rows = root["records"].toArray();
    auto bad = rows.at(1).toObject();
    bad.remove("email");
    rows[1] = bad;
    root["records"] = rows;
    check(file.open(QFile::WriteOnly), "write");
    file.write(QJsonDocument(root).toJson());
    file.close();
    w.openFromFile();
    check(w.records.size() == 1 && w.status->text().endsWith("1"), "damaged row");
    shot("damaged");

    // Каталог вместо имени файла вызывает ошибку записи без изменения прав.
    w.path = QFileInfo(w.path).absolutePath();
    w.saveToFile();
    check(w.status->text().startsWith("Ошибка сохранения"), "save error");
    QTimer::singleShot(120, &w, [] {
        auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (dialog) {
            dialog->grab().save("log.png");
            dialog->accept();
        }
    });
    w.showLog();
    QFile log(Logger::filePath());
    check(log.open(QFile::ReadOnly), "log");
    QString text = QString::fromUtf8(log.readAll());
    for (QString part : {"ОТЛАДКА", "СВЕДЕНИЕ", "ПРЕДУПРЕЖДЕНИЕ", "ОТКАЗ",
                         "mainwindow.cpp:", "Удаление отменено", "повреждённых записей 1"})
        check(text.contains(part), "log entry");
    log.close();
    QFile padding(Logger::filePath());
    check(padding.open(QFile::Append), "open rotation");
    check(padding.resize(1024 * 1024), "fill log");
    padding.close();
    qInfo() << "Проверка ротации";
    check(QFile::exists(Logger::filePath() + ".1"), "archive");
    check(QFileInfo(Logger::filePath()).size() < 1024, "new log");
    w.close();
    return 0;
}
