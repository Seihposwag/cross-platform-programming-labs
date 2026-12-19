#ifndef FORMWINDOW_H
#define FORMWINDOW_H

#include "adaptivefield.h"
#include <QList>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QFormLayout;
class QHBoxLayout;
class QVBoxLayout;

class FormWindow : public QWidget
{
    Q_OBJECT

public:
    explicit FormWindow(QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void toggleDescriptionPolicy();
    void toggleAgePolicy();
    void dumpPolicies();
    void dumpSizes();
    void acceptForm();
    void rejectForm();

private:
    void setDensity(int margin, int spacing);
    void setupUi();

    QVBoxLayout *m_root = nullptr;
    QFormLayout *m_form = nullptr;
    QHBoxLayout *m_ageRow = nullptr;
    int m_gapIndex = 0;
    AdaptiveLineEdit *m_name = nullptr;
    AdaptiveLineEdit *m_email = nullptr;
    AdaptiveLineEdit *m_age = nullptr;
    QComboBox *m_country = nullptr;
    AdaptiveTextEdit *m_description = nullptr;
    QCheckBox *m_agree = nullptr;
    QList<QWidget *> m_fields;
};

#endif
