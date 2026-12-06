QT += qml quick qmltest testlib
CONFIG += testcase c++17 sdk_no_version_check
TARGET = test_qml

# QUICK_TEST_SOURCE_DIR — use write_file to generate a header, avoiding
# shell/moc quoting issues with spaces in the path.
TESTDIR_CONTENT = "$${LITERAL_HASH}define QUICK_TEST_SOURCE_DIR \"$$PWD\""
write_file($$OUT_PWD/testdir.h, TESTDIR_CONTENT)
INCLUDEPATH += $$OUT_PWD

# Fix C++ header resolution on macOS with newer SDKs + old Qt5 mkspecs
macx {
    QMAKE_CXXFLAGS += -isystem $$system(xcrun --show-sdk-path)/usr/include/c++/v1
}

# ui.inputController is the real uc::ui::InputController (v1.6.5): the QML under test calls the controller
# the app has, and the screensaver's key tests go through its routing. enums.h and hardwareModel.h are header
# only and need moc.
SOURCES += tst_qml_main.cpp ../../src/ui/inputController.cpp ../../src/logging.cpp
HEADERS += ../../src/ui/inputController.h ../../src/core/enums.h ../../src/hardware/hardwareModel.h
HEADERS += MockScreensaverConfig.h MockHaptic.h \
           MockSignalStrength.h MockBattery.h MockWifi.h \
           MockEntityController.h MockConfig.h MockTouchSlider.h MockChargingScreenHost.h \
           SharedContextMocks.h

# Pull in the project QRC so Components.Switch, Components.Slider etc. resolve.
# images.qrc bundles loader_small.png + others — without it, a component's
# Image source warns "Cannot open: qrc:/images/loader_small.png" during tests (e.g. TitleStatus's spinner).
RESOURCES += ../../resources/qrc/main.qrc \
             ../../resources/qrc/images.qrc

INCLUDEPATH += ../../src ../..
