#include "mainwindow.h"
#include <QCloseEvent>
#include <QComboBox>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>
#include <QUuid>
#include <algorithm>

MainWindow::MainWindow()
{
    setWindowTitle(QStringLiteral("PhoneBook — телефонная книга SQLite"));
    resize(940,620);
    auto *root=new QVBoxLayout(this);
    auto *filters=new QHBoxLayout;
    root->addLayout(filters);
    m_search=new QLineEdit(this);m_search->setObjectName("search");
    m_search->setPlaceholderText(QStringLiteral("Поиск по имени или телефону"));
    m_group=new QComboBox(this);m_group->setObjectName("group");
    filters->addWidget(m_search,1);filters->addWidget(m_group);
    m_view=new QTableView(this);root->addWidget(m_view,1);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    auto *grid=new QGridLayout;root->addLayout(grid);
    auto button=[&](const QString &title,int row,int col,auto slot){
        auto *b=new QPushButton(title,this);grid->addWidget(b,row,col);connect(b,&QPushButton::clicked,this,slot);
    };
    button(QStringLiteral("Добавить контакт"),0,0,&MainWindow::addContact);
    button(QStringLiteral("Удалить выбранное"),0,1,&MainWindow::removeSelected);
    button(QStringLiteral("Сохранить правки"),0,2,&MainWindow::submitChanges);
    button(QStringLiteral("Отменить правки"),0,3,&MainWindow::revertChanges);
    button(QStringLiteral("Обновить"),1,0,&MainWindow::refresh);
    button(QStringLiteral("Пакетная вставка"),1,1,&MainWindow::bulkInsertDemo);
    button(QStringLiteral("Демо отката"),1,2,&MainWindow::rollbackDemo);
    button(QStringLiteral("Ошибка схемы"),1,3,&MainWindow::schemaErrorDemo);
    m_status=new QLabel(this);root->addWidget(m_status);
    m_log=new QPlainTextEdit(this);m_log->setObjectName("log");m_log->setReadOnly(true);m_log->setMaximumHeight(155);root->addWidget(m_log);

    QString error;
    if(!m_database.open(&error)||!m_database.ensureSchema(&error)||!m_database.seedIfEmpty(&error)){
        warn(error);return;
    }
    m_model=new QSqlTableModel(this,m_database.connection());
    m_model->setTable("contacts");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setHeaderData(1,Qt::Horizontal,QStringLiteral("Имя"));
    m_model->setHeaderData(2,Qt::Horizontal,QStringLiteral("Телефон"));
    m_model->setHeaderData(3,Qt::Horizontal,"Email");
    m_model->setHeaderData(4,Qt::Horizontal,QStringLiteral("Группа"));
    m_model->setSort(1,Qt::AscendingOrder);
    m_view->setModel(m_model);m_view->hideColumn(0);
    connect(m_model,&QSqlTableModel::dataChanged,this,&MainWindow::refreshStatus);
    connect(m_search,&QLineEdit::textChanged,this,&MainWindow::applyFilter);
    connect(m_group,&QComboBox::currentIndexChanged,this,&MainWindow::applyFilter);
    refreshGroups();refresh();
    log("[DB] "+Database::path());
    log(QStringLiteral("[DB] готово, строк: %1").arg(m_database.contactCount()));
}
MainWindow::~MainWindow()
{
    m_view->setModel(nullptr);
    delete m_model;
}
void MainWindow::log(const QString &message){m_log->appendPlainText(message);qDebug().noquote()<<message;}
void MainWindow::warn(const QString &message){log("[ERROR] "+message);QMessageBox::warning(this,QStringLiteral("Ошибка"),message);}
bool MainWindow::clean()
{
    if(!m_model)return false;
    if(m_model->isDirty()){warn(QStringLiteral("Сохраните или отмените правки таблицы"));return false;}
    return true;
}
void MainWindow::refreshStatus()
{
    if(!m_model)return;
    bool dirty=m_model->isDirty();
    m_search->setEnabled(!dirty);m_group->setEnabled(!dirty);
    m_status->setText(QStringLiteral("Показано: %1 | Всего: %2 | %3").arg(m_model->rowCount()).arg(m_database.contactCount())
        .arg(dirty?QStringLiteral("Есть несохранённые правки"):QStringLiteral("Правки сохранены")));
}
void MainWindow::refreshGroups()
{
    QSignalBlocker blocker(m_group);
    QString old=m_group->currentText();
    m_group->clear();m_group->addItem(QStringLiteral("Все группы"));
    m_group->addItems(m_database.groups());
    int index=m_group->findText(old);
    m_group->setCurrentIndex(index<0?0:index);
}
void MainWindow::applyFilter()
{
    if(!m_model||m_model->isDirty())return;
    QString text=m_search->text();text.replace("'","''");
    QString condition;
    if(!text.isEmpty())condition="(name LIKE '%"+text+"%' OR phone LIKE '%"+text+"%')";
    if(m_group->currentIndex()>0){
        QString group=m_group->currentText();group.replace("'","''");
        if(!condition.isEmpty())condition+=" AND ";
        condition+="grp = '"+group+"'";
    }
    m_model->setFilter(condition);
    if(!m_model->select()){warn(m_model->lastError().text());return;}
    while(m_model->canFetchMore())m_model->fetchMore();
    log("[FILTER] "+condition);
    refreshStatus();
}
void MainWindow::refresh()
{
    if(!clean())return;
    refreshGroups();applyFilter();
}
bool MainWindow::submit()
{
    auto db=m_database.connection();
    if(!db.transaction()){warn(db.lastError().text());return false;}
    if(!m_model->submitAll()||!db.commit()){
        QString error=m_model->lastError().text();
        if(error.isEmpty())error=db.lastError().text();
        db.rollback();m_model->revertAll();m_model->select();refreshStatus();warn(error);return false;
    }
    log(QStringLiteral("[UPDATE] правки сохранены"));
    refreshGroups();applyFilter();return true;
}
void MainWindow::submitChanges(){if(m_model)submit();}
void MainWindow::revertChanges(){if(m_model){m_model->revertAll();refreshStatus();log(QStringLiteral("[UPDATE] правки отменены"));}}
void MainWindow::addContact()
{
    if(!clean())return;
    QDialog dialog(this);dialog.setWindowTitle(QStringLiteral("Добавление контакта"));
    QFormLayout form(&dialog);
    QLineEdit name,phone,email,group(QStringLiteral("Общие"));
    form.addRow(QStringLiteral("Имя"),&name);form.addRow(QStringLiteral("Телефон"),&phone);
    form.addRow("Email",&email);form.addRow(QStringLiteral("Группа"),&group);
    QDialogButtonBox box(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    form.addRow(&box);connect(&box,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    connect(&box,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    if(dialog.exec()!=QDialog::Accepted)return;
    if(name.text().trimmed().isEmpty()||phone.text().trimmed().isEmpty()){warn(QStringLiteral("Укажите имя и телефон"));return;}
    QSqlQuery query(m_database.connection());
    query.prepare("INSERT INTO contacts(name,phone,email,grp) VALUES(?,?,?,?)");
    query.addBindValue(name.text().trimmed());query.addBindValue(phone.text().trimmed());query.addBindValue(email.text().trimmed());query.addBindValue(group.text().trimmed());
    if(!query.exec()){warn(query.lastError().text().contains("UNIQUE")?QStringLiteral("Такой телефон уже есть в книге"):query.lastError().text());return;}
    log(QStringLiteral("[INSERT] код %1").arg(query.lastInsertId().toString()));refresh();
}
void MainWindow::removeSelected()
{
    if(!clean())return;
    auto rows=m_view->selectionModel()->selectedRows();
    if(rows.isEmpty())return;
    if(QMessageBox::question(this,QStringLiteral("Удаление"),QStringLiteral("Удалить выбранные контакты?"))!=QMessageBox::Yes)return;
    std::sort(rows.begin(),rows.end(),[](const QModelIndex &a,const QModelIndex &b){return a.row()>b.row();});
    for(const auto &row:rows){
        if(!m_model->removeRow(row.row())){m_model->revertAll();warn(m_model->lastError().text());return;}
    }
    if(submit())log(QStringLiteral("[DELETE] контакты удалены"));
}
void MainWindow::bulkInsertDemo()
{
    if(!clean())return;
    int before=m_database.contactCount();
    QString key=QUuid::createUuid().toString(QUuid::WithoutBraces).left(12);
    QList<Contact> contacts;
    for(int i=1;i<=3;++i)contacts.append({QStringLiteral("Контакт %1").arg(i),"demo-"+key+QString::number(i),"",QStringLiteral("Тест")});
    QString error;
    if(!m_database.bulkInsert(contacts,&error)){warn(error);return;}
    log(QStringLiteral("[COMMIT] %1 -> %2").arg(before).arg(m_database.contactCount()));refresh();
}
void MainWindow::rollbackDemo()
{
    if(!clean())return;
    int before=m_database.contactCount();
    QString phone="rollback-"+QUuid::createUuid().toString(QUuid::WithoutBraces);
    QString error;
    bool ok=m_database.bulkInsert({{QStringLiteral("Проверка 1"),phone,"",QStringLiteral("Тест")},{QStringLiteral("Проверка 2"),phone,"",QStringLiteral("Тест")}},&error);
    if(ok){warn(QStringLiteral("Неожиданно транзакция завершилась успешно"));return;}
    log(QStringLiteral("[ROLLBACK] %1 -> %2; %3").arg(before).arg(m_database.contactCount()).arg(error));refresh();
}
void MainWindow::schemaErrorDemo()
{
    if(!m_model)return;
    QSqlQuery query(m_database.connection());
    if(!query.exec("SELECT * FROM missing_table"))
        log(QStringLiteral("[SCHEMA] тип %1: %2").arg(query.lastError().type()).arg(query.lastError().text()));
}
void MainWindow::closeEvent(QCloseEvent *event)
{
    if(m_model&&m_model->isDirty()){
        auto answer=QMessageBox::question(this,QStringLiteral("Выход"),QStringLiteral("Сохранить правки?"),QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel);
        if(answer==QMessageBox::Cancel||(answer==QMessageBox::Yes&&!submit())){event->ignore();return;}
    }
    event->accept();
}
