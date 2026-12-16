#include "mainwindow.h"
#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QGridLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSplitter>
#include <QStorageInfo>
#include <QTextStream>
#include <QTreeView>
#include <QVBoxLayout>

MainWindow::MainWindow()
{
    setWindowTitle(QStringLiteral("FileManagerDemo — файловый менеджер"));
    resize(1060, 700);
    auto *root=new QVBoxLayout(this);
    auto *top=new QHBoxLayout;
    root->addLayout(top);
    auto *rootBtn=new QPushButton(QStringLiteral("Корень…"),this);
    auto *mkdirBtn=new QPushButton(QStringLiteral("Создать папку…"),this);
    auto *preview=new QPushButton(QStringLiteral("Просмотр текста"),this);
    top->addWidget(rootBtn);top->addWidget(mkdirBtn);top->addWidget(preview);top->addStretch();
    m_path=new QLabel(this);root->addWidget(m_path);
    auto *split=new QSplitter(this);root->addWidget(split,1);
    m_model=new QFileSystemModel(this);
    m_model->setReadOnly(true);
    m_tree=new QTreeView(split);m_tree->setModel(m_model);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->header()->resizeSection(0,240);
    auto *right=new QWidget(split);auto *panel=new QVBoxLayout(right);
    panel->addWidget(new QLabel(QStringLiteral("Свойства файла"),right));
    m_meta=new QPlainTextEdit(right);m_meta->setObjectName("meta");m_meta->setReadOnly(true);panel->addWidget(m_meta);
    panel->addWidget(new QLabel(QStringLiteral("Элементы проекта"),right));
    m_list=new QListWidget(right);panel->addWidget(m_list);
    auto *grid=new QGridLayout;panel->addLayout(grid);
    auto button=[&](const QString &title, int row, int col, auto slot){
        auto *b=new QPushButton(title,right);grid->addWidget(b,row,col);connect(b,&QPushButton::clicked,this,slot);
    };
    button(QStringLiteral("Добавить"),0,0,&MainWindow::addItem);
    button(QStringLiteral("Удалить элемент"),0,1,&MainWindow::removeItem);
    button(QStringLiteral("Сохранить JSON"),1,0,&MainWindow::saveProject);
    button(QStringLiteral("Загрузить JSON"),1,1,&MainWindow::loadProject);
    button(QStringLiteral("Экспорт TXT"),2,0,&MainWindow::exportTextFile);
    button(QStringLiteral("Импорт TXT"),2,1,&MainWindow::importTextFile);
    button(QStringLiteral("Экспорт FMD"),3,0,&MainWindow::exportBinaryFile);
    button(QStringLiteral("Импорт FMD"),3,1,&MainWindow::importBinaryFile);
    split->setSizes({535,525});
    m_log=new QPlainTextEdit(this);m_log->setObjectName("log");m_log->setReadOnly(true);m_log->setMaximumHeight(145);root->addWidget(m_log);
    m_watcher=new QFileSystemWatcher(this);
    connect(m_watcher,&QFileSystemWatcher::directoryChanged,this,[this](const QString &path){
        log("[WATCH] "+path+QStringLiteral(" — каталог изменён"));
        refreshMeta();
    });
    connect(m_watcher,&QFileSystemWatcher::fileChanged,this,[this](const QString &path){
        log("[WATCH] "+path+QStringLiteral(" — файл изменён"));watchProject();
    });
    connect(rootBtn,&QPushButton::clicked,this,&MainWindow::chooseRoot);
    connect(mkdirBtn,&QPushButton::clicked,this,&MainWindow::makeDirectory);
    connect(preview,&QPushButton::clicked,this,&MainWindow::previewText);
    connect(m_tree,&QTreeView::customContextMenuRequested,this,&MainWindow::showMenu);
    connect(m_tree->selectionModel(),&QItemSelectionModel::currentChanged,this,&MainWindow::refreshMeta);
    QString error;
    if (QFile::exists(ProjectData::defaultJsonPath())) {
        if (m_project.loadJson(ProjectData::defaultJsonPath(),&error))
            log(QStringLiteral("[PROJECT] восстановлен проект"));
        else
            log(error);
    }
    refreshList();
    setRoot(QDir(m_project.lastDirectory).exists()&&!m_project.lastDirectory.isEmpty()?m_project.lastDirectory:QDir::homePath());
    watchProject();
    log("[INIT] "+ProjectData::storageDirectory());
}
void MainWindow::log(const QString &message){m_log->appendPlainText(message);qDebug().noquote()<<message;}
void MainWindow::warn(const QString &message){log("[ERROR] "+message);QMessageBox::warning(this,QStringLiteral("Ошибка"),message);}
QString MainWindow::selectedPath() const{return m_tree->currentIndex().isValid()?m_model->filePath(m_tree->currentIndex()):QString();}
QString MainWindow::currentDirectory() const
{
    QFileInfo info(selectedPath());
    if (info.exists())
        return info.isDir()?info.absoluteFilePath():info.absolutePath();
    return m_model->rootPath();
}
void MainWindow::setRoot(const QString &path)
{
    m_tree->setRootIndex(m_model->setRootPath(path));
    m_project.lastDirectory=path;
    m_path->setText(path);
    watchDirectory(path);
}
void MainWindow::chooseRoot()
{
    QString path=QFileDialog::getExistingDirectory(this,QStringLiteral("Каталог"),currentDirectory());
    if(!path.isEmpty())setRoot(path);
}
void MainWindow::watchDirectory(const QString &path)
{
    if(m_watcher->directories().contains(path))return;
    if(!m_watcher->directories().isEmpty())m_watcher->removePaths(m_watcher->directories());
    if(m_watcher->addPath(path))log("[WATCH] "+path);
}
void MainWindow::watchProject()
{
    QString path=ProjectData::defaultJsonPath();
    if(QFile::exists(path)&&!m_watcher->files().contains(path))m_watcher->addPath(path);
}
void MainWindow::refreshMeta()
{
    QFileInfo info(selectedPath());
    if(!info.exists()){m_meta->clear();return;}
    QStorageInfo disk(info.absolutePath());
    m_meta->setPlainText(QStringLiteral("Имя: %1\nПуть: %2\nРазмер: %3 байт\nСоздан: %4\nИзменён: %5\nЧтение: %6\nЗапись: %7\nСвободно: %8 МБ")
        .arg(info.fileName(),info.absoluteFilePath()).arg(info.size()).arg(info.birthTime().toString(Qt::ISODate),info.lastModified().toString(Qt::ISODate))
        .arg(info.isReadable()?QStringLiteral("да"):QStringLiteral("нет"),info.isWritable()?QStringLiteral("да"):QStringLiteral("нет"))
        .arg(disk.bytesAvailable()/1048576));
    watchDirectory(currentDirectory());
}
void MainWindow::showMenu(const QPoint &pos)
{
    QModelIndex index=m_tree->indexAt(pos);
    if(!index.isValid())return;
    m_tree->setCurrentIndex(index);
    QMenu menu(this);
    menu.addAction(QStringLiteral("Свойства"),this,&MainWindow::refreshMeta);
    menu.addAction(QStringLiteral("Копировать…"),this,&MainWindow::copySelected);
    menu.addAction(QStringLiteral("Переименовать…"),this,&MainWindow::renameSelected);
    menu.addAction(QStringLiteral("Удалить"),this,&MainWindow::deleteSelected);
    menu.exec(m_tree->viewport()->mapToGlobal(pos));
}
void MainWindow::copySelected()
{
    QFileInfo info(selectedPath());
    if(!info.isFile()){warn(QStringLiteral("Выберите существующий файл"));return;}
    QString target=QFileDialog::getSaveFileName(this,QStringLiteral("Копировать"),info.absoluteFilePath());
    if(target.isEmpty())return;
    QFileInfo dest(target);
    if(dest.exists()&&dest.canonicalFilePath()==info.canonicalFilePath()){warn(QStringLiteral("Исходный файл совпадает с назначением"));return;}
    QStorageInfo disk(dest.absolutePath());
    if(disk.isValid()&&disk.bytesAvailable()<info.size()){warn(QStringLiteral("Недостаточно места на диске"));return;}
    QFile source(info.absoluteFilePath());
    QSaveFile output(target);
    if(!source.open(QIODevice::ReadOnly)||!output.open(QIODevice::WriteOnly)){warn(source.isOpen()?output.errorString():source.errorString());return;}
    while(!source.atEnd()){
        QByteArray block=source.read(65536);
        if(source.error()!=QFileDevice::NoError||output.write(block)!=block.size()){warn(QStringLiteral("Ошибка копирования: ")+output.errorString());return;}
    }
    if(!output.commit()){warn(output.errorString());return;}
    log("[COPY] "+target);
}
void MainWindow::renameSelected()
{
    QFileInfo info(selectedPath());
    if(!info.exists()){warn(QStringLiteral("Файл не найден"));return;}
    bool ok;
    QString name=QInputDialog::getText(this,QStringLiteral("Переименовать"),QStringLiteral("Новое имя:"),QLineEdit::Normal,info.fileName(),&ok);
    if(!ok||name==info.fileName())return;
    if(name.isEmpty()||name=="."||name==".."||name.contains('/')||name.contains('\\')){warn(QStringLiteral("Некорректное имя"));return;}
    QString dest=QDir(info.absolutePath()).filePath(name);
    if(QFileInfo::exists(dest)){warn(QStringLiteral("Имя занято"));return;}
    if(!QDir().rename(info.absoluteFilePath(),dest)){warn(QStringLiteral("Не удалось переименовать"));return;}
    log("[RENAME] "+dest);
}
void MainWindow::deleteSelected()
{
    QFileInfo info(selectedPath());
    if(!info.exists()&&!info.isSymLink()){warn(QStringLiteral("Файл не найден"));return;}
    if(QMessageBox::question(this,QStringLiteral("Удаление"),QStringLiteral("Удалить %1?").arg(info.absoluteFilePath()))!=QMessageBox::Yes)return;
    bool ok=info.isDir()&&!info.isSymLink()?QDir(info.absoluteFilePath()).removeRecursively():QFile::remove(info.absoluteFilePath());
    if(!ok){warn(QStringLiteral("Не удалось удалить объект"));return;}
    log("[DELETE] "+info.absoluteFilePath());
}
void MainWindow::makeDirectory()
{
    bool ok;
    QString name=QInputDialog::getText(this,QStringLiteral("Папка"),QStringLiteral("Имя:"),QLineEdit::Normal,QString(),&ok);
    if(!ok)return;
    if(name.isEmpty()||name=="."||name==".."||name.contains('/')||name.contains('\\')||!QDir(currentDirectory()).mkdir(name)){
        warn(QStringLiteral("Не удалось создать папку: проверьте имя и права"));return;
    }
    log("[MKDIR] "+name);
}
void MainWindow::previewText()
{
    QFile file(selectedPath());
    if(!file.open(QIODevice::ReadOnly|QIODevice::Text)){warn(file.errorString());return;}
    QTextStream in(&file);
    QMessageBox box(this);box.setWindowTitle(QStringLiteral("Просмотр текста"));box.setText(in.read(4000));box.exec();
}
void MainWindow::refreshList()
{
    m_list->clear();
    for(const auto &item:m_project.items)m_list->addItem(QStringLiteral("%1 | %2 | %3").arg(item.title,item.comment).arg(item.priority));
}
void MainWindow::addItem()
{
    bool ok;
    QString title=QInputDialog::getText(this,QStringLiteral("Элемент проекта"),QStringLiteral("Название:"),QLineEdit::Normal,QString(),&ok);
    if(!ok||title.trimmed().isEmpty())return;
    QString comment=QInputDialog::getText(this,QStringLiteral("Элемент проекта"),QStringLiteral("Комментарий:"),QLineEdit::Normal,QString(),&ok);
    if(!ok)return;
    int priority=QInputDialog::getInt(this,QStringLiteral("Элемент проекта"),QStringLiteral("Приоритет:"),1,0,10,1,&ok);
    if(!ok)return;
    m_project.items.append({title,comment,priority,QDateTime::currentDateTime()});
    refreshList();
}
void MainWindow::removeItem()
{
    int row=m_list->currentRow();if(row<0)return;m_project.items.removeAt(row);refreshList();
}
bool MainWindow::save()
{
    QString error;
    if(!m_project.saveJson(ProjectData::defaultJsonPath(),&error)){warn(error);return false;}
    log("[PROJECT] "+ProjectData::defaultJsonPath());
    watchProject();log(QStringLiteral("[WATCH] наблюдение за JSON восстановлено"));return true;
}
void MainWindow::saveProject(){save();}
void MainWindow::loadProject()
{
    QString error;
    if(!m_project.loadJson(ProjectData::defaultJsonPath(),&error)){warn(error);return;}
    refreshList();log(QStringLiteral("[PROJECT] загружен JSON"));
    if(QDir(m_project.lastDirectory).exists()&&!m_project.lastDirectory.isEmpty())setRoot(m_project.lastDirectory);
}
void MainWindow::exportTextFile()
{
    QString path=QFileDialog::getSaveFileName(this,QStringLiteral("Экспорт TXT"),QString(),"TXT (*.txt)");
    if(path.isEmpty())return;
    QString error;
    if(!m_project.exportText(path,&error)){warn(error);return;}log("[TXT] "+path);
}
void MainWindow::importTextFile()
{
    QString path=QFileDialog::getOpenFileName(this,QStringLiteral("Импорт TXT"),QString(),"TXT (*.txt)");
    if(path.isEmpty())return;
    QString error;
    if(!m_project.importText(path,&error)){warn(error);return;}refreshList();log("[TXT] "+path);
}
void MainWindow::exportBinaryFile()
{
    QString path=QFileDialog::getSaveFileName(this,QStringLiteral("Экспорт FMD"),QString(),"FMD (*.fmd)");
    if(path.isEmpty())return;
    QString error;
    if(!m_project.saveBinary(path,&error)){warn(error);return;}log("[FMD] "+path);
}
void MainWindow::importBinaryFile()
{
    QString path=QFileDialog::getOpenFileName(this,QStringLiteral("Импорт FMD"),QString(),"FMD (*.fmd)");
    if(path.isEmpty())return;
    QString error;
    if(!m_project.loadBinary(path,&error)){warn(error);return;}refreshList();log("[FMD] "+path);
}
void MainWindow::closeEvent(QCloseEvent *event){if(save())event->accept();else event->ignore();}
