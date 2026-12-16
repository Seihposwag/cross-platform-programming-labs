#pragma once
#include <QWidget>
#include "projectdata.h"
class QFileSystemModel;
class QFileSystemWatcher;
class QTreeView;
class QPlainTextEdit;
class QListWidget;
class QLabel;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow();
protected:
    void closeEvent(QCloseEvent *event) override;
private slots:
    void chooseRoot();
    void showMenu(const QPoint &pos);
    void refreshMeta();
    void copySelected();
    void renameSelected();
    void deleteSelected();
    void makeDirectory();
    void previewText();
    void addItem();
    void removeItem();
    void saveProject();
    void loadProject();
    void exportTextFile();
    void importTextFile();
    void exportBinaryFile();
    void importBinaryFile();
private:
    QString selectedPath() const;
    QString currentDirectory() const;
    void setRoot(const QString &path);
    void watchDirectory(const QString &path);
    void watchProject();
    void refreshList();
    bool save();
    void log(const QString &message);
    void warn(const QString &message);
    QFileSystemModel *m_model;
    QFileSystemWatcher *m_watcher;
    QTreeView *m_tree;
    QPlainTextEdit *m_meta;
    QPlainTextEdit *m_log;
    QListWidget *m_list;
    QLabel *m_path;
    ProjectData m_project;
};
