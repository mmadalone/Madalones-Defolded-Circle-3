QT += qml quick qmltest testlib gui
CONFIG += testcase c++17 sdk_no_version_check
TARGET = test_integration
DEFINES += MATRIX_RAIN_TESTING

macx {
    QMAKE_CXXFLAGS += -isystem $$system(xcrun --show-sdk-path)/usr/include/c++/v1
}

# Generate testdir.h for path with spaces (same pattern as qml tests)
TESTDIR_CONTENT = "$${LITERAL_HASH}define QUICK_TEST_SOURCE_DIR \"$$PWD\""
write_file($$OUT_PWD/testdir.h, TESTDIR_CONTENT)
INCLUDEPATH += $$OUT_PWD

SOURCES += tst_integration_main.cpp

# the rain's sources and headers, src/logging.cpp and the include paths (v1.6.6: one list for the four qmake projects
# that build the real item)
include(../matrixrain_sources.pri)
