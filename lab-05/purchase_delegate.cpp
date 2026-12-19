#include "purchase_delegate.h"

#include <QDebug>
#include <QLineEdit>
#include <QPainter>
#include <QStyle>

PurchaseDelegate::PurchaseDelegate(QObject *parent) : QStyledItemDelegate(parent)
{
    qDebug() << "[DELEGATE] PurchaseDelegate created";
}

QWidget *PurchaseDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                       const QModelIndex &) const
{
    qDebug() << "[EDITOR] createEditor";
    return new QLineEdit(parent);
}

void PurchaseDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *line = qobject_cast<QLineEdit *>(editor);
    if (!line)
        return;

    line->setText(index.data(Qt::EditRole).toString());
    line->selectAll();
    qDebug().noquote() << "[EDITOR] setEditorData:" << line->text();
}

void PurchaseDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                    const QModelIndex &index) const
{
    auto *line = qobject_cast<QLineEdit *>(editor);
    if (!line)
        return;

    const QString text = line->text().trimmed();
    if (text.isEmpty()) {
        qDebug() << "[EDITOR] empty value ignored";
        return;
    }
    if (model->setData(index, text, Qt::EditRole))
        qDebug().noquote() << "[EDITOR] setModelData:" << text;
}

void PurchaseDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                            const QModelIndex &) const
{
    editor->setGeometry(option.rect.adjusted(20, 1, -2, -1));
}

void PurchaseDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const
{
    painter->save();

    // Выделение занимает всю строку, включая поле для зелёного маркера.
    if (option.state & QStyle::State_Selected)
        painter->fillRect(option.rect, option.palette.brush(QPalette::Highlight));

    QStyleOptionViewItem textOption(option);
    textOption.rect.adjust(20, 0, 0, 0);
    QStyledItemDelegate::paint(painter, textOption, index);

    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor("#42b883"));
    painter->drawEllipse(QPoint(option.rect.left() + 10, option.rect.center().y()), 4, 4);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(option.palette.color(QPalette::Mid), 1));
    painter->drawRect(option.rect.adjusted(0, 0, -1, -1));
    painter->restore();

    qDebug() << "[PAINT] row" << index.row();
}
