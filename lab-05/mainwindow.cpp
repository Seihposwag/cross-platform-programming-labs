#include "mainwindow.h"
#include "purchase_delegate.h"

#include <QDebug>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QStringListModel>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("ShoppingList — список покупок"));
    resize(560, 380);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(QStringLiteral("<b>Список покупок</b>"), this));

    m_model = new QStringListModel(this);
    m_model->setStringList({QStringLiteral("Молоко"), QStringLiteral("Хлеб"), QStringLiteral("Яблоки")});

    m_view = new QListView(this);
    m_view->setObjectName(QStringLiteral("shoppingList"));
    m_view->setModel(m_model);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked);
    m_view->setItemDelegate(new PurchaseDelegate(m_view));
    layout->addWidget(m_view, 1);

    auto *inputRow = new QHBoxLayout;
    m_input = new QLineEdit(this);
    m_input->setObjectName(QStringLiteral("newItem"));
    m_input->setPlaceholderText(QStringLiteral("Новый товар"));
    auto *add = new QPushButton(QStringLiteral("Добавить"), this);
    inputRow->addWidget(m_input, 1);
    inputRow->addWidget(add);
    layout->addLayout(inputRow);

    auto *actions = new QHBoxLayout;
    m_remove = new QPushButton(QStringLiteral("Удалить выделенное"), this);
    auto *clear = new QPushButton(QStringLiteral("Очистить"), this);
    actions->addWidget(m_remove);
    actions->addWidget(clear);
    actions->addStretch();
    layout->addLayout(actions);

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("status"));
    layout->addWidget(m_status);

    connect(add, &QPushButton::clicked, this, &MainWindow::addItem);
    connect(m_input, &QLineEdit::returnPressed, this, &MainWindow::addItem);
    connect(m_remove, &QPushButton::clicked, this, &MainWindow::removeSelected);
    connect(clear, &QPushButton::clicked, this, &MainWindow::clearAll);
    connect(m_model, &QStringListModel::rowsInserted, this, &MainWindow::refreshStatus);
    connect(m_model, &QStringListModel::rowsRemoved, this, &MainWindow::refreshStatus);
    connect(m_model, &QStringListModel::dataChanged, this, &MainWindow::refreshStatus);
    connect(m_model, &QStringListModel::modelReset, this, &MainWindow::refreshStatus);
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::refreshStatus);
    refreshStatus();
    qDebug() << "[INIT] ShoppingList";
}

void MainWindow::addItem()
{
    const QString text = m_input->text().trimmed();
    if (text.isEmpty()) {
        qDebug() << "[CRUD] addItem: empty input ignored";
        return;
    }
    const int row = m_model->rowCount();
    m_model->insertRow(row);
    m_model->setData(m_model->index(row, 0), text, Qt::EditRole);
    m_input->clear();
    m_input->setFocus();
    qDebug().noquote() << "[CRUD] addItem:" << text << "count:" << m_model->rowCount();
}

void MainWindow::removeSelected()
{
    const QModelIndex index = m_view->currentIndex();
    if (!index.isValid() || !m_view->selectionModel()->isSelected(index))
        return;

    const QString text = index.data().toString();
    m_model->removeRow(index.row());
    qDebug().noquote() << "[CRUD] removeSelected:" << text << "count:" << m_model->rowCount();
}

void MainWindow::clearAll()
{
    m_model->setStringList({});
    qDebug() << "[CRUD] clearAll, count: 0";
}

void MainWindow::refreshStatus()
{
    const bool selected = m_view->selectionModel()->hasSelection();
    m_status->setText(QStringLiteral("Элементов в модели: %1 | выделение: %2")
                      .arg(m_model->rowCount())
                      .arg(selected ? QStringLiteral("есть") : QStringLiteral("нет")));
    m_remove->setEnabled(selected);
}
