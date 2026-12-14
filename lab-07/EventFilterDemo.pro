QT += widgets
CONFIG += c++17 console
CONFIG -= app_bundle
TEMPLATE = app
TARGET = EventFilterDemo
SOURCES += main.cpp digitfilter.cpp hotkeyfilter.cpp mainwindow.cpp
HEADERS += digitfilter.h hotkeyfilter.h mainwindow.h
