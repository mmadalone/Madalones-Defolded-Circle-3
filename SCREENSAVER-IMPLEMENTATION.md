# UC Remote 3 — Custom Screensaver Implementation

## Overview

Replaced the UC Remote 3's factory analog clock charging screen with a fully configurable screensaver system. Features a GPU-accelerated Matrix rain renderer (C++ QQuickItem), configurable settings page in the remote's UI, and multiple themes.

**Date:** 2026-04-02
**Remote:** UC Remote 3 at ${UC3_HOST}, PIN ${UC3_PIN}
**Base repo:** Fork of `github.com/unfoldedcircle/remote-ui` (GPL v3, Qt 5.15 / QML)
**Working directory:** `/Users/madalone/_Claude Projects/UC-Remote-UI/`

---

## Architecture

### C++ GPU Renderer (`src/ui/matrixrain.h` / `matrixrain.cpp`)

**Class:** `MatrixRainItem` — QQuickItem subclass registered as `MatrixRain` QML type.

> **2026-04-23 architectural note (audit B → A−):** The renderer was first decomposed into the QQuickItem orchestrator (`MatrixRainItem`) plus two pure-C++ collaborator classes owned by-value — `LayerPipeline` (multi-depth-plane subsystem) and `AtlasBuilder` (single-layer atlas + cache key). See "2026-05-02 v1.4.36" note below for the further three-collaborator split.
>
> **2026-05-02 v1.4.36 architectural note — three-phase further decomposition (matrixrain.cpp 1445 → 746 LOC, -48 %):** Five collaborator classes now back the orchestrator. The split was intentional: each class owns one architectural responsibility, and the class shape (stateless / QObject-with-timers / all-static) was chosen to mirror an existing precedent in this codebase rather than introduce new patterns. STYLE_GUIDE §1.6's 500-LOC ceiling is now a soft ceiling for this file — the residual 746 LOC are irreducibly complex (QSG node setup + QQuickItem lifecycle + render loop + 200+ Q_PROPERTY surface) and should be treated as a justified exception rather than a target for further extraction. Class roster:
>
> - **`LayerPipeline`** (`src/ui/matrixrain/layerpipeline.{h,cpp}`) — multi-depth-plane (3 layers: far / mid / near) subsystem; `RainLayer` state, multi-layer atlas cache, `BuildTimings`, setter fan-outs (`apply*` helpers), render-thread entry points (`initAllLayers`, `countVisibleQuads`, `renderAll`, `renderMidInteractiveOverlays`). Hosts inline render primitives shared with the single-layer path (`MatrixRainVertex`, `emitQuad`, `packColor`, `depthColor`, `depthPriority`, `MAX_EMIT_VERTICES`).
> - **`AtlasBuilder`** (`src/ui/matrixrain/atlasbuilder.{h,cpp}`) — all-static class wrapping the canonical `AtlasInputs` struct, SHA-1 `cacheKey` hashing (deduped across both build paths), and `buildSingle` for the layers-off path. Class-static single-layer cache (`s_singleCacheKey` / `s_singleCacheAtlas`) preserves file-static lifetime across `MatrixRainItem` destroy/recreate cycles between docks.
> - **`SingleLayerRenderer`** (`src/ui/matrixrain/singlelayerrenderer.{h,cpp}`) **[v1.4.36 Phase A]** — stateless render path for the layers-off mode. Pure C++, no Qt object system; member by-value on `MatrixRainItem`. Public surface: `countVisibleQuads()` + `renderAll()` (5 private render helpers internally: stream trails → residual cells → glitch trails → message flash → message overlay). All state is passed by parameter; no cross-frame data, no signals, no timer. Mirrors the `LayerPipeline` shape but for the single-layer path. ~~The `cx += colSp * 0.35f` depth-on offset detail prevented collapsing this into LayerPipeline directly.~~ *(Corrected 2026-11-02: that reason was wrong. LayerPipeline's trail renderer applies the same Color-layers far-band shift, and already did when this note was written; since 2026-11-02 it takes it from the named constant `LAYER_FAR_BAND_SHIFT` in `layerocclusion.h`. `singlelayerrenderer.cpp` still writes the literal `0.35f`.)*
> - **`InputHandler`** (`src/ui/matrixrain/inputhandler.{h,cpp}`) **[v1.4.36 Phase B]** — QObject-with-timers helper. Owns the enter-button state machine (3 states: `EnterIdle` / `EnterPressed` / `EnterHeld`) plus 2 internal QTimers (300 ms double-tap, 500 ms hold) plus the `interactiveInput()` dispatch + 5 `handle*Input()` action handlers (direction / enter / slow / restore / tap). Friend of `MatrixRainItem` for state access (mirrors the precedent set by `ActivitySessionKeeper` / `PhantomWakeSuppressor` in the hardware layer). Forwards `enterAction(QString)` signal through the parent `MatrixRainItem` so QML listeners see the same signal they always have.
> - **`BindingHelper`** (`src/ui/matrixrain/bindinghelper.{h,cpp}`) **[v1.4.36 Phase C]** — all-static utility class (no instances, no QObject, no friend declaration). 8 domain helpers: `bindAppearance`, `bindDirectionAndGravity`, `bindGlitch`, `bindChaos`, `bindTap`, `bindMessages`, `bindSubliminal`, `bindDepthAndLayers`. Each helper performs initial-sync setter calls + registers `Qt::AutoConnection` signal forwards. The orchestrator `MatrixRainItem::bindToScreensaverConfig` retains the `QSignalBlocker` batching scope; helpers just do the wiring work. Mirrors `AtlasBuilder` shape. The `.cpp` is wrapped in `#ifndef MATRIX_RAIN_TESTING` so test builds compile to an empty TU.
>
> `MatrixRainItem` keeps the QSG pipeline (`updatePaintNode`, geometry, material), the simulation tick driver, the `displayOff` gating, the `bindToScreensaverConfig` orchestration (which still drives the 8 domain bindings, but now via `BindingHelper::bind*()` calls instead of inline member functions), and the public Q_PROPERTY / signal API surface (unchanged). External API is bit-identical to the pre-refactor build — pure internal restructuring. QML contract preserved verbatim across all three phases. Three deploys to UCR3 (one per phase) all visually verified before the next phase commit.
>
> **2026-11-02:** `LayerPipeline` owns one more pure-C++ helper by value, **`LayerOcclusion`** (`src/ui/matrixrain/layerocclusion.{h,cpp}`): with Rain layers on, the lit characters of a nearer grid hide the farther grids' characters behind them. See the 2026-11-02 Session section at the end of this document.

**Rendering approach:** QSGGeometryNode + texture atlas (single draw call per frame).
- Pre-renders all glyphs at multiple brightness levels × color variants into a single QImage atlas
- Uploads once as QSGTexture via `window()->createTextureFromImage()` in `updatePaintNode()`
- Per frame: updates vertex buffer positions + UV coordinates (pure float math, ~8KB)
- Zero JavaScript execution, zero GC pauses

**Simulation model (stream-based, direction-agnostic; corrected 2026-11-02):**
- Characters at fixed grid positions — they don't move, they fade in place
- Grid: the whole screen at native glyph spacing, `width / charStepW` × `height / charStepH` with `charStep = int(0.85 × font)` (36 × 65 at font 16 on 480 × 850), whatever the direction or density
- Head advances 1 cell per tick along the travel axis, sets character at new position
- Travel axis: the axis the head moves along (rows for down/up, cols for left/right)
- Spread axis: the axis streams are distributed across (cols for down/up, rows for left/right). A cardinal stream's position on it is its *lane*
- Density scales the stream count: `N = max(1, int(max(cols, rows) × density))` (`cols + rows` for diagonal rain), at most `3 × max(cols, rows)`. The base is the same in every direction because gravity mode turns the rain without a re-init
- Lanes (cardinal rain, gravity off): with at least one stream per lane each stream keeps its lane; with fewer streams than lanes every respawn takes the next lane of a golden-ratio walk, so every column (down/up) or row (left/right) rains. Gravity mode walks all cells instead, diagonal rain picks a random entry cell. See the 2026-11-02 Session section
- Frame rate = `50 / speed` ms, clamped to 25-300 ms; the Animation speed slider (speed 0.2-2.0) gives 250 ms (4 FPS) to 25 ms (40 FPS)
- Brightness = `fadeRate ^ distance_from_head` (`fadeRate` 0.88 at the default Trail fade): exponential decay, mapped to atlas level `round((1 − brightness) × (levels − 1))` (`GlyphAtlas::brightnessMap`)
- Speed variation via random pause duration between column cycles
- ~~Density controls column spacing: >100% packs columns tighter than cell width (overlap closes gaps)~~ Superseded 2026-04-07 by the full-screen grid (density = stream count, above)

**Atlas structure:**
- Single color mode: glyphCount × 16 brightness levels
- Rainbow mode: glyphCount × 8 brightness × 12 color variants (HSL hues, S=1.0, L=0.5)
- Rainbow+ mode: glyphCount × 6 brightness × 24 color variants (smoother HSL sweep, S=1.0, L=0.5)
- Neon mode: glyphCount × 6 brightness × 24 color variants (curated hues skipping 20-50° brown zone, yellows L=0.85, rest L=0.75)
- Pre-built brightness map: `m_brightnessMap[distance] → atlas_level` (precomputed, no per-frame math)

**Character sets:**
- Full-width katakana (U+30A2-U+30EF) — requires bundled Noto Sans Mono CJK JP font
- ASCII (A-Z, 0-9)
- Binary (0, 1)
- Digits (0-9)

**Our font:** `resources/screensaver/NotoSansMonoCJKjp.otf` (inside the app since v1.7.0; in `deploy/config/` before) — 23KB subset (only the ~100 characters we use). Created via `pyftsubset` from the full 16MB Noto Sans Mono CJK JP.

### Auto-Rotate & Float Movement Model (2026-04-03)

**Auto-rotate** continuously sweeps the rain direction through 360 degrees. Built on a continuous-angle float movement system:

- `StreamState` has parallel float fields (`headColF`, `headRowF`, `dxF`, `dyF`) alongside integer grid positions
- Per-stream **lerp** bends each stream's direction toward the global angle at a configurable rate
- **Position history ring buffer** (`histCol`/`histRow`, 60 entries per stream) stores actual past head positions — trails render from history, producing visible curves during direction changes
- Grid uses **diagonal-mode sizing** (both axes inflated) so no reinit is needed during rotation
- When auto-rotate is OFF, float fields are exact copies of integers — zero behavioral change from pre-refactor

**Accelerometer** — removed in Session 6. The UCR3's accelerometer is not accessible via IIO sysfs (`remote-core` owns it exclusively). The abstract base class, IIO reader, and desktop mouse simulator were dead code and have been deleted. Auto-rotate is the only active direction animation mode.

**Settings:** Auto-rotate toggle + Rotation speed slider (revolution period) + Trail bend slider (stream direction responsiveness / curve tightness). Direction picker greyed out when auto-rotate is active.

### Glitch Effects (4 types, individually toggleable)

1. **Character swap** — trail chars randomly change to different glyphs
2. **Brightness flash** — random trail chars spike to near-head brightness for 1 frame
3. **Column flash** — entire column goes full brightness for 1-2 frames
4. **Column stutter** — column's head pauses for 2-5 frames (hiccup effect)
5. **Reverse glow** — dim trail chars briefly become brighter than expected

All controlled by `glitchRate` (1-100) — higher = more frequent occurrences.

### Settings Page (`src/qml/settings/settings/ChargingScreen.qml`)

Menu entry: "Screensaver" in Settings (after "User interface"), icon `uc:bolt`.

**Settings order** (an early version of the page; later sessions added rows, for example DPAD interactive and Touch directions, and the Analog and TV Static themes, so this is not the full page today):
1. Theme (Matrix / Starfield / Minimal)
2. Show clock toggle
3. Show battery toggle
4. Battery → "Charging only" sub-toggle (indented, visible when show battery is on)
5. Color presets — two rows: solids (green, blue, red, amber, white, purple) + gradients (Rainbow, Rainbow+, Neon) — Matrix only
6. Characters (Kana / ABC / 01 / 123) — Matrix only
7. Font size slider (10-60) — Matrix only
8. Animation speed slider (10-100) — Matrix only
9. Column density slider (20-500 since Session 5, default 70; scales the stream count, see the simulation model above; the grid is capped at the quint16 vertex limit) — Matrix only
10. Trail length slider (10-100) — Matrix only
11. Trail fade slider (20-100) — Matrix only
12. Auto-rotate toggle — Matrix only
12a. Rotation speed slider (10-100, visible when auto-rotate on) — Matrix only
12b. Trail bend slider (5-100, visible when auto-rotate on) — Matrix only
12c. Direction selector (Down/Up/Left/Right + diagonals, greyed when auto-rotate on) — Matrix only
13. Invert trail toggle — Matrix only
14. Head glow toggle — Matrix only
15. Glitch effect toggle — Matrix only
16. Glitch intensity slider (5-80, visible when glitch on) — Matrix only
17. Column flash sub-toggle (indented) — Matrix only
18. Column stutter sub-toggle (indented) — Matrix only
19. Reverse glow sub-toggle (indented) — Matrix only
20. Tap effects: Scatter burst / Flash shockwave / Character scramble / Stream spawn (4 toggles) — Matrix only
21. Double-tap to close toggle (all themes)
22. Close on wake: four chips, Never / Lifted / Undocked / Always, with a help line for the chosen one (all themes; an on/off toggle up to v1.6.3, chips since v1.6.4, see "2026-11-11 Session"; Lifted since v1.7.0). Below it, since v1.7.0: Buttons pass through, with Power, Back and Home
23. Idle screensaver toggle (all themes)
24. Idle timeout slider (15-55s, visible when idle on) — all themes
25. Run after dismissal while docked slider (5-120 s, default 60, always shown) — all themes

Starfield's own rows, not in the early list above, come between the battery rows and Double-tap to close when Starfield is the theme: Animation speed, Star density, Touchbar (three chips, Speed / Density / Off, with a help line for the chosen one; since v1.6.4, see "2026-11-14 Session"), Star size, Trail length, Star color.

**Scroll-to-focus:** Flickable auto-scrolls to follow DPAD navigation via `ensureVisible()`.

### Config Properties (QSettings-backed)

All stored in `$UC_CONFIG_HOME/config.ini`, at first via the existing `Config` C++ class (`m_settings->setValue()`), now via `ScreensaverConfig` (`src/ui/screensaverconfig.{h,cpp}`), which opens the same file.

| Property | Type | Default | QSettings Key |
|----------|------|---------|---------------|
| chargingTheme | QString | "matrix" | charging/theme |
| chargingShowClock | bool | false | charging/showClock |
| chargingShowBattery | bool | true | charging/showBattery |
| chargingBatteryDockedOnly | bool | true | charging/batteryDockedOnly |
| chargingMatrixColor | QString | "#00ff41" | charging/matrixColor |
| chargingMatrixColorMode | QString | "green" | charging/matrixColorMode | values: green/blue/red/amber/white/purple/rainbow/rainbow_gradient/neon
| chargingMatrixSpeed | int | 50 | charging/matrixSpeed |
| chargingMatrixDensity | int | 70 | charging/matrixDensity |
| chargingMatrixTrail | int | 50 | charging/matrixTrail |
| chargingMatrixFontSize | int | 16 | charging/matrixFontSize |
| chargingMatrixCharset | QString | "ascii" | charging/matrixCharset |
| chargingMatrixGlow | bool | true | charging/matrixGlow |
| chargingMatrixGlitch | bool | true | charging/matrixGlitch |
| chargingMatrixGlitchRate | int | 30 | charging/matrixGlitchRate |
| chargingMatrixGlitchFlash | bool | true | charging/matrixGlitchFlash |
| chargingMatrixGlitchStutter | bool | true | charging/matrixGlitchStutter |
| chargingMatrixGlitchReverse | bool | true | charging/matrixGlitchReverse |
| chargingMatrixFade | int | 60 | charging/matrixFade |
| chargingMatrixDirection | QString | "down" | charging/matrixDirection | values: down/up/left/right + diagonals
| chargingMatrixGravity | bool | false | charging/matrixGravity | auto-rotate toggle
| chargingMatrixAutoRotateSpeed | int | 50 | charging/matrixAutoRotateSpeed | 10-100%, maps to 0.01-0.10 rad/tick
| chargingMatrixAutoRotateBend | int | 50 | charging/matrixAutoRotateBend | 5-100%, maps to 0.02-0.75 lerp rate
| chargingMatrixInvertTrail | bool | false | charging/matrixInvertTrail |
| chargingMatrixTapBurst | bool | true | charging/matrixTapBurst | tap scatter burst toggle
| chargingMatrixTapFlash | bool | true | charging/matrixTapFlash | tap flash shockwave toggle
| chargingMatrixTapScramble | bool | true | charging/matrixTapScramble | tap character scramble toggle
| chargingMatrixTapSpawn | bool | true | charging/matrixTapSpawn | tap stream spawn toggle
| chargingTapToClose | bool | true | charging/tapToClose | double-tap to close (was single-tap)
| closeOnWake ("Close on wake"; up to v1.6.3 a bool: first Config's chargingMotionToClose, from 2026-04-08 (`b09caac`) ScreensaverConfig's `motionToClose`) | int: 0 Never, 1 Undocked, 2 Always | 0 (Never) | charging/motionToClose + charging/closeOnWakeUndockedOnly (v1.6.4; both keys and the rule in `src/ui/screensaverClosePolicy.h`) |
| chargingIdleEnabled | bool | false | charging/idleEnabled |
| chargingIdleTimeout | int | 45 | charging/idleTimeout |
| reopenWhileDockedSec ("Run after dismissal while docked") | int | 60 | charging/reopenWhileDockedSec (slider 5-120 s) |
| starfieldTouchbar ("Touchbar", on Starfield's page) | QString: "speed", "density" or "off"; any other stored value acts as "density" | "density" | charging/starfieldTouchbar (v1.6.4; see "2026-11-14 Session") |
| undockCloseMs ("Undock delay") | int, 500–2000 ms in steps of 250 | 500 | charging/undockCloseMs (v1.6.5; see "2026-11-15 Session 3") |

### Battery Overlay (`src/qml/components/overlays/BatteryOverlay.qml`)

Color-coded by charge level:
- 86-100%: green `#00ff41`
- 61-85%: light green `#7fff00`
- 31-60%: yellow `#ffd700`
- 16-30%: orange `#ff8c00`
- 0-15%: red `#ff3333`

Shows "Fully charged" at 100% when not actively charging.

### Idle Screensaver (`main.qml`)

- Touch detection: `z:9999` MouseArea resets timer on touch (only enabled when timer running and screensaver not showing)
- Hardware button detection: `Connections` to `ui.inputController.keyPressed` resets timer on ANY of the 24 hardware buttons (DPAD, media, colors, volume, power, etc.) — fires at C++ event filter level, independent of QML ButtonNavigation stack
- Power mode detection: timer resets on any NORMAL transition (catches wake-from-sleep)

### Close Performance

- `onOpenedChanged`: sets `isClosing = true` immediately, deactivates theme Loader (kills C++ timer + releases GPU texture)
- Exit animation: 50ms opacity fade
- Dock timing: ~2s appear (hardware detection), ~3s disappear (matches factory: the core's battery report, about every 5 s). Since v1.2.2 the undock close follows "Close on wake": today Undocked, Always and Lifted (v1.7.0) close the screensaver when the charger goes; Never keeps it. Since v1.6.5, with any of the three, a lit or dimmed screensaver doesn't wait for that report: the quick undock check reads `GET /api/system/power/battery` every 250 ms and closes it once the reading has said "off the charger" Undock delay ÷ 250 + 1 times in a row, the first and the last at least the delay apart (see "2026-11-15 Session 3" and "2026-11-19/20 Session")

## Files Modified from Upstream

| File | Changes |
|------|---------|
| `src/config/config.h` | +21 Q_PROPERTY declarations for screensaver settings |
| `src/config/config.cpp` | +21 getter/setter implementations |
| `src/main.cpp` | +`#include "ui/matrixrain.h"` + `qmlRegisterType` + idle timer + touch detector |
| `src/qml/main.qml` | Idle screensaver timer, touch MouseArea, power mode reset, theme loader close logic |
| `src/qml/components/ChargingScreen.qml` | Complete rewrite: theme router, Config bindings, tap-to-close, isClosing |
| `src/qml/settings/Settings.qml` | +1 menu entry ("Screensaver") |
| `resources/qrc/main.qrc` | +6 QML file entries |
| `src/hardware/hardwareController.h/.cpp` | Model-based hardware instantiation |
| `remote-ui.pro` | +`matrixrain.h`/`.cpp`, gravitydirection files |

## Files Created

| File | Purpose |
|------|---------|
| `src/ui/matrixrain.h` | QQuickItem subclass header |
| `src/ui/matrixrain.cpp` | Atlas builder, simulation, QSGNode renderer |
| `src/qml/components/themes/MatrixTheme.qml` | QML wrapper for C++ MatrixRain item + overlays |
| `src/qml/components/themes/StarfieldTheme.qml` | Canvas-based starfield warp |
| `src/qml/components/themes/MinimalTheme.qml` | Digital clock + date |
| `src/ui/rainsimulation.h/.cpp` | Float movement model, position history ring buffer, gravity mode |
| `src/ui/gravitydirection.h/.cpp` | Auto-rotation direction mapper |
| `src/qml/components/themes/MatrixTheme_canvas_backup.qml` | Working Canvas version backup |
| `src/qml/components/overlays/ClockOverlay.qml` | Shared digital clock overlay |
| `src/qml/components/overlays/BatteryOverlay.qml` | Color-coded battery indicator |
| `src/qml/settings/settings/ChargingScreen.qml` | Full settings page |
| `deploy/release.json` | Deployment archive metadata |
| `resources/screensaver/NotoSansMonoCJKjp.otf` | Subsetted CJK font (23KB) |
| `IMPLEMENTATION.md` | This file |

## Build & Deploy

### Cross-compile
```bash
cd "/Users/madalone/_Claude Projects/UC-Remote-UI"
docker run --rm --user=$(id -u):$(id -g) -v "$(pwd)":/sources \
    unfoldedcircle/r2-toolchain-qt-5.15.19-static@sha256:7d8fbf28308bd1c5628921fd79e10fe4cde17bbbea5efd0ec64606782feb271f
```

### Package & Deploy
```bash
cp binaries/linux-arm64/release/remote-ui deploy/bin/
# no config/ folder in the bundle: firmware 2.15.0+ would replace the installed one, and with it every setting
tar -czf matrix-charging-screen.tar.gz -C deploy release.json bin -C ../resources/screensaver NotoSansMonoCJKjp-LICENSE.txt
curl --location "http://${UC3_HOST}/api/system/install/ui?void_warranty=yes" \
    --form "file=@matrix-charging-screen.tar.gz" \
    -u "web-configurator:${UC3_PIN}" --max-time 120
```

### Revert
```bash
curl -X PUT "http://${UC3_HOST}/api/system/install/ui?enable=false" -u "web-configurator:${UC3_PIN}"
```

## Remote Debugging

**No SSH access exists on the UC Remote 3.** The device runs a sandboxed Buildroot Linux (aarch64) with no shell, no `cp`, no `mv` — by design. All debugging is done via REST API and the built-in Logdy web log viewer.

### Logdy Web Log Viewer (firmware ≥ 2.1.0)

Real-time log viewer at `http://${UC3_HOST}/log/`. Disabled by default. Shows logs for remote-core, all integrations, and **custom remote-ui** (i.e., this project's `lcScreensaver` output).

**Enable (one-shot):**
```bash
curl --request PUT "http://${UC3_HOST}/api/system/logs/web" \
    --header 'Content-Type: application/json' \
    --user "web-configurator:${UC3_PIN}" \
    --data '{"enabled": true}'
```

**Enable (persistent across reboots):**
```bash
curl --request PUT "http://${UC3_HOST}/api/system/logs/web" \
    --header 'Content-Type: application/json' \
    --user "web-configurator:${UC3_PIN}" \
    --data '{"enabled": true, "autostart": true}'
```

**⚠️ Resource cost:** Logdy + log processing uses ~170 MB from the custom integration memory pool. Disable when not actively debugging.

### REST Log Endpoints

```bash
# List available log services
curl "http://${UC3_HOST}/api/system/logs/services" -u "web-configurator:${UC3_PIN}"

# Query the custom UI's log: without s= only the core service is returned; p=7 adds info lines (firmware 2.12.0+)
curl "http://${UC3_HOST}/api/system/logs?s=custom-ui&p=7&limit=200" -u "web-configurator:${UC3_PIN}"
```

Log files also downloadable from the web configurator: **Settings → Development → Logs**.

## Known Issues & Open Items

1. ~~**Column density >100% doesn't visually overlap**~~ **FIXED 2026-04-02 (Session 2)** — Density now controls column spacing, not stream count. `m_gridCols = width * density / glyphW`. At >100%, columns are packed tighter than cell width — characters overlap to close gaps. Each stream owns a unique column (no sharing). `setDensity()` now sets `m_needsReinit` for immediate effect. **Superseded 2026-04-07:** the grid covers the whole screen at native glyph spacing and density scales the stream count, `max(cols, rows) × density`; since 2026-11-02 every column and row gets rain even with fewer streams than lanes (2026-11-02 Session section).

2. ~~**Idle timer doesn't catch DPAD presses**~~ **FIXED 2026-04-02 (Session 2)** — Connected to existing `ui.inputController.keyPressed` signal (C++ InputController event filter, fires for all 24 hardware buttons independently of QML ButtonNavigation stack). Research ruled out replacing the timer with system IDLE transition because `remote-core` controls the display backlight and the IDLE transition may coincide with display-off, making the screensaver invisible.

3. ~~**Animation speed slider doesn't work**~~ **FIXED 2026-04-02 (Session 2)** — Timer was hardcoded at 50ms (20 FPS). Speed now controls frame rate: `interval = 50 / speed` clamped to 25-150ms. `setSpeed()` restarts the timer immediately. **Changed since:** the clamp is 25–300 ms (2026-04-13); since v1.6.4 `setSpeed()` restarts the timer only when the running one would fire later than the new interval, otherwise the next tick re-arms at the new speed ("2026-11-12 Session 2", section 3).

4. **Starfield and Minimal themes** still use Canvas (JS) — they're simple enough that GC stutters aren't noticeable, but could be migrated to C++ QQuickItem if needed.

5. **Font subsetting** — the deploy archive extraction API doesn't allow subdirectories in `config/` or the `data/` directory at all. Font must be flat in `config/`.

6. ~~**Unit tests**~~ **DONE 2026-04-02 (Session 3), expanded Sessions 4-5** — 52 C++ QtTest tests + 107 QML tests. ASan + UBSan clean. cpplint clean.

7. ~~**Horizontal rain (axis abstraction)**~~ **DONE Sessions 3-4** — Session 3: 1D travel/spread (4 cardinal). Session 4: full 2D model with `headCol`/`headRow`/`dx`/`dy` (8 directions including diagonal).

8. ~~**Remaining polish**~~ **DONE 2026-04-03 (Session 5)** — Safety valve replaced with proactive diagonal lifecycle (`isStreamOffScreen()` + on-screen travel capping). QML test infrastructure built (107 tests). Settings monolith split into 5 components (1156→133 lines + 5 sub-files). ~~Remote logging access needed for on-device debugging.~~ **RESOLVED** — Use Logdy web log viewer (see Remote Debugging below).

9. ~~**Random chaos events**~~ **DONE 2026-04-03 (Session 5)** — 4 macro event types (Surge, Scramble, Freeze, Scatter) composing existing glitch primitives. Countdown trigger with configurable frequency. Per-type toggles. 15% combined event chance.

10. ~~**Settings UI cleanup**~~ **DONE 2026-04-03 (Session 5)** — 5 helper text lines removed.

## Session 2 Changes (2026-04-02)

| Change | Files | Details |
|--------|-------|---------|
| Column density = spacing | `matrixrain.h`, `matrixrain.cpp` | Density controls column count/spacing, not stream multiplexing. >100% packs tighter, closing gaps. Each stream owns its column permanently. *Superseded 2026-04-07 (full-screen grid, density = stream count) and 2026-11-02 (lanes: a stream changes column when there are fewer streams than columns).* |
| DPAD idle detection | `main.qml` | `Connections` to `ui.inputController.keyPressed` resets idle timer on all 24 hardware buttons |
| Animation speed works | `matrixrain.cpp` | Timer interval derived from speed property (25-150ms). Immediate effect on change. |
| Rainbow+ color mode | `matrixrain.cpp`, `ChargingScreen.qml` | 24 HSL hues (vs 12), S=1.0, L=0.5 — smoother color transitions |
| Neon color mode | `matrixrain.cpp`, `ChargingScreen.qml` | 24 curated neon hues — skips 20-50° brown zone, yellows at L=0.85, rest at L=0.75 |
| Color grid layout | `ChargingScreen.qml` | Split into two rows: 6 solid colors + 3 gradient presets (Rainbow, Rainbow+, Neon) |
| Black screen fix | `matrixrain.cpp` | Wider init stagger (-2×gridRows), deeper respawn headRow (full gridRows), shorter pauses (max ~0.75s). Prevents synchronized column finishing. |
| Density slider to 300% | `matrixrain.cpp`, `ChargingScreen.qml` | Slider range 20-300. Safety cap: `gridCols * gridRows <= 16383` prevents quint16 index overflow at small fonts. |
| Code audit fixes | `matrixrain.h`, `matrixrain.cpp` | (1) Speed clamped to min 0.1 (div-by-zero guard). (2) `initColumns()` early return if atlas not built (glyphW=0 guard). (3) `resolveColor()` handles rainbow_gradient/neon. (4) `setCharset()` now sets `m_needsReinit` (pre-existing bug: stale glyph indices after charset switch). |
| Trail fade slider | `matrixrain.*`, `config.*`, `ChargingScreen.qml` (both), `MatrixTheme.qml` | `fadeRate` property (0.80-0.96, default 0.88). Controls atlas + brightness map decay. Slider 20-100 in settings. |
| ~~Upward toggle~~ → Direction property | same files | ~~`upward` bool~~ replaced by `direction` QString in Session 3. |
| Invert trail toggle | same files | `invertTrail` property. Flips brightness gradient: tail bright, head dim. |
| Display-off pause | `matrixrain.*`, `MatrixTheme.qml`, `ChargingScreen.qml`, `main.qml` | `displayOff` property. Timer stops on IDLE/LOW_POWER, resumes on NORMAL. Zero CPU/GPU when display is off. |
| Named constants | `matrixrain.cpp` | 22 `static constexpr` replacing magic numbers (timer intervals, brightness levels, hue counts, caps, glitch params). |
| Error logging | `matrixrain.cpp`, `logging.h`, `logging.cpp` | `lcScreensaver` category. Warnings for: CJK font load failure, atlas QImage allocation failure, GPU texture creation failure. |

## Session 3 Changes (2026-04-02)

| Change | Files | Details |
|--------|-------|---------|
| Axis abstraction | `matrixrain.h`, `matrixrain.cpp` | `ColumnState` → `StreamState` (spreadIdx, headPos). `m_columns` → `m_streams`. `initColumns()` → `initStreams()`. `m_travelSize`/`m_spreadSize` alias physical grid dimensions based on direction. |
| Direction property | `matrixrain.*`, `config.*`, `ChargingScreen.qml` (both), `MatrixTheme.qml` | `direction` (QString: down/up/left/right) replaces `upward` (bool). Density applied to spread axis. Render maps travel/spread→x/y. `isVertical()`/`isReversed()` helpers. |
| 4-way direction selector | `settings/ChargingScreen.qml` | Upward toggle replaced with Down/Up/Left/Right button row (same style as Theme and Character selectors). |
| Horizontal rain | `matrixrain.cpp` | Left/right directions: travel=cols, spread=rows. Density inflates rows for horizontal, cols for vertical. Vertex cap reduces spread dimension. |
| Unit test suite | `test/matrixrain/` | 32 QtTest tests across 7 categories: trail bounds (4 directions × inverted), brightness map (3 fade rates), distribution param validity, property setter triggers, vertex cap, timer interval, direction switching. |
| Breaking change | `config.h/cpp` | `charging/matrixUpward` (bool) → `charging/matrixDirection` (QString, default "down"). Existing "upward=true" configs become orphaned — users get default "down". |

### Files Created (Session 3)

| File | Purpose |
|------|---------|
| `test/matrixrain/test_matrixrain.cpp` | QtTest suite for MatrixRainItem logic |
| `test/matrixrain/CMakeLists.txt` | CMake build for test (Qt5/Qt6) |
| `test/matrixrain/matrixrain_test.pro` | qmake build for test (macOS native) |

## Session 4 Changes (2026-04-03)

| Change | Files | Details |
|--------|-------|---------|
| 2D movement model | `matrixrain.h`, `matrixrain.cpp` | StreamState: `headCol`/`headRow`/`dx`/`dy` replace 1D `spreadIdx`/`headPos`. `m_travelSize`/`m_spreadSize` removed. Per-cell trail iteration replaces tMin/tMax range. |
| 8-direction support | `matrixrain.cpp`, `ChargingScreen.qml` (settings) | Direction vectors: 4 cardinal + 4 diagonal. Two-row selector in settings. Diagonal: density controls stream count on L-shaped entry edge (top+left for down-right, etc.). |
| Direction glitch (overlay) | `matrixrain.*`, `config.*`, `MatrixTheme.qml`, `ChargingScreen.qml` (both) | `GlitchTrail` struct — short-lived overlay trails spawned from active streams. Original streams unaffected (additive, not destructive). `glitchDirection` toggle + `glitchDirRate` frequency slider + `glitchDirCardinal` toggle. Capped at 200 trails. |
| Hidden messages | same file set | Charset-agnostic ASCII messages embedded in rain. Atlas extended with 37 message glyphs for non-ASCII charsets. Per-cell `m_messageBright` overlay. 4 properties: messages (comma-sep), interval, random, direction (H-LR/RL, V-TB/BT). Surrounding flash + brightness pulse effects (configurable toggles). |
| DPAD navigation | `ChargingScreen.qml` (settings) | All 7 grid selectors (theme, color solids, color gradients, charset, direction×2, message dir) navigable with controller arrows. `cycleOption()` helper + `focus: true` on all RowLayouts. Full KeyNavigation chain updated. |
| Per-property config updates | `ChargingScreen.qml` (component) | `applyConfig()` blast replaced with `setIfExists()` per-handler — each config change sets only its own property. Eliminates redundant atlas rebuilds and UI freezes. |
| Deferred atlas build | `matrixrain.cpp` | Atlas build + stream init moved from `componentComplete()` (main thread) to `updatePaintNode()` (render thread). `m_needsAtlasRebuild` flag. Eliminates UI freeze on screensaver open. |
| Density overlap fix | `matrixrain.cpp` | Uniform spacing: `colSp = width/gridCols`, `rowSp = height/gridRows` for all directions. Diagonal grid inflates both axes with density. |
| Stream keep-alive | `matrixrain.cpp` | Safety valve: if < 33% streams visible, force-respawn non-visible streams. Respawn offset halved. Prevents empty screen. |
| cpplint compliance | `matrixrain.cpp` | All C-style casts → `static_cast`, include order fixed, brace style fixed. 0 cpplint errors. |
| Test suite expansion | `test_matrixrain.cpp` | 44 tests (was 32). New: trailCells2D (8 dirs), offScreenCheck, diagonalStreamDistribution, directionGlitch (overlay model ×4), messageAtlasExtension, messageInjection, messageBrightDecay, messageDirectionValidation. ASan + UBSan clean. |

### New Config Properties (Session 4)

| QSettings Key | Type | Default |
|---|---|---|
| charging/matrixGlitchDirection | bool | true |
| charging/matrixGlitchDirRate | int | 30 |
| charging/matrixGlitchDirCardinal | bool | false |
| charging/matrixMessages | QString | "" |
| charging/matrixMessageInterval | int | 10 |
| charging/matrixMessageRandom | bool | true |
| charging/matrixMessageDirection | QString | "horizontal-lr" |
| charging/matrixMessageFlash | bool | true |
| charging/matrixMessagePulse | bool | true |

## Lessons Learned

- **Half-width vs full-width katakana**: U+FF66 (half-width) characters are naturally tall/narrow. U+30A2 (full-width) are square. Always use full-width for Matrix rain.
- **QFontMetrics on embedded ARM**: `maxWidth()` and `averageCharWidth()` can return unreliable values. Use `fm.height()` for both dimensions (square cells) after creating the font with the correct family and pixel size.
- **Canvas vs QSGNode on ARM**: Canvas has periodic JS GC stutters (~1/sec). QML scene graph Text elements are worse (too many items). C++ QQuickItem with texture atlas is the only stutter-free path.
- **UC Slider component**: `live: false` by default. Must set `live: true` and use `onValueChanged` + `onUserInteractionEnded` (not `onMoved`).
- **UC deploy archive**: `release.json` requires localized maps for `name`/`description` and a struct for `developer`. No subdirectories in `config/`, no `data/` directory.
- **Don't duplicate system settings**: The system's "Display Off" timeout already controls display sleep for all scenarios including charging.
- **Don't cut features**: If something doesn't work, fix it properly. Don't remove it as the "simplest fix."
- **Speed must control frame rate, not just pause duration**: A speed slider that only affects inter-cycle pause is invisible to users. Derive the QTimer interval from the speed property so the actual animation rate changes visibly.
- **Density = column spacing, not stream count**: Packing more streams onto the same column positions creates last-writer-wins artifacts. Instead, density should control column spacing — more density = more column positions packed tighter, eliminating gaps. *(Superseded 2026-04-07: density scales the stream count on a full-screen grid, and a per-cell claim (`cellDrawn`) draws one character per shared cell.)*
- **InputController.keyPressed is the global input hook**: The C++ event filter fires for all 24 hardware buttons before QML ButtonNavigation routing. Use this for global input detection (idle timer reset) instead of trying to intercept at the QML layer.
- **One-stream-per-column needs staggered timing**: When each stream exclusively owns its column, paused streams leave guaranteed dark columns. Compensate with wider init stagger (2× screen height spread), deeper respawn offsets, and shorter pause durations.
- **quint16 index buffer limits vertex count**: `QSGGeometry` uses `indexDataAsUShort()` by default — max 65535 indices = 16383 quads. Cap `gridCols * gridRows` to prevent overflow at extreme density + small font combinations.
- **Neon palette needs curated hues, not uniform HSL**: A uniform HSL sweep produces browns in the 20-50° range even at high lightness. Skip the brown zone entirely and boost yellow lightness independently for true neon vibrancy.
- **Name your constants for shareability**: Magic numbers are fine for a personal project, but `TICK_BASE_MS` is readable by strangers where `50` is not. Use `static constexpr` at file scope.
- **Log failure points for diagnostics**: Silent failures (font load, atlas allocation, texture creation) become "blank screen" bug reports with zero diagnostic info. Use the project's `Q_LOGGING_CATEGORY` pattern.
- **Pause rendering when display is off**: On battery devices, the screensaver timer must stop during IDLE/LOW_POWER. Flow the power state through a dedicated `displayOff` property so the `running` binding is the single source of truth.
- **2D movement model subsumes 1D**: Per-stream `(headCol, headRow, dx, dy)` handles all 8 directions uniformly. Cardinal directions are just the special case where one of dx/dy is 0. No direction-specific branches needed in simulation or rendering — just `headCol += dx; headRow += dy`.
- **Qt5 on macOS needs explicit C++ include path**: With newer macOS SDKs (26+), Qt5's mkspec doesn't find C++ stdlib headers. Add `-isystem $(xcrun --show-sdk-path)/usr/include/c++/v1` to QMAKE_CXXFLAGS.
- **QMap iterates in sorted key order, not insertion order**: Using `std::advance(map.begin(), n)` to pick the nth entry gives sorted-key order, not insertion order. For indexed access, use explicit arrays instead.
- **Atlas extension for message glyphs**: Append ASCII glyphs to the atlas width for non-ASCII charsets. Compute `totalGlyphs` before creating the QImage so all UV coordinates use the correct atlas width. Main charset glyph count (`m_glyphCount`) stays unchanged for random char selection — message glyphs live at indices `>= m_messageGlyphOffset`.
- **DPAD grid selector pattern**: `RowLayout` + `Keys.onLeftPressed/onRightPressed` + a `cycleOption()` helper that finds the current value in an options array and sets the next/previous. `focus: true` required on the RowLayout or it can't receive active focus. No per-item focus needed — existing visual bindings handle highlighting.
- **Deferred atlas build order matters**: `updatePaintNode()` guards like `if (m_glyphCount <= 0) return nullptr` must come AFTER the deferred build, not before — otherwise the build never runs because glyphCount is 0 until the atlas is built.
- **applyConfig blast causes cascading rebuilds**: Setting ALL properties on every config change means expensive setters (charset, fontSize, colorMode) re-run even when unchanged. Replace with per-handler direct property setting — each signal handler sets only the property that changed.
- **Glitch effects should be overlays, not redirections**: Changing a stream's direction temporarily empties the screen (stream leaves its lane). Instead, spawn short-lived overlay trails from points in active streams — the original stream continues uninterrupted, rain density stays constant.
- **Don't fight the system's power management**: The UC Remote's display timeout controls sleep. The screensaver should respect it, not try to keep the display on. Let users configure their display timeout in system settings.
- **No SSH on UC Remote 3**: The device has no SSH daemon and no shell access — the Buildroot image is fully locked down. Don't waste time looking for hidden developer modes. Use the Logdy web viewer (`/api/system/logs/web`) for real-time log tailing and the REST log endpoints for programmatic access. The deploy-via-curl + Logdy combo is the full dev loop.
- **Diagonal streams need offset capped by on-screen travel**: A diagonal stream entering near the far corner of the L-shaped edge crosses only 3-5 cells on screen. Using `travelDim / 2` as the respawn offset range means it's invisible for 15+ ticks but visible for only 3-5. Cap offset by `onScreenTravel / 2` (computed from the specific entry point) instead — requires selecting the entry position BEFORE computing the offset.
- **Chaos events compose existing primitives**: Macro glitch bursts don't need new render code. Setting `flashFrames` on all streams = Surge. Setting `stutterFrames` on all = Freeze. Randomizing half the grid = Scramble. Bulk-spawning `GlitchTrail` overlays = Scatter. The render pipeline already handles all of these per-stream/per-trail.
- **Set frequency before enabling chaos**: `setGlitchChaos(true)` initializes the countdown timer using `m_glitchChaosFrequency`. If frequency is still at the default when chaos is enabled, the timer uses the wrong interval. Always set frequency before the enable toggle.
- **Inline QML components for settings splits**: Extract sections into separate `.qml` files instantiated directly in the parent `ColumnLayout` (NOT via `Loader`). Each component gets `required property Item settingsPage` and exposes `firstFocusItem` / `lastFocusItem` aliases. Parent wires cross-boundary `KeyNavigation` via `Qt.binding()` in `Component.onCompleted`. `mapToItem()` traverses the visual tree across file boundaries, so `ensureVisible()` works unchanged.
- **Qt5 QML test paths with spaces**: `DEFINES += QUICK_TEST_SOURCE_DIR=\\\"$$PWD\\\"` breaks when the path contains spaces. Use `write_file()` to generate a header instead. The `#define` must precede `#include <QtQuickTest>` or the test runner defaults to the build directory.

## Session 5 Changes (2026-04-03)

| Change | Files | Details |
|--------|-------|---------|
| Helper text removal | settings `ChargingScreen.qml` | 5 descriptive `Text{}` blocks removed. |
| Safety valve → proactive lifecycle | `matrixrain.*` | `isStreamOffScreen()` helper. Diagonal respawn offset capped by `onScreenTravel/2`. Safety valve deleted. |
| Chaos events | all layers | 4 event types (Surge/Scramble/Freeze/Scatter). Per-type toggles. Intensity slider. Independent scatter timer with own frequency + trail length sliders. 15% combined event chance for Surge/Scramble/Freeze. |
| Chaos tuning | `rainsimulation.cpp` | Durations 2-3x longer. Min interval 50 ticks (~2.5s). Scramble 100% grid + flash. Scatter 50-100 trails. |
| Direction glitch length | all layers | `glitchDirLength` property (3-30). Slider in settings. Replaces hardcoded 3-7 range. |
| Random glitch color | all layers | `glitchRandomColor` toggle. Direction glitch trails get random hue instead of parent's. |
| Golden ratio color distribution | `rainsimulation.cpp` | Adjacent streams get maximally spread hues. Colors persist across respawn. *2026-11-02: in cardinal rain with gravity off and Color layers off, the hue belongs to the lane, `goldenHue(lane + lap × lanes)` (the hue the old one-stream-per-column layout gave that column and rank). A stream that keeps its lane keeps its colour; with fewer streams than lanes a stream takes its new lane's colour at every respawn.* |
| Density slider max 500 | `MatrixAppearance.qml` | Raised from 300 to 500 for more overlap at small fonts. |
| DPAD nav fix | settings components, `ChargingScreen.qml` | Declarative `navUpTarget`/`navDownTarget` properties. Correct nav order (Clock→Battery→Theme→Colors). |
| Frozen screensaver fix | `matrixrain.h` | `m_running` default `false` so QML `setRunning(true)` starts timer. |
| Swap-remove optimization | `rainsimulation.cpp` → `glitchengine.cpp` | GlitchTrail removal O(n) → O(1). |
| RNG out of render | `rainsimulation.*` → `glitchengine.*` | Glitch brightness precomputed in simulation via `m_glitchBright[]`. Zero RNG in `updatePaintNode`. |
| advanceSimulation split | `rainsimulation.cpp` | Extracted `advanceChaos()`, `advanceTrails()`, `precomputeBrightness()` into focused methods. |
| Thread safety comment | `matrixrain.h` | Documented Qt5 sync-point guarantee. |
| Debug asserts | `glitchengine.cpp`, `matrixrain.cpp` | `Q_ASSERT` on grid/UV index bounds. Release `continue` safety kept. |
| God class split | `glyphatlas.*`, `rainsimulation.*`, `matrixrain.*` | 1466-line MatrixRainItem → 4 classes. GlyphAtlas (265 lines): atlas, UVs, fonts. RainSimulation (561 lines): streams, grid, messages. GlitchEngine (426 lines): glitch trails, chaos, brightness. MatrixRainItem (552 lines): Q_PROPERTYs, QSG render, timer. |
| Inline forwarding setters | `matrixrain.h` | 26 trivial setters moved from .cpp to inline one-liners in header. |
| Config charging macros | `config_macros.h`, `config.h`, `config.cpp` | `CFG_BOOL`/`CFG_INT`/`CFG_STRING` macros. 44 charging getter/setter implementations (370 lines) eliminated from config.cpp. Defaults reference table in config.h. |
| cpplint clean | all new files | Zero cpplint errors across glyphatlas, rainsimulation, glitchengine, matrixrain, config_macros. |
| Settings QML split | `ChargingScreen.qml`, `chargingscreen/*.qml`, `main.qrc` | 1156→133 lines + 5 components. Declarative cross-boundary DPAD nav. `objectName` on all controls. |
| QML unit tests | `test/qml/` (8 files) | MockConfig (45 Q_PROPERTYs), 5 test suites. 107 tests. |
| Integration tests | `test/integration/` (4 files) | Real MatrixRainItem in QQuickView. Lifecycle, all directions/charsets/color modes, rapid property toggles, extreme density, chaos stress. 16 tests. |
| C++ test expansion | `test_matrixrain.cpp` | +8 tests (isStreamOffScreen, diagonalRespawnOffset, 6 chaos events). Total: 52. |

**Test totals: 52 C++ unit + 107 QML unit + 16 integration = 175 tests.**

### New Config Properties (Session 5)

| QSettings Key | Type | Default |
|---|---|---|
| charging/matrixGlitchChaos | bool | false |
| charging/matrixGlitchChaosFrequency | int | 50 |
| charging/matrixGlitchChaosSurge | bool | true |
| charging/matrixGlitchChaosScramble | bool | true |
| charging/matrixGlitchChaosFreeze | bool | true |
| charging/matrixGlitchChaosScatter | bool | true |
| charging/matrixGlitchChaosIntensity | int | 50 |
| charging/matrixGlitchChaosScatterRate | int | 50 |
| charging/matrixGlitchChaosScatterLength | int | 8 |
| charging/matrixGlitchDirLength | int | 5 |
| charging/matrixGlitchRandomColor | bool | false |

### Files Created (Session 5)

| File | Purpose |
|------|---------|
| `src/ui/glyphatlas.h` + `.cpp` | Atlas building, UV lookup, fonts, brightness map (265 lines) |
| `src/ui/rainsimulation.h` + `.cpp` | Streams, grid, spawning, messages (561 lines) |
| `src/ui/glitchengine.h` + `.cpp` | Glitch trails, chaos events, brightness precomputation (426 lines) |
| `src/config/config_macros.h` | CFG_BOOL/INT/STRING macros for QSettings properties (20 lines) |
| `src/qml/settings/settings/chargingscreen/*.qml` | 5 settings sub-components |
| `test/qml/*` | MockConfig, MockHaptic, harness, 5 QML test suites |
| `test/integration/*` | Integration test harness, 2 QML test suites |

## Session 6 Changes (2026-04-03)

**Theme:** Interactive screensaver — DPAD direction control, tap effects, per-direction glitch toggles.

| Change | Files | Details |
|--------|-------|---------|
| Double-tap to close | `ChargingScreen.qml`, `GeneralBehavior.qml` | Single tap → corruption burst effect. Double tap (300ms window) → dismiss. Timer-gated pattern avoids Qt `onDoubleClicked` race. `closePolicy` always `NoAutoClose`. Label updated to "Double-tap to close". |
| Interactive DPAD | `matrixrain.h/.cpp`, `MatrixTheme.qml`, `ChargingScreen.qml` | `Q_INVOKABLE interactiveInput(action)`. DPAD arrows change rain direction smoothly via gravity mode lerp (bypasses `setGravityMode()` to avoid auto-rotate conflict — calls `m_sim.setGravityMode()` directly). Enter triggers chaos burst. Transient — reverts on close/reopen. |
| Corruption burst (tap effects) | `matrixrain.cpp`, `ChargingScreen.qml`, `config.h`, `MatrixEffects.qml` | 4 independently toggleable effects at touch point: (1) Scatter burst — 20-34 glitch trails explode outward. (2) Flash shockwave — nearby streams flash bright, closer=longer. (3) Character scramble — cells randomized in radius. (4) Stream spawn — 4-7 new streams from tap. Each has its own Config toggle. |
| Per-direction glitch toggles | `config.h`, `glitchengine.h/.cpp`, `rainsimulation.h`, `matrixrain.h`, `MatrixTheme.qml`, `ChargingScreen.qml`, `MatrixEffects.qml` | `glitchDirCardinal` bool replaced with `glitchDirMask` int (8-bit bitmask). 8 individual direction toggles in settings (2 rows: cardinal + diagonal). Scatter trails NOT filtered by mask (independent chaos effect). |
| Glitch trail fade | same property chain | `glitchDirFade` (0-100, default 20). Controls extra trail lifetime. 20 maps to 4 extra frames (matches old hardcoded value). |
| Glitch trail speed | same property chain + `glitchengine.cpp` | `glitchDirSpeed` (10-100, default 50). Tick-skip in `advanceTrails()`: speed 100 = every tick, 50 = every 2, 10 = every 10. `framesLeft` always decrements (trails expire on time); only spatial advancement is skipped. |
| Accelerometer removal | `accelerometer.h/.cpp`, `accelerometerIIO.h/.cpp`, `accelerometerMouse.h/.cpp`, `hardwareController.h/.cpp`, `matrixrain.cpp`, `gravitydirection.h/.cpp`, `logging.h/.cpp`, `remote-ui.pro`, `matrixrain_test.pro` | Dead code removed. UCR3 accelerometer not accessible via IIO sysfs. `setGravityMode()` simplified to direct auto-rotate start/stop. `updateFromGravity()` slot removed from GravityDirection. `lcHwAccel` logging category removed. 6 source files deleted. |
| ButtonNavigation restructure | `ChargingScreen.qml` | 25 button handlers split into 3 categories: BACK/HOME → close (gated by `chargingTapToClose`), DPAD → interactive input (unconditional), others → close (gated). |
| Test updates | `test_matrixrain.cpp` | +7 new tests: interactiveInputDirection, interactiveInputChaos, interactiveInputCleanup, directionGlitchMask, directionGlitchMaskCardinal, directionGlitchFade, directionGlitchSpeed. Updated: directionGlitchCardinal (uses mask 0x0F), gravityDirectionDeadZone → gravityDirectionAutoRotate. **Total: 64 C++ tests.** |

### New Config Properties (Session 6)

| QSettings Key | Type | Default | Notes |
|---|---|---|---|
| charging/matrixGlitchDirMask | int | 255 | 8-bit bitmask (replaces matrixGlitchDirCardinal) |
| charging/matrixGlitchDirFade | int | 20 | Trail extra lifetime (0-100 → 0-20 frames) |
| charging/matrixGlitchDirSpeed | int | 50 | Trail animation speed (10-100) |
| charging/matrixTapBurst | bool | true | Tap: scatter burst trails |
| charging/matrixTapFlash | bool | true | Tap: flash shockwave |
| charging/matrixTapScramble | bool | true | Tap: character scramble |
| charging/matrixTapSpawn | bool | true | Tap: stream spawn |

### Removed Config Properties (Session 6)

| QSettings Key | Replaced By |
|---|---|
| charging/matrixGlitchDirCardinal | charging/matrixGlitchDirMask (0x0F = cardinal only) |

### Files Deleted (Session 6)

| File | Reason |
|------|--------|
| `src/hardware/accelerometer.h/.cpp` | Dead code — UCR3 accelerometer inaccessible |
| `src/hardware/ucr3/accelerometerIIO.h/.cpp` | Dead code — IIO sysfs not exposed |
| `src/hardware/dev/accelerometerMouse.h/.cpp` | Dead code — desktop dev tool for dead feature |

### Lessons Learned (Session 6)

- **Bypass your own property setter when you need raw control**: `MatrixRainItem::setGravityMode()` starts auto-rotation, which fights with DPAD input. `interactiveInput()` calls `m_sim.setGravityMode()` directly on the simulation to enable float lerp without starting the competing timer.
- **Gravity mode infrastructure has value beyond gravity**: Per-stream float lerp + position history ring buffer enables smooth interactive direction changes. Without it, `setDirection()` triggers a full grid reinit (visual reset). The "gravity" name is misleading — it's really "smooth direction transition mode."
- **Timer-gated double-tap beats `onDoubleClicked`**: Qt5's `MouseArea.onDoubleClicked` fires `onClicked` first for the first tap. A 300ms Timer pattern lets single-tap trigger effects and double-tap close, with no race condition.
- **Pass toggle flags in the action string**: When a C++ method needs runtime toggle state that's in QSettings (not C++ properties), passing "tap:x,y,1,0,1,1" is simpler than threading 4 more properties through the full QML→C++ chain. The flags only matter at the moment of the tap.
- **Delete dead code, don't leave it "for the future"**: The accelerometer abstract base + IIO reader + mouse simulator were built for a feature that doesn't work. Removing them simplified `setGravityMode()`, `setRunning()`, `setDisplayOff()`, and the build. If UCR4 exposes accel, the 30 lines of reconnection code are trivial to recreate.

## Session 6 Bug Fixes (2026-04-03, post-deploy)

| Change | Files | Details |
|--------|-------|---------|
| Hidden messages render fix | `matrixrain.cpp` | Messages were only visible where stream trails overlapped — dark gaps showed nothing. Added independent message render pass: any cell with `messageBright > 0` draws regardless of stream coverage. |
| Message char preservation | `rainsimulation.cpp` | Stream heads and glitch mutations were overwriting message characters in `charGrid` every tick. Now skip cells where `messageBright > 0`. |
| Message character spacing | `rainsimulation.cpp` | At high density, column spacing < glyph width caused stacked letters. Characters now spaced by `round(glyphW / colSp)` columns. Stores `m_screenW`/`m_screenH` from `initStreams` for the calculation. |
| Message random color | `rainsimulation.cpp/.h`, `matrixrain.cpp` | Each message injection picks a random color variant. New `m_messageColor` parallel vector stores per-cell color. Message render pass uses it. |
| "Rain" message direction | `rainsimulation.cpp`, `MatrixEffects.qml` | New "stream" direction: messages flow with the current rain direction (vertical when rain goes down, horizontal when left/right). |
| Battery overlay dock update | `ChargingScreen.qml` | `Battery.onPowerSupplyChanged` handler re-evaluates battery visibility. Previously only ran on popup open. |
| Tap message effect | `matrixrain.cpp`, `config.h`, `ChargingScreen.qml`, `MatrixEffects.qml` | 5th tap toggle: "Show message" injects a random hidden message centered at tap point with random color. |
| GPU texture leak fix | `matrixrain.cpp` | `clearAtlasImage()` now called on GPU texture creation failure (was leaking CPU-side QImage). |
| Atlas guard in interactiveInput | `matrixrain.cpp` | Early return if `glyphCount <= 0` — prevents degenerate distribution when atlas isn't built. |
| BrightnessMap cache in render loop | `matrixrain.cpp` | Cached `brightnessMap()` reference + size + levels before the hot loop. Avoids repeated getter calls per cell on ARM. |
| MultiPointTouchArea revert | `main.qml` | `MultiPointTouchArea` consumed all touch events, making homescreen unresponsive. Reverted to original `MouseArea` with `mouse.accepted = false`. |

### New Config Properties (Session 6 bug fixes)

| QSettings Key | Type | Default |
|---|---|---|
| charging/matrixTapMessage | bool | true |

### Lessons Learned (Session 6 bug fixes)

- **Render pass must cover all visible cells, not just stream trails**: The Matrix rain renderer only drew cells belonging to active stream trails. Message characters in dark gaps between streams existed in `charGrid` but were never rendered. A dedicated message render pass is necessary.
- **Protect charGrid from overwrites during message display**: Stream heads, glitch mutations, and trail advancement all write to `charGrid`. Any cell with `messageBright > 0` must be skipped to preserve readable message text.
- **MultiPointTouchArea consumes events**: Unlike `MouseArea` with `mouse.accepted = false`, Qt5's `MultiPointTouchArea` at high z-order will consume ALL touch events. It's not transparent. Stick with `MouseArea` for passthrough detection.
- **`ceil` vs `round` for character spacing**: `ceil(glyphW / colSp)` over-spaces at moderate densities (e.g., ceil(1.2) = 2 when 1 is fine). `round` gives tighter spacing that only increases when columns genuinely overlap.

## Session 7 Changes (2026-04-03)

**Theme:** Tight character spacing — rain streams and messages with characters visually touching.

| Change | Files | Details |
|--------|-------|---------|
| Pixel-positioned message overlay | `rainsimulation.h/.cpp`, `matrixrain.cpp` | New `MessageCell` struct with `px, py, glyphIdx, bright, colorVariant`. Messages render at computed pixel positions independent of the rain grid. `m_messageOverlay` vector in RainSimulation. Grid-based `m_messageBright` retained for overwrite protection (negative sentinel = overlay-rendered cell, positive = flash glow cell) and surrounding flash effect. Both timed and tap messages use the overlay. |
| Tight grid sizing | `rainsimulation.cpp`, `glyphatlas.h/.cpp` | Grid dimensions computed from `charStepW`/`charStepH` (`fontSize * 0.85`) instead of `glyphW`/`glyphH` (`fm.height()`). `fm.height()` includes ascent + descent + leading — significantly larger than visible character ink. Tighter grid means rain characters overlap at transparent atlas padding and visually touch. |
| ASCII message step | `glyphatlas.h/.cpp` | New `messageStepW` (`fontSize * 0.55`) for ASCII message characters. Monospace ASCII advance width is roughly half the em-square. Timed messages and tap messages both use this for horizontal spacing. |
| Message overwrite protection | `rainsimulation.cpp` | `m_messageBright` uses negative values for overlay-rendered cells (decays toward 0). Stream head and glitch mutation overwrite checks changed from `<= 0` to `== 0` so both positive (flash) and negative (overlay) values protect grid cells. |
| Config macros header | `config_macros.h` | `CFG_BOOL`, `CFG_INT`, `CFG_STRING` macros for QSettings property boilerplate. |

### Architecture: Message Rendering Pipeline

Messages now have a dual rendering path:

1. **Grid-based flash glow** — `m_messageBright > 0` on grid cells near message characters. Rendered at grid positions (`c * colSp, r * rowSp`). Brightens nearby rain stream characters. Stays coarse (grid-aligned).

2. **Pixel-positioned overlay** — `m_messageOverlay` vector of `MessageCell` structs. Rendered at exact pixel positions with `charStep`/`messageStepW` spacing. Characters touch regardless of rain grid density. Rendered after grid pass (draws on top).

Grid cells under overlay characters are marked with `m_messageBright < 0` (negative sentinel). These are:
- Protected from stream head / glitch mutation overwriting (same as positive values)
- Skipped by the grid-based message render pass (only positive values render)
- Decayed toward 0 by incrementing (opposite of positive decrement)

### GlyphAtlas Spacing Metrics

| Metric | Value | Purpose |
|--------|-------|---------|
| `glyphW` / `glyphH` | `fm.height()` | Atlas cell size (quad rendering dimensions) |
| `charStepW` / `charStepH` | `fontSize * 0.85` | Grid cell spacing (rain density). Tighter than glyphW — quads overlap at transparent padding, characters visually touch. |
| `messageStepW` | `fontSize * 0.55` | ASCII message horizontal spacing. Monospace half-width characters touching. |

### Lessons Learned (Session 7)

- **`fm.height()` is line height, not character height**: `QFontMetrics::height()` = ascent + descent + leading. The leading (inter-line spacing) creates visible gaps when used for grid cell sizing. For touching characters, the step must be smaller than the cell.
- **ARM font metrics are unreliable for advance widths**: `fm.horizontalAdvance()`, `fm.maxWidth()`, and `fm.averageCharWidth()` return incorrect values on the ARM cross-compilation toolchain (Qt 5.15.8 static). Use `fontSize`-based fractions instead: `0.85` for CJK full-width, `0.55` for ASCII monospace.
- **Overlapping atlas quads are safe with alpha**: When grid spacing < glyph cell size, quads overlap. The atlas background is transparent (`Format_ARGB32_Premultiplied`), so overlapping transparent padding doesn't affect adjacent character ink. `QSGTextureMaterial` alpha blending handles this correctly.
- **Messages need their own coordinate space**: Grid-snapped message characters inherit the rain's column/row spacing, which is tuned for visual rain density (sparse). Messages need pixel-precise positioning with font-metric-based spacing to be readable. The overlay approach decouples message layout from rain grid layout.
- **Negative sentinel in shared arrays avoids parallel tracking**: Instead of a separate `m_messageIsOverlay` bool vector, using negative values in `m_messageBright` distinguishes overlay cells from flash cells. Both protect against overwriting, both decay toward 0, and the sign determines render path.

## Session 8 Changes (2026-04-03)

**Theme:** Tap randomization, subliminal messages, interactive enter button, diagonal remote keys, idle timer fix.

| Change | Files | Details |
|--------|-------|---------|
| Tap effect randomization | `config.h`, `ChargingScreen.qml`, `matrixrain.cpp`, `MatrixEffects.qml` | New `tapRandomize` toggle + `tapRandomizeChance` slider (10-90%). When on, each enabled tap effect gets independent coin flip per tap at configured probability. Guaranteed minimum 1 effect fires (random pick from enabled set). Flag appended as `,R{chance}` to tap action string; parsed in C++ `interactiveInput()`. |
| Subliminal messages | `config.h`, `rainsimulation.h/.cpp`, `matrixrain.h`, `MatrixTheme.qml`, `ChargingScreen.qml`, `MatrixEffects.qml` | Two injection modes: **in-stream** (message chars replace trail chars in active streams, reading vertically) and **overlay spanning** (pixel-positioned word aligned to stream row using `messageStepW`). Flash mode = full brightness for duration; blend mode = inherit stream brightness gradient. Master toggle + 3 sub-toggles (stream/overlay/flash) + 2 sliders (interval 1-30s, duration 2-40 ticks). Shares message list with hidden messages. |
| SubliminalCell struct | `rainsimulation.h` | `{col, row, framesLeft}` tracks in-stream subliminal chars for cleanup. `isSubliminalCell()` linear scan protects against glitch/stream overwriting. Cleanup: on expiry, writes random char back + clears `messageBright`. |
| Enter button 3-way input | `ChargingScreen.qml`, `matrixrain.cpp`, `matrixrain.h` | Single tap (300ms timer) = chaos burst. Hold (500ms) = slow rain to 25% speed, release restores. Double-tap = restore direction override + speed + auto-rotate state. `enterPressed` bool filters autoRepeat key events. `m_slowOverride` and `m_autoRotateWasActive` track transient state. |
| Diagonal remote keys | `ChargingScreen.qml`, `matrixrain.cpp` | VOL+/VOL-/CH+/CH- mapped to up-left/down-left/up-right/down-right diagonal directions. 4 new direction strings in `interactiveInput()` condition + 4 button handler changes. |
| No-reinit interactive direction | `matrixrain.cpp` | Interactive DPAD direction changes no longer trigger `initStreams()`. Gravity lerp works on any grid; reinit only needed for auto-rotate's full-angle sweep. Fixes empty screen at small font sizes (streams respawn far off-screen after reinit on large grids). |
| Idle timer touch fix | `inputController.h/.cpp`, `main.qml` | New `touchDetected()` signal emitted from C++ `eventFilter()` on `TouchBegin`/`MouseButtonPress`. Connected in main.qml to reset idle timer — reliable over Flickables (bypasses the Qt 5.15 `mouse.accepted = false` quirk). |

### New Config Properties (Session 8)

| QSettings Key | Type | Default | Notes |
|---|---|---|---|
| charging/matrixTapRandomize | bool | false | Randomize which tap effects fire |
| charging/matrixTapRandomizeChance | int | 50 | Probability per effect (10-90%) |
| charging/matrixSubliminal | bool | false | Master subliminal toggle |
| charging/matrixSubliminalInterval | int | 5 | Seconds between injections |
| charging/matrixSubliminalDuration | int | 8 | Ticks visible |
| charging/matrixSubliminalStream | bool | true | In-stream injection mode |
| charging/matrixSubliminalOverlay | bool | true | Overlay spanning mode |
| charging/matrixSubliminalFlash | bool | false | Flash vs blend brightness |

### Interactive Button Map (Session 8)

| Button | Action |
|--------|--------|
| DPAD arrows | Cardinal direction (up/down/left/right) |
| VOL+ | Diagonal up-left |
| VOL- | Diagonal down-left |
| CH+ | Diagonal up-right |
| CH- | Diagonal down-right |
| Enter (tap) | Chaos burst |
| Enter (hold 500ms) | Slow rain to 25%, release restores |
| Enter (double-tap) | Restore direction + speed + auto-rotate |
| BACK / HOME | Close screensaver |

### Lessons Learned (Session 8)

- **AutoRepeat key events break timer-based input disambiguation**: Qt fires repeated `KeyPress` events while a button is held. Without filtering, the second autoRepeat press triggers the double-tap detector. Track physical press state with a boolean set on first press, cleared on release.
- **Don't reinit the grid for interactive direction changes**: `initStreams()` respawns all streams with stagger offsets proportional to grid size. At small font sizes (large grids), streams start far off-screen and take many seconds to appear. The gravity float lerp works on any grid — reinit is only needed for auto-rotate which must support all angles.
- **Save and restore transient state explicitly**: Interactive overrides (DPAD direction, speed slowdown) are transient. The restore action must know what was active before the override — was auto-rotate running? Store `m_autoRotateWasActive` on first override, restore on double-tap.
- **C++ event filter is the reliable touch detection path**: QML's `MouseArea` with `mouse.accepted = false` is unreliable over Flickables in Qt 5.15. The `InputController::eventFilter()` already catches `TouchBegin`/`MouseButtonPress` — adding a `touchDetected()` signal and connecting it in QML is the reliable alternative.
- **ARM font metrics (`horizontalAdvance`, `maxWidth`) return wrong values**: Attempted to use `fm.horizontalAdvance()` for precise character spacing. The ARM cross-compilation toolchain returns values larger than the em-square. Reverted to `fontSize`-based fractions: `0.85` for grid sizing, `0.55` for ASCII message step.

## Session 8 Audit Fixes (2026-04-03)

| Change | Files | Details |
|--------|-------|---------|
| Clear transient state on stop | `matrixrain.cpp` | `setRunning(false)` now clears `m_autoRotateWasActive`, `m_subliminalCells`. Prevents stale state carry-over between screensaver sessions. |
| Cap overlay/subliminal vectors | `rainsimulation.cpp`, `matrixrain.cpp` | `MAX_MSG_OVERLAY = 500`, `MAX_SUBLIMINAL_CELLS = 60`. Guards at all append sites prevent unbounded growth that could exceed quint16 vertex buffer. |
| QSet for subliminal lookup | `rainsimulation.h/.cpp` | `m_subliminalSet` (keyed on `col * gridRows + row`) replaces O(n) linear scan in `isSubliminalCell()` with O(1) hash lookup. Maintained in parallel with `m_subliminalCells` vector (insert on append, remove on decay, clear on init). |
| Named constants | `glyphatlas.cpp`, `matrixrain.cpp`, `ChargingScreen.qml` | `GRID_STEP_RATIO` (0.85), `MESSAGE_STEP_RATIO` (0.55), `SLOW_FACTOR` (0.25), `doubleTapMs` (300), `holdThresholdMs` (500). Replaces bare magic numbers. |
| Enter button state machine | `ChargingScreen.qml` | `enterState: "idle" | "pressed" | "held"` replaces two booleans (`enterPressed` + `enterHeld`). Cleaner transitions — single property drives all press/release/hold logic. |

### Audit Grade: B+ → A-

Remaining for A: Session 8 test coverage (tap randomize, subliminal injection, enter state machine, diagonal directions) + RainSimulation class split (message/subliminal logic → MessageEngine).

## Session 9 Changes (2026-04-03)

**Theme:** MessageEngine extraction, SimContext struct, A+ test coverage, QML state machine tests.

### MessageEngine Class Split

Extracted message + subliminal logic from `RainSimulation` into `MessageEngine`, parallel to the existing `GlitchEngine` extraction. RainSimulation was becoming a god class (270 lines header, 630+ lines impl).

| Component | Moved to MessageEngine | Stays in RainSimulation |
|-----------|----------------------|------------------------|
| Data | `m_messageBright`, `m_messageColor`, `m_messageOverlay`, `m_subliminalCells`, `m_subliminalSet`, `m_messageList`, tick counters | `m_streams`, `m_charGrid`, `m_gridCols/Rows`, `m_screenW/H`, `m_rng`, direction state |
| Methods | `injectMessage()`, `injectSubliminalStream()`, `injectSubliminalOverlay()`, `advanceInjection()`, `advanceDecay()`, `isSubliminalCell()` | `initStreams()`, `advanceSimulation()`, `spawnStream()`, `isStreamOffScreen()` |
| Config | 12 message/subliminal properties (getters + setters) | speed, density, trailLength, glow, charset, invertTrail, direction |

RainSimulation forwards message/subliminal getters and setters to `m_message`. MatrixRainItem forwarding chain unchanged: `MatrixRainItem → RainSimulation → MessageEngine`.

**Line count:** `rainsimulation.h` 270→211 (-59), `.cpp` 667→325 (-342). New `messageengine.h` 126 lines, `.cpp` 296 lines.

### SimContext Struct

New `simcontext.h` groups the 4 parameters passed to every engine method:

```cpp
struct SimContext {
    QVector<int> &charGrid;
    const int gridCols;
    const int gridRows;
    std::mt19937 &rng;
};
```

Applied to both engines. Stack-allocated per `advanceSimulation()` call. Reference members tie lifetime to one frame (synchronous use only — safe per Qt's render thread contract).

| Engine | Method | Before | After |
|--------|--------|--------|-------|
| GlitchEngine | `advanceChaos` | 7 params | 4 params |
| GlitchEngine | `advanceTrails` | 5 params | 2 params |
| GlitchEngine | `precomputeBrightness` | 7 params | 5 params |
| GlitchEngine | `processStreamGlitches` | 7 params | 4 params |
| MessageEngine | `advanceInjection` | 12 params | 9 params |
| MessageEngine | `injectMessage` | 11 params | 8 params |
| MessageEngine | `injectSubliminalStream` | 7 params | 4 params |
| MessageEngine | `injectSubliminalOverlay` | 9 params | 6 params |
| MessageEngine | `advanceDecay` | 4 params | 2 params |

`isSubliminalCell(col, row, gridRows)` unchanged — lightweight QSet lookup, SimContext overkill.

### Quality Fixes

| Fix | Details |
|-----|---------|
| `MessageCell.bright` → `MessageCell.framesLeft` | Consistent with `SubliminalCell.framesLeft` and `GlitchTrail.framesLeft` |
| Dead `perpScreen` removed | Computed then `Q_UNUSED`'d in `injectMessage` |
| TICK_*_MS duplication eliminated | `timerMs` computed in `rainsimulation.cpp`, passed to `advanceInjection` (was duplicated in messageengine.cpp) |
| 4 members moved to private | `m_messageColor`, `m_messageTickCounter`, `m_nextMessageIndex`, `m_subliminalTickCounter` — zero external access confirmed by grep |
| 3 tautology tests rewritten | `tapRandomizeStatistical` (was testing RNG not feature), `tapRandomizeGuaranteedMinimum` (was reimplementing logic), `tapRandomizeRFlagParsing` (was `QVERIFY(true)`) |
| 3 weak tests strengthened | `subliminalStreamMessageBrightProtection` (+precondition), `interactiveInputSlowHold` (exact interval), `interactiveInputRestoreWithAutoRotate` (real auto-rotate path) |
| Intermittent test fix | Subliminal injection tests use 5-attempt retry loop (short message "A", 20 ticks/attempt) — eliminates RNG-dependent stream history flakiness |
| `messageInjection` test fix | Changed from fragile `charGrid >= offset && messageBright > 0` to `!messageOverlay.isEmpty()` — old condition relied on random glyph coincidence |

### Test Coverage

| Suite | Before Session 9 | After Session 9 | Delta |
|-------|------------------|-----------------|-------|
| C++ unit | 64 | 87 | +23 |
| Integration | 16 | 16 | — |
| QML | 107 | 129 | +22 |
| **Total** | **187** | **232** | **+45** |

**New C++ tests (23):**
- Tap randomize: statistical (real interactiveInput), guaranteed minimum (all effects at R10), R-flag parsing (R90 > R10 distribution)
- Subliminal stream: candidate selection (retry loop), messageBright protection (precondition), decay restores char, QSet consistency
- Subliminal overlay: pixel positioning math (stepW spacing, shared anchorPxY), anchor from active stream
- Grid mutation: `subliminalStreamWritesGrid` — verifies charGrid[gridIdx] matches expected message glyph
- Tap interaction: `tapMultiEffectInteraction` (all 5 effects, burst +15 trails, scramble outside message row), `tapScrambleThenMessageOverwrite` (message overwrites scramble at shared cells — execution order proof)
- isSubliminalCell: QSet lookup correctness, cleared on initStreams
- Diagonal directions: all 4 via interactiveInput
- Enter actions: slow:hold (exact interval 150ms), slow:release, restore, restore with auto-rotate
- Vector caps: messageOverlay ≤ 500, subliminalCells ≤ 60
- SimContext: forwarding chain integrity
- MessageEngine split: property forwarding verification

**New QML tests (22) — `tst_enter_state_machine.qml`:**
State machine logic extracted from `ChargingScreen.qml` lines 61-157, tested in isolation with mock `interactiveInput` spy.
- Initial state (idle)
- Press → pressed transition, both timers start, no immediate action
- Hold transition (500ms): enter fires at 300ms (double-tap timer), slow:hold at 500ms (hold timer)
- Held release: slow:release fires, returns to idle
- Quick release + single tap confirmed after 300ms window
- Double-tap: fires restore, returns to idle, stops both timers, suppresses enter
- Double-tap window expiry (two separate single taps, not double-tap)
- Auto-repeat rejection (pressed and held states)
- Full hold cycle: enter → slow:hold → slow:release

### New Files (Session 9)

| File | Lines | Purpose |
|------|-------|---------|
| `src/ui/messageengine.h` | 126 | Message/subliminal engine — structs, config, state |
| `src/ui/messageengine.cpp` | 296 | Injection, decay, property setters |
| `src/ui/simcontext.h` | 23 | SimContext struct (header-only) |
| `test/qml/tst_enter_state_machine.qml` | 210 | QML enter button state machine tests |

### Modified Files (Session 9)

| File | Changes |
|------|---------|
| `src/ui/rainsimulation.h` | Removed message/subliminal members + config. Added `MessageEngine m_message`. Forwarding getters/setters. |
| `src/ui/rainsimulation.cpp` | Removed 5 method implementations + message sections from advanceSimulation/initStreams. Added SimContext construction. |
| `src/ui/glitchengine.h` | All 5 method signatures → SimContext. Added `#include "simcontext.h"`. |
| `src/ui/glitchengine.cpp` | All method bodies updated: `charGrid` → `ctx.charGrid`, `gridCols` → `ctx.gridCols`, `rng` → `ctx.rng`. |
| `src/ui/matrixrain.h` | No changes (forwarding chain unchanged). |
| `src/ui/matrixrain.cpp` | Tap handler: `m_sim.m_messageBright` → `m_sim.m_message.m_messageBright`. Enter handler: SimContext for triggerChaosEvent. `MessageCell.bright` → `.framesLeft`. |
| `test/matrixrain/test_matrixrain.cpp` | 23 new tests + all existing test call sites updated for SimContext. |
| `test/qml/MockConfig.h` | +8 properties (tapRandomize, tapRandomizeChance, subliminal*6). |
| `remote-ui.pro` | +`messageengine.h/.cpp` in HEADERS/SOURCES. |
| `test/matrixrain/matrixrain_test.pro` | +`messageengine.h/.cpp`. |
| `test/matrixrain/CMakeLists.txt` | +`messageengine.cpp`, fixed missing `rainsimulation.cpp`/`glyphatlas.cpp`/`gravitydirection.cpp`. |
| `test/integration/matrixrain_integration_test.pro` | +`messageengine.h/.cpp`, fixed missing `gravitydirection.h/.cpp`. |

### Build Files Fixed (pre-existing issues)

| File | Issue | Fix |
|------|-------|-----|
| `test/matrixrain/CMakeLists.txt` | Missing `rainsimulation.cpp`, `glyphatlas.cpp`, `gravitydirection.cpp` | Added all 3 + `messageengine.cpp` |
| `test/integration/matrixrain_integration_test.pro` | Missing `gravitydirection.cpp/.h` | Added both + `messageengine.cpp/.h` |

### Audit Grade: A+

Architecture clean (SimContext adopted by both engines, consistent stateless pattern). Tests deterministic and non-tautological (positioning math, grid mutation, execution order). 232 tests, zero flakiness across 20-run stress tests. No dead code, no naming inconsistencies.

### Lessons Learned (Session 9)

- **Follow the existing pattern, even when you think you know better**: Initial plan proposed storing grid dims in MessageEngine, adding encapsulation methods, and a shared constants header. Codebase research showed: GlitchEngine doesn't store dims (stateless), GlitchEngine has no query methods (direct public access), and no shared constant headers exist. All three proposals would have created architectural inconsistency. The SimContext struct was the only genuinely new pattern — and it benefits both engines equally.
- **SimContext with reference members is safe for synchronous, stack-allocated use**: The struct's `charGrid&` and `rng&` references are tied to `RainSimulation::advanceSimulation()`'s stack frame. Qt's render thread contract guarantees exclusive access (main thread blocked at sync point). No mutex needed, no lifetime issues.
- **Tautology tests are worse than no tests**: `QVERIFY(true)`, manual logic reimplementation, and raw RNG testing gave false confidence. Rewriting to call real `interactiveInput()` and measure observable state (trail count, overlay size, grid changes) caught actual behavior that the tautologies missed.
- **Subliminal injection tests need retry loops**: Stream trail history is RNG-dependent. A single injection attempt can find no candidates if streams recently respawned. The 5-attempt × 20-tick pattern reliably produces candidates across all seeds while keeping tests under 100ms.
- **Message overwrites scramble — execution order matters**: The tap handler runs effects sequentially: burst → flash → scramble → spawn → message. Cells in both scramble radius and message row get scrambled first, then overwritten by message. The `tapScrambleThenMessageOverwrite` test proves this by checking glyph identity + `messageBright < 0` at shared cells.
- **QML timer tests reveal hidden behavior**: The enter state machine test exposed that a long press fires BOTH "enter" (at 300ms, double-tap timer) AND "slow:hold" (at 500ms, hold timer). The double-tap timer isn't stopped until the hold timer fires at 500ms. This is intentional — the chaos burst at 300ms is visual feedback during the press — but wasn't documented until the test forced exact assertion of the action sequence.

---

## Session 10 — DPAD Bugs, Audit Remediation, Startup Fixes (2026-04-03/04)

### DPAD Direction Change Fixes

**Bug 1 — Atlas guard blocking input:** `interactiveInput()` had blanket `if (m_atlas.glyphCount() <= 0) return;` that silently dropped button presses before first render. Moved guard to only the `enter` action.

**Bug 2+3 — Reinit eliminated:** DPAD now uses pure `setGravityDirection()` — identical to auto-rotation. No grid reinit, no stream repositioning, no history clearing.

**Bug 4 — Horizontal stacking:** Root cause was config, not code. Density 0.7 created too many streams for the row spacing (glyph 19px > row spacing 13.1px). **Fix:** density default changed to 0.385 in `deploy/config/charging_screen.json`.

**Bug 5 — QML binding fighting:** `gravityMode: root.gravityMode` binding periodically reasserted `false` onto C++ property, triggering reinits every ~4 presses. **Fix:** MatrixTheme.qml `interactiveInput()` now sets `root.gravityMode = true/false` to keep binding source in sync. C++ `setGravityMode(true)` no longer sets `m_needsReinit`.

### Screensaver Startup Fixes

**Focus capture guard:** `buttonNavigation.takeControl()` in ChargingScreen.qml moved inside `if (themeLoader.item)` — prevents invisible Popup from consuming keys when theme fails to load.

**Init recovery timer:** 2-second `QTimer::singleShot` in `componentComplete()` retries atlas build + stream init if the animation timer didn't start (zero-geometry race condition on first dock after restart).

### Code Audit & Remediation

**Audit score: 5.9/10 → ~6.8/10.** Conducted by senior embedded dev criteria (architecture, performance, error handling, testing, thread safety, embedded fitness).

| Fix | Description | File(s) |
|-----|-------------|---------|
| Per-frame heap → member | `QVector<bool> m_cellDrawn` reused per frame, `.fill(false)` instead of alloc | matrixrain.h/cpp |
| `GOLDEN_RATIO` constant | Named constant replaces 2× inline `0.618...` | rainsimulation.cpp |
| `fmod` angle wrap | Prevents float precision drift over hours of auto-rotate | gravitydirection.cpp |
| `triggerChaosBurst`/`triggerFlashAll` | Encapsulates SimContext creation for enter action | rainsimulation.h/cpp |
| 5 new tests (92 total) | cellDedup, goldenRatioRowSpawn, gravityLerpConvergence, autoRotateAngleWrap, triggerChaosBurstEncapsulation | test_matrixrain.cpp |
| Trail length 3× | MAX_TRAIL_HISTORY 60→180, setTrailLength cap 60→180, QML slider maps to 5-180 | rainsimulation.h/cpp, MatrixTheme.qml |
| `autoAngle()`/`tickAutoRotation()` | Public accessors on GravityDirection for testing | gravitydirection.h |

### Items Reviewed & Accepted (no change needed)

| Item | Reason |
|------|--------|
| RNG distribution per-use | Project convention — all 7 occurrences follow same pattern |
| Diagonal `isStreamOffScreen` threshold (0.01f) | Works correctly in practice — user confirmed diagonal looks great |
| Public members on RainSimulation | Deliberate design — comment says "public for grid/stream access" |
| Tap handler direct member access | Controller coordinating sim + atlas — wrapping 170 lines adds no value |

### Deferred Items (future sessions)

| Item | Status | Notes |
|------|--------|-------|
| ~~50+ QML property bindings → config object~~ | **DONE** (Session 11) | ScreensaverConfig C++ singleton |
| ~~CJK font static singleton init~~ | **Accepted** (Session 11) | Works fine, `static bool` guard sufficient |
| ~~`applyConfig()` consolidation (called 3+ places)~~ | **DONE** (Session 11) | Eliminated entirely — side effect of config object refactor |
| ~~Interactive input string format documentation~~ | **DONE** (Session 11) | Full format spec in matrixrain.h |
| ~~Tap handler encapsulation~~ | **Accepted** (Session 10) | 170 lines coordinating sim + atlas, deliberate public API |
| Pre-existing: DPAD not working on homescreen after restart | Open | InputController/MainContainer startup timing. Not caused by screensaver code. |

### Lessons Learned (Session 10)

- **Config before code:** The horizontal stacking bug was NOT a rendering issue — it was density 0.7 creating too many streams for the row spacing. Hours of code fixes (cell dedup, golden ratio rows, history clearing, stream repositioning) didn't help because the root cause was a config value. Always check if a parameter change solves the problem before writing code.
- **QML bindings fight direct sim access:** Setting `m_sim.setGravityMode(true)` directly (bypassing the QML property system) leaves the QML binding stale. The binding later reasserts the QML value, undoing the change. Always update the QML property source when the C++ side changes state that QML binds to.
- **Don't "improve" conventions that work:** The audit flagged per-use RNG distributions as a performance issue. Codebase research showed all 7 occurrences follow the same pattern — it's a deliberate convention. Changing it would deviate from established patterns for minimal gain.
- **Audit agents can be wrong:** The audit claimed glitch, message, and gravity subsystems were untested. In fact, 20+ tests already covered these (chaosEventTrigger, messageInjection, gravityModeLerp, etc.). Always verify claims against the actual test output.
- **`fmod` > manual wrap for long-running floats:** `if (angle > 2π) angle -= 2π` works for short runs but drifts over hours. `std::fmod` is idempotent regardless of accumulated value.

---

## Session 11 — ScreensaverConfig Refactor, Deferred Backlog Cleared (2026-04-04)

### ScreensaverConfig — C++ Config Object (deferred item #1)

Replaced the 5-layer QML property pipeline with a C++ `ScreensaverConfig` singleton that bridges Config → MatrixRainItem directly.

**Before:**
```
Config (C++ QSettings) → ChargingScreen.qml (50 Connections + applyConfig) → MatrixTheme.qml (55 properties + 45 bindings) → MatrixRainItem
```

**After:**
```
Config (C++ QSettings) → ScreensaverConfig (C++ signal forwarding + transforms) → MatrixRainItem::componentComplete() auto-bind
```

Adding a new property now requires **3 files** instead of 5.

**Architecture:**
- `ScreensaverConfig` — QObject singleton registered via `qmlRegisterSingletonType`. Read-only Q_PROPERTY declarations via `SC_BOOL`/`SC_INT`/`SC_STRING` macros. 4 transformed getters (speed/50, density/100, fadeRate formula, trailLength mapping). `showBattery` conditional (dockedOnly + Battery::powerSupply). ~60 signal-to-signal connections from Config.
- `MatrixRainItem::bindToScreensaverConfig()` — called from `componentComplete()`. Initial sync with `QSignalBlocker` to prevent update() cascade, then ~50 live `connect()` calls. Guarded by `#ifndef MATRIX_RAIN_TESTING` for test compatibility.
- `gravityMode` NOT wired through ScreensaverConfig — MatrixTheme.qml manages it via `localGravity` property with imperative Connections handler (preserves Session 10 Bug 5 fix).

**QML eliminated:**
- MatrixTheme.qml: 162 → 77 lines (55 property declarations + 45 bindings removed)
- ChargingScreen.qml: 329 → 192 lines (applyConfig + setIfExists + 48-handler Connections block + Battery Connections removed)

### Other Deferred Items Cleared

- **`applyConfig()` consolidation** — eliminated entirely as side effect of ScreensaverConfig refactor. Was called from 3 places in ChargingScreen.qml; now unnecessary since C++ handles all config propagation.
- **Interactive input string format documentation** — full format spec added to `matrixrain.h` above `interactiveInput()` declaration. Documents all 6 action types: direction (8-way), restore, enter, slow:hold/release, tap with position+flags+randomize.
- **CJK font static singleton init** — reviewed and accepted. The `static bool s_cjkFontLoaded` guard in `glyphatlas.cpp` works correctly for single-threaded main-thread usage. No change needed.

### New Files

| File | Lines | Purpose |
|------|-------|---------|
| `src/ui/screensaverconfig.h` | 152 | ScreensaverConfig singleton — macros, Q_PROPERTY, transformed getters |
| `src/ui/screensaverconfig.cpp` | 141 | Constructor, ~60 signal connections, qmlInstance factory |

### Modified Files

| File | Changes |
|------|---------|
| `src/config/config.h` | +1: `static Config* instance()` public accessor |
| `src/hardware/battery.h` | +1: `static Battery* instance()` public accessor |
| `src/ui/matrixrain.h` | +15: forward decl, `bindToScreensaverConfig()` decl, `interactiveInput()` format doc |
| `src/ui/matrixrain.cpp` | +130: `bindToScreensaverConfig()` impl, `#ifndef MATRIX_RAIN_TESTING` guard, `componentComplete()` call |
| `src/qml/components/themes/MatrixTheme.qml` | Rewrite: 162→77 lines. Dropped 55 properties + 45 bindings. Kept gravity override + overlays via ScreensaverConfig. |
| `src/qml/components/ChargingScreen.qml` | -137 lines: removed applyConfig(), setIfExists(), 48-handler Connections block, Battery Connections. Tap flags read from ScreensaverConfig. |
| `src/main.cpp` | +2: include + `ScreensaverConfig` stack instantiation after Config |
| `remote-ui.pro` | +2: screensaverconfig.h/.cpp in HEADERS/SOURCES |

### Test Results

92/92 C++ tests passed, 0 failed. No test changes required — `MATRIX_RAIN_TESTING` define gates out ScreensaverConfig dependency.

### Deferred Backlog Status

All 5 deferred items from Session 10 resolved. Only remaining open item: pre-existing DPAD homescreen bug (not screensaver code).

### Audit Remediation (Session 11, post-deploy)

Full codebase audit conducted against professional C++17/Qt 5.15 standards. Pre-audit score: ~6.3/10. Five issues addressed:

**1. Texture ownership clarity** — `MatrixRainNode` destructor: added `mat->setTexture(nullptr)` after delete to prevent dangling pointer during material cleanup. Clarified ownership comment (QSGTextureMaterial does NOT own its texture).

**2. Split `updatePaintNode` (280 → 60 lines)** — Extracted 5 render helpers:
- `countVisibleQuads()` — quad counting pass with cell dedup
- `renderStreamTrails()` — main rain trail rendering with brightness/glitch/message overrides
- `renderGlitchTrails()` — overlay direction glitch trails
- `renderMessageFlash()` — grid-based message flash glow
- `renderMessageOverlay()` — pixel-positioned message overlay chars
- `emitQuad()` — static inline helper eliminates 4× quad-writing duplication

**3. Split `interactiveInput` (200 → 15 line dispatcher)** — Extracted 5 handlers:
- `handleDirectionInput()` — DPAD 8-way direction with gravity override
- `handleEnterInput()` — chaos burst / flash all
- `handleSlowInput(bool hold)` — enter hold speed reduction + release
- `handleRestoreInput()` — double-tap restore auto-rotate/direction
- `handleTapInput()` — tap corruption burst (parsing, randomize, 5 effect types)

**4. Bounds checks on grid index writes** — 7 unguarded `charGrid[]`/`messageBright[]` writes fixed:
- `glitchengine.cpp`: chaos scramble loop capped to `charGrid.size()`
- `messageengine.cpp`: 3 fixes — hidden message injection, subliminal injection, overlay anchor
- `matrixrain.cpp`: tap message grid overwrite protection
- `matrixrain.cpp`: 2 `colorVariants()-1` UV index calculations guarded with `qMax(0,...)`

**5. Config validation** — `qBound()` on all 4 ScreensaverConfig transformed getters:
- speed: clamped to [0.2, 2.0]
- density: clamped to [0.2, 5.0]
- fadeRate: clamped to [0.76, 0.96]
- trailLength: input clamped to [10, 100] before transform

**Post-audit score: ~7.5/10.**

### Further Remediation (Session 11, second deploy)

**1. Split MatrixEffects.qml (1022 → 208 lines)** — Extracted 4 sub-components:
- `DirectionGlitchSection.qml` (238 lines) — direction change + frequency/length + 8 direction toggles + trail fade/speed + random color
- `ChaosSection.qml` (193 lines) — chaos events + frequency/intensity + 4 sub-type toggles + scatter settings
- `TapSection.qml` (152 lines) — 5 tap effect toggles + randomize + chance slider
- `MessageSection.qml` (333 lines) — subliminal (6 items) + hidden messages (text + interval + random + direction + flash + pulse)

MatrixEffects.qml keeps: invert trail, head glow, glitch toggle + intensity + column flash/stutter/reverse glow + 4 sub-component instantiations with KeyNavigation wiring. All registered in `main.qrc`.

**2. Fixed 2 flaky subliminal tests** — `subliminalStreamCandidateSelection` and `subliminalStreamMessageBrightProtection` both used 5×20 tick retry windows that occasionally failed when RNG didn't produce viable stream candidates. Increased to 15×30 ticks. Stress-tested 20 runs + 10 full suite runs — zero flakes.

**3. Created BUILD.md** — Documents cross-compile, package, deploy, revert, desktop build, test execution, and Logdy enable/disable.

**4. QML integration tests — deferred** — Needs Config + ScreensaverConfig test harness infrastructure (instantiate full singleton chain in test main). Not a quick fix.

**Revised score: ~8.0/10.** ~~Remaining gaps: accessibility hints, enter state machine in QML not C++.~~ All addressed — see below.

### Final Polish (Session 11, fifth deploy)

**1. Enter state machine ported to C++** — `enterPressed()`, `enterReleased()`, `resetEnterState()` Q_INVOKABLE methods + `enterAction` signal on MatrixRainItem. Two `QTimer` members (300ms double-tap, 500ms hold). ChargingScreen.qml connects via `matrixRainItem` alias exposed by MatrixTheme.qml. QML Timer-based state machine removed entirely. 8 new integration tests cover single tap, double-tap, hold, release, reset, autoRepeat, safety, rapid cycles.

**2. Accessibility hints** — 66 `Accessible.name` properties added across all 9 settings sub-components (CommonToggles, ThemeSelector, MatrixAppearance, MatrixEffects, DirectionGlitchSection, ChaosSection, TapSection, MessageSection, GeneralBehavior). Switches get static label text, sliders include `+ value` for live context, selector rows get descriptive names.

**3. CI pipeline — verified green** — `.github/workflows/test.yml` runs unit tests (92) + integration tests (39) on every push to main and every PR. Ubuntu + Qt 5.15.2. Unit tests use `offscreen` QPA. Integration tests use `xvfb-run` + Mesa software GL (`QT_QUICK_BACKEND=software`) for headless OpenGL context. Both jobs green.

**4. Doxygen API documentation** — 62 `///` annotations across 7 C++ headers: matrixrain.h, screensaverconfig.h, rainsimulation.h, glitchengine.h, messageengine.h, glyphatlas.h, gravitydirection.h. Covers class briefs, public methods, signals, structs, macro groups.

**5. Header fix** — `signals:` section in matrixrain.h had incorrect scope: `bindToScreensaverConfig()` and all setters were accidentally inside the signals block. Fixed by adding `public:` access specifier after `enterAction` signal.

### Final Code Quality Pass (Session 11, sixth deploy)

**1. Split handleTapInput into 5 sub-handlers** — tapBurst, tapFlash, tapScramble, tapSpawn, tapMessage. Shared burst directions moved to file-scope static `s_burstDirs` → `s_tapDirs` (in rainsimulation.cpp).

**2. Encapsulate m_sim member access** — all 5 tap effects moved from MatrixRainItem into RainSimulation. Added `randomInt()`, `clearSubliminalCells()` accessors. **Zero `m_sim.m_` direct member access remains in matrixrain.cpp.** Tap helpers on MatrixRainItem are now thin wrappers.

**3. Remove const_cast** — `countVisibleQuads()` and `renderStreamTrails()` made non-const instead of const_casting `m_cellDrawn`.

**4. Guard restoreDirection** — added `dpadEnabled` check so persisted direction doesn't activate gravity mode when DPAD is disabled.

**5. displayOff cycle tests** — 2 regression tests (single cycle + rapid toggling) in tst_config_propagation.qml.

**6. CI fixes** — bumped deprecated GitHub Actions v3→v4 in build.yml. Added workflow self-trigger path. Added xvfb + Mesa software GL for integration tests on headless CI.

**Deferred with justification:**
- `visible:` → `Loader { active: }` in settings — breaks KeyNavigation id references across 30+ items for negligible memory savings on 4GB. AP-UC-13 (INFO severity).
- `MATRIX_RAIN_TESTING` preprocessor guard — the clean alternative (stub .cpp) can't access `s_instance` (private). The guard is the simplest correct solution.

### Final Audit Score: 9.1/10

| Category | Grade |
|----------|-------|
| Architecture | A |
| C++ Code Quality | A |
| GPU Rendering | A- |
| C++ Testing | A |
| QML Architecture | A |
| QML Testing | B+ |
| Accessibility | B+ |
| Error Handling | A- |
| Build/Deploy | A |
| Documentation | A- |

**Remaining (diminishing returns, consciously not addressed):** Color contrast audit (WCAG AA, manual), settings keyboard nav tests (Config mock harness cost exceeds value), `visible:` pattern (justified — KeyNavigation breakage), `MATRIX_RAIN_TESTING` preprocessor guard (justified — simplest correct solution).

### Final Fixes (Session 11, seventh/eighth deploy)

**1. Tap handler cleanup** — fixed double-indentation (leftover from old if/else chain), fixed stale comment (`[,message]` marked optional but isn't), removed unused `glyphCount`/`charDist` variables (leftovers from pre-encapsulation).

**2. Gravity binding — attempted refactor, reverted** — removed declarative `localGravity: ScreensaverConfig.gravityMode` binding in favor of imperative-only (`false` + `Component.onCompleted` sync). Broke first-load DPAD because `Component.onCompleted` fires after ScreensaverConfig init timing. Reverted: the declarative binding is the correct pattern — it evaluates immediately at creation (guaranteed initial value), DPAD breaks it (intended), Connections handler re-syncs on Config changes. Now properly documented.

**3. SCREENSAVER.md** — user-facing README with full feature list, settings reference table, install/revert instructions, technical summary. Linked from upstream README under "Custom Mods".

**4. CI fixes** — bumped deprecated GitHub Actions v3→v4 in build.yml. Added `testdir.h` to `.gitignore`.

### Gravity Binding Pattern (Session 11 — resolved)

The `localGravity` property in MatrixTheme.qml uses a deliberate pattern:
```
property bool localGravity: ScreensaverConfig.gravityMode   // declarative — initial value
Connections { onGravityModeChanged: localGravity = ... }     // imperative — re-sync on changes
function interactiveInput() { localGravity = true/false }    // imperative — breaks binding (intended)
```

**Why this works:** The declarative binding gives the correct initial value at creation. First DPAD press breaks the binding (QML behavior: imperative assignment kills declarative binding). After that, the Connections handler takes over for Config changes. This is NOT a binding fight — it's a deliberate one-shot-then-imperative pattern.

**Why `false` + `Component.onCompleted` failed:** `onCompleted` fires after QML property initialization. If ScreensaverConfig hasn't emitted yet (startup timing), the value is wrong on first load. The declarative binding evaluates during property initialization — before onCompleted — so it always gets the right value.

### TODO

- [ ] **TV Static theme** — new screensaver theme. Menu order: Matrix → TV Static → Starfield → Minimal. Analog TV static/snow noise effect. Design TBD.
- [ ] Add screenshots to SCREENSAVER.md — 9 photos needed from physical remote:
  1. Matrix Rain — default green (docked)
  2. Matrix Rain — neon or rainbow color mode
  3. Matrix Rain — auto-rotate with curved trails
  4. Matrix Rain — glitch effects visible (column flash or direction glitch)
  5. Starfield theme
  6. Minimal clock theme
  7. Settings page — top (theme + overlays + color/charset)
  8. Settings page — middle (sliders + direction)
  9. Settings page — bottom (glitch toggles + behavior)

### Total Test Count: 133
- 92 C++ unit tests (test/matrixrain/)
- 41 QML integration tests (test/integration/): 9 lifecycle + 14 config propagation + 3 chaos stress + 8 enter state machine + 7 edge cases

### Session 11 Summary

Largest single session in the project. Delivered:
- ScreensaverConfig C++ singleton (eliminated 170 lines QML boilerplate)
- 5 audit remediation fixes (texture ownership, method splits, bounds checks, config validation)
- MatrixEffects.qml split (1022→208 + 4 sub-components)
- 2 flaky test fixes
- BUILD.md
- displayOff power gating fix (Idle vs Low_power)
- displayOff/isClosing forwarding fix
- InputController takeControl deferral (attempted and reverted — stock UC behavior, not our bug)
- DPAD interactive toggle + direction persistence toggle
- Enter state machine port to C++
- 66 accessibility hints
- CI pipeline (green, with xvfb + Mesa for integration tests)
- 62 doxygen annotations
- Tap handler split + m_sim encapsulation (zero direct member access from renderer)
- CI Actions v3→v4 deprecation fix
- Audit score: 6.3 → 9.1

### Bug Fixes (Session 11, third deploy)

**1. Frozen screensaver on display dim** — `main.qml` set `displayOff = true` on `Idle` power mode (display dimmed but still visible). Timer stopped while screen was still showing. Fix: only set `displayOff = true` on `Low_power` (display actually off). Idle = dimmed = keep animating.

**2. displayOff not forwarded to theme** — `ChargingScreen.qml` set `isClosing` and `displayOff` on the theme only during `onLoaded` (one-time). When `main.qml` later changed `displayOff`, the theme never received it. Fix: added `onIsClosingChanged` and `onDisplayOffChanged` handlers that forward to the loaded theme.

**3. InputController takeControl deferral — REVERTED** — Attempted to fix "DPAD not working on homescreen after restart" by deferring `takeControl()` until `windowChanged` signal. Broke screensaver DPAD input (ButtonNavigation couldn't take control). Root cause was UC stock behavior with single-item homescreen, not a race condition. Reverted to stock InputController with 500ms retry timer.

### New Features (Session 11, fourth deploy)

**1. DPAD interactive toggle** — `Config.chargingMatrixDpadEnabled` (default: true). When off, all DPAD direction/enter/diagonal keys ignored by screensaver. Settings: "DPAD interactive" in General Behavior section.

**2. Direction persistence** — `Config.chargingMatrixDpadPersist` (default: true) + `Config.chargingMatrixLastDirection`. DPAD direction saved on each press, restored on screensaver open. Double-tap enter clears saved direction. Settings: "Remember direction" sub-toggle under DPAD interactive (visible when DPAD enabled). Toggling off clears saved direction.

### QML Integration Tests (Session 11)

12 new tests in `test/integration/tst_config_propagation.qml`:
- Transform verification (speed/50, density/100, fadeRate formula, trailLength mapping)
- Bool property propagation (21 properties)
- Int property propagation (14 properties)
- String property propagation (colorMode, direction, messages, messageDirection)
- Redundant-set signal guard
- Extreme value safety
- Interactive input contract (8 directions + restore, enter + slow hold/release)

Total integration tests: 29 (17 existing + 12 new).

## Session 12 — Touch Directions, Gestures, New Effects, Bug Fixes (2026-04-05)

Largest feature session since Session 11. Added touch-zone direction control, swipe/hold gestures, 4 new visual effects (square burst, ripple, screen wipe, plus exposed burst/spawn tuning), and fixed mirrored text.

### Touch-Zone Directions

New interaction mode: split the display into a 3×3 grid, each zone maps to a DPAD direction (edges) or enter (center). Mutually exclusive with DPAD interactive — toggling one auto-disables the other via bidirectional `Connections` on Config. (Note 2026-11-11: those `Connections` are in `ChargingScreen.qml`, which exists only while the screensaver is open or loading, so turning one on in Settings leaves the other on; both can be on. Resolved in v1.6.5: the block is gone and both may be on; see "2026-11-15 Session 2".)

**Center zone multi-tap state machine:**

| Tap | Action |
|-----|--------|
| 1-2 | Enter/glitch + tap effects |
| 3 | Restore direction (reset to default) |
| 4 | Close screensaver |

Edge zones fire direction + tap effects on every tap, with no close mechanism. Center tap counter resets on any edge tap or after 400ms inactivity. Config: `chargingMatrixTapDirection` (bool, default false).

### Swipe & Hold Gestures

Three gesture types distinguished by movement + duration on the same MouseArea:
- **Tap** (< 30px movement, quick release): existing tap/zone behavior
- **Swipe** (> 30px vertical movement): adjusts `Config.chargingMatrixSpeed` proportionally. Swipe up = faster, swipe down = slower. ~100px = 10 speed units. Persists to config (visible in settings slider).
- **Hold** (no movement, long press): staged slowdown. 500ms = slow to 25% (reuses `handleSlowInput`), 1500ms = pause (stops timer). Release restores.

All three coexist without conflict — movement threshold separates swipe from tap, hold timer cancels on movement.

### DPAD Passthrough

When `dpadEnabled` is OFF, all DPAD/direction buttons now close the screensaver (previously did nothing). All other physical buttons (HOME, BACK, VOICE, media, etc.) now always close unconditionally — removed the `tapToClose` gate on hardware buttons. Only screen tap close is gated by `tapToClose`.

### New Visual Effects

**Square Burst (PulseOverlay):** Animated expanding square outline overlay. Starts as a point, grows 1 cell per tick, highlighting perimeter cells via `messageBright` + random glyph writes to `charGrid`. Renders through `renderMessageFlash` pass — visible on empty cells, not just stream trails. Configurable max size (2-10). Available as both tap effect and chaos sub-type.

**Ripple (PulseOverlay):** Animated expanding circular ring. Same `PulseOverlay` struct with `circular = true`. Uses Euclidean distance annulus (`r² > (sz-1)² && r² ≤ sz²`) for clean ring geometry. Available as both tap effect and chaos sub-type.

**Screen Wipe:** Vertical column of GlitchTrails sweeping horizontally from tap point. Direction auto-detected (left of center → sweep right, right → sweep left). Chaos version picks random position and random direction. Available as both tap effect and chaos sub-type. *(2026-11-03: each streak lived `length + 6` ticks, so a wipe covered a quarter to a third of the width, and only the middle 40 rows got one. Both wipes now sweep edge to edge at full height (`GlitchEngine::spawnWipe`): the tap wipe from the edge on the tapped side, the chaos wipe from a random edge. See the 2026-11-03 Session.)*

**PulseOverlay Architecture:**
```cpp
struct PulseOverlay {
    int centerCol, centerRow, currentSize, maxSize, colorVariant;
    bool circular;  // true = circle, false = square
};
```
- Stored in `GlitchEngine::m_pulses` (max 10 concurrent)
- Advanced by `advancePulses()` called AFTER `precomputeBrightness()` (critical — otherwise `m_glitchBright.fill(-1)` clears the pulse)
- Writes to `messageBright` (not `glitchBright`) so cells render even without stream trails
- Writes random glyphs to `charGrid` for visible character content

### Exposed Tap Effect Settings

Following the scatter/square burst pattern (toggle + sub-settings visible when on):

| Effect | New Settings | Range | Default |
|--------|-------------|-------|---------|
| Scatter burst | Trail count | 10-50 | 25 |
| Scatter burst | Trail length | 2-15 | 6 |
| Stream spawn | Spawn count | 2-12 | 6 |
| Stream spawn | Spawn length | 3-20 | 10 |
| Square burst | Square size | 2-10 | 5 |

Burst and spawn now use config values instead of hardcoded random ranges.

### Bug Fix: Mirrored Message Text

Messages displayed backwards when rain direction was left or up (e.g., "HOLA JESSICA" → "SSEJSSEJ ALOH"). Root cause: `messageDirection == "stream"` set `reversed = true` when `dx < 0 || dy < 0`, causing character positions to flip.

Fix: `reversed = false` hardcoded in the "stream" direction branch. Messages always read left-to-right / top-to-bottom regardless of rain direction. Explicit directional modes (horizontal-rl, vertical-bt) still reverse when the user explicitly chose that.

### New Config Properties (Session 12)

| Property | Type | Default | Purpose |
|----------|------|---------|---------|
| `chargingMatrixTapDirection` | bool | false | Touch-zone direction mode |
| `chargingMatrixTapSquareBurst` | bool | true | Tap square burst effect |
| `chargingMatrixTapSquareBurstSize` | int | 5 | Tap square burst max size (2-10) |
| `chargingMatrixTapRipple` | bool | true | Tap ripple effect |
| `chargingMatrixTapWipe` | bool | false | Tap screen wipe effect |
| `chargingMatrixTapBurstCount` | int | 25 | Scatter burst trail count (10-50) |
| `chargingMatrixTapBurstLength` | int | 6 | Scatter burst trail length (2-15) |
| `chargingMatrixTapSpawnCount` | int | 6 | Stream spawn count (2-12) |
| `chargingMatrixTapSpawnLength` | int | 10 | Stream spawn trail length (3-20) |
| `chargingMatrixGlitchChaosSquareBurst` | bool | true | Chaos square burst events |
| `chargingMatrixGlitchChaosSquareBurstSize` | int | 5 | Chaos square burst max size (2-10) |
| `chargingMatrixGlitchChaosRipple` | bool | true | Chaos ripple events |
| `chargingMatrixGlitchChaosWipe` | bool | false | Chaos screen wipe events |

### Chaos Sub-Type Order (Settings UI)

1. Surge (flash)
2. Scramble (mutate)
3. Freeze (stutter)
4. Square burst + size slider
5. Ripple
6. Screen wipe
7. Scatter (burst) + frequency slider + trail length slider

### Files Modified (Session 12)

| File | Changes |
|------|---------|
| `src/config/config.h` | +13 Q_PROPERTYs, +13 CFG_*, +13 signals |
| `src/config/config_macros.h` | unchanged |
| `src/ui/screensaverconfig.h` | +13 SC_BOOL/SC_INT macros |
| `src/ui/screensaverconfig.cpp` | +13 signal connects |
| `src/ui/matrixrain.h` | +PulseOverlay-related Q_PROPERTYs, +tapRipple/tapWipe sub-handlers, +signals |
| `src/ui/matrixrain.cpp` | handleTapInput expanded to 10 flags, +sub-handlers, +bindings |
| `src/ui/rainsimulation.h` | +ChaosRipple/ChaosWipe enum, +tapRipple/tapWipe/PulseOverlay methods, +4 int members |
| `src/ui/rainsimulation.cpp` | tapBurst/tapSpawn use config, +tapRipple/tapWipe/tapSquareBurst as PulseOverlay, +advancePulses call |
| `src/ui/glitchengine.h` | +PulseOverlay struct (replaces SquarePulse), +m_pulses vector, +advancePulses, +ripple/wipe config |
| `src/ui/glitchengine.cpp` | +advancePulses (circle + square), chaos ripple/wipe handlers, replaced trail-based square burst |
| `src/ui/messageengine.cpp` | Fixed reversed text: `reversed = false` in stream mode |
| `src/qml/components/ChargingScreen.qml` | Touch-zone directions, swipe/hold gestures, center multi-tap, physical button passthrough |
| `src/qml/settings/settings/chargingscreen/TapSection.qml` | +burst count/length, +spawn count/length, +ripple/wipe toggles |
| `src/qml/settings/settings/chargingscreen/ChaosSection.qml` | +square burst above scatter, +size slider, +ripple/wipe toggles |
| `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` | +touch directions toggle + description |

### Lessons Learned (Session 12)

- **`glitchBright` only affects stream trail cells.** Setting brightness on empty cells does nothing — the renderer only draws cells that are part of an active stream trail. For arbitrary-cell effects (expanding pulse outlines), use `messageBright` which renders through `renderMessageFlash` independently.
- **`precomputeBrightness` clears `m_glitchBright.fill(-1)`.** Any brightness written before this call is wiped. Pulse advancement must run AFTER precompute, not before.
- **"Fix" that repeats the same math is a no-op.** Moving `int ci = reversed ? (len-1-i) : i` to `float posPx = reversed ? (start + (len-1-i) * step) : (start + i * step)` is the same computation. The real fix was removing `reversed` from the stream direction branch entirely.
- **Touch gesture disambiguation is clean with movement threshold.** 30px threshold cleanly separates tap from swipe. Hold timer cancels on movement. No ambiguity between the three gesture types.
- **Density-scaled grid breaks direction changes.** When grid dimensions are density-scaled per-axis, switching from vertical to horizontal rain produces sparse coverage because streams don't redistribute. Fix: full-screen grid on both axes, stream count = max(gridCols, gridRows), distribute streams across both axes at init. *(2026-11-02: the distribution was `headCol = i % cols`, `headRow = i % rows`, and a cardinal respawn kept that column or row, so with fewer streams than columns or rows the rest never rained. Fixed by the lane model, 2026-11-02 Session section.)*
- **Texture upload order matters.** Delete old texture AFTER new one succeeds, not before. If `createTextureFromImage()` fails, the old texture stays on the material — no dangling pointer.
- **macOS Qt 5.15 build fix.** Homebrew Qt + newer Xcode CLT = missing `<type_traits>`. One-line fix: `QMAKE_CXXFLAGS += -isystem $(xcrun --show-sdk-path)/usr/include/c++/v1` in the .pro file.

### Session 12 Additional Fixes (parallel session)

**Direction-agnostic grid:** Grid now always covers full screen on both axes (`screenSize / cellSize`, no density scaling). Stream count = `max(gridCols, gridRows)` — enough to fill either axis fully. Streams distributed across both columns AND rows at init via golden ratio, so any direction change via touch/DPAD/gravity has even coverage immediately. Density slider still controls vertical rain appearance via spawn rate and trail length.

> **Corrected 2026-11-02:** the stream count is `max(gridCols, gridRows) × density` (the Column density slider is the multiplier). The init spread was sequential modulo, `headCol = i % cols` and `headRow = i % rows`; the golden ratio only picked the hues. A cardinal respawn kept that column (down/up) or row (left/right), so below one stream per lane the higher columns or rows never rained: left/right rain at the default density left the bottom ~250 px dry, down/up rain at a density of 55 or lower, and the far and near Rain layers grids below a density of about 160 and 220, stopped short of the right side. Coverage was even only with at least one stream per lane. Fixed by the lane model (2026-11-02 Session section).

**Touch-zone "Remember direction" toggle:** Added under Touch Directions section in GeneralBehavior.qml. Reuses existing `dpadPersist` config property. `restoreDirection()` now checks both `dpadEnabled` and `tapDirection`.

**Texture dangling pointer fix:** `updatePaintNode` now creates new texture first, then deletes old texture only on success. Previously deleted old texture before `createTextureFromImage()` — if that failed, `mat->texture()` was a dangling pointer.

**macOS desktop build restored:** Added `-isystem` flag for C++ stdlib headers in `remote-ui.pro`. `UC_MODEL=DEV "./binaries/osx-x86_64/release/Remote UI.app/Contents/MacOS/Remote UI"` now works for interactive visual preview without deploying to device.

**Audit remediation (post-Session 12):**
- Property grouping: 86+ Q_PROPERTYs organized into 7 `@name` sections
- Enter state machine: full state diagram documented in matrixrain.h
- Brightness helper: `SimContext::trailDist()` extracted (DRY)
- Direction list: `RainSimulation::validDirections()` static method (dedup)
- Gravity lerp reset: streams snap to cardinal direction on gravity mode off
- Test tap flags: updated from 7-field to 10-field format

**Audit score: 8.2/10** (up from 7.5/10 pre-remediation).

## Session 13 — Code Audit Remediation, Architecture Fixes, New Features (2026-04-07)

Full codebase audit by industry pro dev criteria. Grade improved from C+ to B+. Major architecture fixes and new features.

### Audit Remediation (P0–P2)

| Fix | Description | Files |
|-----|-------------|-------|
| .gitignore | Added `*_qml.cpp`, `qmlcache_loader.cpp` rules (200+ cache files) | .gitignore |
| StarfieldTheme fixes | Added `displayOff`, `isClosing`, `interactiveInput()`, bound showClock/showBattery to ScreensaverConfig | StarfieldTheme.qml |
| MinimalTheme fixes | Same treatment as StarfieldTheme | MinimalTheme.qml |
| Dead 3D depth UI | Removed dead settings controls referencing nonexistent Config properties | MatrixEffects.qml |
| Phantom docs | Removed 3 undocumented features from CLAUDE.md | CLAUDE.md |
| Slider signals | 27 sliders `onValueChanged` → `onMoved` (eliminates redundant QSettings writes on page load) | 7 settings QML files |
| Config change guards | CFG_BOOL/INT/STRING macros skip write + signal when value unchanged | config_macros.h |
| BaseTheme contract | Created BaseTheme.qml documenting theme interface, registered in qrc | BaseTheme.qml, main.qrc |
| Version unification | remote-ui.pro VERSION synced to 1.1.3 matching deploy/release.json | remote-ui.pro |
| Atlas thread fix | `m_atlas.build()` moved from `updatePaintNode()` to `updatePolish()` (Qt's official main-thread hook for CPU-heavy prep work before render sync) | matrixrain.h/cpp |
| Duplicate Q_PROPERTY | Removed duplicate `autoRotateSpeed`/`autoRotateBend` declarations | matrixrain.h |
| Quad count desync | Overlay UV bounds check added to `countVisibleQuads()`. Degenerate triangle padding after render as safety net. | matrixrain.cpp |
| Encapsulation | GlitchEngine, MessageEngine, RainSimulation: all runtime state moved to private, mutation methods added. Zero direct member access from outside each class. | glitchengine.h, messageengine.h/cpp, rainsimulation.h/cpp |
| clearSubliminals bug | `clearSubliminalCells()` now clears both `m_subliminalCells` AND `m_subliminalSet` (previously leaked stale lookup entries) | rainsimulation.h |
| Dead code | Deleted MatrixTheme_canvas_backup.qml (196 lines), removed redundant Qt.binding in ChargingScreen | Multiple |
| Missing HEADERS | Added simcontext.h + config_macros.h to remote-ui.pro | remote-ui.pro |
| parent.parent.parent | Replaced with root.id reference in DirectionGlitchSection | DirectionGlitchSection.qml |
| ChaosSection lastFocusItem | Fixed dead conditional (both branches returned same item) | ChaosSection.qml |
| Glitch sub-section visibility | DirectionGlitchSection + ChaosSection collapse when glitch toggle is off | MatrixEffects.qml |

### New Features

**1. Per-cell residual glow (Rezmason-inspired)** — `m_cellAge` per-cell age tracking. Cells retain brightness independently after stream head passes, decaying via brightness map. Eliminates dark gaps between active trails, especially in horizontal directions. Based on Rezmason/matrix (3.7k stars) continuous per-cell brightness model.

**2. Full-screen grid** — Grid covers entire screen at native glyph spacing (no density scaling on grid dimensions). Characters visually touch. Density slider now controls stream count multiplier instead of grid spacing.

**3. Coprime gravity spawn** — `coprimeGoldenStep()` function enforces `gcd(step, n) == 1` using `std::gcd` (C++17). Guarantees all rows/columns visited during gravity mode. Previously `gcd(40,65)=5` left 80% of rows empty. *(2026-11-02: this covered gravity mode only. Cardinal rain with gravity off kept each stream on the column or row `initStreams` gave it, so with fewer streams than lanes the rest never rained. The lane model now walks the lanes with the same coprime step, `goldenLane()`; see the 2026-11-02 Session section.)*

**4. 3D depth parallax** — Per-stream `depthFactor` (0.6–1.4) assigned at spawn. Modulates quad size (centered on cell) + brightness (atmospheric perspective dimming) + movement speed (far streams slower). Three Config properties: `depthEnabled`, `depthIntensity` (10–100), `depthOverlay` (70% normal / 30% depth-varied). Settings UI with toggle, intensity slider, overlay mode toggle. **Note: visual effect is subtle on the 480px display — needs redesign for small-screen depth in a future session.**

**5. Hidden messages toggle** — `chargingMatrixMessagesEnabled` master toggle for periodic hidden message injection, independent of subliminal toggle. Text input hides when toggle is off. Message text preserved in Config.

**6. Trail length immediate apply** — `setTrailLength()` now updates all active streams immediately (randomized within `[max(4, t/2), t]` range). Previously required stream respawn (~2-4 seconds per stream).

### Architecture Changes

- **updatePolish() pattern**: Atlas build (QPainter font rasterization) runs in Qt's polish phase on the main thread. `updatePaintNode()` only does GPU texture upload + geometry rendering. Follows Qt 5.15 Scene Graph best practices (confirmed via Qt docs, KDAB articles, QtAV renderer pattern).
- **Single-pass stream rendering**: Removed multi-pass overlay experiment. All streams render on the same grid with `m_cellDrawn` dedup. Depth conveyed by per-stream size + brightness + async speed.
- **3 new unit tests**: `updatePolish_buildsAtlas`, `updatePolish_skipsWhenNotNeeded`, `updatePolish_skipsZeroGeometry`, `countExcludesStaleOverlay`.

### Known Issues (deferred)

None currently.

### Audit Score

**Post-session: B+** (up from C+). Zero critical issues remaining. Architecture, threading, config, and QML layers all clean.

---

## Session 14 — Color Layers: Custom QSGMaterialShader + Per-Vertex Tinting (2026-04-07)

Replaced `QSGTextureMaterial` with a custom `MatrixRainMaterial` + `MatrixRainShader` that multiplies texture color by per-vertex RGBA. This enables the **"Color layers"** feature — atmospheric color variation across rain streams with continuous gradation. Each stream gets a unique tint from its `depthFactor` (0.6–1.4), producing a smooth spectrum from dim teal (slow/far) through base green to bright chartreuse (fast/near). Not true 3D depth — it's an atmospheric color effect that adds visual richness.

### What changed

| Change | Files |
|--------|-------|
| **Custom material/shader**: `MatrixRainMaterial` + `MatrixRainShader` (texture × vertColor × opacity) | matrixrain.cpp |
| **Custom vertex format**: `MatrixRainVertex` (x, y, u, v, r, g, b, a) — 20 bytes, was 16 | matrixrain.cpp, matrixrain.h |
| **Continuous depth color**: `depthColor()` lerps base→teal (far) or base→chartreuse (near) | matrixrain.cpp |
| **White atlas for color layers**: when enabled, atlas builds white glyphs so vertex color is sole color source | glyphatlas.cpp |
| **Base vertex color**: `m_baseVertexColor` — non-depth quads pass base color when atlas is white | matrixrain.cpp, matrixrain.h |
| Trail length scaling: `trailLength *= depthFactor` (far=short, near=long) | rainsimulation.cpp |
| Depth-sorted rendering: far streams render first, near overwrites (painter's algorithm) | matrixrain.cpp |
| Priority-based `m_cellDrawn` (quint8): near streams occlude far at shared cells | matrixrain.cpp, matrixrain.h |
| Spatial offset: far streams shifted 0.35×cellSpacing off-grid | matrixrain.cpp |
| Brightness floor: far streams capped at ~40% max brightness | matrixrain.cpp |
| Fade curve adjustment: far=gentler (0.7×), near=steeper (1.3×) | matrixrain.cpp |
| Tap effects use base color in depth mode | rainsimulation.cpp |
| Removed quad-size scaling (imperceptible at 13px) | matrixrain.cpp |
| Renamed UI label: "3D depth" → "Color layers" | MatrixEffects.qml |

### Custom material architecture

```
MatrixRainVertex {x, y, tx, ty, r, g, b, a}  — 20 bytes/vertex
        ↓
MatrixRainMaterial (holds QSGTexture*)
        ↓
MatrixRainShader (GLSL ES 100):
  vertex:   pass position, texcoord, color
  fragment: gl_FragColor = texture2D(tex, uv) * vertColor * qt_Opacity
```

Single draw call preserved. `compare()` on texture pointer ensures batching. `GL_UNSIGNED_BYTE` color auto-normalized by GL. Default white vertex color = identical to old `QSGTextureMaterial` behavior for non-depth quads.

### Color computation

`depthColor()` uses **additive lerp** (not multiplicative) toward target colors:
- Far target: teal (0, 0.55, 0.65) + atmospheric dimming (0.45–0.70×)
- Near target: chartreuse (0.5, 1.0, 0.0) + slight brightness boost
- Intensity slider scales the lerp amount (10–100 → 0–100% toward target)

### What was tried and abandoned

1. **Atlas-based 3-band color variants** (3 discrete hue-shifted atlas colors) — visible but read as "color tinting," not depth. Brightness fade drowned out hue at mid-trail cells.
2. **Different fade curves per atlas variant** — helped color visibility but still 3 discrete bands.
3. **Multiplicative vertex color on colored atlas** — `green × teal = slightly-different-green`. R=0 in atlas meant vertex red had no effect. Fixed by switching to white atlas.
4. **True 3D depth** (perspective, size scaling, occlusion) — size scaling imperceptible at 13px on 480×850. No perspective projection available in Qt 5.15 QSG fixed pipeline. The color gradient effect is visually nice but doesn't create 3D depth perception. *(2026-11-02: occlusion between the three Rain layers grids exists now, done on the CPU: lit nearer characters hide the farther ones behind them (`LayerOcclusion`). The scene graph cannot do it, because its alpha pass writes no depth and each node has one z. See the 2026-11-02 Session section.)*

### Keyboard (Docker preview)

- **D** = toggle color layers on/off
- **L** = toggle rain layers on/off
- Arrow keys = direction, Enter = chaos, R = restore, G = gravity

---

## Session 14b — Rain Layers, Depth Glow, Interaction Fixes (2026-04-07/08)

Continuation of Session 14. Added multi-layer rain, depth glow, glow fade control, touchbar speed, and multiple interaction fixes.

### Rain Layers (multi-grid depth)

3 independent `RainSimulation` instances at different font sizes, composited via painter's algorithm into a single draw call (combined stacked atlas texture with UV remapping).

| Layer | Font Scale | Grid (480×850) | Speed | Density | Purpose |
|-------|-----------|----------------|-------|---------|---------|
| Far (0) | 0.65× (10 px) | 60×106 | 0.5× | 35% | Background, small dim glyphs |
| Mid (1) | 1.0× (16 px) | 36×65 | 1.0× | 100% | Main interactive layer |
| Near (2) | 1.35× (22 px) | 26×47 | 1.5× | 25% | Foreground, large bright glyphs |

*Table corrected 2026-11-02 from the code (it said ~10 px / ~56×100 and ~21 px / ~27×48), for font 16 on 480×850: layer font `qMax(8, qRound(16 × scale))` = 10 / 16 / 22 px (`LAYER_*_FONT_SCALE`); grid = screen / `int(0.85 × layer font)`, so 480 / 8 × 850 / 8, 480 / 13 × 850 / 13 and 480 / 18 × 850 / 18. Density is the share of the Column density value (`LAYER_*_DENSITY_SCALE`); trail length is 50 % / 100 % / 120 % (`LAYER_*_TRAIL_PCT`). At the default Column density (70) that is 25, 45 and 8 streams, so the far and near grids have fewer streams than columns; until 2026-11-02 that left them dry right of x ≈ 200 and x ≈ 148.*

- Interactive effects (glitch, messages, tap) on mid layer only
- Far layer at 30% brightness (atmospheric perspective)
- Residual glow on mid layer only (far/near add too much visual noise)
- Combined atlas: 3 GlyphAtlas images stacked vertically, `remapUVs()` adjusts UV coordinates per layer
- New Config: `chargingMatrixLayersEnabled`. Settings: "Rain layers" toggle.
- 2026-11-02: the three grids no longer show through each other. The lit part of a near or mid trail hides the farther grids' characters behind it (2026-11-02 Session section).

### Depth Glow (shrinking residual glow)

Residual glow cells shrink with age for depth illusion — older cells appear smaller ("farther away"). Creates visual depth contrast between full-size active trails (near/present) and shrinking glow cells (receding/past).

- Scale: 100% (fresh) → `depthGlowMin`% (oldest), centered in cell
- New Config: `chargingMatrixDepthGlow` (toggle), `chargingMatrixDepthGlowMin` (10-90, default 40)
- Settings: "Depth glow" toggle + "Min size" slider under it

### Glow Fade (user-configurable residual glow duration)

Controls how long residual glow cells persist. Fixes rainbow mode screen fill-up (fewer brightness levels = glow persisted too long).

- Formula: `maxGlowAge = brightnessMapSize × glowFade / 100`
- Range: 0 (no glow) to 100 (max persistence, ~6.4s). Default 50.
- New Config: `chargingMatrixGlowFade`. Settings: "Glow fade" slider.
- Applied in all 4 code paths: countVisibleQuads, renderResidualCells, countVisibleQuadsAllLayers, renderLayerResidualCells.

### Touchbar Speed Control

Swipe touchbar to adjust rain speed when DPAD direction mode is active. Left = faster, right = slower. Shows "Speed: XX" overlay briefly.

- Requires: `import TouchSlider 1.0` in ChargingScreen.qml (was missing — root cause of initial non-functionality)
- Guard: `Config.chargingMatrixDpadTouchbarSpeed && Config.chargingMatrixDpadEnabled && !Config.chargingMatrixTapDirection`
- New Config: `chargingMatrixDpadTouchbarSpeed` (default true). Settings: "Touchbar speed" toggle under DPAD.

### Screen Swipe Speed Control

Swipe up/down on touchscreen to adjust speed when tap direction is on.

- New Config: `chargingMatrixTapSwipeSpeed` (default true). Settings: "Swipe speed" toggle under Touch directions.
- Gated: only fires when `Config.chargingMatrixTapSwipeSpeed && Config.chargingMatrixTapDirection`

### Interaction Fixes

**Touchbar idle timer** — `TouchSliderProcessor.onTouchPressed` restarts `idleScreensaverTimer` (while it runs) in main.qml. Only the press does: a slide that lasts longer than Idle timeout can still open the idle screensaver under the finger, and nothing on the slider holds back the docked re-open ("Run after dismissal while docked"). Since the v1.6.4 touch-slider fix, a screensaver that opens mid-slide ends the slide (2026-11-12 Session).

**Hold-tap slow + pause** — Touch and hold: 0.5s = 3× slowdown (relative, no cap), 1.5s = complete pause, release = resume. Fixed: finger drift no longer cancels hold (guard `holdStage > 0`), pause uses property assignment (`matrixRainRef.running = false`), release properly restores `m_running = true`.

**UI settings freeze** — `m_batchingUpdates` flag suppresses `polish()`/`update()` in setters during `bindToScreensaverConfig()`. One atlas rebuild instead of 5+.

**Rainbow trail overflow** — Residual glow age capped proportional to brightness levels via Glow fade slider. Prevents screen fill-up in rainbow/neon modes with few brightness levels.

**Battery overlay race condition** — `ScreensaverConfig::showBattery()` depends on `Battery::instance()` which may not exist at construction time. Added deferred 500ms retry + `isChargingChanged` signal connection. Fixes "Charging" text sometimes not appearing when docked.

**Atlas caching (v1: disk `/tmp/` + PNG, reverted; v2: disk `UC_DATA_HOME` + raw binary, reverted; v3: static in-memory, shipped)** — v1 tried `/tmp/` as PNG, failed: `QStandardPaths::CacheLocation` empty on UC3, `/tmp/` (RAM-backed tmpfs) caused boot freeze. v2 tried `UC_DATA_HOME` with raw binary format + `QSaveFile` atomic writes — compiled and worked in Docker but added ~12s overhead on UC3 (embedded filesystem I/O far slower than expected; even plain `QFile` caused 20s total). Both disk approaches reverted. v3 uses process-lifetime static variables (`static QImage` + `static GlyphAtlas[3]` + SHA-1 cache key) inside `buildCombinedAtlas()`. The `remote-ui` process survives dock/undock — only the QML component is destroyed and recreated. On cache hit: restore 3 GlyphAtlas objects (metrics + remapped UVs) + combined QImage reference. Cache key: SHA-1 of (color, colorMode, fontSize, charset, fadeRate, depthEnabled). ~3.7 MB persistent RAM cost (trivial on 4 GB device). Result: first dock ~8s (cache miss, unchanged), repeat docks ~5s (cache hit, skips all QPainter rasterization). Remaining ~5s is QML component lifecycle overhead (Popup creation, theme Loader, stream initialization, GPU texture upload) — would require keeping the ChargingScreen Popup alive between docks to eliminate, which touches 7+ lifecycle checks in main.qml (deferred).

**Safety audit remediation (2026-04-08)** — Professional 3-way audit (C++ safety, QML architecture, testing/security) identified 10 issues across CRITICAL/HIGH/MEDIUM. 6 real fixes applied (4 audit findings were false positives — confirmed correct existing patterns). Fixes:
1. **Vertex buffer quint16 overflow** — `MAX_EMIT_VERTICES` cap (16383×4) in `emitQuad()` + `quadCount` pre-cap before buffer allocation. Prevents heap corruption with extreme density + trail + glitch combos.
2. **Atlas dimension integer overflow** — `totalGlyphs > INT_MAX / m_glyphW` guard in both `build()` and `buildMetricsOnly()`. Early return with warning.
3. **GPU texture retry** — `createTextureFromImage()` failure no longer clears `m_atlasDirty` or the CPU image. Keeps flag true for automatic retry next frame.
4. **Atlas build failure fallback** — 1×1 black `QImage` instead of silent return with stale `m_combinedAtlasImage`.
5. **Timer cleanup on Popup close** — explicit `.stop()` on all 5 timers (holdSlow, holdPause, doubleTap, centerTap, speedOverlay) in `ChargingScreen.qml` `onClosed`.
6. **Connections target null guard** — `chargingScreenLoader.item ? chargingScreenLoader.item : null` in `main.qml` Connections target.

False positives confirmed NOT bugs: `static_cast` in `updatePaintNode` (correct Qt pattern), `qMax(0, glyphCount-1)` charDist (safe {0,0} distribution), MatrixRainNode destructor ordering (C++ guarantees it), localGravity binding (Connections handler at line 29 re-syncs).

10 new unit tests added to `test/matrixrain/test_matrixrain.cpp`: atlas overflow guard, invalid charset, normal build, metrics-only build, metrics-match-build (katakana + rainbow), vertex cap with glitch extras, cache key determinism + invalidation, atlas fallback correctness, zero-glyph initStreams safety. Total: 99 passing tests.

### Known Issues (deferred)

- **Repeat-dock screensaver startup (~5s)** — reduced from ~8s via in-memory atlas cache, but QML component lifecycle (Popup destroy/recreate, theme Loader, stream init, GPU upload) accounts for the remaining ~5s. Eliminating this requires keeping ChargingScreen alive between docks instead of destroying it — changes 7+ `chargingScreenLoader.active` checks in main.qml + touchbar speed leak fix in ChargingScreen.qml. Deferred as separate task.
- **Settings KeyNavigation fragility** — conditional `KeyNavigation.down` bindings can cause focus jumps if DPAD/tap config toggles during active navigation. Low risk (requires millisecond-precise input timing), fix would touch 15+ settings controls. Not worth the churn.
- **5 flaky chaos/golden tests** — pre-existing, not related to audit changes. `chaosEventSurge`, `chaosEventFreeze`, `chaosEventExpiry`, `interactiveInputChaos`, `goldenRatioRowSpawn` — probabilistic tests that occasionally fail due to RNG.

### Files modified

| File | Changes |
|------|---------|
| `config.h` | New: layersEnabled, depthGlow, depthGlowMin, glowFade, dpadTouchbarSpeed, tapSwipeSpeed |
| `screensaverconfig.h/cpp` | Forward all new properties + signals |
| `matrixrain.h` | RainLayer struct, m_layers[3], layersEnabled/depthGlow/depthGlowMin/glowFade properties, m_batchingUpdates, m_baseVertexColor, new method declarations |
| `matrixrain.cpp` | buildCombinedAtlas (+ static in-memory atlas cache), initAllLayers, syncLayerConfig, renderLayer*, countVisibleQuadsAllLayers, depthColor (additive lerp), handleSlowInput (3× relative), batched updates, MAX_EMIT_VERTICES overflow guard, GPU texture retry, atlas fallback |
| `glyphatlas.h/cpp` | remapUVs() for stacked multi-layer atlas, integer overflow guards in build() + buildMetricsOnly() |
| `rainsimulation.cpp` | Simplified assignDepthColorVariant for monochrome+depth |
| `ChargingScreen.qml` | TouchSlider import, touchbar speed Connections, hold-pause fix, swipe speed gate, timer cleanup on close, focus null guard |
| `MatrixEffects.qml` | Rain layers toggle, depth glow toggle+slider, glow fade slider |
| `GeneralBehavior.qml` | Touchbar speed toggle, swipe speed toggle |
| `main.qml` | Touchbar idle timer reset, Loader.item null guard, Connections target null guard |
| `Preview.qml` | L key for layers toggle |
| `test_matrixrain.cpp` | 10 new safety/negative tests (atlas overflow, metrics match, vertex cap, cache key, fallback, zero-glyph) |

---

## Session 2026-04-08: Config Decoupling, Themes, Community Release

### Config Architecture Refactor

Decoupled all screensaver config from upstream `config.h`. ScreensaverConfig now owns its own `QSettings` instance reading the same `config.ini` file with non-overlapping `charging/*` keys.

**Before:** 90 Q_PROPERTYs + 90 CFG_* macros + 90 signals in config.h, 87 connect() calls in screensaverconfig.cpp, triple-declaration tax per property.

**After:** Zero custom lines in config.h. SCRN_* macros (one declaration per property). 108 SCRN properties + 6 transformed = 114 total. ~7 connect() calls (5 transform forwarding + 2 Battery).

New file: `screensaverconfig_macros.h` — SCRN_BOOL/INT/STRING read-write macros generating Q_PROPERTY + getter + setter + signal inline.

539 QML references renamed (`Config.chargingXxx` → `ScreensaverConfig.xxx`) across 18 files.

### New Themes

**Analog Clock** — UC's stock analog clock extracted as a 4th theme option. Pure QML (hour dots, second/minute/hour hands). No custom settings — battery overlay only.

### Theme Feature Additions

**Starfield overhaul:**
- Star color picker (7 solid + 3 rainbow gradients, per-star hue in rainbow mode via JS HSL)
- Star size slider (scales stroke width + round lineCap)
- Trail length slider (amplifies previous-position offset)
- Seamless star/trail rendering (removed separate circle, round lineCap IS the star head)
- Higher max speed (10x) and density (1100 stars)
- Touchbar adjusts density (always active on Starfield up to v1.6.3; since v1.6.4 Starfield's Touchbar row picks the speed, the density or nothing, see "2026-11-14 Session")
- Swipe adjusts Starfield speed (writes to starfieldSpeed, not matrixSpeed)
- Density slider now has runtime effect (initialized flag resets on starCount change; since v1.6.4 `fitStars()` adds or drops stars instead and keeps the rest, see "2026-11-12 Session 2", section 3)

**Minimal theme:**
- Font selector (Poppins / Space Mono)
- 24-hour clock toggle (independent from system setting)
- Time color picker (7 solid + 3 rainbow gradients via GradientText)
- Date color picker (independent from time)
- Clock size and date size sliders
- Date bug fix: `ui.time` is QTime (no date) — use `new Date()` with `void(ui.time)` rebinding

**Clock overlay (Matrix/Starfield):**
- Font picker (Poppins / Space Mono)
- Color picker (7 solid + 3 rainbow gradients via GradientText)
- Size slider
- 24-hour clock toggle
- Show date toggle with date size slider
- Position picker (Top / Center / Bottom)
- "Charging only" visibility toggle

**Battery overlay (all themes):**
- Text size slider (icon scales proportionally)

### New Components

**GradientText.qml** — Reusable QML component for solid or rainbow gradient text. Accepts hex color or gradient mode name ("rainbow"/"rainbow_gradient"/"neon"). Uses QtGraphicalEffects LinearGradient with `layer.enabled` gated by mode — zero GPU overhead for solid colors. Three gradient presets with stops matching MatrixAppearance.qml.

### Touch Input Isolation

- `isInteractiveTheme` (Matrix only): direction zones (a zone tap also fires the tap effects) and hold-to-slow. Since v1.6.5 it is `ScreensaverConfig.matrixLoaded`, true for every theme name that loads Matrix (the theme Loader's default), not `theme === "matrix"`. Swipe speed is `isSwipeableTheme`'s, and a lone tap's effects come from `loneTapAction()` (below).
- `isSwipeableTheme` (Matrix + Starfield): swipe-to-adjust-speed
- A lone tap (no second tap within 300 ms while Double-tap to close is on) does what `ScreensaverConfig.loneTapAction()` says (v1.6.5, `src/ui/screensaverInputPolicy.h`): Matrix's tap effects, TV Static's channel flash with Flash on tap on (`TvStaticTheme.tapFlash()`), nothing on the other themes.
- Minimal/Analog: only double-tap-to-close
- Touchbar suppression: `applicationWindow.screensaverActive` gates the 4 upstream TouchSlider variants (press and release; since the v1.6.4 touch-slider fix also a handler that ends a slide under way when the screensaver opens, and a no-slide guard on the release). The base `TouchSlider.qml` carried a guard in `startSetup()` until v1.6.0, which took upstream's file back.

### Settings UX

- Theme selector moved to top of settings page
- Show clock sub-settings expand when enabled (font, color, gradient, size, 24h, date, position)
- Show battery sub-settings expand when enabled (docked only, text size)
- Matrix-only sections (DPAD, touch directions) hidden for other themes
- Show clock toggle hidden for Minimal/Analog (clock is always on)
- Switch component: Enter/Return key now toggles (was mouse-only)
- DPAD navigation chains verified for all 4 themes

### CI Fixes

- ASAN + verbose output diagnosed original SEGV in countVisibleQuads (m_cellDrawn uninitialized)
- QML tests switched from offscreen to xvfb+Mesa (QtGraphicalEffects needs GL)
- Integration tests use StubScreensaverConfig (avoids Battery → Core → QWebSocket chain)
- SignalSpy migration (Config → ScreensaverConfig signal names)
- Multiple chaos test fixes (default sub-type selection)
- Avatar art removed from main.qrc
- QML test job added to CI (3 jobs total: unit, QML, integration)

### Avatar Branch Separation

Avatar (Mod 2) moved to `feature/avatar` branch. Main branch ships zero avatar code:
- Commented out in remote-ui.pro and main.cpp
- Excluded from main.qrc
- All avatar files gitignored on main
- AVATAR_PLAN.md untracked from main

### Documentation

- SCREENSAVER-README.md: all 4 themes, screenshots per-theme, YouTube demo, settings reference table, vibecoding section, roadmap
- CUSTOM_FILES.md: all new files listed, upstream modifications tracked (Switch, TouchSlider*, main.qml)
- Copyright updated to 2026 across 49 files

### Community Release

- Repo made public on GitHub
- Posted to AVS Forum UC Remote 3 thread
- Core-simulator dev environment set up on Mac for screenshots

### Files Changed (summary)

| Category | Files |
|----------|-------|
| New C++ | screensaverconfig_macros.h |
| New QML | GradientText.qml, AnalogTheme.qml |
| Rewritten C++ | screensaverconfig.h (SCRN_* macros), screensaverconfig.cpp (own QSettings) |
| Cleaned C++ | config.h (90 Q_PROPERTYs removed) |
| Modified QML | ChargingScreen.qml, all 4 themes, ClockOverlay, BatteryOverlay, all 10 settings files, Switch, 5x TouchSlider, main.qml |
| Modified build | remote-ui.pro, main.qrc, .gitignore |
| Tests | MockScreensaverConfig.h (regenerated), tst_settings_bindings.qml (SignalSpy migration), tst_config_defaults.qml, tst_integration_main.cpp (stub config), test.yml (3 jobs) |
| Docs | SCREENSAVER-README.md, CUSTOM_FILES.md, SCREENSAVER-IMPLEMENTATION.md |

---

## Planned: GPU-Accelerated Starfield (StarfieldItem)

### Problem

The current Starfield theme uses QML `Canvas` (HTML5 Canvas 2D API) for rendering. At max density (1100 stars), each frame executes ~1100 `ctx.stroke()` calls through JavaScript. On the UC3's ARM64 GPU this runs at 18 FPS but leaves no headroom — higher star counts or faster frame rates cause visible jank. The Canvas API also lacks hardware anti-aliasing, z-buffering, and efficient per-star color control.

### Approach

Replace `StarfieldTheme.qml`'s Canvas with a C++ `QQuickItem` subclass (`StarfieldItem`) using the same QSGGeometryNode architecture proven by `MatrixRainItem`. Each star becomes a textured quad (or line segment) rendered in a single GPU draw call.

### Architecture

**Class:** `StarfieldItem` — QQuickItem subclass, registered as `Starfield` QML type.

**Rendering:** QSGGeometryNode with custom vertex format:
- Per-star vertex: `{x, y, prevX, prevY, brightness, r, g, b, a}` — position, trail origin, color
- Single draw call per frame using `GL_LINES` or `GL_TRIANGLES` with round endcap emulation
- Trail length = distance between current and previous projected position × `trailFactor`
- Star size = line width or quad width, scaled by `brightness * starSize`

**Simulation (C++ side):**
- Star state: `{x, y, z, prevZ}` in 3D space, projected to 2D each frame
- `z -= speed * dt` per tick; when `z <= 0`, respawn at `z = maxDepth` with random `(x, y)`
- Projection: `screenX = (star.x / star.z) * halfWidth + centerX` (perspective divide)
- All math in `advanceSimulation()`, called from timer tick on main thread
- Rainbow color: `hue = starIndex / starCount` (same as current JS `starRgb()`)

**Config binding:** Same pattern as MatrixRainItem — `bindToScreensaverConfig()` connects:
- `starfieldSpeed` → simulation speed
- `starfieldDensity` → star count (triggers reinit)
- `starfieldStarSize` → vertex size multiplier
- `starfieldTrailLength` → trail factor
- `starfieldColor` → solid color or rainbow mode flag

**Performance target:**
- 2000+ stars at 30+ FPS (vs current 1100 stars at 18 FPS)
- Zero JavaScript execution per frame
- Single GPU draw call (vs ~1100 Canvas stroke calls)
- `displayOff` gates the timer — zero CPU/GPU when screen is off

### Migration

1. Create `src/ui/starfielditem.h` / `starfielditem.cpp`
2. Register as `qmlRegisterType<StarfieldItem>("Starfield", 1, 0, "Starfield")`
3. Replace Canvas in `StarfieldTheme.qml` with `Starfield { }` QML element
4. Config properties already exist — just wire `bindToScreensaverConfig()`
5. Remove `Canvas`, `starRgb()`, `hexToRgb()`, `hslToRgb()` JS functions
6. Existing settings UI unchanged — same sliders, same config keys

### Files

| File | Action |
|------|--------|
| `src/ui/starfielditem.h` | NEW — QQuickItem subclass |
| `src/ui/starfielditem.cpp` | NEW — simulation + QSGGeometryNode renderer |
| `src/qml/components/themes/StarfieldTheme.qml` | Replace Canvas with Starfield QML type |
| `src/main.cpp` | Add `qmlRegisterType<StarfieldItem>` |
| `remote-ui.pro` | Add to HEADERS/SOURCES |
| `test/matrixrain/test_matrixrain.cpp` | Add StarfieldItem simulation tests (or separate test file) |

---

## 2026-04-09 / 2026-04-10 Session: TV Static theme + shared Screen-off animation system

Shipped as two commits on `main`: `7220569` (feature) and `66b3132` (chore cleanup). The session introduced a 5th screensaver theme (TV Static) and refactored its pre-display-off animation into a shared, protocol-based system that any theme can opt into.

### What shipped

**1. TV Static theme (5th theme)**

- `src/qml/components/themes/TvStaticTheme.qml` — new file. Single-pass inline GLSL ES 2.0 fragment shader via Qt 5.15 `ShaderEffect`. Composes 6 layers in one draw call:
  1. Luma snow — Inigo Quilez `hash12()` per-pixel, seeded by `u_time * 60.0`. Quantized to `u_snowSize` px cells (1–8 px).
  2. VHS chroma bleed — offset hash lookups in R and B channels, mixed into the luma
  3. CRT scanlines — hard alternating rows (`mod(floor(pixel.y), 2.0)`) with optional time-based roll
  4. Rolling tracking bar — Gaussian exp(-d²) band drifting vertically, configurable speed
  5. Intensity mult (`u_tint * u_intensity`)
  6. Channel-flash envelope — `mix(rgb, vec3(1.0), u_flash * u_flashBrightness)`, applied AFTER intensity so flashes stay bright regardless of snow amplitude

- `TvStaticSettings.qml` — new settings panel: snow intensity, snow size, scanline strength/roll speed, chroma bleed, tracking bar toggle + speed, tint color, channel flash section (flash-on-tap / auto bursts / interval / duration / brightness)

- Auto channel-flash uses a repeating Timer with randomized ±50 % jitter around the configured interval. On-tap flashes fire from `interactiveInput(action)` when `tvStaticFlashOnTap` is true.

- **Shader footgun fixed mid-session:** inline GLSL source is a QML JS string literal using double quotes. Any embedded `"word"` inside a comment terminates the string early — qmlcachegen fails with `Expected token ','`. Fix: use `-- word --` or similar in comments, never inner double quotes.

- **Scanline footgun fixed mid-session:** `sin(pixel.y * PI)` at integer pixel-y samples exactly on zero-crossings every pixel, producing uniform dimming instead of banding. Switched to `mod(floor(scanY), 2.0)` for hard alternating rows. The sinusoid-based approach only works if the frequency avoids integer-pixel resonance.

**2. Shared Screen-off animation system**

Architecture is two-tier, documented in `BaseTheme.qml`:

- **Tier 1 — Shared overlay (`src/qml/components/overlays/ScreenOffOverlay.qml`, new file)**: QML `Item` with `progress: real` and `style: string` properties. Four sub-items visible-gated on `style`: Fade (black rect opacity ramp), Flash (white peak then black cut), Vignette (ShaderEffect with smoothstep circular alpha mask), Wipe (black rect top-to-bottom via height binding).

- **Tier 2 — Theme-native protocol (optional)**: themes declare `readonly property bool providesNativeScreenOff: true` + `readonly property int screenOffLeadMs` and implement three functions: `startScreenOff() / cancelScreenOff() / finalizeScreenOff()`. Only TV Static uses this for its CRT collapse.

- **State ownership**: all countdown logic lives in `ChargingScreen.qml` (the Popup that hosts every theme via `themeLoader`). Per-theme state drifted across dock cycles in earlier iterations; lifting state into ChargingScreen made each dock/undock cycle rebuild fresh because the outer `chargingScreenLoader` in `main.qml` destroys and recreates the entire Popup on `active=false/true`.

- **Trigger mechanism (critical — 3 iterations to get right)**:
  1. **First attempt — single-shot Timer with `running: someBinding`**: BROKEN. Qt 5.15 footgun — after a single-shot Timer fires, it internally sets `running = false`, which breaks the QML declarative binding on `running`. The Timer never re-arms. Documented in [QML property-binding docs](https://doc.qt.io/qt-5/qtqml-syntax-propertybinding.html) and the [Qt mailing list thread](https://groups.google.com/g/qt-mailing-lists-qt-qml/c/EzypFfhpoC0). Saved as `feedback_single_shot_timer_binding.md` memory for future sessions.
  2. **Second attempt — repeating 200 ms wall-clock poller**: works, but has baseline-drift issues. At cold boot the core's display-off counter starts before `Config.displayTimeout` is populated in QML. On battery-idle open, the core's counter has been running since last user activity while my baseline was popup-open time. Both cause the poller to fire too late (or never).
  3. **Final approach — event-driven via `Power.powerModeChanged`**: on `Normal → Idle` transition (the core's "display is dimming" signal), a one-shot `dimPhaseDelayTimer` schedules `startScreenOffEffect()` at `(measuredDimPhaseMs - leadMs)` from now. The dim-phase duration is measured empirically on each cycle: record `Date.now()` on Idle entry, subtract on Low_power entry, store in `measuredDimPhaseMs` (seeded at 3000 ms, clamped 500–30000). First cycle uses the seed; cycle 2+ lands the animation exactly at the Low_power moment with zero drift. The 200 ms poller is kept as a fallback guarded by `screenOffEffectActive`. *(Superseded 2026-11-03: the 200 ms poller fired `displayTimeout − lead` after its baseline, 0.8–1.9 s before the core's switch-off, so it usually beat this path and left a black, lit screen; and a measurement from the previous cycle is off by the core's one-second tick. `ScreenOffSync` now times the animation from the core's measured schedule and switches the display off when it ends; the poller and the measurement are gone. See the 2026-11-03 Session.)*

- **Empirical dim-phase measurement result**: on a UC3 at default settings, the dim phase is roughly 2.5–4 seconds between `Normal → Idle` and `Idle → Low_power`. The measurement self-corrects per device / per user config. *(Corrected 2026-11-03: the dim phase is half the display-off timeout, at least `T − max(T/2, 3)` s and up to 1 s more: 15–16 s at 30 s on a remote, measured in the core simulator for 5–60 s.)*

- **"Fire when undocked" cascade**: the master toggle alone isn't enough — the screensaver itself has to actually open on battery for the effect to ever play. Added a `root._shouldOpenOnIdle()` helper in `main.qml` that returns `true` if either the legacy `ScreensaverConfig.idleEnabled` or `(screenOffEffectEnabled && screenOffEffectUndocked)` is set. All four call sites (`idleScreensaverTimer.onTriggered`, `onPowerSupplyChanged` fallback, `onPowerModeChanged` reset-on-activity, `onClosed` restart-on-dismiss) use this helper. New `onScreenOffEffectEnabledChanged` / `onScreenOffEffectUndockedChanged` handlers call `_refreshIdleTimer()` for live reactivity.

- **Settings UI location**: `Settings → Power saving → Screen off animations` (not in the per-theme settings — they live next to the `Display off timeout` slider they depend on). Power.qml is upstream-derived; added a second `// Copyright (c) 2026 madalone` line and an `import ScreensaverConfig 1.0` at the top. Layout matches Power.qml's existing Item + absolute anchoring idiom (not the ColumnLayout-nesting style used elsewhere).

- **Defensive resets (belt-and-suspenders)**: the theme has its own `onDisplayOffChanged` handler that force-resets `u_tvOff = 0.0` on wake if the ChargingScreen dispatch somehow misses. `cancelScreenOff()` / `startScreenOff()` / `finalizeScreenOff()` all call `tvOffAnim.complete()` before imperative writes to flush any pending animation frames. `themeLoader.onLoaded` calls `item.cancelScreenOff()` unconditionally on a fresh theme instance to clear any carried-over state.

- **Config keys** (in `ScreensaverConfig`):
  - `screenOffEffectEnabled` (bool, default true)
  - `screenOffEffectUndocked` (bool, default false)
  - `screenOffEffectStyle` (string, default `"theme-native"`) — values: `fade`, `flash`, `vignette`, `wipe`, `sleepwave`, `genie`, `pixelate`, `dissolve`, `theme-native` *(list completed 2026-11-03)*
  - `screenOffEffectLengthMs` (int, default 800) — the drawn styles' length, settings slider 300–4500 ms; shortened at run time to fit the dim phase (`ScreenOffSync::fitLeadMs`). *(2026-11-03, "Animation length")*

- **TV Static's CRT collapse (the native implementation)**:
  - `SequentialAnimation` with two phases: `NumberAnimation` on `u_tvOff` from 0.0 → 1.0 over 800 ms (the collapse), then `PauseAnimation` for 500 ms (pure-black hold). Total duration = 1300 ms = `screenOffLeadMs`.
  - The 500 ms hold absorbs the poll jitter + any drift between my measurement and the actual core timing, so the user sees: collapse → black hold → display physically off, with no visible gap.
  - Shader collapse math: phase 1 (0–0.44) shrinks window height with quadratic ease-in (`mix(1.0, 0.003, p1*p1)`), phase 2 (0.44–0.81) shrinks window width, phase 3 (0.81–1.0) fades dot to black. Glow line (`mix(rgb, vec3(1.0), glow * 0.8)`) peaks during phases 1–2.

**3. Side improvements shipped alongside**

- **ThemeSelector.qml** — 5 themes no longer clip. Switched from `RowLayout` to `GridLayout { columns: 3 }` with `Layout.fillWidth` + `elide: Text.ElideRight`. Gives a 3+2 layout.
- **Date color picker** — new `clockDateColor` config in `ScreensaverConfig` (default `#d0d0d0`). Added to `CommonToggles.qml` as a full picker section (7 solid swatches + rainbow / rainbow+ / neon gradient presets) after Date size, before Clock position. `ClockOverlay.qml`'s `dateText.colorValue` now binds to `clockDateColor` instead of sharing `clockColor`.
- **DEV-only dock-fake helpers**: `Battery::setPowerSupply` made `Q_INVOKABLE`. `InputController::eventFilter` installs itself on `qApp` (app-level filter, runs before any modal popup focus capture) when `m_model == DEV` and toggles `Battery::setPowerSupply` on F12 key press. Lets the macOS dev build simulate dock/undock for testing anything gated on `Battery.powerSupply` without real hardware. No-op on real UC3 builds.

### Architectural decisions made this session

- **Repeating Timer + wall-clock polling beats single-shot + binding** for anything that needs to re-arm. Documented the footgun in `STYLE_GUIDE.md`-adjacent memory.
- **Event-driven triggers beat polling** when the signal exists. `Power.powerModeChanged` turned out to be exactly the signal we needed.
- **Empirical measurement beats guessing** when the signal gives you entry but not "imminent". The dim-phase measurement self-calibrates per device without any hardcoded constants.
- **Duck-typing protocol pattern extended**: the existing BaseTheme.qml convention (`"themes do NOT inherit from this type. Each theme declares these properties independently"`) is now used for the optional screen-off protocol too. Property checks use `hasOwnProperty`, function checks use the truthy `&&` pattern (following ChargingScreen's existing inconsistency — see lines 30, 31, 75, 76 vs 39, 92, 293, 342).
- **No C++ API for programmatic display-off exists.** `Power` singleton only has `powerOff()` (full power off) and `reboot()`. The core owns the idle timer and there's no way to force `Low_power` from QML. The empirical dim-phase measurement is the only clean way to sync the animation to the actual blank. *(2026-11-03: there is one: `core::Api::setPowerMode(LOW_POWER)`, used by the phantom-wake suppressor since v1.4.20 and now by `ScreenOffSync` at the end of the animation.)*

### Files changed (commit 7220569)

| Action | File |
|--------|------|
| New | `src/qml/components/overlays/ScreenOffOverlay.qml` |
| New | `src/qml/components/themes/TvStaticTheme.qml` |
| New | `src/qml/settings/settings/chargingscreen/TvStaticSettings.qml` |
| Modified C++ | `src/ui/screensaverconfig.h` (3 new global configs + 9 TV Static configs + `clockDateColor`) |
| Modified C++ | `src/ui/inputController.cpp` (F12 fake-dock filter) |
| Modified C++ | `src/hardware/battery.h` (Q_INVOKABLE `setPowerSupply`) |
| Modified QML | `src/qml/components/ChargingScreen.qml` (countdown poller + dispatch + Power.Idle event + dim-phase measurement + ScreenOffOverlay instance) |
| Modified QML | `src/qml/components/themes/BaseTheme.qml` (protocol documentation) |
| Modified QML | `src/qml/components/overlays/ClockOverlay.qml` (date binds to `clockDateColor`) |
| Modified QML | `src/qml/main.qml` (`_shouldOpenOnIdle()` helper + F12 note) |
| Modified QML | `src/qml/settings/settings/Power.qml` (Screen off animations section — upstream file, madalone copyright added) |
| Modified QML | `src/qml/settings/settings/ChargingScreen.qml` (TvStaticSettings conditional block) |
| Modified QML | `src/qml/settings/settings/chargingscreen/CommonToggles.qml` (date color picker section) |
| Modified QML | `src/qml/settings/settings/chargingscreen/ThemeSelector.qml` (3-col grid) |
| Modified build | `resources/qrc/main.qrc` + `resources_qrc_main_qmlcache.qrc` (register ScreenOffOverlay, TvStaticTheme, TvStaticSettings) |

Commit stats: 16 files changed, 1457 insertions, 25 deletions. +1 cleanup commit (`66b3132`): removed dead `tvStaticInputMode` config + empty `else` branch in poller.

### Memories saved for future sessions

- `project_screen_off_animation_system.md` — architecture reference
- `feedback_single_shot_timer_binding.md` — Qt footgun rule
- `reference_dev_launch.md` (from earlier in session) — macOS dev launch with `UC_TOKEN_PATH`

### Footguns worth remembering

1. **qmlcachegen + inline GLSL double quotes** — never put `"word"` inside GLSL comments when the shader source is a QML JS string literal. Use `-- word --` or `'word'`.
2. **Scanline sinusoid at integer pixel Y** — `sin(pixel.y * PI)` is always ~0 at integer coordinates. Use a step function (`mod(floor(y), 2.0)`) or a non-PI-multiple frequency.
3. **Single-shot QML Timer + `running:` binding** — breaks permanently after first fire. Use repeating Timer or event-driven signals.
4. **`hasOwnProperty` for QML-declared functions** — unreliable in Qt 5.15. Use truthy `&& item.funcName` checks for function existence, `hasOwnProperty` only for properties. (This codebase uses both inconsistently — match the existing convention per call site.)
5. **Popup lifecycle vs Loader lifecycle** — `chargingScreenLoader.active = false` destroys the entire ChargingScreen Popup. Popup `open()/close()` alone does not. For state that should reset on each dock cycle, lift it into ChargingScreen (the Popup itself) — the outer Loader destroys + recreates it on every `active` toggle.
6. **UC Remote community research finding**: there is zero prior art for ChargingScreen extensibility or pre-display-off animations in the `unfoldedcircle/remote-ui` ecosystem. Upstream `ChargingScreen.qml` is 60 lines with no theme system, no Loader, no extension point. This fork is the reference implementation.

---

## 2026-04-10 Session: Batch 2 screen-off animation styles (theme sampling)

Shipped as commit `dea996b`. Adds 4 new shared overlay styles to the screen-off animation system — three of which sample the underlying theme's rendering via a new `ShaderEffectSource` capture primitive introduced in this batch.

### What shipped

**1. ShaderEffectSource theme-capture infrastructure**

A single new `ShaderEffectSource` (`id: themeCapture`) in `src/qml/components/ChargingScreen.qml`, placed immediately after `themeLoader`. It mirrors the theme's rendered output into an offscreen FBO so sampling-based overlay shaders can read the theme as a `sampler2D` texture. Key properties:

- `sourceItem: themeLoader.item` — reactive binding, automatically picks up Loader reloads
- `hideSource: false` — theme keeps drawing in its normal position; the SES just mirrors the output
- `wrapMode: ShaderEffectSource.ClampToEdge` — no wrap artefacts at screen edges
- `visible: false` — the SES itself is never drawn; only its texture is sampled by other shaders
- `live: chargingScreenRoot.screenOffEffectActive && chargingScreenRoot._needsThemeCapture` — the offscreen FBO render pass only runs during an effect that actually uses the texture

A new `readonly property bool _needsThemeCapture` returns `true` only when `screenOffEffectStyle` is one of the three sampling styles (`genie` / `pixelate` / `dissolve`). For all other styles (fade / flash / vignette / wipe / sleepwave / theme-native), the SES stays dormant — zero GPU cost.

**FBO footprint:** 480 × 850 × 4 bytes ≈ 1.6 MB VRAM. Allocated lazily on first `live: true` transition and retained thereafter (freeing on `live: false` would force re-allocation each cycle for no real savings). Standard on Mali T-series; UC3 handles this trivially.

**2. Four new overlay styles (`src/qml/components/overlays/ScreenOffOverlay.qml`)**

A new `property variant source: null` on the overlay receives `themeCapture` from ChargingScreen. The three sampling styles bind it to their `ShaderEffect.source` (which Qt 5.15 auto-maps as `uniform sampler2D source`). Non-sampling styles ignore it.

- **Sleep wave (non-sampling)** — soft cyan gradient band travels top to bottom, leaving progressively darkened space behind it. Pure fragment-shader output using `qt_TexCoord0` and `u_progress` only, no texture reads. Visual: band at mid-screen crest with smoothstep falloff, top half above the crest darkens via a separate smoothstep. Feels like a gentle wave of night sweeping across the display.

- **Genie / zoom-to-corner (sampling)** — the theme content shrinks and slides toward a target corner (bottom centre). Implemented as an **inverse-scale-around-moving-center UV transform**:
  ```glsl
  float t = progress * progress;               // ease-in quadratic
  float s = max(1.0 - t, 0.001);               // scale: 1 -> 0 (clamped)
  vec2 center = mix(vec2(0.5), vec2(0.5, 1.0), t);
  vec2 sampleUv = (qt_TexCoord0 - center) / s + vec2(0.5);
  // step(...) mask for inside/outside the shrinking rect
  ```
  For each output pixel, this asks "if the theme is being shown as a rectangle of size `s` centred at `center`, what texture coordinate should I sample here, and am I inside that rectangle?" Outside the rectangle → black. Inside → sample the theme at the scaled position. At progress=0 it's a passthrough; at progress=1 everything but one pixel is masked to black.

  **First attempt was wrong and got fixed mid-session.** The initial version was `mix(uv, target, t)` which pulls every output pixel's *sample coordinate* toward the target — meaning at progress=1 the entire screen shows one bottom-centre pixel of the theme instead of shrinking. User reported "genie doesn't do anything we expect." The inverse-scale fix was a rewrite of the shader math, not just a tweak.

  **Limitation (acknowledged in the shader comment):** Qt 5.15 `ShaderEffect` is fragment-shader-only — no vertex-shader access — so this is a uniform shrink, not a fluid macOS-dock mesh-warp ribbon. It looks like a proper zoom-to-corner rather than a curl. A true mesh warp would require Qt 6 or a custom `QSGGeometryNode` with per-vertex deformation; deferred indefinitely.

- **Pixelate (sampling)** — quantise UV coordinates to a grid, sample the theme at the grid centre. Block size ramps from 0.5% to 8% of screen width over the first 80% of progress, then the pixelated output fades to black in the last 20%. Centre-of-block sampling (`+ blockSize * 0.5`) keeps the result crisp under `GL_LINEAR` filtering because the interpolation always lands dead-centre in each block cell. Qt 5.15 `ShaderEffectSource` doesn't expose a filter-mode toggle so `GL_NEAREST` isn't available; the centre-sample trick is the standard workaround.

- **Dissolve to noise (sampling)** — theme is blended with per-pixel hash noise (the same Inigo Quilez `hash12` function proven-on-device by TV Static), progressively shifting toward pure noise, then the noise fades to black in the last 35% of progress. Two-phase shader with clean transition math.

**3. Power saving menu style picker: 5 → 9 buttons in a 3×3 grid**

`src/qml/settings/settings/Power.qml` picker model expanded from 5 entries to 9 (adding `sleepwave`, `genie`, `pixelate`, `dissolve` before `theme-native`). The picker's parent container converted from `RowLayout` to `GridLayout { columns: 3 }` because 9 buttons in a single row at 480 px wide would compress labels to ~50 px each and be unreadable. Same grid pattern used for `ThemeSelector.qml` in Batch 1.

**Layout footgun hit and fixed mid-session:** the enclosing `Item { height: childrenRect.height + 40 }` wasn't reliably picking up the GridLayout's implicit height with anchor-based positioning — only 2 rows' worth of height were being reported at the binding time, so the subsequent Sleep timeout block was drawn overlapping the 3rd row of buttons. **First fix attempt** replaced `childrenRect.height` with `screenOffStyleRow.y + screenOffStyleRow.height + 20`. That still didn't work because `screenOffStyleRow.height` itself was returning the wrong value. **Final fix** sets the GridLayout's `height` to a literal: `3 * 44 + 2 * 6` (3 rows of 44 px buttons plus 2 × 6 px row spacing = 144 px). With both values deterministic (y from anchors + height from literal), the outer Item sizes correctly and everything below sits properly.

### Files changed (commit dea996b)

| Action | File | Change |
|--------|------|--------|
| Modified | `src/qml/components/ChargingScreen.qml` | Added `ShaderEffectSource { id: themeCapture; ... }` after themeLoader, added `_needsThemeCapture` readonly property, wired `source: themeCapture` on the existing ScreenOffOverlay instance |
| Modified | `src/qml/components/overlays/ScreenOffOverlay.qml` | Added `property variant source: null`, appended 4 new sub-items (Sleep wave + Genie + Pixelate + Dissolve), each visible-gated on its style name |
| Modified | `src/qml/settings/settings/Power.qml` | Expanded style picker model 5→9, converted RowLayout→GridLayout(columns:3), extended cycleOption arrays in Left/Right handlers, set explicit `height: 3*44+2*6` on the GridLayout, changed outer Item `height` binding to `screenOffStyleRow.y + screenOffStyleRow.height + 20` |

Total: 237 insertions, 6 deletions.

### Footguns added this session

1. **`childrenRect` doesn't reliably measure anchor-positioned Layouts** — if your Item's height depends on `childrenRect.height` and the children include a GridLayout (or other Layout) positioned by anchors rather than sized explicitly, the height may be under-reported. Fix: set the Layout's height explicitly, or use an explicit `children[i].y + children[i].height` expression instead of `childrenRect`.
2. **UV distortion ≠ mesh warp** — Qt 5.15 `ShaderEffect` is fragment-shader-only. Any effect that wants to deform content spatially must do it via UV distortion in the fragment shader, not per-vertex deformation. For a shrink-toward-target transform, the correct formula is inverse-scale around a moving centre (`(uv - center) / scale + 0.5`), NOT `mix(uv, target, t)` which produces uniform sampling at the target.

### What Batch 2 sets up for the future

The `ShaderEffectSource` infrastructure is a reusable primitive. Any future sampling-based effect (Batch 3 theme-native animations, e.g. Minimal digit crumble) can read from `themeCapture` without any further infrastructure changes. The `live` gate pattern (`screenOffEffectActive && _needsThemeCapture`) is the template for adding more sampling styles: just extend the `_needsThemeCapture` computed property to include the new style name and the SES will activate automatically.

Batch 3 (per-theme native animations) is the next natural extension:
- **Matrix rain fall-off** — rain accelerates downward and falls off the bottom edge. Natural fit for the existing `MatrixRainItem` C++ renderer; would add a new uniform to bias the per-stream velocity.
- **Starfield warp-out** — stars tunnel into the centre then collapse to a dot. Matches Starfield's visual language.
- **Analog clock hands sweep** — both hands spin rapidly to 12:00 then both fall to 6:00 as the face dims. Pure QML PropertyAnimation.
- **Minimal digit crumble** — the most visually complex. Digit characters detach pixel-by-pixel from the bottom and fall. Would benefit from Batch 2's theme-capture infrastructure: sample the rendered clock digits and apply a per-pixel particle dissolve.

---

## 2026-04-10 / 2026-04-11 Session: Batch 3 Analog (shipped) + Matrix (in progress, several iterations)

Long session covering Batch 3 Part 1 (Analog, **shipped as commit `884ab31`**) and Batch 3 Part 2 (Matrix, **uncommitted, multiple iterations, currently broken-but-safe**).

### Shipped: Analog theme native screen-off animation (commit `884ab31`)

Three-phase shutdown for the Analog clock theme — sweep all 3 hands forward to 12 o'clock (600 ms, OutQuart easing), fall clockwise to 6 o'clock + dim-to-black overlay (400 ms, InCubic), 300 ms black hold. Total 1300 ms = `screenOffLeadMs`. Configurable via `Settings → Screensaver → Shutdown hands` (one SCRN_STRING picker `analogShutoffHands`: "all" or "main"). In "main" mode the second hand fades opacity 1→0 during phase 1 instead of rotating.

**Mechanism**: direct `NumberAnimation` on `Item.rotation` with `Qt.binding()` restore on cancel. Phase 1's `from:` is set imperatively in `startScreenOff()` reading current live angles from `clock.hours/minutes/seconds`. Phases use `to: 720` (= 12 o'clock after at least one full forward rotation, since `Item.rotation` is a plain `qreal` with no normalisation — verified via `LoadingScreen.qml:202-203` precedent). The dim overlay is a standard QML `Rectangle { opacity: shutoffDim; visible: shutoffDim > 0.001; z: 100 }`.

**Settings UI**: new `AnalogSettings.qml` panel matching the `TvStaticSettings.qml` shape. Conditionally visible on `theme === "analog"`, plugged into `ChargingScreen.qml` settings page after `TvStaticSettings`. DPAD nav chains updated.

**Bundled fix in same commit**: `measuredDimPhaseMs` moved from a local `ChargingScreen` Popup property to `ScreensaverConfig.measuredDimPhaseMs` (QSettings-backed `SCRN_INT`). The Popup is destroyed on every undock (`main.qml:642` sets `chargingScreenLoader.active = false` in `onClosed`), which previously reset the empirical measurement to its 3000 ms seed on every docking — every dock cycle had a visible "black-but-display-on" gap when the actual dim phase didn't match the seed. Now persists across Popup destruction AND reboots: first dock calibrates against the seed, every subsequent dock reads the accurate measured value. **User confirmed**: dock 2 has no gap. *(Removed 2026-11-03, with the measurement: `ScreenOffSync` computes the dim phase from the display-off timeout.)*

**Bundled polish in same commit**: bumped `topMargin` 18 → 34 on the "Fire when undocked" and "Style" labels in `Power.qml` so the toggle switches no longer feel cramped against each other.

**Memory saved**: `project_chargingscreen_popup_state_persistence.md` — "any state that must survive undock/redock cycles must live in ScreensaverConfig (QSettings-backed), not as a local Popup property".

### Uncommitted: ChargingScreen safety timer (the heat-issue fix)

After Analog shipped and the user moved on to Matrix testing on **battery**, they reported: "after the screen animation the screen goes black but screen stays on. heat is back". The root cause turned out to be that on battery the UC3's core sometimes leaves the screensaver popup running with `displayOff = false` indefinitely after the Analog animation ends — the animation's final state (`shutoffDim = 1.0`) leaves a fullscreen black `Rectangle` overlay over a continuously-rendering scene graph, burning CPU/GPU and generating heat.

**Fix in `ChargingScreen.qml`**: `postAnimationSafetyTimer` — non-repeating `Timer` started in `startScreenOffEffect()` with `interval = _currentLeadMs() + 1500 ms`. On trigger, if `displayOff` is still false, calls `chargingScreenRoot.close()` which cascades to `chargingScreenLoader.active = false` in `main.qml:642` → entire ChargingScreen Popup destroyed → all theme rendering stops. Stopped in `cancelScreenOffEffect()` (user wake) and `finalizeScreenOffEffect()` (display physically blanked).

**User confirmed**: heat went away after this deploy. Power-mode polling via `/api/system/power` (the same UC3 core REST endpoint we use for installs, just `GET` instead of `POST`) showed clean `NORMAL → IDLE → LOW_POWER` transitions in both undocked and docked scenarios — average 5-10 seconds in each phase, no stuck states, battery stable. Two clean cycles were captured in the loop output (cycle 1 around 02:33–02:34, cycle 2 around 02:34–02:35).

**Worth saving**: `/api/system/power` returns `{mode, power_supply, standby_timeout_sec, standby_inhibitors}` where `mode ∈ {NORMAL, IDLE, LOW_POWER, SUSPEND}`. `standby_timeout_sec` is a per-state countdown that resets on transitions and on user activity, NOT a single global counter. There's no CPU/thermal endpoint in the UC core API — the `BatteryStatusResponse` schema only has `capacity`/`status`/`power_supply`. Verified against the official OpenAPI spec at `unfoldedcircle/core-api/core-api/rest/UCR-core-openapi.yaml`.

### In progress: Matrix theme native screen-off animation — FOUR iterations, currently broken

**The user wants**: rain physically drains off the grid via the simulation. Cascade = "rain falls all at once without new rain on the top, screen goes off". Drain = "all rain drains out of the screen".

**Iteration 1 — full C++ branches** (reverted): Added `m_fallOffActive` + `m_fallOffMode` to `RainSimulation` with three modes (cascade/drain/freeze), each branching `advanceSimulation()` to suppress spawns and/or accelerate streams. Added Q_PROPERTYs on `MatrixRainItem`. The user reported heat (which we later attributed to the timing-gap bug, not the C++). Reverted entirely while we debugged the heat issue. Settings panel already in place from this iteration.

**Iteration 2 — pure-QML opacity fade** (reverted): Stop the simulation tick (`running: false`) + fade `matrixRain.opacity` 1→0 over screen-off lead time. Tried to differentiate Cascade/Drain via easing curve only (`InCubic` vs `OutCubic`). User: "garbage" — easing differences are invisible to the eye, both presets looked identical. Also: `matrixRain.opacity` fade may not actually compose with the custom `QSGGeometryNode` shader's output, so the visual didn't always work.

**Iteration 3 — Rectangle overlay + structural difference** (reverted): Added a standard QML `Rectangle { opacity: shutoffDim; visible: shutoffDim > 0.001 }` overlay on top (reliable composition via standard `QSGSimpleRectNode`). Differentiated presets: Cascade froze the simulation (`running: false`), Drain kept the simulation running (`running: true`), both faded the overlay. User saw the Cascade freeze but Drain "didn't do anything Cascade didn't do" — they want the rain to actually drain, not be obscured by an overlay.

**Iteration 4 — `spawnSuppress` C++ flag (current, deployed at 03:23:27)**:
- `RainSimulation`: added `m_spawnSuppress` member + getter + setter. ONE new branch in `advanceSimulation()` at the inactive-stream respawn point: `if (m_spawnSuppress) continue;`. When false, code path is byte-for-byte identical to before.
- `MatrixRainItem`: added `Q_PROPERTY(bool spawnSuppress)` + inline setter forwarding to `m_sim`.
- `MatrixTheme.qml`: dropped Rectangle overlay, `shutoffDim`, `matrixRain.opacity` binding, `running: false` gate. `startScreenOff()` saves `matrixRain.speed`, sets `matrixRain.spawnSuppress = true`, and for cascade also sets `matrixRain.speed = 2.0` (max, C++ clamps). `cancelScreenOff()` restores both. Theory: simulation keeps ticking, no new streams spawn, existing streams drift off the grid naturally. Cascade accelerates this via the speed boost.

**Iteration 4 result**: User reports neither Cascade nor Drain shows any visible drain effect — display just goes off. The Cascade-freeze visual that worked in iteration 3 is gone (because we're no longer freezing). No drain motion is visible in either preset.

### Hypotheses for why iteration 4 isn't visible

1. **Timing gap** — `startScreenOff()` may be firing too close to actual `Low_power` for the drain to be visible. With `screenOffLeadMs = matrixShutoffDuration` (default 1300, user maxed to 2000), the animation has at most 2 s before the display blanks. If the user's existing matrix `speed` is already high, streams reach the bottom in <1 s normally; with cascade's max-speed boost, they may all drain in <500 ms — too fast to perceive against the previous frame.
2. **`startScreenOff()` not actually called for Matrix** — same dispatch chain Analog uses, but maybe Matrix doesn't hit `_themeProvidesNative()` for some reason (`hasOwnProperty` quirk?). Worth verifying with a debug indicator.
3. **`spawnSuppress` setter not actually reaching the C++ side** — maybe the QML→C++ property write fails silently. The `update()` call after `m_sim.setSpawnSuppress(true)` should signal a render but doesn't actually change anything visually if streams continue normally.
4. **Other spawn paths in `advanceSimulation()`** — maybe streams don't only respawn from the inactive-stream branch. `spawnStream()` might be called from `triggerChaosBurst`, `tap*` effects, or `processStreamGlitches` (e.g., direction-glitch spawn). I only guarded the inactive-stream branch.
5. **Speed boost too small to matter** — `matrixRain.speed = 2.0` from QML clamps via the C++ setter. If the user's matrix speed is already at the slider max (100 → m_speed=2.0), my "boost" is a no-op.
6. **The user's display-off timeout is short** — if `Config.displayTimeout` is e.g. 10 s and the previous Idle measurement landed around 3 s, the dim phase fires `Low_power` ~3 s after Idle entry. With `screenOffLeadMs = 2000`, animation starts at T=1000 ms and we have 2000 ms of "drain window" — but on this particular UC3 the dim phase may be shorter than expected, leaving sub-second windows.

### Next steps (resume after reboot)

**Immediate**: verify that `spawnSuppress` is actually getting set on the C++ side AND that there are no other spawn paths I missed in `RainSimulation`.

1. **Verify spawn paths** — grep `rainsimulation.cpp` for all `spawnStream(` call sites. Add `if (m_spawnSuppress) return;` (or skip) at every site, not just the one in `advanceSimulation()`.
2. **Verify dispatch** — temporarily add a `console.log("MatrixTheme.startScreenOff fired, mode=" + ScreensaverConfig.matrixShutoffStyle)` at the top of `startScreenOff()`. If the log doesn't appear in `lodgy`, the dispatch chain is broken (different bug). But: lodgy logging from QML may not be visible without explicit logging category setup — verify with the user first.
3. **Force a longer visible drain window** — maybe `screenOffLeadMs` needs to be much larger for Matrix specifically. Try `screenOffLeadMs: 3000` (3 seconds) hardcoded and see if the drain becomes visible. This would also tell us whether the current 1300-2000 ms range is the issue.
4. **Visible debug indicator** — add a temporary bright-coloured `Rectangle` (e.g., `color: "red"; opacity: 0.3`) that's visible only when `_screenOffAnimating === true`. If the red overlay never appears during a shutdown cycle, `startScreenOff()` is never being called (different bug). If it appears, the dispatch works and the issue is with the simulation modification.
5. **Check other spawn paths** — particularly `processStreamGlitches()` in `glitchengine.cpp` may spawn streams via direction-glitch or chaos events. Need to ensure those also respect `m_spawnSuppress` (or at least don't fire during the shutdown window).
6. **Consider giving up on speed boost** — if Matrix is already running fast, the boost doesn't help. Cascade's distinctive visual could come from a *different* mechanism: e.g., immediately deactivating ALL streams (set `s.active = false; s.pauseTicks = INT_MAX`) so they freeze in place AND don't respawn. The user's interpretation: "rain falls all at once without new rain on the top" — actually means the rain that's currently mid-fall continues to fall (because they're already moving), but no new rain enters. That's exactly what `spawnSuppress` does. The "all at once" might be an artifact of the user expecting all streams to be "in the middle" of their fall when the animation starts — not all at the top.

### Files state at session end (uncommitted, currently deployed at 03:23:27)

```
M resources/qrc/main.qrc                                                  (registers MatrixShutoffSettings)
M resources_qrc_main_qmlcache.qrc                                         (same)
M src/qml/components/ChargingScreen.qml                                   (postAnimationSafetyTimer — KEEP)
M src/qml/components/themes/MatrixTheme.qml                               (Tier 2 + spawnSuppress — broken visual)
M src/qml/settings/settings/ChargingScreen.qml                            (instantiates MatrixShutoffSettings)
M src/ui/matrixrain.h                                                     (Q_PROPERTY spawnSuppress)
M src/ui/rainsimulation.cpp                                               (1 new branch in advanceSimulation)
M src/ui/rainsimulation.h                                                 (m_spawnSuppress + setter)
M src/ui/screensaverconfig.h                                              (matrixShutoffStyle + matrixShutoffDuration)
?? src/qml/settings/settings/chargingscreen/MatrixShutoffSettings.qml     (NEW — picker + duration slider)
```

Latest deploy: `2026-04-11T03:23:27` (UI restart confirmed via `installed: true, active: true` JSON response).

**Don't lose the `ChargingScreen.qml` safety timer!** Even if we revert the rest of Matrix again, the safety timer is the heat-issue fix and the user explicitly confirmed it works. It applies to all themes via the shared dispatch path.

### UC3 power-mode polling reference (for future debugging)

```bash
# Single shot
curl -sS -u 'web-configurator:${UC3_PIN}' http://${UC3_HOST}/api/system/power
# returns: {"mode":"...","power_supply":...,"standby_timeout_sec":N,"standby_inhibitors":...}

# Continuous polling loop with battery
for i in $(seq 1 45); do
  ts=$(date +%H:%M:%S)
  pwr=$(curl -sS --max-time 3 -u 'web-configurator:${UC3_PIN}' http://${UC3_HOST}/api/system/power 2>&1)
  bat=$(curl -sS --max-time 3 -u 'web-configurator:${UC3_PIN}' http://${UC3_HOST}/api/system/power/battery 2>&1)
  echo "$ts  $pwr  $bat"
  sleep 2
done
```

Power modes: `NORMAL` (display on, user active) → `IDLE` (display dimmed, ~5-10s in this state) → `LOW_POWER` (display physically off) → `SUSPEND` (full system standby). Watch for `mode` getting stuck in `NORMAL` while the screen visually appears black — that's the safety timer's catch case.

---

## 2026-04-13 Session: Matrix theme-native screen-off removed, running-binding race fixed

**Context:** Shipped v1.2.0 earlier today with runtime slider wiring + tap master toggle + Mod 2 cleanup. Post-release, user reported the long-standing "black rain after cascade-wake" bug was still present, now fully reliable and reproducible across ALL screen-off effect styles (not just Matrix's "theme-native" cascade). User's words: *"this used to work just fine before we implemented the screen off animations."*

### What was wrong

Every prior attempt tried to *reconstruct* the sim state on wake: `drainCleanupPending` lazy flag, `resetAfterScreenOff()` method, `initStreams()` on wake, `setRunning(true)` force, `pauseTicks()` / `resumeTicks()` Q_INVOKABLEs. None held up through 3+ cycles on docked.

Three parallel exploration agents pinned the root cause: the `running` binding on Matrix and Starfield themes —

```qml
running: root.visible && !root.isClosing && !root.displayOff
```

— fires `setRunning(false) → setRunning(true)` in rapid succession in the same QML event-loop tick that also runs `onDisplayOffChanged`, `cancelScreenOffEffect()`, `theme.cancelScreenOff()`, and `setSpeed()`. Qt docs and KDAB are explicit: **property change notifier / bindings / onChanged handler order is NOT guaranteed**. When that race hits the scene graph's render thread, the first `updatePaintNode()` after wake can submit an empty `QSGGeometryNode` that persists indefinitely — black rain, despite the sim otherwise running fine. KDAB anti-pattern: "don't bind a custom `QQuickItem`'s runtime state to high-frequency property transitions".

### Fix

Drop `&& !root.displayOff` from the running binding. The sim keeps ticking through display-off. No pause/resume flip, no race, no empty-node frame. Qt's platform integration stops compositing when the display is physically off, so GPU cost is near-zero; `advanceSimulation()` costs ~4% of one core — acceptable.

This matches the pre-screen-off-animation-system behaviour that worked reliably for months.

### Matrix theme-native screen-off animation removed entirely

Earlier in the session I tried a pure-QML cascade overlay (a top-anchored black rectangle animating downward over the rain). User rejected it: *"ugly as fuck"*. Then tried a soft-gradient version. Still rejected. Removed the whole Matrix-native screen-off protocol:

- `providesNativeScreenOff`, `screenOffLeadMs` — gone
- `startScreenOff`, `cancelScreenOff`, `finalizeScreenOff` functions — gone
- `_screenOffAnimating` state + `onDisplayOffChanged` handler — gone
- `cascadeOverlay` rectangle — gone
- `MatrixShutoffSettings` settings page reference in ChargingScreen settings — removed (the QML file itself and the `matrixShutoffStyle`/`matrixShutoffDuration` config keys are left in place as inert tech-debt to clean up later)

Matrix now falls through to the shared `ScreenOffOverlay` (fade / pixelate / dissolve / etc.) selected in Power settings — same as Starfield and Minimal. The shared overlay styles were already working correctly; the bug was specific to the running-binding race that only affected themes with a ticking C++ QQuickItem.

### Other fixes in this session

- **`holdPauseTimer` binding-break** (`ChargingScreen.qml:517`): the hold-to-pause logic was writing `matrixRainRef.running = false` imperatively from QML, **permanently breaking** the running binding on the theme instance. Fixed by adding `Q_INVOKABLE pauseTicks() / resumeTicks()` methods on `MatrixRainItem` that stop/start the tick timer without touching `m_running` or the QML property — so the binding stays live for future display-off/wake cycles.
- **`postAnimationSafetyTimer`** (`ChargingScreen.qml:193`): was calling `chargingScreenRoot.close()` when the core's `Low_power` transition didn't arrive within `leadMs + 1500ms`. On undocked setups where `Low_power` never fires at all, this was closing the popup every cycle and dumping the user to the home screen on wake. Changed to set `chargingScreenRoot.displayOff = true` instead — popup stays alive, sim pauses via the (now-removed) displayOff binding path, next `Power.Normal` transition still brings it back cleanly.
- **Starfield `animTimer` running gate**: same fix — dropped `!displayOff` so the canvas timer keeps firing through display-off and doesn't race on wake.

### Dead code / tech-debt flagged for a future pass

The sim-reconstruction machinery from earlier in this session is still in the tree but now unreachable:

- `RainSimulation::resetAfterScreenOff()` + `m_drainCleanupPending` flag in `rainsimulation.h/.cpp`
- `MatrixRainItem::resetAfterScreenOff()` Q_INVOKABLE wrapper in `matrixrain.h/.cpp`
- The whole C++ drain-mode sweep wave (`m_drainMode`, `m_drainWaveRow`, `m_drainCleanupPending`, `setSpawnSuppress`, `setDrainSpeedMultiplier`) — was Matrix's cascade implementation; no QML caller now
- `MatrixShutoffSettings.qml` still exists in the tree + main.qrc but is never loaded
- `matrixShutoffStyle` / `matrixShutoffDuration` keys in `screensaverconfig.h` — harmless but unused

Not removed in this session because the user wanted the fix shipped and tested first. Separate cleanup pass later.

### Verification

User confirmed on device:
- Docked 5+ screen-off cycles → rain regrows every time
- Undocked cycle → rain regrows every time
- All shared screen-off styles work correctly
- Matrix shutdown settings section removed from Charging Screen settings as expected

Shipped as `v1.2.1`.

---

## 2026-04-13 (later) Session: v1.2.2 path-to-A + post-release polish

Big marathon session consolidating four user-reported regressions with a structural audit into batches 0 and A–G. Ended with v1.2.2 tagged + a handful of post-tag polish commits.

### Shipped as v1.2.2 (batches 0 and A–G)

**Batch 0 — 4 user-reported screensaver bugs + 2 regressions from v1.2.1:**

1. **"Close on wake" toggle ignored on undock** — `main.qml` had two sibling handlers: `Battery.onPowerSupplyChanged(false)` unconditionally called `close()` while `Power.onPowerModeChanged` correctly gated on `ScreensaverConfig.motionToClose`. One-line fix mirrors the existing check so both wake paths honor the same toggle. Template for the fix was the `tapToClose` check at `ChargingScreen.qml:494` — no new state, no new abstractions, just connecting the piece that was disconnected.

2. **Matrix/Starfield wake-black** — this is the follow-up to v1.2.1's wake-black fix and directly **reverses the tech-debt flag from the prior session entry above (line 1967-1975)**. That entry said `MatrixRainItem::resetAfterScreenOff()` was unreachable dead code. It wasn't dead — it was **designed but disconnected**: the C++ side was `Q_INVOKABLE`, the QML `cancelScreenOff()` protocol hook was documented in `BaseTheme.qml:35`, and the dispatch at `ChargingScreen.qml:162-163` was already defensive. The only thing missing was the `cancelScreenOff()` declaration on MatrixTheme and StarfieldTheme themselves. Added `cancelScreenOff()` to both (Matrix calls `matrixRain.resetAfterScreenOff()`, Starfield calls `canvas.requestPaint()`), plus a belt-and-suspenders `themeLoader.item.update()` call in `ChargingScreen.cancelScreenOffEffect()`. Also preemptively removed the latent `!root.displayOff` gates from TvStaticTheme's two Timer bindings — same pattern v1.2.1 fixed for Matrix/Starfield but never applied to TvStatic because users hadn't reported it there yet.

3. **"Idle screensaver OFF" had no effect** — the popup still opened after `idleTimeout` expired even with the toggle disabled. Gate was present on the happy path but missing on the idle-timer fallback path in `main.qml`. Added the same guard.

4. **Display-off gap on undock (3s late start, 7s display-on-after-blackout)** — cascade retimed so animation fires at `displayTimeout` after undock (not earlier), blackout-to-display-off gap now < 2 s.

**Thermal fix** — remote was getting noticeably warm during long docked sessions. `MatrixRainItem::setDisplayOff(true)` was stopping the render output but the internal tick timer was still firing, pegging ~4% of one ARM core at all times. Fixed `setDisplayOff()` to also `m_timer.stop()` and `m_gravity.stopAutoRotation()` during display-off; wake path in `setDisplayOff(false)` restarts both (plus `if (m_running && m_sim.gravityMode()) m_gravity.startAutoRotation();`). Verified cool-running on 10+ minute sustained dock.

**DPAD/touch direction respawn fix** — direction changes were imperatively resetting the sim state instead of routing through `GravityDirection::setDirection()` so the per-stream angle lerp could take over. Now direction changes bend the rain smoothly without respawning.

**Batches A–G (hygiene sweep, full details in plan file):**
- A: version sync CI gate, credentials scrubbed, 60 MB of build-artifact tree debt purged, `CRITICAL` landmine comment on the Qt 5.15 qmlcachegen binding race in AnalogTheme.
- B: strict warning flags (`-Wall -Wextra -Werror=format -Wold-style-cast -Wfloat-equal -Woverloaded-virtual -Wshadow`) with full cascade fixed in every custom `src/ui/*` file. No pragma suppressions.
- C: `.githooks/pre-commit` + `lupdate` i18n baseline + `docs/UPSTREAM_MERGE.md` playbook + CHANGELOG sync gate.
- D: clang-tidy in CI via `.github/workflows/tidy.yml`, tolerant baseline, starter ruleset.
- E: deleted dead `CFG_*` macro family, documented `SCRN_*` as canonical in `STYLE_GUIDE.md §6.6`, added four new QML theme lifecycle tests (`tst_starfield.qml`, `tst_minimal.qml`, `tst_analog.qml`, `tst_tvstatic.qml`).
- F: GPG release signing (`docs/RELEASE_SIGNING.md`, `scripts/verify-release.sh`), canary deploy with auto-revert (`scripts/deploy-canary.sh`) + local mock UC3 endpoint (`scripts/mock-uc3-api.py`).
- G: upstream merge rehearsal (fork is strict superset of `upstream/main@0586d45`, zero conflicts), `docs/A11Y_AUDIT.md`, two real translations (de_DE, fr_FR), CycloneDX `sbom.cdx.json`.

### Post-v1.2.2 polish (on `main`, unreleased)

Four additional fixes after the v1.2.2 tag, worth preserving for future debugging sessions:

#### First-boot button lockout fix (`ChargingScreen.qml`, commit `8d9c5ab`)

**Symptom:** on the very first dock after boot, no physical remote button would close the screensaver. Tap worked; every other button was dead.

**Diagnosis:** `onOpened` at `ChargingScreen.qml:289-292` wrapped `buttonNavigation.takeControl()` in an `if (themeLoader.item)` guard with the comment "prevents invisible Popup from consuming keys when the theme fails to render". Sounded defensive, was actually the bug: on first boot, `Popup.onOpened` can fire before the (async) Loader has realized its child item, so `themeLoader.item` is still null at that instant → `takeControl()` is silently skipped → main-app `ButtonNavigation` stays in control → no button handler reachable. Tap worked because it routes through a MouseArea, bypassing ButtonNavigation entirely.

**Fix:** drop the guard; always call `takeControl()` on open. Re-call in `themeLoader.onLoaded` as belt-and-suspenders in case the race ever goes the other way (onOpened fires before onLoaded). Stack push with the same scope is idempotent, so double-calling is safe. The "invisible Popup consuming keys" scenario the guard was guarding against is actually **better** UX with the guard gone — if the theme fails to load, any button press now closes the popup instead of leaving the user stuck on a blank screen with dead buttons.

#### MinimalTheme date rendering (`MinimalTheme.qml`, commit `c76bb1e`)

**Symptom:** date line under the clock was blank on Minimal theme. Reported after users noticed it missing.

**Path of wrong fixes before landing on the right one — this is the interesting part, because it walks through three subtly different Qt QML date-formatting APIs and two of them don't work:**

1. **Original (pre-Batch C):** hardcoded English `days[]` and `months[]` arrays + string concatenation. Worked, but no i18n.
2. **Batch C replacement:** `Qt.formatDateTime(new Date(), "dddd, MMM d", Qt.locale())`. **Silently returns blank.** The 3rd argument of `Qt.formatDateTime` is documented as `localeFormatOption`, which is a `Locale.FormatType` enum (like `Locale.LongFormat`), NOT a full `Locale` object. Passing `Qt.locale()` in that slot produces no output — the binding evaluates to empty string, Text renders nothing, date line disappears.
3. **First fix attempt:** `Qt.locale().toString(new Date(), "dddd, MMM d")`. **Renders literal `"[object Object]"`.** The QML `Locale` type has no `toString(date, format)` method, so the call falls through to `Object.prototype.toString()` which returns "[object Object]" verbatim. Visible on the dev env — the user screenshotted it and the literal string was the giveaway.
4. **Correct fix:** `new Date().toLocaleDateString(Qt.locale(), "dddd, MMM d")`. `Date.toLocaleDateString(locale, format)` is a **Qt QML extension on JS `Date.prototype`** (not the ECMAScript standard `toLocaleDateString`!) that accepts a Qt Locale object plus a Qt date format string and uses the locale's translated day/month names. Works correctly.

**Footgun to remember:** these three APIs look interchangeable but aren't. The order of preference in Qt 5.15 QML for "locale-aware date formatting with a format string" is:
```
new Date().toLocaleDateString(Qt.locale(), "dddd, MMM d")  // ✓ correct
Qt.formatDateTime(new Date(), "dddd, MMM d")               // ✓ works but uses default locale, can't override
Qt.formatDateTime(new Date(), "dddd, MMM d", Qt.locale())  // ✗ blank output
Qt.locale().toString(new Date(), "dddd, MMM d")            // ✗ "[object Object]"
```

#### Subliminal test determinism (`test_matrixrain.cpp`, commit `03ab271`)

**Symptom:** `subliminalStreamWritesGrid` test failed twice in a row on CI on commit `8d9c5ab`, but passed locally. Since `8d9c5ab` only touched `ChargingScreen.qml` (QML) and `test_matrixrain` is pure C++, it clearly wasn't a regression from the commit.

**Diagnosis:** `RainSimulation`'s default constructor seeds `m_rng` from `std::random_device{}()` (`rainsimulation.cpp:45`), so every CI run got different entropy. The test's 5-attempt retry loop (`for attempt in 0..5`) wasn't deterministic — unlucky seeds meant no streams matured enough (`histCount >= minTrail`) for `injectSubliminalStream` to pick a candidate, and 5 failed attempts tripped the `QVERIFY(injected)` assertion. Previous commits passed by luck.

**Fix:** reseed `m_sim.m_rng.seed(42)` and re-initialise streams after `setupItem()` — bypasses `std::random_device` entropy for this one test without changing production behavior. Bumped attempt budget 5 → 30 as belt-and-suspenders. Verified locally: 106/106 tests pass. CI green on subsequent runs.

**Footgun to remember:** any test that loops over random stream state needs either a deterministic seed or a generous attempt budget — `std::random_device` on CI runners produces genuinely unpredictable seeds. Pattern: `item.m_sim.m_rng.seed(<fixed>); item.m_sim.initStreams(...)` after `setupItem()`.

#### CI `tidy.yml` libicu56 fix (commit `1c1c45b`)

The clang-tidy workflow was failing on every push with `lupdate: error while loading shared libraries: libicui18n.so.56: cannot open shared object file`. Root cause: Qt 5.15's `lupdate`/`lrelease` require `libicui18n.so.56`, which Ubuntu 22.04 no longer ships. `qmake` auto-invokes `lupdate` when processing the `.pro` file's `TRANSLATIONS` section, so the whole `clang-tidy` job was failing at the qmake step before ever reaching tidy.

Fix: mirrored the existing libicu56 cache/build/install steps from `build.yml` into `tidy.yml`. Same pattern — download `icu4c-56_2-src.tgz` from the unicode-org releases, build it, install it, `ldconfig`. Cached in GitHub Actions so subsequent runs are fast.

**Footgun to remember:** any new GitHub Actions workflow that runs `qmake` against the project's `remote-ui.pro` file on Ubuntu ≥ 22.04 needs the libicu56 preamble. Don't forget, it'll fail before the interesting job content even starts.

### Mod 2 Avatar — archived on external project directory

Completely stripped from the repo on this session per maintainer decision to keep the release scope clean and stop carrying dormant code. Research preserved losslessly at `/Users/madalone/_Claude Projects/UC-Remote AVATAR Project/`:

- `AVATAR_PLAN.md` — canonical Mod 2 design doc (~95 KB, Phases A–D)
- `BrailleFont.ttf` — FreeMono subset U+2800-28FF (24 KB)
- `avatar_preview/` — Docker preview directory
- `test_braille.qml` / `test_braille_mapper.qml` — standalone QML prototypes
- `ASCII Base.md`, `ASCII Source.md`, `ASCII_Rick_base.md`, `ASCII_Rick_base_nodrool.md` — braille portrait art references
- `pre-strip-originals/` — lossless snapshots of every tracked repo file whose avatar sections were edited out (`CUSTOM_FILES.md`, `STYLE_GUIDE.md`, `SCREENSAVER-README.md`, `SCREENSAVER-IMPLEMENTATION.md`, `UPSTREAM_MERGE.md`, `.gitignore`, `glyphatlas.h/.cpp`)
- `FINDINGS.md` — index + resume-instructions for future Mod 2 work

Things stripped from the repo in this session:
- Full "Mod 2: Avatar System" section from `docs/CUSTOM_FILES.md`
- Avatar references from `STYLE_GUIDE.md` (examples, commit messages, mod anatomy, Q_PROPERTY keys)
- The "Dangling Mod 2 Avatar reference" heads-up block that used to live at the top of this file
- Avatar bullet from the `.gitignore` Mod 2 block
- Dormant braille charset support in `glyphatlas.{h,cpp}` (`loadBrailleFont()`, `CHARS_BRAILLE`, `buildBrailleChars()`, programmatic 2×4 dot grid rendering branch, all `charset == "braille"` branches in `build()` and `buildMetricsOnly()`)
- Avatar comment in `resources/qrc/main.qrc`
- Tracked prototype files: `ASCII Base.md`, `ASCII Source.md`, `ASCII_Rick_base.md`, `ASCII_Rick_base_nodrool.md`, `test_braille.qml`, `test_braille_mapper.qml`

Post-strip: cross-compile clean, deployed to UC3, matrix rain still renders for ascii/katakana/binary/digits charsets. Zero regression.

### Auto-rotate dev-env vs device quirk (investigated, not fixed)

User reported "auto-rotate works on the UC3 but not in the macOS dev env". After tracing: auto-rotate **does** start correctly in dev env (verified `config.ini` has `matrixGravity=true`, verified `setGravityMode(true)` → `m_gravity.startAutoRotation()` fires in `bindToScreensaverConfig`). The problem is that **every arrow key press in the dev env window silently kills auto-rotate** via `handleDirectionInput()` at `matrixrain.cpp:1188-1203`:

```cpp
void MatrixRainItem::handleDirectionInput(const QString &action) {
    ...
    m_interactiveOverride = true;
    m_gravity.stopAutoRotation();  // kills auto-rotate
    ...
}
```

On the UC3 device, you aren't physically pressing DPAD buttons while watching the screensaver, so auto-rotate runs uninterrupted. In the dev env, every stray keyboard arrow (navigating out of Settings, tabbing around) gets routed via ChargingScreen.qml's `sendDirection(...)` → `interactiveInput()` → `handleDirectionInput()` → stops the timer. Once killed, auto-rotate only restores via `handleRestoreInput()` (bound to double-tap/triple-tap center gestures), which the user won't trigger by accident in dev.

**Decision: accept as-is.** It's the designed manual-override behavior reacting to unintentional keyboard input. Workaround: in the dev env, enable auto-rotate, close Settings with the mouse only, don't touch keyboard arrows while watching Matrix. This isn't a bug on the device and doesn't need a patch — but it IS a future-debugging footgun worth flagging here in case someone hits the same confusion.

### Files state at session end

- **Tagged release:** `v1.2.2` covers the Batch 0 fixes + batches A–G hygiene sweep (DPAD respawn fix is the tip of the tag at `ca487c9`).
- **Post-tag on `main`:** avatar cleanup, clang-tidy CI fix, first-boot button lockout, MinimalTheme date fix, subliminal test determinism fix, README/docs refresh for the fork identity + screenshot regeneration, upstream re-check log, install doc pin with the revert-first callout, Jessica acknowledgment in README.
- **Forum post draft:** `/Users/madalone/_Claude Projects/uc-forum-post.md` — ready to post on unfolded.community.

### Footguns / decisions worth preserving

- `MatrixRainItem::resetAfterScreenOff()` and the `cancelScreenOff()` protocol hook on themes are the correct wake-refresh path. If a new theme ever adds stateful rendering (Canvas, QQuickItem, shader-backed FBO), it MUST declare `cancelScreenOff()` and wire it into its refresh — otherwise the v1.2.1 display-off-gate fix leaves it vulnerable to the same wake-black race that Matrix/Starfield had.
- `Date.toLocaleDateString(Qt.locale(), format)` is the only locale-aware date formatting API in Qt 5.15 QML that actually works with a format string. Neither of the two alternatives do — see the MinimalTheme section above.
- `Popup.onOpened` can fire before an async `Loader`'s `onLoaded`. Any code that depends on `themeLoader.item` at `onOpened` time needs either (a) unconditional dispatch that handles null gracefully, (b) re-dispatch in `Loader.onLoaded`, or (c) both. The button-lockout fix used (c).
- `std::random_device` on CI runners produces genuinely non-deterministic entropy per run. Any test that asserts on random-stream state needs a fixed seed or a very generous retry budget (20+ attempts).
- CI workflows that `qmake` the project on Ubuntu ≥ 22.04 need the libicu56 cache/build/install preamble — `qmake` auto-invokes `lupdate` via `TRANSLATIONS`, and `lupdate` is dynamically linked against `libicui18n.so.56` which Ubuntu 22.04 doesn't ship.
- Auto-rotate in dev env: any arrow key press kills it until an explicit restore gesture. Don't file this as a bug; it's the manual-override by design. Future debuggers: test auto-rotate in dev env with MOUSE NAVIGATION ONLY.
- Mod 2 Avatar research lives at `/Users/madalone/_Claude Projects/UC-Remote AVATAR Project/` — if the user ever wants to resume, start with `FINDINGS.md` there, not `git log`.

---

## 2026-04-14 Session: Atlas profiling + settings-freeze fix via deferred Loader

Follow-up session to the v1.2.2 path-to-A work. Started from a broad codebase audit, focused on two observed pain points: (a) the memory-file claim of "~8 s first dock / ~5 s repeat dock" on `buildCombinedAtlas`, and (b) a user-reported UI freeze when opening **Settings → Screensaver**. Shipped as commit `ef72b5c` on `main`.

### Atlas phase-timing instrumentation

Added `QElapsedTimer`-based phase timers around every phase of `MatrixRainItem::buildCombinedAtlas()`: SHA-1 cache key computation, 3× `GlyphAtlas::build()` layer passes (far/mid/near), `QPainter` compose blit into the combined atlas image, UV remap + `clearAtlasImage()` cleanup, and `syncLayerConfig()`. Also wraps the outer `updatePolish()` rebuild block and adds a first-paint timer in `updatePaintNode()` (fires once per `MatrixRainItem` instance, covers ctor-to-first-frame).

Phase results land in `m_lastBuildSummary` (a compact one-line `QString`) + matching `qCInfo(lcScreensaver)` log line. Exposed as `Q_PROPERTY(QString lastBuildSummary READ ... NOTIFY ...)` on `MatrixRainItem`. Rendered on-device via a small green text overlay at the top of `MatrixTheme.qml`, gated behind a new `SCRN_BOOL(debugAtlasOverlay, "charging/debugAtlasOverlay", false)` in `ScreensaverConfig`. The overlay toggle row sits in the General Behavior settings sub-page ("Atlas profiling overlay"), matrix-theme-only.

**Why a Q_PROPERTY rather than just the log line:** `lodgy` on the UC3 doesn't surface `qCInfo` output usefully (see memory `feedback_no_elapsed_timer.md`). The Q_PROPERTY path lets the overlay display the phase times directly on the device. The `qCInfo` log still fires for Docker preview / macOS dev sessions where stdout is reachable.

### Phase breakdown (on-device profiling, UC3 ARM64)

Measured four configurations by photographing the debug overlay on fresh dock cycles. All values in ms.

| Config | buildMs | composeMs | remapMs | totalMs | ctorToPaintMs |
|---|---|---|---|---|---|
| rainbow_gradient / katakana / size=39 / layers=on (user's preferred) | [459,635,911] | 1189 | 375 | **3569** | **3699** |
| rainbow / katakana / size=39 / layers=on | [315,419,586] | 757 | 250 | 2327 | 2468 |
| rainbow / katakana / size=16 / layers=on | [215,233,275] | 144 | 39 | 906 | 1056 |
| rainbow / katakana / size=16 / layers=off | [0,255,0] | 0 | 0 | 255 | 443 |
| any / any / any / **repeat dock** (cache hit) | [0,0,0] | 0 | 0 | **0** | **99–158** |

**Key findings:**

1. **The memory-file "~5 s repeat dock" claim is stale.** Actual repeat-dock ctor-to-first-paint is **99–158 ms** on current code — a 30-50× improvement, probably accumulated silently across v1.2.0 / v1.2.1 / v1.2.2 work. The static in-memory atlas cache in `buildCombinedAtlas()` is doing its job: cache-hit path is near-instant.
2. **Cold first-dock is ~3.5 s**, not 8 s. Memory file was optimistic by ~2×.
3. **`composeMs` is the single biggest phase of cold build — 33 % of total for the worst config.** Surprising — the audit had ranked it "-1ms suspect" before measurement. The 3× `QPainter::drawImage` blit composes a ~332 MB combined atlas image on ARM, which is ~66 MB of memcpy through ARM's memory bus plus allocation and eventual `free()` of the source layer atlases.
4. **Phase cost scales roughly quadratically with font size.** `composeMs` at size=39 is 1189 ms; at size=16 it's 144 ms (8.3× smaller for 2.4× smaller font, matches pixel area ratio). Layer build time scales similarly (2005 → 723 ms). This is why the "turn down fontSize" test probe from the audit was so effective: it's a free ~87 % reduction in cold-dock cost.
5. **Layers=on cost at size=16 is ~650 ms of overhead** vs layers=off. Mostly the 3× layer builds (215+233+275 = 723 ms) and compose+remap (183 ms).

### Path A decision (ship as-is)

Cold dock happens once per UI restart — a rare event. Repeat docks within a session are already fast. User confirmed preference for `rainbow_gradient + 39 + layers=on` (the slow config) for aesthetic reasons.

**Options evaluated:**

- **Tier B (eliminate compose step)** — render each layer as its own `QSGTexture` with 3 `QSGGeometryNode`s instead of compositing into one. Saves ~1189 ms compose + ~375 ms remap/free. ~1 day of work, medium risk. Gets cold dock to ~2 s.
- **Tier C (shader-side brightness)** — move brightness computation to the fragment shader via per-vertex alpha, reducing pre-baked brightness variants from 8 to 1. Saves ~83 % of rasterization cost. ~2-3 days, higher risk (touches shader + vertex emission). Gets cold dock to ~400 ms.
- **Tier D (background thread `buildCombinedAtlas`)** — move the rasterization off the main thread via `QtConcurrent::run`. Doesn't reduce CPU work, only hides it behind a brief "blank screen" on first dock. Ugly UX, acceptable fallback.

**Chosen: none.** The cost/benefit doesn't pencil out. 3-4 days of shader/material work to shave ~3 s off a rare event, when repeat docks (the common case) already run in ~150 ms, is premature optimization. A pro industry dev would ship this and move on. Debug toggle stays in the build for future investigations.

### Settings-freeze fix via deferred Loader

Second pain point from the audit: opening **Settings → Screensaver** produced a visible UI freeze. Root cause in `src/qml/settings/settings/ChargingScreen.qml`: the main `ColumnLayout` unconditionally instantiated **six** theme-dependent sub-pages then gated each with `visible: ScreensaverConfig.theme === "..."`. Qt compiled + bound + laid out every theme's entire settings sub-tree on every page open, even though only one was displayed. The matrix pair alone has > 100 child items across ~15 sliders + color pickers + switches + repeater rectangles.

**Fix:** wrap each theme sub-page in a `Loader` so only the active theme's content exists at any given moment.

```qml
Loader {
    id: matrixAppearanceLoader
    Layout.fillWidth: true
    active: ScreensaverConfig.theme === "matrix"
    asynchronous: true
    visible: status === Loader.Ready
    sourceComponent: matrixAppearanceComponent
}
```

The `visible: status === Loader.Ready` binding does double duty: it hides the item during async load (Qt 5.15 Loader best practice per `doc.qt.io/archives/qt-5.15/qml-qtquick-loader.html`) AND excludes inactive Loaders from the parent `ColumnLayout`'s `spacing: 20` when `status === Null` (so there are no dead gaps between siblings when a theme is off).

**Also in the same refactor:**

- Extracted the two inline theme sections (`starfieldSettings`, `minimalSettings`, ~300 lines total inside `ChargingScreen.qml`) to their own files `StarfieldSettings.qml` and `MinimalSettings.qml` matching the existing pattern of the other four sub-pages. Translation `.ts` files re-generated accordingly.
- Dropped the orphaned `matrixShutoffSettings.visible ? matrixShutoffSettings.lastFocusItem : ...` branch from `generalBehavior.navUpTarget`. Commit `47b6d59` added `MatrixShutoffSettings.qml` for a matrix cascade screen-off animation; the animation was later ripped out when `MatrixTheme.qml` dropped `providesNativeScreenOff`, but the file, its `matrixShutoffStyle` + `matrixShutoffDuration` SCRN_* config entries, the qrc entry, the translation strings, and the `navUpTarget` reference were all left behind as cruft. The nav-branch cleanup is the only one in this commit; a full dead-code sweep is a separate task.

User confirmed the result on device: "*settings show up correctly now... screensaver menu is back and load is significantly faster*".

### The `required property` + `Loader` trap (burned on first deploy)

First attempt at the Loader refactor used `source: "qrc:/..."` + `onLoaded: item.settingsPage = chargingScreenPage`. Deployed, shipped, user opened settings, and **all sub-page content was invisible**. Matrix theme was hit worst because it has two Loaders (appearance + effects); user reported "all color settings are gone... in matrix all effects and other settings are completely gone!".

**Root cause:** every theme sub-page declares `required property Item settingsPage`. Qt 5.15 enforces `required property` at **construction time** — the property must be bound before the QML component finishes instantiating. Setting `item.settingsPage` in `onLoaded` is too late; the required check fails, the Loader's `item` stays `null`, no content renders. All the cross-references to `loader.item.firstFocusItem` in the focus chain resolve to `null` as well, so the focus chain silently falls through to the fallback branches. The sub-pages appear to have been "deleted" from the user's perspective.

**Fix:** use `sourceComponent:` pointing to an inline `Component { ... }` block declared earlier in the same file, with declarative property bindings on the sub-page:

```qml
Component {
    id: matrixAppearanceComponent
    ChargingScreenComponents.MatrixAppearance {
        settingsPage: chargingScreenPage
        Layout.fillWidth: true
        navUpTarget: commonToggles.lastFocusItem
        navDownTarget: matrixEffectsLoader.item
                     ? matrixEffectsLoader.item.firstFocusItem
                     : generalBehavior.firstFocusItem
    }
}

Loader {
    id: matrixAppearanceLoader
    ...
    sourceComponent: matrixAppearanceComponent
}
```

`Component { }` allows declarative property binding at construction time, which satisfies the `required property` contract. Cross-references (`matrixEffectsLoader.item?.firstFocusItem`) are declarative ternaries that reactively re-evaluate once the sibling Loader's `item` becomes non-null.

Logged as a feedback memory (`feedback_menu_changes_dev_preview.md`) so future sessions catch it earlier — dev-env preview before UC3 deploy is now the standing rule for menu/UI changes.

### Subtle build-system gotcha: `qrc` changes require `qmake`

On the first local build after adding `StarfieldSettings.qml` + `MinimalSettings.qml` to `resources/qrc/main.qrc`, the macOS native build **failed at link time**:

```
Undefined symbols for architecture x86_64:
  "QmlCacheGeneratedCode::_settings_settings_chargingscreen_MinimalSettings_qml::qmlData"
  "QmlCacheGeneratedCode::_settings_settings_chargingscreen_StarfieldSettings_qml::qmlData"
```

`qmake` auto-generates `qmlcache_loader.cpp` based on the qrc contents. Editing the qrc without re-running `qmake` leaves `qmlcache_loader.cpp` stale — it expects the new symbols but the Makefile doesn't yet know to emit `.o` files for them via `qmlcachegen`. **Fix: re-run `qmake` after any `resources/qrc/*.qrc` edit**, then `make`. The second rebuild passed cleanly.

Worth memorializing: any future work that touches qrc entries should trigger a full `qmake && make` cycle, not just an incremental `make`.

### UC3 install-persistence quirk (tentative, one observation)

After the successful sourceComponent fix deploy, the user rebooted the remote and reported **the screensaver menu was missing**. Redeploying the same tarball with no code changes restored it. Not enough data to know whether UC3 UI installs reliably survive full reboots or whether there's a specific trigger that loses them. Flagged here as a potential gotcha to watch for — **if it happens again, save as a confident memory**.

### Files modified (commit `ef72b5c`)

- `src/ui/matrixrain.h` + `.cpp` — `QElapsedTimer` phase instrumentation, `lastBuildSummary` Q_PROPERTY, ctor timer for ctor-to-first-paint measurement
- `src/ui/screensaverconfig.h` — `SCRN_BOOL(debugAtlasOverlay, ...)`
- `src/qml/components/themes/MatrixTheme.qml` — debug overlay text strip, gated on `ScreensaverConfig.debugAtlasOverlay`
- `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` — new toggle row, focus chain updated
- `src/qml/settings/settings/ChargingScreen.qml` — 6× `Loader` wrappers via `sourceComponent:` + inline `Component { }`, dropped dead `matrixShutoffSettings` nav branch, inline `starfieldSettings` and `minimalSettings` blocks removed
- `src/qml/settings/settings/chargingscreen/StarfieldSettings.qml` *(NEW)* — extracted from inline
- `src/qml/settings/settings/chargingscreen/MinimalSettings.qml` *(NEW)* — extracted from inline
- `resources/qrc/main.qrc` — two new entries
- `resources_qrc_main_qmlcache.qrc` + `resources/translations/*.ts` + `version.txt` — qmake-regenerated artifacts

### Footguns / decisions worth preserving from this session

- **`Loader { source:  ...; onLoaded: item.xxx = ... }` does NOT satisfy `required property`**. Required properties are enforced at construction time. Any sub-page using `required property Item X` must be instantiated via `Loader { sourceComponent: inlineComponent }` with a `Component { TheSubPage { X: value } }` declaration in the parent file. Declarative bindings at construction time are the only way to pass values into a required property.
- **`Loader.visible: status === Loader.Ready` is the canonical Qt 5.15 idiom** for async-loaded content inside a layout. It both hides the item during async load AND excludes inactive Loaders from the parent `ColumnLayout`'s spacing, preventing dead gaps between siblings when items are conditionally loaded.
- **`qmake` regeneration is required after any `resources/qrc/*.qrc` change.** Incremental `make` alone will leave `qmlcache_loader.cpp` references dangling and produce a hard-to-read linker error.
- **`buildCombinedAtlas` compose step is O(atlas_area) and dominates cold-build cost at large font sizes.** If future work needs to make cold-dock instant, Tier B (eliminate compose via per-layer `QSGTexture`s) is the highest-ROI fix — ~1 day of work for ~1.5 s savings at the user's preferred config. Don't bother with Tier C (shader brightness) unless Tier B proves insufficient.
- **The static in-memory atlas cache in `buildCombinedAtlas` is load-bearing.** It's what makes repeat docks fast. Disk caching was tried twice and failed on UC3 (see `project_atlas_cache.md`). Any future work that changes atlas sizing or content must preserve the `s_cacheKey` SHA-1 match contract.
- **Translation `.ts` files update in lock-step with QML file moves.** Extracting an inline `ColumnLayout { ... }` to its own `.qml` file moves all its `qsTr()` strings from the parent context to the child context. Running `qmake` on a refactor like this will produce a large `.ts` diff that looks scary but is entirely legitimate — commit it alongside the code.
- **Lodgy still doesn't surface `qCInfo` output usefully on UC3.** The `lastBuildSummary` Q_PROPERTY + debug overlay pattern is the correct long-term readout path for any future on-device profiling. Don't add new `qCInfo` calls expecting to read them on device.
- **UC3 "menu changes need dev-env preview"** (new standing rule as of this session): any QML edit under `src/qml/settings/settings/*`, `src/qml/components/*Screen*`, `src/qml/components/themes/*`, or `src/qml/components/overlays/*` must be tested in the macOS dev env OR Docker preview BEFORE deploying to the physical UC3. The first Loader deploy was broken and would have been caught instantly with a dev-env check. Logged as `feedback_menu_changes_dev_preview.md` in auto memory.

### Audit item closed: ScreensaverConfig QSettings caching — not worth doing

An earlier audit flagged the `ScreensaverConfig` macro-expanded getters as "the biggest remaining runtime win" — the claim was that every `m_settings->value()` call in the SCRN_BOOL/INT/STRING macros hit disk I/O, and that caching the results in member variables would save meaningful time. Queued as the next focused refactor after the settings-freeze Loader work.

Before entering plan mode for the refactor, the core assumption was verified against Qt 5.15 source + actual call sites in the codebase. **The audit was wrong on two independent counts**:

1. **`QSettings::value()` does NOT hit disk** on the Qt 5.15 INI backend. The file is parsed once on `QSettings` construction into a `QHash<QString, QVariant>` in RAM. Subsequent `value()` calls are O(1) lock-free hash lookups on the read path (~1 µs on ARM64), not disk I/O, not mutex-contended, not system calls.

2. **`ScreensaverConfig` getters are not called in per-frame hot paths.** `MatrixRainItem::bindToScreensaverConfig()` (`src/ui/matrixrain.cpp:240-325`) calls ~127 getters **once** at dock init, then wires ~80 signal-handler lambdas that only fire on config changes. The per-frame `tick()` / `updatePaintNode()` path reads from `m_sim.speed()` / `m_sim.density()` / etc. — `MatrixRainItem`'s own member variables, **not** ScreensaverConfig. The values are already cached in the item's own state via the setters that fire on signal emission.

**Total per-dock cost of all ScreensaverConfig getter calls: ~127 µs one-time.** At ~1 µs per lookup × 127 getters during `bindToScreensaverConfig`. Zero per-frame cost. Zero steady-state cost. A rounding error relative to the ~500-700 ms QML binding cascade cost at dock init.

**The refactor has real risk, not just marginal benefit.** The 5 hand-written non-macro Q_PROPERTY blocks for `matrixColor` / `matrixSpeed` / `matrixDensity` / `matrixFade` / `matrixTrail` (in `screensaverconfig.h:54-92`) exist specifically as the fix for the Qt 5.15 MOC signal-to-signal chain bug from commit `47b6d59`. Mixing macro-expanded `Q_SIGNALS` blocks with a separate `signals:` block later in the class broke indirect signal routing to QML bindings silently — sliders for speed/density/trail/fade/color had zero runtime effect until the setters were rewritten to dual-emit both the raw and transformed NOTIFY directly from the setter body. **A naive cache refactor that re-macroizes these properties would reintroduce the exact bug.**

**Verdict: skip the refactor, document the finding.** The audit was based on two false premises. The existing macro-based design is efficient enough (one-time cost at dock init, no per-frame cost, no hot-path impact). The complexity and MOC-bug risk of a cache refactor are non-trivial for zero measurable benefit. The macro header at `src/ui/screensaverconfig_macros.h` now carries a block comment warning future sessions not to re-litigate this without measuring first, and `src/ui/screensaverconfig.h` carries a block comment protecting the 47b6d59 dual-emit fix from well-meaning macro-conversion attempts.

**Guidance for future audits**: before flagging a `QSettings`-backed getter pattern as a perf problem, verify (a) the backend (INI vs native — INI is always in-memory), (b) that the getters are actually in per-frame hot paths (most config getters are not), and (c) that the savings would be measurable (~µs-scale savings at one-time init are rounding errors).

---

## 2026-11-02 Session: rain in every lane + Rain layers occlusion

**Status:** implemented, unit-tested, checked in the full-app simulator (CHANGELOG v1.6.2; see "Full-app simulator" below) and on the remote: a test build (`1.6.1-rainfix`, pinned Qt 5.15.19 toolchain) ran on firmware 2.12.0 on 2026-11-02 and the owner confirmed the rain looks right. Its log shows the `lanes:` fields and the `Layer occlusion` lines and no new warnings. The CPU cost on the remote's ARM is not measured. Plan approved by the owner on 2026-11-02; scratch scripts and results are in the local, gitignored `logs/matrix_ab/` folder.

On 2026-11-01, right after v1.6.1 was installed, the owner photographed "weird lines" in the Matrix rain: columns where the characters squeeze together into a solid strip. The investigation found two separate problems, both present since v1.2.0.

### Root cause 1: a stream never left its first lane

- A cardinal stream's **lane** is its position across the direction of travel: its column for down/up rain, its row for left/right rain.
- `initStreams` creates `N = max(1, int(max(cols, rows) × density))` streams, and it gave stream i `headCol = i % cols` and `headRow = i % rows`. For cardinal rain with gravity off, `spawnStream` re-set only the travel axis, so each stream kept lane `i % lanes` for good. With fewer streams than lanes, the lanes from N up never rained; with more, the extra streams doubled up on the first lanes (the left side or the top).
- Introduced by `1266974` (2026-04-07, the full-screen grid), so present in every release since v1.2.0. Diagonal rain (a random entry cell) and gravity mode (a coprime walk over all cells) were not affected.
- Measured at 480 × 850, font 16 (the single-layer and mid grid is 36 × 65):
  - **Left/right rain at Column density 70** (the default): 45 streams for 65 rows. Rows 45–64 never rained; in the simulator the rain ended at a hard edge at y ≈ 590 in all 12 shots, leaving about 260 px dry.
  - **Down/up rain at Column density 55 or lower**: `int(65 × density)` is below the 36 columns. At 30 there were 19 streams on columns 0–18, and columns 19–35 (17 of 36) never rained.
  - **Rain layers at Column density 70**: the far grid (60 × 106, density × 0.35) had 25 streams for 60 columns and never rained right of x ≈ 200; the near grid (26 × 47, density × 0.25) had 8 for 26 and never rained right of x ≈ 148. For down rain the far grid is short of streams below a Column density of about 160, the near grid below about 220.
  - **The owner's settings** (katakana, font 30, Column density 210): the near grid had 13 streams for 14 columns, so column 13 (x ≈ 446–480) never rained.
  - **Gravity turned off without a re-init** (a DPAD direction, then closing the screensaver): streams that gravity had steered off the grid kept their off-grid lane and rained where nothing is drawn. On the old code, 22 of 42 streams in `gravityOffWithoutReinitKeepsStreamsVisible` never came back.

### Root cause 2: the three Rain layers grids are see-through

- Rain layers (`charging/matrixLayersEnabled`) draws three grids, far, mid and near at 0.65×, 1× and 1.35× the font size, into one blended draw call in painter's order: far trails, mid trails, mid residual glow, near trails, then the mid overlays. Nothing hid a farther grid behind a nearer one, so wherever a column of one grid lies within a few pixels of a column of another, their characters interleave into a strip with no gaps.
- At the owner's font 30 the near column pitch (34.29 px) is exactly twice the far pitch (17.14 px), so every near column lies about 2 px from a far column, and mid and near ink centres line up within 5 px at x = 98, 200, 272, 302 and 374. In the simulator shots, 7 of the 8 strongest strip windows fell on those columns. At font 16 with katakana the near ink (0.85 × 22 px = 18.7 px) is wider than the near column pitch (18.46 px), so every mid column lies under some near column.
- Not caused by the Qt 5.15.19 toolchain of v1.6.1: 192 of 192 deterministic frames are identical with the old and the new Qt. Rain layers has drawn this way since v1.2.0.

### Fix 1: the lane model (`src/ui/rainsimulation.{h,cpp}`)

For cardinal rain with gravity off, `spawnStream` now sets the lane at every spawn. Gravity mode and diagonal rain are unchanged.

- **The walk:** `goldenLane(k, n) = ((k mod n) × coprimeGoldenStep(n)) mod n`. The step is about 0.618 n, nudged up until it is coprime with n, so k = 0 … n − 1 visits every lane once and consecutive k land far apart. No random numbers.
- **Dense** (at least one stream per lane, and every spawn from `initStreams`): stream i keeps `goldenLane(i)` for good (`StreamState::ordinal` holds i). This looks as before, except that the streams beyond one per lane are spread over the whole width or height instead of doubling up on the first lanes.
- **Sparse** (fewer streams than lanes): every respawn takes the next lane of the walk, `goldenLane(m_spreadCursor++ mod lanes)`, so any `lanes` consecutive respawns cover every lane. `initStreams` starts stream i on `goldenLane(i)` and the cursor at N, so the first respawns fill exactly the lanes that start out dry.
- **The colour follows the lane** when Color layers is off and the atlas has several colours (Rainbow, Rainbow+, Neon): the hue is `goldenHue(lane + lap × lanes)`, with lap = `ordinal / lanes` for dense lanes and 0 for sparse ones. That is the hue the old layout gave that column (or row) and rank. A dense stream keeps its colour; a sparse stream takes its new lane's colour at every respawn. With Color layers on, the hue is still re-rolled at every spawn.
- The dense/sparse choice is made at every spawn with the current direction's lane count, so a direction change, or gravity turned off without a re-init, is covered. A stream whose lane is off the grid (after gravity, or a tap spawn) gets an on-grid lane at its next respawn.
- **Random numbers:** the lane model draws no random numbers, but with direction glitches or messages on, later draws diverge from pre-change runs, so seeded frames are only comparable across the change with glitch and messages off. (A direction-glitch trail starts at a stream's trail cell and draws glyphs only while it is on the grid, and no head glyph is drawn on message cells; both depend on where the lanes are.)
- The `initStreams` INFO line ends with `lanes:`: the lane count for the current direction, or `-` for diagonal rain and gravity mode.
- Look only, no setting, key or API change: sparse grids move a stream to a new lane every cycle and cover the whole screen, dense grids spread their extra streams evenly, and in Rainbow, Rainbow+ and Neon with Color layers off a stream's colour follows its lane.

### Fix 2: nearer grids hide the farther grids' characters (`src/ui/matrixrain/layerocclusion.{h,cpp}`, `layerpipeline.{h,cpp}`, `src/ui/glyphatlas.{h,cpp}`)

The owner chose this option (nearer layers hide the characters behind them) and, on 2026-11-02, the threshold "bright part only" (θ = 0.30).

**The rule**

- **Occluders** are near and mid trail characters that are drawn: they won their cell, their glyph is real (not a −1 cascade blank, not the message space glyph), their UV index is in range, and no nearer occluder hides them. Their trail-fade level must be at most `maxLevel = floor((1 − θ) × (levels − 1))`, with θ = `OCCLUDER_MIN_TRAIL_BRIGHTNESS` = **0.30**: level 10 of 16 in the single colours, 4 of 8 in Rainbow and 3 of 6 in Rainbow+ and Neon, which is about the first 10 characters of a trail at the default Trail fade. The fade level is taken after head glow, stream flash, glitch brightness and message flash, and before the Color-layers grading, so it means the same in every colour mode. A θ above 1 turns the occlusion off.
- **Hidden** are far trail characters under a mid or near occluder, and mid trail characters and mid residual glow under a near occluder. "Under" means that the centre of the farther character's ink lies inside the nearer character's ink box, edges included. The near grid is never hidden.
- **Not involved:** the overlays drawn after the near grid (glitch trails, tap bursts and ripples, message flash, message and tap overlays) are never hidden and hide nothing. Mid residual glow can be hidden but hides nothing. A trail character that a glitch, a message flash or a stream flash lights up is a lit trail character and hides like one.
- **Why not θ = 0** (every character hides what is behind it): default trails are longer than the screen is tall, so the far grid would almost disappear; the analysis gave about 10–20 % of far characters left with katakana. At 0.30 the faint tails stay see-through.

**Near first.** The count marks the near grid's occluders first, then the mid grid's. Before it marks a mid character it asks `LayerOcclusion::isCellHidden`, at the renderer's own ink centre with the Color-layers shift, whether a near occluder hides it: a hidden mid character is not drawn, so it does not hide anything either. The count's total is a sum of per-grid counts, so the order changes nothing there. *(The first implementation marked mid before near. The review found far characters vanishing behind mid characters that were not drawn: about 2 per frame at the owner's settings with Color layers on, 13 at font 16 and Column density 500.)*

**Ink boxes.** No measured ink box exists (font metrics are unreliable on the remote's ARM build), so the boxes use the atlas's spacing ratios, centred in the glyph's `glyphW × glyphH` quad (the atlas draws every glyph centred): **full width** 0.85 × 0.85 em for kana, **half width** 0.55 × 0.85 em for ASCII glyphs, which are every glyph of the ascii, binary and digits charsets, katakana's ten digits and the 37 appended message glyphs. The class comes from the character (East Asian Width: below U+0080 is narrow) and is stored per glyph by `GlyphAtlas::build()` and `buildMetricsOnly()` (`isHalfWidth()`), so it travels with the atlas-cache copy and a lookup never allocates. *(The first implementation boxed every katakana glyph at full width. The digits are 18–20 % of the occluders with katakana, and the review found their oversized boxes behind about 5–7 % of all hidden far characters.)*

**Color layers.** Far-band streams (`depthFactor < 0.93`) are drawn `LAYER_FAR_BAND_SHIFT` (0.35) column spacings to the right of their cell. An occluder's box and a hidden character's centre both use the drawn position, so the mask holds one bit per shift and width class, 4 bits per cell. The trail renderer takes the shift from the same constant, so the drawing and the occlusion cannot drift apart.

**The quad cap.** A frame whose count is over the 16,383-quad cap hides nothing: the count closes the frame (`endFrame()`). In such a frame `emitQuad` drops the frame's last quads (the overlays, then the near trails), occluders included, and without the guard characters vanished behind occluders that were never drawn (review: about 786 per capped frame at font 10, Column density 500, Color layers on). Only the smallest fonts with the highest densities get there, and there the count can straddle the cap, so the hiding switches on and off from frame to frame (review: katakana, font 10, Column density 500, Color layers on: 18 of 30 sampled frames over the cap; font 12: 14 of 30). The owner's settings stay far below the cap. The far-first budget under "Follow-ups" would remove this. The per-grid drawn counter counts a quad only when `emitQuad` actually wrote it.

**Unchanged:** Rain layers off (the single-layer renderer has no occlusion), the material, the single draw call, the quad count and the overlays. The module is listed in all six build files that compile `layerpipeline.cpp` or lint it: `remote-ui.pro`, `test/matrixrain/matrixrain_test.pro`, `test/matrixrain/CMakeLists.txt`, `test/integration/matrixrain_integration_test.pro`, `test/matrixrain_preview/matrixrain_preview.pro` and `.github/workflows/tidy.yml`.

**Logging** (`qCInfo(lcScreensaver)`, never per frame; on the remote: `/api/system/logs?s=custom-ui&p=7`): a `Layer occlusion: theta 0.3, size 480x850, ink full/half x height | far 60x106 glyph … maxLevel -1/16 | mid … | near …` line on every (re)configure, and a `Layer occlusion first frame (trails + residual glow): far … drawn … hidden | mid … | near …` line on the first frame after it. That frame comes right after the init, so its counts are small.

### Why the hiding is done on the CPU

The rain is one `QSGGeometryNode` with one blended material, drawn in one call. Qt Quick's default renderer draws opaque batches front to back with depth writes, then turns depth writes off for the alpha-blended batches, and it gives each node a single z: "giving each primitive a unique z position" and "Once opaque primitives have been drawn, the renderer will disable `glDepthMask`, enable `GL_BLEND` …" ([Qt Quick Scene Graph Default Renderer](https://doc.qt.io/qt-5/qtquick-visualcanvas-scenegraph-renderer.html), sections "Opaque Primitives" and "Alpha Blended Primitives"). Qt 5.15.19's `qsgbatchrenderer.cpp` does exactly that: `glDepthMask(false)` before the alpha batches, one `zorder` per element. No depth test can hide one quad of the node behind another, so a hidden character has to be left out of the vertex buffer.

### The invariant: never emit more than was counted

- `MatrixRainItem::updatePaintNode` sizes the geometry from the count (`min(count, 16,383)` quads). `emitQuad` only checks the global cap, and unused slots are padded with degenerate triangles. A render pass that emitted more quads than were counted would write past the buffer.
- The occlusion leaves the count alone: it stays an upper bound, the render only drops counted quads, and the padding covers the difference.
- **Claim before skip.** The trail renderer claims a cell (`cellDrawn`) before it asks `isHidden`, in the same stream order as the count, so both passes see the same claimed cells and a hidden character's cell stays claimed. The residual-glow pass fills only unclaimed cells, so it cannot draw in a hidden character's place. Skipping before the claim would not overrun the buffer (still one quad per cell at most), but it would draw residual glow where a hidden far-band character was. No count-based test can see that; a scene test does (`layerOcclusionFarBandTrailHiddenWhereDrawn`).
- **One frame, one sync.** `countVisibleQuads` builds the occluder masks and `renderAll` of the same QSG sync reads them, count first. Outside a frame `isHidden` returns false, and if the item size changed between the two passes the frame hides nothing. The masks are sized in `configure()` (from `initAllLayers`, or on a grid, atlas or size change) and only cleared per frame. Measured: 0.00 heap allocations per frame in count and render; before this change the count made 3 per frame (a `QVector<int>` per grid, now the shared sort scratch buffer).

### Tests (`test/matrixrain/test_matrixrain.cpp`: 106 → 223 rows)

Each test collects its results in its loops and checks them with one `QVERIFY2` per check at the end, because CI runs the suite with `-v2` under ASan.

**Lane model:** 6 tests, 95 rows. 78 of the rows fail on the old code; the 16 dense `spreadLaneCoverage` rows and `spreadWalkRestartsOnInit` pass on it, as they should.

| Test | What it proves |
|---|---|
| `spreadLaneCoverage` (73 rows) | Fonts 16 and 30 × far, mid and near × Column density 20, 70 and 210 × the four directions, plus the owner's near grid at 480 × 850. Every lane stays on the grid; at start-up no run of lanes without a stream is longer than 3·⌈S/N⌉ (S lanes, N streams); within 5,000 ticks every lane gets rain (worst row 1,587 ticks, median 201). |
| `sparseRespawnWalksEveryLane` | 30 streams for 61 row lanes: the first S − N respawns land exactly on the lanes that were dry at start-up, S respawns visit every lane once, every lane gets the old layout's hue, and the seed does not matter. |
| `denseLanesStayFixed` (3 rows) | At least one stream per lane: ⌊N/S⌋ or ⌈N/S⌉ streams per lane, the extra streams spread out (the old code left runs of 30, 49 and 47 lanes without one), the old (column, rank) hue, and no lane or hue change in 3,000 ticks. |
| `respawnPutsStrayStreamBackOnGrid` (16 rows) | A stream whose lane is off the grid (−3 or S + 2) is back on it after its next respawn; dense rows return it to its own lane. |
| `gravityOffWithoutReinitKeepsStreamsVisible` | Gravity turned off without a re-init: every stream reaches the grid within 3,000 ticks. |
| `spreadWalkRestartsOnInit` | The walk restarts at every `initStreams`: the same seed gives the same respawn lanes. |

**Occlusion:** 14 tests, 22 rows. `metricsMatchBuild` and `metricsMatchBuildRainbow` now also compare the ink sizes and width classes of `build()` and `buildMetricsOnly()`.

| Test | What it proves |
|---|---|
| `occlusionLevelThreshold` | The θ → level table (NaN included), θ pinned at 0.30, 10 lit cells at the default fade. |
| `occlusionMappingMatchesBruteForce` | `isHidden` agrees with a scan of every marked nearer cell for ink from 0.3 to 3.6 cell pitches, both width classes and shifted marks (a fixed ±1 neighbourhood fails at 3.6). |
| `glyphAtlasInkSize` | Both ink sizes, the width class of every glyph index, an inkless blank glyph, and the class table surviving the atlas-cache copy. |
| `layerOcclusionEmitWithinCount` (6 rows) | Seeded runs (defaults; the owner's settings with Color layers off and on; cascade; glitch, chaos and messages; digits, messages and Color layers) into buffers of exactly the counted size, so ASan catches an overrun: emitted ≤ counted on every frame, the near-first total equals the per-grid sum, the near grid is never hidden, and something is hidden. |
| `layerOcclusionHidesFartherUnderLitNearer` (2 rows) | A hand-placed scene: the frame with occlusion on is exactly the frame with it off, minus the far and mid characters under a lit, drawn nearer character. Every case occurs: far under near and under mid, mid trail and residual glow under near, a hidden mid character, −1, space and dim-tail occluders that hide nothing, shifted occluders and shifted characters. |
| `layerOcclusionOverlaysOnTop` | Overlays put on lit near characters are still the frame's last quads, byte for byte. |
| `layerOcclusionOverlaysNeverHide` | Glitch trails, message flash and message overlay glyphs hide no far character. |
| `layerOcclusionFarBandTrailHiddenWhereDrawn` (2 rows) | A far-band mid trail is hidden where it is drawn (shifted), keeps its claim (no residual glow in its place), and stays drawn when only its unshifted spot is under near. |
| `layerOcclusionOnlyTheCellWinnerOccludes` | A trail character that lost its cell does not hide anything. |
| `layerOcclusionThresholdUsesFadeLevel` | θ is compared with the fade level, not the level Color layers draws. |
| `layerOcclusionOverridesLightOccluders` | A glitch brightness, a message flash and a stream flash make dim trail cells hide what is behind them. |
| `layerOcclusionHiddenMidDoesNotOcclude` (2 rows) | A mid character hidden by near hides nothing (with Color layers, only its shifted spot is under near); the next frame, without a reconfigure, shows the marks were reset. |
| `layerOcclusionHalfWidthGlyphs` | With katakana, a digit or message glyph hides only inside its half-width box; a kana in the same column hides with the full box. |
| `layerOcclusionCappedFrameHidesNothing` | A 20,951-quad scene (font 10) over the cap renders exactly the frame without occlusion, and the drawn counter equals the quads emitted; a control under the cap does hide. |

**Mutation testing.** 40 mutants of the occlusion code are all caught: 39 by an assertion, and the count skipping the far grid by ASan in the exactly-sized buffers of `layerOcclusionEmitWithinCount`. They include hiding before the claim, ignoring either Color-layers shift, far-first marking, marking hidden mid characters, every width-class mistake in turn, no cap guard, θ compared with the graded level, overlays or residual glow hiding things, a fixed ±1 search and `beginFrame` keeping the last frame's marks. Before the review, six of them passed the 213 tests of the time (the hidden character's shift ignored, hide before the claim, an occluder that lost its cell, θ against the graded level, the count ignoring the overrides, overlays hiding things); the review's probe scenes became the tests above.

**Sanitizers and builds.** 223 of 223 pass under ASan and UBSan (with float-cast-overflow), plain and with `-v2`, with no reports. The CMake build of the suite passes 223, the integration suite 41. cpplint is clean with CI's filter; there are no new warnings with `-Wall -Wextra -Wold-style-cast -Wfloat-equal -Wshadow`, and the changed files compile without warnings with the device compiler (aarch64 GCC 10.3.1, Qt 5.15.19 headers, syntax only).

### Harness evidence

Deterministic, seeded frames from the local harness (`logs/matrix_ab/harness`, Qt 5.15.3 image, 12 frames per variant). **P**: katakana, font 16, Rain layers and Color layers on, Column density 500, Trail length at maximum, glitch off. **PM**: P at Column density 70. **PS**: P with Rain layers off. **D**: the app's defaults (Rain layers off). The baseline was captured with the lane model in place, before any occlusion edit, and every run matched its own repeat.

| Build | P | PM | PS | D |
|---|---|---|---|---|
| Occlusion off (θ = 2 through the `MATRIX_OCCLUDER_MIN_TRAIL_BRIGHTNESS` define) | 12/12 byte-identical | 12/12 byte-identical | 12/12 byte-identical | 12/12 byte-identical |
| Occlusion on (θ = 0.30) | 0/12 identical; lit pixels 2,496,798 → 2,384,917 (−4.5 %) | 0/12 identical; 888,850 → 878,559 (−1.2 %) | 12/12 byte-identical | 12/12 byte-identical |

So the shared brightness helper changed nothing, and the occlusion changes only the frames with Rain layers on. Gapless bright vertical runs of 40 px or more: P 71 → 32 at green ≥ 60 and 14 → 5 at green ≥ 80; PM 12 → 11, because its long runs are single bright near columns, which are never hidden. At the thresholds tuned on the owner's font 30 (green ≥ 100 or 150, runs ≥ 75 px) neither set has a single run at font 16.

### Full-app simulator

The local `logs/sim` rig (static x64 build with Qt 5.15.19, llvmpipe), v1.6.1 against this change (`v1.6.2-sim`), the same settings for both. Each run is a 12-shot burst in a fresh NORMAL window. The rain is not seeded, so the numbers are indicative; the exact proof is the harness and the unit tests. Before/after sheet: `logs/matrix_ab/after/BEFORE_AFTER_sheet.png` (local).

| Run | Settings | Before (v1.6.1) | After |
|---|---|---|---|
| O_C0 | The owner's (katakana, font 30, Rain layers on, Column density 210), Color layers off | Strips where near and mid columns line up: gapless-chain score up to 0.91, 2 windows ≥ 0.70 | Up to 0.61, none ≥ 0.70; a near trail on a shared column stands alone |
| O_C1 | O_C0 with Color layers on | Up to 0.73, 1 window ≥ 0.70 | Up to 0.52. A bright glitch streak can still cross a near trail (overlays are drawn on top by design) |
| L70 | Defaults with Rain layers on (ascii, font 16, density 70) | Near rain only left of x ≈ 149, far rain only left of x ≈ 201; near-size characters right of x 210: 1 in 12 shots | Both reach the right edge: 180 in 12 shots |
| LR | Defaults, rain going left (Rain layers off) | Rows below y ≈ 592 never rained; lowest lit row 563–629 | Rain reaches the bottom row in every shot (827–849) |

The logs show the same grids and stream counts as before, the new `lanes:` fields (28/19/14 at the owner's settings, 60/36/26 for L70, 65 for LR) and the `Layer occlusion` lines, and no new warnings.

### CPU cost

x86, `-O2`, `LayerPipeline` count + render per frame, 600 frames after a 300-tick warm-up, Rain layers on, glitch and messages off, two runs each:

| Settings | Off (µs/frame) | On (µs/frame) | On / off | Hidden per frame |
|---|---|---|---|---|
| P (katakana, font 16, density 5.0, trail 180, Color layers) | 519–540 | 780–790 | ×1.46–1.50 | 1,439 of 11,337 |
| PM (P at density 0.7) | 111–117 | 156 | ×1.34–1.41 | 63 of 2,594 |
| Owner (katakana, font 30, density 2.1, trail 180, Color layers off) | 88–96 | 112–113 | ×1.17–1.27 | 130 of 1,633 |
| Defaults with Rain layers on (ascii, font 16, density 0.7, trail 83) | 67.5–68.8 | 91.5–94.2 | ×1.36–1.37 | 41 of 1,848 |

A frame at the default speed is 50 ms. **The cost on the remote's ARM is not measured**; only the on/off ratios carry over.

### Known approximations

- A hidden character is culled whole, by its ink centre: the part of its ink outside the occluder's box goes with it, and removing a dim but opaque glyph can brighten a few pixels where it covered a brighter neighbour.
- The ink boxes are ratios, not measured, and the ink sits about 0.09 em below the quad centre the boxes assume (font probe: ink centre at y = 18.0 px against a quad centre of 16.0 px at 22 px).
- The count's `isCellHidden` and the renderer compute the ink centre with the same float expressions. FMA contraction could in principle make them differ by one ulp for a centre exactly on a box edge (one character, visual only, never more quads than counted). With the pinned device compiler (aarch64 GCC 10.3.1, `-O2`) both compile to the same `fmul`/`fmadd` sequence, so on the remote they agree bit for bit.

### Follow-ups (not done)

- An exact quad count through one walker shared by the count and render passes. Today the count is an upper bound and hidden quads become padding.
- A far-first budget under the quad cap: drop far content first so occluders are always emitted. Today a capped frame hides nothing.
- Messages as occluders.
- A relative rule: hide only what is dimmer than the occluder.
- The ~0.09 em vertical ink offset above.

### Found on the way (out of scope)

- `RainSimulation::tapSpawn` (the "Stream spawn" tap effect) only takes streams that are inactive with no pause left. Outside the screen-off drain such a stream is respawned in the same tick, so the effect may never fire. Not checked on the remote.
- In the full-app simulator the rain froze once after an IDLE → NORMAL power-mode bounce at start-up (local run `logs/matrix_ab/sim_invalid/P_L0`). Seen once, not reproduced or investigated.

## 2026-11-03 Session: full-screen wipe, screen-off timing, a d-pad direction across a wake

**Status:** implemented, unit-tested, checked in the full-app simulator and, on 2026-11-03, on the remote by the owner (test build `1.6.1-screenfix`): all three work (CHANGELOG v1.6.2). The owner reported the three problems after testing the Rain layers fix on the remote (2026-11-02); all three are older than that work.

### 1. Screen wipe covered part of the screen

- Both "Screen wipe" effects (tap and Chaos) spawned one `GlitchTrail` per row with `framesLeft = length + 6` (9–13 ticks). Glitch trails move one cell every `100 / glitchDirSpeed` ticks (2 at the default), so a streak travelled 4–6 columns: a quarter to a third of the 19 mid columns at font 30. Only the middle 40 rows got a streak, about half the height at small fonts. The chaos wipe started at a random column (since `f8db51d`).
- **Now** one spawner, `GlitchEngine::spawnWipe(dir, ctx, colorVariant, colorVariants)`, serves both:
  - every row (about a quarter skipped at random, as before);
  - the head starts on the start-edge cell, so it shows on the first frame;
  - `framesLeft = (cols + length) × tickSkip + tickSkip`, so the tail passes the far edge whatever the phase of the shared tick counter; *(superseded the same day: a wipe now moves at its own Wipe speed, see "2026-11-03 Session 2")*
  - with too little room left in the shared 300-trail list, an evenly spaced subset of the rows, so a wipe never loses its bottom.
- The tap wipe runs from the edge on the tapped side to the other edge, in one colour (as before). The chaos wipe runs from a random edge, with a random colour per streak (as before).
- `advanceTrails` gets the message state and no longer scrambles message or subliminal cells, the guard stream heads use. It draws the random glyph before the guard, so the random sequence does not depend on where messages are.
- **Trade-off:** a wipe streak now lives about 2.6 s at font 30 (at the default 100 % Wipe speed). Direction glitches and scatter only append below 200 trails, so they pause while a big wipe runs.

### 2. Screen-off animations ended at the wrong moment

**The core's schedule.** Measured in the core simulator (same core 0.83.1 as the remote, 4 cycles each, `logs/screenoff-timing/measure_dim.{py,tsv}`) and on a remote at 30 s (16/15/16/16/16 s):

| Display off timeout T | Normal → Idle | Idle → Low_power (dim phase) |
|---|---|---|
| 5 s | 3.8–4.0 s | 2.0–3.0 s |
| 10 s | 5.9–6.0 s | 5.0–6.0 s |
| 15 s | 7.9–8.0 s | 8.0–9.0 s |
| 30 s | 15.8–16.0 s | 15.0–16.0 s |
| 45 s | 22.9–23.0 s | 23.0–23.9 s |
| 60 s | 30.8–31.0 s | 29.9–31.0 s |

- Idle comes `max(⌊T/2⌋, 3) + 1` s after the last activity, and Low_power `T + 1` or `T + 2` s after it: the core ticks in whole seconds.
- So the dim phase lasts at least `T − max(⌊T/2⌋, 3)` s (`⌈T/2⌉` for the slider's 10–60 s), and up to one second more, varying from cycle to cycle.

**What went wrong** (since `7220569`):

- The 200 ms fallback poller fired `displayTimeout − lead` after its wall-clock baseline, 0.8–1.9 s before the core's switch-off. It usually beat the Idle-triggered path, so the animation ended 1–2 s early, on a black but lit screen.
- The Idle path scheduled from the previous cycle's measured dim phase (seeded at 3000 ms). That is off by the one-second tick about half the time, which is more than the 800 ms animation: the animation was cut short, or a black, lit second followed it.
- A wake during the animation (Idle → Normal) only stopped the delay timer. The animation ran to black, then `postAnimationSafetyTimer` set `displayOff`, freezing the screensaver on a lit display.

**Now: `ScreenOffSync`** (`src/hardware/screenOffSync.{h,cpp}`). It is a custom singleton beside the phantom-wake suppressor, registered as QML `ScreenOffSync 1.0`; `src/system/power.{h,cpp}` stays upstream's.

- **Tracking:** it records the Idle entry on a monotonic `QElapsedTimer`, which survives the popup being destroyed, so a screensaver opened mid-Idle gets the remaining time.
- **Rule:** `dimPhaseMinMs()` applies the rule to the display-off timeout pushed from `Config.displayTimeout`.
- **Start delay:** `startDelayMs(lead)` = `max(0, dimPhaseMinMs − 250 − lead − msSinceIdle)`, so the animation ends 250 ms before the earliest switch-off.
- **Switch-off:** `markEffectStart()`, then `requestDisplayOff()` at the animation's end. It sends the phantom-wake suppressor's `set_power_mode LOW_POWER` only if:
  - the core is still Idle;
  - no button, touch, touchbar or entity command arrived since the start;
  - the request could be sent.

**Probe first.** A LOW_POWER requested 250 ms before the earliest switch-off stuck in 24 of 24 simulator cycles (T = 10, 30, 60; `probe_force.py`).
- Low_power came 10–60 ms after the request, and the core did not go back to Idle or Normal within 5 s.
- The phantom-wake suppressor's force-backs bounced in the owner's log because the owner was handling the remote.

**`ChargingScreen.qml`:**

- `_scheduleScreenOff()` runs on Idle, on open and on theme load. On Idle it is deferred with `Qt.callLater`: QML handlers of a C++ signal run before its C++ slots, so `ScreenOffSync` only knows about the new dim phase after the emission.
- One `screenOffEndTimer` (the lead time of the shared overlay or of the theme's own effect) calls `_onScreenOffEffectEnd()`. That requests the switch-off only after a visible effect. The default "theme-native" draws nothing on a theme without its own effect, and there the core keeps its own timing.
- Idle → Normal during the animation cancels it and resets a theme's own effect (TV Static, Analog). One `_resetScreenOffState()` serves every reset path. *(Since the pre-release review, Session 3: any exit from the dim phase except the switch-off, and no cancel on a charger change.)*
- These are gone, because the bundle requires firmware ≥ 2.12.0, whose core always passes through Idle:
  - the poller and `countdownStartTime`;
  - `_openedViaIdleTimer` and its plumbing in `main.qml`;
  - `idleEnteredAtMs`, the measurement and `ScreensaverConfig.measuredDimPhaseMs`.

**Logs:**
- QML (info): `[screen-off] start: <style>, <lead> ms, <n> ms into the dim phase` and `[screen-off] end: display off requested`.
- C++ (`uc.hw` info):
  - `ScreenOffSync: screen-off animation ended … LOW_POWER requested`;
  - `… display off N ms after the request`;
  - `… the core switched the display off after a dim phase of N ms (shortest expected …)`. A firmware change in the schedule shows up here.

**Effect:** with a visible effect, the display goes dark when the animation ends, 0.25–1.25 s before the core would have. TV Static and Analog end with their own black hold (0.3–0.5 s).

### 3. A d-pad direction turned into Auto-rotate after a wake

- **The wake path.** `MatrixRainItem::setDisplayOff(false)` started auto-rotation whenever gravity mode was on. A d-pad direction runs on gravity mode with `m_interactiveOverride` set, and so does the direction "Remember direction" re-applies when the screensaver opens. `setRunning(true)` already skipped those (since `358f7f2` / v1.2.2); `setDisplayOff(false)` now applies the same rule. `setGravityMode(true)` also skips auto-rotation during an override (defensive).
- **The QML order.** `MatrixTheme.interactiveInput()` synced `localGravity` before calling C++, so the binding's `setGravityMode(true)` started auto-rotation and `handleDirectionInput` recorded `m_autoRotateWasActive = true`. "restore" then started rotating. It now calls C++ first, and "restore" sets `localGravity` to the Auto-rotate setting instead of `false`.

### Tests

**Matrix suite: 223 → 234** (ASan + UBSan):
- `tapWipeCrossesScreen` (font 16/30 × tap left/right);
- `tapWipeKeepsFullHeightWhenNearlyFull`;
- `chaosWipeCrossesScreen`;
- `wipeSkipsMessageCells`;
- `wakeKeepsDpadDirection`, `wakeResumesAutoRotate`, `dpadBindingSyncKeepsAutoRotateOff`;
- a "wipes in flight" row in `layerOcclusionEmitWithinCount`.

**Mutation testing:** 9 of 9 mutants caught (`logs/matrix_ab/impl/partAC/`).
- Each old behaviour put back: lifetime, mid-screen start, 40-row band, top-first fill, the wake rotation.
- Each new rule broken: no message guard, one chaos colour, wrong tap direction, no rotation after a wake.

**New `test/hardware/screenoff_test`** (25 tests, in the CI hardware job, mock core):
- the rule against the measured table;
- delays from the Idle entry, mid-Idle, and floored at 0;
- LOW_POWER with the `mode` body field, once per dim phase;
- nothing sent outside Idle, after input, without `markEffectStart()`, or without a connection.

**Other builds:**
- All 5 hardware test binaries pass (ASan + UBSan, `logs/screenoff-timing/hwtest/`).
- The CMake matrix build passes 234 and the integration tests 41.
- cpplint: 0 findings.

### Full-app simulator (`logs/screenoff-timing/sim_*`)

- **Wipe style** (the owner's Matrix settings, T = 10 s, 6 cycles):
  - start 3.95 s into the dim phase, request at 4.74 s, display off 4–9 ms later and still off 3 s on;
  - mid-animation shots show the curtain 52–61 % down.
- **Matrix + "theme-native"** (draws nothing): no request; the core switched off at 5.0–6.0 s, as before.
- **TV Static** (lead 1300 ms): start at 3.45 s, request at 4.73–4.74 s, off 2–6 ms later.
- **Wake at 4.3 s into the dim phase:**
  - cancelled in 3 of 3 cycles, with no request;
  - 2 s later the rain fills the whole screen;
  - frames 0.7 s apart differ by 180–240k px, so it is not frozen.
- **Live timeout change:** `ScreenOffSync` followed the display-off timeout from 10 to 60 s.
- **D-pad Right, screen-off, wake:**
  - the rain still ran right (horizontal rows, 4 s of shots);
  - with Auto-rotate on and no d-pad press, it rotated after the wake;
  - with Auto-rotate on and a d-pad press, the d-pad direction held, as designed.
- **Tap Screen wipe** (sparse rain, font 30, tap near the left edge): a full-height band of streaks entered at the left edge, crossed the screen and left at the right edge.

### On the remote (2026-11-03)

- Test build `1.6.1-screenfix` (pinned 5.15.19 toolchain) installed at 18:39 CET; start-up log clean apart from the usual EGLConfig warning. The owner checked the three behaviours: all work.
- **Known limit:** a UI that starts while the core is already in IDLE (a custom-UI install or a UI restart with the remote left alone) learns the mode from Power's start-up query, which Power reports as a change from Normal. `ScreenOffSync` then counts that dim phase from the UI's start: its animation is late or skipped, and the log shows a too-short dim phase (`… dim phase of 5504 ms (shortest expected 15000 ms)` right after the test install). Harmless, because `finalizeScreenOffEffect()` stops the pending start when the display goes off. A fix would take the Idle start from `core::Api::powerModeChanged` (live events only; the query answers through `respPowerMode`), after checking in the simulator whether the core sends a `power_mode_change` on connect.

## 2026-11-03 Session 2: Wipe speed (Tap and Chaos screen wipes) and Animation length (screen-off styles)

**Status:** implemented and tested: unit, QML, mutants, frame harness, full-app simulator, and on the remote by the owner (test build `1.6.1-sliders`, firmware 2.12.0 and then 2.12.1): both sliders work. The owner asked for "a screen wipe effect speed slider in settings" and chose **both** wipes:
- the Tap / Chaos "Screen wipe" sweep;
- the screen-off animation length, for **all drawn styles**.

### 1. Wipe speed (Tap effects and Chaos events)

**Before.** A wipe streak moved at the shared glitch-trail clock: one cell every `max(1, 100 / glitchDirSpeed)` ticks. That is "Trail speed" in Direction glitches, which had two problems:
- the slider is hidden unless Glitch and Direction glitches are both on;
- it is coarse: 55–100 all give one cell per tick.

**Settings.** A "Wipe speed" row sits under each "Screen wipe" switch and shows while the switch is on.
- **Keys:** `charging/matrixTapWipeSpeed` and `charging/matrixGlitchChaosWipeSpeed`.
- **Values:** percent of the default pace, 50–600 %, step 25, default 100.
- **Plumbing:** the same as "Square size":
  - `ScreensaverConfig` → `BindingHelper` → `MatrixRainItem`;
  - then `RainSimulation` (tap) or `GlitchEngine` (chaos);
  - `LayerPipeline::syncLayerConfig` forwards both to the mid layer, where the wipes run with Rain layers on.

**Pace model** (`glitchengine.{h,cpp}`):
- `GlitchTrail` gains `pace` and `paceAcc`, appended with defaults.
- `pace 0` is the shared clock, so direction glitches, scatter and tap bursts keep exactly the old path and random draws.
- A wipe streak adds its pace every tick and takes one-cell steps, one per `WIPE_PACE_PER_CELL` (200) gained. It never jumps: a jump would skip the scramble and the message guard of the cells in between.
- 600 % is 3 cells per tick, the shortest streak, so no gap opens between two frames. A `static_assert` enforces this. *(The first move could still jump over the edge cell; fixed in Session 3.)*
- The pace is stored when the streak spawns, so moving the slider mid-wipe can't strand a streak.

**At 100 % nothing changes.**
- `paceAcc` starts in step with the shared clock: `min(counter, tickSkip − 1) · 200 / tickSkip`.
- `framesLeft = ⌈(cols + length)·200 / pace⌉ + ⌈200 / pace⌉`, which is `(cols + length)·2 + 2` at 100 %.
- No random draws are added.
- So at the default Trail speed a 100 % wipe moves on the same ticks and lives exactly as long as before.

**Crossing time** at font 30 and rain Speed 1.0: about 5 s at 50 %, 2.4 s at 100 % and 0.4 s at 600 %. The wipe still follows the rain's Speed, like every other glitch effect: the tick is 50 ms ÷ Speed.

**⚠️ Behaviour change:** the wipe no longer follows Trail speed. That only shows for a Trail speed outside 34–50.

### 2. Animation length (Power Saving → Screen off animations)

**Setting.** "Animation length", under Style.
- **Key:** `charging/screenOffEffectLengthMs`.
- **Values:** 300–4500 ms, step 100, default 800 (the old fixed length).
- **Display:** hidden for "Theme"; dimmed with its siblings when Screen off animations is off.
- **Top of the range:** 4500 ms fits the shortest timeout the settings slider allows. At 10 s the dim phase lasts at least 5000 ms, minus the 250 ms margin.

**Fit.** `ScreenOffSync::fitLeadMs(lead)` returns `min(lead, max(0, dimPhaseMin − 250 − msSinceIdle))` in Idle, and `lead` outside it. In ChargingScreen:
- the shared branch of `_currentLeadMs()` uses it; the fixed lengths of TV Static and Analog stay as they are;
- `_scheduleScreenOff()` skips the animation below 300 ms and logs `[screen-off] skipped: N ms left before the switch-off`; the core then switches the display off as usual;
- `startScreenOffEffect()` sets `screenOffAnim.duration` from the same fitted number as the end timer and the safety timer. The binding to the old 800 ms constant is gone;
- the start log shows both the length played and the length set.

**⚠️ Behaviour changes:**
- A screensaver that opens late in the dim phase gets a shortened animation that still finishes, or none under 0.3 s. Before, it got one the switch-off might cut.
- At web-configurator timeouts of 3 s or less there is no animation: the dim phase can last 0–1 s.
- Long lengths keep the extra render pass of Genie, Pixels and Dissolve running longer.
- Flash's white phase stays 40 % of the length.

**Core 0.83.2 (firmware 2.12.1)**, in UC's 0.83.2 simulator (`logs/fw_2.12.1/sim_0832/`):
- The schedule is unchanged.
- A forced LOW_POWER at Idle + dimMin − 250 ms stuck in 10 of 10 tries.
- A display-off timeout of 0 is not "never": the core dims at about 3.9 s and switches off at about 4.9 s, like a 3 s timeout.

### Tests

**Matrix suite: 234 → 248**, ASan + UBSan (260 after the pre-release review below).
- `wipeDefaultSpeedMovesWithSharedClock`: at both clock phases, the same ticks and lifetime as a shared-clock trail.
- `wipeSpeedCrossesScreen` at 50, 100, 300 and 600 %, from both sides. It checks:
  - pace and the lifetime formula;
  - at most ⌈speed/200⌉ cells per tick;
  - every cell of the row entered;
  - the crossing, and the removal.
- `wipeSkipsMessageCellsAtFullSpeed`: message cells crossed in the middle of a 3-cell move stay untouched.
- `wipeSpeedChangeKeepsStreaksInFlight`.
- `wipeSpeedWithoutWipeKeepsRandomSequence`: two seeded simulations at 50 % and 600 % stay identical for 300 ticks.
- `wipeSpeedPlumbing`: clamps, item signals, the layer sync, and a layered tap wipe.
- `chaosWipeUsesChaosWipeSpeed`.
- Two `layerOcclusionEmitWithinCount` rows, with fast and with slow wipes in flight.

**`screenoff_test`: 25 → 37.** `fitLeadMs`:
- unchanged outside Idle;
- from the Idle entry at T = 30, 10, 5, 4, 3 and 0 s; a shortened length starts at once;
- mid-Idle;
- a negative length.

**QML: 212 → 219**, 0 QWARN.
- New `tst_wipe_speed_rows.qml`: the keypad goes Down and Up through each Wipe speed row and skips it while the switch is off; the sliders follow the settings.
- New local runner: `logs/qmltest/run.sh`. It uses mrab-ubuntu2204 plus the QML modules and an in-tree build in a scratch copy under xvfb.

**Mutants: 19 of 19 caught** (`logs/wipespeed/mutants/`).
- Matrix, 15:
  - pace ignored; lifetime from the shared clock; a jump instead of single steps;
  - no message guard on the pace path; the first move out of phase;
  - the chaos or the tap wipe at the default speed;
  - no layer sync, for tap and for chaos;
  - no clamp; an extra change signal;
  - a top speed above 3 cells per tick, which the `static_assert` stops at build time;
  - three re-aimed 2026-11-02 mutants.
- `fitLeadMs`, 4: ignores the time in Idle, never shortens, returns 0 outside Idle, lets a negative length through.

**Frame harness:** all four variants (P, PM, PS, D) are byte-identical to a fresh baseline from HEAD, 12 of 12 frames each.
- ⚠️ **Trap:** the katakana variants load `deploy/config/NotoSansMonoCJKjp.otf` from the mounted tree. An exported tree (`git archive … src`) lacks it and falls back to the system font, with other glyph sizes (13/19/27 instead of 15/24/33 px). Mixing the two gives 0 of 12 identical frames in P, PM and PS while D (ASCII) stays identical. Compare like with like: both exported, or both the working tree.

**Other checks:**
- design-check: 0 problems.
- cpplint, CI's recursive run over `src/`: 0 findings.

### Full-app simulator (build `1.6.2-sim3`; `logs/screenoff-timing/sim_len*`, `sim_tw_speed*`, `sim_pw_*`, `sim_ss_rows`)

- **Animation length, T = 10 s** (Wipe style, 3 cycles each). Start in the dim phase, length played, and when the display went off:
  - 300 ms: start 4453–4455 ms (295–297 ms played), off at 4.77–4.79 s;
  - 800 ms: start 3953 ms, off at 4.68–4.72 s;
  - 3000 ms: start 1752 ms, off at 4.64–4.66 s;
  - 4500 ms: start 251–252 ms, off at 4.56–4.62 s.
  - In every cycle the end sent the switch-off request; the display went off 3–61 ms later and was still off 3 s on. The core alone would switch off at 5.0–6.0 s.
- **Fit, T = 5 s, 3000 ms set:** shortened to 1748–1749 ms and started 1–2 ms into the dim phase; the display went off at 1.65–1.71 s, before the core's earliest switch-off (2 s).
- **Skip, T = 3 s:** `[screen-off] skipped: 0 ms left before the switch-off` and no request; the core switched off by itself after 0.94–1.0 s.
- **TV Static (Theme):** unchanged: 1300 ms from 3451 ms, display off at 4.70–4.74 s.
- **Tap Wipe speed** (font 30, sparse rain, tap at the left edge; shots every 0.32 s, `sim_tw_speed_sheet.png`). The full-height band crossed in:
  - about 4 s at 50 %;
  - 2 s at 100 %;
  - 0.7 s at 300 %;
  - under 0.5 s at 600 %.
- **Keypad on Power Saving** (`sim_power_walk_sheet.png`):
  - Style → Animation length → Sleep timeout, and back;
  - with Style on Theme the row is hidden and skipped;
  - with Screen off animations off it is dimmed, and the d-pad skips it in both directions, like the Style picker.
- **Screensaver page** (`sim_ss_rows_sheet.png`): both Wipe speed rows show under their Screen wipe switch, with the value from the config (250 % / 350 %) and the help line.

### On the remote (2026-11-03)

- **Install:** test build `1.6.1-sliders` (pinned 5.15.19 toolchain, sha256 `8582543c…b79e`) installed at 20:30 CET.
  - Start-up log clean apart from the usual EGLConfig warning.
  - Keep awake while watching: `[M1 REST] GET 200`.
  - The screensaver opened on the dock.
- **Owner's check:** both sliders work, before and after the update to firmware 2.12.1.
- **After the OTA** (os 2.12.1, core 0.83.2, API 0.21.0): the custom UI was still installed and active, with the same installation date.
  - Keep awake while watching still authenticates.
  - No new warning types:
    - the core's known `hass.main.assist`, dangling `hass.main.switch.tv_plug` and session-cookie warnings;
    - `Activity.qml` null-property TypeErrors from that dangling entity;
    - the Kodi integration's bool repeat mode, logged before the update too.

## 2026-11-03 Session 3: pre-release review fixes (v1.6.2)

A review of everything going into v1.6.2 found two screen-off bugs, one wipe bug and two doc errors. All five are fixed.

### 1. A charger change stopped the screen-off animation

`ChargingScreen.qml` cancelled the animation on `Battery.onPowerSupplyChanged`. A charger change does not restart the core's display-off countdown: in the owner's logs the core went to Idle 12.5 s and 14.2 s after a charger flip, at a 30 s timeout. So the cancel only dropped the switch-off request, and the core switched the display off later by itself. With TV Static or Analog the theme's own effect stayed black on a lit display until then, because the theme is reset only on a wake. A Qi pad also flaps on its own.

**Fix:** no cancel on a charger change. A real pickup wakes the core, and the Idle → Normal path cancels the animation and resets the theme.

### 2. A jump to standby left the screen-off timers running

`main.qml` paused the screensaver (`displayOff`) on Low_power only, though its comment said "Low_power/Standby", and `ChargingScreen.qml` stopped a pending start only on Idle → Normal. After a jump from Idle straight to Suspend (a standby request) the start and end timers kept running, so after the wake the animation could start on a lit display that nothing switched off.

**Fix:**
- `main.qml` treats Suspend like Low_power. Setting `displayOff` finalises the animation and stops its timers (`finalizeScreenOffEffect()`); the wake resets it as after Low_power.
- `ChargingScreen.qml` stops a pending start, and cancels a running animation, on any exit from the dim phase except the switch-off (Idle → Normal or Idle → Suspend). On Suspend `main.qml`'s handler runs first, so this is a second line of defence there.
- A start timer that fires outside the dim phase skips the start: `[screen-off] start skipped: no longer in the dim phase`.

### 3. A fast wipe streak never drew its edge column

A streak is drawn as its head and the `length − 1` cells behind it. The rain repaints at the end of its tick, after the trails have moved, and neither a tap nor a chaos event repaints in between. Above 400 % a 3-cell streak can move 3 cells on its first tick, so a streak that started on the edge cell never drew or scrambled the edge column.

**Fix:** such a streak starts `behind = max(0, firstMoves − (length − 1))` cells behind the edge, and its lifetime grows by the same number of cells. Up to 400 % nothing changes. Above it, the edge cell now gets its scramble too, so such a streak takes one more random glyph, like every other cell it enters.

### 4. User guide (`SCREENSAVER-README.md`)

It still described the per-cycle dim-phase measurement and the 200 ms poller, both removed in Session 1, and named TV Static as the only theme with its own effect (Analog has one too).

### 5. The 100 % wipe claim (CHANGELOG, `docs/CUSTOM_FILES.md`)

Both said a 100 % wipe "moves and lives exactly as before". That holds only at a Trail speed of 35–50 (default 50), where the shared clock also moves one cell every 2 ticks; the wipe no longer follows Trail speed.

### Tests

- Matrix suite 248 → 260, ASan + UBSan clean.
  - New `wipeLightsItsEdgeColumnAtFullSpeed`: 500 / 575 / 600 %, clock phases 0 and 1, both edges. Every streak must draw its edge column; only frames after an advance count.
  - `wipeSpeedCrossesScreen` also checks the start column and the longer lifetime.
- Mutants: all 16 are caught (`bad_speed_max_too_fast` doesn't build, the `static_assert`). The new `bad_no_edge_offset` fails 10 rows.
- QML suite 219/219, no QML warnings.

### Full-app simulator (build `1.6.2-sim4`; `logs/screenoff-timing/sim_ev_*`)

- **Charger flips during TV Static** (F12 at 3.8 s and 4.0 s into the dim phase, 2 cycles): the effect finished and requested the switch-off; the display went off 44–54 ms later.
- **Charger flips, then a wake at 4.3 s:** `[screen-off] left the dim phase during the animation: cancelled`, and the snow was back 2 s later.
- **Standby.** The simulator core holds an internal "suspend not supported" standby inhibitor that cannot be removed, so a standby request does nothing there. A relay between the UI and the core (`logs/sim/relay/ws_relay.py`; the UI started with `UC_SOCKET_URL=ws://ucsim-relay:8080/ws`) sent the UI a SUSPEND event while the core stayed in Idle, and then the core was woken. 2 cycles each:
  - before the start (2.0 s into the dim phase): the screen stayed black and still while suspended (two shots 0.4 s apart were identical); nothing started after the wake, and the rain moved again;
  - during the Wipe (4.2 s): no end and no switch-off request; the rain moved after the wake;
  - during TV Static (3.9 s): the same, and the snow was back after the wake.
  - These checks show the new behaviour; they were not run against the old build.
- **Relay gotcha:** an event's payload is under `msg_data`, not `data`, and `Power::setPowerMode` ignores a repeat of the current mode, so an event with the wrong key does nothing at all.

## 2026-11-11 Session: Close on wake — Never / Undocked / Always (GitHub issue #3)

**Status:** implemented and tested (unit, QML, desktop simulator), and checked by the owner on the remote on 2026-11-12 (test build `1.6.3-closeonwake-slider2`, firmware 2.12.1): Undocked kept the screensaver at five wakes on the Qi pad and closed it at a lift, Always closed it at wakes on the pad (both in the remote's log), and, by the owner's report, Never kept it after a lift and the docked re-open played no chime. Released in v1.6.4 (2026-11-15). Design and measurements: `logs/dock-lift/REPORT_close_on_wake_2026-11-11.md` (local and gitignored, like every `logs/` path below).

### 1. Why the switch could not do it

- GitHub issue #3: on a nightstand dock, the screensaver should stay when a bump wakes the remote and close when the remote is lifted.
- "Close on wake" (`charging/motionToClose`) drove both automatic closes in `main.qml`. With it on, the wake handler closed the screensaver at every wake to Normal; since v1.2.2 (`358f7f2`) the charger-loss handler followed the same switch. Off kept it everywhere; on closed it at every wake, on the dock too. No setting gave "stay on the dock, close when lifted".
- Unfolded Circle's charging screen closes on every charger loss (`openspec/specs/power-and-battery/spec.md`, requirement "Charging screen"); ours did too until v1.2.2.

### 2. What the UI knows about a lift

- Only the charger: `Battery.powerSupply`, from the core's `battery_status` events (`Api::processBatteryStatusChange`). A wake carries only its power mode (`Api::processPowerModeChange`), so at the wake a lift and a bump look the same.
- The core reads the battery about every 5 s and reports changes only (`logs/dock-lift/core_charger_2026-11-10.txt`: 22:27:09.58, 22:27:14.59, 22:27:19.59).
- 13 lifts on the owner's Remote 3 on its Qi pad (2026-08-28 to 2026-11-11, firmware 2.10.1 to 2.12.1): the remote woke first, and the charger loss came 2.33–4.56 s later, median 3.28 s (`logs/dock-lift/paired_events_table.txt`, table B). In 4 of them the charger was back 5 s later, so the remote may only have shifted on the pad.
- On the Qi pad the core also reports `charger: false` when charging stops, with no wake: at 80 % four times and at 100 % once between 2026-11-05 and 2026-11-10 (`logs/dock-lift/core_charger_2026-11-*.txt`).

### 3. The rule: `src/ui/screensaverClosePolicy.h` (new)

| Choice | Wake, charger reported | Wake, no charger reported | Charger loss |
|---|---|---|---|
| Never (v1.6.3's off) | keeps | keeps | keeps |
| Undocked (new) | keeps | closes; a load in progress is stopped | closes; a load in progress is stopped |
| Always (v1.6.3's on) | closes | closes | closes |

- Always closes only a screensaver that has finished loading (`loaded`). With `main.qml`'s own `active` check that is v1.6.3's `motionToClose && active && item`, and a still-loading screensaver is left to open, as before. Never and Always therefore close exactly where v1.6.3's off and on did.
- Undocked waits for the charger report, because at the wake it can't tell a lift from a bump.
- Header only (inline free functions), in `uc::ui` like upstream's `src/ui/entity/commandRetryPolicy.{h,cpp}`, which is a header plus a `.cpp`. `ScreensaverConfig` exposes it to QML, so `main.qml` asks instead of deciding (ADR 0012).

### 4. Storage: two keys, no conversion

- `charging/motionToClose` (v1.6.3's switch) is true for Undocked and Always; the new `charging/closeOnWakeUndockedOnly` is true for Undocked and is ignored while the first is false. A `config.ini` written by v1.6.3 or older reads unchanged: on → Always, off or no key → Never. Nothing is written until a chip is picked.
- One 0/1/2 key would have needed a one-time conversion in the constructor; the only earlier conversion, v1.4.0's `migrateLegacySettings()`, never took effect and was removed in v1.6.0.
- Downgrade to v1.6.3: Undocked shows as the switch on, which closes on every wake. v1.6.3 never touches the second key, so after switching it off and on again there, an upgrade reads Undocked rather than Always.
- Both key names and `readCloseOnWake(const QSettings&)` / `writeCloseOnWake(QSettings&, CloseOnWake)` live in the header, so the unit test covers the real key strings and a `config.ini` as v1.6.3 writes it.

### 5. `ScreensaverConfig` and `main.qml`

- `SCRN_BOOL(motionToClose)` → the hand-written `Q_PROPERTY(int closeOnWake)`: the setter clamps to 0–2 and writes and emits only on a change; `resetDefaults` removes the whole `charging` group (the new key too) and emits `closeOnWakeChanged`.
- `Q_INVOKABLE closesOnWake(onCharger, loaded)` / `closesOnChargerLoss(loaded)` wrap the rule and log the decision at info on `uc.ui.screensaver` unless the choice is Never, e.g. `Close on wake (Undocked): a wake on the charger keeps the screensaver` and `Close on wake (Undocked): charger gone, closes the screensaver (still loading)`. They name the charger, not the dock, because a Qi end-of-charge stop reads the same as a lift. At start-up the log shows `Close on wake: <choice>`, on a change `Close on wake set to <choice>`.
- `main.qml`: the wake handler asks `closesOnWake(Battery.powerSupply, item !== null)`, the charger-loss handler `closesOnChargerLoss(item !== null)`, both only while `chargingScreenLoader` is active. Upstream's re-open on a wake on the charger is the `else` branch of the wake check.
- `_closeScreensaverNow()` calls `item.close()`, or, before the item exists, clears `_nextOpenViaDock` and sets `chargingScreenLoader.active = false`. Qt 5.15 cancels the incubation there (`QQuickLoader::setActive(false)`: "cancel any current incubation"), so no `Ready`, no popup and no `onClosed` follow. Both handlers restart the idle timer themselves, as `onClosed` would off the charger, and the docked rearm doesn't apply off the charger.
- Dock chime (pattern B, `STYLE_GUIDE.md` §13.10): `_nextOpenViaDock` is set only while `chargingScreenLoader.item` is null. Up to v1.6.3 a dock onto a showing screensaver set it, and the next `Loader.Ready` of any origin (the docked rearm, a wake re-open) consumed it and chimed if the remote was on the charger. Testing `item` rather than `active` keeps the chime for a dock that joins a load in progress.

### 6. The settings row (`GeneralBehavior.qml`)

- The switch becomes a `Components.ChipPicker` (`closeOnWakePicker`, values 0–2) under the help line (`controlBelow`). The help line runs 1, 3 and 2 lines for Never, Undocked and Always, and all three chips fit (`docs/screenshots/close-on-wake-never.png`, `close-on-wake-undocked.png`, `close-on-wake-always.png`).
- The help sits above the chips, so a pick that changes its length moves them. With the keypad the page reveals the row again after a pick (`Qt.callLater(root.settingsPage.ensureVisible, closeOnWakeRow)`, once the layout has followed); a touch pick doesn't scroll.
- Key chain: Double-tap to close ↔ the picker ↔ DPAD interactive (Matrix) or Idle screensaver (the other themes). UP / DOWN leave the picker; LEFT / RIGHT pick and stop at the ends.
- Two help texts corrected. "Touch directions" now says "Tap screen zones to change direction. Tap the center four times in a row to close." (it said triple-tap; `ChargingScreen.qml` closes on the fourth centre tap). "Run after dismissal while docked" now says "On the dock, the screensaver comes back this many seconds after it closes, even while you use the remote (not while you reorder a page)." (it said "of inactivity", but no input restarts `dockedRearmTimer`, and a timer that runs out in page edit mode is dropped).
- `en_US.ts` via lupdate, with `//:` translator comments on the Close on wake strings and the rearm help; the 13 other `.ts` files restored (ADR 0006).

### Tests

- New CMake program `testScreensaverClosePolicy` (`test/screensaver/`): 33 passed (`logs/dock-lift/impl/out_policy/policy_test.log`). 12 wake rows (each choice, on or off the charger, loaded or still loading) and 6 charger-loss rows (each choice, loaded or still loading), 4 key rows and their round trip, the picker values, a lift (kept at the wake, closed at the charger loss), the v1.6.3 key name, four `config.ini` files as v1.6.3 writes them read through `QSettings`, each choice written and read back, plus `initTestCase` / `cleanupTestCase`. `test/CMakeLists.txt` adds it, so CI's "Upstream unit tests (CMake)" job runs it; the CMake tree builds 32 programs (`logs/dock-lift/impl/out_policy/all_tests.txt`).
- QML: 304 passed, 0 failed, no QWARN (`logs/qmltest/out/closeonwake3/qml_test.log`). +14 from the new `tst_close_on_wake_row.qml`: `CloseOnWakeRow` (chips, stored choice, tap, LEFT / RIGHT, help per choice, key chain on Matrix and on Minimal, UP / DOWN keep the choice) and `CloseOnWakeReveal` (a keypad pick brings the chips back into view; a touch pick doesn't scroll), each with `initTestCase` / `cleanupTestCase`. `MockScreensaverConfig.h` answers `closesOnWake` / `closesOnChargerLoss` through the same policy functions.
- Not rerun, since the change doesn't touch them: matrix rain (260), hardware (161), integration (41).
- No test loads `main.qml`: its two call sites and `_closeScreensaverNow()` are covered only by the simulator checks below; the chime guard is not covered by any check here (the rig has no sound); the owner checked it by ear on the remote (see "Checked on a remote, and what is still open").
- The ARM64 build (pinned 5.15.19 toolchain, `logs/dock-lift/impl/build_device_2.log`): no error, and no warning from the changed files. Not installed.

### Full-app simulator (build `v1.6.3-closeonwake2`)

F12 stands for the charger (it flips only the UI's `Battery.powerSupply`; the core simulator always reports a charger). A wake is a REST `PUT` of `power_mode=NORMAL` after the core went to LOW_POWER; Display off timeout 10 s. Logs: `logs/dock-lift/impl/closeonwake_checks_console.log` and `logs/sim/closeonwake_loadrace.log`; shots in `logs/sim/shots/checks/`.

- **Undocked:** a wake on the charger keeps the screensaver (`a wake on the charger keeps the screensaver`), and the charger loss after it closes it. A charger loss while the core sleeps closes it, and the wake after it shows the home screen. With Idle screensaver on, off the charger, a wake closes the idle screensaver (`a wake off the charger closes the screensaver`).
- **Always:** a wake on the charger closes it.
- **Never:** a wake and a charger loss both leave it showing (shots; Never logs no decision).
- **Still loading** (dock and charger loss 1 ms apart, 3 times each): Undocked logs `charger gone, closes the screensaver (still loading)`, and no popup opens afterwards; Always logs `charger gone, keeps the screensaver (still loading)`, and the screensaver opens about 0.3 s later, as in v1.6.3.
- The rig can't show the rest: it has no sound (the dock-chime fix), DEV skips the docked rearm, F12 flips only `powerSupply` (not `isCharging`), and there is no real lift with its 2–5 s charger report.

### Checked on a remote, and what is still open

- Done on 2026-11-12 (the owner, test build `1.6.3-closeonwake-slider2`, firmware 2.12.1; the decision lines are in `logs/closeonwake-slider-test/after_install_customui_p7.txt`): Undocked kept the screensaver at five wakes on the pad and closed it at a lift, and Always closed it at two wakes on the pad (both in the log); by the owner's report, Never kept it after a lift, and the docked re-open played no chime (Never logs nothing, and the chime is sound only).
- A button pressed in the lift window: most buttons close the screensaver on their press, and it is gone before the release, so UC's InputController sends the release, and the repeats of a held button, to the item that has the input then, the page behind (`inputController.cpp`; shown in a QML test of that routing for the planned fix, `logs/bugfix-plan/PLAN.md` item 3 (B4); not yet seen on a remote). A key also travels the QML focus chain (upstream `openspec/specs/key-navigation/spec.md`, "Every key press travels two independent paths"); that path is not checked. Try it on the remote only on a page where a stray press does no harm. (Resolved in v1.6.5 for a key that closes the screensaver itself: it closes it on its release, and only a key pressed while it showed; a key still held when something else closes it, a tap or Close on wake, still sends its release and repeats to the page behind. Checked in the desktop simulator on 2026-11-15, the focus chain's scenario "Key press on the charging screen" included; not yet on a remote. See "2026-11-15 Session 2".) (Tried on a remote on 2026-11-26: see that session.) (Changed on 2026-11-20, see that session, part C: the page behind no longer acts on such a key, within the limits listed there.)
- Still open: the Qi end-of-charge close, and a Remote Two (not measured at all; same code path, its charger also comes from the core's battery report). (Since then test build 1.6.4-keys1 showed the Qi end-of-charge close on the remote, six times with Undocked: see "2026-11-19/20 Session", section 1.)

### Found on the way (not changed)

- With "DPAD interactive" on (its default) the d-pad, OK, volume and channel keys never close the screensaver on any theme, but its switch is shown only for Matrix: on Starfield, Minimal and Analog these keys do nothing visible, and on TV Static the direction keys flash it (with "Flash on tap" on, the default). Left for a separate change. (Resolved in v1.6.5: only Matrix uses keys; see "2026-11-15 Session 2".)
- In the simulator captures the "Run after dismissal while docked" title wraps to two lines next to its value (`docs/screenshots/close-on-wake-*.png`).

## 2026-11-12 Session: the touch slider when the screensaver opens mid-slide

**Status:** implemented and tested (QML suite, guard check), and reviewed through three lenses (correctness on the remote, tests and tooling, the truth of the docs) with a refutation pass, every finding fixed (`logs/bugfix-plan/b6/impl/review_findings.txt`); checked by the owner on the remote on 2026-11-12 (test build `1.6.3-closeonwake-slider2`): by the owner's report, the slider stopped changing the device as the screensaver appeared, and no slider overlay was left after it closed. Released in v1.6.4 (2026-11-15), with Close on wake. Plan: `logs/bugfix-plan/PLAN.md`, item 1; evidence in `logs/bugfix-plan/b6/impl/` (local and gitignored, like every `logs/` path below).

### 1. What went wrong

- The four overlays (`TouchSlider{Volume,Seek,Brightness,Position}.qml`) return early in `onTouchPressed` (since v1.2.0) and `onTouchReleased` (since v1.4.7) while `applicationWindow.screensaverActive` is true (`main.qml`: `chargingScreenLoader.active`). Nothing reacted to the screensaver opening. A slide under way at that moment kept `touchSliderActive` true and `updateDataTimer` (200 ms) running, and its release, which came under the screensaver, returned before the cleanup. The timer kept sending the slide's target whenever the device's value differed: any other change was undone within 200 ms, and on a seek slider the 1 s position ticks made playback jump back every second. It lasted until the next slide outside the screensaver, or until the overlay went with its screen (an activity or device screen closed; on the home page, another page or activity, or a screen opened on top).
- The v1.6.0 merge (`94c4006`) kept the press and release guards but not v1.4.7's `onTouchXChanged` guard: upstream's reworked handler gates moves on `touchSliderActive` only. While a slide hung, every further slide under the screensaver moved its target too.
- When it happens: the screensaver must open while a finger is on the slider. On the dock, "Run after dismissal while docked" reopens it while the remote is in use (no input restarts `dockedRearmTimer`), and docking mid-slide opens it. The idle screensaver needs a slide longer than Idle timeout, because only the press restarts `idleScreensaverTimer`. From the code: a wake to Normal from Low_power or Suspend while charging reopens it too (upstream's "Wake on charger", `main.qml` `onPowerModeChanged`), which can come mid-slide when the remote fell asleep on the dock before the docked re-open fired; whether a touch of the slider itself wakes the remote is not known.
- Upstream's release also sent with no slide under way, the slider's last target (`targetVolume` and the others start at 0): after a press refused for an unavailable entity that was available again at the release, and from an overlay loaded after the press (the entity's features arriving after the press, or a screen opened with the keys while the finger stays down; a touch on the screen would close the overlay first). In the fork also after a press refused under the screensaver when the screensaver closed before the lift.
- Upstream's `Math.rodun` (brightness overlay, `onBrightnessChanged`): a TypeError each time a light's brightness changed while no slide was under way. The bar width is set before it; the percentage text is set again at the next press.

### 2. The fix (QML, in the 4 upstream overlay files)

- A `Connections { target: applicationWindow }` before upstream's `Connections { target: TouchSliderProcessor }`. Its `onScreensaverActiveChanged`, when the screensaver opens while a slide is active, stops `updateDataTimer`, sends the target once if the entity is enabled and the value differs (what a release sends), sets `touchSliderActive` to false and calls `close()` (no 1 s wait: the screensaver covers the overlay). No `ignoreUnknownSignals`: a renamed `screensaverActive` must warn.
- The release keeps its screensaver guard and gets a no-slide guard after it: with `!sliderContainer.touchSliderActive` it sends nothing and only starts `releaseTimer`. A release with no slide under way has nothing to finish: after the handler ended the slide (the screensaver may close again before the finger lifts, for example when Close on wake's Undocked stops a load), after a refused press, and in an overlay loaded after the press. `releaseTimer` still closes an overlay that is showing 1 s later, as after a release: when the same host loads a new overlay during one gesture (keys open and close a screen while the finger stays down), the pop-up the first overlay opened would otherwise stay up until a tap.
- The move guard is not restored: no slide can be active under the screensaver any more, and upstream's `touchSliderActive` check already ignores moves without one.
- `Math.round` for `Math.rodun`.
- Why QML: these rules extend upstream's slider logic in upstream files, and moving them to C++ would rewrite the 4 files. It is listed as a deviation from ADR 0012 in `docs/UPSTREAM_MERGE.md`; the test and the guard check pin it.
- Not changed: the idle countdown and the docked re-open still don't wait for a finger on the slider. With the slide ending, there is no need.
- Not changed: upstream's Settings → Touch Slider page (`settings/settings/TouchSlider.qml`, byte-identical to v0.84.0) has a live test that listens to `TouchSliderProcessor` without a screensaver check. With that page under the screensaver, a slide also moves its test value, plays the Bump haptic and opens its "Test – …" pop-up. No device is touched. Left for a separate change if wanted.

### Tests

- New `test/qml/tst_touch_slider_screensaver.qml`, 39 results (`logs/bugfix-plan/b6/impl/out/r2/b6_fixed.log`). For each overlay: a slide under way when the screensaver opens (the value the slider showed is sent exactly once and kept, nothing more is sent under the screensaver, a change by other means stays, the overlay closes, and the slider works again afterwards); the same opening when the device already has the value (nothing sent); a slide started under the screensaver; the device unavailable mid-slide; the screensaver opening and closing before the finger lifts; the screensaver opening with no slide; a release after a press refused for an unavailable device, after a press refused under the screensaver, and in an overlay loaded after the press (nothing sent, the overlay still asks to close 1 s later). Plus the brightness typo, counted by `TestLog.typeErrors()`.
- Against v1.6.3's overlay files 29 of the 39 fail (`b6_head.log`). With one step of the fix taken out or changed (`logs/bugfix-plan/b6/impl/make_mutants.py`): no timer stop 12 fail, no last send 4, the send without its difference check 4, the send twice 4, no availability check 4, the early return without its slide check 12, `touchSliderActive` left true 16, no `close()` 12, no no-slide guard 16, the no-slide guard without `releaseTimer.start()` 4, `Math.rodun` back 1.
- The whole QML suite: 343 passed, 0 failed, no QWARN (`suite.log`; 304 before).
- `tools/check_touchslider_guards.py` passes on the tree, fails on v1.6.3's files (9 findings) and catches 14 seeded drifts with one finding each (`logs/bugfix-plan/b6/impl/seed_drifts.py`, output `seed_drifts.out`): `ignoreUnknownSignals` added, `close()` removed, the release's or the press's screensaver guard removed, `screensaverActive` renamed or commented out in `main.qml`, the no-slide guard removed, without `releaseTimer.start()` or with a send, the handler's early return without its slide check, its send removed or without the availability check, the press guard commented out, and `Math.rodun` back.
- The desktop simulator can't show it: there the touch slider never produces input (`openspec/specs/touch-slider/spec.md`, "Touch slider availability").

### On a remote

- Checked by the owner with the test build `v1.6.3-closeonwake-slider2` (Close on wake plus this fix, built with the pinned 5.15.19 toolchain, installed 2026-11-12, firmware 2.12.1): the slider stopped changing the device as the screensaver appeared, and no slider overlay was left after it closed. The steps: Matrix chosen, "Run after dismissal while docked" at 5 s, the remote on the dock, a page whose touch slider sets a volume or a seek position; close the screensaver and slide slowly until it comes back. Not reported on their own: that a new slide then changes only the Matrix speed, and that the volume buttons work after the close.

### For upstream (a report for the owner to file, not posted)

- `Math.rodun` in `TouchSliderBrightness.qml`, still in v0.84.0.
- A release with no slide under way sends the slider's last target (0 before any slide): after a refused press, and from an overlay loaded after the press (the entity's features arriving after the press).
- From the code, not tried: when the entity becomes unavailable mid-slide, the release returns before `updateDataTimer.stop()`, so that slide never ends either.

## 2026-11-12 Session 2: the touch slider's steps on the screensaver

**Status:** implemented and tested (C++ unit test, QML suite with the real `ChargingScreen.qml`), with the two fixes the v1.6.4 pre-release review found (section 3); released in v1.6.4 (2026-11-15). Found while the owner tested the first test build: "The slider doesn't seem to speed/slow the matrix rain". Investigation: workflow wf_c8876bbe-418, summary in `logs/bugfix-plan/slider-speed/synthesis.json` (local and gitignored, like every `logs/` path below).

### 1. What went wrong

- `ChargingScreen.qml`'s slider handler computed `delta = touchX - touchbarPrevX`, then moved `touchbarPrevX` to the new position, then returned when `abs(delta) < 3`. An update under 3 raw units was therefore thrown away, not added up, so a slide made of 1-2 unit updates changed nothing at all, however far the finger went (since 40394c7, 2026-04-08).
- Each larger update was rounded on its own (`round(speed - delta/3)`, v1.4.8), so 60 raw units made 15 to 24 steps depending on how the updates were grouped (the harness rows in `logs/bugfix-plan/slider-speed/`).
- The driver groups the movement: since v1.6.0 one update per drain of the device queue, carrying the latest position (`touchSliderEventFilter.cpp`); up to v1.5.5 one per kernel event. A slow finger gives 1-2 unit updates under either (inferred: the axis range and step size of the Remote 3's slider are recorded nowhere).
- Separately, the screensaver ignored Settings → Touch Slider → "Touch slider" ("When off, the touch slider is disabled everywhere and swiping it does nothing").

### 2. The fix

- The rule moved to C++ (ADR 0012): `src/ui/screensaverTouchbar.h`, `touchbarSteps(remainder, travel)`, whole steps of `remainder + travel` truncated toward zero, the rest carried with its sign; `kTouchbarRawPerStep = 3` keeps v1.4.8's rate (10 → 100 over 270 raw units). `ScreensaverConfig.touchbarSteps()` exposes it to QML.
- `ChargingScreen.qml`: the rest starts at 0 at each touch-down; each update passes the previous position minus the new one (so the volume-down direction is faster, as before), keeps the new rest and adds the steps to the speed or density, clamped to 10..100 as before. At an end stop the steps are used up, so turning back responds at once.
- `touchbarSpeedActive` also needs `Config.touchSliderEnabled`.
- Kept as is: the switches (DPAD interactive, Touchbar speed, Touch directions), the label, the direction, and a slide begun before the screensaver opened staying ended.
- Options weighed (the workflow's design step): only moving the reference after the check would still run 2-unit updates 25 % slow and keep the per-update rounding; a mapping proportional to the reported axis, like upstream's overlays, waits for the real axis range.

### 3. Found in the pre-release review

- The rain stood still during a slow slide. `MatrixRainItem::setSpeed()` restarted the tick timer at every speed change (`QTimer::start()` begins the countdown again), and `tick()` is the only thing that asks for a frame. So the rain got no frame while the writes came faster than one tick (2500/N ms, 50 ms at speed 50), that is, while a slide moved faster than 1.2·N raw units a second (60 at speed 50; the full 10 → 100 sweep is 270). Now that every unit counts, a slow slide can do that for its whole length: the review's probe with the real `MatrixRainItem` in the test container drew 1 frame in 1.2 s where about 14 were expected. The cause is old: in v1.6.3 the updates of 3 or more units could stop the rain for a moment. Fix: `setSpeed()` restarts the timer only when it would fire later than the new interval (`speedIntervalMs()`); otherwise it sets `m_rearmAtSpeed`, and the next `tick()` re-arms at the new speed. `startTimerAtSpeed()` and `startTimerAt()` clear the flag, so a pending re-arm can't undo the 3x slower timer of a held OK. The timer is coarse (Qt::CoarseTimer, "within 5 %"): right after a restart its remaining time can read a few ms above the interval, so a restart can land a few ms later than the tick it replaces, and in a burst of writes with no time between them a few restarts can follow each other. CI's first run of the release commit showed two (run 43654202791, "Upstream unit tests (CMake)"); `manySlowerWritesKeepTheTickDue` therefore uses a precise timer to test the rule itself. Real slides write tens of ms apart, so a slower write doesn't restart the timer there (`tst_speed_writes.qml`, with the real timer).
- Starfield jumped during a slow slide: every change of `starCount` rebuilt all stars at random places. `fitStars()` now adds or drops stars and keeps the rest.
- The map `ScreensaverConfig.touchbarSteps()` returns is built by the header's `touchbarStepsMap()`, so the unit test checks the keys `ChargingScreen.qml` reads and the QML mock returns the same map.
- The other findings were in the docs: status lines, the lift-window button text (a button that closes the screensaver passes its release, and a held button's repeats, to the page behind), counts and manifest rows (`logs/release-v1.6.4/review_findings.txt`).

### Tests

- `testScreensaverTouchbar` (CMake, `test/screensaver/`): 31 passed (`logs/bugfix-plan/slider-speed/impl/out/c1/touchbar_real.log`). Mutants of the header each fail: rounding instead of truncation 4 fail, flooring negative travel 5, the rest dropped 18, the incoming rest ignored 15, 4 raw units per step 19.
- `tst_touchbar_speed.qml` (QML suite): 25 results with the REAL `ChargingScreen.qml` (new `MockChargingScreenHost.h`). Against v1.6.3's `ChargingScreen.qml` 15 fail (`out/r1/tb_head.log`); mutants of the QML change: the rest not reset at a touch-down 1 fails, the rest not carried 13, the reference moved before the travel is counted (v1.6.3's mistake) 15, the direction flipped 15, the global switch ignored 2.
- The whole QML suite: 368 passed, no QWARN (`out/r1/suite.log`).
- After the pre-release review fixes (`logs/release-v1.6.4/fixes/`): QML 374, no QWARN (the new `tst_starfield_stars.qml`, 6 results; with v1.6.3's star code, moved unchanged into a `fitStars()` so the test can call it, its three keep-the-stars tests fail and the first-fit test passes); the rain's unit tests 264 (4 new); integration 46 (the new `tst_speed_writes.qml`, 5 results, counts the frames the REAL item draws while its speed changes every 30 or 60 ms; v1.6.3's timer drew 1, 8 and 10 frames where about 14, 36 and 19 were expected); `testScreensaverTouchbar` 34 (the map handed to QML added); `testScreensaverClosePolicy` 33.
- The desktop simulator can't show it (its touch slider never produces input).

### Checked on a remote

- Checked by the owner on 2026-11-14 with the test build `1.6.3-closeonwake-slider4` (this change and the review fixes, firmware 2.12.1): on Matrix with the switches right, a very slow slide counted the red "Speed: N" one step at a time while the rain kept falling, and a quick slide over the same distance moved it about as far; on Starfield a slide changed the density without the stars jumping; with Settings → Touch Slider → "Touch slider" off, sliding on the screensaver did nothing. The owner's words: "The rest works as expected", next to the request that became Starfield's Touchbar choice (next section).

## 2026-11-14 Session: Starfield Touchbar choice

**Status:** implemented and tested (the QML suite with the real `ChargingScreen.qml`, the settings row on its own, the C++ choice rule, a scratch check of the real `ScreensaverConfig` class), and reviewed (section 3). Released in v1.6.4 (2026-11-15). Seen in the desktop simulator on 2026-11-14 (the settings row; see Tests), and checked by the owner on the remote the same day (test build `1.6.3-closeonwake-slider5`, firmware 2.12.1; see the end of this section). Asked by the owner on 2026-11-14, after trying the test build `1.6.3-closeonwake-slider4` on the remote (firmware 2.12.1): "Starfield has no touchbar toggle. It should have a speed/density option so users can choose whether the slider changes the animation speed, the star density or have the touch slider off." Evidence in `logs/starfield-touchbar/` (local and gitignored, like every `logs/` path below).

### 1. Before

- A slide along the touch slider on the Starfield screensaver always changed the Star density: `touchbarSpeedActive` took Starfield whatever its settings (the block comment said "Starfield: always"), and Starfield's page had no row for it. Only Settings → Touch Slider → "Touch slider" off stopped it, and only since this release (the switch is upstream's; up to v1.6.3 it didn't reach the screensaver). Matrix has its own switch, "Touchbar speed" (under DPAD interactive).

### 2. The design

- Settings → Screensaver → Starfield gets "Touchbar" right below "Star density" (`StarfieldSettings.qml`, `starfieldTouchbarRow`): three chips, Speed / Density / Off (`Components.ChipPicker`, `starfieldTouchbarPicker`), under a help line for the chosen one (`controlBelow`), modelled on Close on wake's row in `GeneralBehavior.qml`. The help lines: Speed "Sliding along the touch slider changes the Animation speed.", Density "Sliding along the touch slider changes the Star density.", Off "The touch slider does nothing while the screensaver shows."
- Storage: `charging/starfieldTouchbar`, through a hand-written `Q_PROPERTY(QString starfieldTouchbar)` in `screensaverconfig.h` (first a `SCRN_STRING` line; section 3). Its getter and setter go through `uc::ui::starfieldTouchbarChoice()` in `screensaverTouchbar.h`, so it only ever reads as "speed", "density" or "off": no key, and any other value, read as "density". Density is the default, so a remote coming from v1.6.3 behaves as before until another choice is picked. `resetDefaults` removes the key with the rest of `charging` and emits `starfieldTouchbarChanged`.
- `ChargingScreen.qml`: `touchbarSpeedActive` takes Starfield only while `starfieldTouchbar !== "off"`, so with Off the press starts nothing (the overlays behind keep their own screensaver guards, so the device doesn't change either). In `onTouchXChanged`, "speed" adds the steps to `starfieldSpeed` (clamped 10..100, label "Speed: N"); anything else adds them to `starfieldDensity` as before ("Density: N"). As the property only reads as one of the three, the screensaver and the row always agree, and the picker marks Density for a stored value it doesn't know.
- Kept as is: Matrix (its three switches and its branch), the `Config.touchSliderEnabled` and `isClosing` gates, the step rule (`touchbarSteps()`, one step per 3 raw units), the direction (toward the volume-down end is faster or denser), the 10..100 clamp and the 1.2 s label.
- Why a speed write per step is safe: Starfield's speed only scales each frame's step (`StarfieldTheme.qml`: `speed = starfieldSpeed / 10`, and each star's depth drops by `speed * 4` at each paint, which a fixed 55 ms timer requests). A change restarts no timer, unlike Matrix's tick timer up to v1.6.3 (section 3 of "2026-11-12 Session 2"), and rebuilds no stars.
- Keypad: Star density ↔ the picker ↔ Star size. As on Close on wake's row, a keypad pick asks the page to reveal the row once the layout has followed (`Qt.callLater(root.settingsPage.ensureVisible, starfieldTouchbarRow)`); a touch pick leaves the page where it is. With the English texts the row keeps its height: each help line wraps to two lines at the page's 440 px in Poppins 26 (measured with ImageMagick, `logs/starfield-touchbar/review-conventions/wrap_out.txt`), so the reveal is a safeguard for translations.
- Strings: the title, the 3 chips and the 3 help lines, each with a `//:` translator comment, added to `en_US.ts` with lupdate; the other 13 `.ts` files untouched (ADR 0006). lupdate filled the new "Off" with the text of the "Off" in other contexts, still marked unfinished.
- Not changed: the row shows even while Settings → Touch Slider → "Touch slider" is off, when it has no effect, as Matrix's "Touchbar speed" switch does.

### 3. The review

- Three reviewers (the behaviour on the remote, the tests and tooling, the project's conventions), each with a verifier who tried to refute the findings (workflow `wf_c4af5862-173`, `logs/starfield-touchbar/workflow_result.json`). The behaviour and tests reviews found nothing. One conventions finding held: the rule that a value other than "speed" or "off" acts as "density" was written twice in QML (the row's `touchbarChoice` and the screensaver's branches), against ADR 0012, while Close on wake, in the same release, keeps its rule in C++. Fixed: the property itself reads only as one of the three (`uc::ui::starfieldTouchbarChoice()`, unit-tested), and the row binds it as it is.
- A separate review of the docs found wording and counts to fix (the slider's switch described as new, a reason for the keypad reveal that the measurement doesn't support, the failure count before the change), and the two Starfield settings screenshots that no longer show every row.

### Tests

- `tst_touchbar_speed.qml` (the REAL `ChargingScreen.qml`): 33 results, 8 of them new. `test_starfield_touchbar_choice` with four rows: Speed (the Animation speed 50 → 30 in 20 writes, the density untouched, label "Speed: 30"), Density (the density 50 → 30, "Density: 30"), Off (the screensaver ignores the slide, nothing written, no label) and an unknown value, "warp", written to the property (it reads back as "density"), which acts as Density; every row also checks that the Matrix speed is untouched and that the seek overlay behind sent nothing. `test_starfield_speed_direction_and_ends`: toward the volume-down end is faster, and the speed stops at 100 and at 10. `test_touch_slider_off_starfield_speed`: the global switch off with Speed changes nothing. `test_matrix_ignores_starfield_touchbar` (Off and Speed): Matrix still changes its own speed.
- New `tst_starfield_touchbar_row.qml`, which mounts `StarfieldSettings.qml`: `StarfieldTouchbarRow`, 8 tests (the chips; the row right after Star density and before Star size, and laid out directly under it; the stored choice shown; an unknown value shown as Density; a tap storing the choice without reaching the sliders above or below; LEFT / RIGHT stopping at the ends; the help per choice; the key chain down and back up, leaving the choice alone) and `StarfieldTouchbarReveal`, 2 (a keypad pick asks the page once to reveal the row; a touch pick asks nothing): 14 results with `initTestCase` / `cleanupTestCase`. The two sliders around the row got objectNames for it (`starfieldDensitySlider`, `starfieldStarSizeSlider`). The only other test that mounts the page, `tst_settings_visibility.qml`, checks visibility only, and no keypad walk covered it.
- `tst_config_defaults.qml`: the default Density, and `resetDefaults` bringing it back from Off (2 results). `MockScreensaverConfig.h` has the property, its default and its reset.
- `testScreensaverTouchbar` (`test/screensaver/`, CMake): 42 results, 8 of them new. `starfieldTouchbarChoice` keeps "speed", "density" and "off" and reads no value, an empty one, "warp", "Speed" and " off" as "density". A rule that returns the stored value as it is fails 5 of the 8 (`logs/starfield-touchbar/cmake_mutants.sh`, `out_cmake3/`); the step rule's five mutants still fail as before (`out_cmake2/`).
- The whole QML suite: 398 passed, 0 failed, no QWARN (`logs/starfield-touchbar/out_qml/qml_test.log`; 374 before, `out_qml_baseline/`), and the same after the review fix (`out_qml2/`).
- Against the code before this change (the working tree's files in `logs/starfield-touchbar/pre/`, run by `run_pre_in_container.sh`, output in `out_pre/`): with the old production files and the new mock, so that the tests can set the property, 3 of `tst_touchbar_speed.qml`'s 33 fail: Speed (the density changed instead), Off (the screensaver still took the slide) and the speed's direction and stops; the other new ones pass there, as regression guards should. The row tests fail there only because the row doesn't exist (20 failures: the missing row or picker, and in two of them the objectNames this change gave the sliders around it), and `tst_config_defaults.qml`'s two only for the old mock's missing property, so neither counts as evidence. Instead, 8 mutants of the change (`out_pre/mutants/`), each caught by its own test: DOWN from Star density skipping the row (the key chain), the Speed help missing (the help), the picker showing the raw stored value (the unknown value: index -1 instead of 1; it tested the QML mapping that the review then moved to C++), Off not stored (the tap, LEFT / RIGHT), no reveal (the keypad pick: 0 calls instead of 1), the "off" value misspelt in `ChargingScreen.qml` (Off), the speed not clamped (105 instead of 100) and the Speed label reading "Density: 30" (Speed).
- A scratch Qt Test built the real `ScreensaverConfig` (`logs/starfield-touchbar/cpp_harness/`, the host's Qt 5.15.3, not the device toolchain): 9 passed (`out/`), then 10 after the review fix (`out2/`). The property is declared, its default is "density", a write is stored under `charging/starfieldTouchbar` and notifies once, an unknown stored value reads as "density", writing an unknown value stores "density", a QML binding follows it, and `resetDefaults` restores it and notifies every property.
- Checks on 2026-11-14: `bash ./design-check.sh` 186 files, 0 problems; `python -X utf8 tools/check_touchslider_guards.py` OK; cpplint with CI's flags, 175 files, no finding.
- Desktop simulator, 2026-11-14 (`logs/sim`, a build of this tree, `v1.6.3-sim-touchbar`): the keypad walk of the Screensaver page with Starfield chosen (`runner/docs_shots.sh scan starfield 2`) shows the row right below Star density, its title on one line, the Density help on two lines and the three chips with Density marked; no QML warning in the run. Three of its frames are the new `docs/screenshots/starfield-settings-01.png` to `-03.png`. The simulator can't show the slider part (its touch slider never produces input).

### Checked on a remote, and what is still open

- Checked by the owner on 2026-11-14 with the test build `1.6.3-closeonwake-slider5` (firmware 2.12.1; "all good"): the row right below Star density with Density marked, its help line changing with each chip, and with the d-pad, DOWN from Star density reaching the chips, LEFT / RIGHT picking one and the next DOWN reaching Star size; on the screensaver, Speed changing the stars' speed (red "Speed: N") while they keep flying, Density as before without the stars jumping, Off doing nothing there and leaving the page behind alone; and Matrix's "Touchbar speed" working as before.
- Not checked on a remote: Settings → Touch Slider → "Touch slider" off together with Speed (covered by `tst_touchbar_speed.qml`), UP from Star size back to the chips (covered by `tst_starfield_touchbar_row.qml`), and the help lines in a translation.

## 2026-11-15 Session: TV Static's Flash on tap, and the theme that loads (v1.6.5)

**Status:** implemented and tested (the QML suite with the real `ChargingScreen.qml`, the C++ rule, the real `ScreensaverConfig` class) and checked in the desktop simulator (below); not yet tried on a remote. (Since then the owner tried it on the remote with test build 1.6.4-keys1 and reported the tap checks passed, 2026-11-19: see "2026-11-19/20 Session".) Planned on 2026-11-12 as B3 of the bugs the doc check found (`logs/bugfix-plan/PLAN.md`, item 2; prototype in `logs/bugfix-plan/review2/`) and approved for v1.6.5 by the owner on 2026-11-15. Evidence in `logs/v1.6.5/b3/` and `logs/v1.6.5/out/`.

### 1. Before

- A lone tap reached only Matrix: `doubleTapTimer` called `fireTapEffects()` only while `isInteractiveTheme`, which compared the stored theme name with "matrix". TV Static's flash is in its `interactiveInput()`, which only the d-pad, volume and channel keys reached (while DPAD interactive is on), plus the remembered direction when the theme opens. So "Flash on tap" (on by default) never flashed on a tap. Broken since TV Static shipped (v1.2.0).
- ChargingScreen's theme Loader loads Matrix for a theme name it doesn't know (a hand-edited `config.ini`, a downgrade from a version with a new theme). But `isInteractiveTheme`, `isSwipeableTheme` and the touch slider's check compared the name with "matrix", so that Matrix had no taps, zones, hold-to-slow, swipe speed or touch slider.

### 2. The change

- New header-only `src/ui/screensaverInputPolicy.h` (`uc::ui`, shaped like `screensaverClosePolicy.h`):
  - `loadsMatrix(theme)`: true for every name except starfield, minimal, analog and tvstatic, as the Loader decides;
  - `loneTapAction(theme, tvStaticFlashOnTap)`: "effects" for Matrix, "flash" for TV Static with its switch on, "nothing" otherwise.
- `ScreensaverConfig`:
  - `matrixLoaded`: read-only, NOTIFY `themeChanged`, the signal of the macro-made theme property;
  - `Q_INVOKABLE loneTapAction()`, which reads TV Static's own `tvStaticFlashOnTap`, not Matrix's "Flash" tap effect (`tapFlash`);
  - 140 properties.
- `ChargingScreen.qml`:
  - `doubleTapTimer` calls the new `fireLoneTap()`. "effects" calls `fireTapEffects()` as before. "flash" calls the theme's `tapFlash()`, guarded like the file's other theme calls (the item and the function must exist), then cancels a screen-off effect.
  - The close (`onOpenedChanged`, where the theme is unloaded) also stops `doubleTapTimer`. Up to v1.6.4 only `onClosed` stopped it, 50 ms later, so a tap 250–300 ms before a close let the window run out with the theme gone.
  - `isInteractiveTheme`, `isSwipeableTheme` and `touchbarSpeedActive`'s Matrix check use `matrixLoaded`.
- `TvStaticTheme.qml`: `tapFlash()` clears a partial collapse, then calls `triggerFlash()`. It doesn't check the switch, because C++ already decided. `interactiveInput()` is unchanged here; the next fix (the buttons) changes it. `BaseTheme.qml` names the optional hook.
- The flash comes 0.3 s after the tap. That is the double-tap window, which tells a single tap from a double tap; a double tap closes the screensaver without a flash.

### Tests

- `testScreensaverInputPolicy` (CMake, new): every theme name, an unknown one, an empty one and other cases; a lone tap per theme with Flash on tap on and off; only TV Static ever gets "flash". 20 results.
- `testScreensaverConfig` (CMake, new): the real class with a real `core::Api` and `Battery` (upstream testBattery's source list), on a temporary `UC_CONFIG_HOME` holding a `config.ini` such as v1.6.4 can leave.
  - Building the class writes nothing to `config.ini`.
  - `loneTapAction()` follows TV Static's own switch: on, with Matrix's "Flash" tap effect off, gives "flash"; the reverse gives "nothing".
  - `matrixLoaded` notifies with `themeChanged` and is true for "aurora".
  - 5 results. CMake programs 33 → 35 (close policy 33 and touchbar 42 unchanged).
- `tst_screensaver_tap.qml` (QML, new): the real `ChargingScreen.qml` in an asynchronous Loader like `main.qml`'s, driven by mouse events. 9 cases, 11 results.
  - TV Static: a lone tap flashes after the window; a double tap closes it without a flash; Flash on tap off; Double-tap to close off.
  - Matrix: a lone tap fires one tap-effects input after the window; a double tap fires none; a zone tap fires at once.
  - An unknown theme name taps like Matrix.
  - A tap followed by a close raises no TypeError.
- `tst_touchbar_speed.qml`: `test_unknown_theme_name_acts_as_matrix` (the touch slider changes the Matrix speed for "aurora").
- The whole QML suite: 410 (398 before), no QWARN (`logs/v1.6.5/out/b3-qml1/`).
  - That run had one failure, in `tst_notification_banner.qml` ("shown: 1252 ms, expected about 2000"): a v1.6.3 test whose files this change doesn't touch.
  - Run on its own, it passed (14 of 14, `b3-banner-rerun`, which keeps only the last run; an earlier run on its own, while another container ran on the same PC, failed the same way, and its log was not kept).
  - Not fixed here; noted for a later look. Its 2 s timer is a QML Timer, which runs on the animation clock; under the software backend that clock can run ahead of the wall clock.
  - On the tree of this change's own commit, rebuilt after the doc check (2026-11-15): 410 passed, 0 failed, no QWARN (the same figures again on 2026-11-20, `logs/v1.6.5/out/tree-c1-qml/`).
- Against HEAD's QML: the files `ChargingScreen.qml`, `TvStaticTheme.qml` and `BaseTheme.qml` from `3698b4b`, run with the new tests and mock (`logs/v1.6.5/overlay_head_b3/`, run `b3-failfirst`).
  - These fail there: in `tst_screensaver_tap.qml` the TV Static lone tap and the unknown-name tap, and in `tst_touchbar_speed.qml` the unknown-name slide.
  - The other new cases pass there, as regression guards should.
- 5 mutants (`logs/v1.6.5/mutants.py`), each caught by its own test:
  - `fireLoneTap()` without its "effects" branch: the Matrix lone tap and the unknown-name tap fail;
  - no guard and no timer stop at the close: the tap-then-close case fails, with "TypeError: Cannot call method 'tapFlash' of null";
  - `isInteractiveTheme` back to the name check: the unknown-name zone tap fires the tap effects but doesn't steer;
  - `loadsMatrix()` only for "matrix": the unknown-name tap and slide fail, and in C++ 5 rows of the input policy test and `matrixLoaded_notifiesWithTheTheme`;
  - `loneTapAction()` handed Matrix's "Flash" tap effect instead of TV Static's switch: `loneTap_followsTvStaticsOwnSwitch` fails; the header-only test can't see it. A device check on the defaults would miss that one, because both switches are on by default.
- cpplint with CI's flags on the three C++ files: nothing. design-check: 186 files, 0 problems. The touch slider guard check: OK.
- Desktop simulator, 2026-11-15 (`logs/sim`, a build of the whole v1.6.5 tree, `v1.6.5-sim1`; `runner/v165_tap2.sh` and `runner/v165_checks.sh`, shots in `logs/sim/shots/v165/`):
  - TV Static with a 5 s flash: the screen's mean brightness was 0.32 with it open, 0.88 half a second after one tap, and 0.32 again six seconds later; with Flash on tap off it stayed at 0.32.
  - With Double-tap to close off, one tap closed it.
  - A config.ini with theme=aurora opened the Matrix rain.
  - A 1 s flash was too short to see there: each simulator screenshot takes about 0.8 s.

## 2026-11-15 Session 2: the remote's keys on the screensaver (v1.6.5)

**Status:** implemented and tested (the QML suite with the real `ChargingScreen.qml` and a copy of InputController's key routing, the C++ rule, the real `ScreensaverConfig` class) and checked in the desktop simulator (below); not yet tried on a remote. (Since then tried on the remote with test build 1.6.4-keys2, 2026-11-26: see "2026-11-26 Session".) This is B4 of the bugs the doc check found (`logs/bugfix-plan/PLAN.md`, item 3; prototype in `logs/bugfix-plan/review2/`). The owner chose Q3(a) and Q4(a) on 2026-11-12 and approved it for v1.6.5 on 2026-11-15. Evidence in `logs/v1.6.5/b4/` and `logs/v1.6.5/out/`.

### 1. Before

- **A key that closed the screensaver closed it on its press.** The popup was gone about 60 ms later: its 50 ms exit, then `main.qml` switched its Loader off. UC's InputController then sent the key's release, and the repeats of a held key, to the item that had the input, the page behind (`inputController.cpp`: the release and the repeats go to the item that got the press, or to the active item once that one is gone). A cover page acts on the release: DPAD_UP opens a blind. This hit the 15 keys that always closed the screensaver, and every key with DPAD interactive off.
- **"DPAD interactive" applied to every theme.** It is shown only for Matrix, but `ButtonNavigation` checked it and never the theme. So on Starfield, Minimal, Analog and TV Static the d-pad, OK, volume and channel keys didn't close the screensaver: they did nothing visible, and on TV Static the 8 direction keys flashed it. They also stored a direction on every theme, which `restoreDirection()` replayed into the next theme, so TV Static flashed when it opened.
- **DPAD interactive and Touch directions were meant as either/or.** The only rule doing that was a `Connections` block in `ChargingScreen.qml`, which exists only while the screensaver shows. Settings could turn both on; then Touchbar speed did nothing (`touchbarSpeedActive` needed Touch directions off) and "Remember direction" showed twice.

### 2. The change

- `screensaverInputPolicy.h` gains:
  - `keyDirection(key)`, the 8 steering keys;
  - `keyAction(theme, key, dpadInteractive)`: "steer" and "ok" only on Matrix with DPAD interactive on, "close" for everything else (Q3(a): TV Static's keys close it, no key flash);
  - `directionToRestore(...)`: "" outside Matrix.

  `ScreensaverConfig` asks them through `keyAction()`, `keyDirection()` and `directionToRestore()`. No stored setting changes.
- `ChargingScreen.qml`:
  - The 24 key entries call `pressKey()` / `releaseKey()`. A key whose action is "close" is remembered at its press (`_closeOnRelease`, reset at each opening) and closes the screensaver at its release. A release whose press the screensaver didn't see does nothing: the press that woke the remote, or one pressed before it opened. (Corrected on 2026-11-20: this holds for a lone release. When a key whose press never reached the UI is held, the screensaver takes its first auto-repeat for a press and closes at the release; a key pressed before it opened stays with the page behind. The waking press is not a fixed case of it: it failed to reach the UI once, on firmware 2.9.1, and on firmware 2.12.1 an activity, whose kind that build didn't log, reached the UI before the wake in 43 of the 50 wakes that had one within 100 ms: see "2026-11-19/20 Session", section 1.)
  - `restoreDirection()` asks `directionToRestore()`.
  - The `Connections` block is gone, and `touchbarSpeedActive` no longer needs Touch directions off (Q4(a)).
- `TvStaticTheme.interactiveInput()` only clears a partial collapse, like Analog's.
- `GeneralBehavior.qml`: the Touch section's "Remember direction" (the same switch as the one under DPAD interactive) shows only while DPAD interactive is off, and the keypad chain skips it then.
- `TvStaticSettings.qml` (Q3(a)): "Flash on tap" is greyed out while Double-tap to close is off, the page's way (`enabled` + opacity 0.4, as Tracking bar speed and Flash interval; Qt's KeyNavigation skips a disabled item). The help line says why: "Needs Double-tap to close: while that is off, one tap closes the screensaver."
- The test host: `MockInputController.pressKey()` / `releaseKey()` copy InputController's routing, so the tests see where a release goes. (Changed on 2026-11-20, see that session, part C: the QML tests run the real InputController.)
- Kept: a key still held when something else closes the screensaver (a tap, Close on wake) sends its remaining repeats and its release to the page behind. Its press went to the screensaver, and the routing then falls back to the active item. (Changed on 2026-11-20, see that session, part C.)

### Tests

- `testScreensaverInputPolicy` (CMake): 68 results, 20 before.
  - Each key's direction.
  - Each of the 24 keys' action on Matrix and on a name the Loader loads Matrix for.
  - Every key closing the four clock themes, and Matrix with DPAD interactive off.
  - The direction to restore for each theme and switch combination.
- `testScreensaverConfig` (CMake, the real class): 8 results, 5 before. New: `keys_perTheme` (through the object, with `dpadEnabled` read), `direction_restoredOnMatrixOnly` and `steering_bothSwitchesMayBeOn`.
- `tst_screensaver_keys.qml` (QML, new): the real `ChargingScreen.qml` in an asynchronous Loader over a page that logs every key reaching it. 75 results.
  - The 9 keys on the 4 clock themes, with nothing reaching the page and no direction stored (36).
  - The 15 other keys on Matrix (15).
  - A held key with 3 repeats, which keeps the screensaver until it is let go (3).
  - A lone release (2).
  - Matrix steering (4) and OK.
  - Matrix with DPAD interactive off (9).
  - An unknown theme name.
  - TV Static opening without a flash, with a 5 s flash so that one played during the load would still show.
  - Both steering switches staying on.
- `tst_steering_rows.qml` (QML, new): one "Remember direction" in each of the four switch combinations, both switches staying on, and the keypad walks down and back up. 10 results.
- `tst_tvstatic_flash_on_tap_row.qml` (QML, new): enabled with Double-tap to close; greyed (0.4) with its help line without it; a tap on the greyed switch changes nothing and one on the enabled switch toggles it; the keypad skips it. 7 results.
- `tst_touchbar_speed.qml`: the "Touch directions on → inactive" row is replaced by `test_both_steering_switches_on` (the speed changes). 34 results.
- The whole QML suite: 502 passed (410 before), 0 failed, no QWARN (`logs/v1.6.5/out/b4-qml1/`); the same on the tree of this change's own commit, rebuilt after the doc check (and again on 2026-11-20, `tree-c2-qml`).
- Against the B3 tree's QML: its `ChargingScreen.qml` and `TvStaticTheme.qml`, and HEAD's `GeneralBehavior.qml` and `TvStaticSettings.qml`, with the new tests and host (`logs/v1.6.5/overlay_b3_qml/`, run `b4-failfirst`). There, 65 of the 75 key results fail:
  - the 9 keys don't close the clock themes;
  - the releases of the other keys, and of the 9 with DPAD interactive off, reach the page;
  - a held key closes at its press;
  - TV Static flashes when it opens;
  - the open screensaver switches DPAD interactive off when Touch directions comes on.

  Also failing there:
  - in `tst_steering_rows.qml`, the 'both' row and its keypad walk (two "Remember direction" rows);
  - in `tst_touchbar_speed.qml`, the both-switches test.

  The 11 failures of `tst_tvstatic_flash_on_tap_row.qml` there only show its missing objectNames, so its mutant below is its evidence.
- 8 mutants (`logs/v1.6.5/mutants.py`), each caught by its own test: 
  1. a key closes on its press again: 63 of the 75 key results fail (the release reaches the page, a held key closes at once);
  2. a release closes without a press seen: the 2 lone-release rows fail;
  3. the class hands the rule "DPAD interactive on" whatever the setting: `testScreensaverConfig::keys_perTheme` fails (the header-only test and the QML mock can't see it);
  4. the remembered direction on every theme: 4 rows of the C++ `directionToRestore` table and `direction_restoredOnMatrixOnly` fail;
  5. the touch slider still needing Touch directions off: `test_both_steering_switches_on` fails;
  6. "Remember direction" shown twice: the 'both' row of `test_rememberDirectionShownOnce` fails;
  7. Flash on tap not greyed: 3 of the row's tests fail (greyed, the tap, the keypad);
  8. the block that switched the two steering switches against each other, back: `test_bothSteeringSwitchesStayOn` fails.
- cpplint with CI's flags on the three C++ files: nothing. design-check: 186 files, 0 problems. The touch slider guard check: OK.
- Desktop simulator, 2026-11-15 (`v1.6.5-sim1`, the whole v1.6.5 tree; `runner/v165_checks.sh`, `v165_okswitch.sh` and `v165_leak_control.sh`, shots in `logs/sim/shots/v165/`):
  - On Starfield, Minimal, Analog and TV Static, Up, OK and VOLUME+ held 0.15 s: the screensaver still showed while the key was down (on Minimal the screen didn't change at all, on Analog only the second hand moved), and was gone after the release. On the main page behind it, OK's release didn't toggle the selected light.
  - A key held 1 s kept the screensaver until it was let go.
  - Over the blind's detail page (the HA demo's blind), Up and Down held 0.15 s and 1 s closed the screensaver and left the page unchanged to the pixel (its position still read "--"; the script's read of the blind's state failed, as the container has no python3). Control: Down held 0.15 s on the same page without the screensaver closed the blind (the page then showed 0 %).
  - BACK held 1.5 s with the screensaver over Settings → Screensaver: the page stayed.
  - UC's scenario "Key press on the charging screen": OK on the screensaver over Settings → User interface, with the keypad focus on "Show battery indicator everywhere", left the switch as it was (`ui/batteryEveryWhere` unchanged). The same key with the screensaver closed toggled it.

## 2026-11-15 Session 3: the quick undock check (v1.6.5, GitHub issue #3)

**Status:** implemented and tested (the hardware tests with ASan/UBSan, the C++ rule, the real `ScreensaverConfig` class, the QML suite). Tried in the desktop simulator (below; its core always reports a charger, so the check never closed the screensaver there); not yet on a remote. (Since then test build 1.6.4-keys1 ran it on the remote, and round 2 changed the rule, the re-open and the log: see "2026-11-19/20 Session". This entry is the state of 2026-11-15; where a sentence below is no longer true, it says "changed on 2026-11-20".) Asked on 2026-11-15 by a user of the development build, the reporter of issue #3:
> "if the remote is already showing the screensaver while docked (already awake) and I then undock it, it takes about 2 seconds until the screensaver disappears. Any way to make the screensaver stop instantly when being undocked?"

The owner first had it measured (Step 0 below), then approved this design in plan mode: the web API route, no on/off switch, and an "Undock delay" slider (the owner's idea: default 0.5 s, maximum 2 s). Evidence in `logs/dock-lift/probe-20261115/` and `logs/v1.6.5/undock/`.

### 1. Why it took up to 5 s

- The UI learns about the charger only from the core's `battery_status` event, at the core's battery check. On the owner's remote that check ran on a fixed 5.004 s grid: all 36 of its log lines in the test were within 0.036 s of it.
- So Close on wake closed a lifted screensaver 0-5 s after the lift: 2.5 s on average if lifts fall anywhere in the cycle (worked out, not measured: Step 0 didn't time the lifts; on its 7 lifts with the screensaver lit or dimmed, `/battery` said "off" 3.0 s on average before the core's report). At a lift that woke a dark remote, the UI decided at the wake from the old state ("a wake on the charger keeps the screensaver").

### 2. The measurement (Step 0, 2026-11-15 02:53-02:59 UTC, firmware 2.12.1, a Qi pad)

- A PC asked the remote, back to back, every ~0.21 s: `GET /api/system/power`, `/api/system/power/battery` and `/api/system/power/charger` (`charger_probe.py`, GET only).
- The owner lifted the remote 6 times with the screensaver lit, once dimmed and 4 times dark, and bumped the pad 3 times; the probe recorded what the endpoints and the core said, not the moments of the lifts.
- The clocks were aligned on 35 power-mode changes: the PC saw each 0.056-0.537 s after the core's log line, median 0.161 s.
- Results (`analysis.txt`):
  - `/battery` said "off the charger" 1.36-4.53 s before the core's report on all 6 lit lifts; 2.84 s on the dimmed one; 2.46, 2.51, 4.67 and −0.11 s on the dark ones (`/charger`: 1.32-4.82 s; 2.77 s; 2.55, 2.45, 4.62 and −0.18 s).
  - How soon after a lift the endpoint changed isn't measured. Where it came 4.5 s or more before the core's report, it changed within about 0.5 s of the lift, as the core's check 5 s before had still read "on".
  - `/api/system/power`'s own `power_supply` repeats the core's value, 0.1-0.2 s after its line.
  - The polling didn't make the core check more often (the grid held).
  - One bump gave one "off" answer on `/battery`, between "on" answers received 0.38 s apart (`analysis.txt` lists the 0.21 s to the next answer as its length), and two in a row on `/charger`; the core never saw it. How long it lasted isn't known.

### 3. The design

- **New `uc::hw::UndockCheck`** (`src/hardware/undockCheck.{h,cpp}`), built in `hardwareController` like `ScreenOffSync`, QML singleton `UndockCheck 1.0`.
- **When it asks:** while the screensaver is open (`main.qml` binds `screensaverOpen` to the Popup's `opened`: loaded, neither opening nor closing) and lit (Normal or Idle), Battery says on the charger, and Close on wake isn't Never.
  - It calls `core::Api::getBatteryRest()` every 250 ms, one request at a time; the first goes out at once. (Changed on 2026-11-20, see that session: the timer is precise and starts again at a run's first "off" answer, and after a close it goes on asking for up to 6 s, for the log.)
  - `getBatteryRest()` is a GET of `/api/system/power/battery` with Mod 5's Bearer token and helpers, a 1 s transfer timeout, logged at debug.
  - An answer arriving after a stop is dropped (ADR 0017).
- **When it closes:** after "off the charger" N times in a row, N = Undock delay / 250 ms (2 at the default 500 ms). (Changed on 2026-11-20, see that session: N = Undock delay / 250 ms + 1, 3 at the default.) It then emits `closeRequested()`, and `main.qml` calls `_closeScreensaverNow()`, like the charger-loss close.
  - An answer without `power_supply` (optional in UC's spec), an "on" reading or a failed answer starts the count again.
  - The rule is header-only in `screensaverClosePolicy.h`: `undockCloseMs()`, `undockReadingsNeeded()`, `chargerReadingFrom()`, `UndockRun`, `shouldWatchCharger()`.
  - The close comes at the N-th reading, about (N − 1) × 250 ms after the first "off" one: 250 ms at the default. So a cut shorter than 250 ms can't close it at the default, one of 250-500 ms closes it when two readings fall inside it, and a longer one always does. Whether Step 0's bump is long enough is not known (see 2). (Changed on 2026-11-20, see that session: at the default the close comes at the third reading, at least 500 ms after the first "off" answer arrived; a cut shorter than the whole delay never closes it, one longer than about 0.85 s always does, and in between it depends on the moment it begins.)
- **It never writes into `Battery`.** Keep-awake, the phantom-wake check, the dock chime and "Charging only" follow the core's report as before. A loss the core never sees would otherwise leave them believing the remote undocked until the next real change, since the core reports changes only. (Changed on 2026-11-20, see that session: it still writes nothing into `Battery`, but the phantom-wake check is now told about a quick close and takes it as activity.)
- **Safety net:** it closes only after the endpoint has said "on the charger" once since the UI started. Without it, an endpoint that always said "off" (another model, another firmware) would close every screensaver half a second after it opened.
- **Failures:** a 404 turns it off until the UI restarts; a 401 / 403, or 3 failed answers in a row, until the next opening. One warning per UI run; the core's report then closes the screensaver as before.
- **The docked re-arm:** the close comes before the core's report, so Battery still says docked, and `main.qml`'s close handler starts "Run after dismissal while docked". Counted from that close, which comes at least ~0.25 s after the lift at the default Undock delay, its 5 s minimum ends only ~0.3 s after the core's slowest report (5.004 s grid + ~0.02 s, counted from the lift), so `undockPending` (from the close until the core reports the charger gone, at most 6 s) makes `dockedRearmTimer` restart instead of reopening the screensaver in the hand that lifted it. (Changed on 2026-11-20, see that session: the close now comes at least ~0.5 s after the lift at the default, so the 5 s minimum ends ~0.55 s after the core's slowest report; and `undockPending` also holds back the wake re-open and `dockChimeGraceTimer`.)
- **Log, at info** (changed on 2026-11-20, see that session: the first line is new; the second prints its number without quotes and can carry a clause; the third now says what was read since the close):
  - "Close on wake (Undocked): off the charger for 500 ms (quick undock check), closes the screensaver";
  - "Close on wake: the core reported the charger gone N.NN s after the quick undock check", which measures the gain on every remote;
  - or "the core did not report the charger gone within 6 s".
- **Settings:** "Undock delay" under Close on wake, shown for Undocked and Always: a slider of 500-2000 ms in steps of 250, "500 ms" shown, as Power's ms sliders.
  - Help: "How long the remote must be off the charger before the screensaver closes. Raise it if bumping the charger closes the screensaver."
  - The Undocked help line now says "Closes soon after you lift the remote".
  - Stored in `charging/undockCloseMs` through a hand-written `ScreensaverConfig.undockCloseMs` (141 properties).
- **Costs and limits:**
  - About 4 requests a second to the remote's own core, only while the screensaver is lit on the charger. (Changed on 2026-11-20, see that session: also for up to 6 s after a close it asked for, while the display is on.)
  - A bump that cuts charging for longer than the delay now closes the screensaver, and so can one up to 250 ms shorter (see "When it closes"); the core's own check still catches a bump only when it falls on one. (Changed on 2026-11-20, see that session: one shorter than the delay can't, and one longer than the delay closes it for certain only from about 0.85 s at the default, the delay plus one interval and two answer times.)
  - At the 5 s setting of "Run after dismissal while docked", a lift and put-back brings the screensaver back after about 10 s, not 5: the first round ends while `undockPending` still waits for the core (up to 6 s), and the timer runs another round.
  - A lift and put-back faster than the core's check closes the screensaver, which comes back after "Run after dismissal while docked" without the chime. (Changed on 2026-11-20, see that session: one shorter than the Undock delay no longer closes it, and a longer one closes it for certain only from about 0.85 s at the default.)
  - A departure from UC's ADR 0005, next to Mod 5's REST calls (`docs/UPSTREAM_MERGE.md`).
  - Not tried on a Remote Two.

### Tests

(The counts and cases below are those of 2026-11-15. Round 2 changed and added tests: see "2026-11-19/20 Session".)

- `test_undockCheck` (`test/hardware/undock_test/`, new; the stub core's `getBatteryRest()` answers when the test says so): 29 results, with ASan/UBSan clean and no warning in the new files. The cases:
  - when it asks (8 rows);
  - the first request at once and only one in flight;
  - the close after 2, 3, 4 and 8 readings;
  - an "on" or unknown reading starting the count again;
  - the trust gate, also across openings;
  - stopping when dark, closed, off the charger or Never;
  - a late answer dropped;
  - `undockPending` cleared by the core's report and after 6 s;
  - a 404, a 401 and 403, three failures;
  - one warning per run;
  - the real 250 ms timer (the close after three readings, 0.45-1.5 s).

  Hardware tests 161 → 190.
- `testScreensaverClosePolicy` (CMake): 67 results (33 before). New:
  - the names;
  - the delay's clamp and steps (15 rows);
  - the readings (9 rows, two parsed by `QJsonDocument` as `core.cpp` does);
  - the run;
  - the watch table.
- `testScreensaverConfig` (CMake, the real class): the Undock delay through the object; 9 results.
- `tst_undock_delay_row.qml` (QML, new): 11 results.
  - The row is shown for Undocked and Always only.
  - Its title, value and range.
  - LEFT / RIGHT store the value and stop at the ends.
  - The keypad chain: Matrix, another theme, and skipped for Never.

  `tst_config_defaults.qml`: the default and its reset. `tst_close_on_wake_row.qml`: the new Undocked help line. The whole QML suite: 515 passed (502 before), 0 failed, no QWARN, on the tree of this change's own commit after the doc check (2026-11-15; the runs of 2026-11-20 reused that run's folder, `logs/v1.6.5/out/tree-c3-qml/`, so it now holds a run of the round-2 tree). The first whole run (`s3-qml1`) had 514 passed and 1 failed: `tst_close_on_wake_row.qml` still expected v1.6.4's Undocked help line.
- 6 mutants (`logs/v1.6.5/mutants.py`), each caught:
  1. an "on" or unknown reading no longer starts the count again: `anOnReadingStartsTheCountAgain`, `unknownStartsTheCountAgain`, `run_anyOtherReadingStartsAgain` fail;
  2. an answer without `power_supply` read as "off the charger": `unknownStartsTheCountAgain`, `reading(missing)`, `reading(empty answer)`, `reading(a string)` and 3 more fail;
  3. the safety net removed ("off" counted before the endpoint ever said "on the charger"): `untrustedEndpointNeverCloses` fails;
  4. it also asks while the display is off: `watchesOnlyWhenEveryConditionHolds(display off)`, `watchesOnlyWhenEveryConditionHolds(suspend)`, `stopsWhenDarkClosedUndockedOrNever`, `watch(dark)` fail;
  5. `undockPending` not cleared by the core's report: `pendingClearedByTheCoreReport` fails;
  6. a 404 no longer turns it off: `notFoundTurnsItOffForTheRun` fails.
- Desktop simulator, 2026-11-15 (`v1.6.5-sim1`, the whole v1.6.5 tree; `runner/v165_checks.sh undock` with `uc.ui.screensaver.debug`):
  - With Undocked, the quick check asked `/api/system/power/battery` every 250 ms (`[REST] GET battery 200`: the simulator core accepts the UI's token).
  - The simulator reports a charger (`power_supply: true`), so it never closed the screensaver.
  - F12 (a charger loss as the UI sees it) closed the screensaver through the core path ("Close on wake (Undocked): charger gone, closes the screensaver") and stopped the check.
  - The settings row, `runner/docs_shots.sh closeonwake minimal "" 2`: `docs/screenshots/close-on-wake-undocked.png` and `-always.png` retaken, with the title on one line and the value "500 ms"; Never's capture is unchanged to the pixel.
  - That run's log had no QML warning, only the simulator's usual environment lines (no audio, no WiFi); it was not kept (`logs/sim/ui.log` holds only the last UI start).
- Not testable offline: the re-arm guard in `main.qml`. The simulator never starts the re-arm (DEV), and on the remote the race needs a ~0.3 s stall. It is checked by review only. (Changed on 2026-11-20, see that session: its text is now pinned by `tools/check_undock_wiring.py`, and on the remote the test build restarted the re-arm that way four times.)

## 2026-11-19/20 Session: the device test of build keys1 and round 2 (v1.6.5)

**Status:** parts A, B, D and E of round 2 are implemented and tested (the hardware tests with ASan/UBSan, the C++ rules, the real `ScreensaverConfig` class, the QML suite), reviewed, and tried in the desktop simulator behind a relay that plays the charger reading (below); not on a remote until 2026-11-26, and then only in part (the entry after this one). Part C of round 2, a button held when the screensaver closes, has its own section at the end of this entry. Round 2 answers the device test of test build 1.6.4-keys1 and follows the owner's answers of 2026-11-19; the owner approved its plan in plan mode. Evidence in `logs/v1.6.5/keys1-test/` (the remote's log and its reading) and `logs/v1.6.5/round2/` (`facts.md`, `design_abd.md`, `build_abd.md`, `review_abd/`, `sim/`).

### 1. The device test of test build 1.6.4-keys1

Test build 1.6.4-keys1 carried the three parts of v1.6.5 as built by 2026-11-15: TV Static's tap, the keys, and the quick undock check with its first rule (two readings at the default). It was installed on the owner's Remote 3 on 2026-11-15 12:54:22 CET (firmware 2.12.1, on a Qi pad).

- **The owner's report (2026-11-19):** checks 1-5 (TV Static's tap) passed; the button checks (6-10) were not done; the lifts, the dark lift, the put-back and the quick lift-and-put-back were done; a bump closed the screensaver at least once.
- **The remote's journal** (2026-11-15 11:50 UTC to 2026-11-19 17:13 UTC, one boot, read with GET requests only):
  - Under the test build (its first log line is at 11:54:36 UTC), 28 closings: 12 by the quick undock check, 9 on the core's charger report, 4 with "a wake off the charger closes the screensaver", 3 by hand. 29 openings: 16 at docking, 6 by the idle screensaver, 5 by the docked re-arm, 1 by a wake (the glitch below), 1 at start-up.
  - The 12 quick closes were 7 lifts that the core's report confirmed, 4 closes that it never confirmed (below) and 1 after the glitch's re-open. Every one logged "off the charger for 500 ms": that build's rule was 2 readings a quarter second apart, so really 0.25 s or more.
  - On the 7 lifts the core also reported, the quick close came 0.23, 0.95, 1.01, 1.01, 1.24, 3.08 and 4.50 s before the core's report. On the 4 dark pick-ups it came 0.31-0.56 s after the wake.
  - 4 quick closes on 2026-11-19 were never confirmed by the core (it kept saying "charger: true"). One is very likely the quick lift-and-put-back; the others were short lifts or bumps (the log can't tell). After each, the screensaver came back 10.5-10.7 s later through "Run after dismissal while docked" (5 s on this remote; it restarted once while the lift was unconfirmed); by the code without the chime, which the journal does not log.
  - The glitch, once (2026-11-15 12:57 CET): after a dark pick-up the quick close came 0.56 s after the wake; "Suppress phantom wake-ups" (grace 2000 ms on this remote) forced the display off about 1.9 s after the wake; the core woke it again at once; that wake re-opened the screensaver (`main.qml`'s "wake while charging" branch, as Battery still said docked) for about 0.6 s, until the quick check closed it again.
  - The Qi pad's end of charge closed the dark screensaver 6 times (at 80 % five times, at 100 % once): the documented Qi-pad limit, now seen on a remote, with Undocked (the journal's one setting line is "Close on wake: Undocked", at start-up; with Always it follows from the code).
  - The check watched about 346 s in all (about 1,390 readings). It never closed a resting screensaver (12 lit rest periods of 19-31 s) and wrote no warning (no 404, no 401 / 403, no three failures in a row; single failed answers are debug lines, which the remote doesn't store). Nothing of this UI was in the standby-inhibitor list.
  - The pad never cut the charging for a moment by itself, as far as the records show (its end of charge aside): none of the 8 earlier put-downs the check watched and none of the 11 put-backs of the Step 0 probe had a drop (0 of 19), and in 14.7 h on the pad the core's battery check, one every 5 s, logged no interruption outside the test of 2026-11-19 (14.6 h of them with the display off, when the quick check does not ask).
  - Activity and wakes (activity = a key, a touch, the touch slider or a charger change, or, when it came before the wake, an entity command; that build's lines didn't say which; 5 wakes with an activity within 100 ms and a battery line of the core next to the wake are left out: 4 out of standby, where that line only gave the battery level, and 1 out of display-off, where the charger went away; in all 5 the activity came before the wake). Of the wakes with an activity within 100 ms of the wake: out of display-off (23 of 100 wakes) the activity reached the UI before the wake did in 23 of 23 (3-53 ms earlier; all 23 off the charger, and the journal has no key wake on the charger); out of standby (off the charger, and never before 90 s in the dark; 27 of 65 wakes) it came first in 20 of 27 and 10-56 ms after the wake in 7 of 27. The screensaver popup was gone 14-74 ms after its close (24 closes; one more, started while the display was off, took 109 ms).
  - Not run on that build: the Undock delay at 2000 ms, and Close on wake set to Never (no trace in the journal).

### 2. The owner's answers (2026-11-19)

Six answers, two reports and four decisions:

1. A bump closed the screensaver at least once.
2. The button checks (6-10): not yet.
3. The Undock delay must be the whole delay: the check waits for one more reading (part A).
4. A pick-up from the charger counts as a real wake for "Suppress phantom wake-ups" (part B).
5. With Always, the one short re-open after a dark pick-up stays as it is, and the docs say so (part B's limits).
6. The gap in the buttons fix on a dark or dimmed screensaver gets fixed in v1.6.5 (part C, at the end of this entry).

### 3. What changed, and why

**A. The Undock delay is a whole delay.** Build keys1 closed the screensaver after two "off" answers a quarter second apart while its log line said 500 ms, and a bump closed it at least once.

- `ui::undockReadingsNeeded(ms)` is `undockCloseMs(ms) / kUndockPollMs + 1`: 3 answers at 500 ms (the default), 9 at 2000 ms. keys1 needed one fewer.
- The poll timer (250 ms) is a `Qt::PreciseTimer` (a coarse one may fire 5 % early), and it starts again when the first "off" answer of a run arrives. The next questions leave 250, 500, ... ms after that answer arrived, so the question that completes the run is sent at least the whole delay after the run's first "off" answer arrived, however slow an answer is.
- What that guarantees, and what not (worked out, and shown by two reviewers' probes with real timers):
  - a cut of the charging shorter than the Undock delay never closes the screensaver;
  - one longer than the delay plus one interval and two answer times always closes it (about 0.85 s at the default on the remote, whose answers take about 45 ms);
  - in between it depends on the moment the cut begins: a 0.62 s cut closed at about 3 of 10 moments, a 0.70 s one at about 6 of 10 (delay 500 ms, answers of 45 ms);
  - the check sees the reading only when it asks: what the reading did between two questions it cannot tell.
- A lit lift closes 0.55-0.85 s after the reading changes at the default with answers of about 45 ms (worked out). In the simulator, whose answers take 1-13 ms (the final build's runs; 2-6 ms in the two lifts), the final build's two lit lifts closed 0.52 and 0.64 s after the relay switched the reading (parts "confirm" and "lift" of `sim/r2f`), and a third, with every answer held back 200 ms, after 0.91 s (part "slow"). Not yet measured on a remote with this rule.
- A dark pick-up: the first question leaves at the wake, so the close comes about 0.6 s after the wake on the remote when the reading already says "off" by then, and about 0.85 s after it when the reading turns "off" within the next quarter second (0.52 s in the simulator, where the reading was switched just before the wake); a reading that turns "off" later still closes it 0.55-0.85 s after that change, as on a lit lift. keys1: 0.31 s once, about that rule's shortest, and 0.52-0.56 s three times, a quarter second later, which fits a first answer after the wake that was not yet "off" (the remote stores no line per answer).
- `UndockRun::feed` uses `>=`: a delay lowered during a run completes it at the next answer.
- The slider (500-2000 ms, step 250, default 500), its title and its help line are unchanged, so there are no screenshot changes and no string changes (a new lupdate only moved 16 `<location>` line numbers in `en_US.ts`). The help line ("How long the remote must be off the charger before the screensaver closes. ...") is now true for a close by the quick check.
- The Undock delay rules only the quick check. The core's own battery report (every 5.004 s) closes the screensaver at once, whatever the delay: worked out for a lift at a random moment (the quick close's time over the 5.004 s; not counted on a remote), at 2000 ms the core's report is first in 4-5 of 10 lifts (1-2 of 10 at 500 ms).

**B. No screensaver opens while a lift is unconfirmed; a pick-up counts as a real wake.** This answers the glitch of 2026-11-15.

- `undockPending` is true from a close the quick check asked for until the core reports the charger gone, 6 s have passed (`PENDING_MS`) or the core disconnects. That timer is precise now too: on a coarse one the 6 s ended after 5.67 and 5.70 s in two simulator runs, and after 5.73 to 6.30 s on the remote (build keys1's four time-outs).
- While it is true `main.qml` opens no screensaver on the charger, in three places:
  1. "Run after dismissal while docked" (`dockedRearmTimer`, since keys1) restarts;
  2. new: the wake branch asks `ScreensaverConfig.reopensOnWake(fromIdle, charging, onCharger, undockPending)`. The rule is `ui::reopensOnWake()` in `screensaverClosePolicy.h`: upstream's "a wake from sleep while charging on the charger opens it", except while `undockPending` (ADR 0012: C++ decides, QML asks). The guard is part of the condition, so `dockedRearmTimer` is left running and opens the screensaver later if the remote stayed on the charger;
  3. new: the dock chime's grace timer (`dockChimeGraceTimer`, used with "Chime after screensaver" off and at boot) looks again one grace later.
- With the settings the UI offers, the other two places that open the screensaver can't fire while it is true: the dock handler (Battery reports only changes, and the "off" in between ends the wait) and the idle screensaver (stopped on the charger on a remote; in the desktop simulator restarted at every close with the slider's 15-55 s; only a config.ini written by hand with less than 6 s would let it open).
- New `PhantomWakeSuppressor::onQuickUndock()`, connected to `UndockCheck::closeRequested` in `hardwareController.cpp`: a quick close cancels the grace window of "Suppress phantom wake-ups" and counts as activity for its lookback. So the display is not switched off in the hand after a dark pick-up, when the close comes before the grace window runs out (see the limits).

**D. The log.** keys1's lines could not tell a bump from a short lift, and its close line said "500 ms" for 0.25 s or more. The first build of round 2 printed lengths; the review showed that the check cannot stand behind a length, because it sees the reading only when it asks (a 0.62 s cut and a 0.48 s cut could print the same figure). So the lines give bounds.

- One clock, started with the check, which keeps when each question left and when each answer came. "At least" runs from the arrival of a run's first "off" answer to the sending of the question its last "off" answer came back to. "At most" runs from the sending of the last question answered "on the charger" before the run to the arrival of the "on" answer after it; there is none when the watch had no "on" answer before the run (a lift that woke a dark remote). Milliseconds are whole numbers; seconds have two decimals, a lower bound rounded down, an upper bound up, a moment to the nearest.
- The lines, all at info, in `uc.ui.screensaver` unless said (every form: `logs/v1.6.5/round2/build_abd.md`, section 3; how to read them: `src/hardware/undockCheck.h`, "What the log can say"):
  - The close: `Close on wake (Undocked): off the charger for at least 503 ms, 3 "off" answers in a row (quick undock check, Undock delay 500 ms), closes the screensaver`. The figure is never below the delay.
  - A run of "off" answers that closed nothing: `quick undock check: off the charger for 251 to 795 ms (2 "off" answers), then on the charger again: the screensaver stays`; with one answer, `... for at most 545 ms (1 "off" answer), then on the charger again: the screensaver stays`. Without an earlier "on" answer, or when the run was ended by `an answer without power_supply` or `a failed answer`, or cut short by a stop (`then the display went off: the check stopped`; in the app also `the screensaver closed` and `the core disconnected`), the forms are `off the charger for at least 251 ms (2 "off" answers), ...` and `off the charger at 1 answer, ...`. At most 20 such lines per opening (`RUN_LINES_PER_OPENING`), and the twentieth says that no more follow. A cut that falls between two questions leaves no line.
  - After a close the check goes on asking until the endpoint says "on the charger" again, while `undockPending` and the display is on, for the log only: it closes nothing and writes nothing into Battery, three failed answers in a row end it quietly, and while the display is off it asks nothing and its timer is stopped. When the core did not report within 6 s, the line is one of:
    - `Close on wake: the core did not report the charger gone within 6 s of the quick undock check: on the charger again between 0.26 and 0.51 s after the close, so off for 0.81 to 1.35 s in all` (`within 0.26 s after the close` when no "off" answer came after the close; `so off for at least 0.81 s in all` when the closing run had no earlier "on" answer);
    - `...: still off the charger at the last answer, 5.80 s after the close (23 "off" answers since the close, none "on")`;
    - `...: no "off" or "on" answer since the close`.
  - When the core did report: `Close on wake: the core reported the charger gone 1.36 s after the quick undock check` (the number is no longer in quotes), plus `; the reading had said "on the charger" again 0.51 s after the close` when that was noted.
  - `Undock delay: 500 ms` at start-up, after `Close on wake: <choice>`, and `Undock delay set to 750 ms` on a change.
  - `Wake on the charger: re-opens the screensaver` or `Wake on the charger: not re-opening the screensaver, the quick undock check is waiting for the core's charger report`.
  - In `uc.hw`: `PhantomWakeSuppressor cancelled: <reason>`, the reason for activity one of `user input`, `entity command`, `charger change` and `off the charger (quick undock check)` (a charger report said `user input` before; unchanged: `disabled mid-grace`, `powerMode left NORMAL during grace`, `core disconnected`), and `PhantomWakeSuppressor: skipping grace (<kind> <ms> ms ago, lookback <ms> ms)` (it was `skipping grace (input <ms> ms ago, lookback <ms> ms)` for every kind). With the kind named, the next device log shows whether the waking press reaches the UI as a key (`user input`).
- The close path sets all its state first, then `undockPending`, and emits `closeRequested()` last, so a slot that ends the wait inside one of the two signals leaves nothing running.

**E. `tools/check_undock_wiring.py`.** No test loads `main.qml`, `main.cpp` or `hardwareController.cpp`, and the v1.6.0 merge dropped a touch slider guard from an upstream file that way.

- A text check (`--root`, `--self-test`, exit 0 / 1 / 2) of the wiring in those three upstream files:
  - `main.qml`: the import, the `Binding` of `screensaverOpen`, `onCloseRequested`, the two timers' guards, the whole wake condition compared with the expected text, every assignment to `chargingScreenLoader.active` that is not `= false` (five), and the Loader's own `active:` line;
  - `src/main.cpp`: the two handlers and the three start-up pushes, `setCloseOnWake` last;
  - `hardwareController.cpp`: the creation, its three connects, the connect to the suppressor, the QML registration, and the order (Power, Battery and the phantom-wake check created before it, it before its four connects).
- Its self-test breaks 51 pieces of that wiring in memory, one at a time, over the 22 kinds of message the check can give, and expects each to be named. Its docstring lists what a text check cannot see.
- CI job "Quick undock check wiring" (`undock-wiring` in `test.yml`): the check first, the self-test second, so a red run names the dropped piece.

### 4. Limits (documented, not fixed)

- **"Suppress phantom wake-ups" with a short grace window.** When the grace window is shorter than the quick close takes (about 0.6 to 0.85 s after the wake at the default Undock delay; the grace defaults to 500 ms), the display goes off first and the screensaver closes on the core's report, as in v1.6.4. The owner's remote has 2000 ms. In the flow reviewer's harness (the real `UndockCheck` and `PhantomWakeSuppressor` with their timers, the rest modelled) the cancel needed a grace about 0.4 s longer than the Undock delay: 1000 ms was enough at the default, and 2000 ms at an Undock delay of 1500 ms (with 0.06 s to spare) but not at 1750 or 2000 ms.
- **A remote that stayed on the charger.** A quick close cannot tell a pick-up from a bump or jolt that cut the charging for longer than the delay, or from a lift and put back. It cancels the grace window there too, so in the dark the display then stays on until its own timeout (about 31 s at a 30 s display timeout) instead of going off after the grace, and the screensaver returns through "Run after dismissal while docked" (about 10.5 s at 5 s, about a minute at the default 60 s), without the chime (flow-1). When one of the core's checks falls into a lift and put back, its report confirms the close instead, and the put-back is an ordinary docking, with the chime.
- **Always.** A dark pick-up is closed by the wake itself and the quick check never runs. With "Suppress phantom wake-ups" on, one re-open can follow when its grace window is about 1.5 s or longer (the quick check closes it about 0.6 s after it has opened, about 0.9 s after it begins to show, and cancels the next grace: better than v1.6.4); with a shorter grace window (the default is 500 ms) the screensaver can come and go about once a second until the core's battery check reports the lift, as in v1.6.4 (flow-4); when that report comes while a re-open is still loading, the screensaver is left showing until a tap, a key or the next change to Normal (Always closes only a loaded one, and the report cancels the grace, so no forced display-off follows; 2 of the flow skeptic's 4 runs with a 500 ms grace ended that way, `logs/v1.6.5/round2/review_verify/verify_flow.md`). The owner chose to leave this and document it.
- **Never:** nothing changes.
- **Closed by hand, then lifted.** Closing the screensaver by hand on the charger and lifting the remote in the last seconds before "Run after dismissal while docked" runs out: when the timer runs out before the core has reported the lift (that report, at most 5 s after the lift, stops it), Battery still says docked, the screensaver comes back in the hand, and the quick check closes it about 0.4 s plus the delay after it begins to show, about 0.9 s at the default (v1.6.4: it stayed until the core's report).
- **A lift at 2000 ms often closes sooner than 2 s**, at the core's own report (flow-2; part A's last point).
- **What the log leaves out.** It gives bounds, and a cut between two questions leaves no line. After a bump that closed the screensaver the check asks on only until the first "on the charger" answer, so later bumps leave no line until the screensaver is open again (about 10.5 s after the close at the 5 s setting, about a minute at 60 s); a bump on a dark screensaver is measured only from the wake it causes (flow-3). When the display was off for part of the 6 s after a close, the bounds in the time-out line are wider, not wrong.

### Tests

- The suites on the tree with parts A, B, D and E (`logs/v1.6.5/round2/abd-fix-src`, from which these parts' 21 changed files were copied into the working tree; what was changed in the working tree afterwards is not in these runs: comment corrections in six of those files, one more check in `test_undockCheck.cpp` (Reviews, below), and part C's path line and job in `.github/workflows/test.yml`; runs `logs/v1.6.5/out/r2abdfix-cmake2`, `-hw7`, `-qml2`):
  - CMake (`test/screensaver`): `testScreensaverClosePolicy` 76 results (67 before round 2), `testScreensaverConfig` 12 (9), `testScreensaverInputPolicy` 68 and `testScreensaverTouchbar` 42 (both unchanged); no build warning outside 3rd-party code.
  - Hardware, with ASan/UBSan: `test_undockCheck` 89 (29), `test_phantomWakeSuppressor` 43 (33), `test_entityController` 31, the keeper 47, power 13 and the screen-off sync 37 (unchanged): 260 in all (190), sanitizer clean.
  - QML: 522 passed (515), 0 failed, no QWARN.
- New and changed tests:
  - `test_screensaver_close_policy.cpp` (+9): the 15 delay rows with one reading more (3 … 9), the first and the last reading the delay apart for the 7 settings, a longer run completing at its next reading, and the `reopen` table (7 rows).
  - `test_screensaver_config.cpp` (+3): the Undock delay in the log (the start-up lines, a change logged once, a write that snaps to the stored value not logged); `reopensOnWake()` asking the rule and logging the decision; and `reopen_canBeCalledFromQml`, which puts the real class into a `QJSEngine` and evaluates the call as `main.qml` writes it (without `Q_INVOKABLE` it is a TypeError).
  - `test/qml/tst_reopen_on_wake.qml` (new, 7 results): the same five calls on the QML tests' `ScreensaverConfig` (`MockScreensaverConfig.h`), so a mock that always says yes, or that QML can't ask, is noticed. No QML test loads `main.qml`.
  - `test_phantomWakeSuppressor.cpp` (+10): `onQuickUndock()` cancels a running grace and is harmless without one, each cancel reason names its source (4 rows), a quick close counts for the lookback, and the skip line names the kind (3 rows).
  - `test_undockCheck.cpp` (+60): the delay (two "off" answers close nothing, both timers precise, the poll timer starting again at a run's first "off" answer, a slow first answer still giving the whole delay with the real timer, a delay lowered during a run); the close (its line, `closeRequested()` asked for last, a wait ended inside its own signal); the run lines (every form, the times of a run, a run cut short by a stop, the cap per opening); the asking after a close (it closes nothing, the first "on" answer ends it, each form of the time-out line, three failures ending it quietly, a refusal handled as while watching, only while the display is on, the core-report line); and a screensaver that opens again while `undockPending` (a safety net: nothing in `main.qml` does that with the settings the UI offers).
- How the times in the lines are checked, in three ways, none of which can fail because the machine is slow: what the check keeps (the test reads the check's own clock before and after each answer it gives and each question it lets the check ask, with waits of 20 ms or more in between), what a line prints from it (times written into the check, the whole line compared to the digit, each rounding), and, with the real timer, lower bounds only.
- Fail first, on the first build of round 2: the new tests don't build against the tree before round 2 (each uses what is new), and that tree's own tests run against the new sources fail where the old expectations no longer hold: `testScreensaverClosePolicy` 16 of 67 (the delay rows and the constants) and `test_undockCheck` 12 of 29 (two "off" answers no longer close).
- Mutants: 89 for these parts (`logs/v1.6.5/round2/mutants_abd.py`): the 88 of the build, each caught by a named test (the table is `build_abd.md`, section 6), and `r2_close_record_not_renewed`, added on 2026-11-20 with the check it needs (Reviews, below); the 19 from before round 2 still find their anchors. With part C's 24 that makes 132 in all.
- The wiring check: OK on the tree; on the tree before round 2 it reports DRIFT and names the three pieces that tree lacks (`dockChimeGraceTimer`'s guard, the wake branch asking `ScreensaverConfig.reopensOnWake(`, the connect to `PhantomWakeSuppressor::onQuickUndock`); its self-test passes (51 broken pieces, 22 kinds).
- cpplint with CI's arguments: nothing. design-check: 186 files, 0 problems. The touch slider guard check and the `setPowerMode` drift check: OK.
- Each commit's tree was also built and tested on its own (`logs/v1.6.5/out/tree_tests_r2.log`, 2026-11-20): TV Static's tap: CMake 33 / 5 / 20 / 42, hardware 31 / 47 / 13 / 37 / 33, QML 410; with the keys: CMake 33 / 8 / 68 / 42, the same hardware results, QML 502; with the quick undock check and these parts: CMake 76 / 12 / 68 / 42, hardware 31 / 47 / 13 / 37 / 43 / 89, QML 522 in its second run. Its first run had one failure, in `tst_notification_banner.qml` (v1.6.3, not touched by v1.6.5): a banner's time, which that test alone takes from the wall clock, came out as 4.8 s where about 2 s was expected (`tree-c3-qml`, then `tree-c3-qml-try2`). The cause is the test machine, not the code: the Docker VM's wall clock was being stepped forward about 2.7 s every 30 s (the clock fault named with the simulator runs below), and a timing that straddles a step reads that much too long. The test was left as it is. After the last change to a code or test file (comment corrections, and one more check in `test_undockCheck.cpp`) the code, tests and tools of that commit were built and tested once more (`logs/v1.6.5/out/final2-c3-cmake`, `-hw`, `-qml-try1`): the same figures, the QML suite at its first run. The first two trees were not run again: after their runs only their docs changed.
- Reviews. The design (`design_abd.md`) was reviewed before the build. The first build (`logs/v1.6.5/round2/abd-src`, kept frozen for the reviewers) was read by four lenses (`logs/v1.6.5/round2/review_abd/`): "truth" (the comments, the log lines and the build notes against the code and the logs; 12 findings), "state" (4), "tests" (7) and "flow" (6). Each of the 17 findings of the last three was checked again by an independent skeptic who tried to knock it down: 13 confirmed, 4 confirmed in part; "truth" had finished before the review run was cut off (a usage limit, then the PC's crash of 2026-11-19 23:15 local time) and got no skeptic. The findings were fixed in two rounds, in a copy (`abd-fix-src`): in the code, the tests or the tool; flow-1 to flow-4 are limits and went into section 4 and the docs. On 2026-11-20 the fixes for all 29 findings were checked against the final tree, lens by lens, and whatever was said to be not in order was checked a second time: by a second agent trying to refute it, or, for the one item of "truth", whose second agent was cut off, by the session lead (`logs/v1.6.5/round2/review_verify/verify_truth.md`, `verify_state.md`, `verify_tests.md`, `verify_flow.md`, `refutes_5lenses.json`): every finding was real, and none left a fault in the product code. Left over, and corrected that day: two test comments (a figure, and half a sentence), one sentence of the owner's checklist, a clause the docs lacked (how the coming and going with Always can end, section 4) and a gap in a test: nothing looked at the record's run after a second close. It is closed with one more check in `aSecondCloseStartsTheWaitAndItsRecordAnew` and the mutant `r2_close_record_not_renewed`: the hardware suite on the working tree stays at 31 / 47 / 13 / 37 / 43 / 89 (`logs/v1.6.5/out/wt-testgap`), and that mutant gives exactly one failure, in that function (`logs/v1.6.5/round2/mut/out/wt-testgap/`).
- Desktop simulator, 2026-11-19/20 (`logs/v1.6.5/round2/sim/SUMMARY.md`): the UI behind the rig's relay (`logs/sim/relay/ws_relay.py`), which answers `GET /api/system/power/battery` for the core (its `power_supply` can be replaced) and sends the UI power and battery events; script `logs/sim/runner/v165_round2.sh`. Two builds: `base`, the tree before round 2 (build keys1's code), and `r2f`, the final round-2 tree. The `r2f` runs (2026-11-20, 01:19 to 01:37 UTC by their logs) were made under a fault of the test machine's Docker VM: its clock ran about 8 % slow against the host (30.0 s there were 32.7 s on the host), and its wall clock was stepped forward about 2.7 s every 30 s (`logs/v1.6.5/round2/clockprobe/host_vs_vm.txt`). The `base` runs (2026-11-19, 19:07 to 19:39 UTC) show no sign of it; between the two lies the PC's crash of 2026-11-19 22:15 UTC. The figures quoted from `r2f` are intervals of under 7 s between log lines with no step inside (a step would show as about 2.7 s too much) and are in the VM's own time, which the UI's timers share; in the host's time they were about 9 % longer.

  | What is played | Before (`base`) | After (`r2f`) |
  |---|---|---|
  | The reading goes "off" and stays | closes after 2 answers 250 ms apart; its line says "500 ms" | closes after 3 answers: `off the charger for at least 501 ms, 3 "off" answers in a row` (the relay's own record: first to third answer 512 ms) |
  | LOW_POWER, then NORMAL, while the lift is unconfirmed | the screensaver re-opens 0.3 s after the wake and closes again 0.25 s later | `Wake on the charger: not re-opening the screensaver, ...`; nothing opens |
  | The reading goes "on" again 4.8 s after it went off; the 6 s run out | "did not report ... within 6 s", after 5.67 s | `...: on the charger again between 3.97 and 4.24 s after the close, so off for 4.48 to 5.01 s in all`, after 6.00 s |
  | A wake after the wait | re-opens | `Wake on the charger: re-opens the screensaver` |
  | A bump: 2 "off" answers, then "on" | closes the screensaver | stays: `off the charger for 251 to 759 ms (2 "off" answers), then on the charger again: the screensaver stays` |
  | A bump: 1 "off" answer | (already closed) | stays: `off the charger for at most 516 ms (1 "off" answer), then on the charger again: the screensaver stays` |
  | A quick close, then the core's report | `gone "1.61" s after`, the number in quotes | `the core reported the charger gone 1.51 s after the quick undock check` |
  | A dark pick-up: "Suppress phantom wake-ups" on with a grace of 2000 ms, the reading "off", a wake, no input | closes 0.28 s after the wake; "forced LOW_POWER" 1.9 s after it; at the next wake the screensaver re-opens for 0.6 s and the grace is armed again | closes 0.52 s after the wake; `PhantomWakeSuppressor cancelled: off the charger (quick undock check)`; no forced display-off, no re-open |
  | Every answer held back 200 ms | closes after 2 answers | closes after 3 answers (`at least 500 ms`; the relay's record: first to third answer 717 ms) |

  What the simulator cannot show: the charger itself (the relay stands in for the endpoint), the docked re-arm (it never starts in DEV), the remote's answer latency (about 45 ms on the remote; 1-13 ms in the final build's runs here) and real standby. `dockChimeGraceTimer`'s guard is exercised by no test, not by the simulator and not yet on a remote: its text is pinned by the wiring check, and a reviewer's probe showed that a single-shot QML Timer restarting itself in `onTriggered` works on Qt 5.15.3.
- Not on a remote at the time of this entry (the 2026-11-26 entry has what build keys2 then showed): everything in parts A, B and D (the three-reading rule and its timing, the wake branch opening nothing and the dock chime's grace timer waiting while a lift is unconfirmed, the quick close counting for "Suppress phantom wake-ups", the new log lines), plus what build keys1 didn't run either: the Undock delay at 2000 ms and Never. Not tried on a Remote Two.

### Part C: a button held when the screensaver closes

**Status:** implemented and tested (a CMake program on the real `InputController`, and the QML suite, which now runs on the real controller too), reviewed, and tried in the desktop simulator (below); not on a remote until 2026-11-26, and then only in part (the entry after this one). It is the owner's answer 6. Evidence in `logs/v1.6.5/round2/`: `design_c.md`, `build_c.md`, `review_c/`, `sim/`.

**The gap.** Reading the device log of build keys1 raised a gap in the keys fix of 2026-11-15 (Session 2, its "Kept" line). With Close on wake on Always, or on Undocked off the charger, a button pressed on a dark or dimmed screensaver wakes or un-dims the remote, and that wake closes the screensaver while the button is still down. The same happens when a lift or a tap closes it under a held button. The log itself could not show it: the button checks (6-10) were not done, key lines are debug lines, and the journal shows no key at a wake that closed a screensaver: of its five such lines three had no activity within 100 ms, one came 50 ms after a charger report (the activity 43 ms before that wake fits the charger change) and one was an un-dim, for which the UI logs no activity. The desktop simulator showed it on that build's code (the table below).

**Why the page behind got the key.** UC's `InputController` remembers, per key, the item that had the input at its press (`m_keyOwner`). It sends the key's auto-repeat presses and its release to that item, and to the item in front once that item is destroyed. `main.qml` switches the screensaver's Loader off right after `closed`, so the popup is destroyed, and the rest of a hold then went to the page behind on both of upstream's key paths:

- the input-ownership path: `keyPressedFor` / `keyReleasedFor` with the page as owner, so the page's own handlers ran (a blind moved, Settings walked back), and handlers that listen to every owner only while their page has the input (`Page.qml`, the two `Info.qml` popups) took the first repeat for a press;
- the QML focus chain: a page takes its focus back when the screensaver closes (`ButtonNavigation.qml`, `onHasInputControlChanged`), nothing in `src/qml` checks `isAutoRepeat`, and `Keys.onReturnPressed` in `Switch.qml`, `Button.qml` and `Checkbox.qml` acts on every Return that reaches the focused control.

**The design** (`design_c.md`: the plan's scoped call, with two corrections and one simplification from the design review of 2026-11-19).

- `Q_INVOKABLE void InputController::dropPendingKeys(QObject* owner)`, called by `ChargingScreen.qml`'s `onClosed` for the screensaver's key scope, before `releaseControl()` (the order has no effect: the keys stay the popup's until it is destroyed; the popup's own `onClosed` runs before a `Connections` handler on the Loader's item, as `main.qml`'s is, which the QML rows pin with a Loader built like `main.qml`'s; no QML test loads `main.qml` itself). It leaves a null owner and the controller itself alone, and points the `m_keyOwner` entries of `owner` at the controller. The controller is the scope of no `ButtonNavigation`, so the rest of each such key reaches no scope.
- A block in `eventFilter()`, in the KeyPress branch between `cancelDeferredRelease(key);` and `const bool activated`, takes the auto-repeat presses of such a key: `emit keyPressed(mappedKey)`, a debug line, `event->accept()` and `return true`. So a held button still counts as activity (the idle timer, the phantom-wake check, the screen-off sync), and nothing else gets the press: no `keyPressedFor`, not the keypad state, not the focus chain. Qt's ShortcutOverride before a platform key press is not held back; nothing in `src/qml` acts on one for these keys.
- The release goes through upstream's `emitKeyRelease()` unchanged, with the controller as its owner: `keyReleasedFor(<controller>, key)` matches no scope, so only `overrideActive` handlers run. Of the eight such instances only `main.qml`'s VOICE handler has a `released` (and a `long_press`) action; it saw the press on the screensaver, and without the release its 800 ms timer would start the assistant, nothing would stop it, and the next VOICE press would be ignored. The release's Qt event is not consumed (nothing in `src/qml` has a `Keys.onReleased`).
- The mark goes away through upstream's own lines: `m_keyOwner.take(key)` at the release, `m_keyOwner[key] = owner` at a new press. No lock (`m_keyOwner` is used on the UI thread only, as in `eventFilter()`).
- Why in `InputController`: `m_keyOwner` is private, and routing the repeats with the controller as owner would still let the every-owner handlers and the focused control act on them. Both files are upstream's and already carried our `touchDetected`; against upstream the change only inserts lines. The block sits in the middle of an upstream function, which STYLE_GUIDE §3.5 forbids: it has to run after the cancel of a held-back release and before the keypad state, and the guard below pins its place.
- Two points differ from the wording of the approved plan, both from the design review: the plan put the dropped keys "into a set" and had the release "delivered to no item, and the Qt event … consumed". There is no set (the entries are re-pointed); the release is announced, for the VOICE handler's sake, and its Qt event is passed on (nothing in `src/qml` has a `Keys.onReleased`, and a control that saw the press on the focus chain still gets its release).
- The 3 s hold of POWER is upstream's and untouched: it starts at the plain press, which the screensaver got, and ends in `emitKeyRelease()`. The dropped repeats neither end it nor start it again.

**What was rejected** (`design_c.md`): deferring the close (it still leaks when the wake comes first and the press lands during the 50 ms exit, and it needs state that C++ won't replay); keeping the screensaver's Loader alive after the close (17 lines of `main.qml`, and it blocks a re-open on the dock); a rule for every destroyed owner (it changes upstream's own flows, the power-off dialog and the entity screens, and is better offered upstream); and, from the first review, recording the owner at the first auto-repeat without an entry, which would close the "press never received" limit below but changes upstream's routing.

**The log** (category `uc.ui.input`).

- At info, one line per close that leaves at least one key down, the names sorted: `Key(s) still down when their owner closed: DPAD_UP; the rest of each press is ignored (owner QQuickContentItem(0x55d09cb18350, name = "QQuickPopupItem"))`. In the app the owner is the popup's content item, printed with the same quoting as the controller's `ACTIVE CONTROL ->` lines.
- At debug, which a remote doesn't store: `Key repeat dropped: "DPAD_UP"` per repeat, and upstream's own release line with the controller as the owner, `Key released: "DPAD_UP" uc::ui::InputController(0x7fff88595828)`.
- A key whose release was lost while the input was blocked still has its entry: if that entry is the screensaver's, the close re-points it and the line names it, though the key is up. Its next press overwrites the mark.

**Tests.**

- `test/screensaver/test_input_controller_dropped_keys.cpp`, target `testInputControllerDroppedKeys` (CMake, built like upstream's `testInputController`, whose own test file stays untouched): the real controller, the owners `QQuickItem`s in a `QQuickWindow` that is never shown, the keys sent as real key events to the object the controller filters, in the remote's shape (a plain press, flagged repeats, a plain release) and the desktop's (flagged release / press pairs with the 150 ms held-back release). 23 test functions, 25 results, about 8.3 s (two wait out upstream's 3 s hold of POWER). Among them `destroyedOwner_upstreamSendsItsKeysToTheItemInFront`, which states upstream's routing and is the tripwire for a merge; `dropPendingKeys_canBeCalledFromQml`, which makes the call in a `QQmlEngine`; and two for POWER (held through the drop: the power-off signal comes once, not before 2.7 s after the press; a short press: none).
- The QML tests run the real controller. `ui.inputController` is `TestInputController` in `test/qml/tst_qml_main.cpp`, a subclass of `uc::ui::InputController` whose `pressKey()` / `releaseKey()` send real key events to the object it filters; the test binary compiles `src/ui/inputController.cpp` and `src/logging.cpp`. `MockInputController`, the copy of the routing the key tests of 2026-11-15 ran on, is gone, so nothing has to be kept in step, and every `ButtonNavigation` of every QML test runs on the real controller.
- `tst_screensaver_keys.qml`: 15 new results in 10 functions (90, from 75): a key held while something else closes the screensaver (six rows: Starfield with an arrow, Minimal with BACK, TV Static with VOLUME+, and on Matrix a steering key, OK and BACK), a steering key held while another key closes it, a held key when a tap closes it, a key pressed while it closes, a key held across a re-open (the second screensaver stays open), a held VOICE still getting its release, a held VOICE starting nothing on a page with its own VOICE handler, a handler that listens to every owner getting one press and no dropped repeat, and two that pin limits: a press after the screensaver is gone acts on the page, and a key held on the page since before it opened stays the page's. The three tests that were there for a quick press of a closing key (the 9 keys on the 4 clock themes, the 15 other keys on Matrix, Matrix with DPAD interactive off: 60 rows) now also check that the screensaver is still open while the key is down, so a key that closes on its press fails its own row again.
- Fail first, with the controller and the popup of before under the new tests (`logs/v1.6.5/round2/overlay_c_base_src`): 16 of the 25 CMake results and 13 of the 90 key results fail. On that tree the page behind got `["p:DPAD_UP","p:DPAD_UP","p:DPAD_UP","r:DPAD_UP"]` in the held-key rows.
- The suites on the merged tree (`logs/v1.6.5/round2/merged3-src`, the tree test build 1.6.4-keys2 was built from; the working tree's code is the same except for comment lines in `src/main.cpp`, `src/hardware/phantomWakeSuppressor.h`, `src/hardware/undockCheck.h`, the docstring of `tools/check_undock_wiring.py` and two test files, and for one more check in `test_undockCheck.cpp`; runs `logs/v1.6.5/out/main-merged3-cmake`, `-hw`, `-qml2`): CMake `testInputControllerDroppedKeys` 25, `testScreensaverClosePolicy` 76, `testScreensaverConfig` 12, `testScreensaverInputPolicy` 68, `testScreensaverTouchbar` 42; hardware 260 as in the tests above (part C changes nothing those programs compile); QML 537 passed (522 without part C), 0 failed, no QWARN. A first QML run on that tree (`main-merged3-qml`) had one failure in a file v1.6.5 doesn't touch (`tst_notification_banner.qml`: a banner's time, which that test takes from the wall clock, came out as 3.7 s where about 1 s was expected); the run cited above is the second. The same failure came twice more, each time in another test of that file and each time gone in a second run: on the tree built for part C's commit (`logs/v1.6.5/out/tree-c4-qml`: 4.8 s where about 2 s was expected, 536 passed; `tree-c4-qml-try2`: 537 passed; its other suites: CMake 25 / 76 / 12 / 68 / 42, hardware 260) and on the one without part C (in the tests of parts A, B, D and E above). Each time the banner's time was 2.7 to 2.8 s too long, the size of the steps in the test machine's wall clock (the clock fault named with the simulator runs above; `logs/v1.6.5/round2/clockprobe/host_vs_vm.txt`): the test machine, not the code and not load. After the last change to a code or test file the code, tests and tools of part C's commit were built and tested once more (`logs/v1.6.5/out/final2-c4-cmake`, `-hw`, `-qml-try1`): CMake 25 / 76 / 12 / 68 / 42, hardware 260, QML 537 at its first run.
- CI's two jobs were reproduced on the tree with part C alone (`c-fix-src`), in a container with Qt 5.15.2 from aqt and the jobs' own build and run lines (the reviewers' scripts in `logs/v1.6.5/round2/review_c/tests/`, run unchanged; consoles `logs/v1.6.5/out/r2cfix2-ci-repro.console.txt` and `r2cfix2-ci-repro-qml.console.txt`): "Upstream unit tests (CMake)" builds 36 programs, all exit 0, the new one 25 passed, and again 30 times in a row and 30 times under processor load without a failure; "QML settings tests" builds the test binary with the real controller, the keys file passes three times and three times under load (90 results, no QWARN), and the whole suite passes (530 there, without the other parts' 7).
- Mutants: 24 for this part (`logs/v1.6.5/round2/mutants_c.py`), each caught by a named test (the table is in `build_c.md`); the seven older mutants that edit `ChargingScreen.qml` are still caught. With the 89 of parts A, B, D and E and the 19 from before round 2 that makes 132. 131 of them are caught on the merged tree (`logs/v1.6.5/round2/mut/out/merged3/RESULT.txt`: 129 in the batch; the other two, which edit the QML tests' `ScreensaverConfig`, once `tst_reopen_on_wake.qml` was in the batch's file list, `mut/out/merged3-mock/RESULT.txt`), and the 132nd, added on 2026-11-20, on the working tree (`mut/out/wt-testgap/RESULT.txt`).
- `tools/check_dropped_keys_guard.py` (`--root`, `--self-test`, exit 0 / 1 / 2): a text check, without Qt, of the declaration (in the public part of the class), the two statements of the method, the block and its place in `eventFilter()`, the upstream lines the design relies on (`m_keyOwner[key] = owner;`, `m_keyOwner.take(key)`, `emit keyReleasedFor(owner.data(), mappedKey);`, `timer->setInterval(150);`) and the `onClosed` call. OK on the tree; on the tree before round 2 it reports DRIFT with four lines (the declaration, the method, the block, the `onClosed` call); its self-test doctors 23 copies in memory, each reported, on the tree as it is and on a copy with six harmless edits. CI job "Dropped keys guard" (`dropped-keys-guard` in `test.yml`): the check first, the self-test second. A merge that drops all of part C's lines in the controller (the declaration, the method and the block), or only the block or the `onClosed` line, still builds; what the check leaves to the two tests is in its docstring.
- cpplint with CI's arguments: nothing. design-check: 186 files, 0 problems. qmllint on the three QML files: exit 0.

**Reviews.** The design was reviewed before the build (2026-11-19, read-only). The build was read by four lenses, all on the first build (`logs/v1.6.5/round2/c-src`, kept frozen for the reviewers), and their findings came back in two rounds (`logs/v1.6.5/round2/review_c/`): first "routing" (6 findings) and "truth" (7), whose fixes went into a copy, `c-fix-src`; then "flow" (3) and "tests" (7), each of whose findings was checked against `c-fix-src` before it was dealt with (`build_c.md`). Each of the 10 findings of the second round was checked again by an independent skeptic who tried to knock it down: 6 confirmed, 4 confirmed in part; the 13 of the first round got no skeptic (those two lenses had finished before the review run was cut off, as "truth" of the other parts). None of the four found a case where the page behind still acts on a key pressed on the screensaver, beyond the limits below. The two findings graded major were about tests: two guards of `dropPendingKeys()` pinned by nothing, and nothing in CI crossing the seam from QML to the real controller. The first, together with the minor c-routing-4 (no test pinned that the release takes the mark), led to three more tests with four mutants; the second led to the real controller behind the QML tests and to the CMake test making its call in a QML engine. The others were further rules and log lines that no test pinned or that no QML row exercised, tests that could not fail, comments, the log line, the guard's messages, its coverage and its self-test, two project rules, the upstream requirements the change departs from, the doc sentences to correct, and limits, which are below. On 2026-11-20 the fixes for all 23 findings were checked against the final tree, as for parts A, B, D and E (`logs/v1.6.5/round2/review_verify/verify_c-truth.md`, `verify_c-routing.md`, `verify_c-flow.md`, `verify_c-tests.md`): every finding was real and none left a fault in the code; what was left over was one wording in `docs/UPSTREAM_MERGE.md` ("the one place" where our code sits inside an upstream function: there are others), checked by the session lead and corrected that day.

**Desktop simulator**, 2026-11-19/20 (`logs/v1.6.5/round2/sim/SUMMARY.md`; script `logs/sim/runner/v165_round2.sh`). Two builds, as in the table above: `base`, the tree before round 2 (build keys1's code), and `r2f`, the final round-2 tree. A blind's page (the blind at 50) or Settings → Screensaver is behind the screensaver. The held buttons go through the UI's own Button simulator window (a press, auto-repeats after 600 ms every 150 ms, one release, like the remote's keypad); a desktop key held with xdotool sometimes gives a false release mid-hold.

| What is played | Before (`base`) | After (`r2f`) |
|---|---|---|
| Always; UP held 1.3 s on the dark screensaver across the wake | 5 repeats and the release reach the page; the blind goes from 50 to 53 | `Key(s) still down when their owner closed: DPAD_UP; the rest of each press is ignored (owner ...)`; 5 repeats dropped; nothing reaches the page; the blind stays at 50 and the page is unchanged (0 px) |
| The same, held 0.3 s | the release reaches the page; 50 to 100 | nothing; 50 |
| Always; BACK held 1.5 s; Settings → Screensaver behind | 7 repeats and the release; the page walks back to the main screen | 7 repeats dropped; the page stays (0 px) |
| Undocked; DOWN held; the charger loss (F12) closes | 6 repeats and the release; 50 to 47 | nothing; 50 |
| Always; dimmed; UP held; the un-dim closes | 6 repeats and the release; 50 to 54 | nothing; 50 |
| The wake first, UP after the screensaver has gone | the key acts on the page (50 to 51) | the same: the limit below |

What the simulator cannot show: whether and when a real remote passes the waking press to the UI, and real standby. In a reviewer's probe (the real controller and popup over a page shaped like an activity screen), on the tree before the change a POWER held through the close also ran that page's power-off handler, 16 times from the first repeat on.

**Limits** (documented, not fixed; the first two were put to the owner on 2026-11-20, with no decision yet).

- **A press after the screensaver has gone** acts on the page behind, in full (pinned by `test_pressAfterItIsGoneActsOnThePage`; the last row of the table). On a remote that is a waking press the UI handles after the core's wake. In the journal of build keys1 that showed only out of standby: of the 27 such wakes with an activity within 100 ms, the activity came 10-56 ms after the wake in 7 (two of them were followed by an IR command about 5 ms and 1 ms later, so they were buttons; the journal doesn't name the others), and out of display-off it came first in 23 of 23 (section 1). The popup was gone 14-74 ms after its close (24 closes; one more, started while the display was off, took 109 ms), and the only two wake closes out of standby were the two shortest (14 and 37 ms). So, worked out, between about 1 in 30 and about 1 in 6 of the key wakes out of standby would still act on the page; the journal holds no such case: neither of the two wakes out of standby that closed a screensaver had an activity within 100 ms. Not new: v1.6.4 and build keys1 do the same. The flow review raised one option outside the approved plan, holding the wake's close back about 100 ms; it is not built.
- **VOICE over an activity.** `main.qml`'s VOICE handler stands back while an activity screen is open, and the activity's own VOICE handler is scoped, so it never sees a press made on the screensaver and gets nothing of the hold after a drop. Holding VOICE on the screensaver over an activity starts no assistant; over the main screen, or another screen that is not an activity, the same hold starts it 0.8 s after the press and stops it at the release. On the tree before part C, and in v1.6.4, the first leaked repeat started the activity's long-press timer, and its assistant came about 1.4 s after the press (1379 ms in a reviewer's probe). On a lit screensaver that nothing else closes, the keys fix of 2026-11-15 already behaves this way. Pinned as it is by `test_heldVoiceKeyStartsNothingOnAPageWithItsOwnVoiceHandler`.
- **Handlers that listen to every owner** still act on presses made on the screensaver, as in upstream and v1.6.4: a light's brightness page changes the light on the up and down arrows (and, for a light that also has a colour temperature, on volume and channel), its colour page on the up and down arrows when the light can be dimmed (upstream's requirement "Light keys on the control screen": they stay active while a popup is open on top of the screen). After a close under the held key they get no repeat.
- **The focus chain while the screensaver shows** is unchanged: neither upstream's charging screen nor ours takes the keyboard focus, and the controller passes a plain key press on as upstream's does. A control of the page behind that holds the keyboard focus gets every key there: for example the source list of a media player screen (`entities/media_player/SourceList.qml` calls `forceActiveFocus()` when it opens), whose selection moved with an arrow pressed on the screensaver in a probe with the real files; not the option list of a select entity, which the first docs pass named and which does not hold the keyboard focus (the same probe: keys pressed on the screensaver leave it alone; `logs/v1.6.5/round2/docs_check_f2/c-readmes-skeptic/`). A page that parks its focus, as the Settings pages do, gets none. So the earlier sentence "neither its press nor its release reaches the screen underneath" was too broad and is corrected in `docs/UPSTREAM_MERGE.md`.
- **A hold whose plain press the controller never got** (the input blocked at that moment, or a press the firmware didn't pass to the UI as a key, as seen once with a waking press on firmware 2.9.1, 2026-05-01): the owner is recorded only at a plain press, so the screensaver takes the first auto-repeat for a press, nothing is dropped at the close, no line is written, and the page gets the rest (shown by a reviewer's probe on the real controller). If a device check shows the page reacting with no "still down" line in the journal, this is one possible cause; a press that came after the screensaver had gone (the first limit) leaves no line either.
- **A mark that outlived its hold** (a lost release) consumes the repeats of a later hold of that key whose press was lost too, until its release. It needs two lost events in a row.
- **A key held on the page since before the screensaver opened** stays the page's (pinned by `test_keyHeldOnThePageKeepsGoingToThePage`).
- A steering press during the 50 ms exit still stores a direction, as before.

**Not on a remote at the time of this entry** (done in part on 2026-11-26, the next entry: part C's held BACK and POWER, and the keys' close on release on Starfield; not the short POWER press, Minimal, Analog, TV Static or both steering switches on): all of part C, and the keys' close on release of 2026-11-15 (the button checks 6-10 were not done on build keys1). The device checks: hold BACK about 2 s on the dark screensaver with Always, on the charger, a Settings sub-page behind (within a minute of the display going off): the screensaver closes and the page stays; hold POWER 3 s on the dark screensaver: the power-off dialog comes; wake the remote with a short POWER press: no dialog.

## 2026-11-26 Session: the device test of build keys2 (v1.6.5)

**Status:** the owner's Remote 3 (firmware 2.12.1) ran test build 1.6.4-keys2 from 2026-11-20 14:27 CET. On 2026-11-26 he did a short checklist (`logs/v1.6.5/keys2-test/owner_checklist_short.md`, 19:00 to 19:08 CET) and reported it done, with nothing wrong. The remote's log agrees on every point it can show. Evidence in `logs/v1.6.5/keys2-test/`: `devlog_20261126/` (six days of normal use), `devlog_20261126b/` and `devlog_20261126c/` (the test), `devlog_20261126b_summary.txt`, `devlog_20261126b_timeline.txt`, `summarize_log.py`.

**What the log shows of the test** (Close on wake on Undocked, Undock delay 500 ms, "Suppress phantom wake-ups" on with 2000 ms, "Run after dismissal while docked" 5 s; Matrix unless said):

- The quick undock check closed the screensaver nine times (eight with Undocked, one with Always at the end of the test), each after three "off" answers and "off the charger for at least" 500 or 501 ms. The core's own charger report followed 0.31 to 4.15 s after eight of them.
- Three of the nine were pick-ups from the dark. The wake kept the screensaver, the check closed it 0.78 or 0.79 s after the wake, the suppressor's grace was cancelled with "off the charger (quick undock check)", nothing was forced to LOW_POWER, and the screensaver opened again only after the core had reported the charger (7.2 to 17.4 s after the close).
- A lift and put-back. One cut that two answers caught (251 to 771 ms) left the screensaver up. The next closed it: the reading said "on the charger" again 0.25 to 0.52 s after the close (off for 0.75 to 1.29 s in all), the core reported no loss within 6 s, and the screensaver was back 11.2 s after the close.
- Bumps: no line that can be tied to them, and nothing in the log shows a bump closing the screensaver. (The only other "off" line, one answer at 18:04:44 UTC, came in the Starfield button part as a button closed the screensaver.) One close (18:04:20 UTC) had the charger away for 10 s by the core's report: a lift or a bump, not known.
- Buttons on Starfield: six closes, and the screensaver was back 5.5 to 5.8 s after each of the first five. After the sixth the keys stayed with the Settings page behind until a Matrix screensaver opened 11.1 s later (the theme had been changed in between). Which key closed which is the owner's checklist (short presses, a one-second hold, BACK held about 1.5 s), not the log: key lines are debug lines.
- Always, a dark screensaver over Settings -> Screensaver. "Key(s) still down when their owner closed: BACK": the keys went to the page and stayed there until the screensaver came back 5.6 s later. The same line for POWER: 3.4 s after it the power-off dialog took the keys, and gave them back 1.3 s later.
- One warning from the UI in the 28 minutes pulled for the test (17:40 to 18:08 UTC), of an old kind (a media player's repeat mode).

**What it does not show:** the wake that opens nothing while a lift is unconfirmed (no such wake came: nothing switched the display off), the wait after the dock chime, the Undock delay at 2000 ms, a short POWER press on the dark screensaver (not done), Matrix's steering (the owner's eyes), buttons on Minimal, Analog and TV Static, and both steering switches on.

**The six days of normal use before the test** (the journal starts at 2026-11-20 22:10 UTC; nothing older is kept):

- The UI did not restart.
- "Close on wake" was set to Never on 2026-11-21 18:12:53 UTC, after eight wakes in five minutes had each closed the screensaver off the charger, and stayed on Never until the test. The quick undock check logged nothing in the whole six days: the two closes on the core's charger report before the switch (2026-11-21 00:34 and 15:23 UTC) were the Qi pad's end of charge at 80 %.
- Five times on 2026-11-21 a wake closed the screensaver off the charger with a button down (OK, VOLUME-, right twice, down), each with its "Key(s) still down" line.
- The 154 warning lines are of kinds that are also in device logs older than v1.6.5, and all but the 28 failed-command lines also in the log of build keys1; none names a file that v1.6.5 changes.

**Seen, not part of v1.6.5:**

- The one docking with Starfield in the test logged seven ALSA underruns in the 1.4 s after the screensaver opened (18:04:31 UTC); the eight dockings with Matrix in the same half hour logged none, and neither did the six days. v1.6.5 changes only a comment in `StarfieldTheme.qml`, and the lines are older than v1.6.5: a device log of 2026-11-02, from before the quick undock check existed, has them at two dockings with Matrix (`logs/rainfix-test/watch_all_p7.txt`).
- "Suppress phantom wake-ups" in the six days: 137 forced sleeps, 72 of them followed by a new wake within 1.5 s. The owner's "Not now" of 2026-10-15 stands.

## 2026-11-28 Session: Matrix Auto-rotate, Stream spawn and five small fixes (v1.6.6)

**Status:** written, reviewed once and run in the test suites and in the desktop simulator on 2026-11-28; on the owner's remote as test build `v1.6.5-autorotate1` from 2026-11-28, with his OK on 2026-12-04 (section 7). Committed on 2026-12-06 (`fd74413`), followed by the tap fix of the next entry.

**Where it comes from.** The owner's report of 2026-11-21, "the autorotate setting in the matrix theme doesn't do anything", and its diagnosis (`logs/v1.6.5/autorotate/diagnosis.md`: causes C1, C2 and C3 and the side finding S1); the audit of 2026-11-26 (`logs/audit-2026-11/REPORT.md`) for Stream spawn, the tick constants, the opening in the dark, the WiFi icon and the WiFi counters. The owner's decisions: Auto-rotate wins over a remembered direction (2026-11-21); the two sliders keep the look the rain had, and Stream spawn stays on by default (2026-11-27).

### 1. Before (v1.6.5)

- **C1, by design.** A remembered direction was handed to the rain at every opening as a held direction (`ChargingScreen.restoreDirection()` to the theme's `interactiveInput()`), and a held direction stops the rotation until "restore" (OK twice). With "Remember direction" on, the default, and a direction stored, the screensaver never rotated when it opened.
- **C2, a fault with Rain layers on,** when the three layers are the only rain drawn. MatrixTheme's `gravityMode` binding puts the primary simulation into gravity mode before the settings binding enables the layers. `handleDirectionInput()` put the layers into gravity mode only when it switched the primary over, which with Auto-rotate on never happened, and a layer outside gravity mode ignores `setGravityDirection()`. The first sync then switched the layers' gravity on, and the next one set them to the primary's `direction()`: the Direction setting. Drawn: the Direction setting, held. The same lines are why OK twice, after a direction held since the opening, left each layer on the direction it had saved itself, "down".
- **C3, a fault.** "Auto-rotate was on" was read from the rotation timer, which display-off stops. After a direction taken while the display was off, "restore" switched gravity mode off for the rest of the showing.
- **S1.** The item's `m_autoRotateSpeed` and `m_autoRotateBend` started at 50 and their setters returned on an equal value, so a default or stored 50 was never mapped. The rotation ran at `GravityDirection`'s own 0.03 rad per 50 ms tick, which is what 30 % maps to; without Rain layers the trails bent at `RainSimulation`'s own 0.08 (13 % maps to 0.0814). The layers did get the mapped 50 (0.3656) on every sync.
- **Stream spawn,** on by default: `tapSpawn()` looked for one of the rain's own streams that was neither raining nor waiting to re-enter. In the app there is none between two ticks (a stream that stops waits at least 2 ticks, and the tick that ends the wait re-spawns it), so a tap started nothing.
- **The tick interval** was worked out in three places, each with its own constants. The simulation's copy capped it at 150 ms, the timer's at 300 ms, so below a speed of 1/3 (Animation speed under 17) the message timing counted on a shorter tick than the timer ran at.
- **The opening in the dark.** `main.qml` opened a screensaver that got ready while the display was off without telling it, so it ticked, and rotated, unseen until the next wake.
- **The WiFi icon.** The status bar, the entity pages' chip, the list of networks and the sheet for joining one laid a strength glyph over the full fan. In the icon font a custom UI gets, each of those glyphs is the full fan (`resources/icons/icon-mapping.json`, `icon-fallback.json`).
- **"Reset counters"** in WiFi Diagnostics also restarted the session clock and forgot when the last drop was.

### 2. The change

**Auto-rotate wins (C1).** `uc::ui::directionToRestore()` (`src/ui/screensaverInputPolicy.h`) takes the Auto-rotate setting and returns "" while it is on. Storing and forgetting a direction are as they were, so the stored one is used again once Auto-rotate is off. Both "Remember direction" rows of `GeneralBehavior.qml` say so while Auto-rotate is on (a help line; the switch stays usable, because it still decides whether a direction is stored).

**The layers rain the way the primary rain does (C2).**
- `LayerPipeline::syncLayerConfig()`: while the primary is in gravity mode each layer is put into gravity mode and given the primary's target vector; otherwise it leaves gravity mode for the primary's Direction (`RainSimulation::leaveGravityModeFor()`).
- A held direction puts the layers into gravity mode whenever they are on (`InputHandler::handleDirectionInput()`, `LayerPipeline::applyGravityOn()`).
- Wherever gravity mode ends, the layers get the primary's direction in the same step, before the streams are set up again (`applyGravityOff(direction)`, from `MatrixRainItem::setGravityMode(false)` and `endSteer()`).

**OK twice always brings Auto-rotate back (C3).** "Auto-rotate was on" is the gravity state at the moment the first direction is taken: a held direction is the only other thing that puts the rain into gravity mode. `MatrixRainItem::endSteer()` ends a held direction for "restore" and for a stop; `resumeAutoRotation()` is the one place that starts the rotation, and only while the rain runs, the display is on, gravity mode is on and no direction is held.

**The two sliders (S1).** The item applies the mapped values of its starting Rotation speed and Trail bend in its constructor, through the functions its setters use. The defaults are 30 and 13 (`ScreensaverConfig`, the item, the mock). Stored values are corrected once by `uc::ui::migrateScreensaverSettings()` (`src/ui/screensaverSettingsMigration.h`), which `ScreensaverConfig`'s constructor runs before anything reads the settings:

| Stored | Rain layers | Becomes | Why |
|---|---|---|---|
| Rotation speed 50 | any | 30 | 50 was never applied; the rotation ran at what 30 maps to |
| Trail bend 50 | off | 13 | 50 was never applied; the trails bent at about what 13 maps to |
| Trail bend 50 | on | stays 50 | the layers did bend at 50 |
| Trail bend not stored | on | 50 is written | the new default, 13, would change the look |
| any other value | any | stays | it was applied |

Its mark, `screensaverMeta/settingsRevision`, is outside the `charging/` group, which `ScreensaverConfig::resetDefaults()` removes: a reset must not make the correction run again. Trail bend's slider moves in steps of 1, because 13 is not on the old grid of 5. One stored Trail bend serves the rain with and without Rain layers, where v1.6.5 used two different rates: a later switch of Rain layers changes the curve (CHANGELOG, v1.6.6).

**Gravity mode comes back to the Direction that was set while it was on** (found in the review). With Auto-rotate on at the opening, gravity mode is switched on before the settings hand over the Direction, and the direction saved for the way back was the default, "down". `RainSimulation::setDirection()` now records a Direction set in gravity mode as the one to come back to, and `setGravityMode(false)` writes its vector again even when the name is unchanged. Dormant in the app: nothing on a remote switches Auto-rotate off while the screensaver shows.

**Stream spawn.** A tap appends its streams to the stream list, marked `tapStream`. The tick loop never re-spawns them; Auto-rotate's bend and the snap at the end of gravity mode leave their direction alone; they are removed when they have left the screen or when their life is over, and a set-up of the streams removes them all. At most 15 exist (`TAP_STREAMS_MAX`: what one tap asks for at the highest Spawn count). The lane rule counts the rain's own streams (`rainStreamCount()`), so between taps the list is the rain alone.
- Why not one of the rain's own streams: about 3 of 45 wait at any moment, against 5 to 8 asked for (the audit's probe); a fixed reserve inside the list would have changed what the existing tests mean by "every entry is rain".
- The life limit, `cols + rows + trail length`, counts only the ticks in which the stream moves. The first draft counted every tick, and a stream frozen by the stutter glitch or a chaos Freeze could end before its trail had left the screen (found in the review).

**One tick interval.** `rainTickIntervalMs(speed)` and the three `RAIN_TICK_*_MS` constants in `src/ui/rainsimulation.h` serve the timer, the slow-down of a held OK (3 times the interval) and the message timing.

**The opening in the dark.** `main.qml`'s screensaver Loader sets `item.displayOff = true` before `item.open()` when the power mode is Low_power or Suspend at that moment (an upstream file; `tools/check_undock_wiring.py` pins the lines). In `MatrixRainItem` the start-up retry returns while the display is off: with displayOff set from the start, the tick timer is stopped on purpose, and the retry would take that for a failed start. The wake (`setDisplayOff(false)`) asks for an atlas build that is still waiting, which is what the retry did in the dark up to v1.6.5.

**The WiFi icon.** `src/qml/components/overlays/WifiStrengthIcon.qml` draws the fan on a Canvas: a dot and three arcs, lit by strength (WEAK 1, OK and GOOD 2, EXCELLENT 3, none for NONE or without a connection), the red slash without a connection. Lit and unlit parts are opaque colour tokens (`textPrimary`, `surfaceSelected`). It replaces the glyph pair in `StatusBar.qml`, `WifiStatusChip.qml`, `WifiNetworkList.qml` and `WifiJoin.qml`. `TitleStatus.qml`'s warning fan (shown only with "Show WiFi indicator everywhere" off, without a connection or a signal) keeps its glyphs: it shows no strength.

**"Reset counters".** `Wifi::resetDiagnosticCounters()` sets the drop count to zero and empties the signal history; the session's start and the time of the last drop stay. The new read-only `disconnectCountReset` lets the page label the count "Drops since reset".

**For tests and diagnostics:** `MatrixRainItem::motionState()`, a read-only report of where the rain heads and why (rotating, a held direction, the layers' headings, tap streams in flight). It replaces the friend access the investigation's harness needed.

### 3. Tests

Each new rule got a test that fails without it, and deliberate faults (below) show that the tests notice when a rule is broken.

- **The Matrix item and its simulation** (`test/matrixrain/test_matrixrain.cpp`, from the comment "v1.6.6: Auto-rotate, held directions and Rain layers" on): the real item with Rain layers on (`layers_*`), a direction taken in the dark and a stop during a held direction (`restore_*`, `stop_*`), when the rotation may run (`rotation_*`), the two sliders and their starting rates (`rotationSpeedAndBend_*`, `trailBend_reachesTheLayers`), the way back from gravity mode (`gravityOff_comesBackToTheDirection`), tap streams (`tapSpawn_*`), the message timing (`messageTiming_followsTheTimer`), the start-up retry in the dark and `motionState_reportsWhereTheRainHeads`. On v1.6.5's sources 39 of the 317 results fail (`logs/v1.6.6/c2_ff_matrix.console`); the new ones that pass there guard behaviour that was kept.
- **The real objects together** (`test/screensaver_real/`, new; CI job "Screensaver, real objects (QML)"): the app's `ChargingScreen.qml` and `MatrixTheme.qml` with the real `MatrixRainItem` (built with its settings binding, which the other suites compile out), the real `ScreensaverConfig` and `InputController`. The other suites test these apart, and the Auto-rotate faults lived between them. Cases: the opening for the combinations of Auto-rotate, Rain layers and a remembered direction, and the reported case; the two sliders at the opening and while it shows; an arrow and OK twice through real keys, also with the arrow taken in the dark; a tap; the start with the display off and the wake; a control that the start-up retry still logs its line.
- **Rules and settings** (`test/screensaver/`, CMake): the `directionToRestore()` rows with Auto-rotate; `test_screensaver_settings_migration.cpp` (every stored combination of the two sliders and Rain layers, a second run, a fresh file, after `ScreensaverConfig::resetDefaults()`); `test_screensaver_config.cpp` (the first construction writes the corrections and nothing else); `test_wifi_diagnostics.cpp` on the real `Wifi` class.
- **QML** (`test/qml/`): `tst_screensaver_opening.qml` (what the theme is handed when the screensaver opens), `tst_wifi_strength_icon.qml` (the icon's states and colours, read from its own canvas), `tst_wifi_status_chip.qml`, `tst_wifi_diagnostics.qml` (the row's label), `tst_steering_rows.qml` (the note under "Remember direction").
- **Deliberate faults:** `logs/v1.6.6/mutants.py` held 83 of them on 2026-11-28 (20 for the rules and settings, 32 for the Matrix code, 13 for the real objects together, 18 for the QML suite), each re-planting one fault; it has 97 entries since 2026-12-06 (these 83, `ff_drop_new_api_tests`, which only makes the fail-first run build, and the 13 `wt_` entries of the next entry). Every one makes at least one test fail (`logs/v1.6.6/mutants_cmake.tsv`, `mutants_matrix.tsv`, `mutants_real.tsv`, `mutants_qml.tsv`). Two earlier ones were dropped because they change nothing in any order the app produces: a reserve of list capacity for tap streams, and the line of `themeLoader.onLoaded` that hands `displayOff` to a theme as it loads (the theme has loaded before `displayOff` is set).
- **Text checks of upstream files that no test loads:** `tools/check_undock_wiring.py` (now also the dark-opening lines of `main.qml`) and the new `tools/check_wifi_icon.py`, each with a self-test.
- **The final run** (2026-11-28; `logs/v1.6.6/c1_*.console`, `c2_*.console`, `c3_real.console`): Matrix 317, the real objects 43, QML 580, hardware 260, integration 46, and the 38 programs of CI's CMake job, all passing; no finding from ASan or UBSan where they run (Matrix, the real objects, integration, hardware). The integration suite's 76 warning lines are the same 76 as on the committed tree (`logs/v1.6.6/base_integration.console`).

### 4. In the desktop simulator

`logs/v1.6.6/sim/` (runner `logs/sim/runner/v166.sh`; the rig's relay plays the WiFi answers, which the core simulator does not have). The owner's settings (Rain layers on, a remembered direction "right", Direction down) on v1.6.5 (`v165/`) and on the reviewed code (`new2/`); contact sheets in `sheets/`.

- **Auto-rotate on:** v1.6.5 falls straight down and does not turn; the new build rotates (`sheets/autorotate_own.png`). Its first start logs the correction: "Trail bend stored as 50 (what Rain layers showed)", and with both sliders stored at 50 "Rotation speed 50 -> 30 (the rate the rotation ran at)".
- **Auto-rotate off:** both builds fall in the remembered direction.
- **An arrow, then OK twice,** with Auto-rotate on and off (`sheets/steer_*.png`, `remembered_*.png`).
- **A tap:** nothing on v1.6.5; streams out of the tapped spot on the new build, with and without Rain layers (`sheets/tap.png`, `tap_layers.png`).
- **A screensaver opened after the display went off** (by the idle screensaver: in the simulator, model DEV, "Run after dismissal while docked" is not armed): v1.6.5 goes on animating (`v165/dark.log`); the new build logs "Screensaver ready while the display is off: it opens with displayOff set", two shots 1.2 s apart are identical and the UI uses no CPU to speak of, and after the wake it runs (`new2/dark.log`).
- **The WiFi icon** in the status bar, on a device screen, in the list of networks and on the join sheet, for every state, before and after (`sheets/wifi_icon.png`); four greys for the unlit arcs (`sheets/wifi_unlit_options.png`); the note under "Remember direction" (`sheets/remember_direction_note.png`).

### 5. The review

One review of the finished change (`logs/v1.6.6/review/`): four reviewers (the Matrix C++; the open path and power; WiFi and the diffs to upstream files; the tests and build files), then two skeptics who tried to refute each finding. No finding of wrong behaviour in what the plan asked for. What changed because of it:

- a tap stream's life counts moving ticks only (section 2);
- gravity mode comes back to the Direction set while it was on (section 2);
- the sheet for joining a network without encryption got the icon too, the fourth place with upstream's glyph pair;
- the icon's unlit arcs are a colour token instead of the lit colour at 35 % opacity (design system: emphasis by token). The owner picked the grey on 2026-11-28 from four shown side by side (`sheets/wifi_unlit_options.png`): C, `surfaceSelected`;
- `tools/check_wifi_icon.py` and its CI job;
- the note under "Remember direction" (not in the plan; shown to the owner, who kept it with this wording on 2026-11-28);
- in the tests: the two faults that changed nothing were retargeted, the retry's control test was added, the headers say that `main.qml`'s condition is pinned as text only; a literal backslash-n in `test/qml/matrixrain_qml_test.pro`, left by a shell heredoc, and several comments were corrected.

### 6. Limits, and what was left alone

- No test runs `main.qml`'s condition for the dark opening. It is pinned as text, and the simulator showed it at work (section 4). The tests check what the screensaver does once it has been handed `displayOff` before it opens.
- No test loads `StatusBar.qml`, `WifiNetworkList.qml` or `WifiJoin.qml`. `tools/check_wifi_icon.py` pins the icon's use there as text; the look is checked in the simulator.
- One Trail bend for both looks (section 2).
- Left alone, both unreachable while Settings cannot be open under the screensaver: if Auto-rotate were switched off while a direction is held, the item would still count the direction as held; and `TitleStatus.qml`'s warning fan is brighter when the last network's strength was WEAK (since v1.4.21).
- The start-up retry of `MatrixRainItem` acts only on a rain whose tick timer is not running 2 s after it was created. `setRunning(true)` starts that timer and every paint starts a stopped one again, so with the display on the retry finds something to do only for a rain that is paused and not painted (the control test builds one without a window). It was not changed beyond the display-off check.

### 7. On a remote

Test build `v1.6.5-autorotate1` (built from the working tree with the pinned toolchain, `logs/v1.6.6/autorotate1-test/build.sh`; the bundle passed `tools/check_bundle.py`) was installed on the owner's Remote 3 (firmware 2.13.1) on 2026-11-28 at 12:04:24 CET, on his word: HTTP 201, `/api/pub/version` reports `1.6.5-autorotate1`. The start-up log (`logs/v1.6.6/autorotate1-test/startup_customui_p7.txt`) has eight warning lines, all of kinds that device logs from before this build have too, and no "Stored setting corrected" line: nothing needed correcting on his remote. His checklist: `logs/v1.6.6/owner_checklist.md`.

The result (2026-12-04): his OK for all parts. Auto-rotate at the opening works; Rotation speed reads 65 % and Trail bend 75 %, his own values, which the correction rightly left alone; Stream spawn, the WiFi icon's grey on the real display and "Reset counters" are as expected. The remote's log from 2026-11-29 01:55 to 2026-12-04 15:51 UTC (`logs/v1.6.6/autorotate1-test/devlog_20261204/`) has no restart of the UI and twice the line "Screensaver ready while the display is off: it opens with displayOff set". Of its 1050 warning lines, 594 came in five bursts on 2026-12-04 between 15:09 and 15:41 UTC from `MediaBrowser.qml`, `MenuRow.qml` and `SelectWidget.qml`, upstream files that v1.6.6 does not change; their cause is not established. He updated the remote to firmware 2.14.0 the same day, which kept the build (`logs/fw_2.14.0/post/`). In the same report he named the fault of the next entry.

## 2026-12-06 Session: a tap that wakes the remote no longer closes the screensaver (v1.6.6)

**Status:** written, reviewed, tested and run in the desktop simulator on 2026-12-06; on the owner's remote as test build `v1.6.5-autorotate2` the same day (section 6); committed as `00749ea`.

### 1. The report and the cause

The owner (2026-12-04, test build `v1.6.5-autorotate1`): with "Double-tap to close" on and "Close on wake" on Undocked or Always, one tap closes the screensaver, on a dimmed screen and on one that looks fully lit. The fault is as old as "Close on wake" (v1.6.4's three choices, and the switch before them): `main.qml`'s wake handler closed at every wake to Normal that the rule allowed, and the rule (`closesOnWake()` in `src/ui/screensaverClosePolicy.h`) did not know what caused the wake.

- A tap on a dimmed screensaver (core mode IDLE) wakes the remote: the core reports NORMAL, and the wake closed the screensaver before its own tap handling had a say.
- The "fully lit" case is the same wake. On the owner's remote the "Idle timeout" (15 s) is about as long as the display's dim timeout, so off the charger the idle screensaver opens at about the moment the core dims the display, and the screen that looks lit is already in IDLE (the idle timer itself does not depend on the dimming). The remote's log of the owner's own test (`logs/v1.6.6/taps/devlog_20261206/`, UTC): the screensaver opened at 19:04:09.2, the core entered idle mode at 19:04:10.1, the tap woke it at 19:04:12.8, and the UI logged "Close on wake (Always): a wake off the charger closes the screensaver".
- The desktop simulator did not show it (`logs/sim/runner/taps.sh`, `logs/v1.6.6/taps/console_v165.txt` and `console_new2.txt`): its core does not wake on a tap, so one tap never closed the screensaver there, on v1.6.5 or on the v1.6.6 tree.

### 2. The change

- **The rule** (`src/ui/screensaverClosePolicy.h`): `closesOnWake(choice, onCharger, loaded, byScreensaverTouch)`. A wake caused by a touch on the screensaver closes nothing, with Undocked and Always alike. `wakeByScreensaverTouch(msSinceTouch)` says which touch caused a wake: one at most `kWakeTouchBeforeMs` (300 ms) before it.
- **Both orders.** The touch reaches the UI from its own input device, the wake as the core's power-mode report, so either can come first. A touch on the screensaver at most 300 ms before the wake keeps it at once. Otherwise the close waits `kWakeCloseWaitMs` (150 ms) and is dropped if a touch on the screensaver arrives meanwhile.
- **`ScreensaverConfig`** (`src/ui/screensaverconfig.{h,cpp}`): `Q_INVOKABLE screensaverWoke(onCharger, loaded)` replaces the Q_INVOKABLE `closesOnWake()`. It logs the decision and starts a single-shot `QTimer` whose timeout is the new signal `wakeCloseRequested`. `noteScreensaverTouch()` restarts a `QElapsedTimer` (a steady clock; nothing is stored) and stops a waiting close. `cancelWakeClose()` stops one.
- **`ChargingScreen.qml`**: the touch area's `onPressed` calls `ScreensaverConfig.noteScreensaverTouch()`, on every theme. At the press, not the release: a finger that stays down (a hold, the start of a swipe) keeps the screensaver too. Only touches on the screensaver count: it is the only touch area of the popup, and no theme or overlay takes touches itself.
- **`main.qml`**: the wake handler calls `ScreensaverConfig.screensaverWoke(Battery.powerSupply, chargingScreenLoader.item !== null)` while the Loader is active (the re-open stays its `else if`); a `Connections` on ScreensaverConfig closes with `_closeScreensaverNow()` in `onWakeCloseRequested`; the Loader's `onActiveChanged` calls `cancelWakeClose()` when it goes inactive.
- **The tap itself** then goes through the existing tap handling unchanged: with "Double-tap to close" on a second tap within 0.3 s closes and a lone tap does the theme's lone-tap action; with it off the tap closes on its release, as on a lit screensaver; "Touch directions" keeps its zones.
- **Log lines** (info, `uc.ui.screensaver`): "Close on wake (Always): a wake by a touch on the screensaver keeps it" (the touch came first), "Close on wake: a touch on the screensaver followed the wake, it stays" (the report came first), and "Close on wake (Undocked): the charger report changed right after the wake, on the charger keeps the screensaver" (below).

What a user notices besides the fix: a wake that closes an open screensaver (with Always a lift or a button; with Undocked a button off the charger) closes it 150 ms later than in v1.6.5. With Undocked a lift off the charger is not such a wake: the quick undock check or the charger report closes it, and neither waits. A screensaver that is still loading is closed at once. Never is unchanged.

### 3. The dark screen: a limit

The touch that wakes a remote whose display is off does not reach the screensaver. Upstream's `InputController` drops every touch event while the power mode it was told is LOW_POWER (`m_blockTouchInput`, `src/ui/inputController.cpp`), and the waking touch comes before the core's report of NORMAL. Of the owner's wakes from the dark of 2026-12-06 that an input followed (six between 18:52 and 19:04 UTC), the first input the UI saw came 0.56 to 1.06 s after the wake in five, far outside the 150 ms. The sixth (19:01:51.07) is set aside: that wake came within 20 ms of the core's LOW_POWER, which "Suppress phantom wake-ups" had forced, in a run of such wakes, and its first input came 1.72 s later. So with Always, and with Undocked off the charger, a tap on a dark screen still closes the screensaver; the UI cannot tell it from a lift. The owner accepted that on 2026-12-06 ("it's acceptable that a tap on a dark screen still closes the screensaver with Undocked or Always, while dimmed and lit taps are fixed").

Not changed either: the touch slider and, on Matrix with "DPAD interactive" on, the d-pad (OK included) and the volume and channel keys (the 9 keys that don't close it, `keyAction()`). They don't count as a touch on the screensaver (only `ChargingScreen.qml`'s touch area calls `noteScreensaverTouch()`), so a wake they cause still closes it, with Always and with Undocked off the charger. A key press does wake the remote; whether a slide on the touch slider does was not established. Open, for the owner to decide.

### 4. Tests

- The rule: `test/screensaver/test_screensaver_close_policy.cpp`, `wake` (every row also with the touch: it never closes) and `wakeByTouch_window`.
- The real `ScreensaverConfig`: `test/screensaver/test_screensaver_config.cpp`, the nine `wake_` tests: the wait, a touch just before, a touch during the wait, an old touch, Never and Undocked on the charger, a screensaver that is still loading, a second wake, the dropped close, a charger report during the wait, and both calls from JavaScript.
- The app's `ChargingScreen.qml` with the real `ScreensaverConfig`: `test/screensaver_real/tst_wake_tap.qml`: a tap then the wake on Matrix (Always, Undocked), Starfield and Minimal, and that two quick taps then close it; the wake then a tap; a finger still down; the wake alone closes; Never.
- `main.qml`'s part is run by no test (the test file has its own copy of the `Connections`). `tools/check_undock_wiring.py` pins it as text: kinds `wake-close-ask`, `wake-close-handler`, `wake-close-call`, `wake-close-cancel`.
- Deliberate faults: the thirteen `wt_` entries of `logs/v1.6.6/mutants.py`; each made at least one test fail (`logs/v1.6.6/m_wt_*.console`); `wt_real_touch_not_reported`'s console predates its current test list. Four of them (`wt_rule_ignores_touch`, `wt_wait_closes_anyway`, `wt_old_touch_counts`, `wt_real_touch_not_reported`) were run before the review's corrections and not again.
- Final runs: `logs/v1.6.6/t2_cmake_all.console`, `t2_real.console`, `t2_qml.console`.
- Not pinned: an upper bound of the wait shorter than 600 ms (a tighter one would fail on this PC's test clock).

### 5. The simulator and the review

- Simulator (`logs/v1.6.6/sim/taps1`, `taps1b`; the build `v1.6.5-taps1`). Its core does not wake on a tap, so the script sends the wake with the tap (`PUT /api/system/power?power_mode=NORMAL`). On a dimmed idle screensaver off the charger, with Undocked and with Always: a tap then the wake kept it, the wake then a tap kept it, the wake alone closed it. The on-charger cases with Always in `taps1` are void: the script's own set-up wakes closed the screensaver before the case began.
- Review (record: `logs/v1.6.6/review/tapfix_2026-12-06.md`): three lenses (the wake path and timing, touch handling in the screensaver, the tests and the guard) and one skeptic on the fixes. No wrong-behaviour finding in normal use. Two timing findings, fixed:
  - With Undocked a screensaver that was still loading at the wake could finish loading inside the 150 ms and flash up before the close. A loading screensaver has no touch area, so its close is asked for at once.
  - The waiting close was not tied to the screensaver it was decided for. Now the Loader going inactive drops it, and a charger report during the wait (the remote put on its charger) decides the wake again at once with the new value: Undocked then keeps the screensaver, Always closes it. The skeptic found the same end state as v1.6.5 for Always, and noted that Qt 5.15 calls QML signal handlers before C++ slots, so `main.qml`'s own handler of the charger report has run by then; with a screensaver showing it opens nothing, so the order does not matter.
  - The test gaps the third lens found are filled (the finger still down, the other themes, a second wake, the charger report, the dropped close, the guard comparing the handler's body and the call's place).

### 6. On a remote

Test build `v1.6.5-autorotate2` (`logs/v1.6.6/autorotate2-test/`; the bundle passed `tools/check_bundle.py`) was installed on the owner's Remote 3 (firmware 2.14.0) on 2026-12-06 at 23:05:16 CET, on his word, at the second try (the first upload failed on a weak WiFi link, -83 dBm). The start-up log has one warning line, "Cannot find EGLConfig, returning null config", which the previous build's start-up log has too.

His test (23:07 to 23:10 CET; log in `logs/v1.6.6/autorotate2-test/devlog_20261206/`), with his word that all steps of the checklist worked:

- Always, dimmed, 22:09:02 UTC: the core woke and the UI logged "Close on wake (Always): a wake by a touch on the screensaver keeps it"; the screensaver was closed by hand six seconds later.
- Always, dimmed, 22:08:13 UTC: a wake closed the screensaver with no touch on it; the owner: a button.
- Undocked, display off, 22:09:46 UTC: a wake from the dark closed the screensaver (the limit of section 3; no input reached the UI before "Suppress phantom wake-ups" forced LOW_POWER at 22:09:48, so the log does not say what woke it).
- Not in that log: a tap on a dimmed screensaver with Undocked, and a lift off the pad (the remote was off the charger throughout).

---

## 2026-12-07 Session: the screensaver on Unfolded Circle's UI 0.88.0 (v1.7.0)

**Status:** merged, built for the desktop simulator and run in the test suites and the simulator on 2026-12-07; run on
the owner's remote as test build `1.6.6-catchup1` from 2026-12-07 and committed after his device OK on 2026-12-08
(section 7). The whole merge is in CHANGELOG v1.7.0 (developer notes) and
`docs/UPSTREAM_MERGE.md` ("Rehearsal history", 2026-12-07); the records are under `logs/catchup-0.88/` (local). This
entry holds only what concerns the screensaver.

### 1. What survived as it was

`main.qml`'s three conflict hunks were our charger handler and our wake handler against upstream's simpler ones;
ours stayed, with upstream's two new log lines (`Charging screen: power supply connected`,
`Charging screen: woke up while charging`) and its `Charging screen closed, back to …` in our `onClosed`.
`tools/check_undock_wiring.py`, `check_dropped_keys_guard.py`, `check_touchslider_guards.py` and
`check_wifi_icon.py` passed on the merged files before any other change. Upstream's black-screen fix
(`MainContainer.showWhenUncovered()`, on `activeItemChanged` and HOME) only acts when the main container has the
input, which it never has while the screensaver shows (review, lens "power and screensaver").

### 2. A web view the core asks for while the screensaver shows

Upstream 0.86.0 added web view entities with an `open` command: `WebViewController.openRequested` →
`applicationWindow.openWebView(entityId)`, which loads the web view screen into the second or third container. Both
containers and the screensaver are popups with the same z, so the one opened last is on top, and the screen's `open()`
takes the input; the screensaver gets it back only from `hostContainer` (`reclaimInput()`).

- **The rule** (the owner's choice, 2026-12-07): the request closes the screensaver and the page shows. In
  `openWebView()`, after the onboarding check: while `applicationWindow.screensaverActive`, log
  `Web view asked for while the screensaver shows: closing the screensaver for <id>`, keep the id in
  `pendingWebViewId`, call `root._closeScreensaverNow()` and return. The window's `onScreensaverActiveChanged` calls
  `Qt.callLater(applicationWindow.openPendingWebView)` when the screensaver has gone. A screensaver that is still
  loading is cancelled by `_closeScreensaverNow()` (the Loader goes inactive), which runs the same handler.
- **The first version waited** for the screensaver to close by other means. The review's point: the core has been
  answered by then, so a request from an automation (a doorbell camera) would show hours later, at the next lift.
- **With the display off** (the skeptic's finding, from the code): nothing in the UI wakes the display for the
  request. The page then loads unseen behind the closed screensaver. On the charger `onClosed` has started
  `dockedRearmTimer`, and the next wake re-opens the screensaver over the page (`reopensOnWake()`; upstream's own
  "Wake on charger" does the same with its charging screen); off the charger the idle screensaver covers it after
  the Idle timeout. If the core does wake the display for the request, "Suppress phantom wake-ups" takes that for a
  wake without activity (`openRequested` is not counted) and sends the remote back to sleep after the grace window.
  What the core does is for the device test.
- **Not handled:** a web view screen that was already open when the screensaver came up. Its page keeps running, its
  dialogs and login sheet (`WebViewDialog.qml`, `WebViewLogin.qml`) are popups that open over the screensaver and
  call `takeControl()`, and with the on-screen keyboard active the web view passes the d-pad and OK on to the page
  (two reviewers, from the code; the simulator has no web view library).

### 3. A held on-screen button when the screensaver opens

Upstream 0.88.0: holding a remote's page button repeats its command every 150 ms (`Remote::touchPressed`, the hold
starts after 600 ms) and ends with `remote.stop_send`. Upstream ends every hold through
`EntityController::cancelTouchHolds()` when touch input is blocked (LOW_POWER, SUSPEND, a blocking wait). The
screensaver opens in Normal or Idle, so a hold went on behind it until the finger lifted, the 30 s hold limit, or
the display went off.

- `main.qml`: `onScreensaverActiveChanged` calls `EntityController.cancelTouchHolds()` when `screensaverActive`
  becomes true. With no hold running it sends nothing.
- `EntityController`: the `remote.stop_send` this causes is not user activity. `m_cancellingTouchHolds` is set
  around upstream's loop, and `onEntityCommand` does not emit `entityCommandIssued` meanwhile (the keeper, the
  phantom-wake check and ScreenOffSync listen to it). A `stop_send` from a real release still counts, as up to
  v1.6.6: the skeptic showed that excluding the command by its name would have taken a release's evidence away from
  the phantom-wake check.
- Limits (skeptic, from the code): the call runs when the Loader is switched on, not when the popup has opened, so
  a hold that starts during the load goes on until the finger lifts; and a touch pressed less than 600 ms before
  the opening has no hold yet, so its release, if it still reaches the button, sends the tap behind the screensaver.

### 4. The touch slider's two new targets

Upstream 0.85.0 added `TouchSliderNumber.qml` (a number's value) and `TouchSliderColorTemperature.qml` (a light's
colour temperature). They merged without a conflict and without our guards, so the slider changed the device behind
the screensaver for these two targets. Both now have the four pieces of the other overlays (the press guard, the
release guards for the screensaver and for no slide under way, the Messages banner for an unavailable entity, and
the `onScreensaverActiveChanged` handler that sends the value reached once and closes the overlay). In upstream's
colour-temperature overlay a release with no slide under way would send position 0 as an `On` command; the no-slide
guard keeps that from happening.

### 5. What is pinned where

- `tools/check_undock_wiring.py`: kinds `webview-screensaver` (the block in `openWebView()`, as text; not its place
  inside the function) and `screensaver-changed` (the window's handler with both branches). Self-test: 70 broken
  pieces, 30 kinds.
- `tools/check_touchslider_guards.py`: six overlays. `test/qml/tst_touch_slider_screensaver.qml`: six data rows.
- `test/webview/test_webview_home.cpp`, `anOpenRequestClosesTheScreensaverAndOpensTheWebView` (upstream's program
  that loads the real `main.qml`, with `test/ui/forkMainQmlStubs.h`): the lit, loaded case. No test covers a
  screensaver that is still loading, the display off, or the docked re-open. The header comment of that case still
  describes the first version ("remembers it … opens it once the screensaver has closed"); the case itself checks
  that the screensaver closes by itself.
- `test/hardware/entityController_test/test_entityController.cpp`,
  `test_stopSendOfACancelledTouchHold_isNoUserActivity`.
- Deliberate faults: `logs/catchup-0.88/c88_mutants.py` (`wv_no_close`, `wv_no_resume`) and `c88_holds_counted` in
  `logs/v1.6.6/mutants.py`; their runs, when done, are `logs/catchup-0.88/out/cmake_mut_*` and
  `logs/catchup-0.88/mut_holds.console`.
- That the screensaver's opening ends a hold is run by no test: the guard pins the call.

### 6. The simulator

`logs/catchup-0.88/sim_compare.md`: the merged build against v1.6.6 in the same scripted runs. The five tap-and-wake
cases give the same results and log lines; `own_off`, `steer` and `tap` have identical logs; the WiFi icon is the
same in its six states; 21 of the 32 walk screenshots are pixel-identical, 5 differ by the clock or the random rain,
6 by upstream's darker default selection fill on its lists. Not run on the merged build: `wk_after_always_off`,
`own_ar50`, `tap_lay`, `note`, `wifi_rows`, `wifi_join8`; `own_ar`'s wake from display-off (the UI started with the
core in IDLE in that run; the `dark` part covers a wake from display-off on both builds).

### 7. On the remote (2026-12-08)

Test build `1.6.6-catchup1` (firmware 2.14.0, core 0.87.0), installed 2026-12-07 20:32 CET; records
`logs/catchup-0.88/catchup1-test/` and `logs/catchup-0.88/device-test/` (local).

- The owner's checklist: the screensaver opening, closing and chime on the charger, a lift, a tap on the dimmed
  screensaver (it stays), a held button, Matrix and the Kodi and Broadlink activities behaved as before; a page
  background and the new Settings rows work.
- A web page sent with `webview.open` (a temporary web view, deleted afterwards). With the screensaver dimmed off the
  charger, the screensaver closed and the page showed until the display dimmed again, when the idle screensaver opened
  over it. With the display off (on the charger and off it), the core woke the display, the screensaver closed and the
  page showed; "Suppress phantom wake-ups" (grace 2000 ms on his remote) then found no input and forced LOW_POWER after
  about 2 s, and the screensaver opened again in the dark over the page. Left for a later release (his choice):
  whether a web page counts as activity for the suppressor, and whether an open page holds off the idle screensaver.
- Not tried there: a held on-screen button when the screensaver opens; the touch slider's number and
  colour-temperature targets.
- The `TouchSlider.qml` `TypeError` and the `MediaComponent.qml` binding warnings logged when an activity screen
  opens or closes do not come from this merge: the 0.84-based test build logged them on 2026-12-04
  (`TouchSlider.qml:108`, the same `featuresLoaded()` line).

---

## 2026-12-20 Session: UI 0.89.0, the font inside the app, the Hidden messages field (v1.7.0)

**Status:** on the owner's remote (firmware 2.15.0) since 2026-12-20 as test build `1.7.0-ui089f`. The merge and the
install's side of it are in CHANGELOG v1.7.0; this entry holds what concerns the screensaver.

### 1. The font

`GlyphAtlas::loadCJKFont()` loads `:/fonts/NotoSansMonoCJKjp.otf`. The file is in `resources/screensaver/`, because
upstream's `.gitignore` ignores `resources/fonts/`. The log line `CJK font loaded: ":/fonts/…"` comes when the Matrix
rain is first built. On the remote: 2026-12-20 12:24:25 UTC, with the owner's katakana rain.

### 2. The Hidden messages field

Reported by the owner on 2026-12-20 and reproduced in the desktop simulator on three builds (`1.6.5-taps1`,
`1.7.0-lifted1`, `1.7.0-ui089c`): 10 openings and 9 closings of the keyboard in 5 s after one tap, until BACK.

- **The cause.** `InputField`'s default `moveInput: true` makes a tap open `main.qml`'s full-screen input panel
  (`keyboardInputField`), which takes the focus from the field. The Screensaver page manages its own focus since v1.6.0
  (`Settings.Page`, `ButtonNavigation.manageFocus`) and pulls it back, so the keyboard closes, the panel hands the
  input back, the page focuses the field, and the keyboard opens again. Upstream describes the loop in
  `WebViewTest.qml` and sets `moveInput: false` on every settings page.
- **The fix** (`MessageSection.qml`): `moveInput: false`; `keyboardFollowsFocus: true`, so that the field's frame and not
  its text has the focus after the keyboard has closed (the text would open it again); while typing, the field is
  scrolled to the top of the page, also when its row moves ("Subliminal messages" appears above it with the first
  letter); BACK and HOME are extended to close the keyboard first.
- **Found in the review:** another theme chosen with the keyboard up destroys the section while `typing` is true, and no
  `typingChanged` follows, so BACK and HOME stayed on the section's handlers and did nothing. `Component.onDestruction`
  restores them. The test for it failed before the fix.
- **Test:** `test/webview/test_hidden_messages_keyboard.cpp`, 18 cases; with the old `moveInput` 9 of them fail. Its
  keyboard has Qt's default style, which is lower than ours, so the "above the keyboard" case checks against our 60 %
  of the screen.

### 3. Drags on the widgets behind the screensaver

A finger on upstream's slider widget (v0.85.0) or colour wheel widget (v0.89.0) went on sending commands when the
screensaver opened under it; in the simulator two more commands each. Both end the drag in a `Connections` on
`applicationWindow` now. Test: `test/ui/test_fork_page_widgets.cpp`.

---

## 2026-12-08/20 Session: Buttons pass through and Close on wake "Lifted" (v1.7.0)

**Status:** on the owner's remote since 2026-12-09 (test builds `1.7.0-passthrough1`, `1.7.0-lifted1`, `1.7.0-ui089`,
`1.7.0-ui089f`), his OK on 2026-12-20. What a user sees and the mechanism: CHANGELOG v1.7.0. Records:
`logs/pass-through/`.

### 1. Why

- **Buttons pass through.** Since v1.6.5 the screen behind gets nothing of a button pressed on the screensaver, so that
  closing it can't move a blind. The owner wants one press to do both. Power, Back and Home have their own switches,
  his choice; on Matrix the steering buttons keep steering, also his choice.
- **Lifted.** With Undocked an idle screensaver closed at every pick-up: in his log of 2026-12-09 to 12-12, 76 of 121
  wakes off the charger that closed it had no button press behind them. Never would have kept it at a lift too.

### 2. What the reviews changed

- **Which screens get a passed key.** The first rule, "whatever has the input behind the screensaver", gave OK to a
  power-off dialog left open there. The second, "anything inside the main containers", still reached menus and sheets
  that are plain Items in them; in the page menu OK deletes a page. Now it has to be one of the screens themselves.
- **A dark press on the charger.** The press reaches the UI a few ms before the wake. When the screensaver had closed
  by then, the wake opened it again. `wakeAfterPassedKey()` stops that.
- **A downgrade.** Older builds write two of Lifted's three keys. After picking Undocked there and upgrading again, the
  leftover third key reads as Lifted; the settings page shows it.

### 3. On the remote

- `1.7.0-passthrough1`, 2026-12-09 to 12-12: 41 presses on a dark screen. 3 were POWER, which the record can't follow.
  The other 38 reached the integration, 37 as one command and one (VOLUME_DOWN, 2026-12-11 14:37:02) as two requests in
  the same millisecond (`logs/pass-through/device-use/pass_command_check.txt`, `kodi_1437.txt`). Cause not
  investigated.
- `1.7.0-lifted1`, 2026-12-13: 51 wakes off the charger kept the screensaver, one lift closed it after 501 ms
  (`logs/pass-through/lifted1-test/device-use/`).
- `1.7.0-ui089f`, 2026-12-20 (firmware 2.15.0): a lift closed it after 501 ms, 2.96 s before the core's report; VOLUME_UP
  passed to the home screen and to an activity (`logs/catchup-0.89/fix-test/d2_screensaver/`).
- Not tried there: Matrix with "DPAD interactive" on, Lifted on a pad that stops charging, and a button over a dialog left
  open under the screensaver (`test_screen_stack.cpp`,
  `test_input_controller_dropped_keys.cpp` and the simulator cover that one).

---

## 2026-12-20 Session 2: Touchbar speed without DPAD interactive (v1.7.1, unreleased)

**Status:** on the owner's remote as test build `1.7.0-touchbar1` since 2026-12-20, his OK the same day ("works"). Records:
`logs/v1.7.1/`.

- **Why.** "Touchbar speed" came in April 2026 as an extra of the d-pad's direction mode (Session 14b) and stayed a
  sub-row of "DPAD interactive", hidden and off with it. The handler in `ChargingScreen.qml` needs nothing from the d-pad.
  The owner keeps DPAD interactive off, so that buttons pass through, and had no slider on Matrix.
- **His choices:** the switch directly below "Animation speed"; off after the update for whoever has DPAD interactive off.
- **The correction** (`screensaverSettingsMigration.h`, revision 2) runs once. It can't tell a file that went back to v1.7.0
  after it ran and had DPAD interactive switched off there: after the next update the slider then changes the speed.
- **Seen on the remote:** the log line `Stored setting corrected: Touchbar speed stored as off …` at the first start
  (16:21:07 UTC). Slides are not logged; that they work with the switch on is the owner's word.
- **Not tried:** a real slide in the desktop simulator, whose touch slider is a stand-in.
- **Left as it is:** a slide is no touch on the screensaver for "Close on wake" (`noteScreensaverTouch()` is called by the
  screen's touch area only), so a slide that wakes a dimmed screensaver closes it with Always, and with Undocked off the
  charger.
