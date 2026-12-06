// Copyright (c) 2026 madalone. Rain simulation logic for Matrix rain screensaver.
// Pure C++ class — no Qt object system. Owns all simulation state and config properties.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QMap>
#include <QString>
#include <QVector>
#include <array>
#include <random>

#include "glitchengine.h"
#include "messageengine.h"

static constexpr int MAX_TRAIL_HISTORY = 180;  // max trail length + headroom (3× original)

// The rain's tick, in one place (madalone v1.6.6): MatrixRainItem's timer, the 3x slow-down of a held OK and the
// timing of messages and subliminals all take the interval from rainTickIntervalMs(). Up to v1.6.5 each of the three
// had its own copy of these numbers, and the simulation's copy capped the interval at 150 ms while the timer went up
// to 300: at speeds below a third, messages and subliminals came up to 1.65 times later than set.
static constexpr int RAIN_TICK_BASE_MS = 50;   // the interval at speed 1.0 (20 FPS)
static constexpr int RAIN_TICK_MIN_MS  = 25;   // the fastest tick (40 FPS)
static constexpr int RAIN_TICK_MAX_MS  = 300;  // the slowest tick; the Animation speed slider's lowest speed, 0.2, gives 250 ms

/// The tick interval in ms for a rain speed (speed > 0; RainSimulation keeps it at 0.1 or more)
inline int rainTickIntervalMs(qreal speed) {
    return qBound(RAIN_TICK_MIN_MS, static_cast<int>(RAIN_TICK_BASE_MS / speed), RAIN_TICK_MAX_MS);
}

/// "Trail bend" (5-100 %) as the share of the way a stream's direction moves towards the rain's direction per tick
/// in gravity mode (setGravityLerpRate): 0.02 at 5 %, 0.75 at 100 %. One mapping for the rain and the Rain layers.
inline float gravityLerpRateForBend(int bendPercent) {
    return 0.02f + (bendPercent - 5) * 0.00768f;
}

class GlyphAtlas;

/// @brief Per-stream state for a single rain column/trail.
/// Head advances 1 cell per tick along the (dx, dy) direction vector.
/// Maintains a position history ring buffer for curved trail rendering.
struct StreamState {
    int  headCol{0};       // current head column position (rounded from float)
    int  headRow{0};       // current head row position (rounded from float)
    int  dx{0}, dy{1};     // direction vector per tick (-1/0/+1 each, derived from float)
    float headColF{0.0f};  // fractional column position (continuous movement)
    float headRowF{0.0f};  // fractional row position (continuous movement)
    float dxF{0.0f}, dyF{1.0f};  // float direction vector (unit length, continuous angle)
    int  trailLength{0};   // visible trail cells behind head
    int  colorVariant{0};  // atlas color variant (rainbow mode)
    bool active{false};    // currently raining
    // madalone (v1.6.6): a stream a tap started ("Stream spawn"). It keeps the direction the tap gave it (gravity mode
    // does not bend it), is never re-spawned, and is taken out of the list once it has left the screen.
    bool tapStream{false};
    int  pauseTicks{0};    // countdown before restarting
    int  stutterFrames{0}; // > 0 = stream paused (stutter glitch)
    int  flashFrames{0};   // > 0 = stream at full brightness (flash glitch)
    int  tapTicksLeft{0};  // a tap stream's remaining life in moving ticks, its guard against never leaving the screen
    float depthFactor{1.0f};  // 3D depth parallax: 0.6 (far/small) to 1.4 (near/large)
    int  ordinal{0};    // index in m_streams (set by initStreams); keys the lane and the lane hue in spawnStream

    // Position history ring buffer — stores past head positions for curved trail rendering
    std::array<int, MAX_TRAIL_HISTORY> histCol{};
    std::array<int, MAX_TRAIL_HISTORY> histRow{};
    int  histHead = 0;   // write index (most recent position)
    int  histCount = 0;  // number of valid entries

    // Push current head position into history
    void pushHistory() {
        histCol[histHead] = headCol;
        histRow[histHead] = headRow;
        histHead = (histHead + 1) % MAX_TRAIL_HISTORY;
        if (histCount < MAX_TRAIL_HISTORY) histCount++;
    }
    // Get trail position d steps behind head (0 = current head)
    void trailPos(int d, int &c, int &r) const {
        if (d <= 0 || d >= histCount) { c = headCol; r = headRow; return; }
        int idx = (histHead - 1 - d + MAX_TRAIL_HISTORY) % MAX_TRAIL_HISTORY;
        c = histCol[idx];
        r = histRow[idx];
    }
};

// Chaos event type bitmask — macro glitch bursts composing existing primitives
enum ChaosType : int {
    ChaosSurge       = 1 << 0,
    ChaosScramble    = 1 << 1,
    ChaosFreeze      = 1 << 2,
    ChaosScatter     = 1 << 3,
    ChaosSquareBurst = 1 << 4,
    ChaosRipple      = 1 << 5,
    ChaosWipe        = 1 << 6
};

/// @brief Pure C++ simulation engine for Matrix rain.
///
/// Owns all rain state (streams, character grid) and delegates glitch/chaos to GlitchEngine
/// and message/subliminal rendering to MessageEngine. No Qt object system -- driven by
/// MatrixRainItem's tick timer. Supports 8-direction movement with float-precision heads
/// and gravity-based lerp transitions.
class RainSimulation {
 public:
    RainSimulation();

    /// @brief Valid direction strings for setDirection() and QML direction pickers.
    static QStringList validDirections() {
        return {"down", "up", "right", "left", "down-right", "down-left", "up-right", "up-left"};
    }

    /// @brief Initialize or reinitialize the stream pool and grids for the given screen dimensions.
    /// Call after screen resize or atlas rebuild. Allocates streams based on density and grid size.
    void initStreams(qreal screenWidth, qreal screenHeight, const GlyphAtlas &atlas);
    /// @brief Advance the simulation by one tick. Moves stream heads, applies glitches, decays messages.
    void advanceSimulation(const GlyphAtlas &atlas);
    /// @brief Spawn or respawn a stream at the entry edge for the current direction, a random distance behind it.
    /// Cross axis: cardinal rain keeps the stream's lane (column for down/up, row for left/right) when there is at
    /// least one stream per lane, and otherwise takes the next lane of a golden-ratio walk, so every lane rains;
    /// with gravity on, a cardinal direction uses a 2-D golden walk over all cells instead; diagonal directions
    /// (gravity or not) pick a random entry-edge cell.
    /// stagger=true (initStreams only) scatters heads from 2 travel lengths behind the entry edge up to the far edge,
    /// so the rain starts already in progress; respawns start at most half a travel length behind the entry.
    void spawnStream(StreamState &s, bool stagger);

    /// @brief Trigger a chaos burst event (enter button action when glitch+chaos are enabled).
    void triggerChaosBurst(int glyphCount, int colorVariants);
    /// @brief Flash all active streams to full brightness (enter button fallback action).
    void triggerFlashAll();

    // --- Tap effects (called from MatrixRainItem tap handler) ---
    /// @brief Generate random int in [0, max) using the simulation RNG.
    int randomInt(int max) { return (max > 0) ? static_cast<int>(m_rng() % max) : 0; }
    /// @brief Spawn glitch trails radiating from (col, row) in random directions.
    void tapBurst(int col, int row, int colorVariants);
    /// @brief Spawn glitch trails along expanding square edges from (col, row).
    void tapSquareBurst(int col, int row, int colorVariants);
    /// @brief Spawn concentric ring trails expanding outward from (col, row).
    void tapRipple(int col, int row, int colorVariants);
    /// @brief Spawn a screen wipe away from the tapped side, edge to edge over the full height, at the tap
    /// "Wipe speed" (tapWipeSpeed). @p row is unused.
    void tapWipe(int col, int row, int colorVariants);
    /// @brief Flash nearby streams within radius of (col, row).
    void tapFlash(int col, int row, int radius);
    /// @brief Randomize grid characters within radius of (col, row).
    void tapScramble(int col, int row, int radius, int glyphCount);
    /// @brief Start "Spawn count" streams at (col, row), each in one of the 8 directions and "Spawn length" long.
    /// They are added at the end of the stream list as tap streams (StreamState::tapStream): they keep their own
    /// direction, are not re-spawned, and leave the list when they have left the screen. At most TAP_STREAMS_MAX of
    /// them exist at a time; a tap that finds the list full starts fewer.
    /// Up to v1.6.5 this looked for a free stream among the rain's own and never found one (madalone v1.6.6).
    void tapSpawn(int col, int row, int colorVariants);
    /// The most tap streams at a time: what one tap asks for at the highest "Spawn count" (12 - 12/4 + 12/2)
    static constexpr int TAP_STREAMS_MAX = 15;
    /// The rain's own streams: the first rainStreamCount() entries of streams(); tap streams come after them
    int rainStreamCount() const { return m_rainStreamCount; }
    /// @brief Inject a random message centered at (col, row) as pixel-positioned overlay.
    void tapMessage(int col, int row, int colorVariants, float colSp, float rowSp,
                    int messageStepW, int messageGlyphOffset, int glyphW,
                    float screenWidth, const QString &charset);
    /// @brief Clear subliminal cells (called on screensaver close).
    void clearSubliminalCells() { m_message.clearSubliminals(); }

    // Direction helpers
    bool isDiagonal() const { return m_dx != 0 && m_dy != 0; }
    int dx() const { return m_dx; }
    int dy() const { return m_dy; }
    float dxF() const { return m_dxF; }
    float dyF() const { return m_dyF; }
    bool gravityMode() const { return m_gravityMode; }
    bool setGravityMode(bool g);
    /// @brief Gravity mode off, and the rain on @p direction (one of validDirections()) instead of the direction this
    /// simulation saved when it entered gravity mode; the streams are snapped to it as setGravityMode(false) does.
    /// Not in gravity mode: the same as setDirection(). For the Rain layers, which come back to the primary rain's
    /// direction: the one a layer saved itself is "down" when it entered gravity mode before its first sync.
    /// @return true if gravity mode or the direction changed.
    bool leaveGravityModeFor(const QString &direction);
    /// @brief Set the target gravity direction vector. Streams lerp toward this over time.
    /// @return true if the simulation is in gravity mode (the vector is ignored otherwise).
    bool setGravityDirection(float dx, float dy);
    /// @brief Set the per-tick lerp rate for stream direction convergence toward gravity target.
    void setGravityLerpRate(float rate) { m_gravityLerpRate = rate; }
    float gravityLerpRate() const { return m_gravityLerpRate; }

    // --- Screen-off "fall-off" support ---
    //
    // When spawnSuppress is true, inactive streams whose pauseTicks
    // reach 0 are NOT respawned. Active streams continue their existing
    // motion and eventually exit the grid. Combined with a temporary
    // speed boost (from QML), this produces a "rain drains off" visual
    // for the Matrix theme's native screen-off animation.
    //
    // Default false — when inactive, the normal spawn path runs unchanged.
    bool spawnSuppress() const { return m_spawnSuppress; }
    bool setSpawnSuppress(bool s) {
        if (m_spawnSuppress == s) return false;
        m_spawnSuppress = s;
        return true;
    }

    // Speed multiplier applied to stream movement when spawnSuppress is
    // active. Lets QML differentiate Cascade (fast drain, e.g. 3.0) from
    // Drain (gentle drain, e.g. 1.5) without needing to override the
    // tick timer. Only affects the per-tick cell advancement (speedScale),
    // not the timer interval.
    float drainSpeedMultiplier() const { return m_drainSpeedMultiplier; }
    bool setDrainSpeedMultiplier(float m) {
        m = qBound(1.0f, m, 8.0f);
        if (qFuzzyCompare(m_drainSpeedMultiplier, m)) return false;
        m_drainSpeedMultiplier = m;
        return true;
    }

    // Drain mode for theme-native screen-off animation.
    //   0 = None: rely on spawnSuppress + drainSpeedMultiplier only.
    //   1 = SweepWave (Cascade): a horizontal kill-line advances from row 0
    //       to gridRows, clearing cells and deactivating streams it passes.
    //   2 = Zigzag (Drain): synchronized sine wobble on dxF with forced
    //       dyF = 1 so all streams snake downward as they drain off.
    // Resetting to 0 clears tick counters, wave row, and queues a cleanup
    // pass (refill -1 cells, wake dormant streams) for the next advance.
    int drainMode() const { return m_drainMode; }
    bool setDrainMode(int m) {
        if (m < 0) m = 0;
        if (m > 2) m = 2;
        if (m_drainMode == m) return false;
        int prev = m_drainMode;
        m_drainMode = m;
        m_drainTickCount = 0;
        m_drainWaveRow = -1;
        m_drainPauseTicksRemaining = (m == 2) ? m_drainPauseTicks : 0;
        if (m == 0 && prev != 0) m_drainCleanupPending = true;
        return true;
    }
    // Sweep wave speed in rows-per-tick. Default 2.
    bool setDrainWaveSpeed(int s) {
        s = qBound(1, s, 10);
        if (m_drainWaveSpeed == s) return false;
        m_drainWaveSpeed = s;
        return true;
    }

    // Unconditional "wake from screen-off" reset. Called by the theme when
    // the display comes back on, regardless of whether the lazy cleanup
    // flag already fired. Refills blanked charGrid cells with fresh
    // glyphs, resets cell ages so residual glow starts clean, and kicks
    // every stream (active or inactive) into immediate respawn.
    void resetAfterScreenOff(const GlyphAtlas &atlas);
    // Zigzag pause duration in ticks (freeze before wobble). Default 6.
    bool setDrainPauseTicks(int t) {
        t = qBound(0, t, 60);
        if (m_drainPauseTicks == t) return false;
        m_drainPauseTicks = t;
        return true;
    }

    inline bool isStreamOffScreen(const StreamState &s) const {
        int headC = qRound(s.headColF);
        int headR = qRound(s.headRowF);
        int tailCol = qRound(s.headColF - (s.trailLength - 1) * s.dxF);
        int tailRow = qRound(s.headRowF - (s.trailLength - 1) * s.dyF);
        // Only check the EXIT edge per axis (direction of travel).
        // Prevents killing streams entering from the entry edge after direction change.
        bool offH, offV;
        if (s.dxF < -0.01f)       offH = qMax(headC, tailCol) < 0;              // left → exit left
        else if (s.dxF > 0.01f)   offH = qMin(headC, tailCol) >= m_gridCols;     // right → exit right
        else                       offH = (qMax(headC, tailCol) < 0 || qMin(headC, tailCol) >= m_gridCols);
        if (s.dyF < -0.01f)       offV = qMax(headR, tailRow) < 0;              // up → exit top
        else if (s.dyF > 0.01f)   offV = qMin(headR, tailRow) >= m_gridRows;     // down → exit bottom
        else                       offV = (qMax(headR, tailRow) < 0 || qMin(headR, tailRow) >= m_gridRows);
        return offH || offV;
    }

    // --- Const accessors for rendering (updatePaintNode) ---
    const QVector<StreamState>& streams() const { return m_streams; }
    const QVector<int>& charGrid() const { return m_charGrid; }
    const QVector<GlitchTrail>& glitchTrails() const { return m_glitch.trails(); }
    const QVector<int>& glitchBright() const { return m_glitch.glitchBright(); }
    const QVector<int>& messageBright() const { return m_message.messageBright(); }
    const QVector<int>& messageColor() const { return m_message.messageColor(); }
    const QVector<MessageCell>& messageOverlay() const { return m_message.messageOverlay(); }
    const QVector<int>& cellAge() const { return m_cellAge; }
    int gridCols() const { return m_gridCols; }
    int gridRows() const { return m_gridRows; }

    // --- Config property getters ---
    qreal   speed()       const { return m_speed; }
    qreal   density()     const { return m_density; }
    int     trailLength() const { return m_trailLength; }
    bool    glow()        const { return m_glow; }
    bool    glitch()      const { return m_glitch.glitch(); }
    int     glitchRate()  const { return m_glitch.glitchRate(); }
    bool    glitchFlash()   const { return m_glitch.glitchFlash(); }
    bool    glitchStutter() const { return m_glitch.glitchStutter(); }
    bool    glitchReverse()    const { return m_glitch.glitchReverse(); }
    bool    glitchDirection()  const { return m_glitch.glitchDirection(); }
    int     glitchDirRate()    const { return m_glitch.glitchDirRate(); }
    int     glitchDirMask()      const { return m_glitch.glitchDirMask(); }
    int     glitchDirFade()      const { return m_glitch.glitchDirFade(); }
    int     glitchDirSpeed()     const { return m_glitch.glitchDirSpeed(); }
    int     glitchDirLength()   const { return m_glitch.glitchDirLength(); }
    bool    glitchRandomColor() const { return m_glitch.glitchRandomColor(); }
    bool    glitchChaos()          const { return m_glitch.glitchChaos(); }
    int     glitchChaosFrequency() const { return m_glitch.glitchChaosFrequency(); }
    bool    glitchChaosSurge()     const { return m_glitch.glitchChaosSurge(); }
    bool    glitchChaosScramble()  const { return m_glitch.glitchChaosScramble(); }
    bool    glitchChaosFreeze()    const { return m_glitch.glitchChaosFreeze(); }
    bool    glitchChaosScatter()      const { return m_glitch.glitchChaosScatter(); }
    bool    glitchChaosSquareBurst()     const { return m_glitch.glitchChaosSquareBurst(); }
    int     glitchChaosSquareBurstSize() const { return m_glitch.glitchChaosSquareBurstSize(); }
    bool    glitchChaosRipple()          const { return m_glitch.glitchChaosRipple(); }
    bool    glitchChaosWipe()            const { return m_glitch.glitchChaosWipe(); }
    int     glitchChaosWipeSpeed()       const { return m_glitch.glitchChaosWipeSpeed(); }
    int     tapBurstCount()              const { return m_tapBurstCount; }
    int     tapBurstLength()             const { return m_tapBurstLength; }
    int     tapSpawnCount()              const { return m_tapSpawnCount; }
    int     tapSpawnLength()             const { return m_tapSpawnLength; }
    int     tapSquareBurstSize()         const { return m_tapSquareBurstSize; }
    int     tapWipeSpeed()               const { return m_tapWipeSpeed; }
    int     glitchChaosIntensity()    const { return m_glitch.glitchChaosIntensity(); }
    int     glitchChaosScatterRate()   const { return m_glitch.glitchChaosScatterRate(); }
    int     glitchChaosScatterLength() const { return m_glitch.glitchChaosScatterLength(); }
    bool    depthEnabled() const { return m_depthEnabled; }
    int     depthIntensity() const { return m_depthIntensity; }
    bool    depthOverlay() const { return m_depthOverlay; }
    bool    invertTrail()   const { return m_invertTrail; }
    QString charset()       const { return m_charset; }
    QString direction()     const { return m_direction; }
    // Message/subliminal getters — forwarded to MessageEngine
    bool    messagesEnabled() const { return m_message.messagesEnabled(); }
    QString messages()        const { return m_message.messages(); }
    int     messageInterval() const { return m_message.messageInterval(); }
    bool    messageRandom()   const { return m_message.messageRandom(); }
    QString messageDirection() const { return m_message.messageDirection(); }
    bool    messageFlash()     const { return m_message.messageFlash(); }
    bool    messagePulse()     const { return m_message.messagePulse(); }
    bool    subliminal()          const { return m_message.subliminal(); }
    int     subliminalInterval()  const { return m_message.subliminalInterval(); }
    int     subliminalDuration()  const { return m_message.subliminalDuration(); }
    bool    subliminalStream()    const { return m_message.subliminalStream(); }
    bool    subliminalOverlay()   const { return m_message.subliminalOverlay(); }
    bool    subliminalFlash()     const { return m_message.subliminalFlash(); }

    // --- Config property setters (return true if value changed) ---
    bool setSpeed(qreal s);
    bool setDensity(qreal d);
    bool setTrailLength(int t);
    bool setGlow(bool g)            { if (m_glow == g) { return false; } m_glow = g; return true; }
    bool setGlitch(bool g)          { return m_glitch.setGlitch(g); }
    bool setGlitchFlash(bool v)     { return m_glitch.setGlitchFlash(v); }
    bool setGlitchStutter(bool v)   { return m_glitch.setGlitchStutter(v); }
    bool setGlitchReverse(bool v)   { return m_glitch.setGlitchReverse(v); }
    bool setGlitchDirection(bool v) { return m_glitch.setGlitchDirection(v); }
    bool setGlitchDirMask(int v)  { return m_glitch.setGlitchDirMask(v); }
    bool setGlitchDirFade(int v)  { return m_glitch.setGlitchDirFade(v); }
    bool setGlitchDirSpeed(int v) { return m_glitch.setGlitchDirSpeed(v); }
    bool setGlitchRandomColor(bool v) { return m_glitch.setGlitchRandomColor(v); }
    bool setGlitchRate(int r)       { return m_glitch.setGlitchRate(r); }
    bool setGlitchDirRate(int r)    { return m_glitch.setGlitchDirRate(r); }
    bool setGlitchDirLength(int v)  { return m_glitch.setGlitchDirLength(v); }
    bool setGlitchChaos(bool v)     { return m_glitch.setGlitchChaos(v); }
    bool setGlitchChaosFrequency(int v) { return m_glitch.setGlitchChaosFrequency(v); }
    bool setGlitchChaosSurge(bool v)    { return m_glitch.setGlitchChaosSurge(v); }
    bool setGlitchChaosScramble(bool v) { return m_glitch.setGlitchChaosScramble(v); }
    bool setGlitchChaosFreeze(bool v)   { return m_glitch.setGlitchChaosFreeze(v); }
    bool setGlitchChaosScatter(bool v)     { return m_glitch.setGlitchChaosScatter(v); }
    bool setGlitchChaosSquareBurst(bool v)     { return m_glitch.setGlitchChaosSquareBurst(v); }
    bool setGlitchChaosSquareBurstSize(int v) { return m_glitch.setGlitchChaosSquareBurstSize(v); }
    bool setGlitchChaosRipple(bool v)          { return m_glitch.setGlitchChaosRipple(v); }
    bool setGlitchChaosWipe(bool v)            { return m_glitch.setGlitchChaosWipe(v); }
    bool setGlitchChaosWipeSpeed(int v)        { return m_glitch.setGlitchChaosWipeSpeed(v); }
    bool setTapBurstCount(int v) {
        v = qBound(10, v, 50); if (m_tapBurstCount == v) { return false; } m_tapBurstCount = v; return true;
    }
    bool setTapBurstLength(int v) {
        v = qBound(2, v, 15); if (m_tapBurstLength == v) { return false; } m_tapBurstLength = v; return true;
    }
    bool setTapSpawnCount(int v) {
        v = qBound(2, v, 12); if (m_tapSpawnCount == v) { return false; } m_tapSpawnCount = v; return true;
    }
    bool setTapSpawnLength(int v) {
        v = qBound(3, v, 20); if (m_tapSpawnLength == v) { return false; } m_tapSpawnLength = v; return true;
    }
    bool setTapSquareBurstSize(int v) {
        v = qBound(2, v, 10); if (m_tapSquareBurstSize == v) { return false; } m_tapSquareBurstSize = v; return true;
    }
    bool setTapWipeSpeed(int v) {
        v = qBound(GlitchEngine::WIPE_SPEED_MIN, v, GlitchEngine::WIPE_SPEED_MAX);
        if (m_tapWipeSpeed == v) { return false; }
        m_tapWipeSpeed = v;
        return true;
    }
    bool setGlitchChaosIntensity(int v) { return m_glitch.setGlitchChaosIntensity(v); }
    bool setGlitchChaosScatterRate(int v)   { return m_glitch.setGlitchChaosScatterRate(v); }
    bool setGlitchChaosScatterLength(int v) { return m_glitch.setGlitchChaosScatterLength(v); }
    bool setDepthEnabled(bool v);
    bool setDepthIntensity(int v);
    bool setDepthOverlay(bool v);
    bool setInvertTrail(bool v) { if (m_invertTrail == v) { return false; } m_invertTrail = v; return true; }
    bool setCharset(const QString &c) { if (m_charset == c) { return false; } m_charset = c; return true; }
    bool setDirection(const QString &d);
    // Message/subliminal setters — forwarded to MessageEngine
    bool setMessagesEnabled(bool v)              { return m_message.setMessagesEnabled(v); }
    bool setMessages(const QString &m)           { return m_message.setMessages(m); }
    bool setMessageInterval(int v)               { return m_message.setMessageInterval(v); }
    bool setMessageRandom(bool v)                { return m_message.setMessageRandom(v); }
    bool setMessageDirection(const QString &d)   { return m_message.setMessageDirection(d); }
    bool setMessageFlash(bool v)                 { return m_message.setMessageFlash(v); }
    bool setMessagePulse(bool v)                 { return m_message.setMessagePulse(v); }
    bool setSubliminal(bool v)                   { return m_message.setSubliminal(v); }
    bool setSubliminalInterval(int v)            { return m_message.setSubliminalInterval(v); }
    bool setSubliminalDuration(int v)            { return m_message.setSubliminalDuration(v); }
    bool setSubliminalStream(bool v)             { return m_message.setSubliminalStream(v); }
    bool setSubliminalOverlay(bool v)            { return m_message.setSubliminalOverlay(v); }
    bool setSubliminalFlash(bool v)              { return m_message.setSubliminalFlash(v); }

    /// @brief Assign colorVariant based on depthFactor for depth-aware rendering.
    /// Monochrome+depth: maps depthFactor to 3-band variant (far=0, normal=1, near=2).
    /// Rainbow/neon: biases hue index toward cool (far) or warm (near).
    void assignDepthColorVariant(StreamState &s, const GlyphAtlas &atlas);

 private:
    void removeTapStreams(bool finishedOnly);

    // the rain's streams (the first m_rainStreamCount entries, set up by initStreams), then the tap streams in flight
    QVector<StreamState> m_streams;
    int m_rainStreamCount = 0;
    QVector<int> m_charGrid;  // [col * gridRows + row] = glyph index
    QVector<int> m_cellAge;   // per-cell ticks since last stream head visit (Rezmason-inspired residual glow)
    int m_gridCols = 0;       // physical horizontal grid positions
    int m_gridRows = 0;       // physical vertical grid positions
    qreal m_screenW = 0;      // stored from initStreams for message spacing
    qreal m_screenH = 0;
    std::mt19937 m_rng;
    GlitchEngine m_glitch;
    MessageEngine m_message;
    int m_dx = 0;
    int m_dy = 1;  // default: down
    float m_dxF = 0.0f;
    float m_dyF = 1.0f;  // default: down
    bool m_gravityMode = false;
    float m_gravityLerpRate = 0.08f;  // per-stream lerp toward global direction (configurable)
    // Gravity-mode 2-D spawn walk: a flat cell index (col + row * cols), advanced by coprimeGoldenStep(cols * rows)
    // so every cell is visited. initStreams does not reset it.
    int m_gravitySpawnRow = 0;
    // Cardinal lane walk when there are fewer streams than lanes: the next k of goldenLane(k, lanes).
    // initStreams sets it to the stream count (streams 0..N-1 start on goldenLane(0..N-1)).
    int m_spreadCursor = 0;
    int m_atlasColorVariants{1};  // atlas.colorVariants() at initStreams; > 1 = per-lane golden hue in spawnStream
    QString m_savedDirection;  // saved manual direction when entering gravity mode

    // Screen-off fall-off: when true, inactive streams are not respawned.
    // Default false — normal code path runs unchanged. See setSpawnSuppress().
    bool m_spawnSuppress = false;
    float m_drainSpeedMultiplier = 1.0f;
    // Drain mode state (0 none, 1 sweep, 2 zigzag). See setDrainMode().
    int   m_drainMode = 0;
    int   m_drainTickCount = 0;
    int   m_drainWaveRow = -1;
    int   m_drainWaveSpeed = 2;              // rows/tick for sweep wave
    int   m_drainPauseTicks = 8;             // zigzag initial freeze ticks (~400ms at 50ms tick)
    int   m_drainPauseTicksRemaining = 0;
    bool  m_drainCleanupPending = false;     // set when drainMode resets 1/2 → 0

    // Config properties (the bools are kept together: single bools between ints left 3-byte holes, clang-tidy
    // optin.performance.Padding)
    qreal   m_speed{1.0};
    qreal   m_density{0.7};
    int     m_trailLength{25};
    bool    m_glow{true};
    bool    m_depthEnabled{false};
    bool    m_depthOverlay{false};
    bool    m_invertTrail{false};
    QString m_charset{"ascii"};
    int     m_depthIntensity{50};
    int     m_depthVariantBase{0};  // atlas depthVariantBase (1 when depth active, else 0)
    int     m_tapBurstCount{25};
    int     m_tapBurstLength{6};
    int     m_tapSpawnCount{6};
    int     m_tapSpawnLength{10};
    int     m_tapSquareBurstSize{5};
    int     m_tapWipeSpeed{GlitchEngine::WIPE_SPEED_DEFAULT};
    QString m_direction{"down"};

#ifdef MATRIX_RAIN_TESTING
    friend class MatrixRainTest;
#endif
};
