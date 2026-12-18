#include "mainwindow.h"
#include <QCloseEvent>
#include <QComboBox>
#include <QDebug>
#include <QDir>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QJsonDocument>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow()
{
    setWindowTitle(QStringLiteral("CurrencyConverter — конвертер валют"));
    resize(1000,760);
    auto *root=new QVBoxLayout(this);
    auto *top=new QHBoxLayout;root->addLayout(top);
    auto *network=new QPushButton(QStringLiteral("Обновить курсы"),this);
    auto *cache=new QPushButton(QStringLiteral("Из кэша"),this);
    auto *demoBtn=new QPushButton(QStringLiteral("Демо-курсы"),this);
    top->addWidget(network);top->addWidget(cache);top->addWidget(demoBtn);top->addStretch();
    m_info=new QLabel(QStringLiteral("Курсы не загружены"),this);m_info->setObjectName("info");m_info->setWordWrap(true);root->addWidget(m_info);
    m_table=new QTableWidget(0,2,this);m_table->setObjectName("rates");
    m_table->setHorizontalHeaderLabels({QStringLiteral("Валюта"),QStringLiteral("Курс к базе")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);m_table->setMaximumHeight(150);root->addWidget(m_table);
    auto *row=new QHBoxLayout;root->addLayout(row);
    m_amount=new QDoubleSpinBox(this);m_amount->setObjectName("amount");m_amount->setRange(0,1000000000);m_amount->setValue(100);
    m_from=new QComboBox(this);m_from->setObjectName("from");
    m_to=new QComboBox(this);m_to->setObjectName("to");
    auto *convertBtn=new QPushButton(QStringLiteral("Конвертировать"),this);
    row->addWidget(m_amount);row->addWidget(m_from);row->addWidget(m_to);row->addWidget(convertBtn);
    m_result=new QLabel(this);m_result->setObjectName("result");root->addWidget(m_result);
    root->addWidget(new QLabel(QStringLiteral("Журнал конвертаций"),this));
    m_journal=new QTableWidget(0,6,this);m_journal->setObjectName("journal");
    m_journal->setHorizontalHeaderLabels({QStringLiteral("Время"),QStringLiteral("Из"),QStringLiteral("В"),QStringLiteral("Сумма"),QStringLiteral("Результат"),QStringLiteral("Источник")});
    m_journal->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);root->addWidget(m_journal,1);
    auto *actions=new QHBoxLayout;root->addLayout(actions);
    for(const QString format:{"json","xml","csv"}){
        auto *exp=new QPushButton(QStringLiteral("Экспорт ")+format.toUpper(),this);
        auto *imp=new QPushButton(QStringLiteral("Импорт ")+format.toUpper(),this);
        actions->addWidget(exp);actions->addWidget(imp);
        connect(exp,&QPushButton::clicked,this,[this,format]{transfer(format,false);});
        connect(imp,&QPushButton::clicked,this,[this,format]{transfer(format,true);});
    }
    auto *bottom=new QHBoxLayout;root->addLayout(bottom);
    auto *compareBtn=new QPushButton(QStringLiteral("Сравнить форматы"),this);
    auto *clearBtn=new QPushButton(QStringLiteral("Очистить журнал"),this);
    bottom->addWidget(compareBtn);bottom->addWidget(clearBtn);
    m_comparison=new QTableWidget(0,5,this);m_comparison->setObjectName("comparison");
    m_comparison->setHorizontalHeaderLabels({QStringLiteral("Формат"),QStringLiteral("Байт"),QStringLiteral("Запись, мкс"),QStringLiteral("Чтение, мкс"),QStringLiteral("Совпадение")});
    m_comparison->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);m_comparison->setMaximumHeight(125);root->addWidget(m_comparison);
    auto *source=new QLabel("<a href='https://www.exchangerate-api.com'>Rates By Exchange Rate API</a>",this);
    source->setOpenExternalLinks(true);root->addWidget(source);
    m_log=new QPlainTextEdit(this);m_log->setObjectName("log");m_log->setMaximumHeight(125);m_log->setReadOnly(true);root->addWidget(m_log);
    for(auto *table:{m_table,m_journal,m_comparison})table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(network,&QPushButton::clicked,this,&MainWindow::refresh);
    connect(cache,&QPushButton::clicked,this,&MainWindow::showCache);
    connect(demoBtn,&QPushButton::clicked,this,&MainWindow::demo);
    connect(convertBtn,&QPushButton::clicked,this,&MainWindow::convert);
    connect(compareBtn,&QPushButton::clicked,this,&MainWindow::compare);
    connect(clearBtn,&QPushButton::clicked,this,&MainWindow::clear);
    connect(&m_client,&RatesClient::logLine,this,&MainWindow::log);
    connect(&m_client,&RatesClient::ready,this,[this](const RateTable &table){display(table,QStringLiteral("сеть"));});
    connect(&m_client,&RatesClient::failed,this,[this](const QString &error){
        log("[ERROR] "+error);
        if(!readCache(true))m_info->setText(error);
    });
    QString error;int skipped=0;
    QString path=QDir(RatesClient::dataDirectory()).filePath("journal.json");
    if(QFileInfo::exists(path)&&!ExchangeIO::load(path,"json",m_records,skipped,error))log(error);
    showJournal();
    QTimer::singleShot(0,this,[this]{if(!readCache(false))refresh();});
}
void MainWindow::log(const QString &text){m_log->appendPlainText(text);qDebug().noquote()<<text;}
void MainWindow::display(const RateTable &table,const QString &source)
{
    m_rates=table;m_source=source;
    m_info->setText(QStringLiteral("Источник: %1 | База: %2 | Валют: %3 | Обновление: %4").arg(source,table.base).arg(table.rates.size()).arg(table.updated.toString(Qt::ISODate)));
    m_from->clear();m_to->clear();m_from->addItems(table.rates.keys());m_to->addItems(table.rates.keys());m_from->setCurrentText("USD");m_to->setCurrentText("RUB");
    m_table->setRowCount(0);
    for(auto it=table.rates.cbegin();it!=table.rates.cend();++it){
        int row=m_table->rowCount();m_table->insertRow(row);
        m_table->setItem(row,0,new QTableWidgetItem(it.key()));m_table->setItem(row,1,new QTableWidgetItem(QString::number(it.value(),'g',10)));
    }
    log(QStringLiteral("[RATES] %1, база %2, валют %3").arg(source,table.base).arg(table.rates.size()));
}
bool MainWindow::readCache(bool allowOld)
{
    RateTable table;qint64 age=0;QString error;
    if(!m_client.cache(table,age,allowOld,error)){log("[CACHE] "+error);return false;}
    QString source=age>=3600?QStringLiteral("устаревший кэш"):QStringLiteral("кэш");
    display(table,source);m_info->setText(m_info->text()+QStringLiteral(" | Возраст: %1 мин").arg(age/60));return true;
}
void MainWindow::refresh(){m_info->setText(QStringLiteral("Запрос курсов..."));m_client.request();}
void MainWindow::showCache(){m_client.cancel();if(!readCache(false))refresh();}
void MainWindow::demo()
{
    m_client.cancel();
    auto doc=QJsonDocument::fromJson(R"({"result":"success","base_code":"USD","time_last_update_unix":1700000000,"rates":{"USD":1,"RUB":90.5,"EUR":0.92,"GBP":0.79,"CNY":7.24,"KZT":470.2,"BYN":3.27,"JPY":151.3,"TRY":28.9}})");
    RateTable table;QString error;
    if(table.parse(doc.object(),error))display(table,QStringLiteral("демо"));else log(error);
}
void MainWindow::convert()
{
    if(m_rates.rates.isEmpty())return;
    double amount=m_amount->value();
    QString from=m_from->currentText(),to=m_to->currentText();
    double result=m_rates.convert(amount,from,to);
    m_result->setText(QStringLiteral("%1 %2 = %3 %4").arg(amount).arg(from).arg(result,0,'f',2).arg(to));
    m_records.append({QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs),from,to,QString::number(amount,'g',16),QString::number(result,'g',16),m_source});
    if(m_records.size()>200)m_records.removeFirst();
    showJournal();saveJournal();log("[CONVERT] "+m_result->text());
}
void MainWindow::showJournal()
{
    m_journal->setRowCount(m_records.size());
    for(int row=0;row<m_records.size();++row)
        for(int col=0;col<6;++col)m_journal->setItem(row,col,new QTableWidgetItem(m_records[row][col]));
}
void MainWindow::saveJournal()
{
    QString error;
    if(!ExchangeIO::save(QDir(RatesClient::dataDirectory()).filePath("journal.json"),"json",m_records,error))log(error);
}
void MainWindow::transfer(const QString &format,bool importing)
{
    QString filter=format.toUpper()+" (*."+format+")";
    QString path=importing?QFileDialog::getOpenFileName(this,QStringLiteral("Импорт"),{},filter):QFileDialog::getSaveFileName(this,QStringLiteral("Экспорт"),{},filter);
    if(path.isEmpty())return;
    QString error;QElapsedTimer timer;timer.start();
    if(importing){
        Records loaded;int skipped=0;
        if(!ExchangeIO::load(path,format,loaded,skipped,error)){log("[ERROR] "+error);QMessageBox::warning(this,QStringLiteral("Ошибка"),error);return;}
        for(const auto &row:loaded)if(!m_records.contains(row))m_records.append(row);
        showJournal();saveJournal();
        log(QStringLiteral("[IMPORT] %1, записей %2, пропусков %3").arg(format).arg(loaded.size()).arg(skipped));
    }else{
        if(!ExchangeIO::save(path,format,m_records,error)){log("[ERROR] "+error);QMessageBox::warning(this,QStringLiteral("Ошибка"),error);return;}
        log("[EXPORT] "+format);
    }
    log(QStringLiteral("[IO] %1 байт, %2 мкс").arg(QFileInfo(path).size()).arg(timer.nsecsElapsed()/1000));
}
void MainWindow::compare()
{
    QTemporaryDir dir;
    m_comparison->setRowCount(0);
    for(const QString format:{"json","xml","csv"}){
        QString path=dir.filePath("comparison."+format),error;
        QElapsedTimer timer;timer.start();
        bool saved=ExchangeIO::save(path,format,m_records,error);
        qint64 write=timer.nsecsElapsed()/1000;timer.restart();
        Records loaded;int skipped=0;
        bool ok=saved&&ExchangeIO::load(path,format,loaded,skipped,error)&&loaded==m_records&&skipped==0;
        qint64 read=timer.nsecsElapsed()/1000;
        int row=m_comparison->rowCount();m_comparison->insertRow(row);
        QStringList values={format.toUpper(),QString::number(QFileInfo(path).size()),QString::number(write),QString::number(read),ok?QStringLiteral("да"):QStringLiteral("нет")};
        for(int col=0;col<values.size();++col)m_comparison->setItem(row,col,new QTableWidgetItem(values[col]));
        log("[COMPARE] "+values.join(" | "));
    }
}
void MainWindow::clear()
{
    if(QMessageBox::question(this,QStringLiteral("Журнал"),QStringLiteral("Очистить все записи?"))!=QMessageBox::Yes)return;
    m_records.clear();showJournal();saveJournal();
}
void MainWindow::closeEvent(QCloseEvent *event){m_client.cancel();saveJournal();event->accept();}
