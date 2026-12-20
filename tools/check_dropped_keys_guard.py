#!/usr/bin/env python3
# Copyright (c) 2026 madalone. Drift check for the keys the screensaver still has down when it closes.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Drift check for the keys the screensaver still has down when it closes (v1.6.5).

History
-------
InputController routes a key to the item that had the input at its press: the auto-repeat presses and the release of
that key go to the same item, or, once that item is destroyed, to the item in front. The screensaver is destroyed
right after it closes, and something else can close it under a key that is still down (a wake, a lift, a tap, another
key). Up to v1.6.4 the page behind then got the rest of that hold: a held BACK went back page by page, a cover page
opened its blind on the release.

Since v1.6.5 the screensaver's onClosed hands the keys it still has down to InputController::dropPendingKeys(). Those
keys become the controller's own: their auto-repeat presses only count as activity and are consumed, and their release
goes out with the controller as its owner, so it reaches no scope but still reaches the handlers that listen to every
owner (main.qml's VOICE handler has to see the release of a press it saw).

src/ui/inputController.{h,cpp} are upstream files. A merge that drops all of it, or only the block in eventFilter()
or the onClosed line, still builds. The behaviour is tested on the real controller by
test/screensaver/test_input_controller_dropped_keys.cpp and by test/qml/tst_screensaver_keys.qml (the real
ChargingScreen.qml and ButtonNavigation.qml). This check runs in seconds without Qt, so a merge that drops a part is
named at once. It checks:

  - src/ui/inputController.h declares `Q_INVOKABLE void dropPendingKeys(QObject* owner);` in the public part of the
    class (QML calls it, and QML does not see a private method);
  - src/ui/inputController.cpp: dropPendingKeys() re-points the entries of `owner` in m_keyOwner at the controller
    (`if (it.value().data() == owner) {` and `it.value() = this;`);
  - eventFilter(), KeyPress branch: the block `if (keyEvent->isAutoRepeat() && m_keyOwner.value(key).data() == this) {`
    sits after `cancelDeferredRelease(key);` and before `setKeypadActive(true);`, holds `emit keyPressed(mappedKey);`,
    `event->accept();` and `return true;`, and emits no keyPressedFor;
  - upstream's own lines the design relies on are still there: `m_keyOwner[key] = owner;` (a new press overwrites
    the mark), `QPointer<QObject> owner = m_keyOwner.take(key);` and `emit keyReleasedFor(owner.data(), mappedKey);`
    (the release takes the mark and goes out with it), and `timer->setInterval(150);` (how long a release flagged as
    auto-repeat is held back: the C++ test has a copy of that time);
  - src/qml/components/ChargingScreen.qml: the onClosed that gives the input back
    (`if (buttonNavigation) buttonNavigation.releaseControl();`) also calls
    `if (buttonNavigation) ui.inputController.dropPendingKeys(buttonNavigation.scope);`. The order of the two is not
    checked: the keys stay the popup's until it is destroyed, so the drop works before or after it.

Since v1.7.1, "Buttons pass through" (Settings → Screensaver): the screensaver registers the keys that pass, and the
screens a key may go to (main.qml's passThroughScreens(): the home screen and an entity's own screen, whose file
upstream keeps under .../deviceclass/), with InputController::setPassThroughKeys() when it opens. A fresh press of such
a key while it is in front is handed to the screen behind before any handler sees it (passKeyThrough(), called in
eventFilter()'s KeyPress branch), but only when the item upstream's updateActive() then picks IS one of those screens:
a dialog left open under the screensaver (the power-off dialog, "… is not responding — Try again"), a sheet in a
screen container (the page menu: OK on a revealed delete deletes the page) or a menu nested in a screen never gets
it. The check also looks for:

  - src/ui/inputController.h: `Q_INVOKABLE void setPassThroughKeys(QObject* scope, const QStringList& keys, const
    QVariantList& targets);` in the public part, and the signal `void keyPassedThrough(QObject* scope, QString key);`;
  - src/ui/inputController.cpp: the KeyPress branch calls `passKeyThrough(key, mappedKey);` in the fresh-press part of
    `if (keyEvent->isAutoRepeat()) {` (its `} else {`), before that part's
    `owner = m_activeItem.isNull() ? m_baseOwner : m_activeItem;`; passKeyThrough() returns at once unless the scope is
    in front (`m_activeItem.data() != scope.data()`), takes the scope off the stack under the lock
    (`m_stack.removeAt(index);`, `changed = updateActive();`), asks `isPassTarget(m_activeItem.data())` and otherwise
    puts it back (`m_stack.append(scope);`), and only after the lock's block runs `notifyActiveChanged(changed);`, the
    `if (!passed` return and `emit keyPassedThrough(scope.data(), mappedKey);` (a handler of either may call
    takeControl(); under the lock that hangs the UI); isPassTarget() compares the owner with each target
    (`target.data() == owner`) and does not walk up its parents (`parentItem()`);
  - src/qml/components/ChargingScreen.qml: onOpened calls `chargingScreenRoot._registerPassThroughKeys();`, that
    function calls `ui.inputController.setPassThroughKeys(buttonNavigation.scope, keys,
    chargingScreenRoot.passTargets);`, the handler `function onKeyPassedThrough(scope, key) {` notes the key
    (`ScreensaverConfig.notePassedKey();`, before the close: a wake right after it must not open the screensaver again)
    and closes it for its own scope, and onClosed clears the keys
    (`if (buttonNavigation) ui.inputController.setPassThroughKeys(buttonNavigation.scope, [], []);`), and registers
    again when the screens change (`onPassTargetsChanged: ...`);
  - src/qml/main.qml hands the screens over as a binding
    (`item.passTargets = Qt.binding(function() { return applicationWindow.passThroughScreens(); });`), and
    `function passThroughScreens() {` keeps its two tests: the main container's source is `qrc:/MainContainer.qml`,
    and a second or third container's source holds `/deviceclass/`;
  - src/ui/entity/entityScreens.cpp (upstream) still builds the entity screen URL with `/deviceclass/`: if upstream
    moves its screens, passThroughScreens() must follow.

What it does not look at, because the two tests do: the first lines of dropPendingKeys() (a null owner and the
controller itself are left alone), the rest of emitKeyRelease() (its fallback to the item in front for a key without
an owner), the info line and the debug line, and what the 3 s hold of POWER does; in passKeyThrough(), which index it
takes and the checks after the put-back (none or the scope itself as the new owner: the nothing-behind tests); where in
onOpened the registration stands (it only stores the keys; whether the screensaver is in front is asked at each press).
An edit there leaves this check green and fails a test.

A statement counts only as live code at the start of a line, so a commented-out line is reported as missing; what
follows the statement on its line (a comment) is not looked at. A part of a line (`isPassTarget(...)`, the in-front
test) is looked for in the live code only, comments cut off. It is a text check: a reformat that breaks one of
these lines up also trips it. Then compare with the two tests and update this script.

Wired into CI as the fast job "dropped-keys-guard" in .github/workflows/test.yml.

Exit codes:
  0 - every part is in place (with --self-test: and every doctored copy was reported).
  1 - a part is missing or changed (each one is listed), or, with --self-test, the self-test failed (each case is
      listed).
  2 - a file was not found (the repository layout changed).

Usage:
  python3 tools/check_dropped_keys_guard.py [--root DIR] [--self-test]
"""

import argparse
import re
import sys
from pathlib import Path

HEADER = "src/ui/inputController.h"
SOURCE = "src/ui/inputController.cpp"
POPUP = "src/qml/components/ChargingScreen.qml"
MAIN = "src/qml/main.qml"
SCREENS = "src/ui/entity/entityScreens.cpp"
FILES = (HEADER, SOURCE, POPUP, MAIN, SCREENS)

DECLARATION = "Q_INVOKABLE void dropPendingKeys(QObject* owner);"
METHOD = "void InputController::dropPendingKeys(QObject* owner) {"
OWNER_TEST = "if (it.value().data() == owner) {"
REPOINT = "it.value() = this;"
FILTER = "bool InputController::eventFilter(QObject* obj, QEvent* event) {"
RELEASE = "void InputController::emitKeyRelease(int key, const QString& mappedKey) {"
KEY_PRESS = "case QEvent::KeyPress: {"
CANCEL = "cancelDeferredRelease(key);"
BLOCK = "if (keyEvent->isAutoRepeat() && m_keyOwner.value(key).data() == this) {"
KEYPAD = "setKeypadActive(true);"
ACTIVITY = "emit keyPressed(mappedKey);"
ACCEPT = "event->accept();"
CONSUME = "return true;"
UPSTREAM_PRESS = "m_keyOwner[key] = owner;"
UPSTREAM_TAKE = "QPointer<QObject> owner = m_keyOwner.take(key);"
UPSTREAM_RELEASE = "emit keyReleasedFor(owner.data(), mappedKey);"
UPSTREAM_INTERVAL = "timer->setInterval(150);"
DROP_CALL = "if (buttonNavigation) ui.inputController.dropPendingKeys(buttonNavigation.scope);"
GIVE_BACK = "if (buttonNavigation) buttonNavigation.releaseControl();"

# v1.7.1, "Buttons pass through"
PASS_DECL = ("Q_INVOKABLE void setPassThroughKeys(QObject* scope, const QStringList& keys, "
             "const QVariantList& targets);")
PASS_SIGNAL = "void keyPassedThrough(QObject* scope, QString key);"
PASS_METHOD = "void InputController::passKeyThrough(int key, const QString& mappedKey) {"
PASS_CALL = "passKeyThrough(key, mappedKey);"
REPEAT_IF = "if (keyEvent->isAutoRepeat()) {"
FRESH_OWNER = "owner = m_activeItem.isNull() ? m_baseOwner : m_activeItem;"
REPEAT_OWNER = "owner = m_keyOwner.value(key);"
PASS_IN_FRONT = "m_activeItem.data() != scope.data()"
PASS_LOCK = "QMutexLocker lock(&m_mutex);"
PASS_REMOVE = "m_stack.removeAt(index);"
PASS_UPDATE = "changed = updateActive();"
PASS_TARGET = "isPassTarget(m_activeItem.data())"
PASS_PUT_BACK = "m_stack.append(scope);"
PASS_NOTIFY = "notifyActiveChanged(changed);"
PASS_NOT_PASSED = "if (!passed"
PASS_EMIT = "emit keyPassedThrough(scope.data(), mappedKey);"
PASS_TARGET_FN = "bool InputController::isPassTarget(QObject* owner) const {"
PASS_EXACT = "target.data() == owner"
PASS_WALK = "parentItem()"
PASS_OPEN = "chargingScreenRoot._registerPassThroughKeys();"
TAKE_CONTROL = "buttonNavigation.takeControl();"
PASS_REGISTER_FN = "function _registerPassThroughKeys() {"
PASS_REGISTER = "ui.inputController.setPassThroughKeys(buttonNavigation.scope, keys, chargingScreenRoot.passTargets);"
PASS_HANDLER = "function onKeyPassedThrough(scope, key) {"
PASS_OWN_SCOPE = "if (scope === buttonNavigation.scope) {"
PASS_NOTE = "ScreensaverConfig.notePassedKey();"
PASS_CLOSE = "chargingScreenRoot.close();"
PASS_CLEAR = "if (buttonNavigation) ui.inputController.setPassThroughKeys(buttonNavigation.scope, [], []);"
PASS_AGAIN = "onPassTargetsChanged: if (chargingScreenRoot.opened) chargingScreenRoot._registerPassThroughKeys()"
PASS_TARGETS = "item.passTargets = Qt.binding(function() { return applicationWindow.passThroughScreens(); });"
PASS_SCREENS_FN = "function passThroughScreens() {"
PASS_HOME = 'String(containerMain.source) === "qrc:/MainContainer.qml"'
PASS_DEVICECLASS = 'indexOf("/deviceclass/") >= 0'
SCREEN_URL = 'return QUrl(QStringLiteral("qrc:/components/entities/%1/deviceclass/%2.qml").arg(screens.directory, screen));'

# an access label of a class: " public:", " private slots:", " signals:" ...
ACCESS_LABEL = re.compile(r"^[ \t]*(public|protected|private|signals|Q_SIGNALS)(?:[ \t]+(?:slots|Q_SLOTS))?[ \t]*:",
                          re.MULTILINE)


def line_pos(text: str, stmt: str, start: int = 0) -> int:
    """Position of `stmt` as live code at the start of a line (after indentation only) from `start` on, or -1."""
    m = re.compile(r"^[ \t]*" + re.escape(stmt), re.MULTILINE).search(text, start)
    return m.start() if m else -1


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


def block_of(text: str, opening: str) -> str:
    """The block that starts with the live line `opening` (empty if there is none)."""
    at = line_pos(text, opening)
    return block_after(text, at) if at >= 0 else ""


def live(text: str) -> str:
    """`text` with every `//` comment cut off its line, for parts of a line looked for anywhere in it."""
    return "\n".join(line.split("//", 1)[0] for line in text.split("\n"))


def check_header(text: str) -> list:
    return check_drop_declaration(text) + check_pass_declarations(text)


def public_section(text: str, at: int) -> str:
    section = "no access label"
    for label in ACCESS_LABEL.finditer(text, 0, at):
        section = label.group(1)
    return section


def check_pass_declarations(text: str) -> list:
    errors = []
    at = line_pos(text, PASS_DECL)
    if at < 0:
        errors.append(f"{HEADER}: no `{PASS_DECL}` (v1.7.1): the screensaver can't register the keys of \"Buttons "
                      f"pass through\", and they only close it again.")
    elif public_section(text, at) != "public":
        errors.append(f"{HEADER}: `{PASS_DECL}` is not in the public part of the class: QML does not see it, and "
                      f"\"Buttons pass through\" does nothing.")
    if line_pos(text, PASS_SIGNAL) < 0:
        errors.append(f"{HEADER}: no signal `{PASS_SIGNAL}` (v1.7.1): the screensaver no longer closes when a key "
                      f"passes, and stays in front of the screen that got it.")
    return errors


def check_drop_declaration(text: str) -> list:
    at = line_pos(text, DECLARATION)
    if at < 0:
        if line_pos(text, DECLARATION.replace("Q_INVOKABLE ", "")) >= 0:
            return [f"{HEADER}: dropPendingKeys() is no longer Q_INVOKABLE: the screensaver's onClosed can't call it "
                    f"and throws a TypeError before it gives the input back; the page behind then gets the rest of "
                    f"the hold again."]
        return [f"{HEADER}: no `{DECLARATION}` (v1.6.5): the keys the screensaver still has down when it closes go "
                f"to the page behind again."]
    section = "no access label"
    for label in ACCESS_LABEL.finditer(text, 0, at):
        section = label.group(1)
    if section != "public":
        return [f"{HEADER}: `{DECLARATION}` stands under `{section}`, not in the public part of the class: QML does "
                f"not see it there, the screensaver's onClosed throws a TypeError before it gives the input back, "
                f"and the page behind gets the rest of the hold again."]
    return []


def check_source(text: str) -> list:
    errors = []

    method = block_of(text, METHOD)
    if not method:
        errors.append(f"{SOURCE}: no `{METHOD}` (v1.6.5).")
    else:
        if line_pos(method, OWNER_TEST) < 0:
            errors.append(f"{SOURCE}: dropPendingKeys() lost `{OWNER_TEST}`: it must take the keys of that owner "
                          f"only, a key held on the page behind stays the page's.")
        if line_pos(method, REPOINT) < 0:
            errors.append(f"{SOURCE}: dropPendingKeys() lost `{REPOINT}`: the keys must become the controller's "
                          f"own; a cleared entry sends the rest of the hold to the item in front.")

    event_filter = block_of(text, FILTER)
    key_press = block_of(event_filter, KEY_PRESS)
    if not key_press:
        errors.append(f"{SOURCE}: no `{KEY_PRESS}` branch in eventFilter() any more: the routing changed, look at "
                      f"dropPendingKeys() again.")
    else:
        cancel_at = line_pos(key_press, CANCEL)
        block_at = line_pos(key_press, BLOCK)
        keypad_at = line_pos(key_press, KEYPAD)
        if block_at < 0:
            errors.append(f"{SOURCE}: eventFilter() lost the block `{BLOCK}` (v1.6.5): the auto-repeat presses of "
                          f"a dropped key are routed again, and a handler that listens to every owner takes each "
                          f"one for a press.")
        else:
            if cancel_at < 0 or cancel_at > block_at:
                errors.append(f"{SOURCE}: the dropped-repeat block must come after `{CANCEL}`: on a desktop "
                              f"keyboard the held-back release of a release/press pair otherwise goes out in the "
                              f"middle of the hold.")
            if keypad_at < 0 or keypad_at < block_at:
                errors.append(f"{SOURCE}: the dropped-repeat block must come before `{KEYPAD}`: a dropped repeat "
                              f"must not bring the keypad selection back.")
            block = block_after(key_press, block_at)
            for stmt, why in ((ACTIVITY, "a held button no longer counts as activity"),
                              (ACCEPT, "the dropped repeat is not marked as handled"),
                              (CONSUME, "the dropped repeat goes on to the QML focus chain of the screen in front")):
                if line_pos(block, stmt) < 0:
                    errors.append(f"{SOURCE}: the dropped-repeat block lost `{stmt}`: {why}.")
            if "keyPressedFor" in block:
                errors.append(f"{SOURCE}: the dropped-repeat block emits keyPressedFor: a dropped repeat must reach "
                              f"no handler.")
        if line_pos(key_press, UPSTREAM_PRESS) < 0:
            errors.append(f"{SOURCE}: upstream's `{UPSTREAM_PRESS}` is gone from the KeyPress branch: a new press "
                          f"of a dropped key must overwrite its mark. Look at dropPendingKeys() again.")

    if event_filter and line_pos(event_filter, UPSTREAM_INTERVAL) < 0:
        errors.append(f"{SOURCE}: upstream's `{UPSTREAM_INTERVAL}` is gone from eventFilter(), or the time changed: "
                      f"kDeferredReleaseMs in test/screensaver/test_input_controller_dropped_keys.cpp is a copy of "
                      f"it. Set it to the new time, or the test no longer shows that the dropped-repeat block runs "
                      f"after `{CANCEL}`.")

    release = block_of(text, RELEASE)
    for stmt in (UPSTREAM_TAKE, UPSTREAM_RELEASE):
        if line_pos(release, stmt) < 0:
            errors.append(f"{SOURCE}: upstream's `{stmt}` is gone from emitKeyRelease(): the release of a dropped "
                          f"key must take its mark and go out with the controller as its owner. Look at "
                          f"dropPendingKeys() again.")
    return errors + check_pass_source(text, key_press)


def fresh_press_part(key_press: str) -> str:
    """The `} else {` part of the KeyPress branch's `if (keyEvent->isAutoRepeat()) {`: a press that is no repeat."""
    if_at = line_pos(key_press, REPEAT_IF)
    if if_at < 0:
        return ""
    repeat_part = block_after(key_press, if_at)
    rest = key_press[if_at + len(repeat_part):]
    m = re.match(r"\s*else\s*\{", rest)
    return block_after(rest, 0) if m else ""


def check_pass_source(text: str, key_press: str) -> list:
    errors = []
    if key_press:
        fresh = fresh_press_part(key_press)
        call_at = line_pos(fresh, PASS_CALL) if fresh else -1
        owner_at = line_pos(fresh, FRESH_OWNER) if fresh else -1
        if line_pos(key_press, PASS_CALL) < 0:
            errors.append(f"{SOURCE}: the KeyPress branch lost `{PASS_CALL}` (v1.7.1): \"Buttons pass through\" "
                          f"does nothing, every key only closes the screensaver again.")
        elif call_at < 0:
            errors.append(f"{SOURCE}: `{PASS_CALL}` must stand in the `}} else {{` part of `{REPEAT_IF}`, for a fresh "
                          f"press only: in the auto-repeat part a fresh press is never handed on, and a repeat of a "
                          f"key the screensaver got would be.")
        elif owner_at < 0 or call_at > owner_at:
            errors.append(f"{SOURCE}: `{PASS_CALL}` must come before that part's `{FRESH_OWNER}`: the owner would "
                          f"still be the screensaver, which keeps the press, and its repeats and release follow it.")

    method = block_of(text, PASS_METHOD)
    if not method:
        errors.append(f"{SOURCE}: no `{PASS_METHOD}` (v1.7.1).")
        return errors
    lock_at = line_pos(method, PASS_LOCK)
    if PASS_IN_FRONT not in live(method[:lock_at if lock_at >= 0 else len(method)]):
        errors.append(f"{SOURCE}: passKeyThrough() no longer returns at once unless the screensaver is in front "
                      f"(`{PASS_IN_FRONT}`): a key pressed on a dialog over the screensaver would close the "
                      f"screensaver under it.")
    scope_open = method.rfind("{", 0, lock_at) if lock_at >= 0 else -1
    locked = block_after(method, scope_open) if scope_open >= 0 else ""
    if not locked:
        errors.append(f"{SOURCE}: passKeyThrough() lost `{PASS_LOCK}` in a block of its own: it changes the stack "
                      f"that takeControl() and releaseControl() change from other threads' callers.")
        return errors
    locked_end = scope_open + len(locked)
    for stmt, why in ((PASS_REMOVE, "the screensaver stays on the stack and in front"),
                      (PASS_UPDATE, "the active item does not change, and the key goes to the screensaver"),
                      (PASS_PUT_BACK, "a key that may not pass leaves the screensaver off the stack")):
        if line_pos(locked, stmt) < 0:
            errors.append(f"{SOURCE}: passKeyThrough() lost `{stmt}` under the lock: {why}.")
    if PASS_TARGET not in live(locked):
        errors.append(f"{SOURCE}: passKeyThrough() no longer asks `{PASS_TARGET}` under the lock: a dialog left open "
                      f"under the screensaver (the power-off dialog, \"Try again\") would get the key, and one OK "
                      f"acts there unseen.")
    notify_at = line_pos(method, PASS_NOTIFY)
    not_passed_at = line_pos(method, PASS_NOT_PASSED, locked_end)  # the one after the lock (the put-back has one too)
    emit_at = line_pos(method, PASS_EMIT)
    for stmt, at, why in ((PASS_NOTIFY, notify_at, "the screen behind is not told it has the input"),
                          (PASS_EMIT, emit_at, "the screensaver is not told to close")):
        if at < 0:
            errors.append(f"{SOURCE}: passKeyThrough() lost `{stmt}`: {why}.")
        elif at < locked_end:
            errors.append(f"{SOURCE}: passKeyThrough() runs `{stmt}` under the lock: a handler that calls "
                          f"takeControl() or releaseControl() then hangs the UI.")
    if emit_at >= 0 and (not_passed_at < 0 or not_passed_at > emit_at):
        errors.append(f"{SOURCE}: passKeyThrough() lost the `{PASS_NOT_PASSED}` return before `{PASS_EMIT}`: a key "
                      f"that stayed with the screensaver (a dialog behind) would close it all the same.")
    target_fn = block_of(text, PASS_TARGET_FN)
    if not target_fn or PASS_EXACT not in live(target_fn):
        errors.append(f"{SOURCE}: no `{PASS_TARGET_FN}` that compares the owner with each target (`{PASS_EXACT}`): "
                      f"the screens main.qml names are no longer the ones a key may go to.")
    elif PASS_WALK in live(target_fn):
        errors.append(f"{SOURCE}: isPassTarget() walks up the parents (`{PASS_WALK}`): a menu or sheet nested in a "
                      f"screen (the page menu: OK on a revealed delete deletes the page) would get the key. Only the "
                      f"screens themselves are targets.")
    return errors


def check_popup(text: str) -> list:
    closed = ""
    for m in re.finditer(r"^[ \t]*onClosed:\s*\{", text, re.MULTILINE):
        block = block_after(text, m.start())
        if line_pos(block, GIVE_BACK) >= 0:
            closed = block
            break
    errors = []
    if not closed:
        errors.append(f"{POPUP}: no onClosed with `{GIVE_BACK}` any more: check by hand that the keys still down are "
                      f"dropped where the screensaver gives the input back.")
    elif line_pos(closed, DROP_CALL) < 0:
        errors.append(f"{POPUP}: onClosed lost `{DROP_CALL}` (v1.6.5): the page behind gets the repeats and the "
                      f"release of a key that was down when the screensaver closed.")
    return errors + check_pass_popup(text, closed)


def check_pass_popup(text: str, closed: str) -> list:
    errors = []
    opened = ""
    for m in re.finditer(r"^[ \t]*onOpened:\s*\{", text, re.MULTILINE):
        block = block_after(text, m.start())
        if line_pos(block, TAKE_CONTROL) >= 0:
            opened = block
            break
    if not opened or line_pos(opened, PASS_OPEN) < 0:
        errors.append(f"{POPUP}: onOpened lost `{PASS_OPEN}` (v1.7.1): the keys of \"Buttons pass through\" are "
                      f"never registered, and only close it.")
    if line_pos(block_of(text, PASS_REGISTER_FN), PASS_REGISTER) < 0:
        errors.append(f"{POPUP}: `{PASS_REGISTER_FN}` lost `{PASS_REGISTER}` (v1.7.1): no key passes, or every one "
                      f"goes to whatever is behind, dialogs included.")
    handler = block_of(text, PASS_HANDLER)
    own = block_of(handler, PASS_OWN_SCOPE) if handler else ""
    note_at = line_pos(own, PASS_NOTE) if own else -1
    close_at = line_pos(own, PASS_CLOSE) if own else -1
    if close_at < 0:
        errors.append(f"{POPUP}: no `{PASS_HANDLER}` that runs `{PASS_CLOSE}` under `{PASS_OWN_SCOPE}` (v1.7.1): the "
                      f"screensaver stays in front of the screen that got the key.")
    elif note_at < 0 or note_at > close_at:
        errors.append(f"{POPUP}: `{PASS_HANDLER}` must run `{PASS_NOTE}` before `{PASS_CLOSE}` (v1.7.1): on the "
                      f"charger a wake right after the key opens the screensaver again.")
    if line_pos(closed, PASS_CLEAR) < 0:
        errors.append(f"{POPUP}: onClosed lost `{PASS_CLEAR}` (v1.7.1): the keys stay registered for a screensaver "
                      f"that is gone.")
    if line_pos(text, PASS_AGAIN) < 0:
        errors.append(f"{POPUP}: no `{PASS_AGAIN}` (v1.7.1): a screen opened or closed behind the open screensaver "
                      f"is not registered again, and a key goes by the old list.")
    return errors


def check_main(text: str) -> list:
    errors = []
    if line_pos(text, PASS_TARGETS) < 0:
        errors.append(f"{MAIN}: the screensaver's Loader no longer sets `{PASS_TARGETS}` (v1.7.1): no screen is a "
                      f"target, and \"Buttons pass through\" passes nothing.")
    screens = live(block_of(text, PASS_SCREENS_FN))
    if not screens:
        errors.append(f"{MAIN}: no `{PASS_SCREENS_FN}` (v1.7.1): the screens a passed key may go to.")
    else:
        for part, why in ((PASS_HOME, "the home screen is no longer a screen, or every sheet in the main container "
                                      "is"),
                          (PASS_DEVICECLASS, "an entity's screen is no longer told from the page menu, the rename "
                                             "and add sheets, Profile or Settings in the same container")):
            if part not in screens:
                errors.append(f"{MAIN}: passThroughScreens() lost `{part}` (v1.7.1): {why}.")
    return errors


def check_screens(text: str) -> list:
    if line_pos(text, SCREEN_URL) < 0:
        return [f"{SCREENS}: upstream's entity screen URL changed (`{SCREEN_URL}` is gone): main.qml's "
                f"passThroughScreens() tells an entity's screen by `/deviceclass/` in that path. Make it follow the "
                f"new layout, or no entity screen gets a passed key (or the wrong items do)."]
    return []


def check(texts: dict) -> list:
    """Every drift in the five files, given as {relative path: text}."""
    return (check_header(texts[HEADER]) + check_source(texts[SOURCE]) + check_popup(texts[POPUP])
            + check_main(texts[MAIN]) + check_screens(texts[SCREENS]))


def line_index(lines: list, stmt: str, start: int = 0) -> int:
    """Index of the first line from `start` on that starts with `stmt`, indentation aside, as line_pos() matches."""
    for i in range(start, len(lines)):
        if lines[i].lstrip(" \t").startswith(stmt):
            return i
    raise LookupError(f"no line starts with `{stmt}`")


def edited(text: str, stmt: str, new, after: str = "") -> str:
    """`text` with the line that starts with `stmt` replaced by `new`, at the same indentation (None takes the line
    out). With `after`, the first such line below the line `after`; else the first one."""
    lines = text.split("\n")
    at = line_index(lines, stmt, line_index(lines, after) if after else 0)
    indent = lines[at][:len(lines[at]) - len(lines[at].lstrip())]
    return "\n".join(lines[:at] + ([] if new is None else [indent + new]) + lines[at + 1:])


def moved(text: str, block: str, before: str = "", after: str = "") -> str:
    """`text` with the lines of `block` moved to just before the line `before`, or to just after the line `after`."""
    lines = text.split("\n")
    first = block.strip().split("\n")[0].strip()
    n = len(block.strip().split("\n"))
    at = line_index(lines, first)
    rest = lines[:at] + lines[at + n:]
    to = line_index(rest, before or after) + (1 if after else 0)
    return "\n".join(rest[:to] + lines[at:at + n] + rest[to:])


def self_test(texts: dict) -> int:
    """Doctors one part at a time in a copy of the three texts: each must be reported, and by the right message.
    Does it once on the tree as it is and once on a copy with comments behind guarded lines and the two onClosed
    lines swapped, which the check must accept."""

    def line(stmt: str, new, after: str = ""):
        return lambda t: edited(t, stmt, new, after)

    def block_of_repeats(t: str) -> str:
        return block_of(block_of(block_of(t, FILTER), KEY_PRESS), BLOCK)

    def opened_block(t: str) -> str:
        for m in re.finditer(r"^[ \t]*onOpened:\s*\{", t, re.MULTILINE):
            block = block_after(t, m.start())
            if line_pos(block, TAKE_CONTROL) >= 0:
                return block
        raise LookupError("no onOpened with " + TAKE_CONTROL)

    def inside(find_block, edit):
        """An edit made inside one block only (a line can stand elsewhere in the file too)."""
        def doctor(t: str) -> str:
            block = find_block(t)
            if not block:
                raise LookupError("block not found")
            return t.replace(block, edit(block), 1)
        return doctor

    doctored = [
        ("the declaration is not Q_INVOKABLE", HEADER, line(DECLARATION, DECLARATION.replace("Q_INVOKABLE ", "")),
         "no longer Q_INVOKABLE"),
        ("the declaration is gone", HEADER, line(DECLARATION, None), "no `Q_INVOKABLE void dropPendingKeys"),
        ("the declaration is commented out", HEADER, line(DECLARATION, "// " + DECLARATION),
         "no `Q_INVOKABLE void dropPendingKeys"),
        ("the declaration stands under private:", HEADER, lambda t: moved(t, DECLARATION, after="private:"),
         "not in the public part"),
        ("the method is gone", SOURCE, line(METHOD, "void InputController::dropNothing(QObject* owner) {"),
         "no `void InputController::dropPendingKeys"),
        ("every key is dropped", SOURCE, line(OWNER_TEST, "if (true) {"), "the keys of that owner"),
        ("the keys are forgotten", SOURCE, line(REPOINT, "it.value() = nullptr;"), "become the controller's"),
        ("the block is gone", SOURCE, line(BLOCK, "if (false) {"), "lost the block"),
        ("the block is commented out", SOURCE, line(BLOCK, "// " + BLOCK), "lost the block"),
        ("the block runs before the deferred release is cancelled", SOURCE,
         lambda t: moved(t, block_of_repeats(t), before=CANCEL), "must come after"),
        ("the block runs after the keypad state", SOURCE, lambda t: moved(t, block_of_repeats(t), after=KEYPAD),
         "must come before"),
        ("a dropped repeat is no activity", SOURCE, line(ACTIVITY, None, after=BLOCK),
         "no longer counts as activity"),
        ("a dropped repeat is not accepted", SOURCE, line(ACCEPT, "// " + ACCEPT, after=BLOCK),
         "not marked as handled"),
        ("a dropped repeat is not consumed", SOURCE, line(CONSUME, "break;", after=BLOCK),
         "goes on to the QML focus chain"),
        ("a dropped repeat is routed", SOURCE,
         line(ACTIVITY, ACTIVITY + " emit keyPressedFor(this, mappedKey);", after=BLOCK), "emits keyPressedFor"),
        ("the KeyPress branch is written differently", SOURCE, line(KEY_PRESS, "case QEvent::KeyPress:  {"),
         "no `case QEvent::KeyPress: {` branch"),
        ("upstream no longer records the owner of a press", SOURCE, line(UPSTREAM_PRESS, "m_owner[key] = owner;"),
         "must overwrite its mark"),
        ("upstream no longer takes the owner at the release", SOURCE,
         line(UPSTREAM_TAKE, "QPointer<QObject> owner = m_keyOwner.value(key);"), "must take its mark"),
        ("upstream no longer sends the release with its owner", SOURCE,
         line(UPSTREAM_RELEASE, "emit keyReleasedFor(m_activeItem.data(), mappedKey);"), "must take its mark"),
        ("upstream holds a flagged release back for another time", SOURCE,
         line(UPSTREAM_INTERVAL, "timer->setInterval(300);"), "kDeferredReleaseMs"),
        ("onClosed drops nothing", POPUP, line(DROP_CALL, None), "onClosed lost"),
        ("the drop is commented out", POPUP, line(DROP_CALL, "// " + DROP_CALL), "onClosed lost"),
        ("onClosed no longer gives the input back", POPUP, line(GIVE_BACK, None), "check by hand"),
        # v1.7.1, "Buttons pass through"
        ("setPassThroughKeys is gone", HEADER, line(PASS_DECL, None), "no `Q_INVOKABLE void setPassThroughKeys"),
        ("setPassThroughKeys stands under private:", HEADER, lambda t: moved(t, PASS_DECL, after="private:"),
         "not in the public part of the class: QML does not see it, and"),
        ("keyPassedThrough is gone", HEADER, line(PASS_SIGNAL, None), "no signal"),
        ("the pass call is gone", SOURCE, line(PASS_CALL, None), "lost `passKeyThrough"),
        ("the pass call is commented out", SOURCE, line(PASS_CALL, "// " + PASS_CALL), "lost `passKeyThrough"),
        ("the pass call comes after the owner is recorded", SOURCE,
         lambda t: moved(t, PASS_CALL, after=UPSTREAM_PRESS), "must come before that part's"),
        ("the pass call comes after the fresh press's owner", SOURCE,
         inside(lambda t: fresh_press_part(block_of(block_of(t, FILTER), KEY_PRESS)),
                lambda b: moved(b, PASS_CALL, after=FRESH_OWNER)), "must come before that part's"),
        ("the pass call also runs for repeats", SOURCE, lambda t: moved(t, PASS_CALL, before=REPEAT_OWNER),
         "for a fresh press only"),
        ("the pass call runs for repeats only", SOURCE, lambda t: moved(t, PASS_CALL, after=REPEAT_OWNER),
         "for a fresh press only"),
        ("passKeyThrough is gone", SOURCE, line(PASS_METHOD, "void InputController::passNothing(int key) {"),
         "no `void InputController::passKeyThrough"),
        ("passKeyThrough no longer asks whether the screensaver is in front", SOURCE,
         inside(lambda t: block_of(t, PASS_METHOD),
                lambda b: b.replace("m_activeItem.data() != scope.data() || ", "", 1)), "is in front"),
        ("the in-front test only stands in a comment", SOURCE,
         inside(lambda t: block_of(t, PASS_METHOD),
                lambda b: b.replace("m_activeItem.data() != scope.data() || !m_passKeys.contains(key)) {",
                                    "!m_passKeys.contains(key)) {  // was: m_activeItem.data() != scope.data()", 1)),
         "is in front"),
        ("passKeyThrough keeps the screensaver on the stack", SOURCE, line(PASS_REMOVE, None, after=PASS_METHOD),
         "stays on the stack"),
        ("passKeyThrough doesn't change the active item", SOURCE, line(PASS_UPDATE, None, after=PASS_METHOD),
         "does not change"),
        ("passKeyThrough hands the key to a dialog", SOURCE,
         inside(lambda t: block_of(t, PASS_METHOD), lambda b: b.replace(" && " + PASS_TARGET, "", 1)),
         "a dialog left open"),
        ("the target test only stands in a comment", SOURCE,
         inside(lambda t: block_of(t, PASS_METHOD),
                lambda b: b.replace(" && " + PASS_TARGET + ";", ";  // && " + PASS_TARGET, 1)),
         "a dialog left open"),
        ("passKeyThrough no longer puts the screensaver back", SOURCE, line(PASS_PUT_BACK, None, after=PASS_METHOD),
         "leaves the screensaver off the stack"),
        ("passKeyThrough emits under the lock", SOURCE,
         inside(lambda t: block_of(t, PASS_METHOD), lambda b: moved(b, PASS_EMIT, after=PASS_REMOVE)),
         "under the lock"),
        ("passKeyThrough tells no one the input changed", SOURCE, line(PASS_NOTIFY, None, after=PASS_METHOD),
         "is not told it has the input"),
        ("passKeyThrough emits for a key it kept", SOURCE,
         inside(lambda t: block_of(t, PASS_METHOD), lambda b: b.replace("if (!passed || ", "if (", 1)),
         "return before"),
        ("isPassTarget takes anything nested in a screen", SOURCE,
         inside(lambda t: block_of(t, PASS_TARGET_FN),
                lambda b: b.replace("if (owner && target.data() == owner) {",
                                    "if (owner && target.data() == owner) {  // and its children:\n"
                                    "            for (auto* i = qobject_cast<QQuickItem*>(owner); i; "
                                    "i = i->parentItem()) {}", 1)),
         "walks up the parents"),
        ("isPassTarget compares nothing", SOURCE,
         inside(lambda t: block_of(t, PASS_TARGET_FN),
                lambda b: b.replace("target.data() == owner", "target.data() != nullptr", 1)),
         "compares the owner with each target"),
        ("onOpened registers nothing", POPUP, line(PASS_OPEN, None), "onOpened lost"),
        ("the registration is gone", POPUP, line(PASS_REGISTER, None), "lost `ui.inputController.setPassThroughKeys"),
        ("the registration hands over no targets", POPUP,
         line(PASS_REGISTER, "ui.inputController.setPassThroughKeys(buttonNavigation.scope, keys, []);"),
         "lost `ui.inputController.setPassThroughKeys"),
        ("a passed key doesn't close it", POPUP, line(PASS_CLOSE, None, after=PASS_HANDLER), "stays in front"),
        ("a passed key is not noted", POPUP, line(PASS_NOTE, None, after=PASS_HANDLER), "opens the screensaver again"),
        ("a passed key is noted after the close", POPUP,
         inside(lambda t: block_of(t, PASS_HANDLER), lambda b: moved(b, PASS_NOTE, after=PASS_CLOSE)),
         "opens the screensaver again"),
        ("onClosed keeps the keys", POPUP, line(PASS_CLEAR, None), "stay registered"),
        ("onClosed is gone, its keys with it", POPUP,
         lambda t: re.sub(r"^([ \t]*)onClosed:(\s*\{)", r"\1onHidden:\2", t, count=1, flags=re.MULTILINE),
         "stay registered"),
        ("main.qml hands over no screens", MAIN, line(PASS_TARGETS, None), "passes nothing"),
        ("the screensaver doesn't follow a screen opened behind it", POPUP, line(PASS_AGAIN, None),
         "is not registered again"),
        ("main.qml names no screens", MAIN, line(PASS_SCREENS_FN, "function passNothing() {"),
         "no `function passThroughScreens"),
        ("every sheet of the main container is a screen", MAIN,
         inside(lambda t: block_of(t, PASS_SCREENS_FN), lambda b: b.replace(" && " + PASS_HOME, "", 1)),
         "the home screen is no longer"),
        ("every sheet of the second and third containers is a screen", MAIN,
         inside(lambda t: block_of(t, PASS_SCREENS_FN),
                lambda b: b.replace(" && String(loaders[i].source)." + PASS_DEVICECLASS, "", 1)),
         "an entity's screen is no longer told"),
        ("upstream moved its entity screens", SCREENS,
         line(SCREEN_URL, SCREEN_URL.replace("/deviceclass/", "/screens/")), "entity screen URL changed"),
    ]

    # edits the check must accept: a comment behind a guarded line, and the two onClosed lines the other way round
    harmless = [
        (HEADER, line(DECLARATION, DECLARATION + "  // called by ChargingScreen.qml")),
        (SOURCE, line(REPOINT, REPOINT + "  // the controller owns it now")),
        (SOURCE, line(UPSTREAM_PRESS, UPSTREAM_PRESS + "  // a new press takes the key back")),
        (SOURCE, line(KEYPAD, KEYPAD + "  // from the first key press on")),
        (POPUP, line(DROP_CALL, DROP_CALL + "  // before the popup is destroyed")),
        (POPUP, lambda t: moved(t, DROP_CALL, after=GIVE_BACK)),
        (HEADER, line(PASS_DECL, PASS_DECL + "  // ChargingScreen.qml registers its keys")),
        (SOURCE, line(PASS_CALL, PASS_CALL + "  // may change the active item")),
        (SOURCE, line(PASS_PUT_BACK, PASS_PUT_BACK + "  // on top again")),
        (POPUP, line(PASS_CLEAR, PASS_CLEAR + "  // nothing passes once it is gone")),
        (POPUP, line(PASS_NOTE, PASS_NOTE + "  // before the close", after=PASS_HANDLER)),
        (MAIN, line(PASS_TARGETS, PASS_TARGETS + "  // the screens")),
        (SCREENS, line(SCREEN_URL, SCREEN_URL + "  // the screens' layout")),
    ]

    failures = []
    try:
        commented = dict(texts)
        for rel, edit in harmless:
            commented[rel] = edit(commented[rel])
    except LookupError as error:
        failures.append(f"the copy with comments behind guarded lines could not be made: {error}")
        commented = None
    if commented is not None and check(commented):
        failures.append(f"a comment behind a guarded line, or the two onClosed lines swapped, is reported: "
                        f"{check(commented)}")
        commented = None

    trees = [("the tree as it is", texts)] + ([("the tree with comments behind guarded lines", commented)]
                                              if commented is not None else [])
    for tree, base in trees:
        for name, rel, doctor, expected in doctored:
            copy = dict(base)
            try:
                copy[rel] = doctor(base[rel])
            except LookupError as error:
                failures.append(f"{name} ({tree}): nothing to doctor in {rel}, {error} (was the line reformatted?)")
                continue
            if copy[rel] == base[rel]:
                failures.append(f"{name} ({tree}): the doctoring changed nothing in {rel}")
                continue
            errors = check(copy)
            if not errors:
                failures.append(f"{name} ({tree}): not reported")
            elif not any(expected in e for e in errors):
                failures.append(f"{name} ({tree}): reported, but not as `{expected}`: {errors}")

    if failures:
        print("Dropped keys guard self-test: FAILED")
        for f in failures:
            print(f"  - {f}")
        return 1
    print(f"Dropped keys guard self-test: OK ({len(doctored)} doctored copies, each one reported, on the tree as it "
          f"is and on a copy with {len(harmless)} harmless edits, which is accepted)")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1],
                        help="repository root to check (default: this repository)")
    parser.add_argument("--self-test", action="store_true",
                        help="after the check: prove that it reports doctored copies of the files and accepts "
                             "harmless edits")
    args = parser.parse_args()
    root = args.root.resolve()

    missing = [root / rel for rel in FILES if not (root / rel).exists()]
    if missing:
        for p in missing:
            print(f"FILE NOT FOUND: {p}")
        return 2
    texts = {rel: (root / rel).read_text(encoding="utf-8") for rel in FILES}

    errors = check(texts)
    if errors:
        print("Dropped keys guard: DRIFT")
        for e in errors:
            print(f"  - {e}")
        print("See test/screensaver/test_input_controller_dropped_keys.cpp, test/qml/tst_screensaver_keys.qml and "
              "docs/UPSTREAM_MERGE.md (Input).")
        return 1
    if args.self_test:
        return self_test(texts)
    print(f"Dropped keys guard: OK ({len(FILES)} files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
