// Copyright (c) 2026 madalone. The "Touchbar speed" row of the Matrix screensaver settings (v1.7.1): a switch right
// below "Animation speed", shown whatever "DPAD interactive" is set to, with the keypad path Animation speed ->
// Touchbar speed -> Column density and back. Up to v1.7.0 it was a sub-row of "DPAD interactive" under General behavior.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtTest 1.2

import ScreensaverConfig 1.0

import "qrc:/settings/settings/chargingscreen" as ChargingScreen

Item {
    id: testRoot
    width: 480
    height: 2400

    function findByObjectName(item, name) {
        if (item.objectName === name) return item;
        if (!item.children) return null;
        for (var i = 0; i < item.children.length; i++) {
            var found = findByObjectName(item.children[i], name);
            if (found) return found;
        }
        return null;
    }

    Item { id: stubSettingsPage }

    ChargingScreen.MatrixAppearance {
        id: matrixAppearance
        width: 480
        settingsPage: stubSettingsPage
    }

    TestCase {
        name: "MatrixTouchbarRow"
        when: windowShown

        property var sw: null
        property var row: null

        function item(name) {
            var it = findByObjectName(matrixAppearance, name);
            verify(it !== null, name + " exists");
            return it;
        }

        // the setting row (a child of the section) that holds `control`
        function rowOf(control) {
            for (var it = control; it; it = it.parent) {
                if (it.parent === matrixAppearance) return it;
            }
            return null;
        }

        function init() {
            ScreensaverConfig.resetDefaults();
            ScreensaverConfig.theme = "matrix";
            sw = item("touchbarSpeedSwitch");
            row = rowOf(sw);
            verify(row !== null, "the switch sits in a row of the section");
        }

        function test_texts() {
            compare(row.title, "Touchbar speed");
            compare(row.help, "Sliding along the touch slider changes the Animation speed.");
        }

        function test_rowBelowAnimationSpeed() {
            var speed = rowOf(item("speedSlider"));
            var density = rowOf(item("densitySlider"));
            compare(speed.title, "Animation speed");
            compare(density.title, "Column density");
            var kids = matrixAppearance.children;
            var i = -1;
            for (var k = 0; k < kids.length; k++) {
                if (kids[k] === row) i = k;
            }
            verify(i > 0 && i < kids.length - 1, "the row is inside the section");
            verify(kids[i - 1] === speed, "Animation speed right above, found: " + kids[i - 1].title);
            verify(kids[i + 1] === density, "Column density right below, found: " + kids[i + 1].title);
            tryVerify(function() { return row.height > 0 && density.y > row.y && row.y > speed.y; }, 2000,
                      "laid out in that order");
            fuzzyCompare(row.y, speed.y + speed.height, 1, "directly under Animation speed");
            fuzzyCompare(density.y, row.y + row.height, 1, "Column density directly under it");
        }

        function test_shownWhateverTheSteeringSwitches_data() {
            return [ { tag: "both on", dpad: true, touch: true },
                     { tag: "DPAD interactive only", dpad: true, touch: false },
                     { tag: "Touch directions only", dpad: false, touch: true },
                     { tag: "neither", dpad: false, touch: false } ];
        }
        function test_shownWhateverTheSteeringSwitches(data) {
            ScreensaverConfig.dpadEnabled = data.dpad;
            ScreensaverConfig.tapDirection = data.touch;
            wait(50);
            compare(row.visible, true, "the row shows");
            compare(sw.enabled, true, "the switch is usable");
        }

        function test_showsAndStoresTheSetting() {
            compare(sw.checked, true, "on by default");
            ScreensaverConfig.dpadTouchbarSpeed = false;
            compare(sw.checked, false, "shows the stored value");
            mouseClick(sw);
            compare(ScreensaverConfig.dpadTouchbarSpeed, true, "a tap switches it on");
            compare(sw.checked, true);
            sw.forceActiveFocus();
            tryVerify(function() { return sw.activeFocus; }, 2000, "the switch focused");
            keyClick(Qt.Key_Return);
            compare(ScreensaverConfig.dpadTouchbarSpeed, false, "OK switches it off");
            compare(ScreensaverConfig.dpadEnabled, true, "DPAD interactive is left alone");
            compare(ScreensaverConfig.matrixSpeed, 50, "and so is the Animation speed");
        }

        function test_keypad() {
            var names = ["speedSlider", "touchbarSpeedSwitch", "densitySlider"];
            item(names[0]).forceActiveFocus();
            for (var i = 1; i < names.length; ++i) {
                keyClick(Qt.Key_Down);
                var down = item(names[i]);
                tryVerify(function() { return down.activeFocus; }, 2000, "DOWN reaches " + names[i]);
            }
            for (var j = names.length - 2; j >= 0; --j) {
                keyClick(Qt.Key_Up);
                var up = item(names[j]);
                tryVerify(function() { return up.activeFocus; }, 2000, "UP reaches " + names[j]);
            }
        }
    }
}
