# Unit tests for the editor code folding scanner and visibility model.
#
# Build and run:
#   mkdir build && cd build
#   qmake ../tests/codefolding.pro CONFIG+=release
#   make
#   QT_QPA_PLATFORM=offscreen ./test_codefolding

QT += core gui widgets testlib
CONFIG += testcase console
CONFIG -= app_bundle

TEMPLATE = app
TARGET = test_codefolding

INCLUDEPATH += $$PWD/../src

HEADERS += \
    $$PWD/../src/codefolding.h \
    $$PWD/../src/highlighter.h \
    $$PWD/../src/editorthemes.h

SOURCES += \
    $$PWD/../src/codefolding.cpp \
    $$PWD/../src/highlighter.cpp \
    $$PWD/../src/editorthemes.cpp \
    $$PWD/test_codefolding.cpp
