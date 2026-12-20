#!/usr/bin/env python3
# Copyright (c) 2026 madalone. Drift check for the "%1 is unavailable" banner and its setting.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Drift check for the "%1 is unavailable" banner of tiles, buttons and page widgets (v1.7.0).

History
-------
Settings -> User interface -> Messages -> "Show offline banners" (v1.6.3) turns off the short banner that a tile or
button shows when it is pressed for a device that is unavailable. The setting only works where the banner is raised
through ui.notification.showUnavailableBanner() (QML) or Notification::createUnavailableBanner() (C++). Upstream
raises it with the plain ui.createNotification(), and each new widget it adds does so too: NumberWidget.qml and
SliderWidget.qml in v0.85, ToggleWidget.qml and ColorWheelWidget.qml in v0.89. Such a file merges without a conflict
and looks right, but its banner ignores the setting.

What is checked, in seconds and without Qt, in live code (comments don't count):
  - no createNotification(...) under src/ has the text "%1 is unavailable" among its arguments;
  - the files in ROUTED still raise the banner through our function, as often as listed there (a merge that took
    upstream's block back, or reworded the text, shows up here).

It is a text check. It does not see a text that reaches the call through a variable, nor a banner with another wording:
after a merge, read the new upstream files (docs/UPSTREAM_MERGE.md, "New upstream files we haven't touched"). "%1 is
unavailable, its state cannot be changed" (Activity.qml) is another message on purpose: it always shows.

Wired into CI as the fast job "unavailable-banner" in .github/workflows/test.yml, with --self-test.

Exit codes: 0 - in place; 1 - something is missing or changed, or the self-test failed; 2 - a file was not found.

Usage:
  python3 tools/check_unavailable_banner.py [--root DIR]
  python3 tools/check_unavailable_banner.py --self-test
"""

import argparse
import re
import sys
from pathlib import Path

TEXT = re.compile(r"""(["'])%1 is unavailable\1""")  # the whole literal, in either kind of quotes
PLAIN_CALL = re.compile(r"\bcreateNotification\s*\(")
QML_ROUTE = "ui.notification.showUnavailableBanner("
CPP_ROUTE = "Notification::createUnavailableBanner("

# file -> (our call, how many of them raise the text)
ROUTED = {
    "src/qml/components/entities/Base.qml": (QML_ROUTE, 3),
    "src/qml/components/NumberWidget.qml": (QML_ROUTE, 1),
    "src/qml/components/SliderWidget.qml": (QML_ROUTE, 1),
    "src/qml/components/ToggleWidget.qml": (QML_ROUTE, 1),
    "src/qml/components/ColorWheelWidget.qml": (QML_ROUTE, 1),
    "src/ui/entity/entityController.cpp": (CPP_ROUTE, 1),
}


def live_code(text: str) -> str:
    """The text with every // and /* */ comment blanked; strings, length and line breaks are kept."""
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
        elif text.startswith("//", i) or text.startswith("/*", i):
            end = text.find("\n" if text[i + 1] == "/" else "*/", i + 2)
            j = n if end < 0 else end + (0 if text[i + 1] == "/" else 2)
            out.append("".join("\n" if ch == "\n" else " " for ch in text[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def arguments(live: str, start: int) -> str:
    """The text between the parenthesis at or after `start` and the one that closes it (parentheses inside a string
    don't count)."""
    open_at = live.index("(", start)
    depth, i = 0, open_at
    while i < len(live):
        c = live[i]
        if c in "\"'":
            j = i + 1
            while j < len(live) and live[j] != c and live[j] != "\n":
                j += 2 if live[j] == "\\" else 1
            i = j
        elif c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
            if depth == 0:
                return live[open_at + 1:i]
        i += 1
    return live[open_at + 1:]


def check(texts: dict) -> list:
    """`texts`: every QML and C++ file under src, path -> text. Returns (kind, message) pairs."""
    found = []
    live = {rel: live_code(text) for rel, text in texts.items()}
    for rel in sorted(live):
        for m in PLAIN_CALL.finditer(live[rel]):
            if TEXT.search(arguments(live[rel], m.start())):
                line = live[rel].count("\n", 0, m.start()) + 1
                found.append(("plain", f"{rel}:{line}: raises the '%1 is unavailable' banner with the plain "
                                       f"createNotification(): it would show with 'Show offline banners' off. Use "
                                       f"{QML_ROUTE}...) (QML) or {CPP_ROUTE}...) (C++), and list the file in ROUTED."))
    for rel, (route, expected) in ROUTED.items():
        calls = [m.start() for m in re.finditer(re.escape(route), live[rel])]
        count = sum(TEXT.search(arguments(live[rel], at)) is not None for at in calls)
        if count != expected:
            found.append(("routed", f"{rel}: {count} instead of {expected} `{route}...)` with the text "
                                    f"'%1 is unavailable'."))
    return found


def self_test(texts: dict) -> int:
    """Breaks one piece at a time, in memory, and expects the check to name it; and the harmless cases stay quiet."""
    found = check(texts)
    if found:
        print("Unavailable banner, self-test: the files don't pass the check as they are:")
        for _, message in found:
            print(f"  - {message}")
        return 1
    plain = 'ui.createNotification(qsTr("%1 is unavailable").arg(entityObj.name), true);'
    cases = []  # (what, file, broken text, kind, a piece of the message)
    for rel, (route, _) in ROUTED.items():
        upstream = "ui.createNotification(" if route == QML_ROUTE else "Notification::createNotification("
        cases.append((f"{rel}: upstream's plain call back", rel, texts[rel].replace(route, upstream, 1), "plain", rel))
        cases.append((f"{rel}: our call commented out", rel, texts[rel].replace(route, "// " + route, 1), "routed",
                      "instead of"))
        cases.append((f"{rel}: the text reworded", rel, texts[rel].replace('"%1 is unavailable"', '"%1 is offline"'), "routed",
                      "0 instead of"))
    new = "src/qml/components/NewWidget.qml"
    cases.append(("a new file with the plain call", new, plain, "plain", new + ":1"))
    cases.append(("a new file, single quotes", new, plain.replace('"', "'"), "plain", new + ":1"))
    cases.append(("a new file, the call over several lines", new,
                  'ui.createNotification(\n    qsTr("%1 is unavailable")\n        .arg(name(")")),\n    true);', "plain",
                  new + ":1"))
    failed = 0
    for what, rel, broken, kind, piece in cases:
        if broken == texts.get(rel):
            print(f"  SELF-TEST OUT OF STEP: could not break: {what}")
            failed += 1
        elif not any(k == kind and piece in message for k, message in check({**texts, rel: broken})):
            print(f"  SELF-TEST FAILED: broke: {what}; no `{kind}` message with `{piece}`")
            failed += 1
    quiet = {"a comment": "// " + plain, "another message": 'ui.createNotification(qsTr("Profile is restricted"), true);',
             "the longer message": 'ui.createNotification(qsTr("%1 is unavailable, its state cannot be changed"), true);',
             "the text after another call": 'ui.createNotification(qsTr("Done")); label.text = qsTr("%1 is unavailable");'}
    for what, text in quiet.items():
        if check({**texts, new: text}):
            print(f"  SELF-TEST FAILED: reported although harmless: {what}")
            failed += 1
    total = len(cases) + len(quiet)
    print(f"Unavailable banner, self-test: {'FAILED' if failed else 'OK'} ({total - failed} of {total} cases)")
    return 1 if failed else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1],
                        help="repository root to check (default: this repository)")
    parser.add_argument("--self-test", action="store_true",
                        help="prove that each check can fail, on copies of the files in memory")
    args = parser.parse_args()
    root = args.root.resolve()
    texts = {p.relative_to(root).as_posix(): p.read_text(encoding="utf-8")
             for pattern in ("*.qml", "*.cpp", "*.h") for p in sorted((root / "src").rglob(pattern))}
    missing = [rel for rel in ROUTED if rel not in texts]
    for rel in missing:
        print(f"FILE NOT FOUND: {root / rel}")
    if missing:
        return 2
    if args.self_test:
        return self_test(texts)
    found = check(texts)
    if found:
        print("Unavailable banner: DRIFT")
        for _, message in found:
            print(f"  - {message}")
        return 1
    print(f"Unavailable banner: OK ({len(ROUTED)} files use our call, no plain call in {len(texts)} files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
