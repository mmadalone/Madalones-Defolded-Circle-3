// Copyright (c) 2026 madalone. ScreensaverConfig — owns all screensaver QSettings storage.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "screensaverconfig.h"

#include <QCoreApplication>
#include <QtMath>

#include "../logging.h"
#include "../system/battery.h"
#include "screensaverClosePolicy.h"
#include "screensaverInputPolicy.h"
#include "screensaverSettingsMigration.h"
#include "screensaverTouchbar.h"

namespace uc {

ScreensaverConfig *ScreensaverConfig::s_instance = nullptr;

ScreensaverConfig::ScreensaverConfig(QObject *parent)
    : QObject(parent) {
    Q_ASSERT(s_instance == nullptr);
    s_instance = this;

    // Own QSettings instance — same config.ini file, non-overlapping charging/* keys
    QString configPath = qgetenv("UC_CONFIG_HOME");
    if (configPath.isEmpty())
        configPath = QCoreApplication::applicationDirPath();
    m_settings = new QSettings(configPath + "/config.ini", QSettings::IniFormat, this);

    // madalone (v1.6.6): one-time corrections of stored values, before anything reads them
    // (screensaverSettingsMigration.h: Matrix "Rotation speed" and "Trail bend"; "Touchbar speed", v1.7.1)
    const QStringList corrected = ui::migrateScreensaverSettings(*m_settings);
    for (const QString &line : corrected) {
        qCInfo(lcScreensaver).noquote() << "Stored setting corrected:" << line;
    }

    qmlRegisterSingletonType<ScreensaverConfig>(
        "ScreensaverConfig", 1, 0, "ScreensaverConfig",
        &ScreensaverConfig::qmlInstance);

    // Transformed-property forwarding is handled by dual-emission in each
    // raw setter (see set{MatrixColor,MatrixSpeed,MatrixDensity,MatrixFade,
    // MatrixTrail} below). Signal-to-signal connects for these five were
    // removed: the Qt 5.15 + QML binding engine only follows the NOTIFY
    // signal named in Q_PROPERTY directly — indirect signal chains don't
    // trigger QML re-evaluation, and the chain also failed to reach C++
    // consumers in this codebase due to a MOC edge case with macro-expanded
    // Q_SIGNALS blocks mixed with a separate manual `signals:` block.

    // showBattery depends on showBatteryEnabled + batteryDockedOnly + Battery power state
    connect(this, &ScreensaverConfig::showBatteryEnabledChanged, this, &ScreensaverConfig::showBatteryChanged);
    connect(this, &ScreensaverConfig::batteryDockedOnlyChanged,  this, &ScreensaverConfig::showBatteryChanged);

    // Battery is guaranteed to exist at this point because main.cpp constructs
    // ScreensaverConfig AFTER hwController (which creates Battery synchronously).
    // Pre-C1 (2026-05-02) ScreensaverConfig was constructed before hwController and
    // a QTimer::singleShot(500, ...) retry papered over the gap — that hack is now
    // unnecessary. If anyone moves ScreensaverConfig back ahead of hwController,
    // this Q_ASSERT will fire at startup instead of silently degrading.
    auto *batt = hw::Battery::instance();
    Q_ASSERT(batt && "ScreensaverConfig constructed before Battery — check main.cpp order");
    connect(batt, &hw::Battery::powerSupplyChanged, this, &ScreensaverConfig::showBatteryChanged);
    connect(batt, &hw::Battery::isChargingChanged,  this, &ScreensaverConfig::showBatteryChanged);
    // madalone (v1.6.6): a charger report during the wait of a wake's close (onChargerChangedDuringWait)
    connect(batt, &hw::Battery::powerSupplyChanged, this, &ScreensaverConfig::onChargerChangedDuringWait);

    // madalone (v1.6.6): the close of a wake waits for a late touch on the screensaver (screensaverWoke())
    m_wakeCloseTimer.setSingleShot(true);
    m_wakeCloseTimer.setInterval(ui::kWakeCloseWaitMs);
    connect(&m_wakeCloseTimer, &QTimer::timeout, this, &ScreensaverConfig::wakeCloseRequested);

    // madalone (v1.6.4): the "Close on wake" choice, so that a device log shows it; v1.6.5: the Undock delay too
    qCInfo(lcScreensaver) << "Close on wake:" << ui::closeOnWakeName(static_cast<ui::CloseOnWake>(closeOnWake()));
    qCInfo(lcScreensaver) << "Undock delay:" << undockCloseMs() << "ms";
}

QObject *ScreensaverConfig::qmlInstance(QQmlEngine *engine, QJSEngine *scriptEngine) {
    Q_UNUSED(scriptEngine)
    QObject *obj = s_instance;
    engine->setObjectOwnership(obj, QQmlEngine::CppOwnership);
    return obj;
}

// --- Transformed getters (read from own m_settings) ---

QColor ScreensaverConfig::color() const {
    return QColor(m_settings->value("charging/matrixColor", "#00ff41").toString());
}

qreal ScreensaverConfig::speed() const {
    return qBound(0.2, m_settings->value("charging/matrixSpeed", 50).toInt() / 50.0, 2.0);
}

qreal ScreensaverConfig::density() const {
    return qBound(0.2, m_settings->value("charging/matrixDensity", 70).toInt() / 100.0, 5.0);
}

qreal ScreensaverConfig::fadeRate() const {
    return qBound(0.76, 0.76 + m_settings->value("charging/matrixFade", 60).toInt() * 0.002, 0.96);
}

int ScreensaverConfig::trailLength() const {
    int v = qBound(5, m_settings->value("charging/matrixTrail", 50).toInt(), 100);
    return qMax(5, qRound(5.0 + 175.0 * (v - 10) / 90.0));
}

bool ScreensaverConfig::showBattery() const {
    if (!m_settings->value("charging/showBattery", true).toBool())
        return false;
    if (m_settings->value("charging/batteryDockedOnly", true).toBool()) {
        auto *batt = hw::Battery::instance();
        return batt ? batt->getPowerSupply() : false;
    }
    return true;
}

// --- Raw setters with dual-emit of transformed signals ---
// These replace the SCRN_INT/SCRN_STRING macro-generated setters for the
// five properties that back transformed getters. Each fires BOTH the raw
// NOTIFY signal and the transformed NOTIFY signal, so C++ consumers and
// QML property bindings on either property update correctly.

void ScreensaverConfig::setMatrixColor(const QString &value) {
    if (m_settings->value("charging/matrixColor", "#00ff41").toString() == value) return;
    m_settings->setValue("charging/matrixColor", value);
    emit matrixColorChanged();
    emit colorChanged();
}

void ScreensaverConfig::setMatrixSpeed(int value) {
    if (m_settings->value("charging/matrixSpeed", 50).toInt() == value) return;
    m_settings->setValue("charging/matrixSpeed", value);
    emit matrixSpeedChanged();
    emit speedChanged();
}

void ScreensaverConfig::setMatrixDensity(int value) {
    if (m_settings->value("charging/matrixDensity", 70).toInt() == value) return;
    m_settings->setValue("charging/matrixDensity", value);
    emit matrixDensityChanged();
    emit densityChanged();
}

void ScreensaverConfig::setMatrixFade(int value) {
    if (m_settings->value("charging/matrixFade", 60).toInt() == value) return;
    m_settings->setValue("charging/matrixFade", value);
    emit matrixFadeChanged();
    emit fadeRateChanged();
}

void ScreensaverConfig::setMatrixTrail(int value) {
    if (m_settings->value("charging/matrixTrail", 50).toInt() == value) return;
    m_settings->setValue("charging/matrixTrail", value);
    emit matrixTrailChanged();
    emit trailLengthChanged();
}

// --- "Close on wake" (madalone v1.6.4): one property over three keys (v1.7.0), see screensaverClosePolicy.h ---

int ScreensaverConfig::closeOnWake() const {
    return static_cast<int>(ui::readCloseOnWake(*m_settings));
}

void ScreensaverConfig::setCloseOnWake(int choice) {
    const auto c = static_cast<ui::CloseOnWake>(qBound(0, choice, ui::kCloseOnWakeMax));
    if (static_cast<int>(c) == closeOnWake()) return;
    ui::writeCloseOnWake(*m_settings, c);
    qCInfo(lcScreensaver) << "Close on wake set to" << ui::closeOnWakeName(c);
    emit closeOnWakeChanged();
}

// The log names the charger, not the dock: the UI only knows the charger report, and on a Qi pad the core also
// reports the charger gone when charging stops (screensaverClosePolicy.h).
// madalone (v1.6.6): a wake caused by a touch on the screensaver closes nothing, and the close of any other wake waits
// kWakeCloseWaitMs for a touch that arrives after the core's report (screensaverClosePolicy.h).
void ScreensaverConfig::screensaverWoke(bool onCharger, bool loaded) {
    const auto c = static_cast<ui::CloseOnWake>(closeOnWake());
    m_wakeCloseTimer.stop();  // a second wake during the wait decides anew
    const bool byTouch = m_sinceScreensaverTouch.isValid()
                         && ui::wakeByScreensaverTouch(m_sinceScreensaverTouch.elapsed());
    const bool closes = ui::closesOnWake(c, onCharger, loaded, byTouch);
    if (c != ui::CloseOnWake::Never) {
        if (byTouch && ui::closesOnWake(c, onCharger, loaded, false)) {
            qCInfo(lcScreensaver).nospace() << "Close on wake (" << ui::closeOnWakeName(c)
                                            << "): a wake by a touch on the screensaver keeps it";
        } else {
            qCInfo(lcScreensaver).nospace() << "Close on wake (" << ui::closeOnWakeName(c) << "): a wake "
                                            << (onCharger ? "on the charger " : "off the charger ")
                                            << (closes ? "closes" : "keeps") << " the screensaver"
                                            << (loaded ? "" : " (still loading)");
        }
    }
    if (closes) {
        if (loaded) {
            m_wakeCloseTimer.start();
        } else {
            // still loading: it has no touch area yet, so no touch can follow, and waiting would let it open first
            emit wakeCloseRequested();
        }
    }
}

// The screensaver the pending close was decided for has gone (main.qml: its Loader went inactive)
void ScreensaverConfig::cancelWakeClose() {
    m_wakeCloseTimer.stop();
}

// The charger report changed during the wait (the remote was put on its charger): the wake is decided again with it,
// at once. main.qml's own handler of the same signal has run by then (Qt calls QML handlers first); with a
// screensaver showing it opens nothing, so the order does not matter.
void ScreensaverConfig::onChargerChangedDuringWait(bool onCharger) {
    if (!m_wakeCloseTimer.isActive()) return;
    m_wakeCloseTimer.stop();
    const auto c = static_cast<ui::CloseOnWake>(closeOnWake());
    const bool closes = ui::closesOnWake(c, onCharger, true, false);  // only a loaded one waits
    qCInfo(lcScreensaver).nospace() << "Close on wake (" << ui::closeOnWakeName(c) << "): the charger report changed "
                                    << "right after the wake, " << (onCharger ? "on the charger " : "off the charger ")
                                    << (closes ? "closes" : "keeps") << " the screensaver";
    if (closes) {
        emit wakeCloseRequested();
    }
}

void ScreensaverConfig::noteScreensaverTouch() {
    m_sinceScreensaverTouch.start();
    if (m_wakeCloseTimer.isActive()) {
        m_wakeCloseTimer.stop();
        qCInfo(lcScreensaver) << "Close on wake: a touch on the screensaver followed the wake, it stays";
    }
}

// --- Starfield "Touchbar" (madalone v1.6.4): what the touch slider changes, see screensaverTouchbar.h ---

QString ScreensaverConfig::starfieldTouchbar() const {
    return ui::starfieldTouchbarChoice(m_settings->value(QStringLiteral("charging/starfieldTouchbar")).toString());
}

void ScreensaverConfig::setStarfieldTouchbar(const QString &value) {
    const QString choice = ui::starfieldTouchbarChoice(value);
    if (choice == starfieldTouchbar()) return;
    m_settings->setValue(QStringLiteral("charging/starfieldTouchbar"), choice);
    emit starfieldTouchbarChanged();
}

QVariantMap ScreensaverConfig::touchbarSteps(int remainder, int travel) const {
    return ui::touchbarStepsMap(remainder, travel);
}

bool ScreensaverConfig::closesOnChargerLoss(bool loaded) const {
    const auto c = static_cast<ui::CloseOnWake>(closeOnWake());
    const bool closes = ui::closesOnChargerLoss(c, loaded);
    if (c != ui::CloseOnWake::Never) {
        qCInfo(lcScreensaver).nospace() << "Close on wake (" << ui::closeOnWakeName(c) << "): charger gone, "
                                        << (closes ? "closes" : "keeps") << " the screensaver"
                                        << (loaded ? "" : " (still loading)");
    }
    return closes;
}

// A wake while charging on the charger opens the screensaver (upstream's rule), except while the quick undock check
// waits for the core to confirm a lift. main.qml asks only while no screensaver is open or loading, so the line is
// logged only for a wake that would open one.
bool ScreensaverConfig::reopensOnWake(bool fromIdle, bool charging, bool onCharger, bool undockPending) const {
    const bool afterPassedKey = ui::wakeAfterPassedKey(m_sincePassedKey.isValid() ? m_sincePassedKey.elapsed() : -1);
    const bool reopens = ui::reopensOnWake(fromIdle, charging, onCharger, undockPending) && !afterPassedKey;
    if (ui::reopensOnWake(fromIdle, charging, onCharger, false)) {
        qCInfo(lcScreensaver) << (reopens          ? "Wake on the charger: re-opens the screensaver"
                                  : undockPending  ? "Wake on the charger: not re-opening the screensaver, the quick "
                                                     "undock check is waiting for the core's charger report"
                                                   : "Wake on the charger: not re-opening the screensaver, a button "
                                                     "just passed through it");
    }
    return reopens;
}

// madalone (v1.7.0): see screensaverClosePolicy.h, wakeAfterPassedKey()
void ScreensaverConfig::notePassedKey() {
    m_sincePassedKey.start();
}

// --- "Undock delay" (madalone v1.6.5): the quick undock check, see screensaverClosePolicy.h ---

int ScreensaverConfig::undockCloseMs() const {
    return ui::undockCloseMs(
        m_settings->value(QLatin1String(ui::kUndockCloseMsKey), ui::kUndockCloseMsDefault).toInt());
}

void ScreensaverConfig::setUndockCloseMs(int ms) {
    const int value = ui::undockCloseMs(ms);
    if (value == undockCloseMs()) return;
    m_settings->setValue(QLatin1String(ui::kUndockCloseMsKey), value);
    qCInfo(lcScreensaver) << "Undock delay set to" << value << "ms";
    emit undockCloseMsChanged();
}

// --- What a tap and the remote's keys do (madalone v1.6.5), see screensaverInputPolicy.h ---

bool ScreensaverConfig::matrixLoaded() const {
    return ui::loadsMatrix(theme());
}

// TV Static's own "Flash on tap" (tvStaticFlashOnTap), not Matrix's "Flash" tap effect (tapFlash)
QString ScreensaverConfig::loneTapAction() const {
    return ui::loneTapAction(theme(), tvStaticFlashOnTap());
}

QString ScreensaverConfig::keyAction(const QString &key) const {
    ui::KeyPassThrough pass;
    pass.enabled = buttonsPassThrough();
    pass.power = passThroughPower();
    pass.back = passThroughBack();
    pass.home = passThroughHome();
    return ui::keyAction(theme(), key, dpadEnabled(), pass);
}

QString ScreensaverConfig::keyDirection(const QString &key) const {
    return ui::keyDirection(key);
}

QString ScreensaverConfig::directionToRestore() const {
    return ui::directionToRestore(theme(), dpadPersist(), dpadEnabled(), tapDirection(), gravityMode(),
                                  lastDirection());
}

// --- resetDefaults: wipe all charging/* keys, then re-broadcast NOTIFY signals so
// QML bindings re-read defaults via the SCRN_*-emitted getters and the hand-written
// transformed getters. Added v1.4.28 to match the API the QML test suite already
// relied on (was previously only on MockScreensaverConfig — see audit-v1.4.26-thorough.md
// Finding 12). Also useful as a user-facing "Reset screensaver to defaults" affordance.
void ScreensaverConfig::resetDefaults() {
    // QSettings::remove("groupName") with a path that doesn't end in '/' removes
    // the whole group — all keys whose name starts with "charging/" will be erased.
    m_settings->remove("charging");
    m_settings->sync();

    // Re-broadcast every NOTIFY signal so QML property bindings re-read defaults.
    // Order roughly matches header declaration order; cheap signals so emit-them-all
    // is cleaner than per-property selective emission. Signals named here must
    // match the NOTIFY identifiers in the matching Q_PROPERTY / SCRN_* declarations.
    emit themeChanged();
    emit showClockChanged();
    emit clockDockedOnlyChanged();
    emit clockSizeChanged();
    emit clockFontChanged();
    emit clockColorChanged();
    emit clockClock24hChanged();
    emit clockDateSizeChanged();
    emit clockShowDateChanged();
    emit clockDateColorChanged();
    emit clockPositionChanged();
    emit showBatteryEnabledChanged();
    emit batteryDockedOnlyChanged();
    emit batteryTextSizeChanged();

    emit matrixColorChanged();
    emit matrixSpeedChanged();
    emit matrixDensityChanged();
    emit matrixFadeChanged();
    emit matrixTrailChanged();
    emit colorModeChanged();
    emit fontSizeChanged();
    emit charsetChanged();

    emit glowChanged();
    emit glowFadeChanged();
    emit depthGlowChanged();
    emit depthGlowMinChanged();
    emit invertTrailChanged();

    emit glitchChanged();
    emit glitchRateChanged();
    emit glitchFlashChanged();
    emit glitchStutterChanged();
    emit glitchReverseChanged();
    emit glitchDirectionChanged();
    emit glitchDirRateChanged();
    emit glitchDirMaskChanged();
    emit glitchDirFadeChanged();
    emit glitchDirSpeedChanged();
    emit glitchDirLengthChanged();
    emit glitchRandomColorChanged();
    emit glitchChaosChanged();
    emit glitchChaosFrequencyChanged();
    emit glitchChaosSurgeChanged();
    emit glitchChaosScrambleChanged();
    emit glitchChaosFreezeChanged();
    emit glitchChaosScatterChanged();
    emit glitchChaosSquareBurstChanged();
    emit glitchChaosSquareBurstSizeChanged();
    emit glitchChaosRippleChanged();
    emit glitchChaosWipeChanged();
    emit glitchChaosWipeSpeedChanged();
    emit glitchChaosIntensityChanged();
    emit glitchChaosScatterRateChanged();
    emit glitchChaosScatterLengthChanged();

    emit directionChanged();
    emit gravityModeChanged();
    emit autoRotateSpeedChanged();
    emit autoRotateBendChanged();

    emit messagesChanged();
    emit messagesEnabledChanged();
    emit messageIntervalChanged();
    emit messageRandomChanged();
    emit messageDirectionChanged();
    emit messageFlashChanged();
    emit messagePulseChanged();

    emit subliminalChanged();
    emit subliminalIntervalChanged();
    emit subliminalDurationChanged();
    emit subliminalStreamChanged();
    emit subliminalOverlayChanged();
    emit subliminalFlashChanged();

    emit tapEnabledChanged();
    emit tapBurstChanged();
    emit tapBurstCountChanged();
    emit tapBurstLengthChanged();
    emit tapFlashChanged();
    emit tapScrambleChanged();
    emit tapSpawnChanged();
    emit tapSpawnCountChanged();
    emit tapSpawnLengthChanged();
    emit tapMessageChanged();
    emit tapSquareBurstChanged();
    emit tapSquareBurstSizeChanged();
    emit tapRippleChanged();
    emit tapWipeChanged();
    emit tapWipeSpeedChanged();
    emit tapRandomizeChanged();
    emit tapRandomizeChanceChanged();

    emit tapToCloseChanged();
    emit closeOnWakeChanged();
    emit undockCloseMsChanged();
    emit buttonsPassThroughChanged();
    emit passThroughPowerChanged();
    emit passThroughBackChanged();
    emit passThroughHomeChanged();
    emit idleEnabledChanged();
    emit idleTimeoutChanged();
    emit reopenWhileDockedSecChanged();
    emit dpadEnabledChanged();
    emit dpadPersistChanged();
    emit dpadTouchbarSpeedChanged();
    emit tapDirectionChanged();
    emit tapSwipeSpeedChanged();
    emit lastDirectionChanged();

    emit depthEnabledChanged();
    emit depthIntensityChanged();
    emit depthOverlayChanged();
    emit layersEnabledChanged();

    emit minimalClockSizeChanged();
    emit minimalDateSizeChanged();
    emit minimalFontChanged();
    emit minimalClock24hChanged();
    emit minimalTimeColorChanged();
    emit minimalDateColorChanged();

    emit starfieldSpeedChanged();
    emit starfieldDensityChanged();
    emit starfieldColorChanged();
    emit starfieldStarSizeChanged();
    emit starfieldTrailLengthChanged();
    emit starfieldTouchbarChanged();

    emit analogShutoffHandsChanged();

    emit screenOffEffectEnabledChanged();
    emit screenOffEffectUndockedChanged();
    emit screenOffEffectStyleChanged();
    emit screenOffEffectLengthMsChanged();

    emit tvStaticIntensityChanged();
    emit tvStaticSnowSizeChanged();
    emit tvStaticScanlineStrengthChanged();
    emit tvStaticScanlineSpeedChanged();
    emit tvStaticChromaAmountChanged();
    emit tvStaticTrackingEnableChanged();
    emit tvStaticTrackingSpeedChanged();
    emit tvStaticFlashOnTapChanged();
    emit tvStaticChannelFlashAutoChanged();
    emit tvStaticFlashIntervalChanged();
    emit tvStaticFlashDurationChanged();
    emit tvStaticFlashBrightnessChanged();
    emit tvStaticTintChanged();

    emit debugAtlasOverlayChanged();

    // Transformed properties — these read through to the raw values, so they must
    // also re-broadcast even though the raw setters above already emit during
    // normal mutation. After a group-wide remove() the dual-emit path is bypassed.
    emit colorChanged();
    emit speedChanged();
    emit densityChanged();
    emit fadeRateChanged();
    emit trailLengthChanged();
    emit showBatteryChanged();
}

}  // namespace uc
