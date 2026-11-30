# Unit tests for the score duration estimate and the render-only end marker.
#
# Build and run:
#   mkdir build && cd build
#   qmake ../tests/scoreduration.pro CONFIG+=release
#   make
#   ./test_scoreduration

QT += core testlib
CONFIG += testcase console
CONFIG -= app_bundle

TEMPLATE = app
TARGET = test_scoreduration

# Workaround for Xcode 16+/26 clang on Apple Silicon: Qt's qyieldcpu.h calls
# __yield() without including <arm_acle.h>, which newer clang rejects with
# "implicitly declaring library function '__yield'". Include the header
# clang asks for (declares __yield), and as a fallback, silence the diagnostic.
macx {
    contains(QT_ARCH, arm64)|contains(QT_ARCH, aarch64): QMAKE_CXXFLAGS += -include arm_acle.h
    QMAKE_CXXFLAGS += -Wno-implicit-function-declaration
}

INCLUDEPATH += $$PWD/../src

HEADERS += \
    $$PWD/../src/scoreduration.h

SOURCES += \
    $$PWD/../src/scoreduration.cpp \
    $$PWD/test_scoreduration.cpp
