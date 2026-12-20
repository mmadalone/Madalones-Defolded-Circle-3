// Copyright (c) 2026 madalone. General behavior settings component.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Layouts 1.15

import "qrc:/components" as Components
import ScreensaverConfig 1.0

ColumnLayout {
    id: root

    required property Item settingsPage

    property alias firstFocusItem: tapToCloseSwitch
    property alias lastFocusItem: debugOverlaySwitch
    property Item navUpTarget
    property Item navDownTarget

    // ChargingScreen.qml reveals the whole row of the focused control: the rows are the children of this root
    readonly property bool settingsSection: true
    readonly property bool matrix: ScreensaverConfig.theme === "matrix"

    spacing: 0

    Components.SettingRow {
        title: qsTr("Double-tap to close")
        // madalone (v1.4.43): clarify single-tap vs double-tap semantics.
        help: qsTr("On: tap twice to dismiss the screensaver (anti-accidental). Off: a single tap dismisses.")

        Components.Switch {
            id: tapToCloseSwitch
            objectName: "tapToCloseSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.tapToClose
            trigger: function() { ScreensaverConfig.tapToClose = !ScreensaverConfig.tapToClose; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Double-tap to close"
            KeyNavigation.up: root.navUpTarget
            KeyNavigation.down: closeOnWakePicker
        }
    }

    // CLOSE ON WAKE (madalone v1.6.4, GitHub issue #3): whether a wake, or the charger going away, closes the
    // screensaver. The values are uc::ui::CloseOnWake (src/ui/screensaverClosePolicy.h): 0 Never, 1 Undocked, 2 Always,
    // 3 Lifted (v1.7.0, shown second: the chips go from "closes least" to "closes most").
    Components.SettingRow {
        id: closeOnWakeRow
        objectName: "closeOnWakeRow"
        //: Screensaver setting: whether the screensaver closes by itself when the remote wakes up or is lifted off
        //: its dock. Its four choices are Never, Lifted, Undocked and Always.
        title: qsTr("Close on wake")
        help: {
            switch (ScreensaverConfig.closeOnWake) {
            case 1:
                //: Help of "Close on wake" set to Undocked. "Soon": about the "Undock delay" set below (half a second
                //: by default), or a few seconds when the remote can't tell sooner.
                return qsTr("Stays on the dock. Closes soon after you lift the remote, or when it wakes off the dock.");
            case 2:
                //: Help of "Close on wake" set to Always
                return qsTr("Closes whenever the remote wakes or leaves the dock.");
            case 3:
                //: Help of "Close on wake" set to Lifted: no wake closes the screensaver, picking the remote up
                //: included; taking it off its dock or charging pad does. "Soon": as for Undocked.
                return qsTr("Stays when the remote wakes, on or off the dock. Closes soon after you lift it off the dock.");
            default:
                //: Help of "Close on wake" set to Never: only a tap or a button closes the screensaver
                return qsTr("Stays until you close it.");
            }
        }
        controlBelow: true

        Components.ChipPicker {
            id: closeOnWakePicker
            objectName: "closeOnWakePicker"
            // madalone (v1.7.0): four chips in two rows (four in one row would cut "Undocked" at the caption font)
            columns: 2
            model: [
                //: Choice of "Close on wake": the screensaver never closes by itself. A chip holds about 15 characters.
                { value: 0, label: qsTr("Never") },
                //: Choice of "Close on wake": only taking the remote off its dock or charging pad closes the screensaver;
                //: no wake does. A chip holds about 15 characters.
                { value: 3, label: qsTr("Lifted") },
                //: Choice of "Close on wake": it closes by itself only while the remote is off its dock (lifted, or
                //: woken away from the dock). A chip holds about 15 characters.
                { value: 1, label: qsTr("Undocked") },
                //: Choice of "Close on wake": it closes on every wake, on the dock too. A chip holds about 15 characters.
                { value: 2, label: qsTr("Always") }
            ]
            currentValue: ScreensaverConfig.closeOnWake
            onPicked: {
                ScreensaverConfig.closeOnWake = value;
                // the help line above the chips changes height with the choice and moves them; with the keypad, bring
                // the row back into view once the layout has followed (a touch is left alone, as in the page's reveal)
                if (ui.keyNavigationActive && root.settingsPage && root.settingsPage.ensureVisible) {
                    Qt.callLater(root.settingsPage.ensureVisible, closeOnWakeRow);
                }
            }
            Accessible.name: "Close on wake"
            KeyNavigation.up: tapToCloseSwitch
            KeyNavigation.down: ScreensaverConfig.closeOnWake !== 0 ? undockDelaySlider : passThroughSwitch
        }
    }

    // UNDOCK DELAY (madalone v1.6.5, GitHub issue #3): the quick undock check closes the screensaver once "off the
    // charger" readings in a row, one every 250 ms, span the whole delay (src/hardware/undockCheck.h; 500-2000 ms in
    // steps of 250): the remote has then read "off the charger" for at least the delay. Shown for Lifted, Undocked and
    // Always, the choices that close on charger loss.
    Components.SettingRow {
        id: undockDelayRow
        objectName: "undockDelayRow"
        visible: ScreensaverConfig.closeOnWake !== 0
        //: Screensaver setting: how long the remote must be off its charger or dock before the screensaver closes by
        //: itself ("Close on wake" set to Lifted, Undocked or Always)
        title: qsTr("Undock delay")
        value: ScreensaverConfig.undockCloseMs + " ms"
        //: Help of the "Undock delay" slider. A bump on a charging pad can cut the charging for a moment.
        help: qsTr("How long the remote must be off the charger before the screensaver closes. Raise it if bumping the charger closes the screensaver.")
        controlBelow: true

        Components.Slider {
            id: undockDelaySlider
            objectName: "undockDelaySlider"
            height: 60
            from: 500; to: 2000; stepSize: 250
            value: ScreensaverConfig.undockCloseMs; live: true; showLiveValue: false
            onMoved: ScreensaverConfig.undockCloseMs = value
            onUserInteractionEnded: ScreensaverConfig.undockCloseMs = value
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Undock delay " + value
            KeyNavigation.up: closeOnWakePicker
            KeyNavigation.down: passThroughSwitch
        }
    }

    // BUTTONS PASS THROUGH (madalone v1.7.0): a key that closes the screensaver also does its job on the screen behind it
    // (ScreensaverConfig.keyAction() "pass", src/ui/screensaverInputPolicy.h; InputController.setPassThroughKeys()).
    // Power, Back and Home each have their own switch, shown while this one is on. All four off by default.
    Components.SettingRow {
        id: passThroughRow
        objectName: "passThroughRow"
        //: Screensaver setting: a remote button pressed while the screensaver shows closes it AND does what the button
        //: does on the screen behind it, instead of only closing it
        title: qsTr("Buttons pass through")
        //: Help of "Buttons pass through". "DPAD interactive" is the Matrix screensaver's setting of that name, further
        //: down on this page.
        help: qsTr("A button that closes the screensaver also does its job on the screen behind it (not in a dialog or menu), so it can move a blind or a garage door there. With Matrix's DPAD interactive on, the d-pad, OK, volume and channel buttons still steer it.")
        showDivider: !ScreensaverConfig.buttonsPassThrough

        Components.Switch {
            id: passThroughSwitch
            objectName: "passThroughSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.buttonsPassThrough
            trigger: function() { ScreensaverConfig.buttonsPassThrough = !ScreensaverConfig.buttonsPassThrough; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Buttons pass through"
            KeyNavigation.up: ScreensaverConfig.closeOnWake !== 0 ? undockDelaySlider : closeOnWakePicker
            KeyNavigation.down: ScreensaverConfig.buttonsPassThrough ? passPowerSwitch
                                                                     : (root.matrix ? dpadEnabledSwitch : idleEnabledSwitch)
        }
    }

    Components.SettingRow {
        objectName: "passPowerRow"
        visible: ScreensaverConfig.buttonsPassThrough
        //: The remote's Power button, under "Buttons pass through": whether it also does its job behind the screensaver
        title: qsTr("Power")
        showDivider: false

        Components.Switch {
            id: passPowerSwitch
            objectName: "passPowerSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.passThroughPower
            trigger: function() { ScreensaverConfig.passThroughPower = !ScreensaverConfig.passThroughPower; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Power passes through"
            KeyNavigation.up: passThroughSwitch
            KeyNavigation.down: passBackSwitch
        }
    }

    Components.SettingRow {
        objectName: "passBackRow"
        visible: ScreensaverConfig.buttonsPassThrough
        //: The remote's Back button, under "Buttons pass through"
        title: qsTr("Back")
        showDivider: false

        Components.Switch {
            id: passBackSwitch
            objectName: "passBackSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.passThroughBack
            trigger: function() { ScreensaverConfig.passThroughBack = !ScreensaverConfig.passThroughBack; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Back passes through"
            KeyNavigation.up: passPowerSwitch
            KeyNavigation.down: passHomeSwitch
        }
    }

    Components.SettingRow {
        objectName: "passHomeRow"
        visible: ScreensaverConfig.buttonsPassThrough
        //: The remote's Home button, under "Buttons pass through"
        title: qsTr("Home")
        //: Help of the Power, Back and Home switches above it, under "Buttons pass through"
        help: qsTr("Off: Power, Back and Home only close the screensaver.")

        Components.Switch {
            id: passHomeSwitch
            objectName: "passHomeSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.passThroughHome
            trigger: function() { ScreensaverConfig.passThroughHome = !ScreensaverConfig.passThroughHome; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Home passes through"
            KeyNavigation.up: passBackSwitch
            KeyNavigation.down: root.matrix ? dpadEnabledSwitch : idleEnabledSwitch
        }
    }

    // DPAD INTERACTIVE (Matrix only — Starfield/Minimal have no interactive input), and its settings while it is on
    Components.SettingRow {
        visible: root.matrix
        title: qsTr("DPAD interactive")
        showDivider: !ScreensaverConfig.dpadEnabled

        Components.Switch {
            id: dpadEnabledSwitch
            objectName: "dpadEnabledSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.dpadEnabled
            trigger: function() { ScreensaverConfig.dpadEnabled = !ScreensaverConfig.dpadEnabled; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "DPAD interactive"
            KeyNavigation.up: ScreensaverConfig.buttonsPassThrough ? passHomeSwitch : passThroughSwitch
            KeyNavigation.down: ScreensaverConfig.dpadEnabled ? dpadPersistSwitch : tapDirectionSwitch
        }
    }

    Components.SettingRow {
        visible: root.matrix && ScreensaverConfig.dpadEnabled
        title: qsTr("Remember direction")
        // madalone (v1.6.6): with Auto-rotate on the screensaver opens rotating, and the stored direction waits until
        // Auto-rotate is off. The switch stays usable: it still decides whether a direction is stored.
        //: Help under "Remember direction" while the Matrix setting "Auto-rotate" is on
        help: ScreensaverConfig.gravityMode ? qsTr("Not used while Auto-rotate is on: the screensaver then opens rotating.") : ""
        showDivider: false

        Components.Switch {
            id: dpadPersistSwitch
            objectName: "dpadPersistSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.dpadPersist
            trigger: function() {
                ScreensaverConfig.dpadPersist = !ScreensaverConfig.dpadPersist;
                if (!ScreensaverConfig.dpadPersist) ScreensaverConfig.lastDirection = "";
            }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Remember direction"
            KeyNavigation.up: dpadEnabledSwitch
            KeyNavigation.down: touchbarSpeedSwitch
        }
    }

    Components.SettingRow {
        visible: root.matrix && ScreensaverConfig.dpadEnabled
        title: qsTr("Touchbar speed")

        Components.Switch {
            id: touchbarSpeedSwitch
            objectName: "touchbarSpeedSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.dpadTouchbarSpeed
            trigger: function() { ScreensaverConfig.dpadTouchbarSpeed = !ScreensaverConfig.dpadTouchbarSpeed; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Touchbar speed control"
            KeyNavigation.up: dpadPersistSwitch
            KeyNavigation.down: tapDirectionSwitch
        }
    }

    // TOUCH DIRECTIONS (Matrix only; since v1.6.5 it may be on together with DPAD interactive), and its settings while
    // it is on
    Components.SettingRow {
        visible: root.matrix
        title: qsTr("Touch directions")
        // madalone (v1.6.4): the fourth tap in the centre closes it (ChargingScreen.qml centerTapCount); this said
        // "Triple-tap"
        help: ScreensaverConfig.tapDirection ? qsTr("Tap screen zones to change direction. Tap the center four times in a row to close.") : ""
        showDivider: !ScreensaverConfig.tapDirection

        Components.Switch {
            id: tapDirectionSwitch
            objectName: "tapDirectionSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.tapDirection
            trigger: function() { ScreensaverConfig.tapDirection = !ScreensaverConfig.tapDirection; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Touch directions"
            KeyNavigation.up: ScreensaverConfig.dpadEnabled ? touchbarSpeedSwitch : dpadEnabledSwitch
            KeyNavigation.down: ScreensaverConfig.tapDirection
                                ? (ScreensaverConfig.dpadEnabled ? swipeSpeedSwitch : tapDirPersistSwitch)
                                : idleEnabledSwitch
        }
    }

    // madalone (v1.6.5): one "Remember direction" row. Both rows set the same switch (dpadPersist); with DPAD
    // interactive on, its own row above is the one shown.
    Components.SettingRow {
        visible: root.matrix && ScreensaverConfig.tapDirection && !ScreensaverConfig.dpadEnabled
        title: qsTr("Remember direction")
        // madalone (v1.6.6): as on the row above
        //: Help under "Remember direction" while the Matrix setting "Auto-rotate" is on
        help: ScreensaverConfig.gravityMode ? qsTr("Not used while Auto-rotate is on: the screensaver then opens rotating.") : ""
        showDivider: false

        Components.Switch {
            id: tapDirPersistSwitch
            objectName: "tapDirPersistSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.dpadPersist
            trigger: function() {
                ScreensaverConfig.dpadPersist = !ScreensaverConfig.dpadPersist;
                if (!ScreensaverConfig.dpadPersist) ScreensaverConfig.lastDirection = "";
            }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Remember direction"
            KeyNavigation.up: tapDirectionSwitch
            KeyNavigation.down: swipeSpeedSwitch
        }
    }

    Components.SettingRow {
        visible: root.matrix && ScreensaverConfig.tapDirection
        title: qsTr("Swipe speed")

        Components.Switch {
            id: swipeSpeedSwitch
            objectName: "swipeSpeedSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.tapSwipeSpeed
            trigger: function() { ScreensaverConfig.tapSwipeSpeed = !ScreensaverConfig.tapSwipeSpeed; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Swipe to adjust speed"
            KeyNavigation.up: ScreensaverConfig.dpadEnabled ? tapDirectionSwitch : tapDirPersistSwitch
            KeyNavigation.down: idleEnabledSwitch
        }
    }

    // IDLE SCREENSAVER, and its timeout while it is on
    Components.SettingRow {
        title: qsTr("Idle screensaver")
        showDivider: !ScreensaverConfig.idleEnabled

        Components.Switch {
            id: idleEnabledSwitch
            objectName: "idleEnabledSwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.idleEnabled
            trigger: function() { ScreensaverConfig.idleEnabled = !ScreensaverConfig.idleEnabled; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Idle screensaver"
            KeyNavigation.up: root.matrix ? (ScreensaverConfig.tapDirection ? swipeSpeedSwitch : tapDirectionSwitch)
                                          : (ScreensaverConfig.buttonsPassThrough ? passHomeSwitch : passThroughSwitch)
            KeyNavigation.down: ScreensaverConfig.idleEnabled ? idleTimeoutSlider : dockedRearmSlider
        }
    }

    Components.SettingRow {
        visible: ScreensaverConfig.idleEnabled
        title: qsTr("Idle timeout")
        value: ScreensaverConfig.idleTimeout + "s"
        controlBelow: true

        Components.Slider {
            id: idleTimeoutSlider
            objectName: "idleTimeoutSlider"
            height: 60
            from: 15; to: 55; stepSize: 5
            value: ScreensaverConfig.idleTimeout; live: true; showLiveValue: false
            onMoved: ScreensaverConfig.idleTimeout = value
            onUserInteractionEnded: ScreensaverConfig.idleTimeout = value
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Idle timeout " + value
            KeyNavigation.up: idleEnabledSwitch
            KeyNavigation.down: dockedRearmSlider
        }
    }

    // DOCKED REARM TIMEOUT (madalone v1.4.15) — always visible, independent of idleEnabled
    Components.SettingRow {
        title: qsTr("Run after dismissal while docked")
        value: ScreensaverConfig.reopenWhileDockedSec + "s"
        // madalone (v1.6.4): the timer starts when the screensaver closes on the charger, input doesn't restart it, and
        // it gives up when it runs out while a page is being reordered (main.qml dockedRearmTimer); the old text said
        // "of inactivity"
        //: Help of the "Run after dismissal while docked" slider. "Reorder" is the main screen's mode for moving
        //: entities on a page.
        help: qsTr("On the dock, the screensaver comes back this many seconds after it closes, even while you use the remote (not while you reorder a page).")
        controlBelow: true
        // the last row of the page unless the Matrix profiling switch follows
        showDivider: root.matrix

        Components.Slider {
            id: dockedRearmSlider
            objectName: "dockedRearmSlider"
            height: 60
            from: 5; to: 120; stepSize: 5
            value: ScreensaverConfig.reopenWhileDockedSec; live: true; showLiveValue: false
            onMoved: ScreensaverConfig.reopenWhileDockedSec = value
            onUserInteractionEnded: ScreensaverConfig.reopenWhileDockedSec = value
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Docked rearm timeout " + value
            KeyNavigation.up: idleTimeoutSlider
            // the end of the chain on the other themes, where the page scrolls on to its end
            KeyNavigation.down: root.matrix ? debugOverlaySwitch : root.navDownTarget
        }
    }

    // DEBUG — ATLAS PROFILING OVERLAY (Matrix only; profiling tool)
    // Shows an on-screen strip with the last buildCombinedAtlas + first-paint
    // phase timings. Useful for regression investigation. Off by default.
    Components.SettingRow {
        visible: root.matrix
        title: qsTr("Atlas profiling overlay")
        help: qsTr("Shows atlas build phase timings at the top of the Matrix screensaver. Profiling tool — leave off during normal use.")
        showDivider: false

        Components.Switch {
            id: debugOverlaySwitch
            objectName: "debugOverlaySwitch"
            icon: "uc:check"
            checked: ScreensaverConfig.debugAtlasOverlay
            trigger: function() { ScreensaverConfig.debugAtlasOverlay = !ScreensaverConfig.debugAtlasOverlay; }
            highlight: activeFocus && ui.keyNavigationActive
            Accessible.name: "Atlas profiling overlay"
            KeyNavigation.up: dockedRearmSlider
            KeyNavigation.down: root.navDownTarget
        }
    }
}
