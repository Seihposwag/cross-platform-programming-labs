QT += widgets
CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = ShapeEditor
TEMPLATE = app
SOURCES += main.cpp drawingcanvas.cpp mainwindow.cpp
HEADERS += shape.h drawingcanvas.h mainwindow.h
