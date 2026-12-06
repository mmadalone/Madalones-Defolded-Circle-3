QT += testlib gui quick
CONFIG += testcase c++17 sdk_no_version_check

TARGET = test_matrixrain

DEFINES += MATRIX_RAIN_TESTING

# Fix C++ header resolution on macOS with newer SDKs + old Qt5 mkspecs
macx {
    QMAKE_CXXFLAGS += -isystem $$system(xcrun --show-sdk-path)/usr/include/c++/v1
}

SOURCES += test_matrixrain.cpp

# the rain's sources and headers, src/logging.cpp and the include paths (v1.6.6: one list for the four qmake projects
# that build the real item)
include(../matrixrain_sources.pri)
