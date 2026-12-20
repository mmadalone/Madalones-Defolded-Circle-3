QT += gui quick qml
CONFIG += c++17 sdk_no_version_check

TARGET = matrixrain_preview

DEFINES += MATRIX_RAIN_TESTING

macx {
    QMAKE_CXXFLAGS += -isystem $$system(xcrun --show-sdk-path)/usr/include/c++/v1
}

SOURCES += main.cpp

# the rain's sources and headers, src/logging.cpp and the include paths (v1.6.6: one list for the four qmake projects
# that build the real item)
include(../matrixrain_sources.pri)

RESOURCES += preview.qrc ../../resources/qrc/fork-assets.qrc
