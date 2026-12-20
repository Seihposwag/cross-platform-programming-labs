QT += widgets sql network
CONFIG += c++17
TARGET = HalaKittyFilms
INCLUDEPATH += src
SOURCES += $$files($$PWD/src/*.cpp, true)
HEADERS += $$files($$PWD/src/*.h, true)
RESOURCES += resources/resources.qrc

win32:LIBS += -ladvapi32

DEFINES += QT_MESSAGELOGCONTEXT
