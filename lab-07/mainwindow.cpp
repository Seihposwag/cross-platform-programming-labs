#include "mainwindow.h"
#include "digitfilter.h"
#include "hotkeyfilter.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDebug>
#include <QFile>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QTextCursor>
#include <QTextStream>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("EventFilterDemo — фильтрация событий"));
    resize(700, 500);

    auto *root = new QVBoxLayout(this);
    auto *fields = new QHBoxLayout;
    m_digitEdit = new QLineEdit(this);
    m_digitEdit->setObjectName("digitEdit");
    m_digitEdit->setPlaceholderText(QStringLiteral("Только цифры"));
    m_plainEdit = new QLineEdit(this);
    m_plainEdit->setObjectName("plainEdit");
    m_plainEdit->setPlaceholderText(QStringLiteral("Обычное поле"));
    fields->addWidget(m_digitEdit);
    fields->addWidget(m_plainEdit);
    root->addLayout(fields);

    auto *check = new QCheckBox(QStringLiteral("Фильтр цифр включён"), this);
    check->setChecked(true);
    root->addWidget(check);

    auto *buttons = new QHBoxLayout;
    auto *save = new QPushButton(QStringLiteral("Сохранить (Ctrl+S)"), this);
    auto *fresh = new QPushButton(QStringLiteral("Новый (Ctrl+N)"), this);
    auto *find = new QPushButton(QStringLiteral("Поиск (Ctrl+F)"), this);
    buttons->addWidget(save);
    buttons->addWidget(fresh);
    buttons->addWidget(find);
    root->addLayout(buttons);

    m_log = new QPlainTextEdit(this);
    m_log->setObjectName("log");
    m_log->setReadOnly(true);
    root->addWidget(m_log, 1);
    m_status = new QLabel(QStringLiteral("Заблокировано: 0"), this);
    m_status->setWordWrap(true);
    root->addWidget(m_status);

    m_digitFilter = new DigitFilter(this);
    m_digitEdit->installEventFilter(m_digitFilter);
    m_hotkeyFilter = new HotkeyFilter(this);
    qApp->installEventFilter(m_hotkeyFilter);

    auto *saveShortcut = new QShortcut(QKeySequence::Save, this);
    saveShortcut->setContext(Qt::ApplicationShortcut);
    auto *newShortcut = new QShortcut(QKeySequence::New, this);
    newShortcut->setContext(Qt::ApplicationShortcut);

    connect(saveShortcut, &QShortcut::activated, this, &MainWindow::onSave);
    connect(newShortcut, &QShortcut::activated, this, &MainWindow::onNew);
    connect(m_hotkeyFilter, &HotkeyFilter::findRequested, this, &MainWindow::onFind);
    connect(save, &QPushButton::clicked, this, &MainWindow::onSave);
    connect(fresh, &QPushButton::clicked, this, &MainWindow::onNew);
    connect(find, &QPushButton::clicked, this, &MainWindow::onFind);
    connect(check, &QCheckBox::toggled, this, &MainWindow::toggleFilter);

    connect(m_digitFilter, &DigitFilter::inputBlocked, this, [this](const QString &reason) {
        ++m_blockedCount;
        m_status->setText(QStringLiteral("Заблокировано: %1 (всего: %2)")
                          .arg(reason).arg(m_blockedCount));
        log(QStringLiteral("[BLOCK] %1").arg(reason));
    });

    log(QStringLiteral("Готово. Фильтр цифр включён. Хоткеи Ctrl+S, Ctrl+N, Ctrl+F."));
}

void MainWindow::log(const QString &line)
{
    m_log->appendPlainText(line);
    qDebug().noquote() << line;
}

void MainWindow::toggleFilter(bool on)
{
    if (on) {
        // Remove characters entered while the filter was disabled.
        QString digits;
        for (QChar symbol : m_digitEdit->text()) {
            if (symbol.isDigit())
                digits.append(symbol);
        }
        m_digitEdit->setText(digits);
        m_digitEdit->installEventFilter(m_digitFilter);
        log(QStringLiteral("[FILTER] установлен на digitEdit"));
    } else {
        m_digitEdit->removeEventFilter(m_digitFilter);
        log(QStringLiteral("[FILTER] снят с digitEdit"));
    }
}

bool MainWindow::onSave()
{
    QFile file("session.txt");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        log(QStringLiteral("[SAVE] ошибка открытия session.txt"));
        return false;
    }

    QTextStream out(&file);
    out << "digits: " << m_digitEdit->text() << "\n";
    out << "plain: " << m_plainEdit->text() << "\n";
    out << "blocked: " << m_blockedCount << "\n";
    out << "--- log ---\n" << m_log->toPlainText() << "\n";
    out.flush();
    if (out.status() != QTextStream::Ok || !file.flush()) {
        log(QStringLiteral("[SAVE] ошибка записи session.txt"));
        return false;
    }
    log(QStringLiteral("[SAVE] сессия сохранена в session.txt"));
    return true;
}

void MainWindow::onNew()
{
    m_digitEdit->clear();
    m_plainEdit->clear();
    m_log->clear();
    m_blockedCount = 0;
    m_status->setText(QStringLiteral("Заблокировано: 0"));
    log(QStringLiteral("[NEW] новая сессия"));
}

void MainWindow::onFind()
{
    log(QStringLiteral("[HOTKEY] поиск (Ctrl+F или кнопка)"));
    bool ok;
    QString needle = QInputDialog::getText(this, QStringLiteral("Поиск"),
                                          QStringLiteral("Подстрока в логе:"),
                                          QLineEdit::Normal, QString(), &ok);
    if (!ok || needle.isEmpty())
        return;

    int index = m_log->toPlainText().indexOf(needle);
    if (index < 0) {
        log(QStringLiteral("[FIND] «%1» не найдено").arg(needle));
        return;
    }

    log(QStringLiteral("[FIND] «%1» найдено").arg(needle));
    QTextCursor cursor = m_log->textCursor();
    cursor.setPosition(index);
    cursor.setPosition(index + needle.size(), QTextCursor::KeepAnchor);
    m_log->setFocus();
    m_log->setTextCursor(cursor);
}

bool MainWindow::event(QEvent *event)
{
    if (event->type() == QEvent::WindowActivate)
        qDebug() << "[EVENT] WindowActivate";
    if (event->type() == QEvent::WindowDeactivate)
        qDebug() << "[EVENT] WindowDeactivate";
    return QWidget::event(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    auto answer = QMessageBox::question(this, QStringLiteral("Выход"),
        QStringLiteral("Сохранить сессию перед выходом?"),
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);

    if (answer == QMessageBox::Cancel || (answer == QMessageBox::Yes && !onSave())) {
        log(QStringLiteral("[CLOSE] ignore()"));
        event->ignore();
    } else {
        log(QStringLiteral("[CLOSE] accept()"));
        event->accept();
    }
}
