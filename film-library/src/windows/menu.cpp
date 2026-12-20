#include "systeminfo.h"
#include "keydialog.h"
#include "widgets/choice.h"
#include "mainwindow.h"

// Одно действие используется в меню, на панели и с клавиатуры.
void MainWindow::buildMenu()
{
    auto file = menuBar()->addMenu("Файл");
    auto editMenu = menuBar()->addMenu("Правка");
    auto view = menuBar()->addMenu("Вид");
    auto help = menuBar()->addMenu("Справка");
    for (auto menu : {file, editMenu, view, help}) {
        menu->setWindowFlag(Qt::FramelessWindowHint);
        menu->setWindowFlag(Qt::NoDropShadowWindowHint);
        new RoundedFrame(menu);
    }
    auto bar = addToolBar("Коллекция");
    bar->setMovable(false);
    bar->setIconSize(QSize(17, 17));
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto add = file->addAction(QIcon(":/icons/add.svg"), "Добавить фильм");
    add->setShortcut(QKeySequence::New);
    connect(add, &QAction::triggered, this, [this] { edit(true); });
    bar->addAction(add);
    bar->widgetForAction(add)->setObjectName("primary");
    auto backup = file->addAction(QIcon(":/icons/save.svg"), "Сохранить JSON");
    backup->setShortcut(QKeySequence::Save);
    connect(backup, &QAction::triggered, this, [this] { transfer(true); });
    file->addAction("Импорт JSON", this, [this] { transfer(false); });
    m_share = file->addAction("Передать фильм по TCP", this, &MainWindow::share);
    file->addAction("Открыть папку данных", this, [] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(Library::folder()));
    });
    file->addAction("Ключ Кинопоиска…", this, [this] { KeyDialog::edit(this); });
    file->addAction("Выход", this, &QWidget::close);
    m_edit = editMenu->addAction(QIcon(":/icons/edit.svg"), "Изменить");
    connect(m_edit, &QAction::triggered, this, [this] { edit(false); });
    m_remove = editMenu->addAction(QIcon(":/icons/remove.svg"), "Удалить");
    m_remove->setShortcut(QKeySequence("Ctrl+D"));
    connect(m_remove, &QAction::triggered, this, &MainWindow::erase);
    bar->addActions({m_edit, m_remove, backup});
    for (auto action : bar->actions()) {
        action->setIconVisibleInMenu(false);
        auto button = qobject_cast<QToolButton *>(bar->widgetForAction(action));
        if (button)
            button->setText(QChar(0x2002) + action->text());
    }
    auto find = editMenu->addAction("Найти фильм");
    find->setShortcut(QKeySequence::Find);
    connect(find, &QAction::triggered, this, [this] {
        m_search->setFocus();
        m_search->selectAll();
    });
    auto dark = view->addAction("Тёмная тема");
    dark->setCheckable(true);
    dark->setChecked(QSettings().value("dark", false).toBool());
    connect(dark, &QAction::toggled, this, &MainWindow::theme);
    theme(dark->isChecked());
    view->addAction("Обновить", this, [this] { refresh(); });
    help->addAction("Диагностика", this, [this] {
        SystemInfo info(this);
        info.exec();
    });
    help->addAction("О программе", this, [this] {
        QMessageBox::about(this, "HalaKittyFilms", "Личная медиатека фильмов • 1.1\n"
            "Двойной щелчок открывает карточку. Изменения сохраняются в SQLite.\n"
            "Поиск фильмов через Kinopoisk API Unofficial.");
    });
}
