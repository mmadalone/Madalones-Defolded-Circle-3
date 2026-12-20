// Copyright (c) 2026 madalone. v1.6.6 — a tap that wakes the remote must not close the screensaver through "Close on
// wake" (and v1.7.1: with Lifted, no wake closes it), with the real objects: the app's ChargingScreen.qml (its touch
// area tells the settings object about each press) and the REAL uc::ScreensaverConfig (the wait before a wake's close,
// and the touch that cancels it).
// The Connections below is main.qml's: 'Close on wake' asks for the close through wakeCloseRequested.
// main.qml's own lines (the wake handler calls screensaverWoke, the Connections closes) are run by no test:
// tools/check_undock_wiring.py pins them as text.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtTest 1.2

import ScreensaverConfig 1.0

Item {
    id: root
    width: 480
    height: 850

    ScreensaverHost { id: host }

    property int closeRequests: 0
    Connections {
        target: ScreensaverConfig
        function onWakeCloseRequested() {
            root.closeRequests++;
            if (host.item) host.item.close();
        }
    }

    TestCase {
        id: tc
        name: "WakeTap"
        when: windowShown

        function init() {
            ScreensaverConfig.resetDefaults();
            ScreensaverConfig.theme = "matrix";
            ScreensaverConfig.tapToClose = true;   // "Double-tap to close"
            wait(350);                             // no touch of an earlier test inside the rule's window
            root.closeRequests = 0;
            host.active = true;
            tryVerify(function() { return host.shown; }, 10000, "screensaver open");
        }

        function cleanup() {
            if (host.item) host.item.close();
            else host.active = false;
            tryVerify(function() { return !host.active && host.item === null; }, 5000, "screensaver closed");
            wait(30);
        }

        function tap() { mouseClick(host.item.contentItem, 240, 425); }

        function test_tapThenWake_data() {
            return [ { tag: "Always", choice: 2, theme: "matrix" },
                     { tag: "Undocked, off the charger", choice: 1, theme: "matrix" },
                     { tag: "Always, Starfield", choice: 2, theme: "starfield" },
                     { tag: "Always, Minimal", choice: 2, theme: "minimal" } ];
        }

        // the touch reaches the UI first, the core's report of the wake after it
        function test_tapThenWake(data) {
            ScreensaverConfig.closeOnWake = data.choice;
            if (data.theme !== "matrix") {   // every theme reports its touches, not only Matrix
                cleanup();
                ScreensaverConfig.theme = data.theme;
                host.active = true;
                tryVerify(function() { return host.shown; }, 10000, "screensaver open");
            }
            tap();
            ScreensaverConfig.screensaverWoke(false, true);
            wait(500);
            compare(root.closeRequests, 0, "no close asked for");
            verify(host.shown, "the screensaver stays after the tap that woke the remote");
            // and the tap was an ordinary first tap: two quick taps now close it
            tap();
            tap();
            tryVerify(function() { return !host.active; }, 5000, "a double tap closes it");
            compare(root.closeRequests, 0);
        }

        // the core's report first, the touch a moment later
        function test_wakeThenTap() {
            ScreensaverConfig.closeOnWake = 2;
            ScreensaverConfig.screensaverWoke(false, true);
            tap();
            wait(500);
            compare(root.closeRequests, 0, "the pending close was dropped");
            verify(host.shown, "the screensaver stays");
        }

        // the touch is reported at the press, not at the release: a finger that stays down (a hold, the start of a
        // swipe) and wakes the remote keeps the screensaver too
        function test_pressThenWake_fingerStillDown() {
            ScreensaverConfig.closeOnWake = 2;
            mousePress(host.item.contentItem, 240, 425);
            ScreensaverConfig.screensaverWoke(false, true);
            wait(400);
            compare(root.closeRequests, 0, "no close asked for while the finger is down");
            mouseRelease(host.item.contentItem, 240, 425);
            wait(200);
            compare(root.closeRequests, 0);
            verify(host.shown, "the screensaver stays");
        }

        // a wake with no touch on the screensaver (a lift, a button) still closes it
        function test_wakeWithoutATouch_closes() {
            ScreensaverConfig.closeOnWake = 2;
            ScreensaverConfig.screensaverWoke(false, true);
            verify(host.shown, "not at the wake itself");
            tryVerify(function() { return !host.active; }, 5000, "Close on wake closes it");
            compare(root.closeRequests, 1);
        }

        function test_never_nothingCloses() {
            ScreensaverConfig.closeOnWake = 0;
            ScreensaverConfig.screensaverWoke(false, true);
            wait(500);
            compare(root.closeRequests, 0);
            verify(host.shown);
        }

        // v1.7.1, Lifted: a wake off the charger with no touch (a pick-up of the idle screensaver) keeps it, where
        // Undocked closes it (test_tapThenWake's "Undocked, off the charger", without the tap). Each wake is waited out
        // on its own: a second wake would stop the first one's pending close. The charger loss closes it.
        function test_lifted_aPickUpKeepsIt() {
            ScreensaverConfig.closeOnWake = 3;
            ScreensaverConfig.screensaverWoke(false, true);
            wait(500);
            compare(root.closeRequests, 0, "a wake off the charger closes nothing");
            verify(host.shown, "the screensaver stays");
            ScreensaverConfig.screensaverWoke(true, true);
            wait(500);
            compare(root.closeRequests, 0, "nor does a wake on the charger");
            verify(host.shown, "the screensaver stays");
            verify(ScreensaverConfig.closesOnChargerLoss(true), "the charger loss closes it");
        }
    }
}
