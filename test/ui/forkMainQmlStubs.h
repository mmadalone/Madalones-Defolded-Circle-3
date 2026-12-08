// Copyright (c) 2026 madalone. Stand-ins for the modules our main.qml, and the screensaver it opens, import beyond
// Unfolded Circle's, for upstream's test programs that load the real qrc:/main.qml (test/ui/test_screen_stack.cpp,
// test/webview/test_webview_home.cpp). Those register their own stubs for upstream's modules; registerTypes() adds
// ours: ScreensaverConfig, UndockCheck and TouchSlider (main.qml), ScreenOffSync, MatrixRain and Palettes (the
// screensaver, ChargingScreen.qml with its default theme, Matrix). The stand-ins are the QML suite's (test/qml/),
// except UndockCheck's, which has none there. Q_OBJECT classes: every target that includes this header lists it and
// test/qml/MockScreensaverConfig.h, MockTouchSlider.h and MockChargingScreenHost.h among its sources (AUTOMOC).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QUrl>

#include "test/qml/MockChargingScreenHost.h"
#include "test/qml/MockScreensaverConfig.h"
#include "test/qml/MockTouchSlider.h"

namespace forkMainQmlStubs {

// src/hardware/undockCheck.h as far as main.qml uses it: the screensaver's state written through a Binding, no lift
// pending and a close it never asks for (the quick undock check is tested in test/hardware/undock_test)
class UndockCheckStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool screensaverOpen MEMBER m_screensaverOpen NOTIFY screensaverOpenChanged)
    Q_PROPERTY(bool undockPending READ undockPending NOTIFY undockPendingChanged)

 public:
    explicit UndockCheckStub(QObject *parent = nullptr) : QObject(parent) {}

    bool undockPending() const { return false; }

 signals:
    void screensaverOpenChanged();
    void undockPendingChanged();
    void closeRequested();

 private:
    bool m_screensaverOpen = false;
};

// the ScreensaverConfig stand-in of the current engine, with the production defaults (MockScreensaverConfig): one per
// engine, so that a setting a test case changes does not reach the next case, which starts with a new engine
inline QPointer<MockScreensaverConfig> s_screensaverConfig;

inline MockScreensaverConfig *screensaverConfig() {
    return s_screensaverConfig.data();
}

inline QObject *screensaverConfigInstance(QQmlEngine *, QJSEngine *) {
    s_screensaverConfig = new MockScreensaverConfig;
    return s_screensaverConfig.data();
}

// a new instance for each engine, which owns it
template <typename T>
QObject *instance(QQmlEngine *, QJSEngine *) {
    return new T;
}

// the production URIs and names (src/ui/screensaverconfig.cpp, src/hardware/hardwareController.cpp, src/main.cpp)
inline void registerTypes() {
    qmlRegisterSingletonType<MockScreensaverConfig>("ScreensaverConfig", 1, 0, "ScreensaverConfig",
                                                    &screensaverConfigInstance);
    qmlRegisterSingletonType<UndockCheckStub>("UndockCheck", 1, 0, "UndockCheck", &instance<UndockCheckStub>);
    qmlRegisterSingletonType<MockTouchSlider>("TouchSlider", 1, 0, "TouchSliderProcessor", &instance<MockTouchSlider>);
    qmlRegisterSingletonType<MockScreenOffSync>("ScreenOffSync", 1, 0, "ScreenOffSync", &instance<MockScreenOffSync>);
    qmlRegisterType<StubMatrixRain>("MatrixRain", 1, 0, "MatrixRain");
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/components/themes/Palettes.qml")), "Palettes", 1, 0,
                             "Palettes");
}

}  // namespace forkMainQmlStubs
