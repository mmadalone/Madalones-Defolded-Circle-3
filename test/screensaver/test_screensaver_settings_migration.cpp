// Copyright (c) 2026 madalone. The one-time correction of stored screensaver settings
// (src/ui/screensaverSettingsMigration.h, v1.6.6: Matrix "Rotation speed" and "Trail bend"; v1.7.1: "Touchbar speed").
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include "ui/screensaverSettingsMigration.h"

using uc::ui::kScreensaverSettingsRevision;
using uc::ui::migrateScreensaverSettings;
using uc::ui::screensaverSettingsRevisionKey;

namespace {

const QString kSpeed = QStringLiteral("charging/matrixAutoRotateSpeed");
const QString kBend = QStringLiteral("charging/matrixAutoRotateBend");
const QString kLayers = QStringLiteral("charging/matrixLayersEnabled");
const QString kDpad = QStringLiteral("charging/matrixDpadEnabled");
const QString kTouchbar = QStringLiteral("charging/matrixDpadTouchbarSpeed");

// "not stored" for a setting in the tables below
const int kAbsent = -1;

// What v1.6.6 uses for a setting that is not stored (SCRN_INT defaults in src/ui/screensaverconfig.h;
// test_screensaver_config.cpp checks the class against the same numbers)
const int kDefaultSpeed = 30;
const int kDefaultBend = 13;

// The rates the sliders stand for (MatrixRainItem::applyAutoRotateSpeed, gravityLerpRateForBend)
double rotationRate(int speedPercent) {
    return 0.01 + (speedPercent - 10) * 0.001;
}
double bendRate(int bendPercent) {
    return 0.02 + (bendPercent - 5) * 0.00768;
}

// What the rain did up to v1.6.5 for a stored value (kAbsent: not stored). The item skipped a value equal to its own
// starting value, 50, which was also the default: the rotation then kept GravityDirection's 0.03, and the rain without
// Rain layers kept RainSimulation's 0.08. Rain layers took the value from the item every tick, 50 included.
double oldRotationRate(int stored) {
    return (stored == kAbsent || stored == 50) ? 0.03 : rotationRate(stored);
}
double oldBendRate(int stored, bool layers) {
    if (layers) {
        return bendRate(stored == kAbsent ? 50 : stored);
    }
    return (stored == kAbsent || stored == 50) ? 0.08 : bendRate(stored);
}

}  // namespace

class testScreensaverSettingsMigration : public QObject {
    Q_OBJECT

 private slots:
    void init();

    void freshInstall_onlyTheRevisionIsWritten();
    void rotationSpeed_data();
    void rotationSpeed();
    void trailBend_data();
    void trailBend();
    void everyStoredCombination_looksAsBefore();
    void touchbarSpeed_data();
    void touchbarSpeed();
    void touchbarSpeed_runsOnce();
    void touchbarSpeed_afterResetToDefaults();
    void otherSettings_areLeftAlone();
    void secondRun_changesNothing();
    void valuesPickedAfterwards_stay();
    void resetToDefaults_doesNotBringItBack();
    void newerRevision_isLeftAlone();
    void reportsEachCorrectedValue();

 private:
    QString    newIni();
    QByteArray bytes(const QString& ini) const;
    static int stored(const QSettings& s, const QString& key) {
        return s.contains(key) ? s.value(key).toInt() : kAbsent;
    }
    static void store(QSettings* s, const QString& key, int value) {
        if (value != kAbsent) {
            s->setValue(key, value);
        }
    }

    QTemporaryDir m_dir;
    int           m_files = 0;
};

void testScreensaverSettingsMigration::init() {
    QVERIFY(m_dir.isValid());
}

QString testScreensaverSettingsMigration::newIni() {
    return m_dir.filePath(QStringLiteral("config%1.ini").arg(++m_files));
}

QByteArray testScreensaverSettingsMigration::bytes(const QString& ini) const {
    QFile f(ini);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<unreadable>");
}

void testScreensaverSettingsMigration::freshInstall_onlyTheRevisionIsWritten() {
    QSettings s(newIni(), QSettings::IniFormat);
    QCOMPARE(migrateScreensaverSettings(s), QStringList());
    QCOMPARE(s.allKeys(), QStringList{screensaverSettingsRevisionKey()});
    QCOMPARE(s.value(screensaverSettingsRevisionKey()).toInt(), kScreensaverSettingsRevision);
    QCOMPARE(kScreensaverSettingsRevision, 2);
}

void testScreensaverSettingsMigration::rotationSpeed_data() {
    QTest::addColumn<int>("before");
    QTest::addColumn<int>("after");
    QTest::newRow("50, never applied: the rate of 30") << 50 << 30;
    QTest::newRow("not stored: follows the new default") << kAbsent << kAbsent;
    QTest::newRow("30 stays") << 30 << 30;
    QTest::newRow("45 was applied and stays") << 45 << 45;
    QTest::newRow("55 was applied and stays") << 55 << 55;
    QTest::newRow("10 stays") << 10 << 10;
    QTest::newRow("100 stays") << 100 << 100;
}

void testScreensaverSettingsMigration::rotationSpeed() {
    QFETCH(int, before);
    QFETCH(int, after);
    // Rain layers on or off makes no difference to the rotation
    for (int layers = 0; layers < 2; ++layers) {
        QSettings s(newIni(), QSettings::IniFormat);
        store(&s, kSpeed, before);
        s.setValue(kLayers, layers == 1);
        migrateScreensaverSettings(s);
        QVERIFY2(stored(s, kSpeed) == after,
                 qPrintable(QStringLiteral("Rain layers %1: %2").arg(layers).arg(stored(s, kSpeed))));
    }
}

void testScreensaverSettingsMigration::trailBend_data() {
    QTest::addColumn<int>("before");
    QTest::addColumn<int>("layers");  // kAbsent: the switch was never touched (off)
    QTest::addColumn<int>("after");
    QTest::newRow("layers off: 50, never applied, the rate of 13") << 50 << 0 << 13;
    QTest::newRow("layers never touched: 50 becomes 13") << 50 << kAbsent << 13;
    QTest::newRow("layers off, not stored: follows the new default") << kAbsent << 0 << kAbsent;
    QTest::newRow("layers never touched, not stored") << kAbsent << kAbsent << kAbsent;
    QTest::newRow("layers off: 13 stays") << 13 << 0 << 13;
    QTest::newRow("layers off: 45 was applied and stays") << 45 << 0 << 45;
    QTest::newRow("layers off: 100 stays") << 100 << 0 << 100;
    QTest::newRow("layers on: 50 was shown and stays") << 50 << 1 << 50;
    QTest::newRow("layers on, not stored: 50 was shown, now stored") << kAbsent << 1 << 50;
    QTest::newRow("layers on: 13 stays") << 13 << 1 << 13;
    QTest::newRow("layers on: 80 stays") << 80 << 1 << 80;
}

void testScreensaverSettingsMigration::trailBend() {
    QFETCH(int, before);
    QFETCH(int, layers);
    QFETCH(int, after);
    QSettings s(newIni(), QSettings::IniFormat);
    store(&s, kBend, before);
    if (layers != kAbsent) {
        s.setValue(kLayers, layers == 1);
    }
    migrateScreensaverSettings(s);
    QCOMPARE(stored(s, kBend), after);
    // the Rain layers switch itself is never changed
    QCOMPARE(s.contains(kLayers), layers != kAbsent);
    if (layers != kAbsent) {
        QCOMPARE(s.value(kLayers).toBool(), layers == 1);
    }
}

// The reason the correction exists: with v1.6.6 applying every value, the rotation and the bend a user sees are the
// ones v1.6.5 showed him, whatever he had stored. The rotation rate is the same; the bend of the rain without Rain
// layers moves from 0.08 to what 13 % stands for, 0.0814, where it was never applied, and is the same otherwise.
void testScreensaverSettingsMigration::everyStoredCombination_looksAsBefore() {
    const QList<int> speeds = {kAbsent, 10, 25, 30, 45, 50, 55, 100};
    const QList<int> bends = {kAbsent, 5, 10, 13, 45, 50, 55, 100};
    QStringList      wrong;
    int              checked = 0;
    for (int speed : speeds) {
        for (int bend : bends) {
            for (int layers = kAbsent; layers < 2; ++layers) {
                QSettings s(newIni(), QSettings::IniFormat);
                store(&s, kSpeed, speed);
                store(&s, kBend, bend);
                if (layers != kAbsent) {
                    s.setValue(kLayers, layers == 1);
                }
                migrateScreensaverSettings(s);
                const bool   layersOn = layers == 1;
                const int    newSpeed = s.value(kSpeed, kDefaultSpeed).toInt();
                const int    newBend = s.value(kBend, kDefaultBend).toInt();
                const double rotationOff = qAbs(rotationRate(newSpeed) - oldRotationRate(speed));
                const double bendOff = qAbs(bendRate(newBend) - oldBendRate(bend, layersOn));
                ++checked;
                if (rotationOff > 1e-9 || bendOff > 0.0015) {
                    wrong << QStringLiteral("speed %1 bend %2 layers %3: speed %4 (off by %5), bend %6 (off by %7)")
                                 .arg(speed).arg(bend).arg(layers).arg(newSpeed).arg(rotationOff).arg(newBend)
                                 .arg(bendOff);
                }
            }
        }
    }
    QCOMPARE(checked, 8 * 8 * 3);
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(QStringLiteral(" | "))));
}

// Revision 2 (v1.7.1): up to v1.7.0 the touch slider changed the Matrix speed only with DPAD interactive on as well.
// Every stored combination of the two switches, from a file of v1.6.5 or older (revision 0) and of v1.6.6 to v1.7.0 (1):
// the slider does what it did with these two switches in v1.6.5 to v1.7.0 (v1.6.4 and older also stopped it while Touch
// directions was on). kAbsent: not stored, the default, which is on for both.
void testScreensaverSettingsMigration::touchbarSpeed_data() {
    QTest::addColumn<int>("revision");
    QTest::addColumn<int>("dpad");
    QTest::addColumn<int>("touchbar");
    const auto name = [](int v) { return v == kAbsent ? "not stored" : (v == 1 ? "on" : "off"); };
    for (int revision : {0, 1}) {
        for (int dpad : {kAbsent, 0, 1}) {
            for (int touchbar : {kAbsent, 0, 1}) {
                QTest::addRow("revision %d, DPAD interactive %s, Touchbar speed %s", revision, name(dpad),
                              name(touchbar))
                    << revision << dpad << touchbar;
            }
        }
    }
}

void testScreensaverSettingsMigration::touchbarSpeed() {
    QFETCH(int, revision);
    QFETCH(int, dpad);
    QFETCH(int, touchbar);
    QSettings s(newIni(), QSettings::IniFormat);
    if (revision > 0) {
        s.setValue(screensaverSettingsRevisionKey(), revision);
    }
    if (dpad != kAbsent) {
        s.setValue(kDpad, dpad == 1);
    }
    if (touchbar != kAbsent) {
        s.setValue(kTouchbar, touchbar == 1);
    }
    const bool dpadOn = dpad != 0;
    const bool workedBefore = dpadOn && touchbar != 0;  // ChargingScreen.qml up to v1.7.0
    const bool corrected = !dpadOn && touchbar != 0;

    const QStringList lines = migrateScreensaverSettings(s);

    QCOMPARE(s.value(kTouchbar, true).toBool(), workedBefore);  // ChargingScreen.qml since v1.7.1 asks only this
    QCOMPARE(s.value(kDpad, true).toBool(), dpadOn);
    QCOMPARE(s.contains(kTouchbar), touchbar != kAbsent || corrected);
    QCOMPARE(s.contains(kDpad), dpad != kAbsent);
    QCOMPARE(lines.size(), corrected ? 1 : 0);
    if (corrected) {
        QVERIFY2(lines.at(0).startsWith(QStringLiteral("Touchbar speed stored as off")), qPrintable(lines.at(0)));
    }
    QCOMPARE(s.value(screensaverSettingsRevisionKey()).toInt(), 2);
}

// the user switches Touchbar speed on after the update, with DPAD interactive still off: it stays on
void testScreensaverSettingsMigration::touchbarSpeed_runsOnce() {
    const QString ini = newIni();
    {
        QSettings s(ini, QSettings::IniFormat);
        s.setValue(screensaverSettingsRevisionKey(), 1);
        s.setValue(kDpad, false);
        QCOMPARE(migrateScreensaverSettings(s).size(), 1);
        QCOMPARE(s.value(kTouchbar).toBool(), false);
        s.setValue(kTouchbar, true);
    }
    QSettings s(ini, QSettings::IniFormat);
    QCOMPARE(migrateScreensaverSettings(s), QStringList());
    QCOMPARE(s.value(kTouchbar).toBool(), true);
}

// "Reset to defaults", then DPAD interactive off: Touchbar speed keeps its default, on
void testScreensaverSettingsMigration::touchbarSpeed_afterResetToDefaults() {
    const QString ini = newIni();
    {
        QSettings s(ini, QSettings::IniFormat);
        s.setValue(kDpad, false);
        migrateScreensaverSettings(s);
        s.remove(QStringLiteral("charging"));
        s.setValue(kDpad, false);
    }
    QSettings s(ini, QSettings::IniFormat);
    QCOMPARE(migrateScreensaverSettings(s), QStringList());
    QVERIFY2(!s.contains(kTouchbar), "Touchbar speed was written after Reset to defaults");
}

void testScreensaverSettingsMigration::otherSettings_areLeftAlone() {
    const QString ini = newIni();
    QSettings     s(ini, QSettings::IniFormat);
    s.setValue(kSpeed, 50);
    s.setValue(kBend, 50);
    s.setValue(QStringLiteral("charging/matrixSpeed"), 50);
    s.setValue(QStringLiteral("charging/matrixGlowFade"), 50);
    s.setValue(QStringLiteral("charging/theme"), QStringLiteral("starfield"));
    s.setValue(QStringLiteral("charging/starfieldSpeed"), 50);
    s.setValue(QStringLiteral("ui/errorBannerSec"), 50);
    s.setValue(QStringLiteral("power/phantomWakeSuppressGraceMs"), 50);
    QStringList keysBefore = s.allKeys();
    migrateScreensaverSettings(s);
    QCOMPARE(s.value(kSpeed).toInt(), 30);
    QCOMPARE(s.value(kBend).toInt(), 13);
    QCOMPARE(s.value(QStringLiteral("charging/matrixSpeed")).toInt(), 50);
    QCOMPARE(s.value(QStringLiteral("charging/matrixGlowFade")).toInt(), 50);
    QCOMPARE(s.value(QStringLiteral("charging/theme")).toString(), QStringLiteral("starfield"));
    QCOMPARE(s.value(QStringLiteral("charging/starfieldSpeed")).toInt(), 50);
    QCOMPARE(s.value(QStringLiteral("ui/errorBannerSec")).toInt(), 50);
    QCOMPARE(s.value(QStringLiteral("power/phantomWakeSuppressGraceMs")).toInt(), 50);
    keysBefore << screensaverSettingsRevisionKey();
    keysBefore.sort();
    QStringList keysAfter = s.allKeys();
    keysAfter.sort();
    QCOMPARE(keysAfter, keysBefore);
}

// a later start finds the revision and leaves the file as it is, byte for byte
void testScreensaverSettingsMigration::secondRun_changesNothing() {
    const QString ini = newIni();
    {
        QSettings s(ini, QSettings::IniFormat);
        s.setValue(kSpeed, 50);
        s.setValue(kBend, 50);
        QCOMPARE(migrateScreensaverSettings(s).size(), 2);
    }
    const QByteArray afterFirst = bytes(ini);
    QVERIFY(afterFirst.contains("settingsRevision=2"));
    {
        QSettings s(ini, QSettings::IniFormat);
        QCOMPARE(migrateScreensaverSettings(s), QStringList());
    }
    QCOMPARE(bytes(ini), afterFirst);
}

// 50 is a value like any other once the correction has run: a user who then picks it keeps it
void testScreensaverSettingsMigration::valuesPickedAfterwards_stay() {
    const QString ini = newIni();
    {
        QSettings s(ini, QSettings::IniFormat);
        s.setValue(kSpeed, 50);
        migrateScreensaverSettings(s);
        QCOMPARE(s.value(kSpeed).toInt(), 30);
        s.setValue(kSpeed, 50);
        s.setValue(kBend, 50);
    }
    QSettings s(ini, QSettings::IniFormat);
    QCOMPARE(migrateScreensaverSettings(s), QStringList());
    QCOMPARE(s.value(kSpeed).toInt(), 50);
    QCOMPARE(s.value(kBend).toInt(), 50);
}

// "Reset to defaults" removes the whole "charging" group (ScreensaverConfig::resetDefaults). The revision is stored
// outside it: a correction that ran again would write a Trail bend of 50 for a user who switched Rain layers on
// after the reset, over the default he has just gone back to.
void testScreensaverSettingsMigration::resetToDefaults_doesNotBringItBack() {
    const QString ini = newIni();
    {
        QSettings s(ini, QSettings::IniFormat);
        s.setValue(kSpeed, 50);
        s.setValue(kBend, 50);
        migrateScreensaverSettings(s);
        s.remove(QStringLiteral("charging"));
        QVERIFY(!s.contains(kSpeed));
        QVERIFY2(s.contains(screensaverSettingsRevisionKey()), "the revision must survive Reset to defaults");
        s.setValue(kLayers, true);
    }
    QSettings s(ini, QSettings::IniFormat);
    QCOMPARE(migrateScreensaverSettings(s), QStringList());
    QVERIFY2(!s.contains(kBend), "a Trail bend was written after Reset to defaults");
    QVERIFY(!s.contains(kSpeed));
    QVERIFY2(!screensaverSettingsRevisionKey().startsWith(QStringLiteral("charging/")),
             "the revision key is inside the group Reset to defaults removes");
}

// a file a later version has already brought further is not touched by this one
void testScreensaverSettingsMigration::newerRevision_isLeftAlone() {
    QSettings s(newIni(), QSettings::IniFormat);
    s.setValue(screensaverSettingsRevisionKey(), kScreensaverSettingsRevision + 1);
    s.setValue(kSpeed, 50);
    s.setValue(kBend, 50);
    QCOMPARE(migrateScreensaverSettings(s), QStringList());
    QCOMPARE(s.value(kSpeed).toInt(), 50);
    QCOMPARE(s.value(kBend).toInt(), 50);
    QCOMPARE(s.value(screensaverSettingsRevisionKey()).toInt(), kScreensaverSettingsRevision + 1);
}

// one line per corrected value, for the log: nothing for a value that stayed
void testScreensaverSettingsMigration::reportsEachCorrectedValue() {
    {
        QSettings s(newIni(), QSettings::IniFormat);
        s.setValue(kSpeed, 50);
        s.setValue(kBend, 50);
        const QStringList lines = migrateScreensaverSettings(s);
        QCOMPARE(lines.size(), 2);
        QVERIFY2(lines.at(0).startsWith(QStringLiteral("Rotation speed 50 -> 30")), qPrintable(lines.at(0)));
        QVERIFY2(lines.at(1).startsWith(QStringLiteral("Trail bend 50 -> 13")), qPrintable(lines.at(1)));
    }
    {
        QSettings s(newIni(), QSettings::IniFormat);
        s.setValue(kSpeed, 50);
        s.setValue(kLayers, true);
        const QStringList lines = migrateScreensaverSettings(s);
        QCOMPARE(lines.size(), 2);
        QVERIFY2(lines.at(1).startsWith(QStringLiteral("Trail bend stored as 50")), qPrintable(lines.at(1)));
    }
    {
        QSettings s(newIni(), QSettings::IniFormat);
        s.setValue(kSpeed, 45);
        s.setValue(kBend, 80);
        QCOMPARE(migrateScreensaverSettings(s), QStringList());
    }
}

QTEST_APPLESS_MAIN(testScreensaverSettingsMigration)

#include "test_screensaver_settings_migration.moc"
