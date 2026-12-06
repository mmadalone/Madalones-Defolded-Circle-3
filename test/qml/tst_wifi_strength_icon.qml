// Copyright (c) 2026 madalone. v1.6.6 — WifiStrengthIcon, the WiFi fan the UI draws itself (status bar, entity
// pages, the list of networks, the sheet for joining one). Up to v1.6.5 those laid a strength glyph ("uc:wifi-01/02/03",
// "uc:wifi-weak/fair") over the full fan; in the icon font a custom UI gets, each of them is the full fan, so every
// strength looked the same.
// The tests read the icon's state (litArcs, the slash) and the pixels of its own canvas: each arc's and the dot's, and
// the gaps between the arcs (a full-fan glyph has none to tell apart).
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtTest 1.2

import Wifi.SignalStrength 1.0

import "qrc:/components/overlays" as Overlays

Item {
    id: testRoot
    width: 300
    height: 200

    Overlays.WifiStrengthIcon { id: icon60; x: 10; y: 10; size: 60 }    // the status bar's, the list's, the join sheet's
    Overlays.WifiStrengthIcon { id: icon40; x: 100; y: 10; size: 40 }   // the entity pages' chip
    Overlays.WifiStrengthIcon { id: trackIcon; x: 180; y: 10; size: 60; trackColor: colors.red }  // a caller's own track

    function findByObjectName(item, name) {
        if (item.objectName === name) return item;
        var kids = item.children || [];
        for (var i = 0; i < kids.length; i++) {
            var found = findByObjectName(kids[i], name);
            if (found) return found;
        }
        return null;
    }

    TestCase {
        id: tc
        name: "WifiStrengthIcon"
        when: windowShown

        readonly property var strengths: [
            { tag: "NONE", strength: SignalStrength.NONE, arcs: 0 },
            { tag: "WEAK", strength: SignalStrength.WEAK, arcs: 1 },
            { tag: "OK", strength: SignalStrength.OK, arcs: 2 },
            { tag: "GOOD", strength: SignalStrength.GOOD, arcs: 2 },
            { tag: "EXCELLENT", strength: SignalStrength.EXCELLENT, arcs: 3 }
        ]
        readonly property var icons: [icon60, icon40]

        function init() {
            var all = [icon60, icon40, trackIcon];
            for (var i = 0; i < all.length; ++i) {
                all[i].connected = true;
                all[i].strength = SignalStrength.NONE;
                all[i].color = colors.textPrimary;
            }
        }

        function label(icon) {
            return "size " + icon.size;
        }

        // The most opaque (then the reddest) of the 3x3 pixels around (x, y) of the icon's canvas, as {a, r, g, b} in
        // 0..1. The canvas's own bitmap: no window grab, the same on every renderer.
        function peak(icon, x, y) {
            var canvas = findByObjectName(icon, "wifiFan");
            var d = canvas.getContext("2d").getImageData(Math.round(x) - 1, Math.round(y) - 1, 3, 3).data;
            var best = -1;
            for (var i = 0; i < d.length; i += 4) {
                if (best < 0 || d[i + 3] > d[best + 3] || (d[i + 3] === d[best + 3] && d[i] > d[best])) best = i;
            }
            return { a: d[best + 3] / 255, r: d[best] / 255, g: d[best + 1] / 255, b: d[best + 2] / 255 };
        }

        // the faintest pixel on the vertical line from arc `inner` up to arc `inner + 1`: the gap between them
        function gap(icon, inner) {
            var canvas = findByObjectName(icon, "wifiFan");
            var x = Math.round(icon.dotX);
            var y0 = Math.ceil(icon.dotY - icon.arcRadii[inner + 1]), y1 = Math.floor(icon.dotY - icon.arcRadii[inner]);
            var d = canvas.getContext("2d").getImageData(x, y0, 1, y1 - y0 + 1).data;
            var least = 1;
            for (var i = 0; i < d.length; i += 4) least = Math.min(least, d[i + 3] / 255);
            return least;
        }

        // "lit", "dim" or "none" for a part of the icon: both lit and unlit parts are opaque, the lit ones in the
        // light text colour, the unlit ones in a dark grey
        function look(level) {
            if (level.a < 0.5) return "none";
            return level.r > 0.6 ? "lit" : "dim";
        }

        // what is drawn: "dot arc1 arc2 arc3", each lit or dim, and whether the two gaps are empty
        function drawn(icon) {
            var parts = [look(peak(icon, icon.dotX, icon.dotY))];
            for (var i = 0; i < 3; ++i) parts.push(look(peak(icon, icon.dotX, icon.dotY - icon.arcRadii[i])));
            return parts.join(" ") + (gap(icon, 0) < 0.05 && gap(icon, 1) < 0.05 ? " gaps" : " NO-GAPS");
        }

        function expected(arcs) {
            var parts = [arcs > 0 ? "lit" : "dim"];
            for (var i = 0; i < 3; ++i) parts.push(i < arcs ? "lit" : "dim");
            return parts.join(" ") + " gaps";
        }

        // the canvas repaints after a change: what it shows once it shows `want`, or what it still shows after 3 s
        function drawnOnce(icon, want) {
            for (var n = 0; n < 60 && drawn(icon) !== want; ++n) wait(50);
            return drawn(icon);
        }

        // the outer arc's top pixel once `ok(pixel)` holds, or as it still is after 3 s
        function outerArcOnce(icon, ok) {
            var p = null;
            for (var n = 0; n < 60; ++n) {
                p = peak(icon, icon.dotX, icon.dotY - icon.arcRadii[2]);
                if (ok(p)) break;
                wait(50);
            }
            return p;
        }

        function near(value, want) { return Math.abs(value - want) < 0.04; }

        function test_litArcs_data() { return tc.strengths; }
        function test_litArcs(d) {
            for (var i = 0; i < tc.icons.length; ++i) {
                tc.icons[i].strength = d.strength;
                compare(tc.icons[i].litArcs, d.arcs, label(tc.icons[i]));
                compare(findByObjectName(tc.icons[i], "wifiStrikethrough").visible, false, "no slash while connected");
            }
        }

        function test_drawn_data() { return tc.strengths; }
        function test_drawn(d) {
            for (var i = 0; i < tc.icons.length; ++i) {
                tc.icons[i].strength = d.strength;
                compare(drawnOnce(tc.icons[i], expected(d.arcs)), expected(d.arcs), label(tc.icons[i]));
            }
        }

        // every strength looks different from full, except EXCELLENT, and "no signal" is not "not connected"
        function test_strengthsCanBeToldApart() {
            var seen = {};
            for (var i = 0; i < tc.strengths.length; ++i) {
                icon60.strength = tc.strengths[i].strength;
                seen[tc.strengths[i].tag] = drawnOnce(icon60, expected(tc.strengths[i].arcs));
            }
            verify(seen.NONE !== seen.WEAK && seen.WEAK !== seen.OK && seen.OK !== seen.EXCELLENT,
                   JSON.stringify(seen));
            compare(seen.OK, seen.GOOD, "OK and GOOD share two arcs, as the glyphs did");
            compare(seen.EXCELLENT, "lit lit lit lit gaps");
            icon60.connected = false;
            compare(drawnOnce(icon60, expected(0)), seen.NONE, "not connected: nothing lit, like no signal");
            compare(findByObjectName(icon60, "wifiStrikethrough").visible, true, "the slash tells them apart");
        }

        // The colours are the design system's tokens, both opaque: lit parts in textPrimary, unlit parts in
        // surfaceSelected. Not the lit colour at a lower opacity.
        function test_coloursAreTheTokens() {
            for (var i = 0; i < tc.icons.length; ++i) {
                var icon = tc.icons[i];
                compare(Qt.colorEqual(icon.color, colors.textPrimary), true, "lit: textPrimary");
                compare(Qt.colorEqual(icon.trackColor, colors.surfaceSelected), true, "unlit: surfaceSelected");
                icon.strength = SignalStrength.WEAK;
                compare(drawnOnce(icon, expected(1)), expected(1), label(icon));
                var lit = peak(icon, icon.dotX, icon.dotY - icon.arcRadii[0]);
                var unlit = peak(icon, icon.dotX, icon.dotY - icon.arcRadii[2]);
                verify(lit.a > 0.9 && near(lit.r, colors.textPrimary.r) && near(lit.g, colors.textPrimary.g)
                       && near(lit.b, colors.textPrimary.b), label(icon) + " lit arc: " + JSON.stringify(lit));
                verify(unlit.a > 0.9 && near(unlit.r, colors.surfaceSelected.r)
                       && near(unlit.g, colors.surfaceSelected.g) && near(unlit.b, colors.surfaceSelected.b),
                       label(icon) + " unlit arc: " + JSON.stringify(unlit));
            }
        }

        // a caller's own trackColor is used for the unlit parts, and only for them
        function test_trackColour() {
            trackIcon.strength = SignalStrength.NONE;
            var unlit = outerArcOnce(trackIcon, function(p) { return p.r > 0.8 && p.g < 0.5; });
            verify(unlit.a > 0.9 && unlit.r > 0.8 && unlit.g < 0.5, "unlit, in the caller's red: " + JSON.stringify(unlit));
            trackIcon.strength = SignalStrength.EXCELLENT;
            var lit = outerArcOnce(trackIcon, function(p) { return p.g > 0.6; });
            verify(lit.a > 0.9 && near(lit.g, colors.textPrimary.g), "lit, in the lit colour: " + JSON.stringify(lit));
        }

        function test_notConnected_data() { return tc.strengths; }
        function test_notConnected(d) {
            for (var i = 0; i < tc.icons.length; ++i) {
                var icon = tc.icons[i];
                icon.strength = d.strength;
                icon.connected = false;
                compare(icon.litArcs, 0, "nothing lit, whatever the last strength was");
                var slash = findByObjectName(icon, "wifiStrikethrough");
                compare(slash.visible, true, "the slash");
                compare(slash.width, 30);
                compare(slash.height, 2);
                compare(slash.rotation, -45);
                compare(Qt.colorEqual(slash.color, colors.red), true, "red");
                compare(drawnOnce(icon, expected(0)), expected(0), label(icon));
            }
        }

        // the icon takes the box an Icon of the same size takes, in a layout and with anchors
        function test_size() {
            compare(icon60.width, 60);
            compare(icon60.height, 60);
            compare(icon60.implicitWidth, 60);
            compare(icon40.width, 40);
            compare(icon40.implicitHeight, 40);
            var canvas = findByObjectName(icon40, "wifiFan");
            compare(canvas.width, 40);
            compare(canvas.height, 40);
            // the fan stays inside its box
            verify(icon40.dotY + icon40.dotRadius <= 40 && icon40.dotY - icon40.arcRadii[2] - icon40.arcStroke / 2 >= 0);
            verify(icon60.dotX - icon60.arcRadii[2] - icon60.arcStroke / 2 >= 0);
        }

        // a change of the lit colour repaints (the status bar never changes it; a caller could)
        function test_colourChangeRepaints() {
            icon60.strength = SignalStrength.EXCELLENT;
            compare(drawnOnce(icon60, expected(3)), expected(3));
            icon60.color = colors.red;
            var canvas = findByObjectName(icon60, "wifiFan");
            var dot = null;
            for (var n = 0; n < 60; ++n) {
                dot = canvas.getContext("2d").getImageData(Math.round(icon60.dotX), Math.round(icon60.dotY), 1, 1).data;
                if (dot[0] > 200 && dot[1] < 120) break;
                wait(50);
            }
            verify(dot[0] > 200 && dot[1] < 120, "the dot is red: " + dot[0] + "," + dot[1] + "," + dot[2]);
        }
    }
}
