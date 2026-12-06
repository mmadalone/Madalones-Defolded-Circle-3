// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// Copyright (c) 2026 madalone. The network's strength icon is drawn by the UI (WifiStrengthIcon, v1.6.6).
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtGraphicalEffects 1.0

import Haptic 1.0
import Wifi 1.0
import Wifi.SignalStrength 1.0
import Wifi.Security 1.0

import "qrc:/components" as Components
import "qrc:/components/overlays" as Overlays

Popup {
    id: wifiJoin
    width: parent.width; height: parent.height
    y: 500
    opacity: 0
    modal: false
    closePolicy: Popup.CloseOnPressOutside
    padding: 0

    enter: Transition {
        SequentialAnimation {
            ParallelAnimation {
                PropertyAnimation { properties: "opacity"; from: 0.0; to: 1.0; easing.type: Easing.OutExpo; duration: 300 }
                PropertyAnimation { properties: "y"; from: 500; to: 0; easing.type: Easing.OutExpo; duration: 300 }
            }
        }
    }

    exit: Transition {
        SequentialAnimation {
            PropertyAnimation { properties: "y"; from: 0; to: 500; easing.type: Easing.InExpo; duration: 300 }
            PropertyAnimation { properties: "opacity"; from: 1.0; to: 0.0 }
        }
    }

    function start(wifiNetwork, savedNetwork = false) {
        wifiJoin.savedNetwork = savedNetwork;
        // copy the values instead of holding the WifiNetwork object: a background scan
        // deletes and recreates the scan-result objects, which would otherwise leave this
        // reference dangling before the user confirms the join
        wifiJoin.wifiNetwork.id = wifiNetwork.id;
        wifiJoin.wifiNetwork.ssid = wifiNetwork.ssid;
        wifiJoin.wifiNetwork.ssidHex = wifiNetwork.ssidHex;
        wifiJoin.wifiNetwork.signalStrength = wifiNetwork.signalStrength;
        wifiJoin.wifiNetwork.security = wifiNetwork.security;
        wifiJoin.open();
    }

    property QtObject wifiNetwork: QtObject {
        property var id
        property string ssid
        property string ssidHex
        property int signalStrength
        property int security
    }
    property bool savedNetwork: false

    // let the popup take the keyboard focus so the buttons below can be reached with the d-pad
    focus: true

    onOpened: {
        buttonNavigation.takeControl();
    }

    onClosed: {
        buttonNavigation.releaseControl();
    }

    Components.ButtonNavigation {
        id: buttonNavigation
        manageFocus: true
        initialFocusItem: joinButton
        defaultConfig: {
            "BACK": {
                "pressed": function() {
                    wifiJoin.close();
                }
            },
            "HOME": {
                "pressed": function() {
                    wifiJoin.close();
                }
            }
        }
    }

    background: Components.Dim {}

    MouseArea {
        anchors { top: parent.top; bottom: infoContainer.top; left: parent.left; right: parent.right }
        onClicked: wifiJoin.close();
    }

    Item {
        id: infoContainer
        width: ui.width
        height: joinColumn.height
        anchors.bottom: parent.bottom

        Components.Sheet {
            anchors.fill: parent
        }

        ColumnLayout {
            id: joinColumn
            spacing: 20
            width: parent.width - 40
            anchors.horizontalCenter: parent.horizontalCenter

            Item {
                height: 1
            }

            Text {
                Layout.alignment: Qt.AlignLeft
                width: parent.width
                maximumLineCount: 1
                elide: Text.ElideRight
                color: colors.textPrimary
                text: qsTr("Join WiFi network?")
                font: fonts.title()
            }

            Components.Divider {
                inset: 0
            }

            Item {
                height: 10
            }

            Item {
                Layout.alignment: Qt.AlignLeft
                width: parent.width
                height: currentNetworkStrenght.height

                Text {
                    id: currentNetworkSSID
                    width: parent.width - 80
                    maximumLineCount: 1
                    elide: Text.ElideRight
                    color: colors.textPrimary
                    text: wifiJoin.wifiNetwork.ssid
                    anchors { left: parent.left; verticalCenter: currentNetworkStrenght.verticalCenter; right: currentNetworkStrenght.left }
                    font: fonts.primaryFont(30)
                }

                // madalone (v1.6.6): drawn by WifiStrengthIcon, as in the list this sheet opens from. The strength
                // glyphs that were laid over a full fan here ("uc:wifi-weak", "uc:wifi-fair") are the full fan in the
                // icon font a custom UI gets, so every network looked equally strong.
                Overlays.WifiStrengthIcon {
                    id: currentNetworkStrenght
                    strength: wifiJoin.wifiNetwork.signalStrength
                    size: 60
                    anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                }
            }

            Item {
                height: 20
            }

            Item {
                Layout.alignment: Qt.AlignLeft
                width: parent.width
                height: joinButton.height

                Components.Button {
                    id: joinButton
                    //: Join wifi network
                    text: qsTr("Join")
                    width: parent.width / 2 - 10
                    anchors { right: parent.right; bottom: parent.bottom }

                    /** KEYBOARD NAVIGATION **/
                    KeyNavigation.left: cancelButton
                    KeyNavigation.down: cancelButton

                    trigger: function() {
                        if (wifiJoin.savedNetwork) {
                            Wifi.connectSavedNetwork(wifiJoin.wifiNetwork.id);
                        } else {
                            if (!Wifi.isConnected) {
                                loading.start();
                            }

                            // an open network from a scan result requires the OPEN classification,
                            // otherwise the connection fails
                            Wifi.connect(wifiJoin.wifiNetwork.ssid, wifiJoin.wifiNetwork.ssidHex, "", Security.OPEN);
                        }
                        wifiJoin.close();
                    }
                }

                Components.Button {
                    id: cancelButton
                    text: qsTr("Cancel")
                    width: parent.width / 2 - 10
                    variant: "secondary"
                    anchors { left: parent.left; bottom: parent.bottom }

                    /** KEYBOARD NAVIGATION **/
                    KeyNavigation.right: joinButton
                    KeyNavigation.up: joinButton

                    trigger: function() {
                        wifiJoin.close();
                    }
                }
            }

            Item {
                height: 1
            }
        }
    }
}
