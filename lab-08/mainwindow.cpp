#include "mainwindow.h"
#include "spinner.h"
#include "overlays.h"
#include <QComboBox>
#include <QDebug>
#include <QFrame>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QParallelAnimationGroup>
#include <QPlainTextEdit>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSequentialAnimationGroup>
#include <QVBoxLayout>

MainWindow::MainWindow()
{
    setWindowTitle(QStringLiteral("AnimationDemo — анимации свойств"));
    resize(760, 560);
    auto *layout = new QVBoxLayout(this);
    m_stage = new QFrame(this);
    m_stage->setFixedHeight(260);
    m_stage->setStyleSheet("QFrame {background:#f5f6fa;border-radius:6px;}");
    layout->addWidget(m_stage);
    m_box = new QWidget(m_stage);
    m_box->setObjectName("box");
    m_box->setStyleSheet("background:#e67e22;border-radius:8px;");
    m_box->setGeometry(20, 20, 90, 90);
    m_spinner = new SpinnerWidget(m_stage);
    m_spinner->setObjectName("spinner");
    m_note = new NotificationWidget(this);
    m_dialog = new FadeDialog(this);
    auto *row = new QHBoxLayout;
    layout->addLayout(row);
    auto *spin = new QPushButton(QStringLiteral("Спиннер: старт/стоп"), this);
    auto *color = new QPushButton(QStringLiteral("Цвет спиннера"), this);
    auto *geom = new QPushButton(QStringLiteral("Геометрия бокса"), this);
    m_easing = new QComboBox(this);
    m_easing->addItems({"Linear", "InOutQuad", "OutBounce", "OutElastic"});
    m_easing->setCurrentIndex(1);
    row->addWidget(spin);
    row->addWidget(color);
    row->addWidget(geom);
    row->addWidget(m_easing);
    auto *row2 = new QHBoxLayout;
    layout->addLayout(row2);
    auto *group = new QPushButton(QStringLiteral("Группа (par+seq+pause)"), this);
    auto *dialog = new QPushButton(QStringLiteral("Диалог (fade)"), this);
    auto *note = new QPushButton(QStringLiteral("Уведомление (slide)"), this);
    row2->addWidget(group);
    row2->addWidget(dialog);
    row2->addWidget(note);
    auto *probe = new QLineEdit(this);
    probe->setPlaceholderText(QStringLiteral("Введите текст во время анимации"));
    layout->addWidget(probe);
    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    layout->addWidget(m_log);
    connect(spin, &QPushButton::clicked, this, [this] {
        m_spinner->toggle();
        log(m_spinner->spinning() ? "[SPIN] start + fade in" : "[SPIN] stop + fade out");
    });
    connect(color, &QPushButton::clicked, this, [this] {
        auto *animation = new QPropertyAnimation(m_spinner, "spinColor", this);
        QColor target = m_spinner->spinColor() == QColor("#e74c3c") ? QColor("#3498db") : QColor("#e74c3c");
        animation->setDuration(800);
        animation->setEndValue(target);
        animation->setEasingCurve(QEasingCurve::InOutQuad);
        animation->start(QAbstractAnimation::DeleteWhenStopped);
        log("[COLOR] " + target.name());
    });
    connect(geom, &QPushButton::clicked, this, &MainWindow::geometryDemo);
    connect(group, &QPushButton::clicked, this, &MainWindow::groupDemo);
    connect(dialog, &QPushButton::clicked, this, [this] { m_dialog->showAnimated(); log("[DIALOG] fade in"); });
    connect(note, &QPushButton::clicked, this, [this] { m_note->showAnimated(); log("[NOTIFY] slide + pause + fade"); });
    log(QStringLiteral("Готово. Анимации работают в цикле событий."));
}
void MainWindow::resizeEvent(QResizeEvent *)
{
    m_spinner->move(m_stage->width()/2-48, m_stage->height()/2-48);
}
void MainWindow::log(const QString &message)
{
    m_log->appendPlainText(message);
    qDebug().noquote() << message;
}
void MainWindow::geometryDemo()
{
    if (m_boxAnimation)
        return;
    m_alternate = !m_alternate;
    const QEasingCurve::Type curves[] = {QEasingCurve::Linear, QEasingCurve::InOutQuad, QEasingCurve::OutBounce, QEasingCurve::OutElastic};
    auto *animation = new QPropertyAnimation(m_box, "geometry", this);
    animation->setEndValue(m_alternate ? QRect(210, 115, 130, 130) : QRect(20, 20, 90, 90));
    animation->setDuration(900);
    animation->setEasingCurve(curves[m_easing->currentIndex()]);
    m_boxAnimation = animation;
    connect(animation, &QPropertyAnimation::finished, this, [this] { m_boxAnimation = nullptr; });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
    log("[GEOM] easing=" + m_easing->currentText());
}
void MainWindow::groupDemo()
{
    if (m_boxAnimation)
        return;
    auto *sequence = new QSequentialAnimationGroup(this);
    for (int i = 0; i < 2; ++i) {
        auto *parallel = new QParallelAnimationGroup;
        auto *position = new QPropertyAnimation(m_box, "pos");
        auto *size = new QPropertyAnimation(m_box, "size");
        position->setEndValue(i == 0 ? QPoint(210, 115) : QPoint(20, 20));
        size->setEndValue(i == 0 ? QSize(65, 65) : QSize(90, 90));
        position->setDuration(700);
        size->setDuration(700);
        parallel->addAnimation(position);
        parallel->addAnimation(size);
        sequence->addAnimation(parallel);
        if (i == 0)
            sequence->addPause(500);
    }
    m_boxAnimation = sequence;
    connect(sequence, &QSequentialAnimationGroup::finished, this, [this] {
        m_boxAnimation = nullptr;
        m_alternate = false;
        log("[GROUP] finished");
    });
    sequence->start(QAbstractAnimation::DeleteWhenStopped);
    log("[GROUP] parallel + pause + parallel");
}
