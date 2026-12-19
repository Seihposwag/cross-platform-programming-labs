#include "mainwindow.h"
#include "codevalidator.h"
#include "statistics.h"
#include "logger.h"

MainWindow::MainWindow(const QString &directory)
{
    path = QDir(directory).filePath("records.json");
    setWindowTitle("ValidationDemo · Регистрация");
    resize(940, 640);
    setStyleSheet(R"(
        QWidget {font-size:14px; color:#203653; background:#f4f7fb}
        QLineEdit, QTableWidget, QPlainTextEdit {background:white; border:1px solid #d6dfec; border-radius:6px; padding:6px}
        QLineEdit:focus {border:1px solid #2773bc}
        QPushButton {padding:9px 13px; background:#e2ebf6; border-radius:6px}
        QPushButton:hover {background:#ccdff5}
        QPushButton#add {background:#235da4; color:white}
        QPushButton#add:hover {background:#19477f}
        QHeaderView::section {background:#e2ebf6; border:none; padding:9px; font-weight:bold}
        QTableWidget {selection-background-color:#dbeaff; selection-color:#203653}
        QLabel#heading {font-size:23px; font-weight:bold}
        QLabel#summary {background:#e2f2ef; color:#155f56; padding:10px; border-radius:6px}
    )");
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 18, 22, 18);
    layout->setSpacing(12);
    auto heading = new QLabel("Регистрация участников", this);
    heading->setObjectName("heading");
    layout->addWidget(heading);

    auto form = new QFormLayout;
    QStringList examples{"Анна Петрова", "anna@example.org", "+79001234567",
                         "От 1 до 120", "От 0 до 1000000.00", "AB-1234"};
    for (int i = 0; i < labels.size(); ++i) {
        auto field = new QLineEdit(this);
        field->setPlaceholderText(examples[i]);
        fields.append(field);
        form->addRow(labels[i], field);
        connect(field, &QLineEdit::inputRejected, this, [this, i] {
            report("Отклонён ввод в поле «" + labels[i] + "»");
        });
    }
    layout->addLayout(form);

    QStringList patterns{
        R"([А-Яа-яЁёA-Za-z][А-Яа-яЁёA-Za-z -]{1,49})",
        R"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})",
        R"(\+[0-9]{10,15})"
    };
    for (int i = 0; i < patterns.size(); ++i)
        fields[i]->setValidator(new QRegularExpressionValidator(QRegularExpression(patterns[i]), this));
    auto age = new QIntValidator(1, 120, this);
    age->setLocale(QLocale::c());
    fields[3]->setValidator(age);
    auto amount = new QDoubleValidator(0, 1000000, 2, this);
    amount->setNotation(QDoubleValidator::StandardNotation);
    QLocale locale = QLocale::c();
    locale.setNumberOptions(QLocale::RejectGroupSeparator);
    amount->setLocale(locale);
    fields[4]->setValidator(amount);
    fields[5]->setValidator(new CodeValidator(this));

    auto actions = new QHBoxLayout;
    layout->addLayout(actions);
    auto button = [this, actions](QString text, void (MainWindow::*method)()) {
        auto b = new QPushButton(text, this);
        actions->addWidget(b);
        connect(b, &QPushButton::clicked, this, method);
        return b;
    };
    button("Добавить запись", &MainWindow::addRecord)->setObjectName("add");
    button("Удалить", &MainWindow::removeRecord);
    button("Сохранить", &MainWindow::saveToFile);
    button("Открыть", &MainWindow::openFromFile);
    button("Сводка", &MainWindow::showSummary);
    button("Журнал", &MainWindow::showLog);

    table = new QTableWidget(0, labels.size(), this);
    table->setHorizontalHeaderLabels(labels);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table->horizontalHeader()->setMinimumSectionSize(90);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    table->setColumnWidth(2, 158);
    table->setShowGrid(false);
    layout->addWidget(table, 1);
    summary = new QLabel(this);
    summary->setObjectName("summary");
    summary->hide();
    layout->addWidget(summary);
    status = new QLabel("Заполните все шесть полей", this);
    status->setWordWrap(true);
    layout->addWidget(status);
    qInfo() << "Открыта форма регистрации";
}

void MainWindow::report(const QString &text, bool critical)
{
    if (critical)
        qCritical().noquote() << text;
    else
        qWarning().noquote() << text;
    status->setText(text);
}

// Одинаковые правила действуют для формы и строк из файла.
int MainWindow::invalidField(const QStringList &values) const
{
    for (int i = 0; i < fields.size(); ++i) {
        QString text = values.at(i);
        int pos = text.size();
        if (fields[i]->validator()->validate(text, pos) != QValidator::Acceptable)
            return i;
    }
    return -1;
}

QJsonObject MainWindow::record(const QStringList &v) const
{
    return {{"name", v[0]}, {"email", v[1]}, {"phone", v[2]},
            {"age", v[3].toInt()}, {"amount", v[4].toDouble()}, {"code", v[5].toUpper()}};
}

void MainWindow::refresh()
{
    summary->hide();
    table->setRowCount(records.size());
    for (int i = 0; i < records.size(); ++i) {
        auto row = records.at(i).toObject();
        for (int j = 0; j < keys.size(); ++j) {
            auto value = row.value(keys[j]);
            QString text = j == 4 ? QString::number(value.toDouble(), 'f', 2) : value.toVariant().toString();
            table->setItem(i, j, new QTableWidgetItem(text));
        }
    }
}

void MainWindow::addRecord()
{
    QStringList values;
    for (auto field : fields)
        values << field->text().trimmed();
    int bad = invalidField(values);
    if (bad >= 0) {
        report("Проверьте поле «" + labels[bad] + "»");
        fields[bad]->setFocus();
        return;
    }
    records.append(record(values));
    qInfo().noquote() << "Добавлена запись" << values[0] << values[5];
    refresh();
    for (auto field : fields)
        field->clear();
    fields.first()->setFocus();
    status->setText("Запись добавлена. Всего записей " + QString::number(records.size()));
}

void MainWindow::removeRecord()
{
    int index = table->currentRow();
    if (index < 0 || !table->selectionModel()->isRowSelected(index)) {
        report("Выберите запись для удаления");
        return;
    }
    if (QMessageBox::question(this, "Удаление", "Удалить выбранную запись?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        qInfo() << "Удаление отменено";
        status->setText("Удаление отменено");
        return;
    }
    auto row = records.takeAt(index).toObject();
    qInfo().noquote() << "Удалена запись" << row["name"].toString() << row["code"].toString();
    refresh();
    status->setText("Запись удалена");
}

void MainWindow::saveToFile()
{
    QJsonObject root{{"formatVersion", 1}, {"records", records}};
    QByteArray data = QJsonDocument(root).toJson();
    QSaveFile file(path);
    if (!file.open(QFile::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        report("Ошибка сохранения. " + file.errorString(), true);
        return;
    }
    status->setText("Сохранено записей " + QString::number(records.size()));
    qInfo().noquote() << status->text() << path;
}

void MainWindow::openFromFile()
{
    QFile file(path);
    if (!file.open(QFile::ReadOnly)) {
        report("Ошибка открытия. " + file.errorString(), true);
        return;
    }
    QJsonParseError error;
    auto doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError) {
        report("Ошибка JSON. " + error.errorString(), true);
        return;
    }
    auto root = doc.object();
    if (root.value("formatVersion").toInt() != 1 || !root.value("records").isArray()) {
        report("Неизвестный формат файла");
        return;
    }

    QJsonArray valid;
    auto rows = root.value("records").toArray();
    for (auto item : rows) {
        auto row = item.toObject();
        QStringList values;
        for (auto key : keys)
            values << row.value(key).toString().trimmed();
        values[3] = QString::number(row.value("age").toInt(-1));
        double amount = row.value("amount").toDouble(-1);
        values[4] = QString::number(amount, 'f', 2);
        if (values[4].toDouble() == amount && invalidField(values) == -1)
            valid.append(record(values));
    }
    int skipped = rows.size() - valid.size();
    records = valid;
    refresh();
    status->setText(QString("Открыто записей %1. Пропущено %2").arg(valid.size()).arg(skipped));
    qInfo().noquote() << status->text() << path;
    if (skipped)
        qWarning() << "Пропущено повреждённых записей" << skipped;
}

void MainWindow::showSummary()
{
    QList<double> values;
    for (auto item : records)
        values << item.toObject().value("amount").toDouble();
    Summary s;
    QString error;
    if (!Statistics::summarize(values, &s, &error)) {
        report(error);
        return;
    }
    summary->setText(QString("Записей %1     Сумма %2     Среднее %3     Минимум %4     Максимум %5")
        .arg(s.count).arg(s.total, 0, 'f', 2).arg(s.average, 0, 'f', 2)
        .arg(s.minimum, 0, 'f', 2).arg(s.maximum, 0, 'f', 2));
    summary->show();
    status->setText("Сводка рассчитана");
    qInfo() << "Сводка по записям" << s.count;
}

void MainWindow::showLog()
{
    qInfo().noquote() << "Просмотр журнала" << Logger::filePath();
    QDialog dialog(this);
    dialog.setWindowTitle("Журнал приложения");
    dialog.resize(940, 470);
    auto layout = new QVBoxLayout(&dialog);
    QString logPath = Logger::filePath();
    logPath.replace(QDir::homePath(), "~");
    auto pathLabel = new QLabel(QDir::toNativeSeparators(logPath), &dialog);
    pathLabel->setToolTip(QDir::toNativeSeparators(Logger::filePath()));
    pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(pathLabel);
    auto view = new QPlainTextEdit(&dialog);
    view->setReadOnly(true);
    QFile file(Logger::filePath());
    if (file.open(QFile::ReadOnly))
        view->setPlainText(QString::fromUtf8(file.readAll()).replace(QDir::homePath(), "~"));
    else
        report(file.errorString(), true);
    layout->addWidget(view);
    view->setLineWrapMode(QPlainTextEdit::NoWrap);
    view->moveCursor(QTextCursor::Start);
    dialog.exec();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    qInfo() << "Окно закрывается. Записей в памяти" << records.size();
    event->accept();
}
