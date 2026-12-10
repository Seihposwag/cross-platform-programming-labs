#include "mainwindow.h"
#include "widgets.h"

#include <QPlainTextEdit>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("MainWindow"));
    setWindowTitle(QStringLiteral("Дерево объектов Qt"));
    resize(620, 480);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->addWidget(new QLabel(QStringLiteral("Владелец и дочерние виджеты"), this));
    auto *input = new QLineEdit(this);
    input->setPlaceholderText(QStringLiteral("Поле ввода главного окна"));
    m_rootLayout->addWidget(input);

    m_panel = new LogPanel(QStringLiteral("Панель-владелец"), this);
    m_panelLayout = new QVBoxLayout(m_panel);
    m_rootLayout->addWidget(m_panel);
    auto *fixed = new LogButton(QStringLiteral("Статическая кнопка"), m_panel);
    m_movable = new LogButton(QStringLiteral("Перемещаемый виджет"), m_panel);
    m_panelLayout->addWidget(fixed);
    m_panelLayout->addWidget(m_movable);

    m_move = new QPushButton(QStringLiteral("Переместить виджет"), this);
    m_delete = new QPushButton(QStringLiteral("Удалить панель"), this);
    auto *detach = new QPushButton(QStringLiteral("Демо setParent(nullptr)"), this);
    m_rootLayout->addWidget(m_move);
    m_rootLayout->addWidget(m_delete);
    m_rootLayout->addWidget(detach);

    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_rootLayout->addWidget(m_log);

    connect(m_move, &QPushButton::clicked, this, &MainWindow::moveWidget);
    connect(m_delete, &QPushButton::clicked, this, &MainWindow::deletePanel);
    connect(detach, &QPushButton::clicked, this, &MainWindow::detachDemo);
    watch(m_panel, m_panel->objectName());
    watch(fixed, fixed->text());
    watch(m_movable, m_movable->text());
    m_log->appendPlainText(QStringLiteral("[CREATE] Панель-владелец\n"
                                          "[CREATE] Статическая кнопка\n"
                                          "[CREATE] Перемещаемый виджет"));
}

void MainWindow::watch(QWidget *widget, const QString &name)
{
    // Use the journal itself as the connection context.
    // The connection is removed automatically when the journal closes.
    connect(widget, &QObject::destroyed, m_log, [journal = m_log, name] {
        journal->appendPlainText(QStringLiteral("[DESTROY] ") + name);
    });
}

void MainWindow::log(const QString &message)
{
    m_log->appendPlainText(message);
    qDebug().noquote() << message;
}

void MainWindow::moveWidget()
{
    if (!m_movable || !m_panel)
        return;

    if (m_movable->parentWidget() == m_panel) {
        m_panelLayout->removeWidget(m_movable);
        m_movable->setParent(this);
        m_rootLayout->insertWidget(3, m_movable);
    } else {
        m_rootLayout->removeWidget(m_movable);
        m_movable->setParent(m_panel);
        m_panelLayout->addWidget(m_movable);
    }
    m_movable->show();
    log(QStringLiteral("[SET_PARENT] Новый владелец виджета: ")
        + m_movable->parentWidget()->objectName());
}

void MainWindow::deletePanel()
{
    if (!m_panel)
        return;

    m_move->setEnabled(false);
    m_delete->setEnabled(false);
    log(QStringLiteral("[DELETE_LATER] Панель-владелец"));
    m_panel->deleteLater();
}

void MainWindow::detachDemo()
{
    auto *owner = new LogPanel(QStringLiteral("TempOwner"), this);
    auto *child = new LogButton(QStringLiteral("Ребёнок TempOwner"), owner);
    auto *detached = new LogButton(QStringLiteral("Отвязанный ребёнок TempOwner"), owner);
    watch(owner, owner->objectName());
    watch(child, child->text());
    watch(detached, detached->text());

    detached->setParent(nullptr);
    log(QStringLiteral("[DETACH] У TempOwner остался один дочерний виджет"));
    owner->deleteLater();
    log(QStringLiteral("[DELETE_LATER] Отвязанный виджет запланирован к отдельному удалению"));
    detached->deleteLater();
}
