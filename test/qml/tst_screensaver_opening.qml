// Copyright (c) 2026 madalone. v1.6.6 — what the screensaver's theme is handed when it opens.
// - The remembered direction, on Matrix, only while Auto-rotate is off ("Auto-rotate wins"): handed to the rain it is
//   a held direction, which stops the rotation until OK is pressed twice. Up to v1.6.5 it was handed over whatever
//   Auto-rotate said, and a screensaver with both settings on never rotated.
// - The display-off state. Since v1.6.6 main.qml sets displayOff on a screensaver that gets ready while the power
//   mode is Low_power or Suspend, before it opens it (the Loader's Ready handler). No test runs that condition:
//   tools/check_undock_wiring.py pins it as text (kinds ready-dark and ready-dark-order), and displayOffAtReady
//   stands in for it here. What is tested is the part main.qml relies on, which v1.6.5 had too: a ChargingScreen
//   handed displayOff before open() hands it to its theme, nothing takes it back, and the wake clears it.
// Runs the REAL ChargingScreen.qml and MatrixTheme.qml, loaded asynchronously like main.qml's chargingScreenLoader,
// with the MatrixRain stub that records what it is told (MockChargingScreenHost.h). The decision is
// ScreensaverConfig.directionToRestore() (src/ui/screensaverInputPolicy.h; the mock asks the same header). The real
// rain, with the real settings object, is in test/screensaver_real.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtTest 1.2

import ScreensaverConfig 1.0

Item {
    id: root
    width: 480
    height: 850

    // like main.qml's chargingScreenLoader: asynchronous, open when loaded, switched off when the popup has closed.
    // displayOffAtReady stands in for main.qml's v1.6.6 condition in the Ready handler (the power mode says "display
    // off"); that condition itself is not run here (see the top of the file).
    Loader {
        id: ssLoader
        anchors.fill: parent
        active: false
        asynchronous: true
        source: "qrc:/components/ChargingScreen.qml"
        property bool displayOffAtReady: false
        onStatusChanged: {
            if (status === Loader.Ready) {
                if (displayOffAtReady) item.displayOff = true;
                item.open();
            }
        }

        Connections {
            target: ssLoader.item
            ignoreUnknownSignals: true
            function onClosed() { ssLoader.active = false; }
        }
    }

    TestCase {
        id: tc
        name: "ScreensaverOpening"
        when: windowShown

        function openScreensaver(theme) {
            ScreensaverConfig.theme = theme;
            ssLoader.active = true;
            tryVerify(function() { return ssLoader.item !== null && ssLoader.item.opened; }, 5000, "screensaver open");
        }

        function rain() {
            tryVerify(function() { return ssLoader.item.matrixRainRef !== null; }, 5000, "the MatrixRain stub is loaded");
            return ssLoader.item.matrixRainRef;
        }

        function inputs(calls) {
            var out = [];
            for (var i = 0; i < calls.length; ++i) {
                if (calls[i].indexOf("input:") === 0) out.push(calls[i].substring(6));
            }
            return out;
        }

        function init() {
            ScreensaverConfig.resetDefaults();
            ScreensaverConfig.lastDirection = "";
            ssLoader.displayOffAtReady = false;
        }

        function cleanup() {
            if (ssLoader.item) ssLoader.item.close();
            else ssLoader.active = false;
            tryVerify(function() { return !ssLoader.active; }, 3000, "screensaver closed");
            wait(30);   // the Loader deletes the popup on the next turn of the event loop
        }

        function test_rememberedDirection_data() {
            return [
                { tag: "Auto-rotate off: the remembered direction", autoRotate: false, remember: true, dpad: true,
                  touch: false, last: "left", handed: ["left"] },
                { tag: "Auto-rotate off, Touch directions", autoRotate: false, remember: true, dpad: false,
                  touch: true, last: "up-right", handed: ["up-right"] },
                { tag: "Auto-rotate on: none, it opens rotating", autoRotate: true, remember: true, dpad: true,
                  touch: false, last: "left", handed: [] },
                { tag: "Auto-rotate on, both ways to steer", autoRotate: true, remember: true, dpad: true,
                  touch: true, last: "up", handed: [] },
                { tag: "Auto-rotate off, nothing remembered", autoRotate: false, remember: true, dpad: true,
                  touch: false, last: "", handed: [] },
                { tag: "Auto-rotate off, Remember direction off", autoRotate: false, remember: false, dpad: true,
                  touch: false, last: "left", handed: [] }
            ];
        }

        function test_rememberedDirection(d) {
            ScreensaverConfig.gravityMode = d.autoRotate;
            ScreensaverConfig.dpadPersist = d.remember;
            ScreensaverConfig.dpadEnabled = d.dpad;
            ScreensaverConfig.tapDirection = d.touch;
            ScreensaverConfig.lastDirection = d.last;
            openScreensaver("matrix");
            var r = rain();
            wait(100);
            compare(JSON.stringify(inputs(r.calls)), JSON.stringify(d.handed), "handed to the rain at the opening");
            // the rain's Auto-rotate switch (MatrixTheme's localGravity): on only for the setting or a held direction
            compare(r.gravityMode, d.autoRotate || d.handed.length > 0, "gravity mode");
            // whatever was handed over, the stored direction stays for the next opening
            compare(ScreensaverConfig.lastDirection, d.last, "the stored direction");
        }

        // with Auto-rotate on the stored direction is kept, and used again once Auto-rotate is off
        function test_rememberedDirection_comesBackWhenAutoRotateIsOff() {
            ScreensaverConfig.dpadPersist = true;
            ScreensaverConfig.dpadEnabled = true;
            ScreensaverConfig.lastDirection = "right";
            ScreensaverConfig.gravityMode = true;
            openScreensaver("matrix");
            compare(JSON.stringify(inputs(rain().calls)), "[]", "Auto-rotate on");
            ssLoader.item.close();
            tryVerify(function() { return !ssLoader.active && ssLoader.item === null; }, 3000, "closed");
            wait(30);
            ScreensaverConfig.gravityMode = false;
            openScreensaver("matrix");
            compare(JSON.stringify(inputs(rain().calls)), JSON.stringify(["right"]), "Auto-rotate off again");
        }

        // a screensaver handed displayOff before it opens: the theme has it too, keeps it, and loses it at the wake
        function test_readyWhileTheDisplayIsOff_data() {
            return [ { tag: "matrix", theme: "matrix" }, { tag: "starfield", theme: "starfield" },
                     { tag: "minimal", theme: "minimal" }, { tag: "analog", theme: "analog" },
                     { tag: "tvstatic", theme: "tvstatic" } ];
        }

        function themeItem() {
            if (!ssLoader.item || !ssLoader.item.contentItem) return null;
            var kids = ssLoader.item.contentItem.children;
            for (var i = 0; i < kids.length; ++i) {
                var k = kids[i];
                if (k.item !== undefined && k.item !== null && k.item.hasOwnProperty("isClosing")) return k.item;
            }
            return null;
        }

        function test_readyWhileTheDisplayIsOff(d) {
            ssLoader.displayOffAtReady = true;
            openScreensaver(d.theme);
            tryVerify(function() { return themeItem() !== null; }, 5000, "theme loaded");
            var theme = themeItem();
            compare(ssLoader.item.displayOff, true, "the popup");
            compare(theme.displayOff, true, "the theme");
            if (d.theme === "matrix") compare(rain().displayOff, true, "the rain");
            wait(300);
            compare(ssLoader.item.displayOff, true, "the popup, later");
            compare(theme.displayOff, true, "the theme, later");
            verify(ssLoader.item.opened, "and it is open");
            // the wake: main.qml clears it, the theme follows
            ssLoader.item.displayOff = false;
            compare(theme.displayOff, false, "the theme after the wake");
            if (d.theme === "matrix") compare(rain().displayOff, false, "the rain after the wake");
        }

        // the control: ready with the display on, nothing is set
        function test_readyWithTheDisplayOn() {
            openScreensaver("matrix");
            compare(ssLoader.item.displayOff, false, "the popup");
            compare(rain().displayOff, false, "the rain");
        }
    }
}
