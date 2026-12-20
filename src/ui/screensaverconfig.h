// Copyright (c) 2026 madalone. Screensaver config — owns QSettings storage for all screensaver
// properties. Single declaration per property via SCRN_* macros. No dependency on upstream Config.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QObject>
#include <QQmlEngine>
#include <QSettings>
#include <QTimer>
#include <QVariantMap>

#include "screensaverconfig_macros.h"

namespace uc {

// ---------------------------------------------------------------------------
// ScreensaverConfig — singleton owning all screensaver QSettings storage.
//
// Responsibilities:
//   1. Read/write all charging/* QSettings keys (own QSettings instance)
//   2. Apply value transforms (speed/50, density/100, fadeRate formula, trailLength)
//   3. Handle showBattery conditional (dockedOnly + Battery::powerSupply)
//
// QML usage:  import ScreensaverConfig 1.0
//             MatrixRain { speed: ScreensaverConfig.speed }
//             // Settings pages write: ScreensaverConfig.matrixSpeed = slider.value
// ---------------------------------------------------------------------------
class ScreensaverConfig : public QObject {
    Q_OBJECT

    // === Theme + overlays (shared across all themes) ===
    SCRN_STRING(theme,             "charging/theme",                  "matrix")
    SCRN_BOOL(showClock,           "charging/showClock",              false)
    SCRN_BOOL(clockDockedOnly,     "charging/clockDockedOnly",        false)
    SCRN_INT(clockSize,            "charging/clockSize",              48)
    SCRN_STRING(clockFont,         "charging/clockFont",              "primary")
    SCRN_STRING(clockColor,        "charging/clockColor",             "#ffffff")
    SCRN_BOOL(clockClock24h,       "charging/clockClock24h",          true)
    SCRN_INT(clockDateSize,        "charging/clockDateSize",          20)
    SCRN_BOOL(clockShowDate,       "charging/clockShowDate",          false)
    SCRN_STRING(clockDateColor,    "charging/clockDateColor",         "#d0d0d0")
    SCRN_STRING(clockPosition,     "charging/clockPosition",          "top")
    SCRN_BOOL(showBatteryEnabled,  "charging/showBattery",            true)
    SCRN_BOOL(batteryDockedOnly,   "charging/batteryDockedOnly",      true)
    SCRN_INT(batteryTextSize,      "charging/batteryTextSize",        24)

    // === Core appearance — raw ints for settings page sliders ===
    // These five properties back transformed getters (color, speed, density,
    // fadeRate, trailLength) declared below. Hand-written setters dual-emit
    // both the raw and the transformed NOTIFY signal so QML property
    // bindings on the transformed properties update correctly. See the
    // `Transformed read-only properties` block below for the paired signals.
    //
    // IMPORTANT — DO NOT convert these back to SCRN_* macros. They are
    // hand-written as the fix for a Qt 5.15 MOC signal-to-signal chain bug
    // from commit 47b6d59: when macro-expanded `Q_SIGNALS` blocks are mixed
    // with a separate `signals:` block later in the class, MOC silently
    // fails to route indirect signal emissions through the QML binding
    // engine. Effect pre-fix: dragging the speed/density/trail/fade/color
    // sliders had zero effect on the live rain because `speedChanged()`
    // etc. never reached QML bindings. The dual-emit from hand-written
    // setters (both raw NOTIFY and transformed NOTIFY in the setter body)
    // bypasses the MOC quirk. See also SCREENSAVER-IMPLEMENTATION.md 2026-
    // 04-14 session entry for full context. Any future refactor that
    // touches these properties MUST preserve the dual-emit pattern.

    Q_PROPERTY(QString matrixColor READ matrixColor WRITE setMatrixColor NOTIFY matrixColorChanged)
public:
    QString matrixColor() const { return m_settings->value("charging/matrixColor", "#00ff41").toString(); }
    void setMatrixColor(const QString &value);
signals:
    void matrixColorChanged();
public:

    Q_PROPERTY(int matrixSpeed READ matrixSpeed WRITE setMatrixSpeed NOTIFY matrixSpeedChanged)
public:
    int matrixSpeed() const { return m_settings->value("charging/matrixSpeed", 50).toInt(); }
    void setMatrixSpeed(int value);
signals:
    void matrixSpeedChanged();
public:

    Q_PROPERTY(int matrixDensity READ matrixDensity WRITE setMatrixDensity NOTIFY matrixDensityChanged)
public:
    int matrixDensity() const { return m_settings->value("charging/matrixDensity", 70).toInt(); }
    void setMatrixDensity(int value);
signals:
    void matrixDensityChanged();
public:

    Q_PROPERTY(int matrixFade READ matrixFade WRITE setMatrixFade NOTIFY matrixFadeChanged)
public:
    int matrixFade() const { return m_settings->value("charging/matrixFade", 60).toInt(); }
    void setMatrixFade(int value);
signals:
    void matrixFadeChanged();
public:

    Q_PROPERTY(int matrixTrail READ matrixTrail WRITE setMatrixTrail NOTIFY matrixTrailChanged)
public:
    int matrixTrail() const { return m_settings->value("charging/matrixTrail", 50).toInt(); }
    void setMatrixTrail(int value);
signals:
    void matrixTrailChanged();
public:
    SCRN_STRING(colorMode,         "charging/matrixColorMode",        "green")
    SCRN_INT(fontSize,             "charging/matrixFontSize",         16)
    SCRN_STRING(charset,           "charging/matrixCharset",          "ascii")

    // === Visual effects ===
    SCRN_BOOL(glow,                "charging/matrixGlow",             true)
    SCRN_INT(glowFade,             "charging/matrixGlowFade",         50)
    SCRN_BOOL(depthGlow,           "charging/matrixDepthGlow",        false)
    SCRN_INT(depthGlowMin,         "charging/matrixDepthGlowMin",     40)
    SCRN_BOOL(invertTrail,         "charging/matrixInvertTrail",      false)

    // === Glitch ===
    SCRN_BOOL(glitch,              "charging/matrixGlitch",           true)
    SCRN_INT(glitchRate,           "charging/matrixGlitchRate",       30)
    SCRN_BOOL(glitchFlash,         "charging/matrixGlitchFlash",      true)
    SCRN_BOOL(glitchStutter,       "charging/matrixGlitchStutter",    true)
    SCRN_BOOL(glitchReverse,       "charging/matrixGlitchReverse",    true)
    SCRN_BOOL(glitchDirection,     "charging/matrixGlitchDirection",  true)
    SCRN_INT(glitchDirRate,        "charging/matrixGlitchDirRate",    30)
    SCRN_INT(glitchDirMask,        "charging/matrixGlitchDirMask",    255)
    SCRN_INT(glitchDirFade,        "charging/matrixGlitchDirFade",    20)
    SCRN_INT(glitchDirSpeed,       "charging/matrixGlitchDirSpeed",   50)
    SCRN_INT(glitchDirLength,      "charging/matrixGlitchDirLength",  5)
    SCRN_BOOL(glitchRandomColor,   "charging/matrixGlitchRandomColor", false)
    SCRN_BOOL(glitchChaos,         "charging/matrixGlitchChaos",      false)
    SCRN_INT(glitchChaosFrequency, "charging/matrixGlitchChaosFrequency", 50)
    SCRN_BOOL(glitchChaosSurge,    "charging/matrixGlitchChaosSurge", true)
    SCRN_BOOL(glitchChaosScramble, "charging/matrixGlitchChaosScramble", true)
    SCRN_BOOL(glitchChaosFreeze,   "charging/matrixGlitchChaosFreeze", true)
    SCRN_BOOL(glitchChaosScatter,  "charging/matrixGlitchChaosScatter", true)
    SCRN_BOOL(glitchChaosSquareBurst, "charging/matrixGlitchChaosSquareBurst", true)
    SCRN_INT(glitchChaosSquareBurstSize, "charging/matrixGlitchChaosSquareBurstSize", 5)
    SCRN_BOOL(glitchChaosRipple,   "charging/matrixGlitchChaosRipple", true)
    SCRN_BOOL(glitchChaosWipe,     "charging/matrixGlitchChaosWipe",  false)
    // Wipe speed in % of the default pace (one cell every 2 ticks); clamped to 50-600 by GlitchEngine
    SCRN_INT(glitchChaosWipeSpeed, "charging/matrixGlitchChaosWipeSpeed", 100)
    SCRN_INT(glitchChaosIntensity, "charging/matrixGlitchChaosIntensity", 50)
    SCRN_INT(glitchChaosScatterRate, "charging/matrixGlitchChaosScatterRate", 50)
    SCRN_INT(glitchChaosScatterLength, "charging/matrixGlitchChaosScatterLength", 8)

    // === Direction / gravity ===
    SCRN_STRING(direction,         "charging/matrixDirection",        "down")
    SCRN_BOOL(gravityMode,         "charging/matrixGravity",         false)
    // madalone (v1.6.6): 30 and 13 (50 and 50 up to v1.6.5, when a value of 50 was never applied: the rotation
    // ran at the rate 30 stands for and, without Rain layers, the trails bent at about the rate 13 stands for; Rain
    // layers did bend at 50). Stored values are corrected once (screensaverSettingsMigration.h).
    SCRN_INT(autoRotateSpeed,      "charging/matrixAutoRotateSpeed",  30)
    SCRN_INT(autoRotateBend,       "charging/matrixAutoRotateBend",   13)

    // === Messages ===
    SCRN_STRING(messages,          "charging/matrixMessages",         "")
    SCRN_BOOL(messagesEnabled,     "charging/matrixMessagesEnabled",  true)
    SCRN_INT(messageInterval,      "charging/matrixMessageInterval",  10)
    SCRN_BOOL(messageRandom,       "charging/matrixMessageRandom",    true)
    SCRN_STRING(messageDirection,  "charging/matrixMessageDirection", "horizontal-lr")
    SCRN_BOOL(messageFlash,        "charging/matrixMessageFlash",     true)
    SCRN_BOOL(messagePulse,        "charging/matrixMessagePulse",     true)

    // === Subliminal ===
    SCRN_BOOL(subliminal,          "charging/matrixSubliminal",       false)
    SCRN_INT(subliminalInterval,   "charging/matrixSubliminalInterval", 5)
    SCRN_INT(subliminalDuration,   "charging/matrixSubliminalDuration", 8)
    SCRN_BOOL(subliminalStream,    "charging/matrixSubliminalStream", true)
    SCRN_BOOL(subliminalOverlay,   "charging/matrixSubliminalOverlay", true)
    SCRN_BOOL(subliminalFlash,     "charging/matrixSubliminalFlash",  false)

    // === Tap interaction ===
    SCRN_BOOL(tapEnabled,          "charging/matrixTapEnabled",       true)
    SCRN_BOOL(tapBurst,            "charging/matrixTapBurst",         true)
    SCRN_INT(tapBurstCount,        "charging/matrixTapBurstCount",    25)
    SCRN_INT(tapBurstLength,       "charging/matrixTapBurstLength",   6)
    SCRN_BOOL(tapFlash,            "charging/matrixTapFlash",         true)
    SCRN_BOOL(tapScramble,         "charging/matrixTapScramble",      true)
    SCRN_BOOL(tapSpawn,            "charging/matrixTapSpawn",         true)
    SCRN_INT(tapSpawnCount,        "charging/matrixTapSpawnCount",    6)
    SCRN_INT(tapSpawnLength,       "charging/matrixTapSpawnLength",   10)
    SCRN_BOOL(tapMessage,          "charging/matrixTapMessage",       true)
    SCRN_BOOL(tapSquareBurst,      "charging/matrixTapSquareBurst",   true)
    SCRN_INT(tapSquareBurstSize,   "charging/matrixTapSquareBurstSize", 5)
    SCRN_BOOL(tapRipple,           "charging/matrixTapRipple",        true)
    SCRN_BOOL(tapWipe,             "charging/matrixTapWipe",          false)
    SCRN_INT(tapWipeSpeed,         "charging/matrixTapWipeSpeed",     100)   // %, as glitchChaosWipeSpeed
    SCRN_BOOL(tapRandomize,        "charging/matrixTapRandomize",     false)
    SCRN_INT(tapRandomizeChance,   "charging/matrixTapRandomizeChance", 50)

    // === General behavior ===
    SCRN_BOOL(tapToClose,          "charging/tapToClose",             true)

    // madalone (v1.6.4): "Close on wake", 0 Never / 1 Undocked / 2 Always / 3 Lifted (v1.7.0) (uc::ui::CloseOnWake in
    // screensaverClosePolicy.h, which also describes the three keys it is stored in; up to v1.6.3 a bool
    // `motionToClose` over the first of them). Hand-written because it is one property over three keys; the setter
    // emits closeOnWakeChanged itself, like the five hand-written blocks above.
    Q_PROPERTY(int closeOnWake READ closeOnWake WRITE setCloseOnWake NOTIFY closeOnWakeChanged)
public:
    int closeOnWake() const;
    void setCloseOnWake(int choice);
signals:
    void closeOnWakeChanged();
public:

    // madalone (v1.6.5): "Undock delay": the quick undock check (src/hardware/undockCheck.h) closes the screensaver
    // once "off the charger" readings in a row, one every 250 ms, span the whole delay (delay / 250 ms + 1 of them):
    // 500-2000 ms in steps of 250, default 500, in charging/undockCloseMs.
    // Hand-written because the value goes through ui::undockCloseMs() (screensaverClosePolicy.h); the setter writes,
    // logs and emits only on a change.
    Q_PROPERTY(int undockCloseMs READ undockCloseMs WRITE setUndockCloseMs NOTIFY undockCloseMsChanged)
public:
    int undockCloseMs() const;
    void setUndockCloseMs(int ms);
signals:
    void undockCloseMsChanged();
public:
    // madalone (v1.7.0): "Buttons pass through" and its keys "Power", "Back" and "Home": a key that closes the
    // screensaver also does its job on the screen behind it (ui::keyAction() with ui::KeyPassThrough,
    // screensaverInputPolicy.h). All off by default: the screensaver then takes every key, as up to v1.6.6.
    SCRN_BOOL(buttonsPassThrough,  "charging/buttonsPassThrough",     false)
    SCRN_BOOL(passThroughPower,    "charging/passThroughPower",       false)
    SCRN_BOOL(passThroughBack,     "charging/passThroughBack",        false)
    SCRN_BOOL(passThroughHome,     "charging/passThroughHome",        false)
    SCRN_BOOL(idleEnabled,         "charging/idleEnabled",            false)
    SCRN_INT(idleTimeout,          "charging/idleTimeout",            45)
    // madalone (v1.4.15): "Run after dismissal while docked": the screensaver reopens this many seconds after it
    // closes on the charger (main.qml dockedRearmTimer). UI slider 5-120 s, default 60.
    SCRN_INT(reopenWhileDockedSec, "charging/reopenWhileDockedSec",   60)
    SCRN_BOOL(dpadEnabled,         "charging/matrixDpadEnabled",      true)
    SCRN_BOOL(dpadPersist,         "charging/matrixDpadPersist",      true)
    // "Touchbar speed". No longer tied to DPAD interactive (madalone v1.7.1); the key keeps its name for older versions
    SCRN_BOOL(dpadTouchbarSpeed,   "charging/matrixDpadTouchbarSpeed", true)
    SCRN_BOOL(tapDirection,        "charging/matrixTapDirection",     false)
    SCRN_BOOL(tapSwipeSpeed,       "charging/matrixTapSwipeSpeed",    true)
    SCRN_STRING(lastDirection,     "charging/matrixLastDirection",    "")

    // === Color layers (per-vertex depth tinting) ===
    SCRN_BOOL(depthEnabled,        "charging/matrixDepthEnabled",     false)
    SCRN_INT(depthIntensity,       "charging/matrixDepthIntensity",   50)
    SCRN_BOOL(depthOverlay,        "charging/matrixDepthOverlay",     false)

    // === Rain layers (multi-grid depth) ===
    SCRN_BOOL(layersEnabled,       "charging/matrixLayersEnabled",    false)

    // === Minimal theme ===
    SCRN_INT(minimalClockSize,     "charging/minimalClockSize",       96)
    SCRN_INT(minimalDateSize,      "charging/minimalDateSize",        28)
    SCRN_STRING(minimalFont,       "charging/minimalFont",            "primary")
    SCRN_BOOL(minimalClock24h,     "charging/minimalClock24h",        true)
    SCRN_STRING(minimalTimeColor,  "charging/minimalTimeColor",       "#d0d0d0")
    SCRN_STRING(minimalDateColor,  "charging/minimalDateColor",       "#666666")

    // === Starfield theme ===
    SCRN_INT(starfieldSpeed,       "charging/starfieldSpeed",         50)
    SCRN_INT(starfieldDensity,     "charging/starfieldDensity",       50)
    SCRN_STRING(starfieldColor,    "charging/starfieldColor",         "#ffffff")
    SCRN_INT(starfieldStarSize,    "charging/starfieldStarSize",      50)
    SCRN_INT(starfieldTrailLength, "charging/starfieldTrailLength",   50)
    // madalone (v1.6.4): "Touchbar", what a slide along the touch slider changes while the Starfield screensaver shows
    // (ChargingScreen.qml): "speed" (starfieldSpeed), "density" (starfieldDensity: the default, and the behaviour up to
    // v1.6.3) or "off", stored in charging/starfieldTouchbar. Hand-written so it only ever reads as one of those three
    // (uc::ui::starfieldTouchbarChoice in screensaverTouchbar.h: any other stored value reads as "density"); the
    // setter emits starfieldTouchbarChanged itself, like closeOnWake.
    Q_PROPERTY(QString starfieldTouchbar READ starfieldTouchbar WRITE setStarfieldTouchbar
                   NOTIFY starfieldTouchbarChanged)
public:
    QString starfieldTouchbar() const;
    void setStarfieldTouchbar(const QString &value);
signals:
    void starfieldTouchbarChanged();
public:

    // === Analog theme ===
    // Which hands animate during the native screen-off shutdown sequence.
    // Values: "all" (sec+min+hour spin+fall together) | "main" (min+hour
    // animate; second hand fades opacity to 0 during the sweep phase).
    SCRN_STRING(analogShutoffHands, "charging/analogShutoffHands",    "all")

    // === Screen-off animation system (shared across all themes) ===
    // Master on/off + "fire when undocked" gate + shared-overlay style selector.
    // Style values: "fade", "flash", "vignette", "wipe", "sleepwave", "genie", "pixelate", "dissolve",
    // "theme-native". "theme-native" defers to theme.startScreenOff()/cancelScreenOff()/finalizeScreenOff()
    // when the theme declares providesNativeScreenOff: true; on a theme without its own effect it draws
    // nothing and the core switches the display off at its own time.
    // The timing (when the dim phase began, the switch-off at the end) lives in ScreenOffSync
    // (src/hardware/screenOffSync.h). The old charging/measuredDimPhaseMs key is no longer read (2026-11-03).
    // screenOffEffectLengthMs: how long the shared-overlay styles play (settings slider 300-4500 ms). A theme's
    // own effect (TV Static, Analog) keeps its own length. ChargingScreen shortens it at run time so the
    // animation still ends before the switch-off (ScreenOffSync::fitLeadMs).
    SCRN_BOOL  (screenOffEffectEnabled,  "charging/screenOffEffectEnabled",  true)
    SCRN_BOOL  (screenOffEffectUndocked, "charging/screenOffEffectUndocked", false)
    SCRN_STRING(screenOffEffectStyle,    "charging/screenOffEffectStyle",    "theme-native")
    SCRN_INT   (screenOffEffectLengthMs, "charging/screenOffEffectLengthMs", 800)

    // === TV Static theme ===
    SCRN_INT(tvStaticIntensity,         "charging/tvStaticIntensity",         70)
    SCRN_INT(tvStaticSnowSize,          "charging/tvStaticSnowSize",          2)   // 1..8 px per cell
    SCRN_INT(tvStaticScanlineStrength,  "charging/tvStaticScanlineStrength",  35)
    SCRN_INT(tvStaticScanlineSpeed,     "charging/tvStaticScanlineSpeed",     0)
    SCRN_INT(tvStaticChromaAmount,      "charging/tvStaticChromaAmount",      25)
    SCRN_BOOL(tvStaticTrackingEnable,   "charging/tvStaticTrackingEnable",    true)
    SCRN_INT(tvStaticTrackingSpeed,     "charging/tvStaticTrackingSpeed",     40)
    // --- Channel-flash effect ---
    SCRN_BOOL(tvStaticFlashOnTap,       "charging/tvStaticFlashOnTap",        true) // tap/touch fires flash
    SCRN_BOOL(tvStaticChannelFlashAuto, "charging/tvStaticChannelFlashAuto",  true) // periodic auto bursts
    SCRN_INT(tvStaticFlashInterval,     "charging/tvStaticFlashInterval",     20)   // seconds, ±50% jitter
    SCRN_INT(tvStaticFlashDuration,     "charging/tvStaticFlashDuration",     400)  // ms
    SCRN_INT(tvStaticFlashBrightness,   "charging/tvStaticFlashBrightness",   100)  // 0..100
    SCRN_STRING(tvStaticTint,           "charging/tvStaticTint",              "#ffffff")

    // === Debug / profiling ===
    // Matrix atlas phase-timing overlay toggle. When on, MatrixTheme renders a
    // compact green text strip at the top of the screensaver showing the last
    // buildCombinedAtlas + first-paint timings. Off by default. Enabled from
    // Settings -> Screensaver -> General Behavior when investigating perf.
    SCRN_BOOL(debugAtlasOverlay,        "charging/debugAtlasOverlay",         false)

    // === Transformed read-only properties (custom getters) ===
    Q_PROPERTY(QColor color READ color NOTIFY colorChanged FINAL)
    Q_PROPERTY(qreal speed READ speed NOTIFY speedChanged FINAL)
    Q_PROPERTY(qreal density READ density NOTIFY densityChanged FINAL)
    Q_PROPERTY(qreal fadeRate READ fadeRate NOTIFY fadeRateChanged FINAL)
    Q_PROPERTY(int trailLength READ trailLength NOTIFY trailLengthChanged FINAL)
    Q_PROPERTY(bool showBattery READ showBattery NOTIFY showBatteryChanged FINAL)

public:
    explicit ScreensaverConfig(QObject *parent = nullptr);

    /// @brief QML singleton factory -- registered via qmlRegisterSingletonType.
    static QObject *qmlInstance(QQmlEngine *engine, QJSEngine *scriptEngine);
    /// @brief C++ singleton accessor. Returns null before construction.
    static ScreensaverConfig *instance() { return s_instance; }

    /// @name Transformed getters
    /// These apply value transforms to raw QSettings integers before exposing to QML.
    /// @{
    QColor color() const;
    qreal  speed() const;
    qreal  density() const;
    qreal  fadeRate() const;
    int    trailLength() const;
    bool   showBattery() const;
    /// @}

    /// @brief Reset all charging/* QSettings keys to their unwritten state.
    /// Defaults will be restored on the next read because every getter passes
    /// the literal default to `m_settings->value(key, default)`. Used by QML
    /// tests for clean-slate setup; also exposed as a future user-facing
    /// "Reset to defaults" affordance. Emits all NOTIFY signals via
    /// engine->retranslate-equivalent (`emit Changed()` for every property)
    /// so QML bindings re-read after the wipe.
    Q_INVOKABLE void resetDefaults();

    /// @name "Close on wake" for main.qml
    /// main.qml asks these instead of deciding itself (upstream ADR 0012); the rules are in screensaverClosePolicy.h.
    /// screensaverWoke() and closesOnChargerLoss() log the decision at info (uc.ui.screensaver) unless the choice is
    /// Never; reopensOnWake() logs it whenever the wake would open the screensaver by upstream's rule.
    /// @{
    /// A wake to Normal while the screensaver is open or still loading. onCharger: Battery.powerSupply; loaded: the
    /// screensaver has finished loading. madalone (v1.6.6): it returns nothing. A wake that closes the screensaver
    /// emits wakeCloseRequested() kWakeCloseWaitMs later, unless a touch on the screensaver caused the wake
    /// (noteScreensaverTouch() shortly before it, or during the wait): such a wake closes nothing.
    Q_INVOKABLE void screensaverWoke(bool onCharger, bool loaded);
    /// madalone (v1.6.6): a touch on the screensaver itself, told by ChargingScreen.qml's touch area at each press
    Q_INVOKABLE void noteScreensaverTouch();
    /// madalone (v1.6.6): drops a close that waits; main.qml calls it when the screensaver's Loader goes inactive, so
    /// that the close cannot hit a screensaver that starts loading meanwhile
    Q_INVOKABLE void cancelWakeClose();
    /// true if the core's report that the charger is gone (a lift, or on a Qi pad also charging that stopped)
    /// closes the open or still-loading screensaver
    Q_INVOKABLE bool closesOnChargerLoss(bool loaded) const;
    /// madalone (v1.6.5): true if a wake to Normal opens the screensaver while none is open or loading: a wake from
    /// sleep while charging on the charger (upstream's rule), but not while the quick undock check waits for the core
    /// to confirm a lift. fromIdle: the wake came from the dimmed display; charging: Battery.isCharging; onCharger:
    /// Battery.powerSupply; undockPending: UndockCheck.undockPending. madalone (v1.7.0): nor within
    /// kWakePassedKeyBeforeMs of a key that passed through the screensaver (notePassedKey()).
    Q_INVOKABLE bool reopensOnWake(bool fromIdle, bool charging, bool onCharger, bool undockPending) const;
    /// madalone (v1.7.0): a key passed through the screensaver and closes it ("Buttons pass through",
    /// ChargingScreen.qml): a wake right after it doesn't open it again (reopensOnWake(), screensaverClosePolicy.h)
    Q_INVOKABLE void notePassedKey();
    /// @}

    /// @name What a tap and the remote's keys do, for ChargingScreen.qml (madalone v1.6.5)
    /// ChargingScreen.qml asks these instead of comparing theme names itself (upstream ADR 0012); the rules are in
    /// screensaverInputPolicy.h.
    /// @{
    /// true for every theme name that loads Matrix: ChargingScreen's Loader loads Matrix for a name it doesn't know
    Q_PROPERTY(bool matrixLoaded READ matrixLoaded NOTIFY themeChanged)
    bool matrixLoaded() const;
    /// A lone screen tap (no second tap within the double-tap window): "effects" (Matrix's tap effects), "flash"
    /// (TV Static's channel flash, while its "Flash on tap" is on) or "nothing"
    Q_INVOKABLE QString loneTapAction() const;
    /// What a key does: "steer", "ok", "close" or "pass" ("Buttons pass through", v1.7.0). Only Matrix steers, while
    /// "DPAD interactive" is on.
    Q_INVOKABLE QString keyAction(const QString &key) const;
    /// The direction a steering key turns the Matrix rain to ("" for the other keys)
    Q_INVOKABLE QString keyDirection(const QString &key) const;
    /// The direction the screensaver opens with ("" for none): Matrix only, with "Remember direction" on, DPAD
    /// interactive or Touch directions on, and Auto-rotate off (v1.6.6: Auto-rotate wins at the opening)
    Q_INVOKABLE QString directionToRestore() const;
    /// @}

    /// madalone (v1.6.4): the touch slider's steps for Matrix speed and for Starfield's speed or star density
    /// (starfieldTouchbar), asked by ChargingScreen.qml at each slider update (the rule is in screensaverTouchbar.h).
    /// travel: the previous slider position minus the new one, in raw units; remainder: what the last call left over
    /// (0 at a touch-down).
    /// Returns {"steps": whole steps, positive = faster/denser; "remainder": raw units carried to the next call}.
    Q_INVOKABLE QVariantMap touchbarSteps(int remainder, int travel) const;

signals:
    void colorChanged();
    void speedChanged();
    void densityChanged();
    void fadeRateChanged();
    void trailLengthChanged();
    void showBatteryChanged();
    /// madalone (v1.6.6): "Close on wake" closes the screensaver for a wake (screensaverWoke()); main.qml closes it
    void wakeCloseRequested();

private:
    static ScreensaverConfig *s_instance;
    QSettings *m_settings;
    // madalone (v1.6.6): the wake's close waits for a late touch on the screensaver (screensaverClosePolicy.h)
    void onChargerChangedDuringWait(bool onCharger);
    QTimer        m_wakeCloseTimer;
    QElapsedTimer m_sinceScreensaverTouch;  // invalid until the first touch
    QElapsedTimer m_sincePassedKey;  // madalone (v1.7.0): invalid until the first key passed through the screensaver
};

// Clean up macros — not needed outside this header
#undef SCRN_BOOL
#undef SCRN_INT
#undef SCRN_STRING

}  // namespace uc
