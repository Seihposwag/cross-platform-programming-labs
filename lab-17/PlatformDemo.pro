QT += core gui widgets
CONFIG += c++17 console
TARGET = PlatformDemo
SOURCES += main.cpp mainwindow.cpp platformservices.cpp
HEADERS += check.h mainwindow.h platformservices.h
RESOURCES += resources.qrc
unix:!macx {
    QT += dbus
    DEFINES += USE_DBUS_NOTIFICATIONS
}
