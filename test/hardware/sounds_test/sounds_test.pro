# Copyright (c) 2026 madalone. Unit tests for the sounds inside the app (v1.7.0): SoundEffects finds and loads every one
# of them from resources/qrc/fork-assets.qrc, the resource file the app is built with.
# SPDX-License-Identifier: GPL-3.0-or-later

QT += testlib core gui network qml multimedia
CONFIG += testcase c++17 console sdk_no_version_check
CONFIG -= app_bundle

TARGET = test_sounds

macx {
    QMAKE_CXXFLAGS += -isystem $$system(xcrun --show-sdk-path)/usr/include/c++/v1
}

SOURCES += \
    test_sounds.cpp \
    ../../../src/ui/soundEffects.cpp \
    ../../../src/logging.cpp

HEADERS += \
    ../../../src/ui/soundEffects.h \
    ../../../src/hardware/hardwareModel.h \
    ../../../src/logging.h

RESOURCES += ../../../resources/qrc/fork-assets.qrc

INCLUDEPATH += . .. ../../.. ../../../src
