#include "formwindow.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDebug>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QMetaEnum>
#include <QPushButton>
#include <QResizeEvent>
#include <QVBoxLayout>

FormWindow::FormWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("AdaptiveForm — анкета"));
    setupUi();
    setDensity(16, 8);
    resize(620, 400);
    qDebug() << "[INIT] AdaptiveForm";
}

void FormWindow::setupUi()
{
    m_root = new QVBoxLayout(this);
    m_root->addWidget(new QLabel(QStringLiteral("<b>Анкета</b>"), this));

    m_form = new QFormLayout;
    m_form->setContentsMargins(0, 0, 0, 0);
    m_form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    m_form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    m_root->addLayout(m_form, 1);

    m_name = new AdaptiveLineEdit(QStringLiteral("Имя"), 0, this);
    m_name->setPlaceholderText(QStringLiteral("Иван Иванов"));
    m_form->addRow(QStringLiteral("&Имя:"), m_name);

    m_email = new AdaptiveLineEdit(QStringLiteral("Email"), 0, this);
    m_email->setPlaceholderText(QStringLiteral("ivan@example.com"));
    m_form->addRow(QStringLiteral("&Email:"), m_email);

    m_age = new AdaptiveLineEdit(QStringLiteral("Возраст"), 80, this);
    m_age->setHorizontalPolicy(QSizePolicy::Fixed);
    m_age->setValidator(new QIntValidator(0, 120, m_age));
    m_ageRow = new QHBoxLayout;
    m_ageRow->addWidget(m_age);
    m_ageRow->addStretch(1);
    m_form->addRow(QStringLiteral("Возраст:"), m_ageRow);

    m_country = new QComboBox(this);
    m_country->setObjectName(QStringLiteral("Страна"));
    m_country->addItems({QStringLiteral("Россия"), QStringLiteral("Беларусь"),
                         QStringLiteral("Казахстан"), QStringLiteral("Другая")});
    m_country->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_form->addRow(QStringLiteral("&Страна:"), m_country);

    m_description = new AdaptiveTextEdit(this);
    m_description->setPlaceholderText(QStringLiteral("Расскажите о себе"));
    m_form->addRow(QStringLiteral("&Описание:"), m_description);

    m_agree = new QCheckBox(QStringLiteral("Я согласен с условиями"), this);
    m_agree->setObjectName(QStringLiteral("Согласие"));
    m_agree->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_form->addRow(QString(), m_agree);
    m_fields = {m_name, m_email, m_age, m_country, m_description, m_agree};

    // Когда описание фиксировано, свободную высоту забирает этот промежуток.
    m_gapIndex = m_root->count();
    m_root->addStretch(0);

    auto *modes = new QHBoxLayout;
    m_root->addLayout(modes);
    auto *compact = new QPushButton(QStringLiteral("Компактный"), this);
    auto *comfortable = new QPushButton(QStringLiteral("Развёрнутый"), this);
    auto *description = new QPushButton(QStringLiteral("Описание: тянуть/фикс."), this);
    auto *age = new QPushButton(QStringLiteral("Возраст: фикс./тянуть"), this);
    for (auto *button : {compact, comfortable, description, age})
        modes->addWidget(button);
    modes->addStretch();

    auto *actions = new QHBoxLayout;
    m_root->addLayout(actions);
    auto *policies = new QPushButton(QStringLiteral("Дамп политик"), this);
    auto *sizes = new QPushButton(QStringLiteral("Дамп размеров"), this);
    auto *ok = new QPushButton(QStringLiteral("ОК"), this);
    auto *cancel = new QPushButton(QStringLiteral("Отмена"), this);
    actions->addWidget(policies);
    actions->addWidget(sizes);
    actions->addStretch();
    actions->addWidget(ok);
    actions->addWidget(cancel);

    connect(compact, &QPushButton::clicked, this, [this] { setDensity(8, 4); });
    connect(comfortable, &QPushButton::clicked, this, [this] { setDensity(24, 12); });
    connect(description, &QPushButton::clicked, this, &FormWindow::toggleDescriptionPolicy);
    connect(age, &QPushButton::clicked, this, &FormWindow::toggleAgePolicy);
    connect(policies, &QPushButton::clicked, this, &FormWindow::dumpPolicies);
    connect(sizes, &QPushButton::clicked, this, &FormWindow::dumpSizes);
    connect(ok, &QPushButton::clicked, this, &FormWindow::acceptForm);
    connect(cancel, &QPushButton::clicked, this, &FormWindow::rejectForm);
}

void FormWindow::setDensity(int margin, int spacing)
{
    m_root->setContentsMargins(margin, margin, margin, margin);
    m_root->setSpacing(spacing);
    m_form->setSpacing(spacing);
    qDebug() << "[MARGIN] margins =" << margin << "spacing =" << spacing;
}

void FormWindow::toggleDescriptionPolicy()
{
    const bool expand = m_description->sizePolicy().verticalPolicy() == QSizePolicy::Fixed;
    m_description->setVerticalPolicy(expand ? QSizePolicy::Expanding : QSizePolicy::Fixed);
    m_root->setStretchFactor(m_form, expand ? 1 : 0);
    m_root->setStretch(m_gapIndex, expand ? 0 : 1);
    qDebug() << "[TOGGLE] description vertical =" << (expand ? "Expanding" : "Fixed");
}

void FormWindow::toggleAgePolicy()
{
    const bool expand = m_age->sizePolicy().horizontalPolicy() == QSizePolicy::Fixed;
    m_age->setHorizontalPolicy(expand ? QSizePolicy::Expanding : QSizePolicy::Fixed);
    m_ageRow->setStretch(0, expand ? 1 : 0);
    m_ageRow->setStretch(1, expand ? 0 : 1);
    qDebug() << "[TOGGLE] age horizontal =" << (expand ? "Expanding" : "Fixed");
}

void FormWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    qDebug() << "[RESIZE] window" << event->size();
}

void FormWindow::dumpPolicies()
{
    const auto names = QMetaEnum::fromType<QSizePolicy::Policy>();
    qDebug() << "[POLICY] horizontal / vertical";
    for (const QWidget *field : m_fields) {
        const QSizePolicy policy = field->sizePolicy();
        qDebug().noquote() << field->objectName() << names.valueToKey(policy.horizontalPolicy())
                           << names.valueToKey(policy.verticalPolicy());
    }
}

void FormWindow::dumpSizes()
{
    qDebug() << "[SIZE] cur / hint / minHint";
    for (const QWidget *field : m_fields) {
        qDebug().noquote() << field->objectName() << field->size()
                           << field->sizeHint() << field->minimumSizeHint();
    }
}

void FormWindow::acceptForm()
{
    qDebug().noquote() << "[ACTION] OK" << m_name->text() << m_email->text()
                       << m_age->text() << m_country->currentText() << m_agree->isChecked();
    close();
}

void FormWindow::rejectForm()
{
    qDebug() << "[ACTION] Cancel";
    close();
}
