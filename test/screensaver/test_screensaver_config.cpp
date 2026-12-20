// Copyright (c) 2026 madalone. The REAL ScreensaverConfig (src/ui/screensaverconfig.cpp) with a real core::Api and
// Battery, built as upstream's test/hardware/test_battery.cpp builds them: the glue between the class and its rule
// headers, which the header-only tests and the QML mock can't see (for example loneTapAction() handed Matrix's "Flash"
// tap effect instead of TV Static's own "Flash on tap").
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QFile>
#include <QJSEngine>
#include <QMetaProperty>
#include <QQmlEngine>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "core/core.h"
#include "system/battery.h"
#include "ui/screensaverClosePolicy.h"
#include "ui/screensaverconfig.h"

// an unreachable address: the socket connection attempt is asynchronous and never completes during a test
static const QString kTestUrl = QStringLiteral("ws://127.0.0.1:1/ws");

namespace {

// the info lines of uc.ui.screensaver while one of these exists, oldest first (they still reach QtTest's handler)
class ScreensaverLog {
 public:
    ScreensaverLog() {
        s_lines.clear();
        s_previous = qInstallMessageHandler(&ScreensaverLog::handle);
    }
    ~ScreensaverLog() { qInstallMessageHandler(s_previous); }
    ScreensaverLog(const ScreensaverLog&) = delete;
    ScreensaverLog& operator=(const ScreensaverLog&) = delete;

    QStringList lines() const { return s_lines; }

 private:
    static void handle(QtMsgType type, const QMessageLogContext& context, const QString& message) {
        if (type == QtInfoMsg && context.category && qstrcmp(context.category, "uc.ui.screensaver") == 0) {
            s_lines.append(message);
        }
        if (s_previous) {
            s_previous(type, context, message);
        }
    }

    static QStringList      s_lines;
    static QtMessageHandler s_previous;
};

QStringList      ScreensaverLog::s_lines;
QtMessageHandler ScreensaverLog::s_previous = nullptr;

}  // namespace

class testScreensaverConfig : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void construction_writesOnlyTheCorrections();
    void loneTap_followsTvStaticsOwnSwitch();
    void matrixLoaded_notifiesWithTheTheme();
    void keys_perTheme();
    void direction_restoredOnMatrixOnly();
    void direction_notRestoredWithAutoRotate();
    void steering_bothSwitchesMayBeOn();
    void undockDelay_storedThroughTheRule();
    void undockDelay_shownInTheLog();
    void reopen_asksTheRuleAndLogsTheDecision();
    void reopen_canBeCalledFromQml();
    void reopen_notRightAfterAPassedKey();
    void wake_closesAfterTheWait();
    void wake_byATouchJustBeforeKeeps();
    void wake_aTouchDuringTheWaitKeeps();
    void wake_anOldTouchDoesNotCount();
    void wake_neverAndUndockedOnTheCharger();
    void wake_liftedKeepsAtEveryWakeAndClosesWhenTheChargerGoes();
    void wake_aSecondWakeDecidesAnew();
    void wake_aWaitingCloseCanBeDropped();
    void wake_chargerReportDuringTheWait();
    void wake_canBeCalledFromQml();
    void passThrough_offByDefault();
    void passThrough_eachSwitchFlipsOnlyItsKey();
    void passThrough_resetToDefaultsTurnsThemOff();  // calls resetDefaults() too, as the last one does
    void rotationDefaults_afterResetToDefaults();  // the last one: it empties the "charging" group

 private:
    QStringList            m_startupLines;
    QTemporaryDir          m_dir;
    QVariantMap            m_iniBefore;
    QVariantMap            m_iniAfter;  // what building the class left in the file
    uc::core::Api*         m_api = nullptr;
    uc::hw::Battery*       m_battery = nullptr;
    uc::ScreensaverConfig* m_cfg = nullptr;
};

void testScreensaverConfig::initTestCase() {
    QVERIFY(m_dir.isValid());
    const QString ini = m_dir.filePath(QStringLiteral("config.ini"));
    {
        // a config.ini as v1.6.5 can leave it: DPAD interactive off and Touchbar speed never touched, Touch directions
        // on, a remembered direction, and Rotation speed and Trail bend stored at 50 (the old default, which the rain
        // never applied), Rain layers never switched on
        QSettings s(ini, QSettings::IniFormat);
        s.setValue(QStringLiteral("charging/matrixDpadEnabled"), false);
        s.setValue(QStringLiteral("charging/matrixTapDirection"), true);
        s.setValue(QStringLiteral("charging/matrixLastDirection"), QStringLiteral("up"));
        s.setValue(QStringLiteral("charging/matrixAutoRotateSpeed"), 50);
        s.setValue(QStringLiteral("charging/matrixAutoRotateBend"), 50);
        s.setValue(QStringLiteral("ui/errorBannerSec"), 7);  // another class's setting in the same file
        s.sync();
        for (const QString& key : s.allKeys()) {
            m_iniBefore.insert(key, s.value(key));
        }
    }
    qputenv("UC_CONFIG_HOME", m_dir.path().toUtf8());
    // one instance per program: ScreensaverConfig::s_instance is never cleared
    m_api = new uc::core::Api(kTestUrl);
    m_battery = new uc::hw::Battery(m_api);
    ScreensaverLog log;
    m_cfg = new uc::ScreensaverConfig;
    m_startupLines = log.lines();
    QCoreApplication::processEvents();  // QSettings writes the file from the event loop
    QSettings onDisk(ini, QSettings::IniFormat);
    for (const QString& key : onDisk.allKeys()) {
        m_iniAfter.insert(key, onDisk.value(key));
    }
    // construction_writesOnlyTheCorrections looks at the above; the other tests need DPAD interactive on
    m_cfg->setdpadEnabled(true);
}

// Building the class reads config.ini and, since v1.6.6, corrects stored values once before it reads them
// (screensaverSettingsMigration.h; the rule's own cases are in test_screensaver_settings_migration.cpp). On this file
// that is Rotation speed 50 -> 30, Trail bend 50 -> 13, Touchbar speed off (v1.7.1: it did nothing while DPAD
// interactive was off) and the revision mark, each correction said in the log. Nothing else in the
// file changes. (Up to v1.6.5 this test was construction_writesNothing: building the class wrote nothing at all.)
void testScreensaverConfig::construction_writesOnlyTheCorrections() {
    QVariantMap expected = m_iniBefore;
    expected.insert(QStringLiteral("charging/matrixAutoRotateSpeed"), 30);
    expected.insert(QStringLiteral("charging/matrixAutoRotateBend"), 13);
    expected.insert(QStringLiteral("charging/matrixDpadTouchbarSpeed"), false);
    expected.insert(QStringLiteral("screensaverMeta/settingsRevision"), 2);
    const QStringList keys = m_iniAfter.keys();
    QCOMPARE(keys, QStringList(expected.keys()));
    for (const QString& key : keys) {
        QVERIFY2(m_iniAfter.value(key).toString() == expected.value(key).toString(),
                 qPrintable(key + QStringLiteral(" = ") + m_iniAfter.value(key).toString()));
    }
    // the class reads the corrected values
    QCOMPARE(m_cfg->autoRotateSpeed(), 30);
    QCOMPARE(m_cfg->autoRotateBend(), 13);
    QCOMPARE(m_cfg->dpadTouchbarSpeed(), false);
    // and a device log shows what was corrected
    const QByteArray atStartup = m_startupLines.join(QLatin1Char('|')).toUtf8();
    QVERIFY2(m_startupLines.filter(QStringLiteral("Stored setting corrected: Rotation speed 50 -> 30")).size() == 1,
             atStartup.constData());
    QVERIFY2(m_startupLines.filter(QStringLiteral("Stored setting corrected: Trail bend 50 -> 13")).size() == 1,
             atStartup.constData());
    QVERIFY2(
        m_startupLines.filter(QStringLiteral("Stored setting corrected: Touchbar speed stored as off")).size() == 1,
        atStartup.constData());
    QCOMPARE(m_startupLines.filter(QStringLiteral("Stored setting corrected")).size(), 3);
}

void testScreensaverConfig::loneTap_followsTvStaticsOwnSwitch() {
    m_cfg->settheme(QStringLiteral("tvstatic"));
    m_cfg->settvStaticFlashOnTap(true);
    m_cfg->settapFlash(false);  // Matrix's own "Flash" tap effect: must not matter here
    QCOMPARE(m_cfg->loneTapAction(), QStringLiteral("flash"));
    m_cfg->settvStaticFlashOnTap(false);
    m_cfg->settapFlash(true);
    QCOMPARE(m_cfg->loneTapAction(), QStringLiteral("nothing"));
    m_cfg->settheme(QStringLiteral("matrix"));
    QCOMPARE(m_cfg->loneTapAction(), QStringLiteral("effects"));
    m_cfg->settheme(QStringLiteral("starfield"));
    QCOMPARE(m_cfg->loneTapAction(), QStringLiteral("nothing"));
    m_cfg->settvStaticFlashOnTap(true);
}

// QML re-reads matrixLoaded on themeChanged; a name the Loader doesn't know counts as Matrix
void testScreensaverConfig::matrixLoaded_notifiesWithTheTheme() {
    const QMetaObject*  mo = m_cfg->metaObject();
    const QMetaProperty p = mo->property(mo->indexOfProperty("matrixLoaded"));
    QVERIFY(p.isValid());
    QVERIFY(p.hasNotifySignal());
    QCOMPARE(p.notifySignal().name(), QByteArray("themeChanged"));
    m_cfg->settheme(QStringLiteral("starfield"));
    QCOMPARE(p.read(m_cfg).toBool(), false);
    QSignalSpy spy(m_cfg, SIGNAL(themeChanged()));
    m_cfg->settheme(QStringLiteral("aurora"));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(p.read(m_cfg).toBool(), true);
    m_cfg->settheme(QStringLiteral("minimal"));
    QCOMPARE(p.read(m_cfg).toBool(), false);
    m_cfg->settheme(QStringLiteral("matrix"));
    QCOMPARE(p.read(m_cfg).toBool(), true);
}

// keyAction() / keyDirection() through the object: the theme and DPAD interactive (dpadEnabled) it reads
void testScreensaverConfig::keys_perTheme() {
    m_cfg->setdpadEnabled(true);
    m_cfg->settheme(QStringLiteral("starfield"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_UP")), QStringLiteral("close"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_MIDDLE")), QStringLiteral("close"));
    m_cfg->settheme(QStringLiteral("tvstatic"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("CHANNEL_UP")), QStringLiteral("close"));
    m_cfg->settheme(QStringLiteral("matrix"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_UP")), QStringLiteral("steer"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_MIDDLE")), QStringLiteral("ok"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("BACK")), QStringLiteral("close"));
    QCOMPARE(m_cfg->keyDirection(QStringLiteral("VOLUME_UP")), QStringLiteral("up-left"));
    m_cfg->setdpadEnabled(false);
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_UP")), QStringLiteral("close"));
    m_cfg->setdpadEnabled(true);
    m_cfg->settheme(QStringLiteral("aurora"));  // a name the Loader loads Matrix for
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_UP")), QStringLiteral("steer"));
    m_cfg->settheme(QStringLiteral("matrix"));
}

// directionToRestore() reads the theme, Remember direction (dpadPersist), both ways to steer and the stored direction
void testScreensaverConfig::direction_restoredOnMatrixOnly() {
    m_cfg->setlastDirection(QStringLiteral("up"));
    m_cfg->setdpadPersist(true);
    m_cfg->setdpadEnabled(true);
    m_cfg->settheme(QStringLiteral("matrix"));
    QCOMPARE(m_cfg->directionToRestore(), QStringLiteral("up"));
    m_cfg->settheme(QStringLiteral("tvstatic"));
    QCOMPARE(m_cfg->directionToRestore(), QString());
    m_cfg->settheme(QStringLiteral("matrix"));
    m_cfg->setdpadPersist(false);
    QCOMPARE(m_cfg->directionToRestore(), QString());
    m_cfg->setdpadPersist(true);
    m_cfg->setdpadEnabled(false);
    m_cfg->settapDirection(true);
    QCOMPARE(m_cfg->directionToRestore(), QStringLiteral("up"));
    m_cfg->settapDirection(false);
    QCOMPARE(m_cfg->directionToRestore(), QString());
    m_cfg->setdpadEnabled(true);
}

// v1.6.6, "Auto-rotate wins": directionToRestore() reads the Auto-rotate switch (gravityMode) too. With it on the
// screensaver opens rotating; the direction stays stored and is used again when Auto-rotate is off.
void testScreensaverConfig::direction_notRestoredWithAutoRotate() {
    m_cfg->setlastDirection(QStringLiteral("left"));
    m_cfg->setdpadPersist(true);
    m_cfg->setdpadEnabled(true);
    m_cfg->settheme(QStringLiteral("matrix"));
    m_cfg->setgravityMode(false);
    QCOMPARE(m_cfg->directionToRestore(), QStringLiteral("left"));
    m_cfg->setgravityMode(true);
    QCOMPARE(m_cfg->directionToRestore(), QString());
    QCOMPARE(m_cfg->lastDirection(), QStringLiteral("left"));
    m_cfg->setgravityMode(false);
    QCOMPARE(m_cfg->directionToRestore(), QStringLiteral("left"));
    m_cfg->setlastDirection(QStringLiteral("up"));
}

// Q4(a): the two ways to steer may both be on; setting one leaves the other alone, also when reading back
void testScreensaverConfig::steering_bothSwitchesMayBeOn() {
    m_cfg->setdpadEnabled(true);
    m_cfg->settapDirection(true);
    QCOMPARE(m_cfg->dpadEnabled(), true);
    QCOMPARE(m_cfg->tapDirection(), true);
    m_cfg->setdpadEnabled(false);
    m_cfg->setdpadEnabled(true);
    QCOMPARE(m_cfg->tapDirection(), true);
    m_cfg->settapDirection(false);
}

// "Undock delay" through the object: default 500, clamped and snapped like the rule, written and notified only on a
// change, in charging/undockCloseMs
void testScreensaverConfig::undockDelay_storedThroughTheRule() {
    QCOMPARE(m_cfg->undockCloseMs(), 500);
    QSignalSpy spy(m_cfg, SIGNAL(undockCloseMsChanged()));
    m_cfg->setUndockCloseMs(1000);
    QCOMPARE(m_cfg->undockCloseMs(), 1000);
    QCOMPARE(spy.count(), 1);
    m_cfg->setUndockCloseMs(1000);
    QCOMPARE(spy.count(), 1);  // no change, no signal
    m_cfg->setUndockCloseMs(99999);
    QCOMPARE(m_cfg->undockCloseMs(), 2000);
    m_cfg->setUndockCloseMs(600);
    QCOMPARE(m_cfg->undockCloseMs(), 500);
    m_cfg->setUndockCloseMs(750);
    QCOMPARE(m_cfg->undockCloseMs(), 750);
    QCOMPARE(spy.count(), 4);  // 1000, 2000, 500, 750
    m_cfg->setUndockCloseMs(500);
}

// The device log shows which Undock delay a test ran with: the stored value at start-up, and every change. Writing a
// value that snaps to the stored one changes nothing and logs nothing.
void testScreensaverConfig::undockDelay_shownInTheLog() {
    const QByteArray atStartup = m_startupLines.join(QLatin1Char('|')).toUtf8();
    QVERIFY2(m_startupLines.contains(QStringLiteral("Close on wake: Never")), atStartup.constData());
    QVERIFY2(m_startupLines.contains(QStringLiteral("Undock delay: 500 ms")), atStartup.constData());

    m_cfg->setUndockCloseMs(500);
    ScreensaverLog log;
    m_cfg->setUndockCloseMs(2000);
    m_cfg->setUndockCloseMs(2000);
    m_cfg->setUndockCloseMs(1900);  // snaps to 2000
    QCOMPARE(log.lines(), QStringList{QStringLiteral("Undock delay set to 2000 ms")});
    m_cfg->setUndockCloseMs(500);
    QCOMPARE(log.lines().count(), 2);
}

// A wake while no screensaver shows: the object asks the rule with what main.qml hands it (a lift the core has not
// confirmed yet opens nothing), and logs the decision only for a wake that would open the screensaver by upstream's
// rule
void testScreensaverConfig::reopen_asksTheRuleAndLogsTheDecision() {
    ScreensaverLog log;
    QCOMPARE(m_cfg->reopensOnWake(false, true, true, false), true);
    QCOMPARE(m_cfg->reopensOnWake(false, true, true, true), false);
    QCOMPARE(log.lines().count(), 2);
    QCOMPARE(log.lines().at(0), QStringLiteral("Wake on the charger: re-opens the screensaver"));
    QCOMPARE(log.lines().at(1), QStringLiteral("Wake on the charger: not re-opening the screensaver, the quick undock "
                                               "check is waiting for the core's charger report"));
    // from the dimmed display, not charging, no charger: nothing to decide, nothing logged
    QCOMPARE(m_cfg->reopensOnWake(true, true, true, false), false);
    QCOMPARE(m_cfg->reopensOnWake(false, false, true, true), false);
    QCOMPARE(m_cfg->reopensOnWake(false, true, false, false), false);
    QCOMPARE(log.lines().count(), 2);
}

// v1.7.0: a wake within kWakePassedKeyBeforeMs of a key that passed through the screensaver (notePassedKey(), from
// ChargingScreen.qml, so called here from JavaScript) opens nothing, and the log says why; a while later the same
// wake opens it
void testScreensaverConfig::reopen_notRightAfterAPassedKey() {
    QQmlEngine::setObjectOwnership(m_cfg, QQmlEngine::CppOwnership);
    QJSEngine engine;
    engine.globalObject().setProperty(QStringLiteral("ScreensaverConfig"), engine.newQObject(m_cfg));
    ScreensaverLog log;
    const QJSValue noted = engine.evaluate(QStringLiteral("ScreensaverConfig.notePassedKey()"));
    QVERIFY2(!noted.isError(), qPrintable(noted.toString()));
    QCOMPARE(m_cfg->reopensOnWake(false, true, true, false), false);
    QCOMPARE(log.lines().count(), 1);
    QCOMPARE(log.lines().at(0),
             QStringLiteral("Wake on the charger: not re-opening the screensaver, a button just passed through it"));
    // the quick undock check's reason comes first when both hold
    QCOMPARE(m_cfg->reopensOnWake(false, true, true, true), false);
    QCOMPARE(log.lines().at(1), QStringLiteral("Wake on the charger: not re-opening the screensaver, the quick undock "
                                               "check is waiting for the core's charger report"));
    QTest::qWait(uc::ui::kWakePassedKeyBeforeMs + 150);
    QCOMPARE(m_cfg->reopensOnWake(false, true, true, false), true);
}

// main.qml's wake handler calls ScreensaverConfig.reopensOnWake(...) from JavaScript, so the method has to be
// invokable, with its four values in the order main.qml hands them (tools/check_undock_wiring.py pins that text).
// Without Q_INVOKABLE the call throws a TypeError at every wake that reaches it, and the rest of that handler does
// not run. The test above would not notice: it calls the method from C++, and the QML tests use a mock.
void testScreensaverConfig::reopen_canBeCalledFromQml() {
    QQmlEngine::setObjectOwnership(m_cfg, QQmlEngine::CppOwnership);
    QJSEngine engine;
    engine.globalObject().setProperty(QStringLiteral("ScreensaverConfig"), engine.newQObject(m_cfg));
    // fromIdle, charging, onCharger, undockPending: the one wake that opens, then each value changed in turn
    const QList<QPair<QString, bool>> calls = {{QStringLiteral("false, true, true, false"), true},
                                               {QStringLiteral("true, true, true, false"), false},
                                               {QStringLiteral("false, false, true, false"), false},
                                               {QStringLiteral("false, true, false, false"), false},
                                               {QStringLiteral("false, true, true, true"), false}};
    for (const auto& call : calls) {
        const QString  script = QStringLiteral("ScreensaverConfig.reopensOnWake(%1)").arg(call.first);
        const QJSValue answer = engine.evaluate(script);
        QVERIFY2(!answer.isError(), qPrintable(script + QStringLiteral(": ") + answer.toString()));
        QVERIFY2(answer.isBool(), qPrintable(script));
        QVERIFY2(answer.toBool() == call.second, qPrintable(script));
    }
}

// v1.6.6: "Close on wake" closes for a wake only after kWakeCloseWaitMs, through wakeCloseRequested()
void testScreensaverConfig::wake_closesAfterTheWait() {
    m_cfg->setCloseOnWake(2);
    QTest::qWait(350);  // no touch of an earlier test inside the window
    QSignalSpy     spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
    ScreensaverLog log;
    QElapsedTimer  clock;
    clock.start();
    m_cfg->screensaverWoke(false, true);
    QCOMPARE(spy.count(), 0);  // not at the wake itself
    // the wait is kWakeCloseWaitMs: not shorter (a touch must have time to arrive), and not much longer (a touch
    // long after the wake must not keep the screensaver)
    QVERIFY(spy.wait(600));
    QVERIFY2(clock.elapsed() >= 140, qPrintable(QString::number(clock.elapsed())));
    QTest::qWait(300);
    QCOMPARE(spy.count(), 1);  // once
    QCOMPARE(log.lines(), QStringList{QStringLiteral(
                              "Close on wake (Always): a wake off the charger closes the screensaver")});
}

// a touch on the screensaver shortly before the wake caused it: nothing closes, with Always and with Undocked
void testScreensaverConfig::wake_byATouchJustBeforeKeeps() {
    for (int choice : {2, 1}) {
        m_cfg->setCloseOnWake(choice);
        QSignalSpy     spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
        ScreensaverLog log;
        m_cfg->noteScreensaverTouch();
        m_cfg->screensaverWoke(false, true);
        QTest::qWait(500);
        QCOMPARE(spy.count(), 0);
        QCOMPARE(log.lines().size(), 1);
        QVERIFY2(log.lines().first().endsWith(QStringLiteral("a wake by a touch on the screensaver keeps it")),
                 qPrintable(log.lines().first()));
    }
}

// the core's report came first and the touch a moment later: the pending close is dropped
void testScreensaverConfig::wake_aTouchDuringTheWaitKeeps() {
    m_cfg->setCloseOnWake(2);
    QTest::qWait(350);
    QSignalSpy     spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
    ScreensaverLog log;
    m_cfg->screensaverWoke(false, true);
    QTest::qWait(5);
    m_cfg->noteScreensaverTouch();
    QTest::qWait(500);
    QCOMPARE(spy.count(), 0);
    QCOMPARE(log.lines().size(), 2);
    QCOMPARE(log.lines().last(),
             QStringLiteral("Close on wake: a touch on the screensaver followed the wake, it stays"));
}

// a touch longer ago than kWakeTouchBeforeMs did not cause the wake: it closes
void testScreensaverConfig::wake_anOldTouchDoesNotCount() {
    m_cfg->setCloseOnWake(2);
    m_cfg->noteScreensaverTouch();
    QTest::qWait(450);
    QSignalSpy spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
    m_cfg->screensaverWoke(false, true);
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 2000);
}

// Never closes at no wake and logs nothing; Undocked keeps at a wake on the charger and closes off it
void testScreensaverConfig::wake_neverAndUndockedOnTheCharger() {
    QTest::qWait(350);
    QSignalSpy spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
    {
        m_cfg->setCloseOnWake(0);
        ScreensaverLog log;
        m_cfg->screensaverWoke(false, true);
        QTest::qWait(400);
        QCOMPARE(spy.count(), 0);
        QVERIFY(log.lines().isEmpty());
    }
    m_cfg->setCloseOnWake(1);
    m_cfg->screensaverWoke(true, true);
    QTest::qWait(400);
    QCOMPARE(spy.count(), 0);
    m_cfg->screensaverWoke(false, false);  // still loading, off the charger: the load is stopped
    QCOMPARE(spy.count(), 1);              // at once: a screensaver that is loading has no touch area to wait for
    QTest::qWait(400);
    QCOMPARE(spy.count(), 1);
}

// v1.7.0, Lifted: no wake closes it, on the charger or off it (a pick-up of the idle screensaver), not even a loading
// one; the charger loss does, as with Undocked. Stored in the three keys; the setter clamps to 0..3.
void testScreensaverConfig::wake_liftedKeepsAtEveryWakeAndClosesWhenTheChargerGoes() {
    QTest::qWait(350);
    QSignalSpy spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
    {
        ScreensaverLog log;
        m_cfg->setCloseOnWake(3);
        QCOMPARE(m_cfg->closeOnWake(), 3);
        QCOMPARE(log.lines(), QStringList{QStringLiteral("Close on wake set to Lifted")});
    }
    QCoreApplication::processEvents();
    {
        QSettings onDisk(m_dir.filePath(QStringLiteral("config.ini")), QSettings::IniFormat);
        QCOMPARE(onDisk.value(QStringLiteral("charging/motionToClose")).toBool(), true);
        QCOMPARE(onDisk.value(QStringLiteral("charging/closeOnWakeUndockedOnly")).toBool(), true);
        QCOMPARE(onDisk.value(QStringLiteral("charging/closeOnWakeLiftedOnly")).toBool(), true);
    }
    {
        ScreensaverLog log;
        m_cfg->screensaverWoke(false, true);
        m_cfg->screensaverWoke(true, true);
        m_cfg->screensaverWoke(false, false);
        QTest::qWait(400);
        QCOMPARE(spy.count(), 0);
        QCOMPARE(log.lines(),
                 QStringList({QStringLiteral("Close on wake (Lifted): a wake off the charger keeps the screensaver"),
                              QStringLiteral("Close on wake (Lifted): a wake on the charger keeps the screensaver"),
                              QStringLiteral("Close on wake (Lifted): a wake off the charger keeps the screensaver "
                                             "(still loading)")}));
    }
    {
        ScreensaverLog log;
        QVERIFY(m_cfg->closesOnChargerLoss(true));
        QVERIFY(m_cfg->closesOnChargerLoss(false));
        QCOMPARE(log.lines(),
                 QStringList({QStringLiteral("Close on wake (Lifted): charger gone, closes the screensaver"),
                              QStringLiteral("Close on wake (Lifted): charger gone, closes the screensaver "
                                             "(still loading)")}));
    }
    m_cfg->setCloseOnWake(1);
    m_cfg->setCloseOnWake(7);  // from Undocked: a setter that ignored the value would leave 1
    QCOMPARE(m_cfg->closeOnWake(), 3);
    m_cfg->setCloseOnWake(1);
    QCOMPARE(m_cfg->closeOnWake(), 1);
    QCoreApplication::processEvents();
    QSettings onDisk(m_dir.filePath(QStringLiteral("config.ini")), QSettings::IniFormat);
    QCOMPARE(onDisk.value(QStringLiteral("charging/closeOnWakeLiftedOnly")).toBool(), false);
}

// a second wake during the wait decides anew: here it keeps (Undocked, now on the charger), so nothing closes
void testScreensaverConfig::wake_aSecondWakeDecidesAnew() {
    m_cfg->setCloseOnWake(1);
    QTest::qWait(350);
    QSignalSpy spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
    m_cfg->screensaverWoke(false, true);
    m_cfg->screensaverWoke(true, true);
    QTest::qWait(400);
    QCOMPARE(spy.count(), 0);
}

// main.qml drops a waiting close when the screensaver's Loader goes inactive
void testScreensaverConfig::wake_aWaitingCloseCanBeDropped() {
    m_cfg->setCloseOnWake(2);
    QTest::qWait(350);
    QSignalSpy spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
    QJSEngine  engine;
    QQmlEngine::setObjectOwnership(m_cfg, QQmlEngine::CppOwnership);
    engine.globalObject().setProperty(QStringLiteral("ScreensaverConfig"), engine.newQObject(m_cfg));
    m_cfg->screensaverWoke(false, true);
    const QJSValue answer = engine.evaluate(QStringLiteral("ScreensaverConfig.cancelWakeClose()"));
    QVERIFY2(!answer.isError(), qPrintable(answer.toString()));
    QTest::qWait(400);
    QCOMPARE(spy.count(), 0);
}

// the remote is put on its charger and the report comes during the wait: decided again at once with the report
void testScreensaverConfig::wake_chargerReportDuringTheWait() {
    QTest::qWait(350);
    QSignalSpy spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
    QVERIFY(!m_battery->getPowerSupply());
    {
        m_cfg->setCloseOnWake(1);  // Undocked: on the charger it keeps
        ScreensaverLog log;
        m_cfg->screensaverWoke(false, true);
        m_battery->setPowerSupply(true);
        QCOMPARE(spy.count(), 0);
        QTest::qWait(400);
        QCOMPARE(spy.count(), 0);
        QCOMPARE(log.lines().last(), QStringLiteral("Close on wake (Undocked): the charger report changed right "
                                                    "after the wake, on the charger keeps the screensaver"));
    }
    m_battery->setPowerSupply(false);
    m_cfg->setCloseOnWake(2);  // Always: it closes, and at the report, not after it
    m_cfg->screensaverWoke(false, true);
    QCOMPARE(spy.count(), 0);
    m_battery->setPowerSupply(true);
    QCOMPARE(spy.count(), 1);
    QTest::qWait(400);
    QCOMPARE(spy.count(), 1);
    m_battery->setPowerSupply(false);
    // no wake is waiting: a charger report alone asks for nothing
    m_battery->setPowerSupply(true);
    m_battery->setPowerSupply(false);
    QCOMPARE(spy.count(), 1);
}

// main.qml and ChargingScreen.qml call both from QML
void testScreensaverConfig::wake_canBeCalledFromQml() {
    m_cfg->setCloseOnWake(2);
    QTest::qWait(350);
    QQmlEngine::setObjectOwnership(m_cfg, QQmlEngine::CppOwnership);
    QJSEngine engine;
    engine.globalObject().setProperty(QStringLiteral("ScreensaverConfig"), engine.newQObject(m_cfg));
    QSignalSpy spy(m_cfg, &uc::ScreensaverConfig::wakeCloseRequested);
    QJSValue   answer = engine.evaluate(QStringLiteral("ScreensaverConfig.screensaverWoke(false, true)"));
    QVERIFY2(!answer.isError(), qPrintable(answer.toString()));
    answer = engine.evaluate(QStringLiteral("ScreensaverConfig.noteScreensaverTouch()"));
    QVERIFY2(!answer.isError(), qPrintable(answer.toString()));
    QTest::qWait(400);
    QCOMPARE(spy.count(), 0);  // the touch dropped the close
}

// v1.7.0, "Buttons pass through": the four switches through the object (the rule's own cases are in
// test_screensaver_input_policy.cpp). Off, as a config.ini without them leaves them, every key keeps v1.6.6's action.
void testScreensaverConfig::passThrough_offByDefault() {
    QCOMPARE(m_cfg->buttonsPassThrough(), false);
    QCOMPARE(m_cfg->passThroughPower(), false);
    QCOMPARE(m_cfg->passThroughBack(), false);
    QCOMPARE(m_cfg->passThroughHome(), false);
    m_cfg->settheme(QStringLiteral("starfield"));
    for (const char* key : {"PLAY", "VOLUME_UP", "DPAD_UP", "POWER", "BACK", "HOME"}) {
        QCOMPARE(m_cfg->keyAction(QLatin1String(key)), QStringLiteral("close"));
    }
    m_cfg->settheme(QStringLiteral("matrix"));
}

// the main switch makes the closing keys pass, but POWER, BACK and HOME each only with its own switch; Matrix with
// DPAD interactive keeps its steering keys and OK
void testScreensaverConfig::passThrough_eachSwitchFlipsOnlyItsKey() {
    m_cfg->settheme(QStringLiteral("starfield"));
    m_cfg->setbuttonsPassThrough(true);
    QCOMPARE(m_cfg->keyAction(QStringLiteral("PLAY")), QStringLiteral("pass"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_UP")), QStringLiteral("pass"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("POWER")), QStringLiteral("close"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("BACK")), QStringLiteral("close"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("HOME")), QStringLiteral("close"));

    struct Switch {
        void (uc::ScreensaverConfig::*set)(bool);
        const char* key;
    };
    const Switch switches[] = {{&uc::ScreensaverConfig::setpassThroughPower, "POWER"},
                               {&uc::ScreensaverConfig::setpassThroughBack, "BACK"},
                               {&uc::ScreensaverConfig::setpassThroughHome, "HOME"}};
    for (const Switch& on : switches) {
        (m_cfg->*on.set)(true);
        for (const Switch& other : switches) {
            const QString expected = (other.key == on.key) ? QStringLiteral("pass") : QStringLiteral("close");
            QVERIFY2(m_cfg->keyAction(QLatin1String(other.key)) == expected,
                     qPrintable(QStringLiteral("%1 on: %2").arg(QLatin1String(on.key), QLatin1String(other.key))));
        }
        (m_cfg->*on.set)(false);
    }

    // the three switches do nothing while the main switch is off
    m_cfg->setpassThroughPower(true);
    m_cfg->setbuttonsPassThrough(false);
    QCOMPARE(m_cfg->keyAction(QStringLiteral("POWER")), QStringLiteral("close"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("PLAY")), QStringLiteral("close"));
    m_cfg->setbuttonsPassThrough(true);

    m_cfg->settheme(QStringLiteral("matrix"));
    m_cfg->setdpadEnabled(true);
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_UP")), QStringLiteral("steer"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("VOLUME_UP")), QStringLiteral("steer"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_MIDDLE")), QStringLiteral("ok"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("PLAY")), QStringLiteral("pass"));
    QCOMPARE(m_cfg->keyAction(QStringLiteral("POWER")), QStringLiteral("pass"));
    m_cfg->setdpadEnabled(false);
    QCOMPARE(m_cfg->keyAction(QStringLiteral("DPAD_UP")), QStringLiteral("pass"));

    m_cfg->setpassThroughPower(false);
    m_cfg->setbuttonsPassThrough(false);
}

// "Reset to defaults" turns the four off and tells QML so (the settings rows follow the signals)
void testScreensaverConfig::passThrough_resetToDefaultsTurnsThemOff() {
    m_cfg->setbuttonsPassThrough(true);
    m_cfg->setpassThroughPower(true);
    m_cfg->setpassThroughBack(true);
    m_cfg->setpassThroughHome(true);
    QSignalSpy main(m_cfg, SIGNAL(buttonsPassThroughChanged()));
    QSignalSpy power(m_cfg, SIGNAL(passThroughPowerChanged()));
    QSignalSpy back(m_cfg, SIGNAL(passThroughBackChanged()));
    QSignalSpy home(m_cfg, SIGNAL(passThroughHomeChanged()));
    m_cfg->resetDefaults();
    QCOMPARE(m_cfg->buttonsPassThrough(), false);
    QCOMPARE(m_cfg->passThroughPower(), false);
    QCOMPARE(m_cfg->passThroughBack(), false);
    QCOMPARE(m_cfg->passThroughHome(), false);
    QVERIFY(main.count() >= 1);
    QVERIFY(power.count() >= 1);
    QVERIFY(back.count() >= 1);
    QVERIFY(home.count() >= 1);
}

// v1.6.6: without stored values Rotation speed is 30 and Trail bend 13, the rates the rain really ran at with the
// old defaults (50 and 50). "Reset to defaults" leaves the revision mark, so the one-time correction stays done.
void testScreensaverConfig::rotationDefaults_afterResetToDefaults() {
    m_cfg->setautoRotateSpeed(75);
    m_cfg->setautoRotateBend(80);
    m_cfg->resetDefaults();
    QCOMPARE(m_cfg->autoRotateSpeed(), 30);
    QCOMPARE(m_cfg->autoRotateBend(), 13);
    // the correction of Touchbar speed takes "not stored" for on: the defaults here must be the same
    QCOMPARE(m_cfg->dpadEnabled(), true);
    QCOMPARE(m_cfg->dpadTouchbarSpeed(), true);
    QCoreApplication::processEvents();
    QSettings onDisk(m_dir.filePath(QStringLiteral("config.ini")), QSettings::IniFormat);
    QCOMPARE(onDisk.value(QStringLiteral("screensaverMeta/settingsRevision")).toInt(), 2);
    QVERIFY(!onDisk.contains(QStringLiteral("charging/matrixAutoRotateSpeed")));
    QCOMPARE(onDisk.value(QStringLiteral("ui/errorBannerSec")).toInt(), 7);
}

QTEST_GUILESS_MAIN(testScreensaverConfig)

#include "test_screensaver_config.moc"
