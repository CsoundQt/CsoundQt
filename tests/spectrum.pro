# Unit tests for the Spectrogram FFT/window/peak helpers.
#
# Build and run:
#   mkdir build && cd build
#   qmake ../tests/spectrum.pro CONFIG+=release
#   make
#   ./test_spectrum

QT += core testlib
CONFIG += testcase console
CONFIG -= app_bundle

TEMPLATE = app
TARGET = test_spectrum

INCLUDEPATH += $$PWD/../src

HEADERS += \
    $$PWD/../src/spectrum.h

SOURCES += \
    $$PWD/../src/spectrum.cpp \
    $$PWD/test_spectrum.cpp
