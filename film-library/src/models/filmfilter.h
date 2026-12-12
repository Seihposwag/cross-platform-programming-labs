#pragma once
#include "storage/library.h"

// Поиск по русским названиям без учёта регистра, включая букву Ё.
class FilmFilter : public QSortFilterProxyModel
{
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    void search(QString text, QString genre, QString status)
    {
        m_text = text.trimmed();
        m_genre = genre;
        m_status = status;
        invalidate();
    }

protected:
    bool filterAcceptsRow(int row, const QModelIndex &) const override
    {
        auto field = [this, row](int column) {
            return sourceModel()->index(row, column).data().toString();
        };
        return field(Library::Title).contains(m_text, Qt::CaseInsensitive)
            && (m_genre.isEmpty() || field(Library::Genre) == m_genre)
            && (m_status.isEmpty() || field(Library::Status) == m_status);
    }

private:
    QString m_text, m_genre, m_status;
};
