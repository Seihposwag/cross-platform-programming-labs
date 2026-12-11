#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMetaObject>
#include <QTimer>
#include <QVector>
#include <QWidget>

class ColorWidget;
class PaletteButton;
class QLabel;
class QGridLayout;
class QPlainTextEdit;

class MainWindow : public QWidget
{
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void connectTimer();
    void connectCanvas();
    void changeInterval(int delta);
    void addButton();
    void clearPalette();
    void log(const QString &message);
    QString modeName() const;

    struct DynamicButton {
        PaletteButton *button;
        QMetaObject::Connection connection;
    };

    ColorWidget *m_canvas = nullptr;
    QLabel *m_interval = nullptr;
    QLabel *m_modeLabel = nullptr;
    QLabel *m_status = nullptr;
    QGridLayout *m_palette = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QTimer m_timer;
    QMetaObject::Connection m_timeoutConnection;
    QMetaObject::Connection m_canvasConnection;
    QVector<DynamicButton> m_buttons;
    int m_mode = 0;
    bool m_titleHandler = false;
};

#endif
