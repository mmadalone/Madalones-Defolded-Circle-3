# Copyright (c) 2026 madalone. The screensaver with its real objects (v1.6.6): the app's ChargingScreen.qml and
# MatrixTheme.qml, the real MatrixRainItem built as the app builds it (no MATRIX_RAIN_TESTING, so its settings binding
# is compiled in), the real ScreensaverConfig (with a real core::Api and Battery, as test/screensaver builds them) and
# the real InputController. The other programs test these apart: test/matrixrain and test/integration build the item
# with MATRIX_RAIN_TESTING and no settings object, test/qml runs the QML with a stub rain and a mock of the settings.
# The faults of the Auto-rotate report of 2026-11-21 lived between them.
# SPDX-License-Identifier: GPL-3.0-or-later

QT += qml quick qmltest testlib network websockets gui
CONFIG += testcase c++17 sdk_no_version_check
TARGET = test_screensaver_real

# QUICK_TEST_SOURCE_DIR — a generated header, avoiding shell/moc quoting issues with spaces in the path
# (same pattern as test/qml and test/integration)
TESTDIR_CONTENT = "$${LITERAL_HASH}define QUICK_TEST_SOURCE_DIR \"$$PWD\""
write_file($$OUT_PWD/testdir.h, TESTDIR_CONTENT)
INCLUDEPATH += $$OUT_PWD ../../3rd-party/QR-Code-generator/cpp/

# Fix C++ header resolution on macOS with newer SDKs + old Qt5 mkspecs
macx {
    QMAKE_CXXFLAGS += -isystem $$system(xcrun --show-sdk-path)/usr/include/c++/v1
}

# the rain's sources and headers (and src/logging.cpp)
include(../matrixrain_sources.pri)

# the settings object with what it needs (upstream testBattery's source list, test/hardware/CMakeLists.txt) and the
# input controller
SOURCES += \
    tst_screensaver_real_main.cpp \
    ../../src/ui/screensaverconfig.cpp \
    ../../src/system/battery.cpp \
    ../../src/core/core.cpp \
    ../../src/ui/notification.cpp \
    ../../src/util.cpp \
    ../../src/ui/inputController.cpp \
    ../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp

# enums.h and hardwareModel.h are header only and need moc; the mocks are the QML suite's (test/qml)
HEADERS += \
    ../../src/ui/screensaverconfig.h \
    ../../src/system/battery.h \
    ../../src/core/core.h \
    ../../src/core/enums.h \
    ../../src/ui/notification.h \
    ../../src/util.h \
    ../../src/ui/inputController.h \
    ../../src/hardware/hardwareModel.h \
    ../qml/MockHaptic.h \
    ../qml/MockSignalStrength.h \
    ../qml/MockBattery.h \
    ../qml/MockWifi.h \
    ../qml/MockEntityController.h \
    ../qml/MockConfig.h \
    ../qml/MockTouchSlider.h \
    ../qml/MockChargingScreenHost.h \
    ../qml/SharedContextMocks.h

# the app's QML and images, and the rain's katakana font (without it every rain logs a warning)
RESOURCES += ../../resources/qrc/main.qrc \
             ../../resources/qrc/images.qrc \
             ../../resources/qrc/fork-assets.qrc
