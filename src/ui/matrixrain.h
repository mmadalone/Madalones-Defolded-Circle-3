// Copyright (c) 2026 madalone. GPU-accelerated Matrix rain via QSGGeometryNode.
// 2D movement model: per-stream (headCol, headRow, dx, dy) supports all 8 directions.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QElapsedTimer>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSGGeometry>
#include <QTimer>
#include <QVariantMap>

#include "glyphatlas.h"
#include "gravitydirection.h"
#include "matrixrain/inputhandler.h"
#include "matrixrain/layerpipeline.h"
#include "matrixrain/singlelayerrenderer.h"
#include "rainsimulation.h"

namespace uc { class ScreensaverConfig; }

/// @brief GPU-accelerated Matrix rain QQuickItem using QSGGeometryNode.
///
/// Owns a RainSimulation (logic), GlyphAtlas (texture), and GravityDirection (auto-rotate).
/// QML-facing properties are either atlas-affecting (trigger rebuild) or forwarded to the
/// simulation. Rendering happens in updatePaintNode on the render thread; simulation
/// advances on the main thread via QTimer tick.
class MatrixRainItem : public QQuickItem {
    Q_OBJECT

    /// @name Core appearance (atlas-affecting: color, colorMode, fontSize, charset, fadeRate)
    /// @{
    Q_PROPERTY(QColor   color       READ color       WRITE setColor       NOTIFY colorChanged)
    Q_PROPERTY(QString  colorMode   READ colorMode   WRITE setColorMode   NOTIFY colorModeChanged)
    Q_PROPERTY(int      fontSize    READ fontSize    WRITE setFontSize    NOTIFY fontSizeChanged)
    Q_PROPERTY(QString  charset     READ charset     WRITE setCharset     NOTIFY charsetChanged)
    Q_PROPERTY(qreal    fadeRate     READ fadeRate     WRITE setFadeRate     NOTIFY fadeRateChanged)
    /// @}

    /// @name Core appearance (simulation: speed, density, trail, glow, direction, invert)
    /// @{
    Q_PROPERTY(qreal    speed       READ speed       WRITE setSpeed       NOTIFY speedChanged)
    Q_PROPERTY(qreal    density     READ density     WRITE setDensity     NOTIFY densityChanged)
    Q_PROPERTY(int      trailLength READ trailLength WRITE setTrailLength NOTIFY trailLengthChanged)
    Q_PROPERTY(bool     glow        READ glow        WRITE setGlow        NOTIFY glowChanged)
    Q_PROPERTY(int      glowFade    READ glowFade    WRITE setGlowFade    NOTIFY glowFadeChanged)
    Q_PROPERTY(bool     depthGlow   READ depthGlow   WRITE setDepthGlow   NOTIFY depthGlowChanged)
    Q_PROPERTY(int      depthGlowMin READ depthGlowMin WRITE setDepthGlowMin NOTIFY depthGlowMinChanged)
    Q_PROPERTY(QString  direction    READ direction    WRITE setDirection    NOTIFY directionChanged)
    Q_PROPERTY(bool     invertTrail  READ invertTrail  WRITE setInvertTrail  NOTIFY invertTrailChanged)
    /// @}

    /// @name Gravity / auto-rotation
    /// @{
    Q_PROPERTY(bool     gravityMode      READ gravityMode      WRITE setGravityMode      NOTIFY gravityModeChanged)
    Q_PROPERTY(bool     gravityAvailable READ gravityAvailable CONSTANT)
    Q_PROPERTY(int      autoRotateSpeed  READ autoRotateSpeed  WRITE setAutoRotateSpeed  NOTIFY autoRotateSpeedChanged)
    Q_PROPERTY(int      autoRotateBend   READ autoRotateBend   WRITE setAutoRotateBend   NOTIFY autoRotateBendChanged)
    /// @}

    /// @name Glitch micro-effects (per-stream: flash, stutter, reverse, direction trails)
    /// @{
    Q_PROPERTY(bool     glitch      READ glitch      WRITE setGlitch      NOTIFY glitchChanged)
    Q_PROPERTY(int      glitchRate  READ glitchRate  WRITE setGlitchRate  NOTIFY glitchRateChanged)
    Q_PROPERTY(bool     glitchFlash   READ glitchFlash   WRITE setGlitchFlash   NOTIFY glitchFlashChanged)
    Q_PROPERTY(bool     glitchStutter READ glitchStutter WRITE setGlitchStutter NOTIFY glitchStutterChanged)
    Q_PROPERTY(bool     glitchReverse   READ glitchReverse   WRITE setGlitchReverse   NOTIFY glitchReverseChanged)
    Q_PROPERTY(bool     glitchDirection READ glitchDirection WRITE setGlitchDirection NOTIFY glitchDirectionChanged)
    Q_PROPERTY(int      glitchDirRate    READ glitchDirRate    WRITE setGlitchDirRate    NOTIFY glitchDirRateChanged)
    Q_PROPERTY(int      glitchDirMask  READ glitchDirMask  WRITE setGlitchDirMask  NOTIFY glitchDirMaskChanged)
    Q_PROPERTY(int      glitchDirFade  READ glitchDirFade  WRITE setGlitchDirFade  NOTIFY glitchDirFadeChanged)
    Q_PROPERTY(int      glitchDirSpeed READ glitchDirSpeed WRITE setGlitchDirSpeed NOTIFY glitchDirSpeedChanged)
    Q_PROPERTY(int      glitchDirLength   READ glitchDirLength   WRITE setGlitchDirLength   NOTIFY glitchDirLengthChanged)
    Q_PROPERTY(bool     glitchRandomColor READ glitchRandomColor WRITE setGlitchRandomColor NOTIFY glitchRandomColorChanged)
    /// @}

    /// @name Chaos macro-effects (periodic bursts: surge, scramble, freeze, scatter, square burst, ripple, wipe)
    /// @{
    Q_PROPERTY(bool     glitchChaos          READ glitchChaos          WRITE setGlitchChaos          NOTIFY glitchChaosChanged)
    Q_PROPERTY(int      glitchChaosFrequency READ glitchChaosFrequency WRITE setGlitchChaosFrequency NOTIFY glitchChaosFrequencyChanged)
    Q_PROPERTY(int      glitchChaosIntensity    READ glitchChaosIntensity    WRITE setGlitchChaosIntensity    NOTIFY glitchChaosIntensityChanged)
    Q_PROPERTY(bool     glitchChaosSurge     READ glitchChaosSurge     WRITE setGlitchChaosSurge     NOTIFY glitchChaosSurgeChanged)
    Q_PROPERTY(bool     glitchChaosScramble  READ glitchChaosScramble  WRITE setGlitchChaosScramble  NOTIFY glitchChaosScrambleChanged)
    Q_PROPERTY(bool     glitchChaosFreeze    READ glitchChaosFreeze    WRITE setGlitchChaosFreeze    NOTIFY glitchChaosFreezeChanged)
    Q_PROPERTY(bool     glitchChaosSquareBurst     READ glitchChaosSquareBurst     WRITE setGlitchChaosSquareBurst     NOTIFY glitchChaosSquareBurstChanged)
    Q_PROPERTY(int      glitchChaosSquareBurstSize READ glitchChaosSquareBurstSize WRITE setGlitchChaosSquareBurstSize NOTIFY glitchChaosSquareBurstSizeChanged)
    Q_PROPERTY(bool     glitchChaosRipple          READ glitchChaosRipple          WRITE setGlitchChaosRipple          NOTIFY glitchChaosRippleChanged)
    Q_PROPERTY(bool     glitchChaosWipe            READ glitchChaosWipe            WRITE setGlitchChaosWipe            NOTIFY glitchChaosWipeChanged)
    Q_PROPERTY(int      glitchChaosWipeSpeed       READ glitchChaosWipeSpeed       WRITE setGlitchChaosWipeSpeed       NOTIFY glitchChaosWipeSpeedChanged)
    Q_PROPERTY(bool     glitchChaosScatter      READ glitchChaosScatter      WRITE setGlitchChaosScatter      NOTIFY glitchChaosScatterChanged)
    Q_PROPERTY(int      glitchChaosScatterRate   READ glitchChaosScatterRate   WRITE setGlitchChaosScatterRate   NOTIFY glitchChaosScatterRateChanged)
    Q_PROPERTY(int      glitchChaosScatterLength READ glitchChaosScatterLength WRITE setGlitchChaosScatterLength NOTIFY glitchChaosScatterLengthChanged)
    /// @}

    /// @name Tap effects (burst, flash, scramble, spawn, message, square burst, ripple, wipe)
    /// @{
    Q_PROPERTY(int      tapBurstCount              READ tapBurstCount              WRITE setTapBurstCount              NOTIFY tapBurstCountChanged)
    Q_PROPERTY(int      tapBurstLength             READ tapBurstLength             WRITE setTapBurstLength             NOTIFY tapBurstLengthChanged)
    Q_PROPERTY(int      tapSpawnCount              READ tapSpawnCount              WRITE setTapSpawnCount              NOTIFY tapSpawnCountChanged)
    Q_PROPERTY(int      tapSpawnLength             READ tapSpawnLength             WRITE setTapSpawnLength             NOTIFY tapSpawnLengthChanged)
    Q_PROPERTY(int      tapSquareBurstSize         READ tapSquareBurstSize         WRITE setTapSquareBurstSize         NOTIFY tapSquareBurstSizeChanged)
    Q_PROPERTY(int      tapWipeSpeed               READ tapWipeSpeed               WRITE setTapWipeSpeed               NOTIFY tapWipeSpeedChanged)
    /// @}

    /// @name Messages / subliminal
    /// @{
    Q_PROPERTY(bool     messagesEnabled READ messagesEnabled WRITE setMessagesEnabled NOTIFY messagesEnabledChanged)
    Q_PROPERTY(QString  messages        READ messages        WRITE setMessages        NOTIFY messagesChanged)
    Q_PROPERTY(int      messageInterval READ messageInterval WRITE setMessageInterval NOTIFY messageIntervalChanged)
    Q_PROPERTY(bool     messageRandom   READ messageRandom   WRITE setMessageRandom   NOTIFY messageRandomChanged)
    Q_PROPERTY(QString  messageDirection READ messageDirection WRITE setMessageDirection NOTIFY messageDirectionChanged)
    Q_PROPERTY(bool     messageFlash    READ messageFlash    WRITE setMessageFlash    NOTIFY messageFlashChanged)
    Q_PROPERTY(bool     messagePulse    READ messagePulse    WRITE setMessagePulse    NOTIFY messagePulseChanged)
    Q_PROPERTY(bool     subliminal          READ subliminal          WRITE setSubliminal          NOTIFY subliminalChanged)
    Q_PROPERTY(int      subliminalInterval  READ subliminalInterval  WRITE setSubliminalInterval  NOTIFY subliminalIntervalChanged)
    Q_PROPERTY(int      subliminalDuration  READ subliminalDuration  WRITE setSubliminalDuration  NOTIFY subliminalDurationChanged)
    Q_PROPERTY(bool     subliminalStream    READ subliminalStream    WRITE setSubliminalStream    NOTIFY subliminalStreamChanged)
    Q_PROPERTY(bool     subliminalOverlay   READ subliminalOverlay   WRITE setSubliminalOverlay   NOTIFY subliminalOverlayChanged)
    Q_PROPERTY(bool     subliminalFlash     READ subliminalFlash     WRITE setSubliminalFlash     NOTIFY subliminalFlashChanged)
    /// @}

    /// @name Color layers (per-vertex depth tinting)
    /// @{
    Q_PROPERTY(bool depthEnabled   READ depthEnabled   WRITE setDepthEnabled   NOTIFY depthEnabledChanged)
    Q_PROPERTY(int  depthIntensity READ depthIntensity WRITE setDepthIntensity NOTIFY depthIntensityChanged)
    Q_PROPERTY(bool depthOverlay   READ depthOverlay   WRITE setDepthOverlay   NOTIFY depthOverlayChanged)
    /// @}

    /// @name Rain layers (multi-grid depth)
    /// @{
    Q_PROPERTY(bool layersEnabled READ layersEnabled WRITE setLayersEnabled NOTIFY layersEnabledChanged)
    /// @}

    /// @name Runtime state
    /// @{
    Q_PROPERTY(bool     running     READ running     WRITE setRunning     NOTIFY runningChanged)
    Q_PROPERTY(bool     displayOff  READ displayOff  WRITE setDisplayOff  NOTIFY displayOffChanged)
    /// Phase-timing summary of the most recent atlas build + first-paint cycle.
    /// Format: "[atlas] mode=... charset=... size=... cache=hit|miss keyMs=... buildMs=[a,b,c] composeMs=... remapMs=... syncMs=... totalMs=... polishMs=... firstPaintMs=... ctorToPaintMs=..."
    /// Exposed for an on-device debug overlay because lodgy doesn't surface qCInfo lines.
    Q_PROPERTY(QString  lastBuildSummary READ lastBuildSummary NOTIFY lastBuildSummaryChanged)
    /// @}

    /// @name Screen-off fall-off support
    /// Single-flag simulation override used by MatrixTheme.qml's Tier 2
    /// native screen-off hooks. When true, new streams do not spawn;
    /// existing streams continue their motion and drain off the grid
    /// naturally. Combined with a temporary speed boost (set via the
    /// existing `speed` property) this produces the "rain drains off"
    /// shutdown visual. See MatrixTheme.qml for usage.
    /// @{
    Q_PROPERTY(bool     spawnSuppress        READ spawnSuppress        WRITE setSpawnSuppress        NOTIFY spawnSuppressChanged)
    Q_PROPERTY(qreal    drainSpeedMultiplier READ drainSpeedMultiplier WRITE setDrainSpeedMultiplier NOTIFY drainSpeedMultiplierChanged)
    Q_PROPERTY(int      drainMode            READ drainMode            WRITE setDrainMode            NOTIFY drainModeChanged)

 public:
    explicit MatrixRainItem(QQuickItem *parent = nullptr);
    ~MatrixRainItem() override;

    // Atlas-owned properties (stay on MatrixRainItem)
    QColor  color()       const { return m_color; }
    QString colorMode()   const { return m_colorMode; }
    int     fontSize()    const { return m_fontSize; }
    qreal   fadeRate()     const { return m_fadeRate; }

    // Forwarded from simulation
    qreal   speed()       const { return m_sim.speed(); }
    qreal   density()     const { return m_sim.density(); }
    int     trailLength() const { return m_sim.trailLength(); }
    QString charset()     const { return m_sim.charset(); }
    bool    glow()        const { return m_sim.glow(); }
    int     glowFade()    const { return m_glowFade; }
    bool    depthGlow()   const { return m_depthGlow; }
    int     depthGlowMin() const { return m_depthGlowMin; }
    bool    glitch()      const { return m_sim.glitch(); }
    int     glitchRate()  const { return m_sim.glitchRate(); }
    bool    glitchFlash()   const { return m_sim.glitchFlash(); }
    bool    glitchStutter() const { return m_sim.glitchStutter(); }
    bool    glitchReverse()    const { return m_sim.glitchReverse(); }
    bool    glitchDirection()  const { return m_sim.glitchDirection(); }
    int     glitchDirRate()    const { return m_sim.glitchDirRate(); }
    int     glitchDirMask()      const { return m_sim.glitchDirMask(); }
    int     glitchDirFade()      const { return m_sim.glitchDirFade(); }
    int     glitchDirSpeed()     const { return m_sim.glitchDirSpeed(); }
    int     glitchDirLength()   const { return m_sim.glitchDirLength(); }
    bool    glitchRandomColor() const { return m_sim.glitchRandomColor(); }
    bool    glitchChaos()          const { return m_sim.glitchChaos(); }
    int     glitchChaosFrequency() const { return m_sim.glitchChaosFrequency(); }
    bool    glitchChaosSurge()     const { return m_sim.glitchChaosSurge(); }
    bool    glitchChaosScramble()  const { return m_sim.glitchChaosScramble(); }
    bool    glitchChaosFreeze()    const { return m_sim.glitchChaosFreeze(); }
    bool    glitchChaosScatter()      const { return m_sim.glitchChaosScatter(); }
    bool    glitchChaosSquareBurst()     const { return m_sim.glitchChaosSquareBurst(); }
    int     glitchChaosSquareBurstSize() const { return m_sim.glitchChaosSquareBurstSize(); }
    bool    glitchChaosRipple()          const { return m_sim.glitchChaosRipple(); }
    bool    glitchChaosWipe()            const { return m_sim.glitchChaosWipe(); }
    int     glitchChaosWipeSpeed()       const { return m_sim.glitchChaosWipeSpeed(); }
    int     tapBurstCount()              const { return m_sim.tapBurstCount(); }
    int     tapBurstLength()             const { return m_sim.tapBurstLength(); }
    int     tapSpawnCount()              const { return m_sim.tapSpawnCount(); }
    int     tapSpawnLength()             const { return m_sim.tapSpawnLength(); }
    int     tapSquareBurstSize()         const { return m_sim.tapSquareBurstSize(); }
    int     tapWipeSpeed()               const { return m_sim.tapWipeSpeed(); }
    int     glitchChaosIntensity()    const { return m_sim.glitchChaosIntensity(); }
    int     glitchChaosScatterRate()   const { return m_sim.glitchChaosScatterRate(); }
    int     glitchChaosScatterLength() const { return m_sim.glitchChaosScatterLength(); }
    QString direction()     const { return m_sim.direction(); }
    bool    invertTrail()   const { return m_sim.invertTrail(); }
    bool    messagesEnabled()   const { return m_sim.messagesEnabled(); }
    QString messages()        const { return m_sim.messages(); }
    int     messageInterval() const { return m_sim.messageInterval(); }
    bool    messageRandom()   const { return m_sim.messageRandom(); }
    QString messageDirection() const { return m_sim.messageDirection(); }
    bool    messageFlash()     const { return m_sim.messageFlash(); }
    bool    messagePulse()     const { return m_sim.messagePulse(); }
    bool    subliminal()         const { return m_sim.subliminal(); }
    int     subliminalInterval() const { return m_sim.subliminalInterval(); }
    int     subliminalDuration() const { return m_sim.subliminalDuration(); }
    bool    subliminalStream()   const { return m_sim.subliminalStream(); }
    bool    subliminalOverlay()  const { return m_sim.subliminalOverlay(); }
    bool    subliminalFlash()    const { return m_sim.subliminalFlash(); }
    bool    depthEnabled()   const { return m_sim.depthEnabled(); }
    bool    layersEnabled()  const { return m_layerPipeline.enabled(); }
    int     depthIntensity() const { return m_sim.depthIntensity(); }
    bool    depthOverlay()   const { return m_sim.depthOverlay(); }
    bool    gravityMode()      const { return m_sim.gravityMode(); }
    bool    gravityAvailable() const;
    int     autoRotateSpeed()  const { return m_autoRotateSpeed; }
    int     autoRotateBend()   const { return m_autoRotateBend; }

    // Item-owned properties
    bool    running()     const { return m_running; }
    bool    displayOff()  const { return m_displayOff; }
    QString lastBuildSummary() const { return m_lastBuildSummary; }

    // Fall-off support — forwarded to simulation
    bool    spawnSuppress() const { return m_sim.spawnSuppress(); }
    qreal   drainSpeedMultiplier() const { return static_cast<qreal>(m_sim.drainSpeedMultiplier()); }
    int     drainMode() const { return m_sim.drainMode(); }

    // Direction helpers
    bool isDiagonal() const { return m_sim.isDiagonal(); }

    /// @name Atlas-affecting setters
    /// Changing these triggers a full glyph atlas rebuild (deferred to next polish on main thread).
    /// @{
    void setColor(const QColor &c);
    void setColorMode(const QString &m);
    void setFontSize(int s);
    void setCharset(const QString &c);
    void setFadeRate(qreal r);
    /// @}

    /// @brief Dispatch interactive input from DPAD, touch, or enter button.
    ///
    /// Action format:
    ///   - Direction: "up"|"down"|"left"|"right"|"up-left"|"up-right"|"down-left"|"down-right"
    ///     Enables gravity mode transiently, sets target direction via lerp.
    ///   - "restore": Reverts DPAD override (restores auto-rotate or disables gravity).
    ///   - "enter": Triggers chaos burst (if glitch+chaos enabled) or flash-all.
    ///   - "slow:hold"/"slow:release": Reduces/restores tick rate for hold effect.
    ///   - "tap:x,y,burst,flash,scramble,spawn,message[,R{chance}]": Touch interaction.
    // QML-facing input dispatch — inline forwarders to m_inputHandler. The full
    // implementation lives in src/ui/matrixrain/inputhandler.{h,cpp}. The QML
    // contract (signal name, Q_INVOKABLE method names) is preserved verbatim.
    Q_INVOKABLE void interactiveInput(const QString &action) { m_inputHandler.interactiveInput(action); }
    Q_INVOKABLE void enterPressed()    { m_inputHandler.enterPressed(); }
    Q_INVOKABLE void enterReleased()   { m_inputHandler.enterReleased(); }
    Q_INVOKABLE void resetEnterState() { m_inputHandler.resetEnterState(); }

signals:
    /// @brief Emitted by the enter button state machine with action strings for QML dispatch.
    void enterAction(const QString &action);

public:
    /// @brief Bind all properties to ScreensaverConfig singleton (initial sync + live signal connects).
    /// Safe to call when ScreensaverConfig is null -- returns early.
    /// Called once from componentComplete after the QML scene is ready.
    void bindToScreensaverConfig();

    /// @name Complex setters with side effects
    /// These adjust simulation parameters, timer intervals, or gravity state beyond simple forwarding.
    /// @{
    void setSpeed(qreal s);
    void setDensity(qreal density);
    void setDirection(const QString &dir);
    void setGravityMode(bool g);
    void setAutoRotateSpeed(int v);
    void setAutoRotateBend(int v);
    void setRunning(bool r);
    void setDisplayOff(bool off);
    /// @}

    // Trivial simulation-forwarding setters (inline — guard + emit)
    void setTrailLength(int t)  { if (m_sim.setTrailLength(t)) { update(); emit trailLengthChanged(); } }
    void setGlow(bool g)        { if (m_sim.setGlow(g)) { update(); emit glowChanged(); } }
    void setGlowFade(int v)     { v = qBound(0, v, 100); if (m_glowFade != v) { m_glowFade = v; update(); emit glowFadeChanged(); } }
    void setDepthGlow(bool v)   { if (m_depthGlow != v) { m_depthGlow = v; update(); emit depthGlowChanged(); } }
    void setDepthGlowMin(int v) { v = qBound(10, v, 90); if (m_depthGlowMin != v) { m_depthGlowMin = v; update(); emit depthGlowMinChanged(); } }
    void setInvertTrail(bool v) { if (m_sim.setInvertTrail(v)) { update(); emit invertTrailChanged(); } }
    void setGlitch(bool g)      { if (m_sim.setGlitch(g)) emit glitchChanged(); }
    void setGlitchRate(int r)   { if (m_sim.setGlitchRate(r)) emit glitchRateChanged(); }
    void setGlitchFlash(bool v)     { if (m_sim.setGlitchFlash(v)) emit glitchFlashChanged(); }
    void setGlitchStutter(bool v)   { if (m_sim.setGlitchStutter(v)) emit glitchStutterChanged(); }
    void setGlitchReverse(bool v)   { if (m_sim.setGlitchReverse(v)) emit glitchReverseChanged(); }
    void setGlitchDirection(bool v) { if (m_sim.setGlitchDirection(v)) emit glitchDirectionChanged(); }
    void setGlitchDirRate(int r)    { if (m_sim.setGlitchDirRate(r)) emit glitchDirRateChanged(); }
    void setGlitchDirMask(int v)  { if (m_sim.setGlitchDirMask(v)) emit glitchDirMaskChanged(); }
    void setGlitchDirFade(int v)  { if (m_sim.setGlitchDirFade(v)) emit glitchDirFadeChanged(); }
    void setGlitchDirSpeed(int v) { if (m_sim.setGlitchDirSpeed(v)) emit glitchDirSpeedChanged(); }
    void setGlitchDirLength(int v)  { if (m_sim.setGlitchDirLength(v)) emit glitchDirLengthChanged(); }
    void setGlitchRandomColor(bool v) { if (m_sim.setGlitchRandomColor(v)) emit glitchRandomColorChanged(); }
    void setGlitchChaos(bool v)     { if (m_sim.setGlitchChaos(v)) emit glitchChaosChanged(); }
    void setGlitchChaosFrequency(int v) { if (m_sim.setGlitchChaosFrequency(v)) emit glitchChaosFrequencyChanged(); }
    void setGlitchChaosSurge(bool v)    { if (m_sim.setGlitchChaosSurge(v)) emit glitchChaosSurgeChanged(); }
    void setGlitchChaosScramble(bool v) { if (m_sim.setGlitchChaosScramble(v)) emit glitchChaosScrambleChanged(); }
    void setGlitchChaosFreeze(bool v)   { if (m_sim.setGlitchChaosFreeze(v)) emit glitchChaosFreezeChanged(); }
    void setGlitchChaosScatter(bool v)     { if (m_sim.setGlitchChaosScatter(v)) emit glitchChaosScatterChanged(); }
    void setGlitchChaosSquareBurst(bool v)     { if (m_sim.setGlitchChaosSquareBurst(v)) emit glitchChaosSquareBurstChanged(); }
    void setGlitchChaosSquareBurstSize(int v) { if (m_sim.setGlitchChaosSquareBurstSize(v)) emit glitchChaosSquareBurstSizeChanged(); }
    void setGlitchChaosRipple(bool v)          { if (m_sim.setGlitchChaosRipple(v)) emit glitchChaosRippleChanged(); }
    void setGlitchChaosWipe(bool v)            { if (m_sim.setGlitchChaosWipe(v)) emit glitchChaosWipeChanged(); }
    void setGlitchChaosWipeSpeed(int v)        { if (m_sim.setGlitchChaosWipeSpeed(v)) emit glitchChaosWipeSpeedChanged(); }
    void setTapBurstCount(int v)              { if (m_sim.setTapBurstCount(v)) emit tapBurstCountChanged(); }
    void setTapBurstLength(int v)             { if (m_sim.setTapBurstLength(v)) emit tapBurstLengthChanged(); }
    void setTapSpawnCount(int v)              { if (m_sim.setTapSpawnCount(v)) emit tapSpawnCountChanged(); }
    void setTapSpawnLength(int v)             { if (m_sim.setTapSpawnLength(v)) emit tapSpawnLengthChanged(); }
    void setTapSquareBurstSize(int v)         { if (m_sim.setTapSquareBurstSize(v)) emit tapSquareBurstSizeChanged(); }
    void setTapWipeSpeed(int v)               { if (m_sim.setTapWipeSpeed(v)) emit tapWipeSpeedChanged(); }
    void setGlitchChaosIntensity(int v) { if (m_sim.setGlitchChaosIntensity(v)) emit glitchChaosIntensityChanged(); }
    void setGlitchChaosScatterRate(int v)   { if (m_sim.setGlitchChaosScatterRate(v)) emit glitchChaosScatterRateChanged(); }
    void setGlitchChaosScatterLength(int v) { if (m_sim.setGlitchChaosScatterLength(v)) emit glitchChaosScatterLengthChanged(); }
    void setMessagesEnabled(bool v) { if (m_sim.setMessagesEnabled(v)) emit messagesEnabledChanged(); }
    void setMessages(const QString &m)      { if (m_sim.setMessages(m)) emit messagesChanged(); }
    void setMessageInterval(int v)    { if (m_sim.setMessageInterval(v)) emit messageIntervalChanged(); }
    void setMessageRandom(bool v)     { if (m_sim.setMessageRandom(v)) emit messageRandomChanged(); }
    void setMessageDirection(const QString &dir) { if (m_sim.setMessageDirection(dir)) emit messageDirectionChanged(); }
    void setMessageFlash(bool v)      { if (m_sim.setMessageFlash(v)) emit messageFlashChanged(); }
    void setMessagePulse(bool v)      { if (m_sim.setMessagePulse(v)) emit messagePulseChanged(); }
    void setSubliminal(bool v)        { if (m_sim.setSubliminal(v)) emit subliminalChanged(); }
    void setSubliminalInterval(int v) { if (m_sim.setSubliminalInterval(v)) emit subliminalIntervalChanged(); }
    void setSubliminalDuration(int v) { if (m_sim.setSubliminalDuration(v)) emit subliminalDurationChanged(); }
    void setSubliminalStream(bool v)  { if (m_sim.setSubliminalStream(v)) emit subliminalStreamChanged(); }
    void setSubliminalOverlay(bool v) { if (m_sim.setSubliminalOverlay(v)) emit subliminalOverlayChanged(); }
    void setSubliminalFlash(bool v)   { if (m_sim.setSubliminalFlash(v)) emit subliminalFlashChanged(); }
    void setDepthEnabled(bool v)   { if (m_sim.setDepthEnabled(v)) { m_needsAtlasRebuild = true; m_needsReinit = true; if (!m_batchingUpdates) { polish(); update(); } emit depthEnabledChanged(); } }
    void setDepthIntensity(int v)  { if (m_sim.setDepthIntensity(v)) { m_needsAtlasRebuild = true; m_needsReinit = true; if (!m_batchingUpdates) { polish(); update(); } emit depthIntensityChanged(); } }
    void setDepthOverlay(bool v)   { if (m_sim.setDepthOverlay(v)) { m_needsReinit = true; update(); emit depthOverlayChanged(); } }
    // Layer pipeline toggle — moved from private to public in Phase C so
    // BindingHelper::bindDepthAndLayers can call item->setLayersEnabled(...).
    // Q_PROPERTY's WRITE meta-call already exposed it via QML's meta-object
    // system; making it public for C++ matches that semantic.
    void setLayersEnabled(bool v);

    // Fall-off setters — simulation-forwarded, no atlas rebuild, no reinit.
    // Must also propagate to layer sims when layers are enabled, otherwise
    // layer streams keep spawning independently and the drain effect is invisible.
    void setSpawnSuppress(bool v)  {
        bool changed = m_sim.setSpawnSuppress(v);
        if (m_layerPipeline.enabled()) m_layerPipeline.applySpawnSuppress(v);
        if (changed) { update(); emit spawnSuppressChanged(); }
    }
    void setDrainSpeedMultiplier(qreal v) {
        float f = static_cast<float>(v);
        bool changed = m_sim.setDrainSpeedMultiplier(f);
        if (m_layerPipeline.enabled()) m_layerPipeline.applyDrainSpeedMultiplier(f);
        if (changed) emit drainSpeedMultiplierChanged(); }
    void setDrainMode(int v) {
        bool changed = m_sim.setDrainMode(v);
        if (m_layerPipeline.enabled()) m_layerPipeline.applyDrainMode(v);
        if (changed) { update(); emit drainModeChanged(); }
    }

    // Unconditional wake-from-screen-off reset. Forces every sim to
    // refill blanked cells and kick all streams into respawn, regardless
    // of the lazy cleanup flag. Called from QML on wake.
    Q_INVOKABLE void resetAfterScreenOff();

    /// @brief Where the rain is heading and why: a read-only report for tests and diagnostics (madalone v1.6.6).
    /// Keys: "running", "displayOff", "ticking" (the tick timer runs), "autoRotating" (the rotation timer runs),
    /// "heldDirection" (a d-pad or touch direction is in force until "restore"), "gravityMode", "direction" (the
    /// Direction the rain is set to; in gravity mode "" unless the Direction was handed over after gravity mode came
    /// on, as at an opening with Auto-rotate on), "dx" and "dy" (the vector the rain heads for), "rotationRate"
    /// (radians per rotation tick), "bendRate" (share of the turn per rain tick), "tapStreams" (tap streams in
    /// flight in the simulation that takes taps), "layersEnabled", and "layers": one map per Rain layer, far to
    /// near, with "gravityMode", "direction", "dx", "dy" and "bendRate" (an empty list while Rain layers is off).
    Q_INVOKABLE QVariantMap motionState() const;

    // Pause/resume the tick timer WITHOUT touching m_running or the QML
    // binding. Use these from QML hold-pause logic instead of writing
    // matrixRain.running directly (which breaks the running binding).
    Q_INVOKABLE void pauseTicks() { m_timer.stop(); }
    Q_INVOKABLE void resumeTicks();

 signals:
    void colorChanged();
    void colorModeChanged();
    void speedChanged();
    void densityChanged();
    void trailLengthChanged();
    void fontSizeChanged();
    void charsetChanged();
    void glowChanged();
    void glowFadeChanged();
    void depthGlowChanged();
    void depthGlowMinChanged();
    void runningChanged();
    void displayOffChanged();
    void glitchChanged();
    void glitchRateChanged();
    void glitchFlashChanged();
    void glitchStutterChanged();
    void glitchReverseChanged();
    void glitchDirectionChanged();
    void glitchDirRateChanged();
    void glitchDirMaskChanged();
    void glitchDirFadeChanged();
    void glitchDirSpeedChanged();
    void glitchDirLengthChanged();
    void glitchRandomColorChanged();
    void glitchChaosChanged();
    void glitchChaosFrequencyChanged();
    void glitchChaosSurgeChanged();
    void glitchChaosScrambleChanged();
    void glitchChaosFreezeChanged();
    void glitchChaosScatterChanged();
    void glitchChaosSquareBurstChanged();
    void glitchChaosSquareBurstSizeChanged();
    void glitchChaosRippleChanged();
    void glitchChaosWipeChanged();
    void glitchChaosWipeSpeedChanged();
    void tapBurstCountChanged();
    void tapBurstLengthChanged();
    void tapSpawnCountChanged();
    void tapSpawnLengthChanged();
    void tapSquareBurstSizeChanged();
    void tapWipeSpeedChanged();
    void glitchChaosIntensityChanged();
    void glitchChaosScatterRateChanged();
    void glitchChaosScatterLengthChanged();
    void fadeRateChanged();
    void directionChanged();
    void invertTrailChanged();
    void messagesEnabledChanged();
    void messagesChanged();
    void messageIntervalChanged();
    void messageRandomChanged();
    void messageDirectionChanged();
    void messageFlashChanged();
    void messagePulseChanged();
    void subliminalChanged();
    void subliminalIntervalChanged();
    void subliminalDurationChanged();
    void subliminalStreamChanged();
    void subliminalOverlayChanged();
    void subliminalFlashChanged();
    void gravityModeChanged();
    void autoRotateSpeedChanged();
    void autoRotateBendChanged();
    void depthEnabledChanged();
    void layersEnabledChanged();
    void depthIntensityChanged();
    void depthOverlayChanged();
    void spawnSuppressChanged();
    void drainSpeedMultiplierChanged();
    void drainModeChanged();
    void lastBuildSummaryChanged();

 protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override;
    void     updatePolish() override;
    void     componentComplete() override;
    void     geometryChanged(const QRectF &newGeometry, const QRectF &oldGeometry) override;

 private slots:
    void tick();

 private:
    // THREAD SAFETY: advanceSimulation() runs on the main thread via QTimer.
    // updatePolish() runs on the main thread during Qt's polish phase (before sync).
    // updatePaintNode() runs on the render thread while the main thread is BLOCKED
    // at Qt's sync point (QQuickItem contract). This guarantees exclusive access —
    // no mutex needed. Atlas build (QPainter/QImage) happens in updatePolish();
    // updatePaintNode only uploads the QImage as a GPU texture and renders geometry.

    // Simulation (owns all rain state + config properties)
    RainSimulation m_sim;

    // Gravity direction mapper (accel g-vector → normalized float direction)
    GravityDirection m_gravity;

    // Atlas (glyph texture + brightness map + color variants)
    GlyphAtlas m_atlas;

    // Atlas-affecting properties (stay on MatrixRainItem — trigger atlas rebuild)
    QColor  m_color{"#00ff41"};
    QString m_colorMode{"green"};
    int     m_fontSize{16};
    qreal   m_fadeRate{0.88};

    // Item-owned properties
    bool    m_running{false};  // must default false so QML setRunning(true) actually starts timer
    bool    m_displayOff{false};
    // madalone (v1.6.6): 30 and 13, the rates the rotation and, without Rain layers, the bend really ran at with the
    // old starting values (50 and 50, which were never applied: see the constructor; the layers did use the 50).
    // ScreensaverConfig's defaults are the same.
    int     m_autoRotateSpeed{30};  // 10-100%, maps to rotation radians/tick
    int     m_autoRotateBend{13};   // 5-100%, maps to lerp rate

    // updatePaintNode helpers (render thread)
    void uploadAtlasTexture(QSGNode *node);

    // Test-compat shim — preserves test_matrixrain.cpp's item.countVisibleQuads()
    // calls via the friend class MatrixRainTest pattern. Delegates to
    // m_singleLayer (single-layer render path moved to SingleLayerRenderer).
    int countVisibleQuads() {
        return m_singleLayer.countVisibleQuads(m_sim, m_atlas, m_cellDrawn,
                                               m_sortOrder, m_glowFade);
    }

    // interactiveInput handlers — inline forwarders to m_inputHandler.
    // Kept on MatrixRainItem so `friend class MatrixRainTest` continues to call
    // item.handleX(...) at test_matrixrain.cpp's existing call sites without edits.
    void handleDirectionInput(const QString &action) { m_inputHandler.handleDirectionInput(action); }
    void handleEnterInput()                          { m_inputHandler.handleEnterInput(); }
    void handleSlowInput(bool hold)                  { m_inputHandler.handleSlowInput(hold); }
    void handleRestoreInput()                        { m_inputHandler.handleRestoreInput(); }
    void handleTapInput(const QString &params)       { m_inputHandler.handleTapInput(params); }

    // State
    QVector<quint8> m_cellDrawn;  // per-cell depth priority (0=undrawn, 1=far, 2=normal, 3=near)
    quint32 m_baseVertexColor{0xFFFFFFFF};  // packed RGBA for non-depth quads (white when depth off, base color when on)

    // Per-frame scratch buffers reused across render passes to avoid the
    // malloc+free churn of `QVector<int> order(streams.size())` on every
    // frame. Used by countVisibleQuads / renderStreamTrails and their
    // multi-layer variants. Sizes re-grow on demand via resize(); shrink is
    // in-place so steady-state costs zero allocation.
    QVector<int>     m_sortOrder;        // painter's-algorithm stream index ordering
    QVector<quint32> m_streamColorCache; // per-stream packed RGBA for depth mode

    // Multi-layer rain pipeline (3 depth planes: far, mid, near).
    // Owns its own RainLayer state, atlas cache, and render helpers.
    // See src/ui/matrixrain/layerpipeline.h for the public API.
    LayerPipeline m_layerPipeline;

    // Single-layer rain renderer (used when m_layerPipeline.enabled() is false).
    // Stateless — all state passed per-call. See src/ui/matrixrain/singlelayerrenderer.h.
    SingleLayerRenderer m_singleLayer;

    // Input-handling subsystem (interactiveInput + 5 handle* + enter-button
    // state machine + 2 timers). QObject-by-value member, mirrors the
    // GravityDirection m_gravity pattern. Granted private-state access via
    // `friend class InputHandler` below. See src/ui/matrixrain/inputhandler.h.
    InputHandler m_inputHandler;

    // Phase-timing instrumentation (Task #1 profiling — NOT shipped to end users).
    // Captures cold-dock-to-first-paint breakdown. qCInfo logging is unreliable
    // on UC3 (lodgy swallows it), so the summary is also exposed as a Q_PROPERTY
    // for an on-device debug overlay to read.
    QString       m_lastBuildSummary;
    QElapsedTimer m_ctorTimer;           // started in ctor, stopped at first successful paint
    bool          m_firstPaintDone{false};
    qint64        m_lastPolishMs{0};     // outer wrapper around updatePolish() rebuild block
    qint64        m_lastBuildTotalMs{0}; // buildCombinedAtlas() total (or single-layer equivalent)
    bool          m_lastCacheHit{false};
    qint64        m_lastCacheKeyMs{0};
    // Per-layer build timings copied from LayerPipeline::timings() into the item
    // so publishBuildSummary can format them alongside item-owned timings without
    // reaching back into the pipeline. Slots map to far/mid/near; single-layer
    // path reports its build under slot [1] for stable log formatting.
    qint64        m_lastLayerBuildMs[LayerPipeline::LAYER_COUNT]{0, 0, 0};
    qint64        m_lastComposeMs{0};
    qint64        m_lastRemapMs{0};
    qint64        m_lastSyncMs{0};
    qint64        m_lastFirstPaintMs{0};
    qint64        m_lastCtorToPaintMs{0};

    // Format + publish the phase-timing summary string. includeFirstPaint=true
    // when called from updatePaintNode (main thread blocked at sync point),
    // false from updatePolish (first-paint fields will show 0 until the next
    // paint). Writes m_lastBuildSummary and posts a main-thread signal emit.
    void publishBuildSummary(bool includeFirstPaint);

    // bindToScreensaverConfig orchestrator stays here (touches m_batchingUpdates
    // + private rebuild flags + polish/update). The 8 sliced bind*() helpers
    // moved to src/ui/matrixrain/bindinghelper.{h,cpp} as static functions
    // (BindingHelper::bindAppearance, etc.). The orchestrator calls those
    // statics inside its QSignalBlocker scope.

    // Timer-start helpers — both early-return if m_displayOff so chaos bursts,
    // slowdown effects, speed changes, or any other callsite can't resurrect
    // the tick timer while the screen is off. Direct m_timer.start() remains
    // only at setDisplayOff(false)'s wake path (m_displayOff just cleared).
    void startTimerAtSpeed();
    void startTimerAt(int intervalMs);
    // the tick interval at the current speed, RAIN_TICK_MIN_MS..RAIN_TICK_MAX_MS (rainTickIntervalMs())
    int speedIntervalMs() const;

    // Rotation speed and Trail bend as the rates they stand for, pushed to the rotation and to the simulation(s).
    // The setters and the constructor both come here, so the starting values take effect too (madalone v1.6.6).
    void applyAutoRotateSpeed();
    void applyAutoRotateBend();
    // Starts the rotation if it may run now: the item runs, the display is on, the rain is in gravity mode and no
    // d-pad or touch direction is held (madalone v1.6.6: one rule for the setting, a start, a wake and "restore").
    void resumeAutoRotation();
    // Ends a held d-pad or touch direction; "restore" and a stop both come here (madalone v1.6.6). Auto-rotate was
    // on when the direction was taken: gravity mode stays, and the rotation goes on if it may run. Otherwise gravity
    // mode, which only the held direction had switched on, goes off, for the primary rain and the layers alike.
    // Returns true when it switched gravity mode off.
    bool endSteer();

    QTimer m_timer;
    // madalone (v1.6.4): set by setSpeed() when the running timer is due no later than the new interval; the next
    // tick() re-arms at the new speed. Cleared by startTimerAtSpeed() and startTimerAt(); the wake path's direct
    // m_timer.start() leaves it, and the next tick then re-arms at the same interval.
    bool   m_rearmAtSpeed{false};
    int    m_glowFade{50};             // residual glow duration (0=none, 100=max persistence)
    bool   m_depthGlow{false};        // glow cells shrink with age for depth illusion
    int    m_depthGlowMin{40};        // minimum size % at oldest age (10-90)
    bool   m_batchingUpdates{false};   // suppress polish()/update() during bulk config sync
    bool   m_needsAtlasRebuild{true};  // atlas needs full rebuild (deferred to main thread polish)
    bool   m_atlasDirty{false};        // atlas QImage ready, needs GPU upload
    bool   m_needsReinit{true};
    bool   m_interactiveOverride{false}; // gravity mode enabled transiently by DPAD input
    bool   m_autoRotateWasActive{false}; // was Auto-rotate on (gravity mode) before the interactive override
    bool   m_slowOverride{false};        // speed slowed down by enter hold

    // Enter button state machine + DOUBLE_TAP_MS/HOLD_THRESHOLD_MS constants
    // moved to InputHandler. See src/ui/matrixrain/inputhandler.h.

    // InputHandler accesses private state (m_sim, m_layerPipeline, m_gravity,
    // m_atlas, m_running, m_interactiveOverride, m_autoRotateWasActive,
    // m_slowOverride, m_needsReinit) and private helpers (startTimerAt,
    // startTimerAtSpeed, speedIntervalMs, endSteer) through its m_item back-pointer. Tightly-coupled
    // internal helper — same friend pattern as MatrixRainTest below.
    friend class InputHandler;

#ifdef MATRIX_RAIN_TESTING
    friend class MatrixRainTest;
#endif
};
