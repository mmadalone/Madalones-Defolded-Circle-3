// Copyright (c) 2026 madalone. v1.6.5 — the keys an input owner still has down when it goes away:
// uc::ui::InputController::dropPendingKeys(), which the screensaver's onClosed calls
// (src/qml/components/ChargingScreen.qml). Runs the REAL controller; upstream's own test
// (test/ui/test_input_controller.cpp) stays as it is.
// Since v1.7.0 also "Buttons pass through": InputController::setPassThroughKeys(), a registered key of the screensaver
// handed to the screen behind it at its press (the passThrough_* tests).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "ui/inputController.h"

using uc::ui::InputController;

static constexpr Qt::Key kDown = Qt::Key_Down;
static constexpr Qt::Key kUp = Qt::Key_Up;
static constexpr Qt::Key kPower = Qt::Key_PowerOff;
static constexpr Qt::Key kVolUp = Qt::Key_VolumeUp;

// How long the controller holds back a release that is flagged as auto-repeat: a copy of upstream's
// `timer->setInterval(150);` in the KeyRelease branch of eventFilter(). droppedKeys_desktopHold_noReleaseMidHold waits
// this long plus 100 ms for a release that must not come, so the copy has to follow that line:
// tools/check_dropped_keys_guard.py reports it when the line changes.
static constexpr int kDeferredReleaseMs = 150;

// upstream's hold of POWER that brings the power-off dialog (m_globalPowerHoldTimer, 3000 ms, a coarse timer)
static constexpr int kPowerHoldMs = 3000;

// Every message the program logs, so that a test can say "no line in the journal here". The messages go on to
// QtTest's own handler, which prints them and takes the ones a test told it to expect.
static QStringList      g_lines;
static QtMessageHandler g_previous = nullptr;

static void capture(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    g_lines.append(message);
    if (g_previous) {
        g_previous(type, context, message);
    }
}

// the journal lines of dropPendingKeys() so far in this test function
static int droppedLines() {
    return g_lines.filter(QStringLiteral("still down when their owner closed")).count();
}

// Stands for the application window, the source the controller filters. Records the key events that get past the
// event filter: those are the ones the QML focus chain of the screen in front gets (upstream's second key path).
class KeyTarget : public QObject {
    Q_OBJECT

 public:
    QStringList received;

 protected:
    bool event(QEvent* event) override {
        if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
            auto*   keyEvent = static_cast<QKeyEvent*>(event);
            QString kind = event->type() == QEvent::KeyPress ? QStringLiteral("press") : QStringLiteral("release");
            if (keyEvent->isAutoRepeat()) {
                kind.prepend(QStringLiteral("auto-repeat "));
            }
            received.append(kind + QStringLiteral(" ") + QKeySequence(keyEvent->key()).toString());
        }
        return QObject::event(event);
    }
};

// What a ButtonNavigation does with the two routed signals (src/qml/components/ButtonNavigation.qml, handlesOwner()):
// it acts on a key whose owner is its scope, and on every key while it is overrideActive (main.qml's VOICE handler, a
// light's brightness page). Writes "<name> p:<KEY>" / "<name> r:<KEY>" to the log of the fixture. A handler with a
// scope is destroyed with it, like the QML one.
class Handler : public QObject {
    Q_OBJECT

 public:
    Handler(const QString& name, InputController* controller, QObject* scope, bool overrideActive, QStringList* log,
            QObject* parent)
        : QObject(parent) {
        connect(controller, &InputController::keyPressedFor, this,
                [name, scope, overrideActive, log](QObject* owner, const QString& key) {
                    if (overrideActive || owner == scope) {
                        log->append(name + QStringLiteral(" p:") + key);
                    }
                });
        connect(controller, &InputController::keyReleasedFor, this,
                [name, scope, overrideActive, log](QObject* owner, const QString& key) {
                    if (overrideActive || owner == scope) {
                        log->append(name + QStringLiteral(" r:") + key);
                    }
                });
    }
};

// Records the controller's signals of one press in the order they come, by name: connected through the signal names,
// so that this program also builds on a controller without keyPassedThrough (the fail-first runs).
class Recorder : public QObject {
    Q_OBJECT

 public:
    QStringList order;

    explicit Recorder(InputController* controller) {
        connect(controller, SIGNAL(activeItemChanged()), this, SLOT(activeItemChanged()));
        connect(controller, SIGNAL(keyPassedThrough(QObject*, QString)), this, SLOT(keyPassedThrough()));
        connect(controller, SIGNAL(keyPressed(QString)), this, SLOT(keyPressed()));
        connect(controller, SIGNAL(keyPressedFor(QObject*, QString)), this, SLOT(keyPressedFor()));
    }

 public slots:
    void activeItemChanged() { order.append(QStringLiteral("activeItemChanged")); }
    void keyPassedThrough() { order.append(QStringLiteral("keyPassedThrough")); }
    void keyPressed() { order.append(QStringLiteral("keyPressed")); }
    void keyPressedFor() { order.append(QStringLiteral("keyPressedFor")); }
};

// The controller, a window item tree for the input owners and the page behind. The window is never shown: an item
// counts as visible to the controller (isActuallyVisible() in inputController.cpp) once it is in a window and nothing
// above it is hidden or disabled. InputController is a singleton: each test function creates one and destroys it at
// its end. Since v1.7.0 the page lives in `screens`, as main.qml's screens live in its containers, and it and every
// screen() are the targets of setPassThroughKeys() (main.qml's passThroughScreens(): the screens themselves, nothing
// nested in them); popup() items, dialogs and the screensaver, are outside it, as Qt puts every Popup's item in the
// window's overlay.
struct Fixture {
    QStringList     log;  // what the handlers acted on, in order; first, so that it outlives them
    KeyTarget       source;
    QQuickWindow    window;
    InputController controller;
    QObject         holder;   // owns the handlers that have no scope
    QQuickItem*     screens;  // where the screens live: containerMain, containerSecond / containerThird's content
    QQuickItem*     page;     // the screen behind: has the input when no popup has it
    QVariantList    targets;  // the screens a passed key may go to: the page and every screen()

    QSignalSpy pressed{&controller, &InputController::keyPressed};
    QSignalSpy released{&controller, &InputController::keyReleased};
    QSignalSpy pressedFor{&controller, &InputController::keyPressedFor};
    QSignalSpy releasedFor{&controller, &InputController::keyReleasedFor};

    explicit Fixture(uc::hw::HardwareModel::Enum model = uc::hw::HardwareModel::UCR3)
        : controller(model), screens(new QQuickItem(window.contentItem())), page(new QQuickItem(screens)),
          targets({QVariant::fromValue<QObject*>(page)}) {
        controller.setSource(&source);
        new Handler(QStringLiteral("page"), &controller, page, false, &log, page);
        controller.setBaseOwner(page);
    }

    // a handler that listens to every owner, like main.qml's VOICE handler
    void alwaysOn() { new Handler(QStringLiteral("always-on"), &controller, nullptr, true, &log, &holder); }

    // a popup that takes the input, like the screensaver when it opens (Qt gives a popup's content item a name too)
    QQuickItem* popup(const QString& name = QStringLiteral("popup")) { return owner(window.contentItem(), name); }

    // a screen that takes the input in a container of screens: an activity or device page in containerSecond
    QQuickItem* screen(const QString& name) {
        QQuickItem* item = owner(screens, name);
        targets.append(QVariant::fromValue<QObject*>(item));
        return item;
    }

    // an item nested in the page that takes the input: a menu of the screen (an activity's "fix states" menu), the
    // help tips; no screen
    QQuickItem* nested(const QString& name) { return owner(page, name); }

    QQuickItem* owner(QQuickItem* parent, const QString& name) {
        auto* item = new QQuickItem(parent);
        item->setObjectName(name);
        new Handler(name, &controller, item, false, &log, item);
        controller.takeControl(item);
        return item;
    }

    // By name through the meta-object, so that this program also builds on a controller without the method (the
    // fail-first runs). False when there is no such method. This is not the way QML finds it: a method declared
    // under private: is found here and not by QML, which is what dropPendingKeys_canBeCalledFromQml checks.
    bool drop(QObject* owner) {
        return QMetaObject::invokeMethod(&controller, "dropPendingKeys", Qt::DirectConnection, Q_ARG(QObject*, owner));
    }

    // setPassThroughKeys() by name, like drop(): false on a controller without it (the fail-first runs). The targets
    // are the screens, as ChargingScreen.qml hands over main.qml's passThroughScreens().
    bool passKeys(QObject* scope, const QStringList& keys) { return passKeys(scope, keys, targets); }
    bool passKeys(QObject* scope, const QStringList& keys, const QVariantList& targets) {
        return QMetaObject::invokeMethod(&controller, "setPassThroughKeys", Qt::DirectConnection,
                                         Q_ARG(QObject*, scope), Q_ARG(QStringList, keys), Q_ARG(QVariantList, targets));
    }

    // The screensaver's onClosed (the keys it still has down, then the input), and main.qml destroying the popup.
    void closeDropping(QQuickItem* item) {
        drop(item);
        controller.releaseControl(item);
        delete item;
    }

    // Upstream alone: the input is given back and the popup destroyed, with no dropPendingKeys().
    void closeWithoutDrop(QQuickItem* item) {
        controller.releaseControl(item);
        delete item;
    }

    // Sends a key event of the keypad to the window. True when the controller consumed it: it reached neither the
    // window nor anything behind it.
    bool send(QEvent::Type type, Qt::Key key, bool autoRepeat = false) {
        QKeyEvent event(type, key, Qt::NoModifier, QString(), autoRepeat);
        event.ignore();
        QCoreApplication::sendEvent(&source, &event);
        return event.isAccepted();
    }
    bool press(Qt::Key key) { return send(QEvent::KeyPress, key); }
    bool repeat(Qt::Key key) { return send(QEvent::KeyPress, key, true); }
    bool release(Qt::Key key) { return send(QEvent::KeyRelease, key); }

    void touch() {
        QMouseEvent event(QEvent::MouseButtonPress, QPointF(10, 10), QPointF(10, 10), Qt::LeftButton, Qt::LeftButton,
                          Qt::NoModifier);
        QCoreApplication::sendEvent(&source, &event);
    }

    void forget() {
        log.clear();
        pressed.clear();
        released.clear();
        pressedFor.clear();
        releasedFor.clear();
    }

    // the owner the i-th release went out with (null when there was no such release)
    QObject* releasedOwner(int i = 0) const {
        return i < releasedFor.count() ? releasedFor.at(i).at(0).value<QObject*>() : nullptr;
    }
};

/**
 * A key is routed to the item that had the input at its press: the auto-repeat presses and the release of that key go
 * to the same item, or, once that item is destroyed, to the item in front (upstream). The screensaver is destroyed
 * right after it closes, and something else can close it under a key that is still down (a wake, a lift, a tap). Its
 * onClosed therefore hands the keys it still has down to dropPendingKeys(): they become the controller's own. Their
 * auto-repeat presses then only count as activity, and their release goes out with the controller as its owner, so
 * that it reaches no scope but still reaches the handlers that listen to every owner.
 */
class testInputControllerDroppedKeys : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();

    void popupTakesTheKeys();
    void destroyedOwner_upstreamSendsItsKeysToTheItemInFront();

    void dropPendingKeys_canBeCalledFromQml();
    void droppedKeys_repeatsReachNoHandler();
    void droppedKeys_repeatsStillCountAsActivity();
    void droppedKeys_repeatsAreKeptFromTheFocusChain();
    void droppedKeys_releaseGoesToNoScope();
    void droppedKeys_repeatAfterTheRelease_goesToThePage();
    void droppedKeys_freshPressIsRoutedAgain();
    void droppedKeys_lostRelease_nextPressIsNormal();
    void dropPendingKeys_leavesOtherOwnersKeys();
    void dropPendingKeys_takesEveryKeyOfThatOwner();
    void dropPendingKeys_ofAnOwnerWithNoKeyDown_dropsNothing();
    void dropPendingKeys_null_leavesADestroyedOwnersKeysToUpstream();
    void dropPendingKeys_ofTheControllerItself_dropsNothing();
    void droppedKeys_keptAcrossAReopen();
    void droppedKeys_desktopHold_noReleaseMidHold();
    void droppedKeys_deferredFinalRelease();
    void droppedKeys_releaseAlreadyHeldBack();
    void droppedKeys_leaveTheKeypadStateAlone();
    void droppedEscape_devModel();
    void droppedPower_holdStillBringsThePowerOffDialog();
    void droppedPower_shortPressBringsNoDialog();

    void passThrough_registeredKeyGoesToTheScreenBehind();
    void passThrough_unregisteredKeyStaysWithTheScreensaver();
    void passThrough_repeatOfAnEarlierPressIsNotPassed();
    void passThrough_onlyWhileTheScopeIsInFront();
    void passThrough_nothingBehind_theScreensaverKeepsTheKey();
    void passThrough_hiddenEntryBehindIsSkipped();
    void passThrough_onlyAHiddenEntryBehind_theScreensaverKeepsTheKey();
    void passThrough_screenBehindGetsTheKey();
    void passThrough_dialogBehind_theScreensaverKeepsTheKey();
    void passThrough_menuNestedInTheScreen_theScreensaverKeepsTheKey();
    void passThrough_noTargets_nothingPasses();
    void passThrough_signalOrder();
    void passThrough_heldSteeringKeyIsStillDroppedAtTheClose();
    void passThrough_powerHoldStillBringsThePowerOffDialogOnce();
    void passThrough_devEscapeIsBack();
    void passThrough_handlerThatGivesTheInputBack_notPassed();
    void passThrough_emptyListOfAnotherScope_leavesTheKeys();
    void passThrough_deferredReleaseReachesTheScreenBehind();
    void passThrough_pressActivatedKeypadDuringThePassedPress();
    void passThrough_handlerThatTakesTheInputKeepsItsPopupInFront();
    void passThrough_screensaverMayGiveTheInputBackWhileItIsPassed();
    void passThrough_emptyListOrScopeGone_clearsIt();
    void passThrough_canBeCalledFromQml();
};

void testInputControllerDroppedKeys::initTestCase() {
    // the window of the fixture is never shown or rendered; the software backend keeps OpenGL out of it on every
    // platform plugin
    qputenv("QT_QUICK_BACKEND", "software");
    // the controller's debug lines are counted below, whatever the machine's logging rules say
    QLoggingCategory::setFilterRules(QStringLiteral("uc.ui.input.debug=true"));
    g_previous = qInstallMessageHandler(capture);
}

void testInputControllerDroppedKeys::cleanupTestCase() {
    qInstallMessageHandler(g_previous);
}

void testInputControllerDroppedKeys::init() {
    g_lines.clear();
}

void testInputControllerDroppedKeys::popupTakesTheKeys() {
    Fixture f;
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(f.page));

    QQuickItem* popup = f.popup();
    // the items of a window that was never shown count as visible: the popup is the item in front
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(popup));

    QVERIFY(!f.press(kDown));
    QVERIFY(!f.repeat(kDown));
    QVERIFY(!f.release(kDown));

    QCOMPARE(f.log, QStringList({"popup p:DPAD_DOWN", "popup p:DPAD_DOWN", "popup r:DPAD_DOWN"}));
    // each of them takes the second path too
    QCOMPARE(f.source.received, QStringList({"press Down", "auto-repeat press Down", "release Down"}));
}

/**
 * Upstream's routing that dropPendingKeys() exists for: with no drop, the rest of a hold goes to the item in front
 * once the owner of the key is destroyed. If a merge makes this fail, upstream changed that rule: look at
 * dropPendingKeys() and at docs/UPSTREAM_MERGE.md again.
 */
void testInputControllerDroppedKeys::destroyedOwner_upstreamSendsItsKeysToTheItemInFront() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.controller.releaseControl(popup);
    delete popup;
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(f.page));
    f.repeat(kDown);
    f.release(kDown);

    QCOMPARE(f.log, QStringList({"popup p:DPAD_DOWN", "page p:DPAD_DOWN", "page r:DPAD_DOWN"}));
}

/**
 * The call ChargingScreen.qml's onClosed makes, made by a QML engine: ui.inputController.dropPendingKeys(<its scope>).
 * QML only sees a method that is Q_INVOKABLE and public; without it onClosed throws a TypeError before it gives the
 * input back, and the page behind gets the rest of the hold again.
 */
void testInputControllerDroppedKeys::dropPendingKeys_canBeCalledFromQml() {
    Fixture     f;
    QQuickItem* popup = f.popup();
    f.press(kDown);

    QQmlEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("inputController"), &f.controller);
    engine.rootContext()->setContextProperty(QStringLiteral("scope"), popup);
    QQmlExpression call(engine.rootContext(), nullptr, QStringLiteral("inputController.dropPendingKeys(scope)"));
    call.evaluate();
    QVERIFY2(!call.hasError(), qPrintable(call.error().toString()));

    // and the call did its work: the repeat of the popup's key is dropped
    QVERIFY(f.repeat(kDown));
}

void testInputControllerDroppedKeys::droppedKeys_repeatsReachNoHandler() {
    Fixture f;
    f.alwaysOn();
    QQuickItem* popup = f.popup();

    f.press(kDown);
    QCOMPARE(f.log, QStringList({"always-on p:DPAD_DOWN", "popup p:DPAD_DOWN"}));
    f.closeDropping(popup);
    f.forget();

    for (int i = 0; i < 3; ++i) {
        f.repeat(kDown);
    }

    // not the page in front, and not a handler that listens to every owner: with no press before it, such a handler
    // takes a repeat for a press
    QCOMPARE(f.log, QStringList());
    QCOMPARE(f.pressedFor.count(), 0);
    // one debug line each, with the button's name
    QCOMPARE(g_lines.filter(QStringLiteral("Key repeat dropped: \"DPAD_DOWN\"")).count(), 3);
}

void testInputControllerDroppedKeys::droppedKeys_repeatsStillCountAsActivity() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeDropping(popup);
    f.forget();

    for (int i = 0; i < 3; ++i) {
        f.repeat(kDown);
    }

    // the idle timer and the phantom-wake check listen to keyPressed: a held button is activity
    QCOMPARE(f.pressed.count(), 3);
    for (int i = 0; i < 3; ++i) {
        QCOMPARE(f.pressed.at(i).at(0).toString(), QStringLiteral("DPAD_DOWN"));
    }
    QCOMPARE(f.pressedFor.count(), 0);
}

void testInputControllerDroppedKeys::droppedKeys_repeatsAreKeptFromTheFocusChain() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeDropping(popup);
    QCOMPARE(f.source.received, QStringList({"press Down"}));

    // consumed: the focused control of the page in front would take it for a press
    QVERIFY(f.repeat(kDown));
    QVERIFY(f.repeat(kDown));
    QCOMPARE(f.source.received, QStringList({"press Down"}));

    // the repeat of a key that was not dropped still takes both paths
    f.press(kUp);
    QVERIFY(!f.repeat(kUp));
    QCOMPARE(f.source.received, QStringList({"press Down", "press Up", "auto-repeat press Up"}));

    // and the release of the dropped key is not consumed
    QVERIFY(!f.release(kDown));
    QCOMPARE(f.source.received.last(), QStringLiteral("release Down"));
}

void testInputControllerDroppedKeys::droppedKeys_releaseGoesToNoScope() {
    Fixture f;
    f.alwaysOn();
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeDropping(popup);
    f.forget();

    f.release(kDown);

    QCOMPARE(f.released.count(), 1);
    QCOMPARE(f.released.at(0).at(0).toString(), QStringLiteral("DPAD_DOWN"));
    QCOMPARE(f.releasedFor.count(), 1);
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(&f.controller));
    QCOMPARE(f.releasedFor.at(0).at(1).toString(), QStringLiteral("DPAD_DOWN"));
    // nothing for the page; a handler that listens to every owner gets the release of the press it saw (main.qml's
    // VOICE handler stops the voice assistant on it)
    QCOMPARE(f.log, QStringList({"always-on r:DPAD_DOWN"}));
}

/**
 * The release takes the mark with it (upstream's m_keyOwner.take()). An auto-repeat press that still arrives after it
 * belongs to no one, and upstream sends such a press to the item in front.
 */
void testInputControllerDroppedKeys::droppedKeys_repeatAfterTheRelease_goesToThePage() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeDropping(popup);
    f.release(kDown);
    f.forget();

    QVERIFY(!f.repeat(kDown));
    QCOMPARE(f.log, QStringList({"page p:DPAD_DOWN"}));
}

// The next hold of the same key is the page's from its plain press on. (A plain press overwrites the mark whether or
// not the release took it; that the release takes it is droppedKeys_repeatAfterTheRelease_goesToThePage.)
void testInputControllerDroppedKeys::droppedKeys_freshPressIsRoutedAgain() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeDropping(popup);
    f.repeat(kDown);
    f.release(kDown);
    f.forget();

    f.press(kDown);
    f.repeat(kDown);
    f.release(kDown);

    QCOMPARE(f.log, QStringList({"page p:DPAD_DOWN", "page p:DPAD_DOWN", "page r:DPAD_DOWN"}));
}

void testInputControllerDroppedKeys::droppedKeys_lostRelease_nextPressIsNormal() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeDropping(popup);
    f.repeat(kDown);
    // the release never arrives: swallowed while the input is blocked
    f.controller.blockInput(true);
    f.release(kDown);
    f.controller.blockInput(false);
    QCOMPARE(f.released.count(), 0);
    f.forget();

    f.press(kDown);
    f.repeat(kDown);
    f.release(kDown);

    QCOMPARE(f.log, QStringList({"page p:DPAD_DOWN", "page p:DPAD_DOWN", "page r:DPAD_DOWN"}));
}

void testInputControllerDroppedKeys::dropPendingKeys_leavesOtherOwnersKeys() {
    Fixture f;

    // held on the page since before the popup opened
    f.press(kUp);
    QQuickItem* popup = f.popup();
    f.press(kDown);
    f.closeDropping(popup);
    f.forget();

    f.repeat(kUp);
    f.repeat(kDown);
    f.release(kUp);
    f.release(kDown);

    QCOMPARE(f.log, QStringList({"page p:DPAD_UP", "page r:DPAD_UP"}));
}

void testInputControllerDroppedKeys::dropPendingKeys_takesEveryKeyOfThatOwner() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    // Eight keys, so that only the sort puts their names in order. The controller keeps the keys in a hash, whose order
    // follows Qt's per-process seed: with two keys an unsorted line came out right in one run of two. With these
    // eight no seed does it (the order depends on the seed's low nine bits and on the rest modulo the hash's 17
    // buckets, and none of those 8704 cases is the alphabetical one).
    const QList<Qt::Key> keys = {Qt::Key_Up,       Qt::Key_Down,       Qt::Key_Left,      Qt::Key_Right,
                                 Qt::Key_VolumeUp, Qt::Key_VolumeDown, Qt::Key_ChannelUp, Qt::Key_ChannelDown};
    for (Qt::Key key : keys) {
        f.press(key);
    }
    // one line at info for the journal: the keys in alphabetical order, then the owner as every other line of the
    // controller prints it, its name in quotes
    const QRegularExpression line(
        QStringLiteral("^Key\\(s\\) still down when their owner closed: CHANNEL_DOWN, CHANNEL_UP, DPAD_DOWN, "
                       "DPAD_LEFT, DPAD_RIGHT, DPAD_UP, VOLUME_DOWN, VOLUME_UP; the rest of each press is ignored "
                       "\\(owner QQuickItem\\(0x[0-9a-f]+, name = \"popup\"\\)\\)$"));
    QTest::ignoreMessage(QtInfoMsg, line);
    f.closeDropping(popup);
    QCOMPARE(droppedLines(), 1);
    f.forget();

    for (Qt::Key key : keys) {
        QVERIFY(f.repeat(key));
    }
    for (Qt::Key key : keys) {
        f.release(key);
    }

    QCOMPARE(f.log, QStringList());
    QCOMPARE(f.pressedFor.count(), 0);
    QCOMPARE(f.releasedFor.count(), keys.size());
    for (int i = 0; i < keys.size(); ++i) {
        QCOMPARE(f.releasedOwner(i), static_cast<QObject*>(&f.controller));
    }
}

void testInputControllerDroppedKeys::dropPendingKeys_ofAnOwnerWithNoKeyDown_dropsNothing() {
    Fixture f;
    f.popup();

    f.press(kDown);
    // the page has no key down: the popup's key stays the popup's, and nothing is written
    f.drop(f.page);
    QCOMPARE(droppedLines(), 0);
    f.repeat(kDown);
    f.release(kDown);

    QCOMPARE(f.log, QStringList({"popup p:DPAD_DOWN", "popup p:DPAD_DOWN", "popup r:DPAD_DOWN"}));
}

/**
 * dropPendingKeys(nullptr) does nothing. The entry of a key whose owner was destroyed without a drop is a null
 * pointer as well: such a key must stay with upstream's rule (the item in front) and not become a dropped one.
 */
void testInputControllerDroppedKeys::dropPendingKeys_null_leavesADestroyedOwnersKeysToUpstream() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeWithoutDrop(popup);
    f.drop(nullptr);
    QCOMPARE(droppedLines(), 0);
    f.forget();

    QVERIFY(!f.repeat(kDown));
    f.release(kDown);
    QCOMPARE(f.log, QStringList({"page p:DPAD_DOWN", "page r:DPAD_DOWN"}));
}

// dropPendingKeys(<the controller>) while a key is marked: nothing is dropped a second time, and no second line
void testInputControllerDroppedKeys::dropPendingKeys_ofTheControllerItself_dropsNothing() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeDropping(popup);
    QCOMPARE(droppedLines(), 1);
    f.drop(&f.controller);
    QCOMPARE(droppedLines(), 1);

    QVERIFY(f.repeat(kDown));
    f.release(kDown);
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(&f.controller));
}

void testInputControllerDroppedKeys::droppedKeys_keptAcrossAReopen() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeDropping(popup);
    f.forget();

    // the screensaver comes back while the key is still down
    f.popup(QStringLiteral("popup2"));
    f.repeat(kDown);
    f.repeat(kDown);
    f.release(kDown);
    QCOMPARE(f.log, QStringList());

    // the next press is the new popup's
    f.press(kDown);
    f.release(kDown);
    QCOMPARE(f.log, QStringList({"popup2 p:DPAD_DOWN", "popup2 r:DPAD_DOWN"}));
}

void testInputControllerDroppedKeys::droppedKeys_desktopHold_noReleaseMidHold() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    f.closeDropping(popup);
    f.forget();

    // a held key of a desktop keyboard repeats as release/press pairs, both flagged as auto-repeat. The release is
    // held back, and the press of the pair cancels it: also when that press is a dropped one.
    f.send(QEvent::KeyRelease, kDown, true);
    f.repeat(kDown);
    QTest::qWait(kDeferredReleaseMs + 100);
    QCOMPARE(f.released.count(), 0);

    // still dropped after it
    f.send(QEvent::KeyRelease, kDown, true);
    f.repeat(kDown);
    QCOMPARE(f.log, QStringList());
    QCOMPARE(f.pressedFor.count(), 0);

    // the release that ends the hold is flagged as well: it goes out after the deferral, to no scope
    f.send(QEvent::KeyRelease, kDown, true);
    QCOMPARE(f.released.count(), 0);
    QTRY_COMPARE_WITH_TIMEOUT(f.released.count(), 1, 2000);
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(&f.controller));
    QCOMPARE(f.log, QStringList());
}

void testInputControllerDroppedKeys::droppedKeys_deferredFinalRelease() {
    Fixture f;
    f.alwaysOn();
    QQuickItem* popup = f.popup();

    // a held key of the device: presses flagged as auto-repeat with no release in between
    f.press(kDown);
    f.closeDropping(popup);
    f.repeat(kDown);
    f.repeat(kDown);
    f.forget();

    // its release can be flagged as auto-repeat: it goes out after the deferral
    f.send(QEvent::KeyRelease, kDown, true);
    QCOMPARE(f.released.count(), 0);
    QTRY_COMPARE_WITH_TIMEOUT(f.released.count(), 1, 2000);

    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(&f.controller));
    QCOMPARE(f.log, QStringList({"always-on r:DPAD_DOWN"}));
}

void testInputControllerDroppedKeys::droppedKeys_releaseAlreadyHeldBack() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    // the release, flagged as auto-repeat, is already held back when the popup closes
    f.press(kDown);
    f.send(QEvent::KeyRelease, kDown, true);
    f.closeDropping(popup);
    f.forget();

    QTRY_COMPARE_WITH_TIMEOUT(f.released.count(), 1, 2000);
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(&f.controller));
    QCOMPARE(f.log, QStringList());
}

void testInputControllerDroppedKeys::droppedKeys_leaveTheKeypadStateAlone() {
    Fixture     f;
    QQuickItem* popup = f.popup();

    f.press(kDown);
    QVERIFY(f.controller.keypadActive());
    f.closeDropping(popup);

    // the screen is touched while the key is still down: the keypad is no longer in use
    f.touch();
    QVERIFY(!f.controller.keypadActive());
    QSignalSpy keypad(&f.controller, &InputController::keypadActiveChanged);

    f.repeat(kDown);
    QVERIFY(!f.controller.keypadActive());
    QCOMPARE(keypad.count(), 0);

    // the repeat of a key that was not dropped does bring the keypad back (upstream)
    f.press(kUp);
    f.touch();
    QVERIFY(!f.controller.keypadActive());
    f.repeat(kUp);
    QVERIFY(f.controller.keypadActive());
}

void testInputControllerDroppedKeys::droppedEscape_devModel() {
    Fixture     f(uc::hw::HardwareModel::DEV);
    QQuickItem* popup = f.popup();

    // the desktop simulator: Escape of the computer keyboard is the BACK button
    f.press(Qt::Key_Escape);
    QCOMPARE(f.log, QStringList({"popup p:BACK"}));
    f.closeDropping(popup);
    f.forget();

    // (the desktop model consumes every Escape event, dropped or not: what tells them apart is checked below)
    f.send(QEvent::KeyRelease, Qt::Key_Escape, true);
    f.send(QEvent::KeyPress, Qt::Key_Escape, true);

    QCOMPARE(f.pressed.count(), 1);
    QCOMPARE(f.pressed.at(0).at(0).toString(), QStringLiteral("BACK"));
    QCOMPARE(f.pressedFor.count(), 0);
    QCOMPARE(f.log, QStringList());
    // of the pair only the release reaches the window, as BACK
    QCOMPARE(f.source.received, QStringList({"press Exit", "auto-repeat release Exit"}));

    f.send(QEvent::KeyRelease, Qt::Key_Escape, true);
    QTRY_COMPARE_WITH_TIMEOUT(f.released.count(), 1, 2000);
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(&f.controller));
    QCOMPARE(f.releasedFor.at(0).at(1).toString(), QStringLiteral("BACK"));
    QCOMPARE(f.log, QStringList());
}

/**
 * POWER held through the close still brings the power-off dialog. The 3 s hold is upstream's: it starts at the plain
 * press, which the popup got, and ends at the release. The drop must leave it alone, and the dropped repeats must
 * neither end it nor start it again.
 */
void testInputControllerDroppedKeys::droppedPower_holdStillBringsThePowerOffDialog() {
    QElapsedTimer held;
    qint64        dialogAt = -1;
    int           dialogs = 0;
    Fixture       f;
    f.alwaysOn();
    QQuickItem* popup = f.popup();
    QObject::connect(&f.controller, &InputController::globalPowerLongPressed, &f.holder, [&held, &dialogAt, &dialogs] {
        dialogAt = held.elapsed();
        ++dialogs;
    });

    held.start();
    f.press(kPower);
    QCOMPARE(f.log, QStringList({"always-on p:POWER", "popup p:POWER"}));
    f.closeDropping(popup);
    QCOMPARE(droppedLines(), 1);
    f.forget();

    // held on: the keypad's repeats, from 600 ms on every 150 ms, until the dialog comes
    QTest::qWait(600);
    int repeats = 0;
    while (dialogs == 0 && held.elapsed() < 2 * kPowerHoldMs) {
        QVERIFY(f.repeat(kPower));
        ++repeats;
        QTest::qWait(150);
    }
    QCOMPARE(dialogs, 1);
    // at its time, counted from the press (Qt lets a coarse timer fire up to 5 % early; the bound leaves 10 %)
    QVERIFY2(dialogAt >= kPowerHoldMs * 9 / 10, qPrintable(QStringLiteral("it came after %1 ms").arg(dialogAt)));

    // still held: no second dialog
    for (int i = 0; i < 3; ++i) {
        QVERIFY(f.repeat(kPower));
        ++repeats;
        QTest::qWait(150);
    }
    QCOMPARE(dialogs, 1);

    // every repeat was activity, and none reached a handler
    QCOMPARE(f.pressed.count(), repeats);
    QCOMPARE(f.pressedFor.count(), 0);
    QCOMPARE(f.log, QStringList());

    QVERIFY(!f.release(kPower));
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(&f.controller));
    QCOMPARE(f.log, QStringList({"always-on r:POWER"}));
}

/**
 * A short press of POWER that the close cuts into brings no dialog: the release of the dropped key ends the hold, as
 * the release of any POWER press does. That is the press that wakes the remote with Close on wake at Always.
 */
void testInputControllerDroppedKeys::droppedPower_shortPressBringsNoDialog() {
    Fixture     f;
    QQuickItem* popup = f.popup();
    QSignalSpy  dialog(&f.controller, &InputController::globalPowerLongPressed);

    f.press(kPower);
    f.closeDropping(popup);
    QCOMPARE(droppedLines(), 1);
    QTest::qWait(150);
    QVERIFY(!f.release(kPower));
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(&f.controller));

    // a hold that was not ended would run out 3 s after the press
    QTest::qWait(kPowerHoldMs + 400);
    QCOMPARE(dialog.count(), 0);
}

/**
 * "Buttons pass through" (v1.7.0): the screensaver registers the keys that pass (ChargingScreen.qml, when it opens).
 * A press of one of them while the screensaver is in front goes to the screen behind it: once (keyPressed for the idle
 * timer and the phantom-wake check, keyPressedFor with the screen behind as owner), and that screen also gets the
 * repeats and the release. keyPassedThrough tells the screensaver to close. The Qt event still goes on to the focus
 * chain, as every key event does.
 */
void testInputControllerDroppedKeys::passThrough_registeredKeyGoesToTheScreenBehind() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QSignalSpy  passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));
    QVERIFY2(passed.isValid(), "the controller has keyPassedThrough");
    QVERIFY2(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}), "the controller has setPassThroughKeys");

    QVERIFY(!f.press(kVolUp));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(f.page));
    QCOMPARE(passed.count(), 1);
    QCOMPARE(passed.at(0).at(0).value<QObject*>(), static_cast<QObject*>(screensaver));
    QCOMPARE(passed.at(0).at(1).toString(), QStringLiteral("VOLUME_UP"));
    QCOMPARE(f.pressed.count(), 1);
    QCOMPARE(f.pressedFor.count(), 1);
    QCOMPARE(f.pressedFor.at(0).at(0).value<QObject*>(), static_cast<QObject*>(f.page));

    QVERIFY(!f.repeat(kVolUp));
    QVERIFY(!f.release(kVolUp));
    QCOMPARE(f.log, QStringList({"page p:VOLUME_UP", "page p:VOLUME_UP", "page r:VOLUME_UP"}));
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(f.page));
    QCOMPARE(f.source.received, QStringList({"press Volume Up", "auto-repeat press Volume Up", "release Volume Up"}));
    QCOMPARE(g_lines.filter(QStringLiteral("passed through")).count(), 1);
}

void testInputControllerDroppedKeys::passThrough_unregisteredKeyStaysWithTheScreensaver() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QSignalSpy  passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));

    f.press(kDown);
    f.release(kDown);
    QCOMPARE(f.log, QStringList({"screensaver p:DPAD_DOWN", "screensaver r:DPAD_DOWN"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(screensaver));
    QCOMPARE(passed.count(), 0);
}

// only the press is handed over: the rest of a key the screensaver got before it registered stays the screensaver's
void testInputControllerDroppedKeys::passThrough_repeatOfAnEarlierPressIsNotPassed() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QSignalSpy  passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));

    f.press(kVolUp);
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    f.repeat(kVolUp);
    f.release(kVolUp);
    QCOMPARE(f.log, QStringList({"screensaver p:VOLUME_UP", "screensaver p:VOLUME_UP", "screensaver r:VOLUME_UP"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(screensaver));
    QCOMPARE(passed.count(), 0);
}

// a popup that took the input over the screensaver gets the key: the screensaver is not in front, nothing is passed,
// and the screensaver is in front again once that popup has gone
void testInputControllerDroppedKeys::passThrough_onlyWhileTheScopeIsInFront() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    QQuickItem* dialog = f.popup(QStringLiteral("dialog"));
    QSignalSpy  passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));

    f.press(kVolUp);
    f.release(kVolUp);
    QCOMPARE(f.log, QStringList({"dialog p:VOLUME_UP", "dialog r:VOLUME_UP"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(dialog));
    QCOMPARE(passed.count(), 0);
    f.closeWithoutDrop(dialog);
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(screensaver));
}

// a screensaver that opened before the main screen exists (DEV, a start on the charger): nothing behind it to take the
// key, so the screensaver gets the press as before, and stays in front
void testInputControllerDroppedKeys::passThrough_nothingBehind_theScreensaverKeepsTheKey() {
    Fixture f;
    // no base owner: setBaseOwner() ignores null (upstream), so the page goes away (its QPointer clears)
    delete f.page;
    f.page = nullptr;
    f.targets.clear();  // the page was the only screen
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QSignalSpy  passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));

    f.press(kVolUp);
    QCOMPARE(f.log, QStringList({"screensaver p:VOLUME_UP"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(screensaver));
    QCOMPARE(passed.count(), 0);
}

// a hidden entry left in the stack under the screensaver (the stack is cleaned only when the input changes hands) is
// not the screen behind: upstream's updateActive() drops it and picks the page
void testInputControllerDroppedKeys::passThrough_hiddenEntryBehindIsSkipped() {
    Fixture     f;
    QQuickItem* hidden = f.popup(QStringLiteral("hidden"));
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    hidden->setVisible(false);
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));

    f.press(kVolUp);
    QCOMPARE(f.log, QStringList({"page p:VOLUME_UP"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(f.page));
}

// and when that hidden entry is all there is behind the screensaver (no base owner), nothing takes the key: it stays
// the screensaver's
void testInputControllerDroppedKeys::passThrough_onlyAHiddenEntryBehind_theScreensaverKeepsTheKey() {
    Fixture f;
    delete f.page;
    f.page = nullptr;
    f.targets.clear();  // the page was the only screen
    QQuickItem* hidden = f.popup(QStringLiteral("hidden"));
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    hidden->setVisible(false);
    QSignalSpy passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));

    f.press(kVolUp);
    QCOMPARE(f.log, QStringList({"screensaver p:VOLUME_UP"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(screensaver));
    QCOMPARE(passed.count(), 0);
}

// the screen behind is the item under the screensaver, not the base owner: a detail screen open on the page
void testInputControllerDroppedKeys::passThrough_screenBehindGetsTheKey() {
    Fixture     f;
    QQuickItem* detail = f.screen(QStringLiteral("detail"));
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));

    f.press(kVolUp);
    f.release(kVolUp);
    QCOMPARE(f.log, QStringList({"detail p:VOLUME_UP", "detail r:VOLUME_UP"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(detail));
}

// A dialog left open under the screensaver (the power-off dialog, "… is not responding — Try again", a confirmation,
// a menu: popups outside the screens) never gets a passed key: one OK there would act unseen (power the remote off,
// resend a command). The screensaver keeps the press, as with the switch off, and stays in front; it closes on the
// release (ChargingScreen.qml), and the dialog is in front again.
void testInputControllerDroppedKeys::passThrough_dialogBehind_theScreensaverKeepsTheKey() {
    Fixture     f;
    QQuickItem* dialog = f.popup(QStringLiteral("dialog"));
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    QSignalSpy passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));
    QSignalSpy changed(&f.controller, &InputController::activeItemChanged);

    f.press(kVolUp);
    f.release(kVolUp);
    QCOMPARE(f.log, QStringList({"screensaver p:VOLUME_UP", "screensaver r:VOLUME_UP"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(screensaver));
    QCOMPARE(passed.count(), 0);
    QCOMPARE(changed.count(), 0);  // the input never changed hands, so nothing was announced
    f.closeDropping(screensaver);
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(dialog));
    QCOMPARE(g_lines.filter(QStringLiteral("passed through")).count(), 0);
}

// A menu nested in the screen that took the input (an activity's "fix states" menu, a sheet in the page's container,
// the help tips) is no screen either: only the screens themselves are targets. The page menu with a page's delete
// revealed deletes it on OK, with no confirmation (PageSelector.qml), so it must get nothing.
void testInputControllerDroppedKeys::passThrough_menuNestedInTheScreen_theScreensaverKeepsTheKey() {
    Fixture     f;
    QQuickItem* menu = f.nested(QStringLiteral("menu"));
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    QSignalSpy passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));

    f.press(kVolUp);
    f.release(kVolUp);
    QCOMPARE(f.log, QStringList({"screensaver p:VOLUME_UP", "screensaver r:VOLUME_UP"}));
    QCOMPARE(passed.count(), 0);
    f.closeDropping(screensaver);
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(menu));
}

// registered with no targets (a screensaver main.qml gave none): nothing is a screen, nothing passes
void testInputControllerDroppedKeys::passThrough_noTargets_nothingPasses() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}, {}));
    QSignalSpy passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));

    f.press(kVolUp);
    QCOMPARE(f.log, QStringList({"screensaver p:VOLUME_UP"}));
    QCOMPARE(passed.count(), 0);
}

// the order inputController.h promises: the input changes hands, the screensaver hears it was passed, then the press
// goes out once with the new owner
void testInputControllerDroppedKeys::passThrough_signalOrder() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    Recorder recorder(&f.controller);

    f.press(kVolUp);
    QCOMPARE(recorder.order, QStringList({"activeItemChanged", "keyPassedThrough", "keyPressed", "keyPressedFor"}));
}

// Matrix steers with a key the screensaver holds (DPAD_UP, not registered) while another key passes: the held key stays
// the screensaver's, and its close drops it (dropPendingKeys()), so the page behind never gets its repeats or release
void testInputControllerDroppedKeys::passThrough_heldSteeringKeyIsStillDroppedAtTheClose() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));

    f.press(kUp);
    f.press(kVolUp);
    f.repeat(kUp);
    QCOMPARE(f.log, QStringList({"screensaver p:DPAD_UP", "page p:VOLUME_UP", "screensaver p:DPAD_UP"}));
    f.closeDropping(screensaver);
    QCOMPARE(droppedLines(), 1);
    f.forget();

    QVERIFY(f.repeat(kUp));
    QVERIFY(!f.release(kUp));
    QCOMPARE(f.log, QStringList());
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(&f.controller));
    f.release(kVolUp);
    QCOMPARE(f.log, QStringList({"page r:VOLUME_UP"}));
}

// "Power" on: a passed POWER goes to the page behind, and holding it 3 s still brings the power-off dialog, once
// (upstream's hold starts at the press, whoever owns it)
void testInputControllerDroppedKeys::passThrough_powerHoldStillBringsThePowerOffDialogOnce() {
    QElapsedTimer held;
    Fixture       f;
    QQuickItem*   screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("POWER")}));
    QSignalSpy dialog(&f.controller, &InputController::globalPowerLongPressed);

    held.start();
    f.press(kPower);
    QCOMPARE(f.log, QStringList({"page p:POWER"}));
    QTest::qWait(600);
    while (dialog.count() == 0 && held.elapsed() < 2 * kPowerHoldMs) {
        f.repeat(kPower);
        QTest::qWait(150);
    }
    QCOMPARE(dialog.count(), 1);
    for (int i = 0; i < 3; ++i) {
        f.repeat(kPower);
        QTest::qWait(150);
    }
    QCOMPARE(dialog.count(), 1);
    f.release(kPower);
    QCOMPARE(f.releasedOwner(f.releasedFor.count() - 1), static_cast<QObject*>(f.page));
    QVERIFY(!f.log.filter(QStringLiteral("screensaver")).count());
}

// the desktop simulator: Escape is BACK, and with "Back" on it passes like the remote's key
void testInputControllerDroppedKeys::passThrough_devEscapeIsBack() {
    Fixture     f(uc::hw::HardwareModel::DEV);
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("BACK")}));
    QSignalSpy passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));

    f.press(Qt::Key_Escape);
    QCOMPARE(f.log, QStringList({"page p:BACK"}));
    QCOMPARE(passed.count(), 1);
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(f.page));
}

// a handler of activeItemChanged that takes the input back for the screensaver while the press is being handed over:
// nothing is passed, and the screensaver keeps the press (it then closes on the release, as with the switch off)
void testInputControllerDroppedKeys::passThrough_handlerThatGivesTheInputBack_notPassed() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    QSignalSpy passed(&f.controller, SIGNAL(keyPassedThrough(QObject*, QString)));

    bool tookBack = false;
    QObject::connect(&f.controller, &InputController::activeItemChanged, &f.holder, [&f, screensaver, &tookBack]() {
        if (!tookBack && f.controller.activeItem() == f.page) {
            tookBack = true;
            f.controller.takeControl(screensaver);
        }
    });
    f.press(kVolUp);
    QVERIFY(tookBack);
    QCOMPARE(passed.count(), 0);
    QCOMPARE(f.log, QStringList({"screensaver p:VOLUME_UP"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(screensaver));
}

// an empty list clears only that scope's keys: a late call of an earlier screensaver leaves the current one's
void testInputControllerDroppedKeys::passThrough_emptyListOfAnotherScope_leavesTheKeys() {
    Fixture     f;
    QQuickItem* old = f.popup(QStringLiteral("old"));
    f.closeWithoutDrop(old);
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    QObject other;
    QVERIFY(f.passKeys(&other, {}));

    f.press(kVolUp);
    QCOMPARE(f.log, QStringList({"page p:VOLUME_UP"}));
}

// a release flagged as auto-repeat is held back 150 ms, then goes to the screen behind too
void testInputControllerDroppedKeys::passThrough_deferredReleaseReachesTheScreenBehind() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));

    f.press(kVolUp);
    f.send(QEvent::KeyRelease, kVolUp, true);
    QTRY_COMPARE_WITH_TIMEOUT(f.releasedFor.count(), 1, kDeferredReleaseMs + 500);
    QCOMPARE(f.releasedOwner(), static_cast<QObject*>(f.page));
    QCOMPARE(f.log, QStringList({"page p:VOLUME_UP", "page r:VOLUME_UP"}));
}

// the first key press after a touch makes the keypad active; a list shows its row on that press
// (pressActivatedKeypad()), also when the press was handed over
void testInputControllerDroppedKeys::passThrough_pressActivatedKeypadDuringThePassedPress() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    f.touch();

    bool activated = false;
    QObject::connect(&f.controller, &InputController::keyPressedFor, &f.holder,
                     [&f, &activated](QObject* owner, const QString&) {
                         if (owner == f.page) activated = f.controller.pressActivatedKeypad();
                     });
    f.press(kVolUp);
    QVERIFY(activated);
    QVERIFY(!f.controller.pressActivatedKeypad());
}

// the screen behind opens a popup on the passed press (a tile opens its detail screen): that popup is in front after
// the press, and stays in front when the screensaver gives the input back as it closes
void testInputControllerDroppedKeys::passThrough_handlerThatTakesTheInputKeepsItsPopupInFront() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));

    QQuickItem* opened = nullptr;
    QObject::connect(&f.controller, &InputController::keyPressedFor, &f.holder,
                     [&f, &opened](QObject* owner, const QString& key) {
                         if (owner == f.page && key == QLatin1String("VOLUME_UP") && !opened) {
                             opened = f.popup(QStringLiteral("opened"));
                         }
                     });
    f.press(kVolUp);
    QVERIFY(opened);
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(opened));
    f.closeDropping(screensaver);
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(opened));
}

// The screensaver closes from keyPassedThrough and, in its onClosed, gives the input back and clears its keys: calls
// into the controller from inside the hand-over. They must not wait for a lock the hand-over holds (a hang).
void testInputControllerDroppedKeys::passThrough_screensaverMayGiveTheInputBackWhileItIsPassed() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));

    // activeItemChanged comes from inside the hand-over, ahead of keyPassedThrough
    bool closed = false;
    QObject::connect(&f.controller, &InputController::activeItemChanged, &f.holder, [&f, screensaver, &closed]() {
        if (!closed && f.controller.activeItem() == f.page) {
            closed = true;
            f.controller.releaseControl(screensaver);
            f.passKeys(screensaver, {});
            f.controller.takeControl(f.page);
        }
    });
    f.press(kVolUp);
    QVERIFY(closed);
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(f.page));
    QCOMPARE(f.log, QStringList({"page p:VOLUME_UP"}));
}

// an empty list from the scope clears its keys; and once the screensaver has gone, a new popup in front gets its keys
// as usual
void testInputControllerDroppedKeys::passThrough_emptyListOrScopeGone_clearsIt() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));
    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    QVERIFY(f.passKeys(screensaver, {}));
    f.press(kVolUp);
    f.release(kVolUp);
    QCOMPARE(f.log, QStringList({"screensaver p:VOLUME_UP", "screensaver r:VOLUME_UP"}));

    QVERIFY(f.passKeys(screensaver, {QStringLiteral("VOLUME_UP")}));
    f.closeWithoutDrop(screensaver);
    QQuickItem* next = f.popup(QStringLiteral("next"));
    f.forget();
    f.press(kVolUp);
    QCOMPARE(f.log, QStringList({"next p:VOLUME_UP"}));
    QCOMPARE(f.controller.activeItem(), static_cast<QObject*>(next));
}

// the call ChargingScreen.qml makes when it opens, made by a QML engine: Q_INVOKABLE and public, a JS array of names
// and a JS array of items
void testInputControllerDroppedKeys::passThrough_canBeCalledFromQml() {
    Fixture     f;
    QQuickItem* screensaver = f.popup(QStringLiteral("screensaver"));

    QQmlEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("inputController"), &f.controller);
    engine.rootContext()->setContextProperty(QStringLiteral("scope"), screensaver);
    engine.rootContext()->setContextProperty(QStringLiteral("page"), f.page);
    QQmlExpression call(
        engine.rootContext(), nullptr,
        QStringLiteral("inputController.setPassThroughKeys(scope, [\"VOLUME_UP\", \"PLAY\"], [page])"));
    call.evaluate();
    QVERIFY2(!call.hasError(), qPrintable(call.error().toString()));

    f.press(Qt::Key_MediaTogglePlayPause);
    QCOMPARE(f.log, QStringList({"page p:PLAY"}));
}

QTEST_MAIN(testInputControllerDroppedKeys)

#include "test_input_controller_dropped_keys.moc"
