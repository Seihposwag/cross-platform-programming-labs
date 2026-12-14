#pragma once
#include <QtWidgets>

// Диаграмма показывает пять самых частых жанров коллекции.
class Chart : public QWidget
{
public:
    using QWidget::QWidget;

    void setCounts(QMap<QString, int> counts)
    {
        m_counts = counts;
        update();
    }

protected:
    // Длину полосы нормируем по самому популярному жанру.
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(palette().windowText().color());
        p.drawText(0, 17, "Жанры коллекции");
        auto genres = m_counts.keys();
        std::stable_sort(genres.begin(), genres.end(), [this](QString a, QString b) {
            return m_counts.value(a) > m_counts.value(b);
        });
        constexpr int LIMIT = 5, STEP = 26;
        for (int i = 0; i < genres.size() && i < LIMIT; ++i) {
            int y = 40 + i * STEP;
            int count = m_counts.value(genres[i]);
            int length = (width() - 150) * double(count) / m_counts.value(genres.first());
            p.drawText(0, y, fontMetrics().elidedText(genres[i], Qt::ElideRight, 106));
            p.drawText(width() - 30, y, QString::number(count));
            p.save();
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#ef669e"));
            p.drawRoundedRect(112, y - 9, length, 8, 4, 4);
            p.restore();
        }
    }

private:
    QMap<QString, int> m_counts;
};
