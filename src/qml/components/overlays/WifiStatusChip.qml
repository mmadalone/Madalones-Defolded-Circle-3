// Copyright (c) 2026 madalone. Compact WiFi signal-strength chip for entity detail pages
// (v1.4.21; shown by TitleStatus.qml on entity screens). Renders the same icon as the home-screen
// StatusBar's always-visible WiFi indicator (Mod 4 W3) so detail pages get parity. When
// enabled, replaces the existing BaseDetail.qml WiFi-warning icon (which only surfaces on
// sub-optimal signal) — chip carries the full info including disconnected red-X state.
// v1.6.6: the icon is WifiStrengthIcon (the strength glyphs laid over a full fan all looked the same).
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Layouts 1.15

import Wifi 1.0

Item {
    id: root
    implicitWidth: 40
    implicitHeight: 40

    // The fan with as many arcs lit as the signal has, and the red slash when not connected
    WifiStrengthIcon {
        objectName: "wifiIcon"
        anchors.centerIn: parent
        size: 40
        connected: Wifi.isConnected
        strength: Wifi.currentNetwork.signalStrength
    }
}
