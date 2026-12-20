// Copyright (c) 2026 madalone. v1.6.6 — the Matrix screensaver's opening, with its real objects: what the rain is
// when the screensaver has opened, for the settings a user can have.
// - The settings reach the rain: Auto-rotate, Rotation speed and Trail bend (every value, the defaults and the old
//   default 50 included, which the rain skipped up to v1.6.5), Rain layers, Direction; and a change while it shows.
// - "Auto-rotate wins": with Auto-rotate on it opens rotating, a remembered direction or not. With Rain layers on the
//   layers, which are the rain that is drawn, head where the primary rain heads: up to v1.6.5 a remembered direction
//   stopped the rotation, and the layers then fell in the Direction setting without turning (the report of
//   2026-11-21: "the autorotate setting in the matrix theme doesn't do anything").
// - With Auto-rotate off the remembered direction shows, with Rain layers too.
// - The rain draws its katakana with the font inside the app (v1.7.0; up to v1.6.6 a file of the install bundle).
// States are read through MatrixRainItem.motionState(); a condition is waited for, no duration is measured.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtTest 1.2

import ScreensaverConfig 1.0
import TestLog 1.0

Item {
    id: root
    width: 480
    height: 850

    ScreensaverHost { id: host }

    TestCase {
        id: tc
        name: "MatrixOpening"
        when: windowShown

        // the rates the two sliders stand for (MatrixRainItem::applyAutoRotateSpeed, gravityLerpRateForBend)
        function rotationRate(speedPercent) { return 0.01 + (speedPercent - 10) * 0.001; }
        function bendRate(bendPercent) { return 0.02 + (bendPercent - 5) * 0.00768; }
        function near(a, b) { return Math.abs(a - b) < 1e-5; }

        function initTestCase() {
            TestLog.count("");   // the log counter is in place from here on
        }

        function init() {
            ScreensaverConfig.resetDefaults();
            ScreensaverConfig.theme = "matrix";
            host.displayOffAtReady = false;
        }

        // the font is loaded once per run, by the first rain of any test file
        function test_the_font_is_inside_the_app() {
            open();
            compare(TestLog.count("Failed to load CJK font"), 0);
            compare(TestLog.count('CJK font loaded: ":/fonts/NotoSansMonoCJKjp.otf"'), 1);
        }

        function cleanup() {
            if (host.item) host.item.close();
            else host.active = false;
            tryVerify(function() { return !host.active && host.item === null; }, 5000, "screensaver closed");
            wait(30);   // the Loader deletes the popup on the next turn of the event loop
        }

        // opens the screensaver and returns the rain once it has built its atlas and ticks
        function open() {
            host.active = true;
            tryVerify(function() { return host.shown; }, 10000, "screensaver open");
            tryVerify(function() { return host.rain !== null; }, 10000, "the Matrix theme's rain");
            tryVerify(function() { return host.rain.lastBuildSummary.length > 0 && host.state().ticking; }, 15000,
                      "the rain has built its atlas and ticks");
            return host.rain;
        }

        // every layer of a state: f(layer) true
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
                         "rotation " + state.rotationRate.toFixed(4), "bend " + state.bendRate.toFixed(4)];
            for (var i = 0; i < state.layers.length; ++i) {
                var l = state.layers[i];
                parts.push("layer" + i + " g" + l.gravityMode + " '" + l.direction + "' " + l.dx.toFixed(2) + ","
                           + l.dy.toFixed(2) + " bend " + l.bendRate.toFixed(4));
            }
            return parts.join("; ");
        }

        // ── the two sliders ──
        function test_rotationSpeedAndTrailBend_data() {
            var rows = [];
            var values = [ { name: "the defaults, nothing stored", speed: 0, bend: 0, wantSpeed: 30, wantBend: 13 },
                           { name: "50 and 50, the old defaults", speed: 50, bend: 50, wantSpeed: 50, wantBend: 50 },
                           { name: "75 and 80", speed: 75, bend: 80, wantSpeed: 75, wantBend: 80 },
                           { name: "the lowest, 10 and 5", speed: 10, bend: 5, wantSpeed: 10, wantBend: 5 },
                           { name: "the highest, 100 and 100", speed: 100, bend: 100, wantSpeed: 100, wantBend: 100 } ];
            for (var l = 0; l < 2; ++l) {
                for (var v = 0; v < values.length; ++v) {
                    var row = JSON.parse(JSON.stringify(values[v]));
                    row.layers = l === 1;
                    row.tag = values[v].name + (row.layers ? ", Rain layers" : "");
                    rows.push(row);
                }
            }
            return rows;
        }

        function test_rotationSpeedAndTrailBend(d) {
            ScreensaverConfig.gravityMode = true;
            ScreensaverConfig.layersEnabled = d.layers;
            if (d.speed > 0) ScreensaverConfig.autoRotateSpeed = d.speed;
            if (d.bend > 0) ScreensaverConfig.autoRotateBend = d.bend;
            compare(ScreensaverConfig.autoRotateSpeed, d.wantSpeed, "the setting, Rotation speed");
            compare(ScreensaverConfig.autoRotateBend, d.wantBend, "the setting, Trail bend");
            var rain = open();
            compare(rain.autoRotateSpeed, d.wantSpeed, "the rain's Rotation speed");
            compare(rain.autoRotateBend, d.wantBend, "the rain's Trail bend");
            var s = host.state();
            verify(near(s.rotationRate, rotationRate(d.wantSpeed)),
                   "rotation rate " + s.rotationRate + ", " + rotationRate(d.wantSpeed) + " for " + d.wantSpeed + " %");
            verify(near(s.bendRate, bendRate(d.wantBend)),
                   "bend rate " + s.bendRate + ", " + bendRate(d.wantBend) + " for " + d.wantBend + " %");
            compare(s.layersEnabled, d.layers, "Rain layers");
            if (d.layers) {
                tryVerify(function() {
                    return layersAll(host.state(), function(l) { return l.gravityMode && near(l.bendRate, bendRate(d.wantBend)); });
                }, 5000, "the layers bend at the same rate: " + describe(host.state()));
            }
        }

        function test_slidersWhileItShows() {
            ScreensaverConfig.gravityMode = true;
            ScreensaverConfig.layersEnabled = true;
            open();
            ScreensaverConfig.autoRotateSpeed = 85;
            verify(near(host.state().rotationRate, rotationRate(85)), describe(host.state()));
            ScreensaverConfig.autoRotateBend = 60;
            verify(near(host.state().bendRate, bendRate(60)), describe(host.state()));
            tryVerify(function() {
                return layersAll(host.state(), function(l) { return near(l.bendRate, bendRate(60)); });
            }, 5000, "the layers follow: " + describe(host.state()));
            // back to the values a fresh item starts with: they are applied like any other
            ScreensaverConfig.autoRotateSpeed = 30;
            ScreensaverConfig.autoRotateBend = 13;
            verify(near(host.state().rotationRate, rotationRate(30)) && near(host.state().bendRate, bendRate(13)),
                   describe(host.state()));
        }

        // ── the opening ──
        function test_opening_data() {
            var rows = [];
            var cases = [
                { name: "Auto-rotate on, a remembered direction", autoRotate: true, last: "left", want: "rotating" },
                { name: "Auto-rotate on, nothing remembered", autoRotate: true, last: "", want: "rotating" },
                { name: "Auto-rotate off, a remembered direction", autoRotate: false, last: "left", want: "held" },
                { name: "Auto-rotate off, nothing remembered", autoRotate: false, last: "", want: "direction" }
            ];
            for (var l = 0; l < 2; ++l) {
                for (var c = 0; c < cases.length; ++c) {
                    var row = JSON.parse(JSON.stringify(cases[c]));
                    row.layers = l === 1;
                    row.tag = cases[c].name + (row.layers ? ", Rain layers" : "");
                    rows.push(row);
                }
            }
            return rows;
        }

        function test_opening(d) {
            // Direction is Right in every case: neither where a rotation starts (down) nor the remembered direction
            ScreensaverConfig.direction = "right";
            ScreensaverConfig.gravityMode = d.autoRotate;
            ScreensaverConfig.autoRotateSpeed = 100;   // a full turn in about 3 s
            ScreensaverConfig.layersEnabled = d.layers;
            ScreensaverConfig.dpadPersist = true;
            ScreensaverConfig.dpadEnabled = true;
            ScreensaverConfig.lastDirection = d.last;
            open();
            if (d.want === "rotating") {
                tryVerify(function() {
                    var s = host.state();
                    return s.gravityMode && s.autoRotating && !s.heldDirection;
                }, 5000, "it rotates: " + describe(host.state()));
                // The rotation starts downwards and turns. Wait until the rain heads upwards: neither the Direction
                // (right) nor the remembered direction (left) nor the start of the rotation (down) is up.
                tryVerify(function() { return host.state().dy < -0.5; }, 30000,
                          "the rain turns: " + describe(host.state()));
                if (d.layers) {
                    // one reading: the layers head where the primary rain heads at that moment
                    tryVerify(function() {
                        var s = host.state();
                        return layersAll(s, function(l) {
                            return l.gravityMode && Math.abs(l.dx - s.dx) < 1e-4 && Math.abs(l.dy - s.dy) < 1e-4;
                        });
                    }, 5000, "the layers turn with it: " + describe(host.state()));
                }
            } else if (d.want === "held") {
                tryVerify(function() {
                    var s = host.state();
                    return s.gravityMode && s.heldDirection && !s.autoRotating && near(s.dx, -1) && near(s.dy, 0);
                }, 5000, "the remembered direction is held: " + describe(host.state()));
                if (d.layers) {
                    tryVerify(function() {
                        return layersAll(host.state(), function(l) { return l.gravityMode && near(l.dx, -1) && near(l.dy, 0); });
                    }, 5000, "by the layers too: " + describe(host.state()));
                }
            } else {
                var s = host.state();
                verify(!s.gravityMode && !s.heldDirection && !s.autoRotating && s.direction === "right"
                       && near(s.dx, 1) && near(s.dy, 0), "the Direction setting: " + describe(s));
                if (d.layers) {
                    tryVerify(function() {
                        return layersAll(host.state(), function(l) { return !l.gravityMode && l.direction === "right"; });
                    }, 5000, "the layers too: " + describe(host.state()));
                }
            }
            compare(ScreensaverConfig.lastDirection, d.last, "the remembered direction stays stored");
        }

        // The owner's settings of the report, in one sequence: Rain layers on, Auto-rotate on, a direction remembered.
        // Open: it rotates. Close, Auto-rotate off, open: the remembered direction. Auto-rotate on again: it rotates.
        function test_theReportedCase() {
            ScreensaverConfig.layersEnabled = true;
            ScreensaverConfig.gravityMode = true;
            ScreensaverConfig.autoRotateSpeed = 100;
            ScreensaverConfig.lastDirection = "left";
            // it has turned upwards, and the layers with it
            function turned() {
                var s = host.state();
                return s.autoRotating && !s.heldDirection && s.dy < -0.5 && layersAll(s, function(l) {
                    return l.gravityMode && Math.abs(l.dx - s.dx) < 1e-4 && Math.abs(l.dy - s.dy) < 1e-4;
                });
            }
            open();
            tryVerify(turned, 30000, "first opening, it rotates: " + describe(host.state()));
            cleanup();
            ScreensaverConfig.gravityMode = false;
            open();
            tryVerify(function() {
                var s = host.state();
                return s.heldDirection && !s.autoRotating && near(s.dx, -1)
                    && layersAll(s, function(l) { return l.gravityMode && near(l.dx, -1) && near(l.dy, 0); });
            }, 5000, "Auto-rotate off, the remembered direction: " + describe(host.state()));
            cleanup();
            ScreensaverConfig.gravityMode = true;
            open();
            tryVerify(turned, 30000, "Auto-rotate on again, it rotates: " + describe(host.state()));
        }

        // Direction changed while the screensaver shows (no Auto-rotate): the rain and the layers take it
        function test_directionWhileItShows() {
            ScreensaverConfig.layersEnabled = true;
            open();
            ScreensaverConfig.direction = "up-left";
            tryVerify(function() {
                var s = host.state();
                return s.direction === "up-left" && layersAll(s, function(l) { return l.direction === "up-left"; });
            }, 5000, describe(host.state()));
        }
    }
}
