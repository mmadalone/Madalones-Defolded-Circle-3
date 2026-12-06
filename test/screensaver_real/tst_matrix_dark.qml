// Copyright (c) 2026 madalone. v1.6.6 — the Matrix screensaver and the display-off state, with the real objects.
// - A screensaver that is handed displayOff before it opens (what main.qml does since v1.6.6 when it gets ready
//   while the display is off): the rain neither ticks nor rotates in the dark, its start-up retry does not take the
//   stopped tick timer for a failed start (v1.6.5's rain did: handed displayOff this way it logs a recovery and asks
//   for its atlas and streams again, 2 s in), and the wake starts it.
// - The safety net stays: a rain whose first build could not run while the display was off builds at the wake.
// - The retry still acts with the display on, and its log line is seen (the "no retry" checks count that line).
// main.qml's own condition (the power mode is Low_power or Suspend) is run by no test: ScreensaverHost's
// displayOffAtReady stands in for it, and tools/check_undock_wiring.py pins it as text.
// States are read through MatrixRainItem.motionState() and the app's log (TestLog); a condition is waited for, no
// duration is measured. The 2.5 s timer below runs on the clock of the item's 2 s retry and after it.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtTest 1.2

import MatrixRain 1.0
import ScreensaverConfig 1.0
import TestLog 1.0

Item {
    id: root
    width: 480
    height: 850

    ScreensaverHost { id: host }

    // later than the rain's start-up retry (2 s after it was created): started once the rain exists
    Timer {
        id: afterTheRetry
        interval: 2500
        property bool passed: false
        onTriggered: passed = true
    }

    // a rain on its own, without a size: its first atlas build cannot run
    Component {
        id: bareRain
        MatrixRain {
            running: true
            displayOff: true
        }
    }

    // a rain on its own with the display on and a size
    Component {
        id: litRain
        MatrixRain {
            running: true
            width: 480
            height: 850
        }
    }

    TestCase {
        id: tc
        name: "MatrixDark"
        when: windowShown

        readonly property string retryLine: "Deferred init recovery"

        function init() {
            ScreensaverConfig.resetDefaults();
            ScreensaverConfig.theme = "matrix";
            host.displayOffAtReady = false;
            afterTheRetry.stop();
            afterTheRetry.passed = false;
            TestLog.count("");   // the log counter is in place from here on
        }

        function cleanup() {
            if (host.item) host.item.close();
            else host.active = false;
            tryVerify(function() { return !host.active && host.item === null; }, 5000, "screensaver closed");
            wait(30);   // the Loader deletes the popup on the next turn of the event loop
        }

        function waitPastTheRetry() {
            afterTheRetry.restart();
            tryVerify(function() { return afterTheRetry.passed; }, 60000, "past the rain's start-up retry");
        }

        function describe(state) {
            return "running " + state.running + ", displayOff " + state.displayOff + ", ticking " + state.ticking
                + ", gravity " + state.gravityMode + ", rotating " + state.autoRotating;
        }

        function test_readyWhileTheDisplayIsOff_data() {
            return [ { tag: "Auto-rotate and Rain layers", autoRotate: true, layers: true },
                     { tag: "the defaults", autoRotate: false, layers: false } ];
        }

        function test_readyWhileTheDisplayIsOff(d) {
            ScreensaverConfig.gravityMode = d.autoRotate;
            ScreensaverConfig.layersEnabled = d.layers;
            var retriesBefore = TestLog.count(tc.retryLine);
            host.displayOffAtReady = true;
            host.active = true;
            tryVerify(function() { return host.shown; }, 10000, "screensaver open");
            tryVerify(function() { return host.rain !== null; }, 10000, "the Matrix theme's rain");

            var s = host.state();
            verify(s.running && s.displayOff && !s.ticking && !s.autoRotating && s.gravityMode === d.autoRotate,
                   "in the dark nothing runs: " + describe(s));
            waitPastTheRetry();
            s = host.state();
            verify(s.displayOff && !s.ticking && !s.autoRotating, "and nothing started meanwhile: " + describe(s));
            compare(TestLog.count(tc.retryLine), retriesBefore, "no start-up retry in the dark");

            // the wake: main.qml clears displayOff
            host.item.displayOff = false;
            tryVerify(function() {
                var w = host.state();
                return !w.displayOff && w.ticking && w.autoRotating === d.autoRotate
                    && host.rain.lastBuildSummary.length > 0;
            }, 15000, "the wake starts the rain: " + describe(host.state()));
            compare(TestLog.count(tc.retryLine), retriesBefore, "and still no retry");
        }

        // the control: ready with the display on, the rain runs at once and the retry has nothing to do either
        function test_readyWithTheDisplayOn() {
            ScreensaverConfig.gravityMode = true;
            var retriesBefore = TestLog.count(tc.retryLine);
            host.active = true;
            tryVerify(function() { return host.shown && host.rain !== null; }, 10000, "screensaver open");
            tryVerify(function() { var s = host.state(); return s.ticking && s.autoRotating && !s.displayOff; }, 15000,
                      "it runs: " + describe(host.state()));
            waitPastTheRetry();
            compare(TestLog.count(tc.retryLine), retriesBefore, "no retry: the rain had started");
        }

        // The safety net. A rain without a size cannot build its atlas; when it gets its size nothing asks for the
        // build again. Up to v1.6.5 the start-up retry asked for it in the dark too (it took the stopped tick timer
        // for a failed start); now the retry is skipped in the dark, and the wake must do it.
        function test_firstBuildThatCouldNotRun_runsAtTheWake() {
            var rain = createTemporaryObject(bareRain, root);
            verify(rain !== null);
            compare(rain.width, 0);
            waitPastTheRetry();
            rain.width = 480;
            rain.height = 850;
            wait(300);   // some frames: nothing builds the atlas by itself
            compare(rain.lastBuildSummary, "", "not built while the display is off");
            verify(!rain.motionState().ticking, "and not ticking");
            rain.displayOff = false;
            tryVerify(function() { return rain.lastBuildSummary.length > 0 && rain.motionState().ticking; }, 15000,
                      "the wake builds the atlas and the rain ticks: '" + rain.lastBuildSummary + "', "
                      + describe(rain.motionState()));
        }

        // The retry still acts with the display on: a rain whose tick timer is not running 2 s after it was created
        // is taken for a failed start. Here the rain is paused and has no window: in a window its first paint, also
        // of an invisible item, starts a stopped tick timer again, and the retry then finds nothing to do. It also
        // shows that TestLog sees the retry's line, so the "no retry" checks above cannot pass because the line is no
        // longer logged, or no longer counted.
        function test_theRetryStillActsWithTheDisplayOn() {
            var retriesBefore = TestLog.count(tc.retryLine);
            var rain = createTemporaryObject(litRain, null);
            verify(rain !== null);
            rain.pauseTicks();
            verify(!rain.motionState().ticking && !rain.motionState().displayOff, "paused, display on");
            waitPastTheRetry();
            compare(TestLog.count(tc.retryLine), retriesBefore + 1, "the retry ran and logged its line");
        }
    }
}
