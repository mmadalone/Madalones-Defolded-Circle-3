// Copyright (c) 2026 madalone. WiFi strength icon drawn by the UI itself: a fan whose arcs light up with the signal.
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 WIFI STRENGTH ICON (v1.6.6)

 A custom UI gets the free icon font, which has the full WiFi fan ("uc:wifi") and no glyph for a partial one: the
 strength glyphs ("uc:wifi-01", "-02", "-03", "uc:wifi-weak", "uc:wifi-fair") are all the full fan there
 (resources/icons/icon-mapping.json, icon-fallback.json). Laid over a full fan, as the status bar, the entity pages,
 the network list and the sheet for joining a network did, every strength looked the same. This icon needs no glyph:
 a dot and three arcs, drawn in the box an Icon of the same size takes.

 - connected, signal EXCELLENT: dot and three arcs lit
 - GOOD or OK: dot and two arcs
 - WEAK: dot and one arc
 - NONE (connected, no usable signal): nothing lit
 - not connected: nothing lit, and the red slash

 ********************************************************************
 CONFIGURABLE PROPERTIES AND OVERRIDES:
 ********************************************************************
 - size        the box, as Icon's size (the fan takes about half of it, like a glyph)
 - connected   false draws the slash
 - strength    a SignalStrength value
 - color       the lit parts
 - trackColor  the unlit parts: the surfaceSelected token (3.0:1 on black). The divider token, which the full fan
               under upstream's strength glyph has in the lists, is darker (1.85:1): the arcs are thin, about 3 px on
               the entity pages
**/

import QtQuick 2.15

import Wifi.SignalStrength 1.0

Item {
    id: root

    property int size: 60
    property bool connected: true
    property int strength: SignalStrength.NONE
    property color color: colors.textPrimary
    property color trackColor: colors.surfaceSelected

    // how many of the three arcs are lit; the dot is lit with the first arc
    readonly property int litArcs: {
        if (!root.connected) {
            return 0;
        }
        switch (root.strength) {
        case SignalStrength.WEAK:
            return 1;
        case SignalStrength.OK:
        case SignalStrength.GOOD:
            return 2;
        case SignalStrength.EXCELLENT:
            return 3;
        default:
            return 0;
        }
    }

    // The geometry, in pixels, for a box of `size` (designed at 60): the dot's centre, its radius, the arcs' radii
    // and stroke. Tests read these to find the pixels of each part.
    readonly property real unit: root.size / 60
    readonly property real dotX: 30 * unit
    readonly property real dotY: 41 * unit
    readonly property real dotRadius: 3 * unit
    readonly property var arcRadii: [9 * unit, 16 * unit, 23 * unit]
    readonly property real arcStroke: 4 * unit

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    onLitArcsChanged: fan.requestPaint()
    onColorChanged: fan.requestPaint()
    onTrackColorChanged: fan.requestPaint()
    onSizeChanged: fan.requestPaint()

    Canvas {
        id: fan
        objectName: "wifiFan"
        anchors.fill: parent
        antialiasing: true

        onPaint: {
            var ctx = getContext("2d");
            ctx.reset();

            // lit and unlit parts differ by colour, both opaque (design system: emphasis by token, not by opacity)
            function style(lit) {
                var c = lit ? root.color : root.trackColor;
                ctx.strokeStyle = c;
                ctx.fillStyle = c;
            }

            // the arcs open upwards: 45 degrees to each side of straight up
            ctx.lineWidth = root.arcStroke;
            ctx.lineCap = "round";
            for (var i = 0; i < root.arcRadii.length; ++i) {
                style(i < root.litArcs);
                ctx.beginPath();
                ctx.arc(root.dotX, root.dotY, root.arcRadii[i], Math.PI * 1.25, Math.PI * 1.75, false);
                ctx.stroke();
            }

            style(root.litArcs > 0);
            ctx.beginPath();
            ctx.arc(root.dotX, root.dotY, root.dotRadius, 0, Math.PI * 2, false);
            ctx.fill();
        }
    }

    // the slash of a lost connection, as the status bar has always drawn it
    Rectangle {
        objectName: "wifiStrikethrough"
        anchors.centerIn: parent
        width: 30
        height: 2
        color: colors.red
        rotation: -45
        transformOrigin: Item.Center
        visible: !root.connected
    }
}
