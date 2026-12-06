// Copyright (c) 2026 madalone. v1.6.6 — steering the Matrix rain and coming back, with the real objects: the
// remote's keys through the real InputController and ChargingScreen.qml to the real MatrixRainItem.
// - An arrow holds a direction; OK twice gives the rain back: to the rotation with Auto-rotate on, to the Direction
//   setting without it, and with Rain layers on the layers come back with the primary rain. Up to v1.6.5 the layers
//   came back to a direction of their own after a direction that was held from the opening.
// - A direction taken while the display is off, then OK twice: Auto-rotate comes back (up to v1.6.5 it stayed off for
//   the rest of the showing).
// - A tap starts streams at the tapped spot ("Stream spawn"; up to v1.6.5 it started none).
// States are read through MatrixRainItem.motionState(); a condition is waited for, no duration is measured.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtTest 1.2

import ScreensaverConfig 1.0

Item {
    id: root
    width: 480
    height: 850

    ScreensaverHost { id: host }

    TestCase {
        id: tc
        name: "MatrixSteering"
        when: windowShown

        function near(a, b) { return Math.abs(a - b) < 1e-5; }

        function init() {
            ScreensaverConfig.resetDefaults();
            ScreensaverConfig.theme = "matrix";
            host.displayOffAtReady = false;
        }

        function cleanup() {
            if (host.item) host.item.close();
            else host.active = false;
            tryVerify(function() { return !host.active && host.item === null; }, 5000, "screensaver closed");
            wait(30);   // the Loader deletes the popup on the next turn of the event loop
        }

        function open() {
            host.active = true;
            tryVerify(function() { return host.shown; }, 10000, "screensaver open");
            tryVerify(function() { return host.rain !== null; }, 10000, "the Matrix theme's rain");
            tryVerify(function() { return host.rain.lastBuildSummary.length > 0 && host.state().ticking; }, 15000,
                      "the rain has built its atlas and ticks");
        }

        function layersAll(state, f) {
            if (state.layers.length !== 3) return false;
            for (var i = 0; i < 3; ++i) {
                if (!f(state.layers[i])) return false;
            }
            return true;
        }

        function describe(state) {
            var parts = ["gravity " + state.gravityMode, "rotating " + state.autoRotating, "held " + state.heldDirection,
                         "direction '" + state.direction + "'", "target " + state.dx.toFixed(2) + "," + state.dy.toFixed(2),
                         "tap streams " + state.tapStreams];
            for (var i = 0; i < state.layers.length; ++i) {
                var l = state.layers[i];
                parts.push("layer" + i + " g" + l.gravityMode + " '" + l.direction + "' " + l.dx.toFixed(2) + ","
                           + l.dy.toFixed(2));
            }
            return parts.join("; ");
        }

        // a key as the keypad sends it: the press, then the release
        function tapKey(key) {
            ui.inputController.pressKey(key, false);
            ui.inputController.releaseKey(key);
        }

        // OK twice: the second press within the double-press window
        function okTwice() {
            tapKey("DPAD_MIDDLE");
            tapKey("DPAD_MIDDLE");
        }

        // the rain holds (dx, dy), and the layers with it
        function holds(dx, dy, layers) {
            var s = host.state();
            if (!(s.gravityMode && s.heldDirection && !s.autoRotating && near(s.dx, dx) && near(s.dy, dy))) return false;
            return !layers || layersAll(s, function(l) { return l.gravityMode && near(l.dx, dx) && near(l.dy, dy); });
        }

        function test_arrowThenOkTwice_data() {
            var rows = [];
            for (var a = 0; a < 2; ++a) {
                for (var l = 0; l < 2; ++l) {
                    rows.push({ tag: (a ? "Auto-rotate on" : "Auto-rotate off") + (l ? ", Rain layers" : ""),
                                autoRotate: a === 1, layers: l === 1 });
                }
            }
            return rows;
        }

        function test_arrowThenOkTwice(d) {
            ScreensaverConfig.direction = "left";
            ScreensaverConfig.gravityMode = d.autoRotate;
            ScreensaverConfig.autoRotateSpeed = 100;
            ScreensaverConfig.layersEnabled = d.layers;
            open();
            if (d.autoRotate) {
                tryVerify(function() { return host.state().autoRotating; }, 5000, "rotating: " + describe(host.state()));
            }

            tapKey("DPAD_UP");
            tryVerify(function() { return holds(0, -1, d.layers); }, 5000, "UP is held: " + describe(host.state()));
            compare(ScreensaverConfig.lastDirection, "up", "and remembered");
            tapKey("DPAD_RIGHT");
            tryVerify(function() { return holds(1, 0, d.layers); }, 5000, "then RIGHT: " + describe(host.state()));
            verify(host.shown, "the screensaver stays open");

            okTwice();
            if (d.autoRotate) {
                tryVerify(function() {
                    var s = host.state();
                    return s.gravityMode && !s.heldDirection && s.autoRotating;
                }, 5000, "OK twice: it rotates again: " + describe(host.state()));
                // and it goes on turning: the target leaves the direction that was held
                tryVerify(function() {
                    var s = host.state();
                    if (near(s.dx, 1) && near(s.dy, 0)) return false;
                    return !d.layers || layersAll(s, function(l) {
                        return l.gravityMode && Math.abs(l.dx - s.dx) < 1e-4 && Math.abs(l.dy - s.dy) < 1e-4;
                    });
                }, 10000, "and turns: " + describe(host.state()));
            } else {
                tryVerify(function() {
                    var s = host.state();
                    if (s.gravityMode || s.heldDirection || s.autoRotating || s.direction !== "left") return false;
                    return !d.layers || layersAll(s, function(l) { return !l.gravityMode && l.direction === "left"; });
                }, 5000, "OK twice: back on the Direction setting: " + describe(host.state()));
            }
            compare(ScreensaverConfig.lastDirection, "", "the remembered direction is forgotten");
            verify(host.shown, "the screensaver stays open");
        }

        // The direction is held from the opening on (the remembered one), before the first frame has synced the
        // layers; then OK twice. Up to v1.6.5 the layers then fell down, whatever the Direction setting.
        function test_okTwiceAfterARememberedDirection_data() {
            return [ { tag: "single layer", layers: false }, { tag: "Rain layers", layers: true } ];
        }

        function test_okTwiceAfterARememberedDirection(d) {
            ScreensaverConfig.direction = "up-left";
            ScreensaverConfig.layersEnabled = d.layers;
            ScreensaverConfig.lastDirection = "right";
            open();
            tryVerify(function() { return holds(1, 0, d.layers); }, 5000, "held from the opening: " + describe(host.state()));
            okTwice();
            tryVerify(function() {
                var s = host.state();
                if (s.gravityMode || s.heldDirection || s.direction !== "up-left") return false;
                return !d.layers || layersAll(s, function(l) {
                    return !l.gravityMode && l.direction === "up-left" && near(l.dx, -1) && near(l.dy, -1);
                });
            }, 5000, "back on the Direction setting: " + describe(host.state()));
        }

        // a direction taken while the display is off (the screensaver has its displayOff set), then OK twice
        function test_arrowInTheDarkThenOkTwice_data() {
            return [ { tag: "single layer", layers: false }, { tag: "Rain layers", layers: true } ];
        }

        function test_arrowInTheDarkThenOkTwice(d) {
            ScreensaverConfig.gravityMode = true;
            ScreensaverConfig.autoRotateSpeed = 100;
            ScreensaverConfig.layersEnabled = d.layers;
            open();
            tryVerify(function() { return host.state().autoRotating; }, 5000, "rotating: " + describe(host.state()));
            host.item.displayOff = true;
            var dark = host.state();
            verify(dark.displayOff && !dark.ticking && !dark.autoRotating, "dark: nothing runs: " + describe(dark));
            tapKey("DPAD_RIGHT");
            verify(holds(1, 0, d.layers), "RIGHT is held: " + describe(host.state()));
            host.item.displayOff = false;
            verify(holds(1, 0, d.layers), "and still after the wake: " + describe(host.state()));
            okTwice();
            tryVerify(function() {
                var s = host.state();
                return s.gravityMode && !s.heldDirection && s.autoRotating;
            }, 5000, "OK twice: Auto-rotate is back: " + describe(host.state()));
        }

        // "Stream spawn": a tap starts streams of its own at the tapped spot. Only that tap effect is on here.
        function test_tapStartsStreams_data() {
            return [ { tag: "single layer", layers: false }, { tag: "Rain layers", layers: true },
                     { tag: "Auto-rotate", layers: false, autoRotate: true } ];
        }

        function test_tapStartsStreams(d) {
            ScreensaverConfig.layersEnabled = d.layers;
            ScreensaverConfig.gravityMode = d.autoRotate === true;
            ScreensaverConfig.tapBurst = false;
            ScreensaverConfig.tapFlash = false;
            ScreensaverConfig.tapScramble = false;
            ScreensaverConfig.tapMessage = false;
            ScreensaverConfig.tapSquareBurst = false;
            ScreensaverConfig.tapRipple = false;
            ScreensaverConfig.tapWipe = false;
            ScreensaverConfig.tapRandomize = false;
            verify(ScreensaverConfig.tapSpawn, "Stream spawn is on by default");
            open();
            compare(host.state().tapStreams, 0, "none before the tap");
            // a lone tap: its effects come when the double-tap window has passed without a second tap
            mouseClick(host.item.contentItem, 240, 425);
            // "Spawn count" 6: 5 to 8 streams
            tryVerify(function() { var n = host.state().tapStreams; return n >= 5 && n <= 8; }, 5000,
                      "the tap's streams: " + describe(host.state()));
            verify(host.shown, "the screensaver stays open");
            // they leave the screen and are gone; the rain goes on
            tryVerify(function() { return host.state().tapStreams === 0; }, 30000,
                      "they are gone when they have left the screen: " + describe(host.state()));
            verify(host.state().ticking, "the rain goes on");
        }
    }
}
