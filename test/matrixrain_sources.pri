# Copyright (c) 2026 madalone. The Matrix rain's sources and headers, for the qmake projects under test/ that build
# the real item: matrixrain/, integration/, matrixrain_preview/ and screensaver_real/.
# v1.6.6: one list instead of a copy in each project. A file added under src/ui/matrixrain/ is added here, in
# remote-ui.pro, in test/matrixrain/CMakeLists.txt and in .github/workflows/tidy.yml.
# The paths are relative to the project that includes this file (qmake resolves them there), so each of them sits in
# a folder directly under test/. No DEFINES here: screensaver_real builds the item as the app does, the other three
# with MATRIX_RAIN_TESTING.
# SPDX-License-Identifier: GPL-3.0-or-later

SOURCES += \
    ../../src/ui/matrixrain.cpp \
    ../../src/ui/matrixrain/layerpipeline.cpp \
    ../../src/ui/matrixrain/layerocclusion.cpp \
    ../../src/ui/matrixrain/atlasbuilder.cpp \
    ../../src/ui/matrixrain/bindinghelper.cpp \
    ../../src/ui/matrixrain/singlelayerrenderer.cpp \
    ../../src/ui/matrixrain/inputhandler.cpp \
    ../../src/ui/rainsimulation.cpp \
    ../../src/ui/gravitydirection.cpp \
    ../../src/ui/glitchengine.cpp \
    ../../src/ui/messageengine.cpp \
    ../../src/ui/glyphatlas.cpp \
    ../../src/logging.cpp

HEADERS += \
    ../../src/ui/matrixrain.h \
    ../../src/ui/matrixrain/layerpipeline.h \
    ../../src/ui/matrixrain/layerocclusion.h \
    ../../src/ui/matrixrain/atlasbuilder.h \
    ../../src/ui/matrixrain/bindinghelper.h \
    ../../src/ui/matrixrain/singlelayerrenderer.h \
    ../../src/ui/matrixrain/inputhandler.h \
    ../../src/ui/rainsimulation.h \
    ../../src/ui/gravitydirection.h \
    ../../src/ui/glitchengine.h \
    ../../src/ui/messageengine.h \
    ../../src/ui/glyphatlas.h \
    ../../src/logging.h

INCLUDEPATH += ../../src ../..
