// Copyright (c) 2026 madalone. v1.7.0 — QML test for the rows of Settings → User interface (the real Ui.qml): their
// order, and that the d-pad goes through every one of them, down and up again. The page is upstream's with our rows in
// it, and both sides link neighbours by name (KeyNavigation.up / .down): a merge that brings new upstream rows can leave
// a link pointing past them, and then a row is there but the keys skip it. v0.89.0 did: its three new rows stand where
// ours began. The Messages section at the end has tests of its own (tst_messages_section.qml).
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Window 2.15
import QtTest 1.2

import Config 1.0

Item {
    id: testRoot
    width: 480
    height: 850

    Loader {
        id: loader
        anchors.fill: parent
        active: false
        source: "qrc:/settings/settings/Ui.qml"
    }

    TestCase {
        name: "UserInterfacePage"
        when: windowShown

        // top to bottom; upstream's rows in upstream's order, ours between and after them
        readonly property var rows: [
            "Inverted button behavior", "Show battery percentage", "Show battery indicator everywhere",
            "Show WiFi indicator everywhere", "Activities on pages", "Open activities started with the API",
            "Zoom media image", "Coverflow in media browser", "Selection background", "Shrink paused artwork",
            "Dim icons when off", "Show volume overlay", "Show shuffle button", "Show repeat button",
            "Show media browser button", "Show source picker button"
        ]

        function init() {
            Config.resetDefaults();
            ui.keyNavigationActive = true;
            loader.active = true;
            tryCompare(loader, "status", Loader.Ready, 10000, "the page loaded");
        }

        function cleanup() {
            loader.active = false;
            Config.resetDefaults();
        }

        // the setting row around an item, "" for an item outside of one
        function titleAround(item) {
            for (var p = item; p; p = p.parent) {
                if (p.controlBelow !== undefined && p.title !== undefined) return p.title;
            }
            return "";
        }

        function collect(item, titles) {
            if (item.controlBelow !== undefined && item.title !== undefined) titles.push(item.title);
            for (var i = 0; i < item.children.length; i++) collect(item.children[i], titles);
            return titles;
        }

        function focusedTitle() {
            return titleAround(testRoot.Window.activeFocusItem);
        }

        function test_order() {
            var titles = collect(loader.item, []);
            compare(titles.slice(0, rows.length).join(" | "), rows.join(" | "));
            verify(titles.length > rows.length, "the Messages section follows");
        }

        function test_keys_reach_every_row() {
            loader.item.initialFocusItem.forceActiveFocus();
            compare(focusedTitle(), rows[0]);
            for (var i = 1; i < rows.length; i++) {
                keyClick(Qt.Key_Down);
                compare(focusedTitle(), rows[i], "DOWN from " + rows[i - 1]);
            }
            keyClick(Qt.Key_Down);
            verify(rows.indexOf(focusedTitle()) < 0, "DOWN from the last row goes into the Messages section");
            keyClick(Qt.Key_Up);
            for (i = rows.length - 1; i > 0; i--) {
                compare(focusedTitle(), rows[i], "on the way up");
                keyClick(Qt.Key_Up);
            }
            compare(focusedTitle(), rows[0]);
        }

        // the two switches that came with v0.89.0 write the settings that the tiles and the media pages read
        function test_new_switches_data() {
            return [ { tag: "Shrink paused artwork", key: "shrinkPausedArtwork" },
                     { tag: "Dim icons when off", key: "dimOffIcons" } ];
        }

        function test_new_switches(data) {
            compare(Config[data.key], true);
            loader.item.initialFocusItem.forceActiveFocus();
            for (var i = 0; i < rows.indexOf(data.tag); i++) keyClick(Qt.Key_Down);
            compare(focusedTitle(), data.tag);
            var control = testRoot.Window.activeFocusItem;
            control.trigger();
            compare(Config[data.key], false);
            compare(control.checked, false);
            control.trigger();
            compare(Config[data.key], true);
        }
    }
}
