#include "mainwindow.h"
#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>

MainWindow::MainWindow()
{
    setWindowTitle(QStringLiteral("WeatherDiary — дневник погоды"));
    resize(900,620);
    auto *root=new QVBoxLayout(this);
    auto *row=new QHBoxLayout;root->addLayout(row);
    m_city=new QLineEdit(this);m_city->setObjectName("city");
    m_city->setText(QSettings().value("city",QStringLiteral("Москва")).toString());
    auto *request=new QPushButton(QStringLiteral("Запросить погоду"),this);
    auto *cache=new QPushButton(QStringLiteral("Из кэша"),this);
    auto *demoBtn=new QPushButton(QStringLiteral("Демо-ответ"),this);
    row->addWidget(new QLabel(QStringLiteral("Город:"),this));row->addWidget(m_city,1);
    row->addWidget(request);row->addWidget(cache);row->addWidget(demoBtn);
    m_headline=new QLabel(QStringLiteral("Данные не загружены"),this);m_headline->setObjectName("headline");
    m_headline->setStyleSheet("font-size:22px;font-weight:bold;");root->addWidget(m_headline);
    m_details=new QLabel(this);m_details->setWordWrap(true);root->addWidget(m_details);
    m_status=new QLabel(QStringLiteral("Готово"),this);m_status->setObjectName("status");m_status->setWordWrap(true);root->addWidget(m_status);
    root->addWidget(new QLabel(QStringLiteral("Дневник наблюдений"),this));
    m_diary=new QTableWidget(0,6,this);
    m_diary->setHorizontalHeaderLabels({QStringLiteral("Записано"),QStringLiteral("Город"),QStringLiteral("Температура"),QStringLiteral("Влажность"),QStringLiteral("Описание"),QStringLiteral("Источник")});
    m_diary->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_diary->setEditTriggers(QAbstractItemView::NoEditTriggers);root->addWidget(m_diary,1);
    auto *clear=new QPushButton(QStringLiteral("Очистить дневник"),this);root->addWidget(clear);
    auto *attribution=new QLabel(QStringLiteral("Данные: <a href='https://open-meteo.com/'>Open-Meteo</a> · <a href='https://creativecommons.org/licenses/by/4.0/'>CC BY 4.0</a> (переведены описания кодов погоды)"),this);
    attribution->setOpenExternalLinks(true);root->addWidget(attribution);
    m_log=new QPlainTextEdit(this);m_log->setObjectName("log");m_log->setReadOnly(true);m_log->setMaximumHeight(155);root->addWidget(m_log);
    connect(request,&QPushButton::clicked,this,&MainWindow::fetch);
    connect(m_city,&QLineEdit::returnPressed,this,&MainWindow::fetch);
    connect(cache,&QPushButton::clicked,this,&MainWindow::showCache);
    connect(demoBtn,&QPushButton::clicked,this,&MainWindow::demo);
    connect(clear,&QPushButton::clicked,this,&MainWindow::clearDiary);
    connect(&m_client,&WeatherClient::logLine,this,&MainWindow::log);
    connect(&m_client,&WeatherClient::stageChanged,m_status,&QLabel::setText);
    connect(&m_client,&WeatherClient::requestFailed,this,&MainWindow::failed);
    connect(&m_client,&WeatherClient::weatherReceived,this,[this](const WeatherData &data,const QDateTime &saved){
        display(data,QStringLiteral("сеть"),saved);addEntry(data,QStringLiteral("сеть"));
    });
    loadDiary();
    log("[INIT] "+WeatherClient::dataDirectory());
}
void MainWindow::log(const QString &message)
{
    m_log->appendPlainText(message);qDebug().noquote()<<message;
}
void MainWindow::fetch()
{
    QString city=m_city->text().trimmed();
    if(city.isEmpty()){m_status->setText(QStringLiteral("Укажите город"));return;}
    m_requestedCity=city;
    m_client.requestWeather(city);
}
void MainWindow::display(const WeatherData &data,const QString &source,const QDateTime &saved)
{
    m_headline->setText(QStringLiteral("%1, %2  %3 °C  %4").arg(data.city,data.country).arg(data.temperature).arg(data.description()));
    m_details->setText(QStringLiteral("Влажность %1% · Ощущается %2 °C · Давление %3 гПа · Ветер %4 м/с\nВремя наблюдения %5")
        .arg(data.humidity).arg(data.apparent).arg(data.pressure).arg(data.wind).arg(data.time));
    QString info=QStringLiteral("Источник: %1 | Получено: %2").arg(source,saved.toString("dd.MM.yyyy HH:mm:ss"));
    if(source==QStringLiteral("кэш"))
        info+=QStringLiteral(" | Возраст: %1 мин").arg(qMax<qint64>(0,saved.secsTo(QDateTime::currentDateTime())/60));
    m_status->setText(info);
}
void MainWindow::addEntry(const WeatherData &data,const QString &source)
{
    int row=m_diary->rowCount();m_diary->insertRow(row);
    QStringList fields={QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm:ss"),data.city,
                        QString::number(data.temperature)+" °C",QString::number(data.humidity)+"%",data.description(),source};
    for(int col=0;col<fields.size();++col)m_diary->setItem(row,col,new QTableWidgetItem(fields[col]));
    if(m_diary->rowCount()>100)m_diary->removeRow(0);
    saveDiary();log(QStringLiteral("[DIARY] добавлена запись"));
}
bool MainWindow::readCache(const QString &city)
{
    WeatherData data;QDateTime saved;QString error;
    if(!m_client.loadCache(city,data,saved,error)){log("[CACHE] "+error);return false;}
    display(data,QStringLiteral("кэш"),saved);
    log(QStringLiteral("[CACHE] загружен ответ для %1").arg(city));return true;
}
void MainWindow::showCache()
{
    m_client.cancel();
    if(!readCache(m_city->text().trimmed()))m_status->setText(QStringLiteral("Кэш отсутствует или повреждён"));
}
void MainWindow::failed(const QString &message)
{
    log("[ERROR] "+message);
    if(!readCache(m_requestedCity))m_status->setText(message);
    else m_status->setText(m_status->text()+QStringLiteral(" | Ошибка сети: ")+message);
}
void MainWindow::demo()
{
    m_client.cancel();
    QByteArray search=QStringLiteral(R"({"results":[{"name":"Москва","country":"Россия","latitude":55.7522,"longitude":37.6156}]})").toUtf8();
    QByteArray forecast=R"({"current":{"time":"2024-11-14T21:00","temperature_2m":-3.4,"relative_humidity_2m":82,"apparent_temperature":-7.1,"pressure_msl":1016.2,"wind_speed_10m":3.2,"weather_code":71}})";
    QJsonObject geo,current;Place place;WeatherData data;QString error;
    if(!WeatherClient::decode(search,geo,error)||!Place::parse(geo,place,error)||
       !WeatherClient::decode(forecast,current,error)||!WeatherData::parse(current,place,data,error)){
        m_status->setText(error);return;
    }
    log(QStringLiteral("[DEMO] разобраны справочник и погода"));
    display(data,QStringLiteral("демо"),QDateTime::currentDateTime());
    addEntry(data,QStringLiteral("демо"));
}
void MainWindow::saveDiary()
{
    QJsonArray rows;
    for(int row=0;row<m_diary->rowCount();++row){
        QJsonArray fields;
        for(int col=0;col<m_diary->columnCount();++col)fields.append(m_diary->item(row,col)->text());
        rows.append(fields);
    }
    QSaveFile file(QDir(WeatherClient::dataDirectory()).filePath("diary.json"));
    QByteArray bytes=QJsonDocument(rows).toJson();
    if(!file.open(QIODevice::WriteOnly)||file.write(bytes)!=bytes.size()||!file.commit())log("[DIARY] "+file.errorString());
}
void MainWindow::loadDiary()
{
    QFile file(QDir(WeatherClient::dataDirectory()).filePath("diary.json"));
    if(!file.open(QIODevice::ReadOnly))return;
    QJsonParseError error;
    auto doc=QJsonDocument::fromJson(file.readAll(),&error);
    if(error.error!=QJsonParseError::NoError||!doc.isArray()){log(QStringLiteral("[DIARY] неверный JSON"));return;}
    for(const auto &value:doc.array()){
        auto fields=value.toArray();
        if(fields.size()!=m_diary->columnCount())continue;
        int row=m_diary->rowCount();
        m_diary->insertRow(row);
        for(int col=0;col<fields.size();++col)m_diary->setItem(row,col,new QTableWidgetItem(fields[col].toString()));
    }
    log(QStringLiteral("[DIARY] восстановлено строк: %1").arg(m_diary->rowCount()));
}
void MainWindow::clearDiary()
{
    if(QMessageBox::question(this,QStringLiteral("Дневник"),QStringLiteral("Удалить все записи?"))!=QMessageBox::Yes)return;
    m_diary->setRowCount(0);saveDiary();log(QStringLiteral("[DIARY] очищен"));
}
void MainWindow::closeEvent(QCloseEvent *event)
{
    m_client.cancel();
    QSettings().setValue("city",m_city->text());
    saveDiary();event->accept();
}
