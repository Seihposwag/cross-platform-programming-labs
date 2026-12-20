#include "widgets/choice.h"
#include "mainwindow.h"

using namespace Library;

// Таблица занимает свободное место, карточка сохраняет ширину постера.
void MainWindow::buildView()
{
    auto root = new QWidget(this);
    setCentralWidget(root);
    auto grid = new QGridLayout(root);
    grid->setContentsMargins(24, 16, 24, 18);
    grid->setSpacing(16);
    grid->setColumnStretch(0, 1);
    grid->setRowStretch(2, 1);

    auto brand = new QLabel("Моя медиатека", root);
    brand->setObjectName("brand");
    grid->addWidget(brand, 0, 0);
    m_count = new QLabel(root);
    grid->addWidget(m_count, 0, 1, Qt::AlignRight);
    auto filters = new QHBoxLayout;
    m_search = new QLineEdit(root);
    m_search->setPlaceholderText("Поиск по названию     Ctrl+F");
    m_search->setClearButtonEnabled(true);
    m_search->setAlignment(Qt::AlignLeft);
    m_genre = new QComboBox(root);
    styleChoice(m_genre);
    m_genre->setMaximumWidth(185);
    m_status = new QComboBox(root);
    styleChoice(m_status);
    m_status->addItems({"Все статусы", "В планах", "Просмотрено"});
    filters->addWidget(new QLabel("Поиск", root));
    filters->addWidget(m_search, 1);
    filters->addWidget(m_genre);
    filters->addWidget(m_status);
    grid->addLayout(filters, 1, 0);

    m_table = new QTableView(root);
    new RoundedFrame(m_table, 14);
    m_table->setModel(&m_filter);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(48);
    for (int col : {Id, Description, Poster})
        m_table->hideColumn(col);
    m_table->horizontalHeader()->setSectionResizeMode(Title, QHeaderView::Stretch);
    m_table->horizontalHeader()->setMinimumSectionSize(72);
    m_table->setColumnWidth(Year, 78);
    m_table->setColumnWidth(Genre, 130);
    m_table->setColumnWidth(Rating, 98);
    m_table->setColumnWidth(Status, 135);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->setMouseTracking(true);
    m_table->setSortingEnabled(true);
    m_table->sortByColumn(Title, Qt::AscendingOrder);
    grid->addWidget(m_table, 2, 0);

    auto card = new QFrame(root);
    card->setObjectName("card");
    auto scroll = new QScrollArea(root);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setFixedWidth(328);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(card);
    auto stack = new QVBoxLayout(card);
    stack->setContentsMargins(16, 16, 16, 14);
    stack->setSpacing(9);
    stack->setSizeConstraint(QLayout::SetMinimumSize);
    m_cover = new QLabel(card);
    m_cover->setAlignment(Qt::AlignCenter);
    m_cover->setFixedHeight(206);
    m_title = new QLabel(card);
    m_title->setObjectName("title");
    m_meta = new QLabel(card);
    m_meta->setObjectName("meta");
    m_notes = new QLabel(card);
    m_notes->setWordWrap(true);
    m_notes->setAlignment(Qt::AlignTop);
    m_notes->setMinimumHeight(72);
    m_notes->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    for (auto label : {m_cover, m_title, m_meta, m_notes}) {
        label->setTextFormat(Qt::PlainText);
        stack->addWidget(label);
    }
    stack->setStretch(3, 1);
    m_chart = new Chart(card);
    m_chart->setFixedHeight(156);
    stack->addWidget(m_chart);
    grid->addWidget(scroll, 1, 1, 2, 1);
    m_progress = new QProgressBar(this);
    m_progress->hide();
    statusBar()->addPermanentWidget(m_progress);
    m_toast = new QLabel(this);
    m_toast->setObjectName("toast");
    auto opacity = new QGraphicsOpacityEffect(m_toast);
    m_toast->setGraphicsEffect(opacity);
    m_animation = new QPropertyAnimation(opacity, "opacity", this);
    constexpr int FADE_MS = 2500;
    m_animation->setDuration(FADE_MS);
    m_animation->setStartValue(0.);
    m_animation->setKeyValueAt(.1, 1.);
    m_animation->setKeyValueAt(.8, 1.);
    m_animation->setEndValue(0.);
    connect(m_animation, &QPropertyAnimation::finished, m_toast, &QLabel::hide);
    m_toast->hide();
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::filter);
    for (auto box : {m_genre, m_status})
        connect(box, &QComboBox::currentIndexChanged, this, &MainWindow::filter);
    connect(m_table->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &MainWindow::details);
    connect(m_table, &QTableView::doubleClicked, this, [this] { edit(false); });
}

// В обеих темах применяем одинаковые размеры и разные цвета.
void MainWindow::theme(bool dark)
{
    QSettings().setValue("dark", dark);
    QColor ink(dark ? "#ffe7f1" : "#40263b");
    QColor card(dark ? "#372739" : "#ffffff");
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(dark ? "#231f26" : "#f8f6f7"));
    for (auto role : {QPalette::Base, QPalette::Button})
        palette.setColor(role, card);
    for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText})
        palette.setColor(role, ink);
    palette.setColor(QPalette::PlaceholderText, QColor(dark ? "#efbcd4" : "#915774"));
    palette.setColor(QPalette::Highlight, QColor(dark ? "#793859" : "#f8dce8"));
    palette.setColor(QPalette::HighlightedText, ink);
    qApp->setPalette(palette);
    QFile file(":/styles/base.qss");
    if (!file.open(QFile::ReadOnly))
        return;
    QString css = QString::fromUtf8(file.readAll());
    css.replace("@card", card.name()).replace("@ink", ink.name())
       .replace("@accent", dark ? "#ff9dc9" : "#ab205c")
       .replace("@border", dark ? "#57384d" : "#f4dce6")
       .replace("@select", dark ? "#793859" : "#f8dce8")
       .replace("@soft", dark ? "#503047" : "#f9eef3");
    qApp->setStyleSheet(css);
}
