// Copyright (c) 2026 madalone. The screensaver as main.qml hosts it, for the real-objects tests: the app's
// ChargingScreen.qml in an asynchronous Loader, opened when it is ready and switched off when the popup has closed
// (main.qml's chargingScreenLoader). displayOffAtReady stands in for main.qml's v1.6.6 lines in the Ready handler:
// the power mode says the display is off, so the screensaver starts with displayOff set. That condition itself
// (Power.powerMode is Low_power or Suspend) is run by no test: tools/check_undock_wiring.py pins it as text (kinds
// ready-dark and ready-dark-order).
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15

Loader {
    id: host
    anchors.fill: parent
    active: false
    asynchronous: true
    source: "qrc:/components/ChargingScreen.qml"

    property bool displayOffAtReady: false
    // the popup is open (not opening, not closing)
    readonly property bool shown: item !== null && item.opened
    // the Matrix theme's MatrixRainItem, once the theme has loaded
    readonly property var rain: item !== null ? item.matrixRainRef : null

    // where the rain heads and why (MatrixRainItem::motionState()); null while there is no rain
    function state() { return host.rain ? host.rain.motionState() : null; }

    onStatusChanged: {
        if (status === Loader.Ready) {
            if (host.displayOffAtReady) item.displayOff = true;
            item.open();
        }
    }

    Connections {
        target: host.item
        ignoreUnknownSignals: true
        function onClosed() { host.active = false; }
    }
}
