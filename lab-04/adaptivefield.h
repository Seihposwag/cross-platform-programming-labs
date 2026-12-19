#ifndef ADAPTIVEFIELD_H
#define ADAPTIVEFIELD_H

#include <QLineEdit>
#include <QPlainTextEdit>

class AdaptiveLineEdit : public QLineEdit
{
public:
    AdaptiveLineEdit(const QString &name, int preferredWidth, QWidget *parent = nullptr);
    QSize sizeHint() const override;
    void setHorizontalPolicy(QSizePolicy::Policy policy);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    int m_preferredWidth;
};

class AdaptiveTextEdit : public QPlainTextEdit
{
public:
    explicit AdaptiveTextEdit(QWidget *parent = nullptr);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    void setVerticalPolicy(QSizePolicy::Policy policy);

protected:
    void resizeEvent(QResizeEvent *event) override;
};

#endif
