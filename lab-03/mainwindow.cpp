#include "mainwindow.h"
#include "colorwidget.h"
#include "palettebutton.h"

#include <QDebug>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("ColorSwitcher"));
    resize(760, 550);
    auto *root = new QVBoxLayout(this);
    m_canvas = new ColorWidget(this);
    root->addWidget(m_canvas, 1);

    auto *toolbar = new QHBoxLayout;
    root->addLayout(toolbar);
    auto *start = new QPushButton(QStringLiteral("Старт"), this);
    auto *slower = new QPushButton(QStringLiteral("Медленнее"), this);
    auto *faster = new QPushButton(QStringLiteral("Быстрее"), this);
    auto *mode = new QPushButton(QStringLiteral("Режим"), this);
    auto *flash = new QPushButton(QStringLiteral("Один шаг"), this);
    for (auto *button : {start, slower, faster, mode, flash})
        toolbar->addWidget(button);

    auto *actions = new QHBoxLayout;
    root->addLayout(actions);
    auto *add = new QPushButton(QStringLiteral("+ Цвет"), this);
    auto *clear = new QPushButton(QStringLiteral("Очистить палитру"), this);
    auto *handler = new QPushButton(QStringLiteral("Сменить обработчик"), this);
    for (auto *button : {add, clear, handler})
        actions->addWidget(button);

    m_interval = new QLabel(QStringLiteral("Интервал: 600 мс"), this);
    m_modeLabel = new QLabel(QStringLiteral("Режим: Цикл"), this);
    m_status = new QLabel(QStringLiteral("Цвет: ") + m_canvas->color().name(), this);
    auto *labels = new QHBoxLayout;
    root->addLayout(labels);
    labels->addWidget(m_interval);
    labels->addWidget(m_modeLabel);
    labels->addWidget(m_status);

    m_palette = new QGridLayout;
    root->addLayout(m_palette);
    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(120);
    m_log->setMinimumHeight(170);
    root->addWidget(m_log, 1);

    m_timer.setInterval(600);
    connectTimer();
    connectCanvas();
    connect(start, &QPushButton::clicked, this, [this, start] {
        if (m_timer.isActive()) {
            m_timer.stop();
            start->setText(QStringLiteral("Старт"));
            log(QStringLiteral("[TIMER] Остановлен"));
        } else {
            m_timer.start();
            start->setText(QStringLiteral("Стоп"));
            log(QStringLiteral("[TIMER] Запущен"));
        }
    });
    connect(slower, &QPushButton::clicked, this, [this] { changeInterval(200); });
    connect(faster, &QPushButton::clicked, this, [this] { changeInterval(-200); });
    connect(mode, &QPushButton::clicked, this, [this] {
        m_mode = (m_mode + 1) % 3;
        connectTimer();
        m_modeLabel->setText(QStringLiteral("Режим: ") + modeName());
        log(QStringLiteral("[TIMER] Новый режим: ") + modeName());
    });
    connect(flash, &QPushButton::clicked, this, [this] {
        QTimer::singleShot(300, this, [this] {
            m_canvas->stepColor(1);
            log(QStringLiteral("[TIMER] Однократный шаг"));
        });
    });
    connect(m_canvas, &ColorWidget::mouseAction, this, [this](const QString &action) {
        log(QStringLiteral("[MOUSE] %1, цвет %2").arg(action, m_canvas->color().name()));
    });
    connect(add, &QPushButton::clicked, this, &MainWindow::addButton);
    connect(clear, &QPushButton::clicked, this, &MainWindow::clearPalette);
    connect(handler, &QPushButton::clicked, this, [this] {
        m_titleHandler = !m_titleHandler;
        connectCanvas();
        log(m_titleHandler ? QStringLiteral("[CANVAS] Обработчик: заголовок")
                           : QStringLiteral("[CANVAS] Обработчик: строка состояния"));
    });
    log(QStringLiteral("[CREATE] ColorWidget, 6 базовых цветов"));
}

void MainWindow::log(const QString &message)
{
    qDebug().noquote() << message;
    m_log->appendPlainText(message);
}

QString MainWindow::modeName() const
{
    if (m_mode == 1)
        return QStringLiteral("Случайный");
    if (m_mode == 2)
        return QStringLiteral("Мигание");
    return QStringLiteral("Цикл");
}

void MainWindow::changeInterval(int delta)
{
    m_timer.setInterval(qBound(100, m_timer.interval() + delta, 5000));
    const QString text = QStringLiteral("Интервал: %1 мс").arg(m_timer.interval());
    m_interval->setText(text);
    log(QStringLiteral("[TIMER] ") + text);
}

void MainWindow::connectTimer()
{
    // Старое соединение удаляем, чтобы на один timeout был один обработчик.
    disconnect(m_timeoutConnection);
    const int mode = m_mode;
    m_timeoutConnection = connect(&m_timer, &QTimer::timeout, this, [this, mode] {
        if (mode == 0)
            m_canvas->stepColor(1);
        else if (mode == 1)
            m_canvas->randomColor();
        else
            m_canvas->blink();
        log(QStringLiteral("[TIMER] timeout, %1, %2").arg(modeName(), m_canvas->color().name()));
    });
}

void MainWindow::connectCanvas()
{
    disconnect(m_canvasConnection);
    if (m_titleHandler) {
        m_status->setText(QStringLiteral("Цвет показывается в заголовке"));
        m_canvasConnection = connect(m_canvas, &ColorWidget::colorChanged, this,
                                     [this](const QColor &color) {
            setWindowTitle(QStringLiteral("ColorSwitcher | ") + color.name());
        });
        setWindowTitle(QStringLiteral("ColorSwitcher | ") + m_canvas->color().name());
    } else {
        setWindowTitle(QStringLiteral("ColorSwitcher"));
        m_status->setText(QStringLiteral("Цвет: ") + m_canvas->color().name());
        m_canvasConnection = connect(m_canvas, &ColorWidget::colorChanged, this,
                                     [this](const QColor &color) {
            m_status->setText(QStringLiteral("Цвет: ") + color.name());
        });
    }
}

void MainWindow::addButton()
{
    const QColor color = QColor::fromHsv(QRandomGenerator::global()->bounded(360), 170, 215);
    auto *button = new PaletteButton(color, this);
    const int index = m_buttons.size();
    m_palette->addWidget(button, index / 6, index % 6);
    const auto connection = connect(button, &QPushButton::clicked, this, [this, color] {
        m_canvas->addColor(color);
        log(QStringLiteral("[DYNAMIC] Цвет добавлен в палитру: ") + color.name());
    });
    m_buttons.append({button, connection});
    log(QStringLiteral("[DYNAMIC] Создано соединение: ") + color.name());
}

void MainWindow::clearPalette()
{
    for (const auto &entry : m_buttons) {
        disconnect(entry.connection);
        m_palette->removeWidget(entry.button);
        entry.button->deleteLater();
    }
    m_buttons.clear();
    m_canvas->resetPalette();
    log(QStringLiteral("[DYNAMIC] Кнопки удалены, восстановлены базовые цвета"));
}
