// Copyright (c) 2026 madalone. v1.4.34 — QML tests for WifiStatusChip (Mod 4 v1.4.21), the WiFi indicator of the
// entity pages. v1.6.6: the chip shows a WifiStrengthIcon (how that icon draws each state is in
// tst_wifi_strength_icon.qml); here: the chip hands it the connection and the signal strength of the Wifi singleton.
// Up to v1.6.5 it laid a strength glyph over the full fan, and the tests read the glyph's name.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtTest 1.2

import Wifi 1.0
import Wifi.SignalStrength 1.0

import "qrc:/components/overlays" as Overlays

Item {
    id: testRoot
    width: 200
    height: 100

    function findByObjectName(item, name) {
        if (item.objectName === name) return item;
        if (!item.children) return null;
        for (var i = 0; i < item.children.length; i++) {
            var found = findByObjectName(item.children[i], name);
            if (found) return found;
        }
        return null;
    }

    Overlays.WifiStatusChip {
        id: chip
        anchors.centerIn: parent
    }

    TestCase {
        id: testCase
        name: "WifiStatusChip"
        when: windowShown

        function init() {
            Wifi.resetDefaults();
        }

        function icon() {
            var found = findByObjectName(chip, "wifiIcon");
            verify(found !== null, "the chip's WifiStrengthIcon");
            return found;
        }

        function test_chipAndIconSize() {
            compare(chip.implicitWidth, 40);
            compare(chip.implicitHeight, 40);
            compare(icon().size, 40);
        }

        function test_states_data() {
            return [
                { tag: "not connected", connected: false, strength: SignalStrength.EXCELLENT, arcs: 0, slash: true },
                { tag: "connected, no signal", connected: true, strength: SignalStrength.NONE, arcs: 0, slash: false },
                { tag: "WEAK", connected: true, strength: SignalStrength.WEAK, arcs: 1, slash: false },
                { tag: "OK", connected: true, strength: SignalStrength.OK, arcs: 2, slash: false },
                { tag: "GOOD", connected: true, strength: SignalStrength.GOOD, arcs: 2, slash: false },
                { tag: "EXCELLENT", connected: true, strength: SignalStrength.EXCELLENT, arcs: 3, slash: false }
            ];
        }

        function test_states(d) {
            Wifi.isConnected = d.connected;
            Wifi.setSignalStrength(d.strength);
            var i = icon();
            compare(i.connected, d.connected, "connected");
            compare(i.strength, d.strength, "strength");
            compare(i.litArcs, d.arcs, "lit arcs");
            compare(findByObjectName(i, "wifiStrikethrough").visible, d.slash, "the red slash");
        }

        function test_strength_change_rebinds() {
            // Catches the `Wifi.currentNetwork.signalStrength` re-bind path. The mock's
            // MockWifiNetwork emits signalStrengthChanged on mutation. If the binding
            // doesn't re-evaluate, this test catches it.
            Wifi.isConnected = true;
            Wifi.setSignalStrength(SignalStrength.WEAK);
            var i = icon();
            compare(i.litArcs, 1, "starting at WEAK");

            Wifi.setSignalStrength(SignalStrength.EXCELLENT);
            tryCompare(i, "litArcs", 3, 100, "the icon follows a strength change");
        }

        function test_connection_change_rebinds() {
            Wifi.isConnected = true;
            Wifi.setSignalStrength(SignalStrength.GOOD);
            var i = icon();
            compare(i.litArcs, 2);
            Wifi.isConnected = false;
            compare(i.litArcs, 0, "nothing lit once the connection is gone");
            compare(findByObjectName(i, "wifiStrikethrough").visible, true);
            Wifi.isConnected = true;
            compare(i.litArcs, 2, "and lit again when it is back");
        }
    }
}
