QT += core gui widgets
CONFIG += c++17 console
TARGET = PlatformDemo
SOURCES += main.cpp mainwindow.cpp platformservices.cpp
HEADERS += mainwindow.h platformservices.h
RESOURCES += resources.qrc
unix:!macx {
    QT += dbus
    DEFINES += USE_DBUS_NOTIFICATIONS
}
