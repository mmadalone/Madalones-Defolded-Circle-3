#!/usr/bin/env python3
# Copyright (c) 2026 madalone. Drift check for the WiFi strength icon in the upstream files that show it.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Drift check for the WiFi strength icon (v1.6.6) in the upstream files that show it.

History
-------
Upstream shows the WiFi signal strength by laying a strength glyph ("uc:wifi-01", "-02", "-03", or "uc:wifi-weak",
"uc:wifi-fair") over the full fan ("uc:wifi"). A custom UI is built with the free icon font, which has no glyph for a
partial fan: each of those names is the full fan there (resources/icons/icon-mapping.json and icon-fallback.json).
Up to v1.6.5 every strength therefore looked like full strength. Since v1.6.6 our own component draws the fan,
src/qml/components/overlays/WifiStrengthIcon.qml, and three upstream files use it in place of the glyph pair:

  - src/qml/components/StatusBar.qml                (the status bar's always-visible icon)
  - src/qml/settings/settings/WifiNetworkList.qml   (each row of the list of networks)
  - src/qml/settings/settings/WifiJoin.qml          (the sheet for joining a network)

The component and our own WifiStatusChip.qml are tested in test/qml (tst_wifi_strength_icon.qml,
tst_wifi_status_chip.qml). No test loads the three upstream files, which need most of the application around them. A
merge of a new upstream version rewrites them, and taking upstream's block back puts the glyph pair back without a
failing test. This check runs in seconds without Qt and names what is missing, file by file:

  - the import `import "qrc:/components/overlays" as Overlays`;
  - an `Overlays.WifiStrengthIcon { ... }` block that holds the lines listed in ICONS below, each as a whole line of
    live code (the status bar: the connection and the current network's strength; the list: the row's network; the
    join sheet: the network being joined; in the last two also the id that their neighbours anchor to);
  - no partial-strength glyph name in live code anywhere in the file;
  - resources/qrc/main.qrc lists the component;
  - no other file under src/qml names a partial-strength glyph in live code (a new place that upstream adds would
    show full strength for every signal), except the files in GLYPHS_ALLOWED_IN.

Comments are not live code, so a commented-out line is reported as missing and the glyph names may be mentioned in a
comment. It is a text check: a harmless reformat of these lines also trips it. Then compare with the list below and
update this script. What it cannot see: whether the icon is visible, where it sits, and whether the values it is bound
to are right. For that, look at the status bar and at Settings -> WiFi in the desktop simulator or on a remote
(docs/UPSTREAM_MERGE.md).

Wired into CI as the fast job "wifi-icon" in .github/workflows/test.yml, with --self-test.

Exit codes:
  0 - everything is in place.
  1 - something is missing or changed (each item is listed), or the self-test failed.
  2 - a file was not found (the repository layout changed).

Usage:
  python3 tools/check_wifi_icon.py [--root DIR]
  python3 tools/check_wifi_icon.py --self-test
"""

import argparse
import re
import sys
from pathlib import Path

STATUS_BAR = "src/qml/components/StatusBar.qml"
NETWORK_LIST = "src/qml/settings/settings/WifiNetworkList.qml"
JOIN_SHEET = "src/qml/settings/settings/WifiJoin.qml"
QRC = "resources/qrc/main.qrc"
FILES = (STATUS_BAR, NETWORK_LIST, JOIN_SHEET, QRC)

IMPORT = 'import "qrc:/components/overlays" as Overlays'
ICON_HEAD = "Overlays.WifiStrengthIcon"
QRC_ENTRY = '<file alias="components/overlays/WifiStrengthIcon.qml">'
# the names upstream lays over the full fan; in the free icon font each one is the full fan
PARTIAL_GLYPHS = re.compile(r"""["']uc:wifi-(?:01|02|03|weak|fair)["']""")

# file -> (what the place is, the lines its icon must hold with what each one is for)
ICONS = {
    STATUS_BAR: ("the status bar", (
        ("connected: Wifi.isConnected", "the red slash would not follow the connection"),
        ("strength: Wifi.currentNetwork.signalStrength", "the arcs would not follow the signal"),
    )),
    NETWORK_LIST: ("the list of networks", (
        ("id: currentNetworkStrenght", "the discs behind the icon and the row's text anchor to this id"),
        ("strength: modelData.signalStrength", "every network would show the same strength"),
    )),
    JOIN_SHEET: ("the sheet for joining a network", (
        ("id: currentNetworkStrenght", "the row's height and the network's name anchor to this id"),
        ("strength: wifiJoin.wifiNetwork.signalStrength", "the sheet would not show the network's strength"),
    )),
}

# May still name a partial-strength glyph: the warning fan in the title of the entity pages, which shows no strength
# (it is visible only without a connection or without a usable signal).
GLYPHS_ALLOWED_IN = ("src/qml/components/entities/TitleStatus.qml",)

KINDS = ("import", "icon", "line", "glyph", "glyph-elsewhere", "qrc")


class Findings(list):
    """(kind, message) pairs."""

    def add(self, kind: str, message: str) -> None:
        assert kind in KINDS, kind
        self.append((kind, message))


def has_line(text: str, stmt: str) -> bool:
    """`stmt` as a whole line of code (indentation before it, nothing but blanks after it)."""
    return re.search(r"^[ \t]*" + re.escape(stmt) + r"[ \t]*$", text, re.MULTILINE) is not None


def block_after(text: str, start: int) -> str:
    """The text from `start` to the brace that closes the first `{` at or after it (empty if unbalanced)."""
    open_at = text.find("{", start)
    if open_at < 0:
        return ""
    depth = 0
    for i in range(open_at, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return text[start:i + 1]
    return ""


def qml_live(text: str) -> str:
    """QML with every comment blanked, // ... and /* ... */, so that a statement parked inside one is not live code.
    The text keeps its length and its line breaks. String literals are left as they are (a // or /* inside one starts
    no comment). The same function as in tools/check_undock_wiring.py."""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            out.append(text[i:j])
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append("".join("\n" if ch == "\n" else " " for ch in text[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def icon_blocks(live: str) -> list:
    """Every `Overlays.WifiStrengthIcon { ... }` whose head starts a line of live code."""
    heads = re.finditer(r"^[ \t]*" + re.escape(ICON_HEAD) + r"\s*\{", live, re.MULTILINE)
    return [block_after(live, m.start()) for m in heads]


def check_qml(rel: str, text: str) -> Findings:
    found = Findings()
    place, lines = ICONS[rel]
    live = qml_live(text)

    if not has_line(live, IMPORT):
        found.add("import", f"{rel}: no `{IMPORT}` any more: `{ICON_HEAD}` would not resolve and the file would "
                            f"not load.")

    blocks = icon_blocks(live)
    if not blocks:
        found.add("icon", f"{rel}: no `{ICON_HEAD} {{ ... }}` any more: {place} would show upstream's glyph pair, "
                          f"which is the full fan for every strength in a custom UI.")
    else:
        # the block that holds the most of the expected lines is the one meant
        best = max(blocks, key=lambda block: sum(has_line(block, stmt) for stmt, _ in lines))
        for stmt, why in lines:
            if not has_line(best, stmt):
                found.add("line", f"{rel}: the `{ICON_HEAD}` of {place} lost the line `{stmt}`: {why}.")

    for m in PARTIAL_GLYPHS.finditer(live):
        line_no = live.count("\n", 0, m.start()) + 1
        found.add("glyph", f"{rel}:{line_no}: the strength glyph {m.group(0)} is back: in the icon font a custom UI "
                           f"gets it is the full fan, so it shows full strength whatever the signal is.")
    return found


def check(texts: dict, others: dict) -> Findings:
    """`texts`: the files of FILES; `others`: every QML file under src/qml, path -> text."""
    found = Findings()
    for rel in ICONS:
        found.extend(check_qml(rel, texts[rel]))
    if QRC_ENTRY not in texts[QRC]:
        found.add("qrc", f"{QRC}: no entry `{QRC_ENTRY}`: the component would not be in the application.")
    for rel in sorted(others):
        if rel in ICONS or rel in GLYPHS_ALLOWED_IN:
            continue
        live = qml_live(others[rel])
        for m in PARTIAL_GLYPHS.finditer(live):
            line_no = live.count("\n", 0, m.start()) + 1
            found.add("glyph-elsewhere",
                      f"{rel}:{line_no}: names the strength glyph {m.group(0)}, which is the full fan in the icon "
                      f"font a custom UI gets. If the place shows WiFi strength, use `{ICON_HEAD}` there and list "
                      f"the file in ICONS; if it shows none, add the file to GLYPHS_ALLOWED_IN.")
    return found


def report(found: Findings) -> None:
    for _, message in found:
        print(f"  - {message}")


def self_test(texts: dict, others: dict) -> int:
    """Breaks one piece at a time, in memory, and expects the check to name it."""
    found = check(texts, others)
    if found:
        print("WiFi strength icon, self-test: the files don't pass the check as they are, so nothing was broken on "
              "purpose. The check found:")
        report(found)
        return 1

    def once(text, old, new):
        """`old` replaced by `new` if it is there exactly once (otherwise the text as it was: out of step)."""
        return text.replace(old, new) if text.count(old) == 1 else text

    cases = []  # (what was broken, file, the broken text, the kind of message expected, a piece of that message)
    for rel, (place, lines) in ICONS.items():
        text = texts[rel]
        cases += [
            (f"{place}: the import removed", rel, once(text, IMPORT + "\n", ""), "import", "would not resolve"),
            (f"{place}: the import commented out", rel, once(text, IMPORT, "// " + IMPORT), "import",
             "would not resolve"),
            (f"{place}: the icon replaced by a glyph", rel,
             once(text, ICON_HEAD + " {", 'Components.Icon {\n    icon: "uc:wifi"'), "icon", "glyph pair"),
            (f"{place}: a strength glyph laid over the icon again", rel,
             once(text, ICON_HEAD + " {", 'Components.Icon { icon: "uc:wifi-02"; size: 60 }\n' + ICON_HEAD + " {"),
             "glyph", "is back"),
            (f"{place}: the other pair of glyph names", rel,
             once(text, ICON_HEAD + " {", "Components.Icon { icon: 'uc:wifi-weak'; size: 60 }\n" + ICON_HEAD + " {"),
             "glyph", "is back"),
        ]
        for stmt, why in lines:
            name = stmt.split(":")[0]
            cases += [
                (f"{place}: `{name}` removed", rel, once(text, stmt, ""), "line", why),
                (f"{place}: `{name}` commented out", rel, once(text, stmt, "// " + stmt), "line", why),
            ]
            if name != "id":
                cases.append((f"{place}: `{name}` bound to a fixed value", rel,
                              once(text, stmt, f"{name}: 4"), "line", why))
    cases.append(("the component out of the resource file", QRC,
                  once(texts[QRC], QRC_ENTRY, '<file alias="components/overlays/Gone.qml">'), "qrc",
                  "would not be in the application"))

    failed = 0
    for what, rel, broken, kind, expected in cases:
        if broken == texts[rel]:
            print(f"  SELF-TEST OUT OF STEP: could not break: {what} ({rel} no longer holds it as this script expects)")
            failed += 1
            continue
        result = check({**texts, rel: broken}, others)
        if not any(k == kind and expected in message for k, message in result):
            print(f"  SELF-TEST FAILED: broke: {what}; the check gave no `{kind}` message with `{expected}`, it said: "
                  f"{[message for _, message in result]}")
            failed += 1

    # another file that names a strength glyph is reported; the allowed file and a comment are not
    new_place = "src/qml/components/NewWifiPlace.qml"
    stack = 'Components.Icon { icon: "uc:wifi-02"; size: 60 }'
    cases.append(("a new file with a strength glyph", new_place, stack, "glyph-elsewhere", "names the strength glyph"))
    result = check(texts, {**others, new_place: stack})
    if not any(k == "glyph-elsewhere" and new_place in message for k, message in result):
        print("  SELF-TEST FAILED: a new file that names a strength glyph was not reported")
        failed += 1
    quiet = check(texts, {**others, GLYPHS_ALLOWED_IN[0]: stack, "src/qml/components/Commented.qml": "// " + stack})
    if quiet:
        print(f"  SELF-TEST FAILED: the allowed file or a comment was reported: {[message for _, message in quiet]}")
        failed += 1
    uncovered = [kind for kind in KINDS if kind not in {case[3] for case in cases}]
    for kind in uncovered:
        print(f"  SELF-TEST INCOMPLETE: no case breaks anything that gives a `{kind}` message")
    if failed or uncovered:
        print(f"WiFi strength icon, self-test: FAILED ({failed} of {len(cases)} cases, {len(uncovered)} of "
              f"{len(KINDS)} kinds of message without a case)")
        return 1
    print(f"WiFi strength icon, self-test: OK ({len(cases)} broken pieces, each one named; all {len(KINDS)} kinds of "
          f"message have a case)")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1],
                        help="repository root to check (default: this repository)")
    parser.add_argument("--self-test", action="store_true",
                        help="prove that each check can fail, on copies of the files in memory")
    args = parser.parse_args()
    root = args.root.resolve()

    missing = [root / rel for rel in FILES if not (root / rel).exists()]
    if missing:
        for p in missing:
            print(f"FILE NOT FOUND: {p}")
        return 2
    texts = {rel: (root / rel).read_text(encoding="utf-8") for rel in FILES}
    others = {p.relative_to(root).as_posix(): p.read_text(encoding="utf-8")
              for p in sorted((root / "src" / "qml").rglob("*.qml"))}

    if args.self_test:
        return self_test(texts, others)

    found = check(texts, others)
    if found:
        print("WiFi strength icon: DRIFT")
        report(found)
        print("See the list at the top of tools/check_wifi_icon.py and docs/UPSTREAM_MERGE.md.")
        return 1
    scanned = len([rel for rel in others if rel not in ICONS and rel not in GLYPHS_ALLOWED_IN])
    print(f"WiFi strength icon: OK ({', '.join(rel for rel in ICONS)}, {QRC}; no strength glyph in {scanned} other "
          f"QML files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
