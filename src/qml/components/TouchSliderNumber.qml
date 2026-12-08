// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// Copyright (c) 2026 madalone. Screensaver guards on the touch slider; the Messages banner for an unavailable entity.
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtGraphicalEffects 1.0

import Haptic 1.0
import TouchSlider 1.0
import Config 1.0

import "qrc:/components" as Components

Item {
    id: sliderContainer
    width: ui.width; height: 300

    property QtObject entityObj
    property bool touchSliderActive: false
    property double prevTouchX: 0
    property int sliderAnimationDuration: 200
    property double targetValue: 0
    property bool unavailableWarningShown: false
    property double lastHapticMs: 0

    // value units per raw slider unit, computed at gesture start
    property real touchScale: 0
    // fractional value change accumulator, keeps sub-step finger motion
    property real deltaAcc: 0
    // how much of the value range a full length swipe covers
    readonly property real sweepGain: Config.touchSliderGainBrightness
    // raw axis range to assume when the driver does not report one
    readonly property int fallbackAxisRange: 300

    readonly property real range: Math.max(entityObj.max - entityObj.min, entityObj.step)

    signal open()
    signal close()

    function calculateSliderWidth(value) {
        const position = (value - entityObj.min) / sliderContainer.range;
        return sliderContentVisual.width * Math.max(0, Math.min(1, position));
    }

    function displayText(value) {
        return entityObj.formatValue(value) + (entityObj.unit !== "" ? " " + entityObj.unit : "");
    }

    // the entity value, or "—" without a unit while the entity has none
    function entityText() {
        return entityObj.hasValue ? displayText(entityObj.value) : "\u2014";
    }

    function snapToStep(value) {
        const steps = Math.round((value - entityObj.min) / entityObj.step);
        return Math.max(entityObj.min, Math.min(entityObj.max, entityObj.min + steps * entityObj.step));
    }

    Connections {
        target: sliderContainer.entityObj
        ignoreUnknownSignals: true

        function onEntityEnabledChanged() {
            if (sliderContainer.entityObj.enabled) {
                sliderContainer.unavailableWarningShown = false;
            }
        }

        function onValueChanged() {
            if (!sliderContainer.touchSliderActive) {
                sliderContentVisualValue.width = calculateSliderWidth(entityObj.value);
                sliderContentValueText.text = entityText();
            }
        }
    }

    // madalone (v1.7.0): the screensaver takes the touch slider over, as in the four older overlays (v1.6.4). A slide
    // that is under way when it opens ends there, as a release would: the value reached is sent once, the 200 ms
    // updates stop and the overlay closes. The release guard below can't: that slide's release comes while the
    // screensaver shows. No ignoreUnknownSignals: a renamed screensaverActive must warn, not silently disable this.
    Connections {
        target: applicationWindow

        function onScreensaverActiveChanged() {
            if (!applicationWindow.screensaverActive || !sliderContainer.touchSliderActive) {
                return;
            }

            updateDataTimer.stop();
            if (entityObj.enabled && (!entityObj.hasValue || entityObj.value !== sliderContainer.targetValue)) {
                entityObj.setValue(sliderContainer.targetValue);
            }
            sliderContainer.touchSliderActive = false;
            sliderContainer.close();
        }
    }

    Connections {
        target: TouchSliderProcessor
        ignoreUnknownSignals: true

        function onTouchPressed() {
            // madalone (v1.7.0): suppress the slider while the screensaver shows (touchbar used for density/speed)
            if (applicationWindow.screensaverActive) return;

            // if entity is unavailable we do nothing, but only warn once
            if (!entityObj.enabled) {
                // madalone (v1.7.0): Settings → User interface → Messages → "Show error pop-ups" off: the banner the
                // tiles show for an unavailable entity instead of the pop-up below, which takes the input (nothing,
                // with "Show a banner" off). Notification decides.
                const unavailableText = qsTranslate("Base", "%1 is unavailable").arg(entityObj.name);
                if (!sliderContainer.unavailableWarningShown && ui.notification.bannerInsteadOfPopUp(unavailableText, true)) {
                    sliderContainer.unavailableWarningShown = true;
                }

                if (!sliderContainer.unavailableWarningShown) {
                    //: Notification title when the Remote 3 touch slider controls a number entity that is unavailable
                    const title = qsTr("Touch slider is not available.");
                    //: Notification text when the touch slider's number entity is unavailable. %1 is the entity name
                    const message = qsTr("%1 is not available. Please check your configuration.").arg(entityObj.name);
                    ui.createActionableNotification(title, message, "uc:link-slash");
                    sliderContainer.unavailableWarningShown = true;
                }
                return;
            }

            sliderContainer.unavailableWarningShown = false;
            sliderContainer.touchSliderActive = true;

            releaseTimer.stop();
            sliderContainer.prevTouchX = TouchSliderProcessor.touchX;
            sliderContainer.deltaAcc = 0;
            let axisRange = TouchSliderProcessor.touchXMax - TouchSliderProcessor.touchXMin;
            if (axisRange <= 0) {
                axisRange = sliderContainer.fallbackAxisRange;
            }
            // proportional mapping in step units: a full sweep covers sweepGain times the range
            sliderContainer.touchScale = (sliderContainer.range / entityObj.step) * sliderContainer.sweepGain / axisRange;
            // without a value the gesture starts at the lower end
            sliderContainer.targetValue = entityObj.hasValue ? entityObj.value : entityObj.min;
            sliderContentVisualValue.width = calculateSliderWidth(sliderContainer.targetValue);
            sliderContentValueText.text = entityText();

            sliderContainer.open();

            updateDataTimer.start();
        }

        function onTouchXChanged(x) {
            if (!entityObj.enabled || !sliderContainer.touchSliderActive) {
                return;
            }

            sliderContainer.deltaAcc += (x - sliderContainer.prevTouchX) * sliderContainer.touchScale;
            sliderContainer.prevTouchX = x;

            const steps = sliderContainer.deltaAcc > 0 ? Math.floor(sliderContainer.deltaAcc)
                                                       : Math.ceil(sliderContainer.deltaAcc);
            if (steps === 0) {
                return;
            }
            sliderContainer.deltaAcc -= steps;

            const newTarget = snapToStep(sliderContainer.targetValue + steps * entityObj.step);
            if (newTarget === sliderContainer.targetValue) {
                // pinned at an end stop
                return;
            }
            sliderContainer.targetValue = newTarget;

            // rate limit haptic feedback, fast swipes generate a lot of value changes
            const now = Date.now();
            if (now - sliderContainer.lastHapticMs >= 30) {
                Haptic.play(Haptic.Bump);
                sliderContainer.lastHapticMs = now;
            }

            sliderContentVisualValue.width = calculateSliderWidth(sliderContainer.targetValue);
            sliderContentValueText.text = displayText(sliderContainer.targetValue);
        }

        function onTouchReleased() {
            // madalone (v1.7.0): suppress during screensaver (touchbar owned by theme for density/speed)
            if (applicationWindow.screensaverActive) return;

            // madalone (v1.7.0): no slide under way: the press was refused (device unavailable, or the screensaver
            // showed and has closed since), this overlay was loaded after the press, or the screensaver ended the
            // slide. Send nothing (upstream's release sent the last target again, 0 if none), but close the overlay
            // 1 s after the lift, as a release does.
            if (!sliderContainer.touchSliderActive) {
                releaseTimer.start();
                return;
            }

            if (!entityObj.enabled) {
                return;
            }

            updateDataTimer.stop();

            if (!entityObj.hasValue || entityObj.value !== sliderContainer.targetValue) {
                entityObj.setValue(sliderContainer.targetValue);
                sliderContentValueText.text = displayText(sliderContainer.targetValue);
            }
            sliderContainer.touchSliderActive = false;

            releaseTimer.start();
        }
    }

    LinearGradient {
        anchors.fill: parent
        start: Qt.point(0, 0)
        end: Qt.point(0, parent.height)
        gradient: Gradient {
            GradientStop { position: 0.0; color: colors.transparent }
            GradientStop { position: 0.5; color: colors.black }
            GradientStop { position: 1.0; color: colors.black }
        }
    }

    Rectangle {
        id: sliderContent
        width: parent.width - 20
        height: 100
        color: colors.transparent
        border { width: 1; color: Qt.hsla(colors.white.hslHue, colors.white.hslSaturation, colors.white.hslLightness, 0.3) }
        radius: height / 2
        anchors { bottom: parent.bottom; bottomMargin: 10; horizontalCenter: parent.horizontalCenter }

        Item {
            id: sliderContentIcon
            width: 100
            height: 100
            anchors { left: parent.left }

            Components.Icon {
                color: colors.white
                anchors.centerIn: parent
                icon: entityObj.icon
                size: 80
            }
        }

        Rectangle {
            id: sliderContentVisual
            color: colors.transparent
            border { width: 1; color: colors.white }
            radius: 6
            height: 12
            anchors { verticalCenter: parent.verticalCenter;  left: sliderContentIcon.right; right: sliderContentValue.left }

            layer.enabled: true
            layer.effect: OpacityMask {
                maskSource:
                    Rectangle {
                    width: sliderContentVisual.width
                    height: sliderContentVisual.height
                    radius: sliderContentVisual.radius
                }
            }

            Rectangle {
                id: sliderContentVisualValue
                color: colors.white
                x: 0
                width: calculateSliderWidth(entityObj.value)
                height: 12

                Behavior on width {
                    NumberAnimation { duration: sliderContainer.sliderAnimationDuration; easing.type: Easing.OutExpo }
                }
            }
        }

        Item {
            id: sliderContentValue
            width: 160
            height: 100
            anchors { right: parent.right }

            Text {
                id: sliderContentValueText
                text: entityText()
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.NoWrap
                maximumLineCount: 1
                elide: Text.ElideRight
                color: colors.white
                font: fonts.primaryFont(36)
                anchors.fill: parent
            }
        }
    }

    Text {
        text: entityObj.name
        width: parent.width - 20
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WrapAtWordBoundaryOrAnywhere
        maximumLineCount: 1
        elide: Text.ElideRight
        color: colors.white
        font: fonts.primaryFont(30)
        anchors { bottom: sliderContent.top; bottomMargin: 20; horizontalCenter: parent.horizontalCenter; }
    }

    Timer {
        id: updateDataTimer
        running: false
        repeat: true
        interval: 200
        onTriggered: {
            if (!entityObj.hasValue || entityObj.value !== sliderContainer.targetValue) {
                entityObj.setValue(sliderContainer.targetValue);
            }
        }
    }

    Timer {
        id: releaseTimer
        running: false
        repeat: false
        interval: 1000
        onTriggered: sliderContainer.close()
    }
}
