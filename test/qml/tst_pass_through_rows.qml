// Copyright (c) 2026 madalone. v1.7.1 — the "Buttons pass through" rows of the screensaver's General behavior: the
// switch over ScreensaverConfig.buttonsPassThrough, the "Power", "Back" and "Home" switches below it (shown only while
// it is on) over passThroughPower / passThroughBack / passThroughHome, all off by default, and the keypad path
// Close on wake (or Undock delay) → Buttons pass through → Power → Back → Home → the next row, and back.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtTest 1.2

import ScreensaverConfig 1.0

import "qrc:/settings/settings/chargingscreen" as ChargingScreen

Item {
    id: testRoot
    width: 480
    height: 2600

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

    ChargingScreen.GeneralBehavior {
        id: generalBehavior
        width: 480
        settingsPage: stubSettingsPage
    }

    TestCase {
        name: "PassThroughRows"
        when: windowShown

        function item(name) {
            var it = findByObjectName(generalBehavior, name);
            verify(it !== null, name + " exists");
            return it;
        }

        function init() {
            ScreensaverConfig.resetDefaults();   // all four off, Close on wake Never, theme matrix
        }

        function test_defaultsAreOff() {
            compare(ScreensaverConfig.buttonsPassThrough, false);
            compare(ScreensaverConfig.passThroughPower, false);
            compare(ScreensaverConfig.passThroughBack, false);
            compare(ScreensaverConfig.passThroughHome, false);
        }

        function test_theRows() {
            var row = item("passThroughRow");
            compare(row.title, "Buttons pass through");
            verify(row.help.length > 0, "a help line");
            compare(item("passPowerRow").title, "Power");
            compare(item("passBackRow").title, "Back");
            compare(item("passHomeRow").title, "Home");
            verify(item("passHomeRow").help.length > 0, "the three keys' help line, under the last of them");
            compare(item("passPowerRow").help, "", "not under Power, where it reads as Power's own");
        }

        // Power, Back and Home are shown only while "Buttons pass through" is on
        function test_keyRowsShownOnlyWhileItIsOn() {
            verify(item("passThroughRow").visible);
            verify(!item("passPowerRow").visible && !item("passBackRow").visible && !item("passHomeRow").visible);
            ScreensaverConfig.buttonsPassThrough = true;
            verify(item("passPowerRow").visible && item("passBackRow").visible && item("passHomeRow").visible);
        }

        // each switch shows and toggles its own setting
        function test_switchesToggleTheirSetting_data() {
            return [ { tag: "Buttons pass through", name: "passThroughSwitch", setting: "buttonsPassThrough" },
                     { tag: "Power", name: "passPowerSwitch", setting: "passThroughPower" },
                     { tag: "Back", name: "passBackSwitch", setting: "passThroughBack" },
                     { tag: "Home", name: "passHomeSwitch", setting: "passThroughHome" } ];
        }
        function test_switchesToggleTheirSetting(data) {
            ScreensaverConfig.buttonsPassThrough = true;
            var sw = item(data.name);
            var before = ScreensaverConfig[data.setting];
            compare(sw.checked, before);
            sw.trigger();
            compare(ScreensaverConfig[data.setting], !before, "the switch stores the setting");
            compare(sw.checked, !before, "and shows it");
        }

        // DOWN through the rows to the next one, then UP back
        function walk(names) {
            var first = item(names[0]);
            first.forceActiveFocus();
            tryVerify(function() { return first.activeFocus; }, 2000, names[0] + " focused");
            for (var i = 1; i < names.length; ++i) {
                keyClick(Qt.Key_Down);
                var it = item(names[i]);
                tryVerify(function() { return it.activeFocus; }, 2000, "DOWN reaches " + names[i]);
            }
            for (var j = names.length - 2; j >= 0; --j) {
                keyClick(Qt.Key_Up);
                var back = item(names[j]);
                tryVerify(function() { return back.activeFocus; }, 2000, "UP reaches " + names[j]);
            }
        }

        function test_keypad_data() {
            return [ { tag: "off, Matrix", on: false, theme: "matrix", choice: 0,
                       names: ["closeOnWakePicker", "passThroughSwitch", "dpadEnabledSwitch"] },
                     { tag: "off, Minimal", on: false, theme: "minimal", choice: 0,
                       names: ["closeOnWakePicker", "passThroughSwitch", "idleEnabledSwitch"] },
                     { tag: "on, Matrix", on: true, theme: "matrix", choice: 0,
                       names: ["closeOnWakePicker", "passThroughSwitch", "passPowerSwitch", "passBackSwitch",
                               "passHomeSwitch", "dpadEnabledSwitch"] },
                     { tag: "on, Minimal", on: true, theme: "minimal", choice: 0,
                       names: ["closeOnWakePicker", "passThroughSwitch", "passPowerSwitch", "passBackSwitch",
                               "passHomeSwitch", "idleEnabledSwitch"] },
                     { tag: "off, Undocked", on: false, theme: "matrix", choice: 1,
                       names: ["undockDelaySlider", "passThroughSwitch", "dpadEnabledSwitch"] },
                     { tag: "on, Always", on: true, theme: "minimal", choice: 2,
                       names: ["undockDelaySlider", "passThroughSwitch", "passPowerSwitch", "passBackSwitch",
                               "passHomeSwitch", "idleEnabledSwitch"] } ];
        }
        function test_keypad(data) {
            ScreensaverConfig.theme = data.theme;
            ScreensaverConfig.closeOnWake = data.choice;
            ScreensaverConfig.buttonsPassThrough = data.on;
            walk(data.names);
            compare(ScreensaverConfig.buttonsPassThrough, data.on, "the walk changed no setting");
            compare(ScreensaverConfig.passThroughPower, false);
            compare(ScreensaverConfig.passThroughBack, false);
            compare(ScreensaverConfig.passThroughHome, false);
        }
    }
}
