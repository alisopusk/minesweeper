TARGET = minesweeper
TEMPLATE = app

CONFIG += c++17 strict_c++
QT += core gui widgets

SOURCES += \
    src/main.cpp \
    src/minesweepergame.cpp \
    src/mainwindow.cpp \
    src/settingsdialog.cpp

HEADERS += \
    include/minesweepergame.h \
    include/mainwindow.h \
    include/settingsdialog.h

INCLUDEPATH += include/
DEPENDPATH += include/
RESOURCES += resources.qrc

