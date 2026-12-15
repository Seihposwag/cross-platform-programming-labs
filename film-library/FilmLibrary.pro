QT += widgets sql network
CONFIG += c++17
TARGET = FilmLibrary
INCLUDEPATH += src
SOURCES += $$files($$PWD/src/*.cpp, true)
HEADERS += $$files($$PWD/src/*.h, true)
RESOURCES += resources/resources.qrc
