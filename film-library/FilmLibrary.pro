QT += widgets
CONFIG += c++17 cmdline console
CONFIG -= app_bundle
TARGET = FilmLibrary
TEMPLATE = app

SOURCES += src/main.cpp src/core/catalog.cpp src/console.cpp src/windows/mainwindow.cpp src/storage/filmstorage.cpp
HEADERS += src/core/catalog.h src/console.h src/windows/mainwindow.h src/storage/filmstorage.h
INCLUDEPATH += $$quote($$PWD/src)
