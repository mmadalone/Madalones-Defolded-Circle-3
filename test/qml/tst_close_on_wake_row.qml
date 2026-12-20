// Copyright (c) 2026 madalone. The "Close on wake" row of the screensaver's General behavior (v1.6.4, GitHub issue #3):
// four chips Never / Lifted / Undocked / Always (Lifted since v1.7.0, value 3, shown second: two rows of two) over
// ScreensaverConfig.closeOnWake, a help line for each choice, and the keypad path through the row on Matrix and on the
// other themes.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtTest 1.2

import ScreensaverConfig 1.0

import "qrc:/settings" as Settings
import "qrc:/settings/settings/chargingscreen" as ChargingScreen

Item {
    id: testRoot
    width: 960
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

    ChargingScreen.GeneralBehavior {
        id: generalBehavior
        width: 480
        settingsPage: stubSettingsPage
    }

    // A settings page as the Screensaver page builds it (settings/settings/ChargingScreen.qml: Settings.Page, the
    // Flickable under the title bar, the sections in a ColumnLayout), with a screen of other rows above the section,
    // for the reveal after a pick. Placed to the right of the stub section above.
    Settings.Page {
        id: revealPage
        x: 480
        width: 480
        height: 850
        scrollTarget: revealFlickable

        property alias flickable: revealFlickable
        property alias section: revealSection

        Flickable {
            id: revealFlickable
            width: parent.width
            height: parent.height - revealPage.topNavigation.height
            anchors.top: revealPage.topNavigation.bottom
            contentWidth: revealContent.width
            contentHeight: revealContent.height
            clip: true

            ColumnLayout {
                id: revealContent
                width: revealFlickable.width
                spacing: 0

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: revealFlickable.height
                }

                ChargingScreen.GeneralBehavior {
                    id: revealSection
                    Layout.fillWidth: true
                    settingsPage: revealPage
                }
            }
        }
    }

    TestCase {
        name: "CloseOnWakeRow"
        when: windowShown

        property var picker: null
        property var row: null

        function init() {
            ScreensaverConfig.resetDefaults();
            picker = findByObjectName(generalBehavior, "closeOnWakePicker");
            row = findByObjectName(generalBehavior, "closeOnWakeRow");
            verify(picker !== null && row !== null, "the Close on wake row and its picker");
        }

        // the centre of chip i (0-3) in the picker's own coordinates (two columns)
        function chipCentre(i) {
            var column = i % picker.columns;
            var line = Math.floor(i / picker.columns);
            return { x: column * (picker.cellWidth + picker.cellSpacing) + picker.cellWidth / 2,
                     y: line * (picker.cellHeight + picker.cellSpacing) + picker.cellHeight / 2 };
        }

        function test_chips() {
            compare(row.title, "Close on wake");
            compare(picker.model.length, 4);
            compare(picker.model[0].value, 0);
            compare(picker.model[0].label, "Never");
            compare(picker.model[1].value, 3);
            compare(picker.model[1].label, "Lifted");
            compare(picker.model[2].value, 1);
            compare(picker.model[2].label, "Undocked");
            compare(picker.model[3].value, 2);
            compare(picker.model[3].label, "Always");
            compare(picker.columns, 2, "two rows of two: four in one line would cut Undocked");
            verify(picker.height > 2 * picker.cellHeight, "the picker is two rows high");
        }

        // the chip of each stored choice; the value is not the chip's place (Lifted, 3, is second)
        function test_showsTheStoredChoice() {
            compare(picker.currentIndex, 0, "Never by default");
            ScreensaverConfig.closeOnWake = 3;
            compare(picker.currentIndex, 1, "Lifted");
            ScreensaverConfig.closeOnWake = 1;
            compare(picker.currentIndex, 2, "Undocked");
            ScreensaverConfig.closeOnWake = 2;
            compare(picker.currentIndex, 3, "Always");
            ScreensaverConfig.closeOnWake = 0;
            compare(picker.currentIndex, 0);
        }

        // A pick changes the help line's height: the rows below move only when the section's layout runs before the
        // next frame. Wait for that frame before the next tap, as a finger would, or the tap lands on the row below.
        function tapChip(i) {
            var c = chipCentre(i);
            mouseClick(picker, c.x, c.y);
            waitForRendering(generalBehavior);
        }

        function test_tapStoresTheChoice() {
            tapChip(1);
            compare(ScreensaverConfig.closeOnWake, 3, "tap on Lifted");
            tapChip(2);
            compare(ScreensaverConfig.closeOnWake, 1, "tap on Undocked");
            tapChip(3);
            compare(ScreensaverConfig.closeOnWake, 2, "tap on Always");
            tapChip(0);
            compare(ScreensaverConfig.closeOnWake, 0, "tap on Never");
            compare(ScreensaverConfig.dpadEnabled, true, "no tap reached the DPAD interactive row below");
            compare(ScreensaverConfig.buttonsPassThrough, false, "nor the Buttons pass through row");
            compare(ScreensaverConfig.undockCloseMs, 500, "nor the Undock delay slider");
        }

        function test_leftRightStepTheChoice() {
            picker.forceActiveFocus();
            tryVerify(function() { return picker.activeFocus; }, 2000, "Close on wake focused");
            keyClick(Qt.Key_Right);
            compare(ScreensaverConfig.closeOnWake, 3, "RIGHT from Never picks Lifted");
            keyClick(Qt.Key_Right);
            compare(ScreensaverConfig.closeOnWake, 1, "RIGHT from Lifted picks Undocked (the next row)");
            keyClick(Qt.Key_Right);
            compare(ScreensaverConfig.closeOnWake, 2, "RIGHT from Undocked picks Always");
            keyClick(Qt.Key_Right);
            compare(ScreensaverConfig.closeOnWake, 2, "RIGHT stops at Always");
            keyClick(Qt.Key_Left);
            compare(ScreensaverConfig.closeOnWake, 1, "LEFT from Always picks Undocked");
            keyClick(Qt.Key_Left);
            compare(ScreensaverConfig.closeOnWake, 3, "LEFT from Undocked picks Lifted");
            keyClick(Qt.Key_Left);
            keyClick(Qt.Key_Left);
            compare(ScreensaverConfig.closeOnWake, 0, "LEFT stops at Never");
        }

        function test_helpFollowsTheChoice() {
            compare(row.help, "Stays until you close it.");
            ScreensaverConfig.closeOnWake = 1;
            // v1.6.5: "soon", the Undock delay of the quick undock check (it said "a few seconds" in v1.6.4)
            compare(row.help,
                    "Stays on the dock. Closes soon after you lift the remote, or when it wakes off the dock.");
            ScreensaverConfig.closeOnWake = 2;
            compare(row.help, "Closes whenever the remote wakes or leaves the dock.");
            // v1.7.0
            ScreensaverConfig.closeOnWake = 3;
            compare(row.help,
                    "Stays when the remote wakes, on or off the dock. Closes soon after you lift it off the dock.");
        }

        // DOWN from "Double-tap to close" to the picker and on to the next row, then UP back
        function keypad(nextName) {
            var first = findByObjectName(generalBehavior, "tapToCloseSwitch");
            var next = findByObjectName(generalBehavior, nextName);
            verify(first !== null && next !== null, "Double-tap to close and " + nextName);
            tryVerify(function() { return next.visible; }, 2000, nextName + " shown");
            first.forceActiveFocus();
            tryVerify(function() { return first.activeFocus; }, 2000, "Double-tap to close focused");
            keyClick(Qt.Key_Down);
            tryVerify(function() { return picker.activeFocus; }, 2000, "DOWN from Double-tap to close reaches Close on wake");
            keyClick(Qt.Key_Down);
            tryVerify(function() { return next.activeFocus; }, 2000, "DOWN from Close on wake reaches " + nextName);
            keyClick(Qt.Key_Up);
            tryVerify(function() { return picker.activeFocus; }, 2000, "UP back to Close on wake");
            keyClick(Qt.Key_Up);
            tryVerify(function() { return first.activeFocus; }, 2000, "UP back to Double-tap to close");
        }

        // v1.7.0: with Never the next row is "Buttons pass through" on every theme
        function test_keypad_matrix() {
            ScreensaverConfig.theme = "matrix";
            keypad("passThroughSwitch");
        }

        function test_keypad_otherThemes() {
            ScreensaverConfig.theme = "minimal";
            keypad("passThroughSwitch");
        }

        // DOWN and UP inside the picker never change the choice; only LEFT and RIGHT do
        function test_upDownLeaveTheChoice() {
            ScreensaverConfig.closeOnWake = 1;
            picker.forceActiveFocus();
            tryVerify(function() { return picker.activeFocus; }, 2000, "Close on wake focused");
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Up);
            compare(ScreensaverConfig.closeOnWake, 1);
        }
    }

    // Lifted's and Undocked's help lines are longer than Never's and push the chips down. With the keypad, the page
    // brings them back into view after the pick; with touch it doesn't scroll (a finger stays where it tapped).
    TestCase {
        name: "CloseOnWakeReveal"
        when: windowShown

        property var picker: null
        property var row: null

        function init() {
            ScreensaverConfig.resetDefaults();
            ScreensaverConfig.theme = "minimal";
            ui.keyNavigationActive = true;
            picker = findByObjectName(revealPage.section, "closeOnWakePicker");
            row = findByObjectName(revealPage.section, "closeOnWakeRow");
            verify(picker !== null && row !== null, "the Close on wake row and its picker on the page");
        }

        function cleanup() {
            ui.keyNavigationActive = true;
        }

        // the picker's bottom edge in the Flickable's content
        function pickerBottom() {
            return picker.mapToItem(revealPage.flickable.contentItem, 0, picker.height).y;
        }

        // scrolls the page so that the picker's bottom edge sits `gap` px above the bottom of the viewport
        function placePickerAtTheBottom(gap) {
            var f = revealPage.flickable;
            f.contentY = Math.max(0, pickerBottom() - f.height + gap);
            tryVerify(function() { return pickerBottom() <= f.contentY + f.height; }, 2000, "picker on the screen");
        }

        function test_keypadPick_bringsTheChipsBackIntoView() {
            var f = revealPage.flickable;
            picker.forceActiveFocus();
            tryVerify(function() { return picker.activeFocus; }, 2000, "Close on wake focused");
            placePickerAtTheBottom(10);
            var before = f.contentY;
            keyClick(Qt.Key_Right);
            compare(ScreensaverConfig.closeOnWake, 3, "Lifted picked");
            // the longer help moved the chips below the viewport; the deferred reveal scrolls them back
            tryVerify(function() { return pickerBottom() <= f.contentY + f.height; }, 3000,
                      "the chips are on the screen again after the pick");
            verify(f.contentY > before, "the page scrolled down to show them");
        }

        function test_touchPick_leavesThePage() {
            var f = revealPage.flickable;
            placePickerAtTheBottom(10);
            var before = f.contentY;
            ui.keyNavigationActive = false;
            // the Undocked chip (second row, first column): tap it where it is on the screen
            mouseClick(picker, picker.cellWidth / 2, picker.cellHeight * 1.5 + picker.cellSpacing);
            compare(ScreensaverConfig.closeOnWake, 1, "Undocked picked by touch");
            wait(300);
            compare(f.contentY, before, "a touch pick does not scroll the page");
        }
    }
}
