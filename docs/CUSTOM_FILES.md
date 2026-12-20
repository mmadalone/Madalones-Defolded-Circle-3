# Custom Files Manifest — UC Remote 3 Mods

Tracks every file that is custom (added by madalone) or modified from the upstream `unfoldedcircle/remote-ui` codebase. If a file is not listed here, it is upstream and should not be modified without explicit justification.

**Upstream base:** `v0.89.0` (merged 2026-12-20 for v1.7.0, merge commit `27abf10`; before it `v0.88.0`, merged 2026-12-08, merge commit `a18a9af`). The releases v1.6.0 to v1.6.6 are on `v0.84.0` (merged 2026-10-31 in v1.6.0, merge commit `94c4006`, upstream commit `781882a`; before: `v0.73.5` at v1.5.2, `v0.73.4` at v1.5.0, `v0.72.0` at v1.4.0, `v0.71.1`).  
**Last updated:** 2026-12-20 (v1.7.1: Matrix "Touchbar speed" without DPAD interactive, the voice profile inside an activity; section "v1.7.1: Touchbar speed without DPAD interactive, the voice profile inside an activity". v1.7.0: Buttons pass through and Close on wake "Lifted", the upstream v0.89.0 merge, the sounds and the font inside the app, the Hidden messages field; two upstream files modified for the first time, 79 in all; the first two "v1.7.0" sections). Before that: 2026-12-07 (the upstream v0.88.0 merge; new `test/ui/forkMainQmlStubs.h`; eight upstream files modified for the first time, 77 in all; section "v1.7.0: the 0.88 catch-up"). Before that: 2026-12-06 (v1.6.6: a tap that wakes the remote no longer closes the screensaver through Close on wake; new `test/screensaver_real/tst_wake_tap.qml`; the `screensaverClosePolicy.h`, `screensaverconfig.{h,cpp}`, `main.qml` and `ChargingScreen.qml` rows refreshed; section "v1.6.6: a tap that wakes the remote"). Before that: 2026-11-28 (v1.6.6 — Matrix Auto-rotate, the Stream spawn tap effect, one tick interval, the screensaver's opening in the dark, the WiFi strength icon and WiFi diagnostics' reset: new `src/ui/screensaverSettingsMigration.h`, `src/qml/components/overlays/WifiStrengthIcon.qml`, `test/screensaver_real/`, `test/matrixrain_sources.pri` and `test/qml/SharedContextMocks.h`; new `tools/check_wifi_icon.py`; upstream's `src/qml/settings/settings/WifiNetworkList.qml` and `WifiJoin.qml` modified for the first time; section "v1.6.6: Auto-rotate, Stream spawn, the WiFi strength icon". Also the release pipeline for v1.6.6: `build.yml` rebuilt on upstream's, three new tools, a stricter `scripts/verify-release.sh`, the font's licence; section "v1.6.6: the release pipeline"). Before that: 2026-11-26 (v1.6.5 — a button held when the screensaver closes: `InputController::dropPendingKeys()` in the upstream files `src/ui/inputController.{h,cpp}`, called from `ChargingScreen.qml`'s `onClosed`; new `test/screensaver/test_input_controller_dropped_keys.cpp` and `tools/check_dropped_keys_guard.py`; the QML tests run the real InputController instead of a mock (`tst_qml_main.cpp`, `matrixrain_qml_test.pro`); a new section below, the two `inputController` rows of the first table rewritten, and notes on the rows that described the mock. Also 2026-11-20, v1.6.5 — round 2 of the quick undock check, after the device test of test build 1.6.4-keys1: the whole Undock delay, no screensaver opening on the charger while a lift is unconfirmed, a quick close counting as activity for the phantom-wake check, log lines that give bounds; new `tools/check_undock_wiring.py` and `test/qml/tst_reopen_on_wake.qml`; new rows for `phantomWakeSuppressor.{h,cpp}` and its test; the `undockCheck.{h,cpp}`, `screensaverClosePolicy.h`, `screensaverconfig.{h,cpp}`, `hardwareController.cpp`, `core.{h,cpp}`, `main.cpp`, `main.qml`, `GeneralBehavior.qml`, `test.yml`, `en_US.ts`, test and docs rows below refreshed. Before: 2026-11-15, v1.6.5 — the quick undock check (GitHub issue #3): new `src/hardware/undockCheck.{h,cpp}`, `test/hardware/undock_test/` and `test/qml/tst_undock_delay_row.qml`, the Undock delay slider; the `screensaverClosePolicy.h`, `screensaverconfig.{h,cpp}`, `main.cpp`, `main.qml`, `GeneralBehavior.qml` and `remote-ui.pro` rows below refreshed. Also v1.6.5 — the remote's keys on the screensaver: they close it on their release, only Matrix uses keys, both steering switches may be on, Flash on tap greyed while Double-tap to close is off; new `test/qml/tst_screensaver_keys.qml`, `tst_steering_rows.qml` and `tst_tvstatic_flash_on_tap_row.qml`. Also v1.6.5 — TV Static's "Flash on tap" on a tap, and a theme name the app doesn't know getting Matrix's gestures: new `src/ui/screensaverInputPolicy.h`, `test/screensaver/test_screensaver_input_policy.cpp`, `test/screensaver/test_screensaver_config.cpp` and `test/qml/tst_screensaver_tap.qml`; the `screensaverconfig.{h,cpp}`, `remote-ui.pro`, `TvStaticTheme.qml` and `BaseTheme.qml` rows below refreshed. Before: 2026-11-15, v1.6.4 — Starfield's "Touchbar" choice: Speed / Density / Off for the touch slider on the Starfield screensaver, new `test/qml/tst_starfield_touchbar_row.qml`; the `screensaverconfig.{h,cpp}`, `StarfieldSettings.qml` and `ChargingScreen.qml` rows below refreshed. Before: 2026-11-12, v1.6.4 — the screensaver's touch-slider steps: every raw unit of a slide counts, new `src/ui/screensaverTouchbar.h`, `test/screensaver/test_screensaver_touchbar.cpp`, `test/qml/tst_touchbar_speed.qml` and `test/qml/MockChargingScreenHost.h`. Also v1.6.4 — the touch slider: a slide under way ends when the screensaver opens; new `tools/check_touchslider_guards.py`, `test/qml/tst_touch_slider_screensaver.qml` and `test/qml/MockTouchSlider.h`; the four `TouchSlider*.qml` rows below refreshed. Before: 2026-11-11, v1.6.4 — "Close on wake" becomes Never / Undocked / Always: new `src/ui/screensaverClosePolicy.h`, `test/screensaver/` and `test/qml/tst_close_on_wake_row.qml`; the `remote-ui.pro`, `screensaverconfig.{h,cpp}`, `CommonToggles.qml`, `GeneralBehavior.qml`, dock-chime wav, `TouchSlider.qml`, `MainContainer.qml` and both `main.qml` rows below refreshed, and the v1.4.21 list of modified upstream files marked as a snapshot. Before that: 2026-11-07, v1.6.3 — the Messages settings: error pop-ups or a banner, a switch for the banner of an unavailable device, banner durations, new `src/qml/settings/settings/userinterface/MessagesSection.qml`; upstream's `src/ui/notification.{h,cpp}`, `src/qml/components/Notification.qml` and `src/qml/components/entities/Base.qml` modified for the first time; the `main.cpp` and `config.{h,cpp}` rows below refreshed. Earlier: 2026-11-03, v1.6.2 — Matrix rain in every column and row; Rain layers hide the rain behind them, new `src/ui/matrixrain/layerocclusion.{h,cpp}`; full-screen wipe, screen-off timing with the new `src/hardware/screenOffSync.{h,cpp}`, a d-pad direction across a wake)

> **Note on currency:** the per-Mod sections below reflect state through v1.4.11, then refined by the v1.5.0 upstream merge (see "v1.5.0: upstream v0.73.4 merge — reshapes" below). Full per-file detail for v1.4.12 → v1.4.43 lives in CHANGELOG.md and the "Mod 4 (WiFi UX)" + "Mod 5 (Active Session Keeper)" + "Mod 6 (Phantom-Wake Suppressor)" sections in `CLAUDE.md` (a local, gitignored file). Quick summary at the bottom of this file ("v1.4.12+ deltas").

> **Note on size figures (v1.4.28):** The `~Lines` columns in the per-file tables below were mechanically synced against `wc -l` on 2026-05-01 per `audit-v1.4.26-thorough.md` Findings 7 + 11. Pre-v1.4.28 figures were stale — some by factors of 2-7x — because the manifest tracked file sizes by hand, not by re-counting. Going forward, run `wc -l <file>` whenever a file gets a substantive edit, and update the matching row here. The QML files (which still use `(~N)` parenthetical figures elsewhere) are not part of this sync.

---

## Shared Infrastructure (used by multiple mods)

### Custom Files
| File | Purpose |
|------|---------|
| `src/ui/glyphatlas.h` | Glyph atlas texture builder — shared GPU texture for all character grid renderers |
| `src/ui/glyphatlas.cpp` | Atlas build, UV lookup, brightness map, font loading; ink boxes and per-glyph width classes for the Rain layers occlusion (v1.6.2) |
| `src/ui/simcontext.h` | Simulation context struct (header-only) |

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/main.cpp` | Registers `MatrixRain` (`qmlRegisterType<MatrixRainItem>`) and the `Palettes` QML singleton. Builds `ScreensaverConfig` after `hwController` (so `Battery::instance()` exists) and before `uiController`. Wires keep awake (Mod 5) and the phantom-wake suppressor (Mod 6) to `Config` and to their input signals, with an initial state push; `ScreenOffSync` input and display-off timeout (v1.6.2); `DevDockToggle` in DEV (v1.6.0); the Messages switches pushed into `Notification::setErrorFeedback` and `Notification::setUnavailableBanners` (v1.6.3); Close on wake, the Undock delay and the charger pushed into `UndockCheck` (v1.6.5). The v1.4.0 `migrateLegacySettings()` helper was removed in v1.6.0: it never took effect. |
| `src/config/config.h` | Our Q_PROPERTYs, hand-written like upstream's (no macros), with their getters, setters and NOTIFY signals: dock chime (`dockChimeVariant` v1.4.41, `dockChimeAfterScreensaver` v1.4.43), `showVolumeOverlay` (v1.4.2), `showWifiEveryWhere` (v1.4.21), keep awake (`sessionKeeperEnabled`, `sessionKeeperIdleSec`, `sessionKeeperRequireAc`; v1.4.14), phantom wake (`phantomWakeSuppressEnabled`, `phantomWakeSuppressGraceMs` v1.4.20, `phantomWakeSuppressInputLookbackMs` v1.4.23), the media-button toggles (`showShuffleButton`, `showRepeatButton`, `showMediaBrowserButton`, `showMediaSourceButton`; v1.4.8) and Messages (`showErrorPopups`, `showErrorBanner`, `errorBannerSec`, `showUnavailableBanners`, `otherBannerSec`; v1.6.3). The screensaver settings live in `ScreensaverConfig`; a comment points there. |
| `src/config/config.cpp` | Their getters and setters. Each reads or writes the local QSettings file (`config.ini` in `$UC_CONFIG_HOME`) under `sound/`, `ui/` or `power/`, with a default, and nothing goes to the core. The Messages setters emit only on a change, and the two banner durations are clamped to 1–30 s. |
| `src/logging.h` | Added `lcScreensaver` logging category declaration. |
| `src/logging.cpp` | Added `lcScreensaver` logging category definition (uc.ui.screensaver). |
| `src/hardware/battery.h` | Added `Q_INVOKABLE setPowerSupply()` + `instance()` getter for DEV-mode F12 dock-toggle. |
| `src/ui/inputController.h` | The `touchDetected` signal (a press on the touch screen: idle-screensaver timer, phantom-wake suppressor and, since v1.6.2, the screen-off sync) and, since v1.6.5, `Q_INVOKABLE void dropPendingKeys(QObject* owner)` (see "v1.6.5: a button held when the screensaver closes"). The DEV F12 dock toggle that once lived here moved to `src/ui/devDockToggle.{h,cpp}` in v1.6.0. |
| `src/ui/inputController.cpp` | `emit touchDetected()`, and since v1.6.5 `dropPendingKeys()` with its block in `eventFilter()` for the auto-repeat presses of a dropped key. Against upstream v0.84.0 the two files differ by inserted lines only: 11 in the header, 39 in the source. |
| `src/ui/entity/mediaPlayer.cpp` | Bugfix: re-download image when URL is present but image data is empty (2-line change). |
| `src/qml/components/entities/media_player/ImageLoader.qml` | Same image-re-download bugfix on the QML side. |
| `remote-ui.pro` | Added custom HEADERS/SOURCES at end of lists (matrixrain, screensaverconfig, screensaverClosePolicy (header only, v1.6.4), screensaverTouchbar (header only, v1.6.4), screensaverInputPolicy (header only, v1.6.5), rainsimulation, gravitydirection, glitchengine, messageengine, glyphatlas, matrixrain/layerpipeline, matrixrain/layerocclusion, matrixrain/atlasbuilder, matrixrain/singlelayerrenderer, matrixrain/inputhandler, matrixrain/bindinghelper). Our `src/hardware/` files (activitySessionKeeper, phantomWakeSuppressor, screenOffSync, undockCheck (v1.6.5)) sit inside upstream's `src/hardware/` block, between upstream's own entries. |
| `resources/qrc/main.qrc` | Registered all custom QML files and settings sub-pages. |

---

## Mod 1: Screensaver System

### Custom C++ Files
| File | Purpose | Lines |
|------|---------|-------|
| `src/ui/matrixrain.h` | `MatrixRainItem` QQuickItem — GPU-accelerated matrix rain renderer; `speedIntervalMs()` and `m_rearmAtSpeed` (v1.6.4) | 616 |
| `src/ui/matrixrain.cpp` | QSG rendering orchestrator, vertex buffer, atlas upload, multi-layer dispatch. Single-layer rendering, input dispatch, and ScreensaverConfig wiring delegated to helper classes (v1.4.36). v1.6.4: `setSpeed()` restarts the tick timer only when it would fire later than the new interval, otherwise the next `tick()` re-arms, so a speed change never holds the next frame back | 769 |
| `src/ui/matrixrain/layerpipeline.h` | `LayerPipeline` — multi-layer rain pipeline (3 depth planes), shared render primitives (`MatrixRainVertex`, `emitQuad`, `packColor`, etc.) | 272 |
| `src/ui/matrixrain/layerpipeline.cpp` | LayerPipeline build/sync/render implementation, multi-layer atlas cache; marks the occluders in the count pass and skips hidden characters in the render pass (v1.6.2) | 811 |
| `src/ui/matrixrain/layerocclusion.h` | `LayerOcclusion` (v1.6.2) — Rain layers: nearer grids hide the farther grids' characters. Per-grid facts and occluder masks, `OCCLUDER_MIN_TRAIL_BRIGHTNESS`, `LAYER_FAR_BAND_SHIFT`. Pure C++, by-value member of LayerPipeline. | 141 |
| `src/ui/matrixrain/layerocclusion.cpp` | `configure`, `beginFrame`, `isHidden` / `isCellHidden` (ink-box test against the nearer cells in reach), `levelThreshold` | 136 |
| `src/ui/matrixrain/atlasbuilder.h` | `AtlasBuilder` — single-layer atlas builder + canonical SHA-1 cache-key hashing (deduped across single + multi-layer paths). Defines shared `AtlasInputs` struct. | 65 |
| `src/ui/matrixrain/atlasbuilder.cpp` | Class-static single-layer cache (`s_singleCacheKey`, `s_singleCacheAtlas`), `buildSingle`, `cacheKey` | 47 |
| `src/ui/matrixrain/singlelayerrenderer.h` | `SingleLayerRenderer` — single-layer render path (countVisibleQuads + 5 render helpers extracted from MatrixRainItem in v1.4.36 Phase A). Stateless — all state passed by parameter. By-value member of MatrixRainItem. | 87 |
| `src/ui/matrixrain/singlelayerrenderer.cpp` | Stateless render implementation: stream trails → residual cells → glitch trails → message flash → message overlay. Mirrors LayerPipeline pattern (pure C++, no Qt object system). | 379 |
| `src/ui/matrixrain/inputhandler.h` | `InputHandler` (QObject) — input dispatch + enter-button state machine (extracted in v1.4.36 Phase B). Owns 2 QTimers (300 ms double-tap, 500 ms hold). Friend of MatrixRainItem. Forwards `enterAction(QString)` signal to parent for QML contract preservation. | 74 |
| `src/ui/matrixrain/inputhandler.cpp` | EnterIdle/Pressed/Held state machine + interactiveInput dispatch + handleDirection/Enter/Slow/Restore/Tap implementations. | 254 |
| `src/ui/matrixrain/bindinghelper.h` | `BindingHelper` (all-static utility class) — 8 ScreensaverConfig binding helpers (extracted in v1.4.36 Phase C): bindAppearance, bindDirectionAndGravity, bindGlitch, bindChaos, bindTap, bindMessages, bindSubliminal, bindDepthAndLayers. Mirrors AtlasBuilder shape (no instances, no QObject). | 38 |
| `src/ui/matrixrain/bindinghelper.cpp` | 8 binding helper implementations. Wrapped in `#ifndef MATRIX_RAIN_TESTING` so test builds compile to empty TU. Caller (`MatrixRainItem::bindToScreensaverConfig`) owns QSignalBlocker batching scope. | 203 |
| `src/ui/rainsimulation.h` | `RainSimulation` — stream-based rain simulation engine | 444 |
| `src/ui/rainsimulation.cpp` | Stream lifecycle, head advance, float movement, density management, lanes (v1.6.2) | 735 |
| `src/ui/glitchengine.h` | `GlitchEngine` — char swap, brightness flash, column flash, stutter, reverse glow; `spawnWipe()` for both screen wipes, each streak at its own pace (v1.6.2) | 228 |
| `src/ui/glitchengine.cpp` | Per-tick glitch application, rate control; edge-to-edge wipes, message cells kept by trails (v1.6.2) | 462 |
| `src/ui/messageengine.h` | `MessageEngine` — on-screen text rendering in character grid | 168 |
| `src/ui/messageengine.cpp` | Text layout, character placement | 358 |
| `src/ui/gravitydirection.h` | `GravityDirection` — direction system, auto-rotate (most logic now inline in header — `.cpp` is a near-empty shell after the inline-implementation refactor) | 50 |
| `src/ui/gravitydirection.cpp` | Angle sweep, per-stream lerp, travel/spread axis math (most code moved into the header during a prior refactor; this `.cpp` is now a thin shell) | 28 |
| `src/ui/screensaverconfig.h` | `ScreensaverConfig` singleton — owns QSettings, SCRN_* macros, **141 properties** (59 `SCRN_BOOL` + 49 `SCRN_INT` + 18 `SCRN_STRING` = 126 macro-made Q_PROPERTYs, plus 15 written out: the five hand-written dual-emit properties `matrixColor` (a string) / `matrixSpeed` / `matrixDensity` / `matrixFade` / `matrixTrail`, `undockCloseMs` (v1.6.5: the Undock delay, 500-2000 ms in steps of 250 through `ui::undockCloseMs()`), `closeOnWake` (v1.6.4: one int over the keys `charging/motionToClose` + `charging/closeOnWakeUndockedOnly`, replacing `SCRN_BOOL(motionToClose)`), `starfieldTouchbar` (v1.6.4: Starfield's Touchbar, a string that only reads as "speed", "density" or "off"), `matrixLoaded` (v1.6.5: read-only, true for every theme name that loads Matrix, NOTIFY `themeChanged`) and 6 transformed read-only properties); `Q_INVOKABLE screensaverWoke(onCharger, loaded)`, `noteScreensaverTouch()`, `cancelWakeClose()` and the signal `wakeCloseRequested` (v1.6.6; `closesOnWake()` up to v1.6.5) / `closesOnChargerLoss(loaded)` (v1.6.4) and `reopensOnWake(fromIdle, charging, onCharger, undockPending)` (v1.6.5) for `main.qml`, and `touchbarSteps(remainder, travel)` (v1.6.4), `loneTapAction()`, `keyAction(key)`, `keyDirection(key)` and `directionToRestore()` (v1.6.5) for `ChargingScreen.qml`. Properties counted 2026-11-15 | 407 |
| `src/ui/screensaverconfig.cpp` | QSettings init; transformed getters and dual-emit setters; `showBattery` from Battery (connected directly since v1.4.36, with a `Q_ASSERT` on the construction order); `closeOnWake` over its three keys (two up to v1.6.6), and `closesOnChargerLoss` with its info line on `uc.ui.screensaver` (v1.6.4); `screensaverWoke()`, `noteScreensaverTouch()`, `cancelWakeClose()` and the signal `wakeCloseRequested` (v1.6.6: a wake's close comes 150 ms after the wake, and not for a wake by a touch on the screensaver; up to v1.6.5 the Q_INVOKABLE `closesOnWake()`); `touchbarSteps` and `starfieldTouchbar` through `screensaverTouchbar.h` (v1.6.4); `matrixLoaded`, `loneTapAction`, `keyAction`, `keyDirection` and `directionToRestore` through `screensaverInputPolicy.h` (v1.6.5); `undockCloseMs` with its info lines at start-up and on a change, and `reopensOnWake` with its two info lines (v1.6.5); `closeOnWakeName()` now from `screensaverClosePolicy.h`; `resetDefaults` | 427 |
| `src/ui/screensaverconfig_macros.h` | SCRN_BOOL/INT/STRING read-write property macros | 58 |
| `src/ui/screensaverClosePolicy.h` | "Close on wake" (v1.6.4): `uc::ui::CloseOnWake` (Never / Undocked / Always, and Lifted since v1.7.0), `closesOnWake` (since v1.6.6 with a fourth argument, `byScreensaverTouch`; `wakeByScreensaverTouch()`, `kWakeTouchBeforeMs` 300, `kWakeCloseWaitMs` 150) / `closesOnChargerLoss`, `closeOnWakeName()`, and its storage in `charging/motionToClose` + `charging/closeOnWakeUndockedOnly` + `charging/closeOnWakeLiftedOnly` (v1.7.0). The quick undock check's rule (v1.6.5): `kUndockPollMs`, `undockCloseMs()`, `undockReadingsNeeded()` (the delay ÷ 250 ms + 1), `ChargerReading` / `chargerReadingFrom()`, `UndockRun`, `shouldWatchCharger()`; and `reopensOnWake()` (v1.6.5): upstream's wake re-open, except while the quick undock check waits for the core's charger report. Header only; tested in `test/screensaver/` | 213 |
| `src/ui/screensaverTouchbar.h` | The screensaver's touch-slider steps (v1.6.4): `uc::ui::touchbarSteps(remainder, travel)`, `touchbarStepsMap()` (the map QML reads), `kTouchbarRawPerStep = 3`; `starfieldTouchbarChoice()`, Starfield's Touchbar values. Header only; tested in `test/screensaver/` | 60 |
| `src/ui/screensaverInputPolicy.h` | What a tap does on the screensaver (v1.6.5): `uc::ui::loadsMatrix(theme)` (true for every name ChargingScreen's Loader loads Matrix for), `loneTapAction(theme, tvStaticFlashOnTap)` ("effects" / "flash" / "nothing"), `keyDirection(key)`, `keyAction(theme, key, dpadInteractive)` ("steer" / "ok" / "close") and `directionToRestore(...)` (Matrix only). Header only; tested in `test/screensaver/` | 89 |

### Custom QML Files
| File | Purpose |
|------|---------|
| `src/qml/components/themes/BaseTheme.qml` | Base theme class — common properties + protocol for all screensaver themes; documents the optional `tapFlash()` (v1.6.5) |
| `src/qml/components/themes/MatrixTheme.qml` | Matrix rain screensaver theme |
| `src/qml/components/themes/StarfieldTheme.qml` | Starfield screensaver theme; `fitStars()` adds or drops stars when the density changes and keeps the rest (v1.6.4) |
| `src/qml/components/themes/MinimalTheme.qml` | Minimal digital clock theme with GradientText |
| `src/qml/components/themes/AnalogTheme.qml` | UC stock analog clock extracted as theme option |
| `src/qml/components/themes/TvStaticTheme.qml` | TV static CRT-shader theme with channel-flash + chroma noise; `tapFlash()`, a lone tap's flash (v1.6.5) |
| `src/qml/components/themes/Palettes.qml` | QML singleton — single source of truth for shared gradient stops (rainbow / rainbow+ / neon) and battery-level color tiers. Registered via `qmlRegisterSingletonType` in `main.cpp` as `Palettes 1.0`. |
| `src/qml/components/overlays/GradientText.qml` | Reusable solid/rainbow gradient text component |
| `src/qml/components/overlays/ClockOverlay.qml` | Clock overlay with GradientText, date, 24h, color |
| `src/qml/components/overlays/BatteryOverlay.qml` | Battery overlay for screensaver |
| `src/qml/components/overlays/ScreenOffOverlay.qml` | Shared screen-off animation overlay (fade, flash, vignette, wipe, sleepwave, genie, pixelate, dissolve; theme-native draws nothing here), a pure function of `progress` stretched to the Animation length |
| `src/qml/settings/settings/chargingscreen/ThemeSelector.qml` | Theme picker sub-page |
| `src/qml/settings/settings/chargingscreen/CommonToggles.qml` | Clock overlay settings (shown for Matrix, Starfield and TV Static) and battery overlay settings (every theme) |
| `src/qml/settings/settings/chargingscreen/MatrixAppearance.qml` | Matrix color, speed, density, charset settings |
| `src/qml/settings/settings/chargingscreen/MatrixEffects.qml` | Container for matrix effect sub-sections (delegates to ChaosSection, DirectionGlitchSection, TapSection, MessageSection) |
| `src/qml/settings/settings/chargingscreen/ChaosSection.qml` | Chaos burst effects (surge, scramble, freeze, square burst, ripple, wipe + Wipe speed, scatter) |
| `src/qml/settings/settings/chargingscreen/DirectionGlitchSection.qml` | Direction flip + glitch (rate, flash, stutter, reverse) settings |
| `src/qml/settings/settings/chargingscreen/TapSection.qml` | Tap/touch effect settings (burst, flash, scramble, spawn, message, square burst, ripple, wipe + Wipe speed) |
| `src/qml/settings/settings/chargingscreen/MessageSection.qml` | Message/subliminal text settings |
| `src/qml/settings/settings/chargingscreen/StarfieldSettings.qml` | Starfield theme sliders + color pickers (extracted from inline 2026-04-14); the "Touchbar" row right below Star density (v1.6.4): Speed / Density / Off chips under a help line for the chosen one, over `ScreensaverConfig.starfieldTouchbar` |
| `src/qml/settings/settings/chargingscreen/MinimalSettings.qml` | Minimal theme clock/date sizes + font + color pickers (extracted from inline 2026-04-14) |
| `src/qml/settings/settings/chargingscreen/TvStaticSettings.qml` | TV static theme intensity/scanline/chroma/tracking + channel-flash sliders; "Flash on tap" greyed out with a help line while Double-tap to close is off (v1.6.5) |
| `src/qml/settings/settings/chargingscreen/AnalogSettings.qml` | Analog theme shutdown-hands picker |
| `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` | The behaviour rows at the bottom of Settings → Screensaver: Double-tap to close, Close on wake (a chip picker, Never / Lifted / Undocked / Always, with a help line per choice; v1.6.4, Lifted v1.7.0), Undock delay (a slider, 500-2000 ms, shown for every choice but Never; v1.6.5), Buttons pass through with Power, Back and Home (v1.7.0), DPAD interactive and Touch directions with their sub-switches (Matrix; both may be on, and the Touch section's "Remember direction" then hides, v1.6.5), Idle screensaver + Idle timeout, Run after dismissal while docked, Atlas profiling overlay (Matrix) |

### Custom Assets
| File | Purpose |
|------|---------|
| `resources/qrc/fork-assets.qrc` | **v1.7.0.** The sounds, the font and its licence text as resources of the app (`:/sounds/`, `:/fonts/`). Up to v1.6.6 they were files in `deploy/config/`, which no longer exists. |
| `resources/screensaver/NotoSansMonoCJKjp.otf` | 23KB katakana font subset for Matrix rain (`resources/fonts/` is in upstream's `.gitignore`) |
| `resources/sounds/click.wav` `click_lo.wav` `confirm.wav` `error.wav` `zap_future.wav` | **v1.4.41.** CC0 substitute UI sound effects, 16-bit PCM stereo at 44.1 kHz, ~140 KB total. Ours because firmware 2.9.2 dropped `UC_SOUND_EFFECTS_PATH`; `uiController.cpp` falls back to `:/sounds` when the env is empty (v1.7.0; before: `$UC_CONFIG_HOME`). Stereo required — UCR3's ALSA backend rejects mono with `snd_pcm_hw_params_set_channels: err = -22`. Generated by `tools/gen_sounds.py` (regen any time; replaceable with stock UC originals if obtained, same filenames). |
| `resources/sounds/zap_arpeggio.wav` `zap_bell.wav` `zap_dyad.wav` `zap_synthwave.wav` `zap_strike.wav` | **v1.4.42.** Five additional CC0 synth dock-chime variants (`Ascend`, `Bell`, `Chord`, `Pulse`, `Zap`). Same 44.1 kHz stereo format as v1.4.41 chimes. Selected via `Settings → Sound & Haptic → Dock chime` picker (variants 2-6; variant 1 is `zap_future.wav`). Generated by `tools/gen_sounds.py` `chime_arpeggio()` / `chime_bell()` / `chime_dyad()` / `chime_synthwave()` / `chime_strike()` functions. ~315 KB total. |
| `resources/sounds/power_down.wav` `power_hold_and_off.wav` `power_up1_clean.wav` `power_up2_clean.wav` `tos_bridge_loss_power.wav` `tos_bridge_loss_power_shorter.wav` | **v1.4.42 (TOS short refreshed v1.4.43).** Six user-curated dock-chime sources processed through `tools/gen_sounds.py::process_user_wav()` for loudness normalization. 16-bit stereo at 48 kHz (Qt 5.15 QSoundEffect handles mixed rates fine on UCR3 — empirically verified post-deploy). Selected as variants 7-12 in the picker. Pipeline: `pre_gain=1.5 → tanh(drive=3.5) → peak-normalize-to-1.0` (more aggressive than synth-chime pipeline at 1.2/2.2 — user-curated audio tolerates harder saturation without harmonic-distortion artifacts). ~2.2 MB total. |
| `chimes/*.wav` (6 source files) | **v1.4.42.** Pristine source wavs from which `resources/sounds/power_*.wav` and `resources/sounds/tos_*.wav` are processed. Tracked in git as the canonical chime sources — re-run `python tools/gen_sounds.py` to regenerate processed copies if these are updated. |
| `tools/gen_sounds.py` | **v1.4.41 (extended v1.4.42 + v1.4.43).** Numpy-based wav generator + processor. Synth chimes 1-6 generated from scratch. User wavs (variants 7-12) read from `chimes/` and processed via `process_user_wav()` (stereo de-interleave → mono mix → pre-gain → tanh saturation → peak-normalize → re-interleave to stereo at source rate). Output goes directly to `resources/sounds/`. ~250 LOC. v1.4.43: refreshed TOS-short source (1.86 → 1.24 s). |

### Modified Upstream QML
| File | Modification |
|------|-------------|
| `src/qml/components/ChargingScreen.qml` | Replaced stock analog clock with theme Loader system. Added ButtonNavigation for interactive screensaver controls. Added displayOff propagation. The touch slider's control on the screensaver: the Matrix speed, and on Starfield the Animation speed, the Star density or nothing, as `ScreensaverConfig.starfieldTouchbar` picks (v1.6.4; up to v1.6.3 always the Star density). Since v1.6.5: the keys close on release (`keyAction()`), the lone tap (`loneTapAction()`), `matrixLoaded` for the Matrix checks, and `onClosed` calls `dropPendingKeys()` (see the v1.6.5 sections). v1.6.6: the touch area's `onPressed` calls `ScreensaverConfig.noteScreensaverTouch()`. |
| `src/qml/settings/settings/ChargingScreen.qml` | Replaced stock charging settings with full screensaver configuration (theme selector + sub-pages). 2026-04-14: theme sub-pages wrapped in deferred Loaders via `sourceComponent:` + inline `Component { }` to fix settings-open freeze. |
| `src/qml/settings/Settings.qml` | Added "Screensaver" menu entry. |
| `src/qml/components/Switch.qml` | Added `Keys.onReturnPressed`/`onEnterPressed` for DPAD center toggle. |
| `src/qml/components/Slider.qml` | **v1.4.33:** tick `Repeater.model` gated by `showTicks` (`showTicks ? to-from+1 : 0`) — the wrapping Row's `visible: showTicks` only gated rendering, not instantiation, causing the upstream Slider to create thousands of invisible tick Rectangles when `to-from` was large. Power.qml's 100–5000 grace slider alone produced ~4,900 invisible Rectangles + O(N²) Row positioner reflows, blocking Settings → Power open for ~70 s on UC3 ARM. One-line change. |
| `src/qml/components/TouchSlider.qml` | **Back to upstream's version since v1.6.0** (taken verbatim, see "v1.6.0 … Upstream files back to upstream's version"; the 4 variants below keep the guard). Before: added `applicationWindow.screensaverActive` guard to suppress during screensaver (base shared component; the 4 specific variants below have the same guard). **v1.4.5:** null-guard added at top of `startSetup()` — if `entityObj` is null, log warn + set `active=false` + clear `sliderLoader.source` + return (prevents TypeError at line 44). Loader `y:` binding at line 161 now uses ternary `sliderLoader.item ? ui.height - sliderLoader.item.height : 0` to guard against null `item` during source="" transitions. Same null-guard recipe as v1.4.3 MediaBrowser. |
| `src/qml/components/TouchSliderVolume.qml` | Added `applicationWindow.screensaverActive` guard to suppress during screensaver. **v1.4.7:** guard extended to `onTouchXChanged` and `onTouchReleased` (was press-only — XChanged was accumulating stale `targetVolume`, Released was committing it via `entityObj.setVolume()`, so Kodi volume got overwritten every time the user adjusted screensaver speed). **v1.6.0:** the merge of upstream v0.84.0, which reworked these files, kept the press and release guards but dropped the `onTouchXChanged` one (upstream gates moves on `touchSliderActive`). **v1.6.4:** a `Connections { target: applicationWindow }` ends a slide under way when the screensaver opens (`onScreensaverActiveChanged`), and after the release's screensaver guard a no-slide guard sends nothing and only starts `releaseTimer`; `tools/check_touchslider_guards.py` checks the guards. |
| `src/qml/components/TouchSliderSeek.qml` | Same screensaverActive guard. **v1.4.7:** extended to XChanged + Released, same reason. **v1.6.0** and **v1.6.4:** as `TouchSliderVolume.qml`. |
| `src/qml/components/TouchSliderBrightness.qml` | Same screensaverActive guard. **v1.4.7:** extended to XChanged + Released, same reason. **v1.6.0** and **v1.6.4:** as `TouchSliderVolume.qml`. The v1.6.4 change also turns upstream's `Math.rodun` in `onBrightnessChanged` into `Math.round`. |
| `src/qml/components/TouchSliderPosition.qml` | Same screensaverActive guard. **v1.4.7:** extended to XChanged + Released, same reason. **v1.6.0** and **v1.6.4:** as `TouchSliderVolume.qml`. |
| `src/qml/components/LoadingFirst.qml` | Skip splash animation in DEV mode (UC_MODEL=DEV). ~8 lines. |
| `src/qml/MainContainer.qml` | **Back to upstream's version since v1.6.0** (the timer took the buttons from a screensaver that had opened first). Before: retry timer for ButtonNavigation on startup (~3 lines) — workaround for first-boot focus race. |
| `src/qml/main.qml` | The screensaver control around `chargingScreenLoader`: `screensaverActive`, the idle screensaver (`idleScreensaverTimer` and its touch / key / touch-slider resets, DEV bypass), docked rearm (`dockedRearmTimer`), dock chime (`_nextOpenViaDock`, `dockChimeGraceTimer`, `_chimeGraceForVariant`), boot grace, Close on wake (`ScreensaverConfig.closesOnChargerLoss`, `_closeScreensaverNow()`; v1.6.4; since v1.6.6 the wake handler calls `ScreensaverConfig.screensaverWoke()`, a `Connections` on ScreensaverConfig closes in `onWakeCloseRequested`, and the Loader's `onActiveChanged` calls `cancelWakeClose()`), the quick undock check (`UndockCheck.screensaverOpen` bound to the Popup's `opened`, `onCloseRequested`; while `undockPending` the docked rearm and the dock chime's grace timer wait and the wake re-open asks `ScreensaverConfig.reopensOnWake()`; v1.6.5), `displayOff` on Low_power / Suspend, the `hostContainer` binding; ScreensaverConfig import. |
| `src/qml/settings/settings/Power.qml` | Added "Screen off animations" settings section — master toggle, undocked-fire toggle, style picker, Animation length slider (the measured-dim-phase display went with the measurement, 2026-11-03). |

---

## v1.4.1 upstream bug-fix: volume OSD feature-check guards

Root-cause fix for a bug where the volume OSD (`VolumeOverlay.qml`) would fire even when the media-player entity had removed `MediaPlayerFeatures.Volume_up_down` from its advertised capability set. `Activity.qml` correctly gated its VOLUME_UP/DOWN handlers; the 7 other call sites did not. Fix wraps each handler with the same `hasFeature()` pattern — no new imports, no behaviour change for entities that legitimately advertise volume control.

### Modified Upstream Files (bug-fix only)
| File | Modification |
|------|-------------|
| `src/qml/components/Page.qml` | Wrapped home-screen fallback VOLUME_UP + VOLUME_DOWN `volume.start(mediaComponentEntity, ...)` call sites with `if (mediaComponentEntity.hasFeature(MediaPlayerFeatures.Volume_up_down)) { ... }`. |
| `src/qml/components/entities/media_player/MediaBrowser.qml` | Same guard wrapping VOLUME_UP + VOLUME_DOWN handlers in the media browser's own `defaultConfig`. |
| `src/qml/components/entities/media_player/deviceclass/Receiver.qml` | Same guard on VOLUME_UP + VOLUME_DOWN overrides. |
| `src/qml/components/entities/media_player/deviceclass/Speaker.qml` | Same. |
| `src/qml/components/entities/media_player/deviceclass/Tv.qml` | Same. |
| `src/qml/components/entities/media_player/deviceclass/Streaming_box.qml` | Same. |
| `src/qml/components/entities/media_player/deviceclass/Set_top_box.qml` | Same. |

---

## v1.4.2: Volume OSD suppression toggle

User-facing complement to v1.4.1's feature-check fix. Adds a `Config.showVolumeOverlay` QSettings-backed toggle (`ui/showVolumeOverlay`, default `true`) so users can globally suppress the volume OSD popup regardless of entity feature advertising. Implementation is a single early-return guard in `VolumeOverlay.qml::start()` — one suppression point for all 16 volume-key call sites. Settings exposed in `Settings → UI → "Show volume overlay"`.

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/qml/components/VolumeOverlay.qml` | Added `import Config 1.0`. Added one-line early-return guard at the top of `start(entity, up = true)`: `if (!Config.showVolumeOverlay) return;`. Short-circuits before any side-effect (no property writes, no `hideTimer.restart()`, no `volume.open()`). Rest of the 199-line Popup unchanged. |
| `src/qml/settings/settings/Ui.qml` | Re-added to modified-upstream after v1.4.0's rebase had it byte-identical to upstream. Appended new "Show volume overlay" toggle block below "Coverflow in media browser"; added `KeyNavigation.down: volumeOverlaySwitch` to the previously-dangling `mediaCoverflowSwitch`; bumped `Flickable.contentY` clamp 1100 → 1260 for the extra ~160 px (restores v1.3.0 value). |

---

## v1.4.3: MediaBrowser robustness hotfix

Fixes a latent upstream bug where a null `entityObj` binding race at open-time caused the MediaBrowser Popup to enter an unescapable loading loop (3-minute global input block via `LoadingScreen`'s `inputController.blockInput(true)` + `timeOutTimer{180 s}`, with continuous 60 fps animation = thermal risk). Root cause captured from live logdy trace 2026-04-24T08:15:50Z; symptom previously known in memory as `project_media_browser_close_loop.md` ("X button dead, remote restart only escape"). v1.4.3 fixes all three failure modes at the right layer.

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/qml/components/entities/media_player/MediaBrowser.qml` | Three targeted changes: **(1) null-guard in `onOpened`** — if `entityObj` is null, log a warning and `Qt.callLater(close)` before touching `browseNav` / `pageLoading` state (prevents the TypeError that triggered the original stuck-state). **(2) Replace `loading.start()` / `loading.stop()` calls with a local `BusyIndicator`** — standard `QtQuick.Controls 2.15`, id `inlineLoading`, centered in `contentItem`, `running: <flag>`. Popup no longer invokes `inputController.blockInput(true)` — X close button / hardware HOME / hardware BACK stay responsive at all times during browse loading. **(3) 15-second `loadingWatchdog` Timer** (`running: isLoading`, declarative property binding) — auto-closes with the standard "Could not load media" warning notification if browse stays pending past the watchdog window. Zero changes to `LoadingScreen.qml` (still used correctly by ~30 unrelated callers across the codebase: Settings / Wifi / docks / integrations / profiles / groups / onboarding). |

---

## v1.4.4: MediaBrowser button expansion + volume split-guard + per-entity OSD flag

Three coupled behavior changes: full hardware-button coverage in MediaBrowser, split-guard refactor of the v1.4.1 volume call sites, and a new per-entity `hideVolumeOverlay` flag that integrations can set via ucapi `options` to suppress the volume OSD on a device-by-device basis. This is the remote-ui half of a two-repo contract — the companion Kodi integration-patch release (`v1.18.13-madalone.2`) reworks `suppress_volume_overlay` to set the new flag instead of stripping `VOLUME_UP_DOWN` features (the original architectural mistake that broke Kodi's actual volume control).

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/ui/entity/mediaPlayer.h` | **Newly modified by this fork as of v1.4.4.** Adds `Q_PROPERTY(bool hideVolumeOverlay ...)` (in the `// options` block alongside existing `volumeSteps`), the companion getter `getHideVolumeOverlay()`, a `hideVolumeOverlayChanged()` signal, an `m_hideVolumeOverlay = false` member, and declares `bool updateOptions(QVariant data) override;` to enable runtime option hot-updates (Base class stub was a no-op — this override was missing entity-wide, bonus fix). |
| `src/ui/entity/mediaPlayer.cpp` | **Newly modified by this fork as of v1.4.4** (in addition to the existing 2-line image-redownload bugfix already listed in Shared Infrastructure). Adds constructor options ingest (`m_hideVolumeOverlay = options.value("hide_volume_overlay", false).toBool();` alongside the existing `volume_steps` / `simple_commands` reads) and the `MediaPlayer::updateOptions(QVariant)` implementation that emits `hideVolumeOverlayChanged()` on flip. |
| `src/qml/components/VolumeOverlay.qml` | Second guard added inside `start(entity, up)`: `if (entity && entity.hideVolumeOverlay) return;` — placed after v1.4.2's `if (!Config.showVolumeOverlay) return;` global master. Precedence: OSD is hidden if EITHER says hide. Null-guard on `entity` is defensive (start() is a public function). |
| `src/qml/components/entities/media_player/MediaBrowser.qml` | Four additions. (1) Six new action-map entries in `buttonNavigation.defaultConfig`: `MUTE` (unguarded), `STOP` (gated on `MediaPlayerFeatures.Stop`), `NEXT` (prefers `Fast_forward` → falls back to `Next`), `PREV` (prefers `Rewind` → falls back to `Previous`), `CHANNEL_UP` / `CHANNEL_DOWN` (with `pressed` + `pressed_repeat`, delegating to the new helpers below). (2) Three helper functions near `loadMore` — `pageScrollIncrement(lv)` computes items-per-page from `contentHeight` / item count, `pageScrollUp()` / `pageScrollDown()` call `positionViewAtIndex(newIndex, ListView.Beginning)` for snap-to-item page jumps. (3) Split-guard of existing `VOLUME_UP` / `VOLUME_DOWN` action-map entries: command (`volumeUp/Down()`) extracted outside the `hasFeature` block; only `volume.start()` stays gated. (4) No null-guard edits — v1.4.3's `onOpened` null-guard ensures `takeControl()` never runs when `entityObj` is null, so all new handlers inherit that protection transitively. |
| `src/qml/components/Page.qml` | Split-guard refactor at the two volume call sites (`VOLUME_UP` / `VOLUME_DOWN` in the Media_player branch ~lines 337-342 and 357-362): `mediaComponentEntity.volumeUp/Down()` extracted outside the `hasFeature` block; `volume.start(mediaComponentEntity)` stays gated. Activity-branch path (via `triggerCommand`) unchanged — it was already unconditional. |
| `src/qml/components/entities/media_player/deviceclass/Tv.qml` | Split-guard refactor of the `VOLUME_UP` / `VOLUME_DOWN` entries in `overrideConfig` (~lines 203-218). Same pattern as Page.qml. |
| `src/qml/components/entities/media_player/deviceclass/Set_top_box.qml` | Same split-guard refactor (~lines 203-218). |
| `src/qml/components/entities/media_player/deviceclass/Streaming_box.qml` | Same split-guard refactor (~lines 203-218). |
| `src/qml/components/entities/media_player/deviceclass/Receiver.qml` | Same split-guard refactor (~lines 203-218). |
| `src/qml/components/entities/media_player/deviceclass/Speaker.qml` | Same split-guard refactor (~lines 203-218). |

**Intentionally NOT modified:** `src/qml/components/entities/activity/deviceclass/Activity.qml` — already architecturally correct (`activityBase.triggerCommand()` fires unconditionally outside the `hasFeature` block wrapping only `volume.start()`). Verified by direct read during v1.4.4 implementation; research agent's earlier "structurally identical to v1.4.1 additions" classification was incorrect for this specific file.

**Intentionally preserved:** `Config.showVolumeOverlay` (v1.4.2 — `src/config/config.{h,cpp}`, `Settings → UI` toggle in `Ui.qml`). Per-entity `hideVolumeOverlay` is an ADDITIVE layer, not a replacement. Owner confirmed: global master stays as a catch-all coarse control; per-entity flag is for surgical control when only specific devices should skip the OSD (e.g., Kodi has its own on-screen OSD while Sonos/LG want UC's).

---

## v1.7.1: Touchbar speed without DPAD interactive, the voice profile inside an activity

What a user sees and the rules: CHANGELOG v1.7.1. One more upstream file is modified, `VoiceOverlay.qml`, which makes
80 (it had a change of ours from v1.4.6 to v1.5.5).

| File | What |
|------|------|
| `src/qml/components/ChargingScreen.qml` (upstream file, already modified) | `touchbarSpeedActive` no longer asks `dpadEnabled`. |
| `src/qml/settings/settings/chargingscreen/MatrixAppearance.qml`, `GeneralBehavior.qml` | The "Touchbar speed" row, moved from the second to the first. |
| `src/ui/screensaverSettingsMigration.h` | Revision 2: Touchbar speed stored as off where DPAD interactive is off. |
| `test/qml/tst_matrix_touchbar_row.qml` (new) | The row's place, texts, switch and keypad path. |
| `src/qml/components/VoiceOverlay.qml` (upstream file) | `start()` takes the profile from the voice settings together with the assistant. |
| `test/ui/test_voice_profile.cpp` (new), `test/ui/CMakeLists.txt` | `testVoiceProfile`: the assistant and the profile of the `voice_start` command, with the real voice screen, `Activity` and `VoiceAssistant`. |

## v1.7.0: Buttons pass through, Close on wake "Lifted"

What a user sees, the rule and the tests: CHANGELOG v1.7.0. No upstream file is modified for the first
time.

| File | What |
|------|------|
| `src/ui/inputController.{h,cpp}` (upstream files, already modified) | `setPassThroughKeys()`, `passKeyThrough()`, `isPassTarget()`, the signal `keyPassedThrough`; one call in the KeyPress branch of `eventFilter()`. |
| `src/ui/screensaverInputPolicy.h` | `KeyPassThrough` and `keyAction()` with it: "pass". |
| `src/ui/screensaverClosePolicy.h` | `CloseOnWake::Lifted`, the third stored key, `wakeAfterPassedKey()`. |
| `src/ui/screensaverconfig.{h,cpp}` | `buttonsPassThrough`, `passThroughPower` / `Back` / `Home`, `notePassedKey()`; `closeOnWake` 0 to 3. |
| `src/hardware/undockCheck.{h,cpp}` | Lifted is watched like Undocked. |
| `src/qml/main.qml`, `src/qml/components/ChargingScreen.qml` (upstream files, already modified) | `passThroughScreens()` and the binding to the screensaver's `passTargets`; the registration and the close. |
| `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` | The four chips in two rows, the four switches. |
| `test/qml/tst_pass_through_rows.qml` (new) | The rows, their visibility and the d-pad's way through them. |
| `test/ui/test_screen_stack.cpp` (upstream file, already modified) | The targets with the real `main.qml`: an entity's screen gets the key, a menu doesn't. |
| `tools/check_dropped_keys_guard.py` | Five files, among them upstream's `src/ui/entity/entityScreens.cpp` (its URL line); 59 doctored copies. |

## v1.7.0: the 0.89 catch-up and two fixes

What a user sees, the causes and the merge's notes: CHANGELOG v1.7.0. The playbook's record:
[UPSTREAM_MERGE.md](UPSTREAM_MERGE.md), "Rehearsal history", 2026-12-20.

| File | What |
|------|------|
| `src/qml/components/ToggleWidget.qml`, `ColorWheelWidget.qml` (upstream v0.89.0, modified for the first time) | The "%1 is unavailable" toast through `showUnavailableBanner()`. `ColorWheelWidget.qml` also ends a drag when the screensaver opens, and so does `SliderWidget.qml`. |
| `src/qml/components/entities/activity/MediaComponent.qml`, `src/qml/settings/settings/Ui.qml` (upstream files, already modified) | Our four media-button switches inside upstream's `has…` properties; our rows after upstream's three new ones. |
| `src/ui/soundEffects.cpp`, `src/ui/uiController.cpp` (upstream files, already modified), `src/ui/glyphatlas.cpp` | The sounds and the font from inside the app; `soundUrl()` makes a `qrc:` address of a resource path. |
| `src/qml/settings/settings/chargingscreen/MessageSection.qml` | The messages are typed in place, above the keyboard; BACK and HOME close the keyboard first. |
| `tools/check_unavailable_banner.py` (new) | Every "unavailable" toast of a widget or tile goes through our function. CI job "Unavailable banner setting"; 25 self-test cases. |
| `.github/workflows/build.yml`, `test.yml` | The bundle is staged without `config/`; both downloads carry the font's licence text; the jobs for the sound test and `check_unavailable_banner.py`. |
| `tools/check_bundle.py` | No `config/` or `data/` folder, the assets and `:/sounds` in the binary. |
| `test/ui/test_fork_page_widgets.cpp` (new) | The banner, the drag and the media buttons on the real widgets, and the touch slider whose media player arrives late. |
| `test/webview/test_hidden_messages_keyboard.cpp` (new) | The real Screensaver page under upstream's copy of `main.qml`'s keyboard controller (`qml/KeyboardHost.qml`, its page replaced in the text), with the real Qt Virtual Keyboard. |
| `test/qml/tst_user_interface_page.qml` (new) | The order of the rows on Settings → User interface, and that the d-pad reaches each one. |
| `test/hardware/sounds_test/` (new) | Every sound and chime loads from inside the app. Its CI step needs `libpulse-mainloop-glib0`. |

## v1.7.0: the 0.88 catch-up

Upstream v0.88.0 merged into v1.6.6 (merge base `781882a`, v0.84.0). What a user sees, the limits and the merge's
developer notes: CHANGELOG v1.7.0. The playbook's record: [UPSTREAM_MERGE.md](UPSTREAM_MERGE.md), "Rehearsal
history", 2026-12-07. The screensaver's side: `SCREENSAVER-IMPLEMENTATION.md`, "2026-12-07 Session". This state ran on a remote with firmware 2.14.0 (test build, 2026-12-07/08) before it was committed.

The upstream files we modified then: `git diff --name-status refs/upstream-public/v0.88.0` on the merge's working tree
gave 77 modified and 3 removed (69 and 3 at v1.6.6). The eight new ones are files upstream added between v0.85.0 and
v0.88.0.

### Custom files

| File | What |
|------|------|
| `test/ui/forkMainQmlStubs.h` (new, 75 lines) | `forkMainQmlStubs::registerTypes()`: stand-ins for the QML modules our `main.qml` and `ChargingScreen.qml` import and upstream's tests don't know (`ScreensaverConfig`, `TouchSlider`, `ScreenOffSync`, `MatrixRain`, `Palettes`: the mocks of `test/qml/`; `UndockCheck`: a small stub of its own), for upstream's two test programs that load the real `main.qml`. One instance per QML engine; `screensaverConfig()` returns the current one. Keep it in step with `main.qml`'s imports. |
| `src/qml/main.qml` (upstream file, already modified) | In `openWebView()`: while `screensaverActive`, keep the request in `pendingWebViewId`, call `root._closeScreensaverNow()` and return. On the window: `onScreensaverActiveChanged` calls `EntityController.cancelTouchHolds()` when the screensaver opens and `Qt.callLater(applicationWindow.openPendingWebView)` when it closes. Plus upstream's two new log lines in our charger and wake handlers. |
| `src/ui/entity/entityController.{h,cpp}` (upstream files, already modified) | `m_cancellingTouchHolds`, set around upstream's loop in `cancelTouchHolds()`: `onEntityCommand` does not emit `entityCommandIssued` meanwhile. |
| `src/ui/entity/mediaPlayer.{h,cpp}` (upstream files, already modified) | `hide_volume_overlay` is read in upstream's new `applyOptions()` (off when the options lack it); our `updateOptions()` override is gone, upstream's replaces it. |
| `src/qml/components/ChargingScreen.qml` (upstream file, already modified) | Upstream's log line `Charging screen closed, back to …` at the end of our `onClosed`. |
| `tools/check_touchslider_guards.py` | Six overlays (`OVERLAYS` maps each file to its own "value differs" test and send command). |
| `tools/check_undock_wiring.py` | Two more kinds of message, `webview-screensaver` and `screensaver-changed`, for `main.qml`'s two new pieces (30 kinds, 70 self-test cases). |
| `test/qml/tst_touch_slider_screensaver.qml` | Two more data rows, `number` and `colorTemperature`, and the mock device's fields for them: 57 results (39 before; the QML suite went from 580 to 598). |
| `test/hardware/entityController_test/` and `test/hardware/mock_core_api.cpp` | `test_stopSendOfACancelledTouchHold_isNoUserActivity`; the project now also builds `src/ui/imageDecoder.cpp` and `src/webview/webviewsite.cpp` (its glob of `src/ui/entity/*.cpp` picks up upstream's new entity sources), and the core mock has `getWebviewCfg`, `setWebviewCfg`, `setUiInfo` and `respondResult`. |
| `test/ui/test_entity_controller.cpp` (upstream file, already modified) | `entityChange_mediaPlayerHideVolumeOverlay_isApplied`, next to upstream's new option cases. |
| `.github/workflows/{build,test,tidy}.yml` | Upstream's action pins; `test.yml`'s CMake job with the `qtgraphicaleffects` archive and `ctest`; `build.yml`'s push paths with `version.h.in`. |
| `resources/translations/en_US.ts` | Upstream's new strings; our `ThemeSelector` context restored after the conflict resolution dropped it. |
| `deploy/release.json` | The description names the UI version (0.89 now). |

### Upstream files modified for the first time

| File | Change |
|------|--------|
| `src/qml/components/TouchSliderNumber.qml`, `TouchSliderColorTemperature.qml` (upstream v0.85.0) | Our four screensaver pieces, as in the other four overlays: the press guard, the release guards (screensaver and no slide under way), the Messages banner for an unavailable entity before upstream's pop-up, and a `Connections` on `applicationWindow` whose `onScreensaverActiveChanged` ends a slide (the value reached sent once, the update timer stopped, the overlay closed). A copyright line of ours under UC's. |
| `src/qml/components/NumberWidget.qml`, `SliderWidget.qml` (upstream v0.85.0) | The "%1 is unavailable" toast through `ui.notification.showUnavailableBanner()` instead of `ui.createNotification()`, so "Show offline banners" covers it. Text, translation context and translator comment unchanged. |
| `test/ui/test_screen_stack.cpp` (upstream v0.86.0), `test/webview/test_webview_home.cpp` (upstream v0.86.0) | Each: the include of `test/ui/forkMainQmlStubs.h` and one `forkMainQmlStubs::registerTypes();` after upstream's registrations; three properties on its `ConfigStub` (`dockChimeAfterScreensaver`, `touchSliderEnabled`, `showWifiEveryWhere`); `cancelTouchHolds()` on its `EntityControllerStub`. In `test_screen_stack.cpp`, the case `theChargingScreenReturnsToAShownMainScreen` sets "Double-tap to close" off in the stand-in (it expects one tap to close). In `test_webview_home.cpp`, our case `anOpenRequestClosesTheScreensaverAndOpensTheWebView`. All marked `madalone (v1.7.0)`. |
| `test/ui/CMakeLists.txt`, `test/webview/CMakeLists.txt` | The stub header and the three mocks it uses listed in the two targets, so that AUTOMOC processes them. |

Known and left: upstream's `PowerStub` in those two tests has no `powerMode`, so our `main.qml` compares two
undefined values and the screensaver opens there with `displayOff` set; no assertion depends on it.

---

## v1.6.6: Auto-rotate, Stream spawn, the WiFi strength icon

What a user sees, the causes and the tests: CHANGELOG v1.6.6 and `SCREENSAVER-IMPLEMENTATION.md`,
"2026-11-28 Session".

### Custom files

| File | What |
|------|------|
| `src/ui/screensaverSettingsMigration.h` (new, header only) | `uc::ui::migrateScreensaverSettings()`: one-time corrections of stored screensaver settings, with the revision they bring the file to (`screensaverMeta/settingsRevision`, outside the `charging/` group). Revision 1: Rotation speed and Trail bend; revision 2 (v1.7.1): Touchbar speed. |
| `src/ui/screensaverInputPolicy.h` | `directionToRestore()` takes the Auto-rotate setting: no remembered direction at the opening while it is on. |
| `src/ui/screensaverconfig.{h,cpp}` | Runs the correction before it reads anything and logs each corrected value; hands `gravityMode()` to `directionToRestore()`; the defaults of `autoRotateSpeed` and `autoRotateBend` are 30 and 13 (were 50 and 50). |
| `src/ui/rainsimulation.{h,cpp}` | The tick interval in one place (`RAIN_TICK_*_MS`, `rainTickIntervalMs()`), `gravityLerpRateForBend()`; tap streams (`StreamState::tapStream`, `tapTicksLeft`, `TAP_STREAMS_MAX`, `rainStreamCount()`, `removeTapStreams()`); `leaveGravityModeFor()`; a Direction set in gravity mode is the one gravity mode comes back to (`setDirection()`, `setGravityMode()`); `StreamState`'s members have initialisers. |
| `src/ui/matrixrain.{h,cpp}` | `motionState()` (read-only report), `endSteer()`, `resumeAutoRotation()`, `applyAutoRotateSpeed()` / `applyAutoRotateBend()` called from the constructor too; the start-up retry is skipped while the display is off and the wake runs a waiting atlas build. |
| `src/ui/matrixrain/inputhandler.cpp` | A held direction records "Auto-rotate was on" from the gravity state and puts the layers into gravity mode whenever they are on; "restore" goes through `endSteer()`. |
| `src/ui/matrixrain/layerpipeline.{h,cpp}` | `syncLayerConfig()` hands the layers the primary rain's target vector or its Direction; `applyGravityOn()` / `applyGravityOff(direction)` replace `applyGravityMode(bool)`; `layerSim()`. |
| `src/ui/gravitydirection.h` | `autoRotateSpeed()` getter. |
| `src/qml/components/overlays/WifiStrengthIcon.qml` (new) | The WiFi fan drawn on a Canvas: 0 to 3 lit arcs by signal strength, the red slash when not connected; `color` (lit) and `trackColor` (unlit) are design-system tokens, both opaque. |
| `src/qml/components/overlays/WifiStatusChip.qml` | Shows a `WifiStrengthIcon` instead of the stacked glyphs. |
| `src/qml/settings/settings/WifiDiagnostics.qml` | The drop count's row reads "Drops since reset" once the counters were reset. |
| `src/qml/settings/settings/chargingscreen/MatrixAppearance.qml` | Trail bend moves in steps of 1. |
| `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` | Both "Remember direction" rows show a help line while Auto-rotate is on ("Not used while Auto-rotate is on: the screensaver then opens rotating."). |
| `test/screensaver_real/` (new) | Quick Test program with the real `ChargingScreen.qml`, `MatrixTheme.qml`, `MatrixRainItem` (with its settings binding), `ScreensaverConfig` and `InputController`: `tst_matrix_opening.qml`, `tst_matrix_steering.qml`, `tst_matrix_dark.qml`, `tst_wake_tap.qml` (the tap fix, next section), `ScreensaverHost.qml`, `tst_screensaver_real_main.cpp`, `screensaver_real_test.pro`. |
| `test/matrixrain_sources.pri` (new) | The rain's source and header list for the four qmake projects that build the real item (`test/matrixrain`, `test/integration`, `test/matrixrain_preview`, `test/screensaver_real`). |
| `test/qml/SharedContextMocks.h` (new) | The context-property mocks (fonts, colors, ui with the real InputController, keyboard, resource), moved unchanged out of `tst_qml_main.cpp` so that `test/screensaver_real` uses the same ones. |
| `test/screensaver/test_screensaver_settings_migration.cpp`, `test_wifi_diagnostics.cpp` (new) | The correction's cases over temporary settings files; "Reset counters" on the real `Wifi` class. `test_screensaver_config.cpp` and `test_screensaver_input_policy.cpp` follow the changes above. |
| `test/qml/tst_screensaver_opening.qml`, `tst_wifi_strength_icon.qml` (new) | What the theme is handed at the opening (the remembered direction, the display-off state); the icon's states read from its canvas. `tst_wifi_status_chip.qml` is rewritten for the icon, `tst_wifi_diagnostics.qml` has the row's label. |
| `test/matrixrain/test_matrixrain.cpp` | The item with Rain layers on, held directions, the two sliders, tap streams, the message timing, the start in the dark (search "v1.6.6"). |
| `tools/check_undock_wiring.py` | Also pins `main.qml`'s display-off lines in the screensaver Loader's Ready handler (two more kinds of message, six more self-test cases). |
| `tools/check_wifi_icon.py` (new) | Text check with `--self-test`, CI job "WiFi strength icon wiring": the three upstream files below still use `Overlays.WifiStrengthIcon` with their bindings, none of them names a partial-strength glyph, the component is in `main.qrc`, and no other QML file names such a glyph (`TitleStatus.qml`'s warning fan is allowed). |

### Modified upstream files

| File | What |
|------|------|
| `src/qml/main.qml` | The screensaver Loader's Ready handler sets `item.displayOff = true` before `item.open()` while the power mode is Low_power or Suspend. |
| `src/qml/components/StatusBar.qml` | Our WiFi block is one `Overlays.WifiStrengthIcon` (was a full fan with a strength glyph on top); the import of `qrc:/components/overlays`. |
| `src/qml/settings/settings/WifiNetworkList.qml` (first modification) | The two stacked icons of a network's row are one `Overlays.WifiStrengthIcon`; the import of `qrc:/components/overlays`. |
| `src/qml/settings/settings/WifiJoin.qml` (first modification) | The same on the sheet for joining a network without encryption (the only kind it opens for). |
| `src/system/wifi.{h,cpp}` | `resetDiagnosticCounters()` leaves the session's start and the last drop alone; new read-only property `disconnectCountReset`. |
| `resources/qrc/main.qrc`, `remote-ui.pro` | The new QML file; the new header. |
| `.github/workflows/test.yml` | New jobs "Screensaver, real objects (QML)" and "WiFi strength icon wiring". |
| `.gitignore` | The build outputs of `test/screensaver_real`. |

## v1.6.6: a tap that wakes the remote

What a user sees: CHANGELOG v1.6.6. The cause, the design and the tests: `SCREENSAVER-IMPLEMENTATION.md`,
"2026-12-06 Session". No upstream file is modified for the first time.

| File | What |
|------|------|
| `src/ui/screensaverClosePolicy.h` | `closesOnWake(choice, onCharger, loaded, byScreensaverTouch)`: a wake by a touch on the screensaver closes nothing. `wakeByScreensaverTouch(msSinceTouch)`, `kWakeTouchBeforeMs` (300), `kWakeCloseWaitMs` (150). |
| `src/ui/screensaverconfig.{h,cpp}` | `Q_INVOKABLE screensaverWoke(onCharger, loaded)` replaces `closesOnWake(onCharger, loaded)`: it logs the decision and, for a wake that closes, emits the new signal `wakeCloseRequested` 150 ms later (at once for a screensaver that is still loading). `noteScreensaverTouch()` records a touch and drops a waiting close; `cancelWakeClose()` drops one; a charger report during the wait decides the wake again. |
| `src/qml/components/ChargingScreen.qml` (upstream file, already modified) | The touch area's `onPressed` calls `ScreensaverConfig.noteScreensaverTouch()`. |
| `src/qml/main.qml` (upstream file, already modified) | The wake handler calls `ScreensaverConfig.screensaverWoke(Battery.powerSupply, chargingScreenLoader.item !== null)` while the Loader is active; a `Connections` on ScreensaverConfig closes with `_closeScreensaverNow()` in `onWakeCloseRequested`; the Loader's `onActiveChanged` calls `cancelWakeClose()` when it goes inactive. |
| `test/screensaver_real/tst_wake_tap.qml` (new) | The app's `ChargingScreen.qml` with the real `ScreensaverConfig`: a tap or a held finger around a wake keeps the screensaver on Matrix, Starfield and Minimal; a wake alone closes it. |
| `test/screensaver/test_screensaver_close_policy.cpp`, `test_screensaver_config.cpp` | The rule's table with the touch, and the touch window; the wait, both orders of touch and wake, a second wake, a charger report during the wait, the dropped close, on the real class. |
| `test/qml/MockScreensaverConfig.h` | `screensaverWoke`, `noteScreensaverTouch`, `cancelWakeClose`, `wakeCloseRequested`. |
| `tools/check_undock_wiring.py` | Also pins `main.qml`'s three pieces above (four more kinds of message: `wake-close-ask`, `wake-close-handler`, `wake-close-call`, `wake-close-cancel`). |

## v1.6.6: the release pipeline

No change on the remote, apart from one more file in `config/` (the font's licence).

**Before:** `.github/workflows/build.yml` was the fork's own, older copy of upstream's workflow. The merge with
upstream v0.84.0 kept it, so upstream's hardening of that file did not arrive: the release job ran
`marvinpinto/action-automatic-releases@latest` (unpinned, archived) with write access right after loading the signing
key, no workflow of ours had a read-only default token, a tag was published without any test having to pass, and a
missing signing key gave an unsigned release. `scripts/verify-release.sh` passed a release without a signature and a
signature by any key in the user's keyring.

**Now:** `build.yml` is upstream's v0.84.0 file with our parts marked `# madalone`
(`docs/UPSTREAM_MERGE.md`, "Workflows after a merge"). The release steps are in `docs/RELEASE_SIGNING.md` §6.

**Checked** on GitHub on 2026-11-27 (UTC), on the branch `ci/release-pipeline`: the push run (version gate, the 11 test
jobs, the device build with its bundle check, both release jobs skipped; the bundle's file list is v1.6.5's plus the
licence file) and a manual run with "release_dry_run" (also the Linux x64 simulator build; hash file, two signatures
by the release key, `verify-release.sh` passing on both, the notes of 1.6.5, nothing published). Local record:
`logs/release-pipeline/`. v1.6.6 is the first release published through it.

| File | What |
|------|------|
| `.github/workflows/build.yml` (upstream, was already modified) | Rebuilt on upstream's file: jobs `version-sync-check`, `tests`, `build-matrix`, `build-static`, `release-dev`, `release`. The dynamic desktop build (aqt Qt, ICU from source) is gone; the Linux download is a static build in upstream's x64 simulator image. |
| `.github/workflows/test.yml` | Called by `build.yml` (`workflow_call`), no trigger of its own but the manual one; read-only token; actions pinned; new jobs "Workflow and release-tool checks" and "Release verification script". |
| `.github/workflows/tidy.yml` | Actions pinned, read-only token, push paths include `src/hardware`, the `strict` input passed through `env`. |
| `tools/check_workflows.py` (new) | Every `uses:` a full commit or a local file, one commit per action, a top-level read-only `permissions`, `persist-credentials: false` on every checkout. `--self-test`: 15 cases. It does not look at a job's own `permissions`. |
| `tools/release_notes.py` (new) | The CHANGELOG section of one release: the tag gate and the release notes. `--self-test`: 11 cases. |
| `tools/check_bundle.py` (new) | The UCR3 install bundle: layout, `release.json`, the binary and its version as a whole string, the font's licence text; since v1.7.0 no `config/` or `data/` folder, and the sounds and the font inside the binary. Run by `build.yml` on the tarball; usable on a local test build (`--built-version`). `--self-test`: 31 bundles. |
| `scripts/verify-release.sh` | A signature is required unless `--checksum-only`; `gpgv` against `docs/release-pubkey.asc` only; the primary key's fingerprint is pinned (`RELEASE_KEY_FINGERPRINT`); a signature by a revoked key is refused; the hash is read from standard input (a path with a backslash gave a false mismatch). |
| `scripts/test-verify-release.sh` (new) | 26 cases with throwaway keys: what the script must refuse and accept. Ten deliberate faults in the script each fail at least one case (checked 2026-11-27 UTC). |
| `resources/screensaver/NotoSansMonoCJKjp-LICENSE.txt` (new; in `deploy/config/` up to v1.6.6) | The font's copyright notice and the OFL 1.1 text of the Noto CJK repository, unchanged. `build.yml` puts it at the top level of both downloads. |

## v1.6.5: a button held when the screensaver closes

Version 1.6.5 in `remote-ui.pro` and `deploy/release.json`; the code comments mark the change "v1.6.5". It is part C of round 2, after the device test of test build
1.6.4-keys1 (its plan was approved on 2026-11-19).

**Before:** UC's InputController sends a key's auto-repeat presses and its release to the item that got its press,
or, once that item is destroyed, to the item in front. `main.qml` destroys the screensaver right after it closes, and
something else can close it under a key that is still down: the wake that key caused (Close on wake on Always, or on
Undocked off the charger), a lift, a tap, another key. The page behind then got the rest of that key. In the desktop
simulator, on the tree before this change, a blind's page moved its blind (50 to 53, 47 and 54 under a held arrow,
to 100 on a short press) and a held BACK walked from Settings → Screensaver back to the main screen.

**Now:** `ChargingScreen.qml`'s `onClosed` hands the keys the screensaver still has down to
`InputController::dropPendingKeys()`. They become the controller's own: their auto-repeat presses only count as
activity (the `keyPressed` signal) and are consumed; their release is announced with the controller as its owner, so
of the key handlers only those that listen to every owner run; a new press is routed as usual. In the same five
simulator runs nothing reached the page. On a remote (test build 1.6.4-keys2): a held BACK and a held POWER on the
dark screensaver with Always (2026-11-26), and five drops in normal use (2026-11-21);
`SCREENSAVER-IMPLEMENTATION.md`, "2026-11-26 Session".

Design, tests, reviews and limits: [SCREENSAVER-IMPLEMENTATION.md](../SCREENSAVER-IMPLEMENTATION.md), section
"2026-11-19/20 Session", part C. Where it departs from upstream's key-navigation rules, and what to check after a
merge: [UPSTREAM_MERGE.md](UPSTREAM_MERGE.md), "Key navigation (v1.6.5)".

| File | Lines | Change |
|------|-------|--------|
| `src/ui/inputController.h` | 179 | Upstream file, already modified. `Q_INVOKABLE void dropPendingKeys(QObject* owner);` in the public part of the class, with its comment; our copyright line names it. |
| `src/ui/inputController.cpp` | 465 | Upstream file, already modified. `dropPendingKeys()` after `releaseControl()`: it leaves a null owner and the controller itself alone, points the entries of `owner` in `m_keyOwner` at the controller, and logs one info line with the sorted key names when there was one (`Key(s) still down when their owner closed: …; the rest of each press is ignored (owner …)`, category `uc.ui.input`). In the KeyPress branch of `eventFilter()`, between `cancelDeferredRelease(key);` and `const bool activated`, the block for the auto-repeat press of such a key: `emit keyPressed(mappedKey)`, a debug line (`Key repeat dropped: "…"`), the event accepted and filtered. The release goes through upstream's `emitKeyRelease()` unchanged. |
| `src/qml/components/ChargingScreen.qml` | 968 | Upstream file, already modified. `onClosed` calls `ui.inputController.dropPendingKeys(buttonNavigation.scope)` before `buttonNavigation.releaseControl()`; three lines added to the comment above `_closeOnRelease`. |
| `test/screensaver/test_input_controller_dropped_keys.cpp` (new), `test/screensaver/CMakeLists.txt` | 765 / 122 | `testInputControllerDroppedKeys`: the real `uc::ui::InputController`, the owners `QQuickItem`s in a `QQuickWindow` that is never shown, the keys sent as real key events to the object the controller filters, every log message captured. 23 test functions, 25 results: upstream's routing the change exists for (a destroyed owner's keys go to the item in front; the tripwire for merges); the call made from a QML engine; the dropped repeats reach no handler, still count as activity and are kept from the focus chain; the release goes to no scope; a repeat after the release, a new press and a new press after a lost release are routed as usual; only that owner's keys, every one of them (eight, with the info line), nothing for an owner without a key down, for null or for the controller itself; a key kept across a re-open; the desktop's release / press pairs and the 150 ms held-back release; the keypad state left alone; DEV's Escape; POWER held through the drop still giving the power-off signal at the end of its 3 s hold, and a short POWER press giving none. The target has upstream testInputController's source list and links `Qt5::Qml` and `Qt5::Quick`. CI's CMake job runs it: 36 programs. |
| `test/qml/tst_qml_main.cpp`, `test/qml/matrixrain_qml_test.pro` | 548 / 31 | `ui.inputController` is the real controller: `TestInputController`, a subclass of `uc::ui::InputController` whose `pressKey(key, autoRepeat)` / `releaseKey(key)` send real key events to the object it filters. `MockInputController`, the copy of the routing, is gone. The project compiles `src/ui/inputController.cpp` and `src/logging.cpp` and lists `inputController.h`, `core/enums.h` and `hardware/hardwareModel.h` in HEADERS (they need moc). |
| `test/qml/tst_screensaver_keys.qml` | 522 | 15 more results (90, from 75), all with the real `ChargingScreen.qml` and `ButtonNavigation.qml` over the real controller: a key held while something else closes the screensaver (six rows: Starfield, Minimal, TV Static, and on Matrix a steering key, OK and BACK), a steering key held while another key closes it, a held key when a tap closes it, a key pressed while it closes, a key held across a re-open, a held VOICE still getting its release, a held VOICE starting nothing on a page with its own VOICE handler (pins that limit), a handler that listens to every owner getting no dropped repeat, a press after it is gone acting on the page (pins that limit), a key held on the page since before it opened staying the page's. The three tests that were there for a quick press of a closing key (the 9 keys on the 4 clock themes, the 15 other keys on Matrix, Matrix with DPAD interactive off: 60 rows) now also check that the screensaver is still open while the key is down. |
| `test/qml/tst_messages_reveal_order.qml` | 288 | One comment that named the mock's default. |
| `tools/check_dropped_keys_guard.py` (new) | 392 | Text check, no Qt (`--root`, `--self-test`; exit 0, 1 on a missing or changed part or a failed self-test, 2 on a missing file) of the three source files above: the declaration in the public part of the class, the two statements of the method, the block and its place in `eventFilter()`, upstream's lines the design relies on (`m_keyOwner[key] = owner;`, `m_keyOwner.take(key)`, `emit keyReleasedFor(owner.data(), mappedKey);`, `timer->setInterval(150);`) and the `onClosed` call. Its self-test doctors 23 copies in memory and expects each to be reported. Its docstring lists what it leaves to the two tests. |
| `.github/workflows/test.yml` | 334 | The path filter `tools/check_dropped_keys_guard.py` and the job `dropped-keys-guard` ("Dropped keys guard": the check, then its self-test). |
| `CHANGELOG.md`, `README.md`, `SCREENSAVER-README.md`, `docs/UPSTREAM_MERGE.md`, `docs/A11Y_AUDIT.md`, `SCREENSAVER-IMPLEMENTATION.md` | — | The held-button entry and its limits; the button texts and the counts; the Input and Main window rows, a new row and a new section "Key navigation (v1.6.5)" with the departures from upstream's specs, ADR 0007, the fourth text check; a regression check; part C of the 2026-11-19/20 session entry. |

## v1.6.5: the quick undock check (GitHub issue #3)

Version 1.6.5 in `remote-ui.pro` and `deploy/release.json`; the code comments mark the change "v1.6.5".

**The quick undock check.** The core reports the charger (`battery_status`) only at its 5 s battery check, so Close on
wake closed a lifted screensaver up to 5 s late. `GET /api/system/power/battery` said "off the charger" 1.4-4.5 s before
the core's report on 7 lifts with the screensaver lit or dimmed (measured 2026-11-15 from its first "off" answer; the
moments of the lifts weren't recorded). While the screensaver is open, lit or dimmed, on the charger, with Undocked or
Always, `UndockCheck` asks it every 250 ms and closes the screensaver after "off the charger" N times in a row, N =
**Undock delay** ÷ 250 ms + 1 (500-2000 ms, default 500, so 3 answers at the default), the first and the last at
least the delay apart. It never writes into `Battery`.

**Round 2 (2026-11-19/20)**, after the device test of test build 1.6.4-keys1, whose rule needed one answer fewer:
the whole delay (the "+ 1", and a precise poll timer that starts again at a run's first "off" answer); no
screensaver opens on the charger while `undockPending` (a wake opens nothing then, and `dockChimeGraceTimer` waits
like `dockedRearmTimer`); a close by the check counts as activity for the phantom-wake check; log lines that give
bounds; and the text check `tools/check_undock_wiring.py`. The lines and counts in the table are the state after
round 2.

Design, measurements and tests: [SCREENSAVER-IMPLEMENTATION.md](../SCREENSAVER-IMPLEMENTATION.md), sections
"2026-11-15 Session 3: the quick undock check" and "2026-11-19/20 Session: the device test of build keys1 and
round 2".

| File | Lines | Change |
|------|-------|--------|
| `src/hardware/undockCheck.h` (new), `src/hardware/undockCheck.cpp` (new) | 191 / 416 | `uc::hw::UndockCheck`: `screensaverOpen` (written by `main.qml`), `undockPending`, `closeRequested()`; slots for Power, Battery and the core's disconnect; setters for Close on wake and the Undock delay; the 250 ms poll (one request at a time, the first at once, a late answer dropped), the trust flag, the failure handling (404 off until the UI restarts, 401 / 403 or 3 failed answers in a row off until the next opening, one warning per UI run), the 6 s pending timer and its info lines. Round 2: both timers are precise, and the poll timer starts again when the first "off" answer of a run arrives; after a close it goes on asking until the endpoint says "on the charger" again, while `undockPending` and the display is on, for the log only (it closes nothing; three failed answers in a row end it without a warning); one clock keeps when each question left and each answer came (`Cut`), and the info lines are made from them: the close ("at least"); a run of "off" answers that closed nothing ("at least", "at most" or both, neither for a single "off" answer that is not between two "on" answers; at most `RUN_LINES_PER_OPENING` = 20 such lines per opening); the core's report (when it came after the close and, if noted, when the reading had said "on the charger" again: moments, not bounds); and, when that report did not come within 6 s, what was read since the close: bounds if the reading was "on the charger" again (when that was, and how long it was off in all), otherwise when the last "off" answer came, or that neither an "off" nor an "on" answer came. The close path sets its state first and emits `closeRequested()` last. |
| `src/ui/screensaverClosePolicy.h` | 213 | The rule: `kUndockPollMs`, `undockCloseMs()`, `undockReadingsNeeded()`, `ChargerReading` / `chargerReadingFrom()`, `UndockRun`, `shouldWatchCharger()`; `closeOnWakeName()` moved here from `screensaverconfig.cpp`. Round 2: `undockReadingsNeeded()` is the delay ÷ 250 ms + 1 (3 at 500 ms, 9 at 2000 ms; one fewer before); `UndockRun::feed()` compares with `>=`, so a delay lowered during a run completes it at the next answer; and the new `reopensOnWake(fromIdle, charging, onCharger, undockPending)`, upstream's rule for a wake on the charger, except while `undockPending`. |
| `src/ui/screensaverconfig.{h,cpp}` | 407 / 427 | The hand-written `undockCloseMs` (`charging/undockCloseMs`, through `ui::undockCloseMs()`, written and emitted only on a change, reset in `resetDefaults`). 141 properties. Round 2: the info lines "Undock delay: N ms" at start-up and "Undock delay set to N ms" on a change; `Q_INVOKABLE reopensOnWake(fromIdle, charging, onCharger, undockPending)`, which asks the rule and logs "Wake on the charger: re-opens the screensaver" or "... not re-opening the screensaver, the quick undock check is waiting for the core's charger report" when the wake would open it by upstream's rule. |
| `src/core/core.{h,cpp}` | 736 / 3987 | Upstream files, already modified. `getBatteryRest()` (`GET /api/system/power/battery`, Bearer token, 1 s transfer timeout, request and result at debug), above upstream's `private:`, and the signal `respBatteryRest(reqId, httpCode, QVariantMap, errorMessage)` in the `signals:` block, after Mod 5's `respListInhibitors`. Round 2: comments only (the check also asks for up to 6 s after a close it asked for). |
| `src/hardware/hardwareController.{h,cpp}` | 68 / 133 | Upstream files, already modified. Builds `UndockCheck` after `ScreenOffSync`, connects Power, Battery and the core's `disconnected`, registers the QML singleton `UndockCheck 1.0`, `getUndockCheck()`. Round 2: connects `UndockCheck::closeRequested` to `PhantomWakeSuppressor::onQuickUndock`. |
| `src/hardware/phantomWakeSuppressor.{h,cpp}` | 98 / 188 | Mod 6, our own files. Round 2: the new slot `onQuickUndock()`, so that a close by the quick undock check cancels a running grace and counts for the lookback; every kind of activity goes through `noteActivity(what)`, and the "cancelled" line and the "skipping grace" line name it: `user input`, `entity command`, `charger change` (a charger report said `user input` before) or `off the charger (quick undock check)`. |
| `src/main.cpp` | 314 | Pushes Close on wake, the Undock delay and the charger into `UndockCheck`, and follows their changes. Round 2: only the comment about the press that wakes the remote (dated: firmware 2.9.1 then, the journal on 2.12.1 now). |
| `src/qml/main.qml` | 1271 | Upstream file, already modified. `import UndockCheck 1.0`; a `Binding` of `UndockCheck.screensaverOpen` to the Popup's `opened`; `onCloseRequested` → `_closeScreensaverNow()`; `dockedRearmTimer` restarts instead of reopening while `UndockCheck.undockPending`. Round 2: `dockChimeGraceTimer` restarts in the same way, and the wake branch is `else if (!chargingScreenLoader.active && ScreensaverConfig.reopensOnWake(fromPowerMode === PowerModes.Idle, Battery.isCharging, Battery.powerSupply, UndockCheck.undockPending))`. |
| `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` | 340 | "Undock delay" (`undockDelayRow` / `undockDelaySlider`) below Close on wake, shown for Undocked and Always; the keypad chain through it; the Undocked help line says "Closes soon after you lift the remote". Two new strings and one changed, each with a `//:` comment. Round 2: only the developer comment above the row (no string changed). |
| `remote-ui.pro`, `.github/workflows/tidy.yml`, `.github/workflows/test.yml` | — | `src/hardware/undockCheck.{h,cpp}` in HEADERS / SOURCES and in clang-tidy's file list; a run step and the XML for `test_undockCheck` in the hardware job. Round 2, `test.yml` only: the path filter `tools/check_undock_wiring.py` and the job `undock-wiring` ("Quick undock check wiring": the check, then its self-test). |
| `tools/check_undock_wiring.py` (new) | 668 | Round 2. Text check, no Qt (`--root`, `--self-test`; exit 0, 1 on a missing or changed piece, 2 on a missing file) of the check's wiring in three upstream files that no test loads. `src/qml/main.qml`: the import, the `Binding` of `screensaverOpen`, `onCloseRequested`, the guards of the two timers, the whole wake condition compared with the expected text, the five assignments to `chargingScreenLoader.active` that are not `= false`, the Loader's own `active:` line. `src/main.cpp`: the two handlers and the three start-up pushes in their order. `src/hardware/hardwareController.cpp`: the creation, its three connects, the connect to the suppressor, the order (Power, Battery and the phantom-wake check created before it, and it before those four connects), the QML registration. Self-test: 51 broken pieces, each one named, over 22 kinds of message. Its docstring lists what it cannot see; see also `docs/UPSTREAM_MERGE.md`. |
| `test/hardware/undock_test/` (new), `test/hardware/mock_core_api.{h,cpp}`, `test/hardware/hardware_test.pro` | 1638 + 40 / 163 / 442 / 21 | `test_undockCheck`: when it asks, the first request at once and one in flight, the close after N readings (3, 4, 5 and 9), the count starting again on "on" or unknown, the trust gate (also carried to the next opening), stopping when dark, closed, off the charger or Never, a late answer dropped, `undockPending` cleared by the core's report and after 6 s, a 404 / 401 / 403 / three failures, one warning per UI run, and the real 250 ms timer. Round 2 adds: two "off" answers closing nothing, both timers precise, the poll timer starting again at a run's first "off" answer, a slow first answer still giving the whole delay, a delay lowered during a run; the close line and `closeRequested()` asked for last; every form of the run line, its times, a run cut short by a stop, the cap per opening; the asking after a close (it closes nothing, each form of the time-out line, three failures ending it quietly, only while the display is on, the core-report line); a screensaver that opens again while `undockPending`. 89 results (29 before round 2); with `test_phantomWakeSuppressor` (next row) the hardware tests go 161 → 260. The stub core's `getBatteryRest()` (queued answers, or manual). |
| `test/hardware/suppressor_test/test_phantomWakeSuppressor.cpp` | 601 | Round 2: `onQuickUndock()` cancels a running grace and is harmless without one, each cancel reason names its source (4 rows), a quick close counts for the lookback, the skip line names the kind (3 rows). 43 results (33 before). |
| `test/screensaver/test_screensaver_close_policy.cpp`, `test_screensaver_config.cpp` | 436 / 281 | The rule: the names, the delay's clamp and steps (15 rows), the readings (9 rows, two through `QJsonDocument`), the run, the watch table; round 2: one reading more in every delay row (3 … 9), the first and the last reading the delay apart (the 7 settings), a longer run completing at its next reading, the `reopen` table (7 rows): 76 results (from 33; 67 before round 2). The real class's Undock delay; round 2: its lines in the log, `reopensOnWake()` asking the rule and logging the decision, and the same call made from JavaScript in a `QJSEngine`, as `main.qml` writes it: 12 results (9 before round 2). |
| `test/qml/tst_undock_delay_row.qml` (new), `MockScreensaverConfig.h`, `tst_config_defaults.qml`, `tst_close_on_wake_row.qml` | 129 / 894 / — / — | `UndockDelayRow`: shown for Undocked and Always, the row's title, value and range, LEFT / RIGHT storing the value and stopping at the ends, the keypad chain (Matrix and another theme, and skipped for Never): 11 results. The mock's `undockCloseMs`; its default and reset; the Undocked help line. QML 502 → 515. Round 2: the mock's `reopensOnWake()`, through the rule header. |
| `test/qml/tst_reopen_on_wake.qml` (new) | 38 | Round 2. `ReopenOnWake`: the QML tests' `ScreensaverConfig` asked `reopensOnWake()` from QML as `main.qml` asks it: the one wake that opens the screensaver, then each of the four values changed in turn (5 rows), so a mock that always says yes, or that QML can't call, is noticed. 7 results. QML 515 → 522. |
| `resources/translations/en_US.ts` | — | lupdate: "Undock delay", its help line and the new Undocked help line; the 13 other `.ts` files untouched (ADR 0006). Round 2: no string changed; a new lupdate moved 16 `<location>` line numbers (15 for `GeneralBehavior.qml`, 1 for `main.qml`). |
| `docs/screenshots/close-on-wake-undocked.png`, `docs/screenshots/close-on-wake-always.png` | — | Retaken in the desktop simulator with the Undock delay row (title on one line, value "500 ms"); `close-on-wake-never.png` unchanged. |
| `CHANGELOG.md`, `README.md`, `SCREENSAVER-README.md`, `docs/UPSTREAM_MERGE.md`, `docs/A11Y_AUDIT.md`, `STYLE_GUIDE.md`, `SCREENSAVER-IMPLEMENTATION.md` | — | The lift delay and the Undock delay; the power-supply row, the ADR 0005 / 0016 notes and the core row; the Close on wake check; §13.2's polling note; a session entry. Round 2: the whole delay and its limits, the device test of test build 1.6.4-keys1, the wake that no longer re-opens the screensaver while a lift is unconfirmed (a departure from upstream's "Wake on charger"), the wiring check, the new log lines, the counts; a second session entry. |

## v1.6.5: the remote's keys on the screensaver

Version 1.6.5 in `remote-ui.pro` and `deploy/release.json`; the code comments mark the change "v1.6.5". Checked in tests and, for the keys' close, in the desktop simulator (both steering switches on: tests only). On a remote: the greyed "Flash on tap" row and TV Static opening without a flash (the owner's checks 4 and 5 on test build 1.6.4-keys1, reported as passed on 2026-11-19), and the keys' close on release on Starfield (test build 1.6.4-keys2, 2026-11-26); not Minimal, Analog, TV Static or both steering switches on.

**A key closes the screensaver on its release**, and only a key pressed while it showed: `ChargingScreen.qml`
remembers such a key at its press (`_closeOnRelease`) and closes at its release. Up to v1.6.4 the press closed it, and
UC's InputController then sent the release, and the repeats of a held key, to the page behind. **Only Matrix uses
keys** (`ScreensaverConfig.keyAction()`): on Starfield, Minimal, Analog and TV Static every key closes it; a remembered
direction is used on Matrix only (`directionToRestore()`). **Both steering switches may be on**: the block that switched
them against each other is gone. **Flash on tap** is greyed out while Double-tap to close is off (Q3(a)).

| File | Lines | Change |
|------|-------|--------|
| `src/ui/screensaverInputPolicy.h` | 89 | `keyDirection(key)` (the 8 steering keys), `keyAction(theme, key, dpadInteractive)` ("steer" / "ok" / "close"; only Matrix with DPAD interactive on steers), `directionToRestore(theme, remember, dpad, touch, last)` ("" outside Matrix). |
| `src/ui/screensaverconfig.{h,cpp}` | 388 / 414 | `Q_INVOKABLE keyAction(key)`, `keyDirection(key)`, `directionToRestore()`, next to `loneTapAction()`. No stored setting changes. |
| `src/qml/components/ChargingScreen.qml` | 962 | Upstream file, already modified. The 24 key entries call `pressKey()` / `releaseKey()` (`_closeOnRelease`, reset in `onOpened`); `restoreDirection()` asks `directionToRestore()`; the `Connections` block that switched DPAD interactive and Touch directions against each other deleted; `touchbarSpeedActive` no longer needs Touch directions off. |
| `src/qml/components/themes/TvStaticTheme.qml` | 339 | `interactiveInput()` only clears a partial collapse (it flashed before). |
| `src/qml/components/themes/BaseTheme.qml`, `StarfieldTheme.qml`, `AnalogTheme.qml` | 91 / 203 / 375 | Comments only: no `interactiveInput()` reaches a theme but Matrix any more, so the contract's `cancelScreenOff()` list and the two themes' notes on their `interactiveInput()` say so. |
| `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` | 308 | The Touch section's "Remember direction" shows only while DPAD interactive is off; the keypad chain from Touch directions and Swipe speed skips it. |
| `src/qml/settings/settings/chargingscreen/TvStaticSettings.qml` | 292 | "Flash on tap" (`flashOnTapRow` / `flashOnTapSwitch`): `enabled: ScreensaverConfig.tapToClose`, opacity 0.4, a help line while greyed out (one new string with a `//:` comment); objectNames on the Tint picker and Auto flash bursts for the keypad test. |
| `test/qml/tst_qml_main.cpp` | 587 | `MockInputController.pressKey(key, autoRepeat)` / `releaseKey(key)`: InputController's routing (the owner remembered per key at the press; repeats and the release go to it, or to the active owner once it is gone), with `keyPressed` / `keyReleased`. Replaced by the real controller in the held-button change (section "v1.6.5: a button held when the screensaver closes"; 548 lines since). |
| `test/qml/MockScreensaverConfig.h` | 878 | `keyAction()`, `keyDirection()`, `directionToRestore()` through the header. |
| `test/qml/tst_screensaver_keys.qml` (new) | 274 | `ScreensaverKeys`, the REAL `ChargingScreen.qml` in an asynchronous Loader over a page that logs every key reaching it: the 9 keys on the 4 clock themes (36), the 15 other keys on Matrix (15), a held key with 3 repeats (3), a lone release (2), Matrix steering (4) and OK, Matrix with DPAD interactive off (9), an unknown theme name, TV Static opening without a flash, both steering switches staying on. 75 results (90 results and 522 lines since the held-button change, section "v1.6.5: a button held when the screensaver closes"). |
| `test/qml/tst_steering_rows.qml` (new) | 118 | `SteeringRows`: one "Remember direction" row in each of the four switch combinations, both switches staying on, the keypad walks down and back up. 10 results. |
| `test/qml/tst_tvstatic_flash_on_tap_row.qml` (new) | 109 | `TvStaticFlashOnTapRow`: enabled with Double-tap to close, greyed (0.4) with its help line without it, a tap on the greyed switch changes nothing, the keypad skips it. 7 results. |
| `test/qml/tst_touchbar_speed.qml` | 409 | The "Touch directions on" row of `test_switches_turn_it_off` replaced by `test_both_steering_switches_on` (the speed changes). 34 results. QML 410 → 502. |
| `test/screensaver/test_screensaver_input_policy.cpp`, `test_screensaver_config.cpp`, `CMakeLists.txt` | 187 / 160 / 95 | The key tables (each key's direction and action on Matrix, every key closing the four clock themes and Matrix with DPAD interactive off, the direction to restore per theme and switches): 68 results. The real class: `keys_perTheme`, `direction_restoredOnMatrixOnly`, `steering_bothSwitchesMayBeOn`: 8 results. |
| `resources/translations/en_US.ts` | — | lupdate: the Flash on tap help line; the 13 other `.ts` files untouched (ADR 0006). |
| `CHANGELOG.md`, `README.md`, `SCREENSAVER-README.md`, `docs/UPSTREAM_MERGE.md`, `docs/A11Y_AUDIT.md`, `SCREENSAVER-IMPLEMENTATION.md` | — | The button, TV Static and steering texts; the 24-key row and a new row for the release; a regression check; the 2026-04-05 and 2026-11-11 notes marked resolved, and a session entry. |

## v1.6.5: TV Static's Flash on tap, and the theme that loads

Version 1.6.5 in `remote-ui.pro` and `deploy/release.json`; the code comments mark the change "v1.6.5".

**A lone tap** (no second tap within 300 ms while "Double-tap to close" is on) now does what
`ScreensaverConfig.loneTapAction()` says: Matrix's tap effects, TV Static's channel flash while its "Flash on tap" is
on, nothing on the other themes. Up to v1.6.4 only Matrix had a lone-tap action, so a tap never flashed TV Static.
**The theme that loads:** ChargingScreen's theme Loader loads Matrix for a stored name it doesn't know, and the
gestures now follow `ScreensaverConfig.matrixLoaded` instead of comparing the name with "matrix". Both rules are in
the new `src/ui/screensaverInputPolicy.h` (ADR 0012).

| File | Lines | Change |
|------|-------|--------|
| `src/ui/screensaverInputPolicy.h` (new) | 46 | `uc::ui::loadsMatrix(theme)`, `loneTapAction(theme, tvStaticFlashOnTap)`. |
| `src/ui/screensaverconfig.{h,cpp}` | 381 / 402 | `Q_PROPERTY(bool matrixLoaded READ matrixLoaded NOTIFY themeChanged)` and `Q_INVOKABLE QString loneTapAction()` (TV Static's own `tvStaticFlashOnTap`, not Matrix's `tapFlash`), in their own block after the Close on wake invokables. 140 properties. |
| `src/qml/components/ChargingScreen.qml` | 950 | Upstream file, already modified. `doubleTapTimer` calls the new `fireLoneTap()` (its theme call guarded like the others); the close (`onOpenedChanged`) stops `doubleTapTimer`, so a lone tap's window can't run out with the theme unloaded; `isInteractiveTheme`, `isSwipeableTheme` and `touchbarSpeedActive`'s Matrix check use `matrixLoaded`; the stale "line 602" comment rewritten. |
| `src/qml/components/themes/TvStaticTheme.qml` | 342 | `tapFlash()`: clears a partial collapse, then `triggerFlash()` (the switch is checked in C++). `interactiveInput` unchanged. |
| `src/qml/components/themes/BaseTheme.qml` | 89 | The contract comment names the optional `tapFlash()`. |
| `remote-ui.pro` | 428 | `src/ui/screensaverInputPolicy.h` in HEADERS. |
| `test/screensaver/test_screensaver_input_policy.cpp` (new) | 78 | `testScreensaverInputPolicy`: every theme name, an unknown one, an empty one and other cases; a lone tap per theme with Flash on tap on and off; only TV Static ever flashes. 20 results. |
| `test/screensaver/test_screensaver_config.cpp` (new), `test/screensaver/CMakeLists.txt` | 103 / 94 | `testScreensaverConfig`: the REAL class with a real `core::Api` and `Battery` (upstream testBattery's source list) on a temporary `UC_CONFIG_HOME`: construction writes nothing to `config.ini`; `loneTapAction()` follows TV Static's own switch, not Matrix's "Flash" tap effect; `matrixLoaded` notifies with `themeChanged` and is true for an unknown name. 5 results. CMake programs 33 → 35. |
| `test/qml/tst_screensaver_tap.qml` (new) | 190 | `ScreensaverTap`, the REAL `ChargingScreen.qml` loaded asynchronously like `main.qml`'s Loader: TV Static's lone tap flashes after the window, a double tap closes without a flash, Flash on tap off, Double-tap to close off; Matrix's lone tap fires one tap-effects input, a double tap none, a zone tap at once; an unknown theme name taps like Matrix; a tap followed by a close raises no TypeError. 11 results. |
| `test/qml/tst_touchbar_speed.qml` | 397 | `test_unknown_theme_name_acts_as_matrix`: the touch slider changes the Matrix speed for a theme name the app doesn't know. |
| `test/qml/MockScreensaverConfig.h` | 872 | `matrixLoaded` (NOTIFY `themeChanged`) and `loneTapAction()` through the same header. QML 398 → 410. |
| `CHANGELOG.md`, `README.md`, `SCREENSAVER-README.md`, `docs/UPSTREAM_MERGE.md`, `docs/A11Y_AUDIT.md`, `SCREENSAVER-IMPLEMENTATION.md` | — | The Flash on tap and tap texts, the test counts, the tap row, a regression check, the touch-input passage and a session entry. |

## v1.6.4: Starfield's Touchbar choice (Speed / Density / Off)

Version 1.6.4 in `remote-ui.pro` and `deploy/release.json`; the code comments mark the change "v1.6.4".

**Starfield's Touchbar.** Settings → Screensaver → Starfield gets a "Touchbar" row right below "Star density": three
chips, Speed / Density / Off, under a help line for the chosen one. It picks what a slide along the touch slider
changes while the Starfield screensaver shows: the Animation speed (`starfieldSpeed`), the Star density
(`starfieldDensity`; the default, and what a slide always changed up to v1.6.3) or nothing. Stored in
`charging/starfieldTouchbar` by a hand-written property that only reads as "speed", "density" or "off" (`uc::ui::starfieldTouchbarChoice()` in `screensaverTouchbar.h`; any other value reads as "density").
Matrix keeps its "Touchbar speed" switch. Design and tests:
[SCREENSAVER-IMPLEMENTATION.md](../SCREENSAVER-IMPLEMENTATION.md), section "2026-11-14 Session: Starfield Touchbar
choice".

| File | Lines | Change |
|------|-------|--------|
| `src/ui/screensaverconfig.{h,cpp}` | 369 / 390 | The hand-written `Q_PROPERTY(QString starfieldTouchbar)` with the other Starfield properties: getter and setter through `uc::ui::starfieldTouchbarChoice()`, written and emitted only on a change; `resetDefaults` emits `starfieldTouchbarChanged`; the `touchbarSteps()` comment names Starfield's speed too. |
| `src/qml/components/ChargingScreen.qml` | 929 | Upstream file, already modified. `touchbarSpeedActive` takes Starfield only while `starfieldTouchbar !== "off"`; with "speed" the steps go to `starfieldSpeed` (clamped 10..100, label "Speed: N"), otherwise to `starfieldDensity` as before ("Density: N"). The Matrix branch and the `Config.touchSliderEnabled` / `isClosing` gates unchanged; the block comment rewritten. |
| `src/qml/settings/settings/chargingscreen/StarfieldSettings.qml` | 181 | "Touchbar" (`starfieldTouchbarRow`): a `Components.ChipPicker` (`starfieldTouchbarPicker`) under a help line per choice (`controlBelow`), modelled on Close on wake's row; bound to `ScreensaverConfig.starfieldTouchbar` as it is (it only reads as one of the three); a keypad pick reveals the row again (`Qt.callLater(root.settingsPage.ensureVisible, starfieldTouchbarRow)`); key chain Star density ↔ the picker ↔ Star size; `//:` translator comments; objectNames on the two sliders around it, for the test. |
| `src/ui/screensaverTouchbar.h` | 60 | `starfieldTouchbarChoice(stored)`: "speed" and "off" as they are, anything else (no value too) "density"; the step rule's comments name Starfield's speed too. |
| `test/qml/MockScreensaverConfig.h` | 866 | `starfieldTouchbar` (QString, default "density", reset in `resetDefaults`), set through `uc::ui::starfieldTouchbarChoice()` as in the real class. |
| `test/qml/tst_touchbar_speed.qml` | 385 | With the REAL `ChargingScreen.qml`: each choice (Speed, Density, Off, an unknown value acting as Density), Speed's direction and its stops at 10 and 100, the "Touch slider" switch off with Speed, and Matrix ignoring Starfield's choice. 33 results (from 25). |
| `test/qml/tst_starfield_touchbar_row.qml` (new) | 246 | `StarfieldTouchbarRow`: the chips, the row right below Star density, the stored choice, an unknown value shown as Density, a tap, LEFT / RIGHT, the help per choice, the key chain; `StarfieldTouchbarReveal`: a keypad pick reveals the row, a touch pick doesn't. 14 results. |
| `test/qml/tst_config_defaults.qml` | 91 | The default Density and its reset. QML 374 → 398, no QWARN. |
| `test/screensaver/test_screensaver_touchbar.cpp` | 205 | `starfieldTouchbarChoice`: the three values, no value, empty, unknown, other case, padded (8 cases); 42 results (from 34). |
| `resources/translations/en_US.ts` | — | lupdate: the 7 new strings (the title, 3 chips, 3 help lines), each with its `//:` comment; the 13 other `.ts` files untouched (ADR 0006). |
| `CHANGELOG.md`, `README.md`, `SCREENSAVER-README.md`, `docs/CUSTOM_FILES.md`, `docs/UPSTREAM_MERGE.md`, `docs/A11Y_AUDIT.md`, `SCREENSAVER-IMPLEMENTATION.md` | — | v1.6.4: the Starfield and touch slider texts, the three Starfield settings screenshots (`docs/screenshots/starfield-settings-01.png` to `-03.png`, the third new), the property counts and the test counts; this section and the refreshed rows; the spec divergence and the ADR 0012 note; a regression check; the settings list, the config table and a session entry. |

## v1.6.4: the screensaver's touch-slider steps

Version 1.6.4 in `remote-ui.pro` and `deploy/release.json`; the code comments mark the change "v1.6.4".

**Touch slider on the screensaver.** Every raw unit of a slide counts: one step of Matrix speed or Starfield density
per 3 raw units, the rest carried to the next update and reset at each touch-down. The rule is the header-only
`src/ui/screensaverTouchbar.h`, asked through `ScreensaverConfig.touchbarSteps()` (ADR 0012). Up to v1.6.3
`ChargingScreen.qml` threw every update under 3 raw units away, so a slow slide changed nothing. The control is now
also off while Settings → Touch Slider → "Touch slider" is off. The pre-release review found two effects of slow
slides, both fixed here: each speed change held the rain's next frame back (`MatrixRainItem::setSpeed`), and each
Starfield density step redrew every star (`StarfieldTheme.qml`). Design and tests:
[SCREENSAVER-IMPLEMENTATION.md](../SCREENSAVER-IMPLEMENTATION.md), section "2026-11-12 Session 2".

| File | Lines | Change |
|------|-------|--------|
| `src/ui/screensaverTouchbar.h` (new) | 48 | `uc::ui::touchbarSteps(remainder, travel)` → `{steps, remainder}`: whole steps of the summed raw travel, truncated toward zero, the rest carried with its sign; `kTouchbarRawPerStep = 3` (v1.4.8's rate). Header only, like `screensaverClosePolicy.h`. `touchbarStepsMap()` builds the map QML reads, so the unit test checks its keys. |
| `src/ui/screensaverconfig.{h,cpp}` | 355 / 376 | `Q_INVOKABLE QVariantMap touchbarSteps(int remainder, int travel)`, returning `ui::touchbarStepsMap()`. |
| `src/qml/components/ChargingScreen.qml` | 913 | The touchbar block: `touchbarRemainder` (0 at each touch-down); each slider update passes the previous position minus the new one to `ScreensaverConfig.touchbarSteps()` and adds the steps to the speed or density (clamped 10..100). The 3-unit dead zone and the per-update rounding are gone. `touchbarSpeedActive` also needs `Config.touchSliderEnabled`. The block comment corrected. |
| `remote-ui.pro` | 427 | `src/ui/screensaverTouchbar.h` in HEADERS. |
| `test/screensaver/test_screensaver_touchbar.cpp` (new), `test/screensaver/CMakeLists.txt` | 180 / 46 | `testScreensaverTouchbar` (34 passed): single calls, 60 raw units grouped nine ways, the other way, jitter, drift, the full sweep, two units twice in one slide, the rest's sign and bounds, the map handed to QML. CI's CMake job runs it (33 programs). |
| `test/qml/tst_touchbar_speed.qml` (new), `test/qml/MockChargingScreenHost.h` (new) | 301 / 96 | `TouchbarSpeed`: the REAL `ChargingScreen.qml`, loaded asynchronously like `main.qml`'s Loader, with the real seek overlay behind it; slow and fast slides, jitter, drift, the full sweep, the end stop, Starfield, the four switches that turn it off, and a slide begun before the screensaver opened. 25 results. The host: Power (+ Power.Modes), ScreenOffSync, SoundEffects and a MatrixRain stub under the production URIs. |
| `test/qml/MockScreensaverConfig.h`, `MockConfig.h`, `tst_qml_main.cpp`, `matrixrain_qml_test.pro` | 853 / 130 / 553 / 27 | `touchbarSteps` through the real header and five more properties the screensaver reads; `touchSliderEnabled`; the host registered and `ui.time`; `MockChargingScreenHost.h` in HEADERS. QML 343 → 368, no QWARN. |
| `src/ui/matrixrain.{h,cpp}` | 616 / 769 | Found in the pre-release review: `setSpeed()` restarted the tick timer at every speed change, so the rain stood still while the touch slider changed the speed faster than one tick. It now restarts only when the running timer would fire later than the new interval (`speedIntervalMs()`); otherwise `m_rearmAtSpeed` makes the next `tick()` re-arm, and `startTimerAtSpeed()` / `startTimerAt()` clear it. |
| `src/qml/components/themes/StarfieldTheme.qml` | 202 | Found in the same review: each density step rebuilt every star at random. `fitStars()` (on the canvas, objectName `starCanvas`) adds or drops stars and keeps the rest. |
| `test/matrixrain/test_matrixrain.cpp`, `test/integration/tst_speed_writes.qml` (new), `test/qml/tst_starfield_stars.qml` (new) | 4837 / 118 / 89 | Four unit tests of the re-arm rule (264 in all); the REAL item's frames counted while its speed changes every 30 or 60 ms (integration 46; v1.6.3's timer drew 1, 8 and 10 frames where about 14, 36 and 19 were expected); the stars kept across density changes (QML 374). |
| `CHANGELOG.md`, `README.md`, `SCREENSAVER-README.md`, `docs/CUSTOM_FILES.md`, `docs/A11Y_AUDIT.md`, `SCREENSAVER-IMPLEMENTATION.md` | — | v1.6.4 entries; the Touchbar speed and Starfield texts and the test counts; this section; a regression check; a session entry. |

## v1.6.4: the touch slider when the screensaver opens mid-slide

Version 1.6.4 in `remote-ui.pro` and `deploy/release.json`; the code comments mark the change "v1.6.4".

**Touch slider.** A slide that is under way when the screensaver opens ends there: the value the slider showed is
sent once, the 200 ms updates stop and the overlay closes. A release with no slide under way sends nothing.
Upstream's `Math.rodun` typo in the brightness overlay is fixed. The rules stay in the 4 upstream QML files (a
deviation from ADR 0012, see [UPSTREAM_MERGE.md](UPSTREAM_MERGE.md)). Design and tests:
[SCREENSAVER-IMPLEMENTATION.md](../SCREENSAVER-IMPLEMENTATION.md), section "2026-11-12 Session".

| File | Lines | Change |
|------|-------|--------|
| `src/qml/components/TouchSlider{Volume,Seek,Brightness,Position}.qml` | 320 / 335 / 320 / 319 | Upstream files, already modified. Before upstream's `Connections { target: TouchSliderProcessor }`: a `Connections { target: applicationWindow }` without `ignoreUnknownSignals`, whose `onScreensaverActiveChanged` ends a slide under way (stops `updateDataTimer`, sends the target once if it differs and the entity is enabled, sets `touchSliderActive` to false, `close()`). After the release's screensaver guard, a no-slide guard: with `touchSliderActive` false the release sends nothing and only starts `releaseTimer` (a showing overlay closes 1 s later, as after a release). `TouchSliderBrightness.qml`: `Math.round` for `Math.rodun` in `onBrightnessChanged`. |
| `tools/check_touchslider_guards.py` (new) | 183 | Text check, no Qt: `property bool screensaverActive` in `main.qml`; in each overlay the press guard in `onTouchPressed`, the screensaver and no-slide guards in `onTouchReleased`, the `applicationWindow` handler with its early return and its four steps (the send per overlay) and without `ignoreUnknownSignals`, and no `Math.rodun`. Only live code at the start of a line counts. Exit 1 names each missing piece. `--root DIR` checks another tree. |
| `.github/workflows/test.yml` | 283 | New job "Touch slider screensaver guards" (`touchslider-guards`) runs the check; the script is in the push paths. |
| `test/qml/tst_touch_slider_screensaver.qml` (new) | 334 | `TouchSliderScreensaver`, for each of the four overlays: a slide under way when the screensaver opens (the value sent once), the same with the device already holding the value (nothing sent), one started under it, the device unavailable mid-slide, the screensaver opening and closing before the finger lifts, the screensaver opening with no slide, a release after a press refused for an unavailable device, after a press refused under the screensaver, and in an overlay loaded after the press; plus the brightness typo through `TestLog.typeErrors()`. 39 results. (Since v1.7.0: six overlays, 57 results; see "v1.7.0: the 0.88 catch-up".) |
| `test/qml/MockTouchSlider.h` (new) | 43 | The `TouchSliderProcessor` singleton (`touchX`, `touchXMin` / `touchXMax`, `touchPressed` / `touchReleased`), driven by `press(x)`, `move(x)`, `release()`. |
| `test/qml/tst_qml_main.cpp`, `MockConfig.h`, `MockHaptic.h`, `matrixrain_qml_test.pro` | 521 / 116 / 25 / 27 | `TouchSlider` and `TestLog` registered (`TestLog.typeErrors()` counts logged TypeErrors: Qt 5.15's Quick Test has no failOnWarning); `ui.createActionableNotification()` recorded; the four touch slider gains at their production defaults; `Haptic.Bump`; `MockTouchSlider.h` in HEADERS. QML 304 → 343, no QWARN. |
| `resources/translations/en_US.ts` | — | lupdate: the source line numbers of the 4 overlays' 12 string locations moved; no string changed. |
| `CHANGELOG.md`, `README.md`, `SCREENSAVER-README.md`, `docs/CUSTOM_FILES.md`, `docs/UPSTREAM_MERGE.md`, `docs/A11Y_AUDIT.md`, `SCREENSAVER-IMPLEMENTATION.md` | — | v1.6.4 entry; the touch slider text and the test counts; this section and the four overlay rows; the Components row, a touch-slider block in the spec divergence, the new list of deviations from upstream's ADRs and the validation checklist; a regression check; two corrected notes and a session entry. |

## v1.6.4: Close on wake — Never / Undocked / Always

Version 1.6.4 in `remote-ui.pro` and `deploy/release.json`; the code comments mark the change "v1.6.4".

**Close on wake.** Settings → Screensaver → "Close on wake" becomes three choices (GitHub issue #3): Never (the
default; v1.6.3's switch off), Undocked (new) and Always (v1.6.3's switch on). The rule is the header-only
`src/ui/screensaverClosePolicy.h`; `main.qml` asks `ScreensaverConfig.closesOnWake()` / `closesOnChargerLoss()`
instead of deciding itself (ADR 0012). The choice is stored in two keys, so a `config.ini` written by v1.6.3 reads
unchanged: `charging/motionToClose` (v1.6.3's switch, true for Undocked and Always) and
`charging/closeOnWakeUndockedOnly` (true for Undocked). Undocked also stops a screensaver that is still loading
(`_closeScreensaverNow()` switches the Loader off); Always keeps v1.6.3's rule there. **Dock chime.** With "Chime
after screensaver" on, a dock sets `_nextOpenViaDock` only while no screensaver item exists yet, so a dock onto a
showing screensaver no longer leaves a chime for a later open. Where the screensaver departs from upstream's spec:
[UPSTREAM_MERGE.md](UPSTREAM_MERGE.md), section "Divergence from upstream's specs". Design, tests and simulator
results: [SCREENSAVER-IMPLEMENTATION.md](../SCREENSAVER-IMPLEMENTATION.md), section "2026-11-11 Session".

| File | Lines | Change |
|------|-------|--------|
| `src/ui/screensaverClosePolicy.h` (new) | 110 | `uc::ui::CloseOnWake` (0 Never, 1 Undocked, 2 Always: the picker's values), `closesOnWake(choice, onCharger, loaded)`, `closesOnChargerLoss(choice, loaded)`; the storage: `kMotionToCloseKey` / `kCloseOnWakeUndockedOnlyKey`, `closeOnWakeFromKeys`, `motionToCloseValue` / `undockedOnlyValue`, `readCloseOnWake(const QSettings&)` / `writeCloseOnWake(QSettings&, CloseOnWake)`. Header only (QtCore): inline free functions in `uc::ui`, the namespace of upstream's `src/ui/entity/commandRetryPolicy.{h,cpp}` (which has a `.cpp`). |
| `src/ui/screensaverconfig.{h,cpp}` | 348 / 371 | `SCRN_BOOL(motionToClose)` replaced by the hand-written `Q_PROPERTY(int closeOnWake)` over the two keys (the setter clamps to 0–2, writes and emits only on a change; `resetDefaults` emits `closeOnWakeChanged`); `Q_INVOKABLE closesOnWake(onCharger, loaded)` / `closesOnChargerLoss(loaded)`, each logging its decision at info on `uc.ui.screensaver` unless the choice is Never; the choice logged at start-up and on a change. The `reopenWhileDockedSec` comment corrected (5–120 s, any close on the charger). |
| `src/qml/main.qml` | 1232 | Upstream file, already modified. The charger-loss handler asks `closesOnChargerLoss(item !== null)`, the wake handler `closesOnWake(Battery.powerSupply, item !== null)`, both only while the Loader is active; upstream's re-open on a wake on the charger is the `else` branch of the wake check. New `_closeScreensaverNow()`: `item.close()`, or, while the screensaver is still loading, clears `_nextOpenViaDock` and sets `chargingScreenLoader.active = false` (Qt cancels the load). The "Chime after screensaver" branch of the dock handler sets `_nextOpenViaDock` only while `chargingScreenLoader.item` is null. The flag's comments corrected. |
| `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` | 303 | "Close on wake" (`closeOnWakeRow`): a `Components.ChipPicker` (`closeOnWakePicker`, Never / Undocked / Always) under a help line per choice (`controlBelow`); a keypad pick reveals the row again (`Qt.callLater(root.settingsPage.ensureVisible, closeOnWakeRow)`); key chain Double-tap to close ↔ the picker ↔ DPAD interactive (Matrix) or Idle screensaver. New help texts for "Touch directions" (four taps) and "Run after dismissal while docked"; `//:` translator comments on the Close on wake strings and the rearm help. |
| `remote-ui.pro` | 426 | `src/ui/screensaverClosePolicy.h` in HEADERS. |
| `test/CMakeLists.txt` | 18 | Upstream file, already modified (`add_subdirectory(matrixrain)`): `add_subdirectory(screensaver)`. |
| `test/screensaver/CMakeLists.txt` (new), `test/screensaver/test_screensaver_close_policy.cpp` (new) | 32 / 233 | `testScreensaverClosePolicy` (links `Qt5::Core` / `Qt5::Test`, ADR 0011): every wake and charger loss for each choice, loaded or still loading; the keys and their round trip; the picker values; a lift (kept at the wake, closed at the charger loss); the v1.6.3 key name; `config.ini` files as v1.6.3 writes them (switch on, off, no key, empty) read through `QSettings`; each choice written and read back. 33 passed, `initTestCase` and `cleanupTestCase` included. CI's "Upstream unit tests (CMake)" job runs it: it runs every `test*` program up to two folders deep (32 at this change; 33 with `testScreensaverTouchbar`). |
| `test/qml/tst_close_on_wake_row.qml` (new) | 261 | `CloseOnWakeRow`: the chips, the stored choice, a tap, LEFT / RIGHT (stopping at the ends), the help per choice, the key chain on Matrix and on Minimal, UP / DOWN leaving the choice alone; `CloseOnWakeReveal`: a keypad pick brings the chips back into view, a touch pick doesn't scroll. |
| `test/qml/MockScreensaverConfig.h`, `tst_settings_bindings.qml`, `tst_config_defaults.qml` | 829 / 239 / 81 | `closeOnWake` (int, default 0, clamped 0–2) and the two `Q_INVOKABLE`s through the real policy functions; the choices test (one signal per change, the clamping, which runs on the mock); the default Never. QML 290 → 304, no QWARN. |
| `resources/translations/en_US.ts` | — | lupdate: the 6 Close on wake strings (3 chips, 3 help lines) and the 2 reworded help texts, with `//:` comments on all but the Touch directions text, and one on the unchanged "Close on wake" title; the 13 other `.ts` files untouched (ADR 0006). |
| `docs/screenshots/*.png` | — | All 55 images are desktop-simulator captures of this tree, 480 × 850: the 24 existing ones retaken, 31 new. The three Starfield settings captures (`starfield-settings-01.png` and `-02.png` retaken, `-03.png` new) are from 2026-11-14, with the Touchbar row. |
| `CHANGELOG.md`, `README.md`, `SCREENSAVER-README.md`, `docs/CUSTOM_FILES.md`, `docs/UPSTREAM_MERGE.md`, `docs/A11Y_AUDIT.md`, `STYLE_GUIDE.md`, `SCREENSAVER-IMPLEMENTATION.md` | — | v1.6.4 entry; the feature text and a Close on wake part, with the new screenshots (README, SCREENSAVER-README); this section and the refreshed rows; the main.qml conflict row, the screensaver block of the spec divergence and the validation checklist; the d-pad, overlay and regression checks, Close on wake among them; AP-UC-56, §13.8's code comments and §13.10's chime flag; the settings list, the config table and a session entry. |

---

## v1.6.3: Messages settings (error pop-ups or a banner; the unavailable-device banner; banner durations)

Version 1.6.3 in `remote-ui.pro` and `deploy/release.json`; the code comments mark the change "v1.6.3".

**Error pop-ups.** Settings → User interface gets a Messages section. "Show error pop-ups" (`Config.showErrorPopups`,
default on = upstream's behaviour) decides how three errors are shown: a failed entity command, the touch slider's
"Touch slider is not available." and an integration connection error. On: upstream's actionable notification, which
takes the input until it is closed. Off: the error banner, a toast with the pop-up's text
(`Notification::createErrorBanner`), or nothing with "Show a banner" (`showErrorBanner`) off. `main.cpp` pushes
both switches into `Notification`; the C++ callers ask `Notification::errorPopupsEnabled()`, the touch sliders call
`ui.notification.bannerInsteadOfPopUp()`, so the rule lives in C++ only (ADR 0012).

**Unavailable devices.** "Show offline banners" (`showUnavailableBanners`, default on, row always
shown) hides only the warning toast "%1 is unavailable" of a press the remote refuses because the device is
unavailable: an activity's button mapping (`EntityController::refuseUnavailableEntity`) and a tile (the 3 calls in
`src/qml/components/entities/Base.qml`). Both go through `Notification::createUnavailableBanner`, which creates the
ordinary toast (`createNotification`) only while the switch is on, again in C++ only; the refusal itself is
unchanged. Every other toast keeps `createNotification` and no Messages setting hides it, including the activity's
fix-state "%1 is unavailable, its state cannot be changed"; the touch slider's "%1 is unavailable" is the error banner
and follows the two switches above.

**Banner durations.** The toast takes its duration per message: `errorBannerSec` for the error banner (default 5 s),
`otherBannerSec` for every other toast (default 4 s, upstream's fixed 4000 ms), each 1–30 s. `Notification.qml` sets
the duration and filters nothing. Where this departs from upstream's specs, only once a setting is changed:
[UPSTREAM_MERGE.md](UPSTREAM_MERGE.md), section "Divergence from upstream's specs".

| File | Lines | Change |
|------|-------|--------|
| `src/config/config.{h,cpp}` | 570 / 1418 | The madalone copyright line both files lacked. `showErrorPopups`, `showErrorBanner` (bool, default true), `errorBannerSec` (int, default 5), `showUnavailableBanners` (bool, default true), `otherBannerSec` (int, default 4), hand-written like the rest of `Config`; QSettings keys `ui/<name>`; the NOTIFY signals carry the value and fire only on a change; both durations clamped to 1–30 (`std::clamp`) in the getter and the setter. |
| `src/ui/notification.{h,cpp}` | 187 / 303 | Upstream files, modified for the first time. Static `setErrorFeedback(popups, banner)` (info log line on a change), `errorPopupsEnabled()` (true without an instance and before the first push), `createErrorBanner(message, warning)` (emits `errorBannerCreated` only while the banner switch is on; info log line either way); for QML `Q_INVOKABLE bannerInsteadOfPopUp(message, warning)`: false while the pop-ups are on (the caller opens its pop-up), otherwise `createErrorBanner()` and true. Static `setUnavailableBanners(show)` (info log line on a change) and `createUnavailableBanner(message, warning)`: `createNotification()`, so `notificationCreated`, while the switch is on, otherwise only an info log line, and nothing without an instance; for QML `Q_INVOKABLE showUnavailableBanner(message, warning)`, which forwards to it. `m_errorPopups` / `m_errorBanner` / `m_unavailableBanners` start true: upstream's behaviour until `main.cpp` pushes the stored settings. |
| `src/main.cpp` | 299 | The madalone copyright line the file lacked. Pushes the two error switches into `Notification::setErrorFeedback` and "Show offline banners" into `Notification::setUnavailableBanners`, before the UI loads and on `showErrorPopupsChanged` / `showErrorBannerChanged` / `showUnavailableBannersChanged` (Config's NOTIFY signals don't fire at start-up). |
| `src/ui/entity/entityController.cpp` | 1311 | `refuseUnavailableEntity` (an activity's button mapping to an unavailable entity): `Notification::createUnavailableBanner` instead of `createNotification`, with a 1-line madalone comment above the existing `//:` translator comment; the command is still refused, and the "%1 is unavailable" toast shows only while "Show offline banners" is on. `handleCommandFailure`, after the wake-up resend decision, the `voice_start` hand-off, the key-repeat drop and the entity-name lookup, before `switch (code)`: with the pop-ups off, remove the pending command and show the error banner with the pop-up's text, neutral for 408 / 503 ("%1 is not responding"), a warning for any other code ("%1 is not responding. Error code: %2"). No "Try again": the next press sends the command again. |
| `src/ui/uiController.cpp` | 975 | `onIntegrationError`: with the pop-ups off, a warning error banner with the pop-up's message ("Error while connecting to %1, with id %2") instead of the "%1 error" notification; still nothing during the onboarding. |
| `src/qml/components/Notification.qml` | 107 | Upstream file, modified for the first time. The timer runs for `displayMs` (was a fixed 4000); upstream's handler is now `show(message, warning, durationMs)`; `onNotificationCreated` passes `Config.otherBannerSec`, the new `onErrorBannerCreated` passes `Config.errorBannerSec`. It filters nothing: whether a toast is created at all is decided in C++ (`Notification`). |
| `src/qml/components/entities/Base.qml` | 614 | Upstream file, modified for the first time: the madalone copyright line, and its 3 "%1 is unavailable" calls go through `ui.notification.showUnavailableBanner()` instead of `ui.createNotification()`, each with a 1-line madalone comment above the existing `//:` translator comment. Two are in `handleActivityOpen()` (an activity that is on but unavailable, at once or after the readiness check), one in `commandAllowed()` (every other tile, by touch and with the keypad, on a page and in a group). The text, its translation context and the refusal are unchanged. |
| `src/qml/components/TouchSlider{Volume,Seek,Position,Brightness}.qml` | 290 / 305 / 289 / 289 | Before upstream's untouched "Touch slider is not available." block: `ui.notification.bannerInsteadOfPopUp()` with "%1 is unavailable" (`qsTranslate("Base", …)`, the tiles' translated text); with the pop-ups off it shows the error banner and the pop-up block is skipped, once until the entity is available again, like the pop-up. Being the error banner, it follows "Show a banner", not "Show offline banners". |
| `src/qml/settings/settings/Ui.qml` | 313 | The Messages section as the last item (`id: messagesSection`, `navUpTarget: mediaSourceButtonSwitch`); `mediaSourceButtonSwitch` gets `KeyNavigation.down: messagesSection.firstFocusItem`, and its row shows its divider again. |
| `src/qml/settings/settings/userinterface/MessagesSection.qml` (new) | 186 | The section: the "Messages" heading and five setting rows (`errorPopupsSwitch`, `errorBannerSwitch`, `errorBannerSlider`, `unavailableBannersSwitch`, `otherBannerSlider`). "Show a banner" shows while the pop-ups are off and "Error banner duration" while the banner is on as well; the last two rows always show. A d-pad chain that follows what is visible (`firstFocusItem` = `errorPopupsSwitch`, `lastFocusItem` = always `otherBannerSlider`, `navUpTarget`, `navDownTarget`); one divider below the last of the error rows, one below the unavailable-devices switch, none below the last row; with the keypad, the focused control's whole row is scrolled into view (`settingsPage.ensureVisible`). |
| `resources/qrc/main.qrc` | — | Registers `settings/settings/userinterface/MessagesSection.qml`. |
| `resources/translations/en_US.ts` | — | lupdate (pinned 5.15.19 toolchain): the new context `MessagesSection` (10 strings with their `//:` comments), plus new and moved locations of existing messages; the 13 other `.ts` files untouched (ADR 0006). |
| `test/hardware/mock_core_api.{h,cpp}` | 150 / 397 | `Api::entityCommand` stub: records the call and returns, once, the request id a test set with `MockCoreRecorder::setNextEntityCommandId()`, else -1 (production's "not connected", which `EntityController` reports at once as a 503); `entityCommandCallCount()`, `lastEntityCommandEntityId()`, `lastEntityCommandName()`. |
| `test/hardware/entityController_test/test_entityController.cpp` | 950 | Cases 9–23, with the real `Notification` linked: the default pop-up; with the pop-ups off the neutral banner, nothing with the banner off as well, and the second press sent at once; the banner's text and colour per code (408 / 503 neutral, a refused command a warning); `voice_start`, key repeats, the retrying around a wakeup and "Try again" unchanged; `Notification`'s switch logic and its QML entry point `bannerInsteadOfPopUp()`. Cases 20–23: a button mapping to an unavailable entity is refused with the "%1 is unavailable" banner; with "Show offline banners" off it is refused with nothing shown (an info line), while other banners such as "Could not change the entity state" still show; while waking up it is sent with no banner; and `Notification`'s offline switch with its `Q_INVOKABLE showUnavailableBanner()`. `CategoryLog` records the `uc.ui.notification` lines (an unchanged switch value logs nothing). |
| `test/qml/MockConfig.h` | 103 | The five Messages properties (`showUnavailableBanners` among them): production's defaults, signals only on a change, both durations clamped to 1–30. |
| `test/qml/tst_qml_main.cpp` | 460 | `MockNotification` for `ui.notification`: `bannerInsteadOfPopUp()` recorded and answered from a mock-only `popUpsOn` switch, `showUnavailableBanner()` only recorded (production decides in C++ whether it becomes a banner), drivers for `notificationCreated` / `errorBannerCreated`. |
| `test/qml/tst_messages_section.qml` (new) | 546 | `MessagesSection.qml`: the rows each switch combination shows (the unavailable-devices switch and the other banner duration always), the dividers, the keypad chain through the visible rows and its ends (the last control is always the other banner duration), the chain after a switch toggled while focused, OK on the three switches, the two sliders (keys, tap), the row reveal (keypad only, controls of the section only). |
| `test/qml/tst_notification_banner.qml` (new) | 250 | `Notification.qml`: message and colour of both kinds, the defaults (4 s and 5 s), each kind closing after its own duration, a banner shown whatever "Show offline banners" says (applied in C++) and left alone when the switch changes, a banner replacing another (the newer one's duration). |
| `test/qml/tst_messages_reveal_order.qml` (new) | 287 | The keypad row reveal against UC's real `Settings.Page` (`ButtonNavigation` declared before a Flickable with `Behavior on contentY`), the page created through an asynchronous Loader while another item owns the input, as in the app: walking DOWN and UP through the section (every row shown, and the defaults), each focused row lies wholly in view once the scroll settles; the section's focus handler must run before `ButtonNavigation`'s, or the test fails instead of passing without the race. A synchronous reveal fails all four walks. |
| `CHANGELOG.md`, `README.md`, `docs/CUSTOM_FILES.md`, `docs/UPSTREAM_MERGE.md` | — | v1.6.3 entry; the feature bullet; this section and the refreshed `main.cpp` / `config` rows; the conflict-surface rows, the spec divergence and the Messages check of the validation checklist. |

---

## v1.6.2: Wipe speed (Tap and Chaos screen wipes), Animation length (screen-off styles)

Version 1.6.2 in `remote-ui.pro` and `deploy/release.json`; this section and the two below it are v1.6.2.

**Wipe speed.** The Tap effects and Chaos events "Screen wipe" each get a "Wipe speed" slider (50-600 %, default 100 =
the speed at the default Trail speed). A wipe streak moves at the pace it was spawned with, one cell at a time, at most
3 cells per tick; at 100 % and the default Trail speed it moves and lives exactly as the full-screen wipe below. It
no longer follows "Trail speed". **Animation length.** The drawn
screen-off styles get an "Animation length" slider (300-4500 ms, default 800), shortened at run time so the animation
still ends before the switch-off (`ScreenOffSync::fitLeadMs`); skipped below 300 ms. Design, tests and results:
[SCREENSAVER-IMPLEMENTATION.md](../SCREENSAVER-IMPLEMENTATION.md), section "2026-11-03 Session 2".

| File | Lines | Change |
|------|-------|--------|
| `src/ui/glitchengine.{h,cpp}` | 228 / 462 | `GlitchTrail::pace` / `paceAcc`; `WIPE_SPEED_MIN/MAX/DEFAULT`, `WIPE_PACE_PER_CELL` (+ `static_assert`); `advanceTrails()` steps wipe streaks at their own pace, one cell at a time; `spawnWipe(…, speedPct)` stores the pace, lines up the first move with the shared clock and sets the lifetime from the pace; the Chaos Wipe speed. |
| `src/ui/rainsimulation.{h,cpp}` | 443 / 735 | The tap Wipe speed (clamped setter), the chaos one forwarded to `GlitchEngine`; `tapWipe()` passes the tap speed. |
| `src/ui/matrixrain.h` | 611 | `tapWipeSpeed` and `glitchChaosWipeSpeed` Q_PROPERTYs. |
| `src/ui/matrixrain/bindinghelper.cpp` | 203 | Both speeds bound to `ScreensaverConfig` (initial sync + live connect). |
| `src/ui/matrixrain/layerpipeline.cpp` | 811 | `syncLayerConfig` forwards both speeds to the mid layer (where wipes run with Rain layers on). |
| `src/ui/screensaverconfig.{h,cpp}` | 324 / 310 | `tapWipeSpeed`, `glitchChaosWipeSpeed`, `screenOffEffectLengthMs` (+ `resetDefaults` emits). |
| `src/hardware/screenOffSync.{h,cpp}` | 88 / 148 | `fitLeadMs()`; the dim-phase comment corrected (a timeout of 0 behaves like 3 s, not "never"). |
| `src/qml/components/ChargingScreen.qml` | 908 | The shared length from the setting, fitted; the 300 ms skip in `_scheduleScreenOff()`; `screenOffAnim.duration` set from the fitted length; the fixed `screenOffFallbackLeadMs` removed. Pre-release review: no cancel on a charger change, a cancel on any exit from the dim phase except the switch-off, a delayed start that outlived its dim phase is skipped. |
| `src/qml/main.qml` | 1207 | Suspend counts as display-off for the screensaver, like Low_power (pre-release review). |
| `src/qml/settings/settings/Power.qml` | 483 | The "Animation length" row under Style (hidden for "Theme", dimmed with its siblings) and its key links. |
| `src/qml/settings/settings/chargingscreen/TapSection.qml` | 379 | The "Wipe speed" row under "Screen wipe" and its key links. |
| `src/qml/settings/settings/chargingscreen/ChaosSection.qml` | 305 | The same for the Chaos "Screen wipe". |
| `test/matrixrain/test_matrixrain.cpp` | 4772 | 26 new rows (234 → 260): pace, lifetime, single steps, message guard at full speed, mid-flight change, random sequence, plumbing, the chaos speed, the edge column at 500-600 %; fast and slow wipes in `layerOcclusionEmitWithinCount`. |
| `test/hardware/screenoff_test/test_screenOffSync.cpp` | 237 | 12 new rows (25 → 37) for `fitLeadMs`. |
| `test/qml/MockScreensaverConfig.h`, `test/qml/tst_wipe_speed_rows.qml` (new) | 813 / 129 | The two speeds in the mock; the keypad chain through both new rows (QML 212 → 219). |

## v1.6.2: full-screen wipe, screen-off timing, a d-pad direction across a wake

**Wipe.** Both "Screen wipe" effects (tap, Chaos) now sweep edge to edge over the full height (`GlitchEngine::spawnWipe`),
and glitch trails no longer scramble message cells. **Screen-off timing.** The new `ScreenOffSync` knows when the core's
dim phase began and how short it can be, the screensaver starts its animation so it ends just before the earliest
switch-off, and the display goes off when it ends (`set_power_mode LOW_POWER`, only from Idle, only with no input during
the animation); the wall-clock poller and the dim-phase measurement are gone. **Direction.** A d-pad (or remembered)
direction no longer turns into Auto-rotate after a wake. Causes, the measured core schedule, tests and simulator
results: [SCREENSAVER-IMPLEMENTATION.md](../SCREENSAVER-IMPLEMENTATION.md), section "2026-11-03 Session".

| File | Lines | Change |
|------|-------|--------|
| `src/hardware/screenOffSync.h` (new) | 82 | `ScreenOffSync`: the dim-phase rule (`dimPhaseMinMsFor`), `msSinceIdle`, `startDelayMs`, `markEffectStart`, `requestDisplayOff`; QML singleton `ScreenOffSync 1.0`. |
| `src/hardware/screenOffSync.cpp` (new) | 141 | Idle entry on a monotonic timer, the input veto, the LOW_POWER request and its info log lines. |
| `src/hardware/hardwareController.{h,cpp}` | 64 / 119 | Builds `ScreenOffSync` next to the phantom-wake suppressor, connects Power and the touchbar, registers the QML singleton. |
| `src/main.cpp` | 283 | `ScreenOffSync` input (keys, touch, entity commands) and the display-off timeout from `Config`. |
| `src/qml/components/ChargingScreen.qml` | 891 | `_scheduleScreenOff()` (deferred on Idle), `screenOffEndTimer` + `_onScreenOffEffectEnd()`, the cancel on a wake during the animation, `_resetScreenOffState()`; the fallback poller, `countdownStartTime`, `_openedViaIdleTimer`, `idleEnteredAtMs` and the measurement removed. |
| `src/qml/main.qml` | 1205 | The `_nextOpenViaIdleTimer` plumbing removed (only the poller used it). |
| `src/ui/screensaverconfig.{h,cpp}` | 317 / 307 | `measuredDimPhaseMs` removed; the screen-off style comment corrected. |
| `src/ui/glitchengine.{h,cpp}` | 205 / 430 | `spawnWipe()` (shared by both wipes: every row, from the start edge, a lifetime that crosses the grid, an evenly spaced subset near the cap); `advanceTrails()` takes the message state and skips message and subliminal cells. |
| `src/ui/rainsimulation.cpp` | 735 | `tapWipe()` uses `spawnWipe()`; `advanceTrails()` gets `&m_message`. |
| `src/ui/matrixrain.cpp` | 749 | `setDisplayOff(false)` and `setGravityMode(true)` don't start auto-rotation during a d-pad override. |
| `src/qml/components/themes/MatrixTheme.qml` | 134 | `interactiveInput()`: C++ first, then `localGravity`; "restore" goes back to the Auto-rotate setting. |
| `test/matrixrain/test_matrixrain.cpp` | 4413 | 11 new rows (223 → 234): wipes, message cells, the d-pad direction across a wake; a "wipes in flight" row in `layerOcclusionEmitWithinCount`. |
| `test/hardware/screenoff_test/` (new) | 183 | `ScreenOffSync` unit tests (25), mock core; in `test/hardware/hardware_test.pro` and the CI hardware job. |
| `remote-ui.pro`, `.github/workflows/tidy.yml`, `.github/workflows/test.yml` | — | List `screenOffSync`; run `test_screenOffSync`. |

## v1.6.2: Matrix rain in every column and row; Rain layers hide the rain behind them

**Lanes.** A cardinal stream's lane is its column (down/up rain) or row (left/right rain). Since v1.2.0 `initStreams`
put stream i on lane `i % lanes` for good, so with fewer streams than lanes the rest never rained. Now a stream keeps
a lane of a golden-ratio walk when there is at least one stream per lane, and otherwise every respawn takes the next
lane of the walk.

**Occlusion.** With Rain layers on, a lit near trail character hides the mid and far characters (mid residual glow
included) whose ink centre lies in its ink box, and a lit mid trail character hides the far ones. It is CPU culling:
the count pass marks the occluders, the render pass skips the hidden characters. Rain layers off, the single-layer
path, the material and the one draw call are unchanged. Rule, tests and measurements:
[SCREENSAVER-IMPLEMENTATION.md](../SCREENSAVER-IMPLEMENTATION.md), section "2026-11-02 Session".

| File | Lines | Change |
|------|-------|--------|
| `src/ui/rainsimulation.h` | 432 | `StreamState::ordinal`, `m_spreadCursor`, `m_atlasColorVariants`; the `spawnStream` and `m_gravitySpawnRow` comments. |
| `src/ui/rainsimulation.cpp` | 746 | `goldenLane()`, `goldenHue()`; the lane in `spawnStream`; `initStreams` drops the `i % cols` / `i % rows` layout, restarts the walk and logs `lanes:`. |
| `src/ui/matrixrain/layerocclusion.h` (new) | 141 | `LayerOcclusion`: per-grid facts and occluder masks (4 bits per cell: width class × Color-layers shift); `OCCLUDER_MIN_TRAIL_BRIGHTNESS` (0.30, overridable at build time with `MATRIX_OCCLUDER_MIN_TRAIL_BRIGHTNESS`); `LAYER_FAR_BAND_SHIFT` (0.35). |
| `src/ui/matrixrain/layerocclusion.cpp` (new) | 136 | `configure` (the only allocation), `matches`, `beginFrame`, `isHidden` / `isCellHidden`, `levelThreshold`. |
| `src/ui/matrixrain/layerpipeline.h` | 272 | `countVisibleQuads(glowFade, sortScratch)`; `m_occlusion`, the θ test hook and per-grid drawn / hidden counters; the thread contract; `friend class MatrixRainTest` (test builds only). |
| `src/ui/matrixrain/layerpipeline.cpp` | 809 | `trailLook()` and `trailUvIndex()`, shared by count and render; the count marks the occluders near first and hides nothing over the quad cap; the trail and residual renderers skip hidden characters after the claim; two INFO lines. |
| `src/ui/glyphatlas.h` | 119 | `inkSize(halfWidth)`, `isHalfWidth(glyph)`, `blankGlyph()`. |
| `src/ui/glyphatlas.cpp` | 361 | `GRID_STEP_RATIO` and `MESSAGE_STEP_RATIO` at file scope; `setInkMetrics()`, called from `build()` and `buildMetricsOnly()`: ink sizes, a width class per glyph, the blank glyph. |
| `src/ui/matrixrain.cpp` | 746 | Passes `m_sortOrder` to `countVisibleQuads`. |
| `test/matrixrain/test_matrixrain.cpp` | 4156 | 117 new rows (106 → 223): 95 for the lanes, 22 for the occlusion; `metricsMatchBuild` and `metricsMatchBuildRainbow` also compare the ink metrics. |
| `remote-ui.pro`, `test/matrixrain/matrixrain_test.pro`, `test/matrixrain/CMakeLists.txt`, `test/integration/matrixrain_integration_test.pro`, `test/matrixrain_preview/matrixrain_preview.pro`, `.github/workflows/tidy.yml` | — | List `layerocclusion.{h,cpp}` next to `layerpipeline`. |
| `CHANGELOG.md`, `SCREENSAVER-IMPLEMENTATION.md`, `SCREENSAVER-README.md`, `README.md`, `ENGINEERING_LOG.md` | — | v1.6.2 entry; the 2026-11-02 Session section and the stale passages it corrects (density, the Rain layers grid table, the 0.35 shift); the Rain layers description; the test count and the list of helper classes; the v1.4.36 claim about the 0.35 shift. |

---

## v1.6.1: Qt 5.15.19 device toolchain; diagnostic log lines at info

**Toolchain.** The device build moves from `unfoldedcircle/r2-toolchain-qt-5.15.8-static` (Docker Hub tag 0.6.0, 2023)
to `unfoldedcircle/r2-toolchain-qt-5.15.19-static` (tag 1.0.0, 2026-09-23), the image upstream builds with, still
pinned by digest. Same compiler (GCC 10.3.1), entrypoint, Qt features and Qt modules; the binary needs the same shared
libraries and the same GLIBC / GLIBCXX versions as v1.6.0's.

| File | Change |
|------|--------|
| `.github/workflows/build.yml` | `build-image` pinned to the 5.15.19 digest. |
| `BUILD.md`, `README.md`, `SCREENSAVER-README.md`, `SCREENSAVER-IMPLEMENTATION.md` | Build commands use the new pinned image. BUILD.md also names the `1.0.0` tag, every file the digest appears in, and the `build/linux-arm64/release-static/` folder to wipe after a toolchain change. |
| `docs/UPSTREAM_MERGE.md` | CI row: 5.15.19 toolchain. |
| `sbom.cdx.json` | Qt static component 5.15.8 → 5.15.19. |

**Log levels.** Our diagnostic lines go from warning to info (upstream ADR 0013: info explains the app's behaviour,
warning reports a fault). Firmware 2.12.0, the minimum for v1.6.0, keeps info lines; read them with
`/api/system/logs?s=custom-ui&p=7`. Lines that report a failure stay warnings.

| File | Change |
|------|--------|
| `src/core/core.cpp` | `[M1 REST]` request and success lines (POST, POST 201, DELETE, DELETE ok, GET, GET 200) at info. The four failure lines (token unreadable, POST / DELETE / GET error) stay warnings. |
| `src/hardware/phantomWakeSuppressor.cpp` | armed, cancelled, phantom wake → forced LOW_POWER and skipping grace at info; force-back failed stays a warning. |
| `src/hardware/activitySessionKeeper.cpp` | Orphan clean-up count at info; the three REST failure lines stay warnings. |
| `src/ui/soundEffects.cpp` | Back on upstream's category `uc.ui` (the v1.4.41 move to `uc.core` was a firmware 2.9.x workaround). Audio device, volume, enabled and chime change at info, so upstream's three lines differ from upstream only in level (debug → info); the missing-file lines stay warnings. |
| `README.md`, `STYLE_GUIDE.md`, `SCREENSAVER-IMPLEMENTATION.md` | Log queries add `&p=7`; the Logdy note points to `/api/system/logs?s=custom-ui`. |

Also: `SECURITY.md` sends security reports about the fork to GitHub's private vulnerability reporting, now enabled on
the repository. Version 1.6.1 in `remote-ui.pro` and `deploy/release.json`.

---

## v1.6.0: upstream v0.84.0 merge — the fork on UC's current UI

Merge commit `94c4006`. Upstream rewrote its history at v0.74.5; the merge used a temporary graft (see
[UPSTREAM_MERGE.md](UPSTREAM_MERGE.md)). The exact list of upstream files we modify is
`git diff --name-status refs/upstream-public/v0.84.0 HEAD`: 63 modified and 3 removed at v1.6.0 (67 modified since
v1.6.3; UPSTREAM_MERGE.md has the current count and groups them by area). This section supersedes the rows
elsewhere in this file, above and below, that point at `src/hardware/{power,wifi,battery}`, `ImageLoader.qml`,
`BaseDetail.qml` / `BaseTitle.qml` / `Activity.qml`, `BatteryStatusChip.qml`, `ReconnectingHUD.qml` and the
media-image re-download fix.

### New custom files

| File | Purpose |
|------|---------|
| `src/qml/components/ChipPicker.qml` | Shared chip grid, text chips or colour swatches: LEFT/RIGHT step the value, a tap picks, the ring sits on the grid; `multiple` mode for toggles. Used by the Screensaver settings, Sound (dock chime) and Power (screen-off style). |
| `src/ui/devDockToggle.{h,cpp}` | DEV only: application event filter, F12 toggles `Battery::setPowerSupply` (fake dock). Replaces the F12 filter we had in `inputController.cpp`. |
| `test/qml/tst_chip_picker.qml` | 10 cases for `ChipPicker`. |
| `test/qml/tst_wifi_diagnostics.qml` | 18 cases for the WiFi diagnostics sheet. |

### Moved with upstream (`src/hardware/` → `src/system/`)

| File | Our delta now |
|------|---------------|
| `src/system/power.{h,cpp}` | None: upstream's own code. Our v1.5.3 port of `42f9888` is upstream's, and upstream's early return for an unchanged power mode is adopted. |
| `src/system/wifi.{h,cpp}` | W1 (WoWLAN toggle shown), W2 link fields, W4 `reassociate()`, W6 30 s poll, W13 diagnostics, re-applied on upstream's rewritten file. W5 and W9 dropped: upstream fixed both causes. |
| `src/system/battery.h` | `instance()` accessor only. |

### Removed custom files

| File | Why |
|------|-----|
| `src/qml/components/overlays/BatteryStatusChip.qml`, `test/qml/tst_battery_status_chip.qml` | UC's `TitleStatus.qml` draws the battery on entity screens ("Show battery indicator everywhere"). |
| `src/qml/components/overlays/ReconnectingHUD.qml`, `test/qml/tst_reconnecting_hud.qml` | Wake-replay HUD dropped (owner's choice): UC's own retry indicators. |
| `test/qml/tst_cycle_option.qml` | Tested a copy of `cycleOption()`, which `ChipPicker` replaced. |

### Upstream files back to upstream's version

| File | Dropped delta |
|------|---------------|
| `src/qml/MainContainer.qml` | Our 500 ms "retry takeControl" timer: it took the buttons from a screensaver that had opened first. |
| `src/qml/components/entities/BaseDetail.qml`, `BaseTitle.qml`, `activity/deviceclass/Activity.qml` | Mod 3 title row: lives in upstream's `entities/TitleStatus.qml` now (our three status mirrors and the WiFi chip). |
| `src/qml/components/entities/media_player/ImageLoader.qml`, `TouchSlider.qml`, `VoiceOverlay.qml` | Taken verbatim. |

### Reshaped deltas

| File | v1.6.0 delta |
|------|--------------|
| `src/ui/entity/entityController.{h,cpp}` | Mod 5 hook in `connectLazySignals()`: only players a screen asked for (since 0.74 every configured entity is loaded at start-up). `entityCommandIssued` emitted before the pending-command path. `LOW_POWER` in upstream's wake flag. |
| `src/ui/entity/mediaPlayer.{h,cpp}` | `hide_volume_overlay` kept. Browse-thumbnail preview (v1.4.9) re-implemented on the 0.74 artwork pipeline: `setPreviewImage()`, preview request id, placeholder guard. The v1.4.6 cancel filters and the re-download fix are dropped. |
| `src/qml/components/entities/media_player/MediaBrowser.qml` | Upstream plus our null guard, inline spinner, volume guard, MUTE / STOP / NEXT / PREV / CHANNEL keys (with upstream's keyboard guard) and the thumbnail hand-over after `playMedia`. |
| `src/qml/components/ChargingScreen.qml`, `src/qml/main.qml` | `hostContainer` input guard (help-overlay pattern), bound in `main.qml`; the HUD is gone from `main.qml`. |
| `src/core/core.{h,cpp}`, `src/config/config.{h,cpp}`, `src/main.cpp` | REST helpers and inhibitor calls kept. The Phase-0 auth probe (it logged the PIN), our WebSocket keep-alive and `migrateLegacySettings()` removed. `DevDockToggle` installed in DEV. |
| `src/ui/inputController.{h,cpp}` | `touchDetected` only (v1.6.5 adds `dropPendingKeys()`, see above). |
| `src/qml/settings/settings/{Power,Sound,Ui}.qml` | Our settings as `Components.SettingRow`s on UC's design system; chip grids via `ChipPicker`; `initialFocusItem` / `scrollTarget`. |
| `src/qml/settings/settings/ChargingScreen.qml`, `chargingscreen/*.qml` | Restyled: setting rows, type roles, colour tokens, `ChipPicker`; opens on the theme picker; `settingsSection` row reveal for the keypad. |
| `src/qml/settings/settings/WifiInfo.qml`, `WifiDiagnostics.qml` | Upstream's sheet plus Reconnect / Diagnostics; Diagnostics restyled as a sheet holding the W2 link rows. |
| `src/qml/components/themes/Palettes.qml` | Swatch lists of the screensaver settings. |
| `tools/design-check-allow.txt` | The screensaver artwork (themes, Palettes, clock / gradient / screen-off overlays, the screensaver popup). |
| `test/qml/tst_qml_main.cpp`, `MockScreensaverConfig.h`, `MockWifi.h` | Mocks for UC's colour tokens, type roles, input controller and keyboard (since v1.6.5 the input controller is the real one, see above); W2 / W13 WiFi properties. |
| `test/ui/test_entity_controller.cpp` (upstream test) | 4 browse-preview cases. |
| `CONTRIBUTING.md`, `resources/icons/icon-fallback.json` | Fork docs (CONTRIBUTING keeps the fork's text, with its "Local setup" section for the pre-commit hook); one icon fallback added (`wave-pulse` → `wave-square`). |
| `.github/workflows/test.yml` | Job "Upstream unit tests (CMake)". |
| `deploy/release.json` | Version 1.6.0; `requirements.firmware_version: ">=2.12.0"` (the top-level `firmware_version` of earlier releases is not where the install reads it, so it was never checked); short description instead of the per-release history; `home_page`. |

---

## v1.5.4: GitHub release bundle ships every config file; release verification fixed

Release infrastructure only. The app code is the same as v1.5.3.

| File | v1.5.4 change |
|------|---------------|
| `.github/workflows/build.yml` | "Stage install bundle" copies every file of `deploy/config/` instead of `charging_screen.json` + the font by name. The 16 .wav files had been missing from every GitHub bundle since v1.4.41. The step now fails on a sub-directory there (the firmware rejects those) or on a count mismatch. |
| `scripts/verify-release.sh` | The GPG check uses gpg's exit status (`PIPESTATUS[0]`), not tee's, so a failed or impossible verification ("No public key") is no longer reported as valid. |
| `BUILD.md` | Local release cross-compile passes `UC_BUILD_VERSION` as a qmake argument. On Windows, git rejects the bind-mounted repo, so the version would otherwise be empty. |

---

## v1.5.3: five backports from upstream v0.83.0 / v0.84.0 (firmware 2.12.0)

Single upstream commits, not a merge. The base stays v0.73.5. A full merge of v0.84.0 dry-runs at 54 conflicting files; see ENGINEERING_LOG v1.5.3.

| File | v1.5.3 change |
|------|---------------|
| `src/qml/components/StatusBar.qml` | `70f214a`: the connecting-indicator animation runs on `integrationLoadingIndicator.show` instead of the unqualified `show`, which resolved to `ApplicationWindow.show()`, so the animation ran forever. |
| `src/hardware/power.{h,cpp}` | Port of `42f9888`: `windowShown` Q_PROPERTY + `windowShownChanged`, `displayOnIn()`, ctor flag `hideWindowWhenDisplayOff`, private `setPowerMode()`, `m_powerMode` initialised to `Normal`. **Divergence:** no early return on an unchanged mode, so `powerModeChanged` keeps its pre-v1.5.3 emit-always contract. |
| `src/hardware/hardwareController.cpp` | `42f9888`: `Power` is constructed with `platformName() == "eglfs"`. |
| `src/qml/main.qml` | `42f9888`: `visible: Power.windowShown`. The two visibility branches of `onPowerModeChanged` are removed; our idle-screensaver timer restart is kept. `d476300`: both containers handle `Loader.Error`. |
| `src/ui/entity/entityController.cpp` | `d476300`: null guards in `setEntityName` / `setEntityIcon`. |
| `src/main.cpp` | `1fd6bcc`: the SIGTERM handler writes to a socket pair read by a `QSocketNotifier` on the main thread, instead of calling `quit()` from the handler. |
| `resources/qrc/keyboard.qrc`, `src/qml/keyboard/layouts/{es_ES,fi_FI,fr_FR,hu_HU,it_IT,no_NO,pl_PL,pt_PT,sv_SE}/` | `b11a67d`: nine keyboard layouts registered and rewritten; `no_NO` is new. |
| `test/hardware/power_test/` (custom, new) | Unit tests for `windowShown`: 13 cases, adapted from upstream's CMake test to our stub `core::Api`. |
| `test/hardware/entityController_test/test_entityController.cpp`, `test/hardware/mock_core_api.cpp`, `test/hardware/hardware_test.pro`, `.github/workflows/test.yml` | +2 null-entity cases, `getPowerMode` / `systemCommand` stubs, the `power_test` subdir, and its CI step. |

---

## v1.5.2: upstream v0.73.5 merge — reshapes the v1.4.19 wake-trigger delta

Upstream v0.73.5 (commit `3b46959`, one commit) refactors standby-detection-for-command-retry in `EntityController::onPowerModeChanged`: the `m_previousPowerMode` enum tracker becomes a `m_wasSuspended` bool, with early-return-on-sleep + a new `m_wasSuspended && !m_resumeWindow` debounce. Merged Option-B-style.

| File | v1.5.2 change |
|------|---------------|
| `src/ui/entity/entityController.h` | Header **auto-merged** — `core::PowerEnums::PowerMode m_previousPowerMode` → `bool m_wasSuspended` (our side never touched this member, so git took upstream's swap). Added a one-line comment noting it is also set on `LOW_POWER` (our v1.4.19 broadening). Mod 5 signals + v1.4.10 `onEntityAdded` slot untouched. |
| `src/ui/entity/entityController.cpp` | `onPowerModeChanged` conflict resolved Option-B: adopt upstream's flag + `!m_resumeWindow` debounce + early-return shape, but **broaden the flag-set condition to `SUSPEND \|\| LOW_POWER`** — preserving the v1.4.19 wake-trigger fix (UCR3 sleeps via `LOW_POWER`, never `SUSPEND`; upstream's `SUSPEND`-only form would silently disable the resume window + Wake-replay HUD). The `\|\| LOW_POWER` is the sole intentional divergence, kept on upstream's variable name per rule #10. The old `m_previousPowerMode` member (3 refs, all in this function) is gone. |

**Behavior delta:** the new debounce stops a 2nd wake inside the 2 s window from re-arming the timer (vs our prior unconditional re-arm); the bool flag now survives an intermediate `IDLE` (a `LOW_POWER → IDLE → NORMAL` path now arms — the old enum tracker didn't). Dependent mods (Wake-replay HUD, Mod 5, Mod 6) unaffected — `resumeWindow` Q_PROPERTY + signal preserved.

---

## v1.5.0: upstream v0.73.4 merge — reshapes v1.4.8 / v1.4.10 / v1.4.11 deltas

Upstream v0.73.4 (commit `3582f92`) shipped fixes for three user-reported bugs ([#781](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/781), [#778](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/778), [#747](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/747)) plus a rewrite of the pending-command retry path (foundation for [#783](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/783)). Merged Option-B-style: take upstream's public API, keep our supplemental edits. Net effect on this manifest:

| File | v1.5.0 change |
|------|---------------|
| `src/ui/entity/entityController.h` | **v1.4.11's `clearEntitiesDeferred();` slot declaration removed** — obsoleted by upstream's no-clear posture (see cpp row). v1.4.10's `onEntityAdded` slot decl + our Mod 5 signals (`mediaPlayerStateChanged` / `entityCommandIssued`) preserved. Inherits upstream's `pendingCommand` struct rename: `repeatCount → attemptCount` + new `requestId = -1` field. Copyright line: v1.4.11's attribution replaced with a v1.5.0 obsolescence note. |
| `src/ui/entity/entityController.cpp` | **v1.4.11's `clearEntitiesDeferred()` helper (~10 lines) + its 2 call sites in `onCoreConnected` / `onCoreDisconnected` removed.** Upstream stopped clearing `m_entities` across core reconnects (the fix for #781's wake-from-sleep symptom) — the leak our helper plugged cannot occur if the map is never cleared. v1.4.10's `onEntityAdded` slot + `entityAdded` wire-up + late-fetch backstop preserved verbatim (verified upstream still ships `core::Api::entityAdded` as orphan signal — our connect at `entityController.cpp:159` is still the only consumer). v1.4.14 Mod 5 wires + v1.4.19 wake-trigger expansion preserved verbatim. New surface: top-of-file gains 3 `#include` (QJsonDocument, QJsonObject, QUuid) + 3 static helpers (`isRepeatingCommand`, `buildCommandKey`, `buildCommandId`) + retry rewrite with per-callback stale-id guards. Our `emit entityCommandIssued(entityId, command)` at top of `onEntityCommand` stitched in cleanly above upstream's reworked body. |
| `src/qml/components/entities/activity/MediaComponent.qml` | **v1.4.10's `ensureEntityLoaded()` helper + `onEntityLoaded` Connections block collapsed to upstream-identical** — upstream now ships the same pattern with two micro-improvements (explicit `entityId !== ""` check + re-set guard on `onEntityLoaded`). v1.4.10 copyright line dropped from this file. **v1.4.8 + v1.4.9 deltas preserved** — `import Config 1.0`, the 4 `visible: Config.show*Button` bindings on shuffle/repeat/browser/source icons, and the `controlsContainerHeight` collapse expression all remain. *(Phase 2a of the merge initially dropped v1.4.8 + v1.4.9 along with v1.4.10 via `git checkout --theirs`; re-applied in commit `a51aaa2` after user-reported regression.)* |
| `src/qml/components/Page.qml` | Auto-merged cleanly. Our v1.4.4 volume-guard `hasFeature(Volume_up_down)` block at lines 361-363 / 381-383 preserved verbatim (upstream's `setMediaComponentEntity` helper additions landed in different lines). |
| `src/qml/components/entities/light/Color.qml` | Upstream-clean — replaces algebraic drag bounds with `constrainToCircle()` clip-after-move. **Fixes #778.** |
| `src/qml/components/entities/climate/deviceclass/Climate.qml` | Upstream-clean — uses `entityObj.temperatureLabel` instead of hardcoded `°`. **Fixes #747.** |
| `src/ui/entity/climate.cpp` | Upstream-clean — Us-vs-Metric mapping flipped (`unitSystem == Us ? FAHRENHEIT : CELSIUS`). **Fixes #747.** |
| `src/ui/entity/light.{cpp,h}` | Upstream-clean — member init defaults + `setColor()` achromatic-hue guard. Defensive UB cleanup. |

**Tests:** 285 cases pass on the merge branch (Keeper 48/48 + Suppressor 33/33 + QML/HUD 204/204 — including `ReconnectingHUD` 6/6 and `BatteryStatusChip` 8/8 directly adjacent to the merge area). Verified via the rebuilt `matrixrain_preview-preview` Docker image which now bakes in test deps (separate `chore/test-deps-in-preview-image` branch, commit `aa979b2`).

**Note on the lupdate side-effects:** upstream's `qsTr("Current %1°")` → `qsTr("Current %1") + entityObj.temperatureLabel` source-string change marks the old form `type="vanished"` and adds the new form as `type="unfinished"` (lupdate's standard carry-over) across all 13 `resources/translations/*.ts` locales. Existing translations preserved; new strings inherit them as starting points pending human review.

---

## v1.4.11: Audit-driven hardening — timer displayOff gate + entity-leak deferred-delete + toolchain digest pin

Three audit-driven fixes from the v1.4.10-baseline codebase audit. **Drift increase: zero** — all three changes touch files already in the modified-upstream / custom-file manifests.

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/ui/entity/entityController.h` | **Further extended by v1.4.11** (in addition to v1.4.10's `onEntityAdded` slot decl). Adds `void clearEntitiesDeferred();` private helper declaration alongside existing `onEntityChanged` / `onEntityAdded` / `onEntityDeleted`. Doc comment notes the per-reconnect leak the helper plugs and the 100 ms defer rationale (matches `onEntityDeleted:520-530` precedent). |
| `src/ui/entity/entityController.cpp` | **Further extended by v1.4.11** (in addition to v1.4.10's `entityAdded` connect + late-load fallback). New `EntityController::clearEntitiesDeferred()` (~10 lines) iterates `m_entities.values()`, captures pointers by value into a lambda, schedules `deleteLater()` on each via `QTimer::singleShot(100, this, ...)`, then `m_entities.clear()`. Both `onCoreConnected()` and `onCoreDisconnected()` updated to call the helper instead of bare `m_entities.clear()`. Plain clear was the bug — entity QObjects are children of `EntityController` so they survive the map clear with stale signal connections; over long uptime with flaky network, every reconnect leaked N entity QObjects + their slot wirings. `this` as the timer's context object auto-cancels the lambda if the controller dies first (children would die via Qt parent-child destruction anyway). No other behavior changes; v1.4.10's `onEntityAdded` and `onEntityChanged` backstop preserved verbatim. |

### Custom Files (further modified)
| File | Modification |
|------|-------------|
| `src/ui/matrixrain.h` | Adds two private helper declarations (`void startTimerAtSpeed()` and `void startTimerAt(int intervalMs)`) just above `QTimer m_timer;` member. Block comment notes the AP-UC-08 (§7.5 — zero CPU/GPU when screen off) rationale and that the only direct `m_timer.start()` left is `setDisplayOff(false)`'s wake path. |
| `src/ui/matrixrain.cpp` | Two helper implementations near `resumeTicks()` (~6 lines each), both early-return on `m_displayOff` then call `m_timer.start(...)` with either the sim-speed-derived interval or a caller-provided one. Replaced 7 direct `m_timer.start(...)` callsites: `updatePaintNode` first-render guard (line 565), `resumeTicks()`, `setSpeed()`, `handleSlowInput(true)` slowdown (uses `startTimerAt(normalInterval * 3)` to preserve the 3× interval), `handleSlowInput(false)` slowdown release, `handleRestoreInput()`, `setRunning(true)`. The `setDisplayOff(false)` wake path at line ~1367 keeps its direct `m_timer.start()` (helper would behave identically since `m_displayOff` was just cleared the previous line — kept as direct call to flag it as the canonical wake path). Existing `if (m_running)` guards at the per-callsite level preserved verbatim — helper adds a second gate, doesn't replace the first. |

### Build / Tooling
| File | Modification |
|------|-------------|
| `BUILD.md` | Toolchain image pinned by digest. Was `unfoldedcircle/r2-toolchain-qt-5.15.8-static:latest`; now `unfoldedcircle/r2-toolchain-qt-5.15.8-static@sha256:d4b1b81b4722586aa1bc9e6fc2d8ccf329872d71d6bbda40a40adb74060d31c6`. Added an inline rotation cookbook (`docker pull` → `docker inspect --format '{{index .RepoDigests 0}}'` → replace digest, commit as `[chore] toolchain:`). `CLAUDE.md:105` still references `:latest` — informational divergence flagged in the v1.4.11 CHANGELOG entry. |

**Intentionally NOT modified:** `setDisplayOff(false)`'s direct `m_timer.start()` call at the wake path — the helper would no-op because `m_displayOff` was just cleared on the previous line, so behavior is identical either way; kept direct as documentation of the canonical wake transition. `CLAUDE.md` toolchain reference — the actual build path uses `BUILD.md`; if the user wants the doc synced, that's a one-line follow-up.

---

## v1.4.10: entity_change apply gap fix — NEW events now populate m_entities

Pre-existing latent upstream bug: `core::Api::entityAdded` signal is emitted by `processEntityChange` for `MsgEventTypes::NEW` events at `core.cpp:2142`, but no consumer was ever connected to it (verified via grep). After an integration uninstall→reinstall cycle, the integration's NEW events re-create entities in the core, the wire delivers them to the firmware, the core-API GET shows the populated state — but `EntityController::onEntityChanged()` then hits the `m_entities.contains(entityId)` early-return at `entityController.cpp:430` for every subsequent CHANGE and silently drops the update. User-visible: blank artwork / stale title / frozen state on the activity card until close+reopen (which works because `Activity.qml`'s `includedEntityItem` delegate calls `EntityController.load(entityId)`).

Three-fix bundle: connect the orphan signal (primary), add a load-fallback in the silent-return path (backstop), and align `MediaComponent.qml` with the load+`entityLoaded` pattern already used by `SensorWidget` / `SelectWidget` / `Activity.qml.includedEntityItem` (defense-in-depth).

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/ui/entity/entityController.h` | **Newly modified by v1.4.10.** Adds `void onEntityAdded(core::Entity entity);` slot declaration in the `public slots:` block alongside existing `onEntityChanged` / `onEntityDeleted`. |
| `src/ui/entity/entityController.cpp` | **Newly modified by v1.4.10.** Three coherent additions: **(1)** ctor `connect()` for `core::Api::entityAdded → EntityController::onEntityAdded` (alongside existing `entityChanged` / `entityDeleted` connects). Closes the orphan-signal hole — NEW events now populate `m_entities` via `addEntityObject` (which is idempotent on already-loaded entities). **(2)** New `EntityController::onEntityAdded(core::Entity entity)` slot — single-line implementation that delegates to `addEntityObject(entity)` with a `qCDebug` breadcrumb. **(3)** `EntityController::onEntityChanged()` early-return at line 430 replaced with `qCWarning` + synchronous `load(entityId)` + return. Defends against integrations emitting CHANGE without prior NEW (spec violation observed in practice) and against reconnect races where `m_entities` was just cleared in `onCoreConnected`. Multiple in-flight loads for the same id are safe — `addEntityObject` short-circuits on the second response. No other changes; no new strings; no behavior drift on the happy path. |
| `src/qml/components/entities/activity/MediaComponent.qml` | **Further extended by v1.4.10** (in addition to v1.4.8 `Config.show*Button` bindings and v1.4.9 `controlsContainerHeight` collapse expression). `Component.onCompleted` and `onEntityIdChanged` refactored into a shared `ensureEntityLoaded()` helper that calls `EntityController.get(entityId)` first, then `EntityController.load(entityId)` if `get` returned null and the id is non-empty. New `Connections { target: EntityController; ignoreUnknownSignals: true; function onEntityLoaded(success, loadedId) }` block re-acquires `entityObj` once the load lands, gated on `loadedId === mediaComponent.entityId` so the single global `entityLoaded` signal doesn't cross-fire across MediaComponent instances. Pattern matches `SensorWidget.qml:38-46` + `SensorWidget.qml:122-134`. Existing `Connections { target: entityObj }` block (state-changed scale animation) preserved verbatim — added the new block as a sibling. |

**Intentionally NOT modified:** `src/core/core.cpp` (the orphan emit at line 2142 is upstream-correct — the consumer was just missing). `src/core/core.h` (`entityAdded` signal declaration is fine as-is). The 5 device-class detail pages (`Tv.qml` / `Set_top_box.qml` / `Streaming_box.qml` / `Receiver.qml` / `Speaker.qml`) — they receive `entityObj` directly from `Activity.qml`'s `loadThirdContainer({entityObj: entity})` push, never look up entities by id, so they were never affected by this gap. `Page.qml` (`get`-only at line 298 is fine for the home-screen activities list — those entities are loaded via the activities-bar pre-load path). `SensorWidget.qml` / `SelectWidget.qml` — already correctly patterned, used as the reference.

---

## v1.4.9: MediaBrowser → Player Widget thumbnail preview handoff + setPreviewImage scheme filter + empty controls-bar auto-collapse

Browse-time thumbnails now render on the player widget immediately after `playMedia()`, bridging the gap before the integration's `Player.GetItem` art response (which often returns nothing useful for unscraped library files, video-source SMB/NFS content, or plugin items — Netflix / Movistar+ / Amazon / Filmin). Pure FW-side; zero ucapi contract change; companion to but independent from Kodi integration-patch `v1.18.13-madalone.2`'s patch 28 broader art-key fallback. Bundled with: the activity-card media-player controls `RowLayout` now auto-collapses when all four v1.4.8 button toggles are off, eliminating the empty 80 px reserved row (no new master toggle — reuses the existing four).

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/qml/components/entities/activity/MediaComponent.qml` | **Further extended by v1.4.9** (in addition to v1.4.8 `visible:` bindings on shuffle / repeat and `Config.show*Button` gate additions on browser / source-picker). `controlsContainerHeight` readonly property (line 50) now evaluates to 0 when all four `Config.show{Shuffle,Repeat,MediaBrowser,MediaSource}Button` are false (even if the component height is ≥ 320 px), so the whole controls `RowLayout` collapses cleanly instead of reserving an empty 80 px row below the progress bar. Flows naturally through the existing `mediaInfoHeight` calc at line 51 (auto-reclaims the space for title / progress block). Single-expression change — no new settings, no new qsTr strings. |
| `src/ui/entity/mediaPlayer.h` | **Newly extended by v1.4.9** (in addition to v1.4.4 `hideVolumeOverlay`). Adds `Q_INVOKABLE void setPreviewImage(const QString &thumbnailUrl)` public declaration alongside existing `playMedia` / `clearPlaylist`; three private additions adjacent to existing `m_mediaImageDownloadTries`: `static bool isKodiDefaultPlaceholder(const QString &url)`, `void applyMediaImageUrl(const QString &newImageUrl, bool isPreview)`, and `bool m_mediaImageIsPreview = false` member. `playMedia()` signature unchanged — no ucapi contract impact. |
| `src/ui/entity/mediaPlayer.cpp` | **Newly extended by v1.4.9** (in addition to the Shared-Infrastructure image-redownload bugfix, the v1.4.4 `hideVolumeOverlay` options ingest, and the v1.4.6 `OperationCanceledError` filters). Five coherent additions: **(1)** `isKodiDefaultPlaceholder(url)` static helper — case-insensitive substring match against 12 canonical Kodi skin default PNG filenames; handles both plain (`DefaultVideo.png`) and URL-encoded (`image%3A%2F%2FDefaultVideo.png%2F`) forms. **(2)** `applyMediaImageUrl(url, isPreview)` private helper — refactors the existing `Media_image_url` attribute case's HTTP/base64 dispatch into a shared path; `Media_image_url` case now calls this with `isPreview=false`. **(3)** `setPreviewImage(url)` public Q_INVOKABLE — whitelists fetchable schemes (`http(s)://`, `data:image/…;base64,…`) and rejects UC3 `icon://` / Kodi `image://` / non-image data URIs early (prevents `ProtocolUnknownError` + 3-retry burn on MediaBrowser thumbnail fallbacks), skips empty/placeholder inputs, skips no-op if same URL already loaded (but still marks the preview flag so a later placeholder swap is guarded), otherwise calls `applyMediaImageUrl(url, true)`. **(4)** Preview-preserve guard at top of `Media_image_url` attribute case — early-returns (leaves preview intact) when `m_mediaImageIsPreview && (newImageUrl.isEmpty() \|\| isKodiDefaultPlaceholder(newImageUrl))`. **(5)** Retry-exhausted branch of `onNetworkRequestFinished()` now skips `clearMediaImageState()` when a preview is still showing. `m_mediaImageIsPreview = false` added to state→Off block and at the end of `clearMediaImageState()` to keep the flag coherent with its image state. v1.4.6 `OperationCanceledError` filters preserved verbatim. |
| `src/qml/components/entities/media_player/MediaBrowser.qml` | **Further extended by v1.4.9** (in addition to v1.4.3 null-guard + BusyIndicator + 15 s watchdog, and v1.4.4 full button coverage + page-scroll helpers). `buildPlayMenu(mediaId, mediaType, actions)` now accepts an optional 4th `thumbnail` param — closes over `th` in each of its 3 callback IIFEs and forwards as the 4th arg to `requestPlayMedia`. `requestPlayMedia(mediaId, mediaType, action)` now accepts an optional 4th `thumbnail` param — before dispatching `entityObj.playMedia(...)`, calls `entityObj.setPreviewImage(thumbnail)` if both sides are non-null. 9 call-site updates (post-edit lines 362, 952, 964, 982, 1071, 1105, 1318 + 2 `buildPlayMenu` build sites at 952 / 1318) thread `modelData.thumbnail` / `pageContainer.thumbnail` / `item.thumbnail` into the new 4th param. Zero impact on v1.4.4's 6 new button bindings or v1.4.3's open-time guards; zero new `qsTr(...)` strings. |

**Intentionally NOT modified:** `src/qml/components/entities/media_player/ImageLoader.qml` (already correct — `cache: false` + dual-Image opacity fade handles transient preview overwrite safely; no code path assumes URL stability). `src/qml/components/entities/activity/MediaComponent.qml` and the 5 device-class detail pages (`Tv.qml` / `Set_top_box.qml` / `Streaming_box.qml` / `Receiver.qml` / `Speaker.qml`) — all bind `url: entityObj.mediaImage` directly, so a single C++ `m_mediaImage` write propagates to every consumer automatically. **Not extended:** ucapi spec (`entity_media_player.md`) — no `preview_image` field added; this is a pure FW-side fix layered on top of the existing `media_image_url` path.

---

## v1.4.8: Touchbar sensitivity tuning + media-button suppression toggles

Two independent additive changes bundled.

**Touchbar sensitivity** (1 file, 2 edits): `src/qml/components/ChargingScreen.qml` screensaver touchbar speed/density control scaled by `/ 3` — was 1:1 pixel-to-unit (twitchy at the physical slider size), now ~1:3 so the full 10→100 sweep happens over ~270 px instead of ~90 px.

**Media-button suppression toggles** (parallel to v1.4.2 `Config.showVolumeOverlay` pattern): 4 new global Q_PROPERTYs in `Config` (`showShuffleButton` / `showRepeatButton` / `showMediaBrowserButton` / `showMediaSourceButton`), default `true` — one-line `visible:` bindings at each icon in `MediaComponent.qml`, four `Settings → UI` Switch rows for discoverability. Motivation: Kodi integration fork can't selectively strip individual `MediaPlayerFeatures` bits to hide just one of the 4 controls-row icons — UC-side config toggles solve it at the display layer. Invisible children of the RowLayout collapse automatically via `Layout.fillWidth: true` (same mechanism upstream's browser/source `visible:` gates relied on). Global master is strictly additive to `entityObj.hasFeature(...)` checks on browser/source icons — never unhides a button the entity chose not to expose.

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/qml/components/ChargingScreen.qml` | **Extended by v1.4.8.** Touchbar speed/density handler (lines ~645-667, previously added in v1.2.0 and refined through v1.4.x) now scales `delta` by `/ 3` before applying to `ScreensaverConfig.matrixSpeed` / `ScreensaverConfig.starfieldDensity`. Minimum-movement 3 px dead zone unchanged. One new local `scaledDelta` var, one new comment — zero architectural impact. |
| `src/config/config.h` | **Extended by v1.4.8** (in addition to v1.4.2 `showVolumeOverlay`). 4 new `Q_PROPERTY(bool show{Shuffle,Repeat,MediaBrowser,MediaSource}Button ...)` declarations adjacent to `showVolumeOverlay`, 4 getter + 4 setter method decls in the Q_PROPERTY methods block, 4 NOTIFY signal decls. Follows identical naming/placement pattern as the v1.4.2 additions. |
| `src/config/config.cpp` | **Extended by v1.4.8.** 4 getter (`m_settings->value("ui/show*Button", true).toBool()`) + 4 setter (`m_settings->setValue(...); emit ...Changed();`) implementations appended directly after `setShowVolumeOverlay()`. Identical shape to the v1.4.2 `getShowVolumeOverlay` / `setShowVolumeOverlay` pair. |
| `src/qml/components/entities/activity/MediaComponent.qml` | **Newly modified by v1.4.8.** Added `import Config 1.0` alongside existing imports. Added `visible: Config.showShuffleButton` to the shuffle `Components.Icon` and `visible: Config.showRepeatButton` to the repeat `Components.Icon` (neither had a `visible:` binding previously — upstream's 4-icon row relied on the parent Rectangle's `visible: controlsContainerHeight > 0 && mediaTitle.visible` gate). Modified the existing `visible:` bindings on the browser and source-picker icons: browser now reads `Config.showMediaBrowserButton && (entityObj.hasFeature(Browse_media) \|\| entityObj.hasFeature(Search_media))`; source-picker now reads `Config.showMediaSourceButton && entityObj.hasFeature(Select_source) && entityObj.sourceList.length !== 0`. Global toggle AND-chains with existing feature-capability checks — never forces a hidden button visible. |
| `src/qml/settings/settings/Ui.qml` | **Extended by v1.4.8** (in addition to v1.4.2 `showVolumeOverlay` toggle row). 4 new `ColumnLayout` toggle rows appended below the volumeOverlay row, each preceded by a divider `Rectangle` and built on the exact volumeOverlay template — label + Switch + helper Text, wired to the 4 new Config properties. `volumeOverlaySwitch` given a `KeyNavigation.down: shuffleButtonSwitch` (previously terminal); KeyNavigation chain extends through shuffle → repeat → mediaBrowser → mediaSource (terminal). `Flickable.contentY` clamp bumped 1260 → 1900 for the ~640 px of added content (4 × ~160 px per toggle, same scaling as v1.4.2's 1100 → 1260). |

---

## v1.4.6: Quiet boot hygiene pass

Four independent, low-risk fixes surfaced by v1.4.5 smoke-test logdy analysis. None are v1.4.5 regressions — all pre-date v1.4.4 and had gone uncaptured due to logdy reconnection timing on UI restarts. Boot-log warning count drops from ~177 to ≤ 4 (94% reduction); one of the four fixes is also a silently-broken functional wiring repair, not just cosmetic.

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/ui/entity/mediaPlayer.cpp` | **Newly extended by v1.4.6** (in addition to the Shared-Infrastructure image-redownload bugfix and the v1.4.4 `hideVolumeOverlay` options ingest). Added `QNetworkReply::OperationCanceledError` filter at **two** log sites: (a) early-return in `onNetworkError()` before the WARN log (this is the source of the 167× per-boot "Image download network error: 0 QNetworkReply::OperationCanceledError" flood), and (b) early-return in `onNetworkRequestFinished()` error branch before the retry-counter bump + WARN log (cancels are supersession events, not failures — counting them against the 3-retry budget was a latent correctness bug). Idiomatic Qt handling per the QNetworkReply docs (cancels also include `setTransferTimeout()` timeouts). No behavior change for honest 4xx/5xx/timeout/network errors. |
| `src/qml/components/VoiceOverlay.qml` | **Newly modified by v1.4.6.** Added terminal `return "";` fallback after the outer `if` in `assistantProfileNameText.text:` JS binding (around line 677). Without it, when `voice.voiceEntityObj` is null (common during the voice-session entity-resolution window), the function fell off the end returning `undefined`, producing a `qrc:/components/VoiceOverlay.qml:666: Unable to assign [undefined] to QString` warning on every voice session open. Defensive — visual output was already empty (undefined rendered as "") so user-visible behavior is unchanged. |
| `src/qml/main.qml` | **Extended by v1.4.6** (in addition to the existing screensaver plumbing). Added `import TouchSlider 1.0` to the singleton-imports block. Line 507's `Connections { target: TouchSliderProcessor }` had been referencing a singleton whose module import was missing — `ignoreUnknownSignals: true` silently masked the failure, meaning the "physical slider resets idle timer" wiring (comment at line 502-505) had never actually been connected on UC3. Fixing the import should surface `TouchSlider::touchPressed` signal delivery; if the signal doesn't fire on physical slider contact at the hardware level, the feature will remain silently broken (follow-up investigation needed at that point). |
| `src/ui/soundEffects.cpp` | **v1.4.6 (path/file guards) + v1.4.41 (diagnostic loglevel bump) + v1.4.42 (chime-variant picker).** v1.4.6: added `#include <QFileInfo>`; initialized all 5 `QSoundEffect*` members to `nullptr` in the ctor init list; added empty-path guard + file-existence guard in `createEffects()` (new `makeEffect` lambda skips `setSource` when the path is empty or the file doesn't exist) and null-guards around every `m_effect*->setVolume()` / `->play()` call in `play()`'s switch. **v1.4.41**: rerouted the 5 diagnostic `qCDebug(lcUi())` calls to `qCWarning(lcCore())` — bare `uc.ui` is silenced before journald in firmware 2.9.x, and `qCDebug` is dropped entirely; only WARN+ uc.core surfaces (undone in v1.6.1: back on `uc.ui` at info, which firmware 2.12.0 keeps — see the v1.6.1 section). **v1.4.42**: added 12-variant dock-chime picker — new `chimeFileName(int variant)` static (cases 1-12 mapping to `zap_*.wav` / `power_*.wav` / `tos_*.wav` filenames), `setDockChimeVariant(int)` runtime swap method (deletes old `m_effectBatteryCharge` via `deleteLater()`, creates fresh QSoundEffect from chosen wav, calls `play(BatteryCharge)` for immediate audio preview), `m_dockChimeVariant` member tracking current variant. Constructor extended with `int initialChimeVariant = 1` parameter for boot-time variant selection. |
| `src/ui/uiController.cpp` | **v1.4.41 (audio path fallback) + v1.4.42 (chime variant wiring).** v1.4.41: added `UC_SOUND_EFFECTS_PATH` empty-fallback at the `SoundEffects` constructor call site. When the env var is empty (firmware 2.9.2 regression), reads `qgetenv("UC_CONFIG_HOME")` instead (since v1.7.0 `:/sounds`, inside the app) — same env our font (`glyphatlas.cpp:51`) and screensaver json (`screensaverconfig.cpp:21`) already use. Env still wins if non-empty, so future firmware that restores the env is forward-compatible. **v1.4.42**: passes `m_config->getDockChimeVariant()` to SoundEffects ctor as initial variant; connects `Config::dockChimeVariantChanged → SoundEffects::setDockChimeVariant` for runtime variant swap on user picker change. |
| `src/qml/components/ChargingScreen.qml` | **v1.3.0 baseline (theme Loader + ButtonNavigation + displayOff propagation) + v1.4.43 (pattern B chime + single-tap dismiss).** v1.4.43 additions: new `_openedViaDock` property (set by main.qml's `Loader.onStatusChanged` from `_nextOpenViaDock` flag, gated on `Battery.powerSupply` to ignore stale flags from quick dock-then-undock during async load); in `onOpened`, if `_openedViaDock` is true, fires `SoundEffects.play(BatteryCharge)` and resets the flag — by this point all heavy QML/GPU init is done so the audio thread has clean CPU and the chime plays without ALSA buffer underruns. Also `onReleased` else-branch now branches on `tapToClose`: ON keeps double-tap-required (anti-accidental) behavior, OFF closes immediately on single tap (responsive dismissal — also bug-fixes the line-602 doubleTapTimer Matrix-glitch side-effect since the timer never starts). New import: `SoundEffects 1.0`. |
| `src/qml/main.qml` | **v1.4.41 (boot-while-docked grace + chime grace timer) + v1.4.42 (variant-aware grace) + v1.4.43 (pattern B toggle).** Latest additions: `_nextOpenViaDock` one-shot flag (set in normal-dock branch when `Config.dockChimeAfterScreensaver` is true, propagated to `ChargingScreen.qml::_openedViaDock` via `Loader.onStatusChanged`; since the v1.6.4 Close on wake change set only while `chargingScreenLoader.item` is null, i.e. no screensaver yet or one still loading, and cleared at `Loader.Ready` or by `_closeScreensaverNow()` when it stops a load); `_chimeDurationsMs[]` table (12 entries) + `_chimeGraceForVariant(v)` helper for the legacy chime-first path; three-way branch in `onPowerSupplyChanged(true)` (boot-while-docked → 2 s grace, no chime; pattern B → immediate Loader activation, chime fires in popup.onOpened; legacy → chime + variant-aware grace). |
| `src/config/config.{h,cpp}` | **v1.4.42 (`dockChimeVariant`) + v1.4.43 (`dockChimeAfterScreensaver`).** Two QSettings-backed Q_PROPERTYs for the dock-chime feature. `dockChimeVariant` (int, 1-12, default 1, key `sound/dockChimeVariant`) selects which wav file `m_effectBatteryCharge` loads. `dockChimeAfterScreensaver` (bool, default true, key `sound/dockChimeAfterScreensaver`) selects pattern B vs legacy timing. Bounds-clamped on read and write. |
| `src/qml/settings/settings/Sound.qml` | **v1.4.42 (12-variant picker grid) + v1.4.43 (description text refinements + chime-timing toggle).** Added "Dock chime" section (4×3 grid of variant tiles, tap-to-preview-and-select pattern matching `ThemeSelector.qml`). Added "Chime after screensaver" toggle below the picker (v1.4.43) with description text. `contentY` cap raised 1100 → 1450 → 1600 → 1750 across releases to accommodate the growing settings page. |
| `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` | **v1.4.43 (description text under "Double-tap to close" toggle).** Single-line description clarifying both states: "On: tap twice to dismiss the screensaver (anti-accidental). Off: a single tap dismisses." Pairs with the v1.4.43 `ChargingScreen.qml` semantics fix (single-tap dismissal when toggle is OFF). |

**Out of scope (explicitly deferred):** Warnings 5 (`uc.ui.resources: Empty ID passed to getIcon()`, 2×/boot, cosmetic) and 6 (`uc.app.i18n: Failed to remove translation`, 1×/boot, first-boot-only) are pure log-level-downgrade candidates with +1 upstream drift each and no functional value — skipped to honor `CLAUDE.md` §10 ("Minimize the diff against upstream to ease future merges"). Warning 7 (`Cannot find EGLConfig`) is Qt 5.15 internal and out of reach.

---

## Mod 3: Detail Page Battery Chip

**v1.4.0 update (2026-04-23 — upstream v0.72.0 merge):** UC independently shipped the same feature as "Show battery indicator everywhere" with a different property name and layout approach. **Option B rebase** applied: adopted upstream's public API (`Config.showBatteryEveryWhere`, QSettings key `ui/batteryEveryWhere`, Settings → UI toggle wording) while keeping our superior Option A chain-anchoring `RowLayout` in `BaseDetail.qml`. One-shot migration helper (`main.cpp::migrateLegacySettings`) preserves v1.3.0 user state. Upstream's inline battery `Row` additions in `BaseTitle.qml` / `Activity.qml` were rejected during merge — we already render the chip via `BatteryStatusChip.qml` through a Loader in the consolidated status strip, accepting both would duplicate renders. Post-merge, `Ui.qml` is now byte-identical to upstream (our toggle was replaced by upstream's; dropped from the table below). Config property / QSettings key / toggle row no longer count as our custom additions on `config.h` / `config.cpp` / `Ui.qml`.

### Custom QML Files
| File | Purpose |
|------|---------|
| `src/qml/components/overlays/BatteryStatusChip.qml` | Compact battery chip mirroring StatusBar visual (bolt + percentage when charging, 16×30 bar + optional percentage otherwise). Touch-transparent (no MouseArea). Bound directly to `Battery` and `Config` singletons. Post-v1.4.0 loaded via `BaseDetail.qml:322` with `active: Config.showBatteryEveryWhere`. |

### Modified Upstream Files
| File | Modification |
|------|-------------|
| `src/qml/components/entities/BaseDetail.qml` | Added `import Config 1.0`, `import QtQuick.Layouts 1.15`, `import Wifi 1.0`, `import Wifi.SignalStrength 1.0`, `import SoftwareUpdate 1.0`. Added `readonly property bool _wifiWarningActive` (single source of truth for the WiFi-warning predicate). **2026-04-22 Option A consolidation:** standalone `iconIntegrationDisconnected` + `batteryChipLoader` blocks replaced by a single `RowLayout` (`id: titleStatusStrip`) anchored `right: iconClose.left; rightMargin: 10; verticalCenter: iconClose.verticalCenter`, `spacing: 5`, `z: 1001`, containing 6 children in L-to-R declaration order: integration loading spinner (animated, `ui.isConnecting`), 12×12 red core-disconnected dot (`!ui.coreConnected`), yellow `uc:cloud-arrow-down` software-update icon (`SoftwareUpdate.updateAvailable`), WiFi warning (detail-page-wider predicate), per-entity `uc:link-slash`, battery chip Loader. All children use `Layout.alignment: Qt.AlignVCenter` + `Layout.preferredWidth` that collapses to 0 when hidden. The battery chip is now the persistent fixed rightmost anchor; warnings shift around it via the Qt Layout solver. **v1.4.0:** Loader `active:` binding renamed `Config.showBatteryOnDetailPages` → `Config.showBatteryEveryWhere`. |
| `src/qml/components/entities/BaseTitle.qml` | **2026-04-22 Option A:** deleted the 34-line WiFi warning block (outer `Components.Icon` at lines 39-72 + inner weak-icon overlay + red strikethrough `Rectangle`) and the now-orphaned `import Wifi 1.0` + `import Wifi.SignalStrength 1.0`. `BaseDetail.qml` is now the single source of truth for detail-page WiFi warning rendering. User-authorized deletion per §1.3. **v1.4.0:** upstream added a battery `Row` here for their "Show battery everywhere" feature — rejected during merge (we render via `BaseDetail.qml`'s Loader; accepting would duplicate). |
| `src/qml/components/entities/activity/deviceclass/Activity.qml` | **2026-04-22 Option A:** deleted the 34-line duplicate WiFi warning block (lines 445-478) from inside the custom title Rectangle + the now-orphaned `import Wifi 1.0` + `import Wifi.SignalStrength 1.0`. Rest of the title block (activity icon, name text, "Tap for more" subtitle, menu-toggle `HapticMouseArea`) unchanged. User-authorized deletion per §1.3. **v1.4.0:** upstream added a battery `Row` here too — rejected during merge (same reason as `BaseTitle.qml`). |
| `resources/qrc/main.qrc` | Registered `components/overlays/BatteryStatusChip.qml`. |

---

## Documentation & Test Files (not compiled)

| File | Purpose |
|------|---------|
| `CLAUDE.md` | Claude Code operations manual; local only since 2026-04-16, when `b8ea16c` removed it from the repository (`.gitignore` has listed it since 2026-04-08, `40394c7`) |
| `STYLE_GUIDE.md` | Coding and architecture standards |
| `docs/CUSTOM_FILES.md` | This file — custom vs upstream manifest |
| `SCREENSAVER-IMPLEMENTATION.md` | Screensaver system design document |
| `test_themes.qml` | Theme testing harness |
| `matrix-charging-screen.tar.gz` | Archived screensaver build |
| `matrix-charging-screen-nofont.tar.gz` | Archived build (no font) |
| `matrix-charging-screen-pre-refactor.tar.gz` | Archived pre-refactor build |
| `matrix-nofont.tar.gz` | Archived matrix build |

---

## v1.4.12+ deltas (summary table)

Full prose lives in `CHANGELOG.md` and the per-Mod sections in `CLAUDE.md` (a local, gitignored file). Use this table as a "where did this file change" lookup.

| Release | Custom files added | Files modified (upstream files and ours) |
|---------|--------------------|-------------------------|
| **v1.4.12** Mod 4 WiFi UX bundle (W1–W6, W10) | — | `src/hardware/wifi.{h,cpp}`, `src/qml/components/StatusBar.qml`, `src/qml/settings/settings/WifiInfo.qml`, `src/qml/settings/settings/Wifi.qml`, `src/qml/onboarding/Wifi.qml` |
| **v1.4.13** W9 onboarding nuclear-cleanup fix | — | `src/hardware/wifi.{h,cpp}`, `src/qml/onboarding/Wifi.qml` |
| **v1.4.14** Mod 5 Active Session Keeper | `src/hardware/activitySessionKeeper.{h,cpp}` (new custom files) | `src/core/core.{h,cpp}` (added `setPowerMode`), `src/hardware/hardwareController.{h,cpp}` (singleton wiring), `src/main.cpp` (signal hookup), `src/ui/entity/entityController.{h,cpp}` (2 new signals + chokepoint emit + media-player state forward), `src/ui/uiController.h` (`getEntityController()` accessor), `src/qml/settings/settings/Power.qml` (3 new rows), `src/config/config.{h,cpp}` (3 new Q_PROPERTYs), `remote-ui.pro` (register new custom files) |
| **v1.4.15** UI polish (Power slider overflow, WifiInfo back-arrow, screensaver docked-rearm) | — | `src/qml/settings/settings/Power.qml` (preferredHeight fix), `src/qml/settings/settings/WifiInfo.qml` (Flickable + back arrow + drop bottom Close), `src/ui/screensaverconfig.h` (new `reopenWhileDockedSec` SCRN_INT macro), `src/qml/main.qml` (new `dockedRearmTimer` + 3 handler edits), `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` (new slider section). Also: backfilled `src/config/config.h` Q_PROPERTYs for v1.4.14's `sessionKeeper*` (had landed in source after the v1.4.14 commit was tagged). |
| **v1.4.16** Post-v1.4.15 polish round (slider thinning, docked-rearm gate fix, WifiInfo button placement, label clipping fix) | — | `src/qml/settings/settings/Power.qml` (revert preferredHeight 140 → height 60, drop low/high labels), `src/qml/settings/settings/WifiInfo.qml` (fold buttons back into Flickable), `src/qml/main.qml` (drop `_shouldOpenOnIdle()` gate from docked rearm path), `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` (label clip fix, min 30→5s, slider thinning) |
| **v1.4.17** WiFi Diagnostics popup (W13) | `src/qml/settings/settings/WifiDiagnostics.qml` (~280 lines) | `src/hardware/wifi.{h,cpp}` (4 new Q_PROPERTYs: `rssiHistory` QVariantList, `disconnectCount`, `currentSessionDurationSec`, `secondsSinceLastDisconnect` + ring buffer `m_rssiHistory` cap 60 + `Q_INVOKABLE resetDiagnosticCounters()` + 1 Hz `m_statsTickTimer`), `src/qml/settings/settings/WifiInfo.qml` (Diagnostics button + popup instance), `resources/qrc/main.qrc` (register new file) |
| **v1.4.18** CI sync fix (chore) | — | `remote-ui.pro:75` (`VERSION = 1.4.11` → `1.4.18`). No runtime change — CI artifact-build version-consistency check between `.pro` and `release.json` was failing for six releases v1.4.12-v1.4.17 silently. App-version display continues to come from `GIT_VERSION` (`git describe --tags`). |
| **v1.4.19** Wake-replay HUD + LOW_POWER wake-trigger fix | `src/qml/components/overlays/ReconnectingHUD.qml` (~75 lines) | `src/ui/entity/entityController.cpp` (3-line wake-trigger expansion at line 757: `wasAsleep = SUSPEND \|\| LOW_POWER` — fixes a latent upstream bug where the existing `m_pendingCommands` retry loop never engaged on UCR3 because daily standby uses LOW_POWER, not SUSPEND), `src/qml/main.qml` (HUD instantiation + `import "qrc:/components/overlays" as Overlays` alias), `resources/qrc/main.qrc` (register new file). Closes the `EntityController.resumeWindow` Q_PROPERTY visibility loop — the property has existed since upstream but was never surfaced to the user. |
| **v1.4.20** Mod 6 Phantom-Wake Suppressor | `src/hardware/phantomWakeSuppressor.{h,cpp}` (~75 / ~110 lines) | `src/hardware/hardwareController.{h,cpp}` (singleton construction + Battery/Power/TouchSlider bridges + qmlRegisterSingletonType), `src/main.cpp` (Config + InputController wiring + initial-state push), `src/config/config.{h,cpp}` (2 new Q_PROPERTYs `phantomWakeSuppressEnabled`/`phantomWakeSuppressGraceMs` with QSettings keys `power/phantomWakeSuppress*`), `src/qml/settings/settings/Power.qml` (new top section above Mod 5 with Switch + helper Text + conditional Slider, KeyNav chain integrated), `remote-ui.pro` (HEADERS/SOURCES + VERSION 1.4.19 → 1.4.20). Inverse-symmetric to Mod 5 (`activitySessionKeeper.cpp`'s NORMAL-pinging) — same C++ singleton + QTimer + setPowerMode pattern, but forces LOW_POWER instead of NORMAL when grace expires without user input. |
| **v1.4.21** Reconnect HUD overhaul + WiFi-everywhere toggle | `src/qml/components/overlays/WifiStatusChip.qml` (~50 lines, sibling to Mod 3's `BatteryStatusChip.qml`) | `src/qml/components/overlays/ReconnectingHUD.qml` (height 60 → 120, font 24 → 32, spinner 36 → 56, `colors.dark` → `colors.medium`, added 3-second opacity pulse), `src/qml/components/entities/BaseDetail.qml` (new WiFi chip Loader at position 6 just-left-of-battery; warning icon predicate now also gated on `!Config.showWifiEveryWhere`), `src/qml/settings/settings/Ui.qml` (new "Show WiFi indicator everywhere" Switch row + KeyNav chain extension + Flickable contentY clamp 1900 → 2080), `src/config/config.{h,cpp}` (1 new Q_PROPERTY `showWifiEveryWhere`, QSettings key `ui/showWifiEveryWhere`, default ON), `resources/qrc/main.qrc` (register WifiStatusChip), `remote-ui.pro` (VERSION 1.4.20 → 1.4.21). Mirrors Mod 3 Battery Chip pattern; chip carries full WiFi info (signal strength + disconnected red-X) so the existing warning-only icon hides when the everywhere toggle is on. |
| **v1.4.22** Mod 5 + Mod 6 force-back API fix + wake-press detection | `test/probe_logdy_persist.py` (test infra — persistent reconnecting Logdy WS capture for soak observation, gitignored output dir) | `src/core/core.cpp:815` (one-line fix: `Api::setPowerMode` body field name `power_mode` → `mode`; firmware's serde rejected every prior call with HTTP 400 since v1.4.14 for Mod 5 and v1.4.20 for Mod 6, both Mods were silent no-ops), `src/hardware/phantomWakeSuppressor.{h,cpp}` (added `onEntityCommandIssued(QString,QString)` slot with curated allowlist mirroring Mod 5's; promoted log levels qCDebug/qCInfo → qCWarning at the three state-machine transition sites for Logdy visibility), `src/main.cpp` (wire `EntityController::entityCommandIssued → suppressor::onEntityCommandIssued`), `CHANGELOG.md`, `deploy/release.json`, `remote-ui.pro` (1.4.21 → 1.4.22). Empirical confirmation captured 2026-05-01 via Logdy WS — 3 Mod 6 force-backs + 2 Mod 5 pings all logged the same `missing field 'mode'` error. |
| **v1.4.23** Mod 6 wake-press timing fix + grace range expansion | — | `src/config/config.{h,cpp}` (new Q_PROPERTY `phantomWakeSuppressInputLookbackMs`, QSettings key `power/phantomWakeSuppressInputLookbackMs`, default 500 ms, range 0–2000 ms), `src/hardware/phantomWakeSuppressor.{h,cpp}` (new `m_lastInputTimer` QElapsedTimer + `m_inputLookbackMs` member; updated in `onUserInput`/`onEntityCommandIssued` regardless of timer state; consulted in `onPowerModeChanged` to skip arming when input arrived within lookback window — handles firmware delivery ordering where wake-press signals fire BEFORE `Power::powerModeChanged` on wake-from-LOW_POWER; setGraceMs clamp 2000 → 5000 ms), `src/main.cpp` (config wiring + initial state push), `src/qml/settings/settings/Power.qml` (grace slider `to: 2000` → `to: 5000`, new "Recent-input lookback" slider 0–2000 ms with KeyNav chain extension), `resources/translations/*.ts` (lupdate regen, 3 new qsTr strings), `CHANGELOG.md`, `deploy/release.json`, `remote-ui.pro` (1.4.22 → 1.4.23). |
| **v1.4.24** Power.qml settings copy fixes | — | `src/qml/settings/settings/Power.qml` (lookback help text font 20 → 24, `colors.medium` → `colors.light`, shortened to "Skip the grace timer when a button-press arrived this recently before a wake."; Mod 5 subtitle rewritten from "Prevents the 5-minute sleep timer..." to "Resets the device's sleep countdown every 4.5 min while media is playing or you've recently pressed a button." — accurate to `activitySessionKeeper.cpp::ping()` mechanism), `resources/translations/*.ts` (lupdate regen, 2 changed qsTr strings), `CHANGELOG.md`, `deploy/release.json`, `remote-ui.pro` (1.4.23 → 1.4.24). Copy-only; no logic, no new files. |
| **v1.4.25** release.json description fix + Mod 5/6 history note | — | `deploy/release.json` (Mod 5 description carried the same misleading "5-minute sleep timer" wording v1.4.24 fixed in Power.qml — publicly visible on GitHub release page + install-API responses, so updated to match the corrected QML wording. Mod 6 description gained a brief one-line history note: "(v1.4.22 fixed the API call format that had silently broken Mod 5/6 since their respective releases; v1.4.23 added recent-input lookback to handle wake-press timing)"), `CHANGELOG.md`, `remote-ui.pro` (1.4.24 → 1.4.25). Copy-only; no QML, no code, no logic. |
| **v1.4.26** Power.qml screen-off-style grid render fix | — | `src/qml/settings/settings/Power.qml` (replaced the screen-off-style picker's `GridLayout` with `Item` + computed-position `Repeater` children; explicit `x/y` math skips Qt's constraint solver during instantiation — eliminates the ~270 ms cascade when entering Settings → Power → Screen off animations. Bundled polish: per-delegate `readonly property bool selected` consolidates the previous two parallel `ScreensaverConfig.screenOffEffectStyle === modelData.name` bindings into one — halves the binding cost on selection change), `resources/translations/*.ts` (lupdate regen, line-number-only shifts), `CHANGELOG.md`, `deploy/release.json`, `remote-ui.pro` (1.4.25 → 1.4.26). No new code, no new qsTr strings, single-file logic change. |
| **v1.4.27 → v1.4.35** Test infrastructure + minor fixes | `test/hardware/keeper_test/`, `test/hardware/suppressor_test/`, `test/hardware/mock_core_api.{h,cpp}` (v1.4.27 unit tests for Mod 5 + Mod 6); `test/qml/MockBattery.h`, `MockConfig.h`, `MockEntityController.h`, `MockSignalStrength.h`, `MockWifi.h` + `tst_battery_status_chip.qml`, `tst_reconnecting_hud.qml`, `tst_wifi_status_chip.qml` (v1.4.34 QML tests for chips + HUD); `tools/check_setPowerMode_drift.py` (v1.4.29 audit-path drift check) | `src/ui/screensaverconfig.{h,cpp}` (v1.4.28 audit quick wins), `src/qml/components/Slider.qml` (v1.4.33 Repeater `model:` gate fix — Settings → Power 70 s open delay), `src/qml/components/overlays/{ReconnectingHUD,BatteryStatusChip,WifiStatusChip}.qml` (v1.4.34 testability + v1.4.35 HUD value-source-aware test fix), `.github/workflows/{test,tidy,build}.yml` (v1.4.28 / v1.4.29 / v1.4.30 CI green), `remote-ui.pro` (per-release VERSION sync). No new compiled binary files in this nine-release window. |
| **v1.4.36** B1 matrixrain decomposition + C1 ctor reorder + AP-UC-13 ext + settings-text consistency | `src/ui/matrixrain/singlelayerrenderer.{h,cpp}` (Phase A — 87 + 379 LOC, stateless render path), `src/ui/matrixrain/inputhandler.{h,cpp}` (Phase B — 74 + 254 LOC, QObject-with-timers; enter-button state machine + dispatch), `src/ui/matrixrain/bindinghelper.{h,cpp}` (Phase C — 38 + 199 LOC, all-static helpers; 8 ScreensaverConfig binding helpers; .cpp wrapped in `#ifndef MATRIX_RAIN_TESTING`) | `src/ui/matrixrain.{cpp,h}` (1445 → 746 LOC, -48%; orchestrator + QSGNode + multi-layer dispatch retained; QML contract preserved verbatim), `src/main.cpp` (C1 — ScreensaverConfig construction reordered to AFTER hwController so Battery is live when its ctor wires Battery signals), `src/ui/screensaverconfig.cpp` (C1 — drops `QTimer::singleShot(500, ...)` Battery deferred-connect retry hack, `Q_ASSERT(batt && ...)` regression net), `src/qml/settings/settings/chargingscreen/{AnalogSettings,GeneralBehavior}.qml` (3× `colors.medium` → `colors.light` for description-text consistency), `STYLE_GUIDE.md` (AP-UC-13 extension — Repeater `model:` gating cheap-hygiene combo), `.gitignore` (untrack `.claude/settings.local.json`), `remote-ui.pro` + 5 test/CMake build files (register 3 new helper modules; `MATRIX_RAIN_TESTING` filter for tidy + tests), `CHANGELOG.md`, `ENGINEERING_LOG.md`, `docs/CUSTOM_FILES.md`, `SCREENSAVER-IMPLEMENTATION.md`, `README.md`, `CLAUDE.md`, `deploy/release.json`, `remote-ui.pro` (1.4.35 → 1.4.36). |
| **v1.4.37** Audit-driven hygiene cleanup (path to A−) — N4 fake tests + N6 BUILD.md + N9 auto-revert doc + N7 a11y static pre-pass | — (no new compiled files; doc/test only) | `test/integration/tst_matrixrain_lifecycle.qml` (3 `verify(true)` → 6 real assertions: `compare(rain.direction/charset/colorMode, last)` + `verify(rain.running)`), `test/integration/tst_config_propagation.qml` (3 fakes → 8 real: 4× verify(prop>0) post-extreme + 4× round-trip compare; SignalSpy on `enterAction`), `test/integration/tst_settings_navigation.qml` (3 fakes → 5 real: SignalSpy `compare(spy.count, 1)` for autoRepeatIgnored — converts a comment claim into a checked invariant; `compare(spy.count, 0)` for releaseWithoutPress; `verify(spy.count <= 20)` for rapid cycles), `BUILD.md` (drop hardcoded macOS path; add Linux/macOS + Windows+Git-Bash Docker invocations matching CLAUDE.md), `STYLE_GUIDE.md` (new §1.11 "Auto-revert is a crash safety net, not a validation review" — documents the v1.4.22 setPowerMode silent failure as case study), `docs/A11Y_AUDIT.md` (§4 first audit pass — static pre-pass: page-existence ✓, KeyNavigation chain count per file, font.pixelSize sweep, touch-target dimension check; manual on-device items explicitly deferred to a future release with UCR3 device time, with a checklist), `CHANGELOG.md`, `ENGINEERING_LOG.md`, `docs/CUSTOM_FILES.md`, `deploy/release.json`, `remote-ui.pro` (1.4.36 → 1.4.37). **Net: -9 fake assertions, +19 real assertions, +10 net real. Zero binary changes — install bundle ships byte-identical binary to v1.4.36 with updated release.json.** |
| **v1.4.38** Test-only CI fix for v1.4.37 SignalSpy regression (binary identical to v1.4.37) | — | `test/integration/tst_config_propagation.qml` (drop wrong SignalSpy assumption from `test_interactiveInputEnterAndSlow` — `interactiveInput()` is imperative-dispatch path, doesn't go through `enterAction` signal; replace `verify(spy.count >= 1)` with `verify(rain.running)` + inline comment flagging dispatch-vs-state-machine distinction), `CHANGELOG.md`, `ENGINEERING_LOG.md`, `docs/CUSTOM_FILES.md`, `deploy/release.json`, `remote-ui.pro` (1.4.37 → 1.4.38). **Zero binary changes — exists solely to attach a green CI run to the latest tag.** |
| **v1.4.39** Mod 5 v2 standby_inhibitors REST swap + Phase 0 REST auth probe | — | `src/hardware/activitySessionKeeper.{h,cpp}` (gain `setUseInhibitorApi(bool)`, `m_useInhibitorApi`, `m_inhibitorId`, `m_inhibitorCreatePending`, `activateInhibitor()`/`deactivateInhibitor()` REST effectors, `onCoreConnected()` orphan-cleanup slot; dual-effector dispatch in `evaluateSession()`), `src/core/core.{h,cpp}` (new REST methods `createStandbyInhibitor` / `deleteStandbyInhibitor` / `listStandbyInhibitors` + 3 response signals + `readUcToken()` / `restEndpoint(path)` / `bearerHeader()` helpers, separate `m_restNam` QNAM; Phase 0 `probeRestAuth()` for diagnostic auth-mechanism verification), `src/core/structs.h` (new `Inhibitor` struct with `id`/`who`/`why`/`mode`/`delay`/`elapsed` — note `elapsed`, not `created`), `src/config/config.{h,cpp}` (new Q_PROPERTYs `sessionKeeperUseInhibitorApi` default ON + `probeRestAuth` default OFF), `src/main.cpp` (`sessionKeeperUseInhibitorApi` connect lambda + startup-sync; orphan-cleanup wired to `core::Api::connected`), `src/qml/settings/settings/Power.qml` (sub-toggle "Use REST inhibitor API" inside `Config.sessionKeeperEnabled` visibility block), `test/hardware/keeper_test/test_activitySessionKeeper.cpp` (6 new M1.x tests for REST lifecycle), `test/hardware/mock_core_api.{h,cpp}` (mock REST inhibitor surface), `remote-ui.pro` (1.4.38 → 1.4.39), `CHANGELOG.md`, `ENGINEERING_LOG.md`, `docs/CORE_API_AUDIT_2026_05_02.md` (new — audit doc), `deploy/release.json`. End-to-end verified on UCR3 firmware 2.9.1 across 6 lifecycle smokes. |
| **v1.4.41** Audio restored under firmware 2.9.2 + 6-variant Settings → Sound dock chime picker (v1.4.40 was a never-tagged draft; v1.4.41 ships the audio fix + 3 paired UX fixes) | `deploy/config/{click,click_lo,confirm,error}.wav` (4 CC0 UI sounds) + `deploy/config/zap_*.wav` (6 synth chime variants), `tools/gen_sounds.py` (numpy-based generator) | `src/ui/uiController.{h,cpp}` (read `UC_SOUND_EFFECTS_PATH` env var with `$UC_CONFIG_HOME` fallback when env empty — firmware 2.9.2 dropped the env, killing every `play()` call), `src/ui/soundEffects.{h,cpp}` (`Config.dockChimeVariant` Q_PROPERTY 1-6 with QSettings backing, `setDockChimeVariant(int)` runtime rebuild of `m_effectBatteryCharge`, `qCWarning(lcCore())` diagnostic instrumentation visible at boot via `/api/system/logs?s=custom-ui&q=Default+audio`), `src/qml/settings/settings/Sound.qml` (new 6-button GridLayout picker mirroring `ThemeSelector.qml` pattern), `src/config/config.{h,cpp}` (`Config.dockChimeVariant`), `src/qml/main.qml` (350 ms `dockChimeGraceTimer` + `bootGraceTimer` 3 s + `screensaverActivationTimer` 2 s for boot-while-docked dismissibility), `CHANGELOG.md`, `ENGINEERING_LOG.md`, `deploy/release.json`, `remote-ui.pro` (1.4.39 → 1.4.41). End-to-end verified on UCR3 firmware 2.9.2. |
| **v1.4.42** Dock chime picker expanded from 6 to 12 variants (4×3 grid; user-curated source wavs) | `chimes/{Pwr Down,Pwr Hold,Pwr Up 1,Pwr Up 2,TOS,TOS Long}.wav` (canonical source files, gitignored from build but checked into source tree), `deploy/config/{pwr_down,pwr_hold_and_off,pwr_up_1,pwr_up_2,tos_*,tos_bridge_loss_power_shorter}.wav` (6 processed copies) | `tools/gen_sounds.py` (new `process_user_wav()` with louder pipeline `pre_gain=1.5, drive=3.5` vs synth's `1.2, 2.2`), `src/qml/settings/settings/Sound.qml` (picker grid 2×3 → 4×3), `src/qml/main.qml` (variant-aware dock-chime grace `_chimeDurationsMs[]` table + `_chimeGraceForVariant()` helper — short synth chimes 350 ms floor, longer user wavs `max(350, chimeMs + 100)`), `src/config/config.{h,cpp}` (`Config.dockChimeVariant` bounds widened from 1..6 to 1..12), `CHANGELOG.md`, `ENGINEERING_LOG.md`, `deploy/release.json`, `remote-ui.pro` (1.4.41 → 1.4.42). Bundle layout caveat: `./config/` cannot contain sub-directories (firmware install endpoint rejects with `400 Could not extract archive`). End-to-end verified on UCR3 firmware 2.9.2. |
| **v1.4.43** Tap-to-close semantics fix + new "Chime after screensaver" toggle (Pattern B chime-after-popup-onOpened) | `chimes/tos_bridge_loss_power_shorter.wav` (refreshed source 1.86 → 1.24 s) | `src/qml/components/ChargingScreen.qml` (single-tap dismissal when tapToClose=OFF; `_openedViaDock` property + `onOpened` chime hook for Pattern B), `src/qml/main.qml` (`_nextOpenViaDock` flag propagation through `Loader.onStatusChanged → item._openedViaDock`; gated on `Battery.powerSupply` to ignore stale flags from quick dock-then-undock during loading), `src/config/config.{h,cpp}` (`Config.dockChimeAfterScreensaver` Q_PROPERTY default ON, QSettings key `sound/dockChimeAfterScreensaver`), `src/qml/settings/settings/Sound.qml` (new toggle row with description text), `src/qml/main.qml::_chimeDurationsMs[10]` (refreshed wav duration), `deploy/config/tos_bridge_loss_power_shorter.wav` (regenerated from refreshed source), `STYLE_GUIDE.md` (new §13.10 "Audio after Popup.onOpened — contention-free playback pattern" + AP-UC-56), `CHANGELOG.md`, `ENGINEERING_LOG.md`, `docs/CUSTOM_FILES.md`, `deploy/release.json`, `remote-ui.pro` (1.4.42 → 1.4.43). End-to-end verified on UCR3 firmware 2.9.2. |
| **v1.5.0** Upstream v0.73.4 merge (Option-B) — `#781`/`#778`/`#747` bug fixes + retry-path hardening | — (no new custom compiled files; upstream-driven changes) | `src/ui/entity/entityController.{h,cpp}` (Option-B stitched — upstream's no-`m_entities.clear()` posture + our preserved v1.4.10 `onEntityAdded` + v1.4.19 LOW_POWER wake-trigger; v1.4.11's `clearEntitiesDeferred()` removed — obsoleted by upstream), `src/qml/components/entities/activity/MediaComponent.qml` (upstream's `ensureEntityLoaded` adopted; v1.4.8 + v1.4.9 toggles re-applied after merge), `src/qml/components/Page.qml` + `src/qml/components/entities/light/Color.qml` + `src/qml/components/entities/climate/deviceclass/Climate.qml` + `src/ui/entity/climate.cpp` + `src/ui/entity/light.{cpp,h}` (upstream-clean adoptions), `resources/translations/*.ts` (13 locales — `Current %1°` → `Current %1` + temperatureLabel), `CHANGELOG.md`, `docs/CUSTOM_FILES.md`, `deploy/release.json`, `remote-ui.pro` (1.4.43 → 1.5.0). 285 test cases pass on the merge branch. ARM64 binary clean (54 MB). End-to-end verified on UCR3 firmware 2.9.2. |
| **v1.5.1** Mod 5 v3 — removed legacy WS ping fallback (post-soak cleanup) | — (no new files; net -120 LOC, -1 Q_PROPERTY, -1 Settings toggle, -5 tests) | `src/hardware/activitySessionKeeper.{h,cpp}` (removed `setUseInhibitorApi`, `m_useInhibitorApi`, `m_pingTimer`, `ping()`, dual-effector dispatch branches in `evaluateSession()`; `onCoreConnected` early-out gone — orphan cleanup always runs; file-header comment updated to REST-only contract), `src/config/config.{h,cpp}` (removed `sessionKeeperUseInhibitorApi` Q_PROPERTY + getter/setter + signal + 11-line leading comment block; QSettings key `power/sessionKeeperUseInhibitorApi` left as orphan — Qt tolerates), `src/main.cpp` (removed connect lambda + startup-sync call), `src/qml/settings/settings/Power.qml` (M1 RowLayout block + description Text removed; 32-line net delete inside the `Config.sessionKeeperEnabled` visibility block), `test/hardware/keeper_test/test_activitySessionKeeper.cpp` (removed `test_ping_body_shape` + `test_pingCadence_firstPingImmediate` + `test_pingCadence_noDoubleFireDuringActive` + both `test_inhibitorApi_midSessionToggleFlip_*` tests; stripped `setUseInhibitorApi(true)` setup lines from M1.x tests; converted `test_idleTimeout_changeDuringActive_doesntDoubleFire` → `_doesntDoubleCreate` asserting on `createInhibitorCallCount`), `resources/translations/*.ts` (13 locales — Docker `lupdate` auto-regen triggered by qmake TRANSLATIONS += processing during ARM64 cross-compile), `.gitignore` (test build artifacts at `test/hardware/*/.qmake.stash`, `test/hardware/*/target_wrapper.sh`, `test/hardware/*/moc_predefs.h`, the two test binaries, `test/qml/test_qml`), `README.md`, `CHANGELOG.md`, `ENGINEERING_LOG.md`, `docs/CUSTOM_FILES.md` (this row), `deploy/release.json`, `remote-ui.pro` (1.5.0 → 1.5.1). 17-day soak across UCR3 firmware 2.9.1 → 2.9.2 → 2.9.3 verified the REST inhibitor path is solid; the toggle had never been exercised on real firmware post-v1.4.39 (no one flips experimental toggles in steady-state use), so the "safety net" was theatre. Auto-revert remains the only safety net per `project_auto_revert_validated_on_uc3.md`. `core::Api::setPowerMode` retained for Mod 6's force-back path; drift check `tools/check_setPowerMode_drift.py` still passes (Mod 6 still uses `setPowerMode`, body-field name invariant intact). End-to-end verified on UCR3 firmware 2.9.3 — install HTTP 201, post-install probe returned 1 fresh inhibitor (orphan cleanup deleted the pre-install one, keeper created a new one from active media session). |

### Cumulative drift since v1.4.11 baseline

**Custom files added (compiled):** 12 (6 → 12 in v1.4.36; v1.4.22 → v1.4.35 modified existing files, did not add new compiled units).
- `src/hardware/activitySessionKeeper.{h,cpp}` — Mod 5 (v1.4.14)
- `src/qml/settings/settings/WifiDiagnostics.qml` — Mod 4 W13 (v1.4.17)
- `src/qml/components/overlays/ReconnectingHUD.qml` — Wake-replay HUD (v1.4.19)
- `src/hardware/phantomWakeSuppressor.{h,cpp}` — Mod 6 (v1.4.20)
- `src/qml/components/overlays/WifiStatusChip.qml` — WiFi-everywhere chip (v1.4.21)
- `src/ui/matrixrain/singlelayerrenderer.{h,cpp}` — Mod 1 single-layer render path (v1.4.36 Phase A)
- `src/ui/matrixrain/inputhandler.{h,cpp}` — Mod 1 input dispatch + enter-button state machine (v1.4.36 Phase B)
- `src/ui/matrixrain/bindinghelper.{h,cpp}` — Mod 1 ScreensaverConfig binding helpers (v1.4.36 Phase C)

**Test infrastructure added (not compiled into binary):**
- `test/probe_logdy_persist.py` — persistent reconnecting Logdy WS capture for multi-hour soak observation (v1.4.22)
- `test/hardware/keeper_test/` + `test/hardware/suppressor_test/` + `test/hardware/mock_core_api.{h,cpp}` — Mod 5 / Mod 6 unit tests (v1.4.27)
- `tools/check_setPowerMode_drift.py` — audit-path drift check (v1.4.29)
- `test/qml/Mock{Battery,Config,EntityController,SignalStrength,Wifi}.h` + `tst_{battery_status_chip,reconnecting_hud,wifi_status_chip}.qml` — chip + HUD QML tests (v1.4.34 / v1.4.35)

**Upstream files modified up to v1.4.21 (a snapshot; for the current list run `git diff --name-status refs/upstream-public/v0.84.0 HEAD` and see [UPSTREAM_MERGE.md](UPSTREAM_MERGE.md)):**
- `src/hardware/wifi.{h,cpp}` — Mod 4 (W1-W6, W9, W10) + Mod 4 W13 v1.4.17 (ring buffer + counters)
- `src/core/core.{h,cpp}` — Mod 5 (`setPowerMode`)
- `src/hardware/hardwareController.{h,cpp}` — Mod 5 keeper singleton wiring
- `src/main.cpp` — Mod 5 keeper hookup + previous mods
- `src/ui/entity/entityController.{h,cpp}` — Mod 5 keeper hookup signals; v1.4.19 LOW_POWER wake-trigger expansion
- `src/ui/uiController.h` — Mod 5 `getEntityController()` accessor
- `src/qml/main.qml` — Mod 1 docked-rearm timer; v1.4.19 ReconnectingHUD instantiation + `import "qrc:/components/overlays" as Overlays`
- `src/qml/components/StatusBar.qml` — Mod 4 always-visible bar
- `src/qml/settings/settings/Power.qml` — Mod 5 keeper UI
- `src/qml/settings/settings/WifiInfo.qml` — Mod 4 diagnostics + back arrow + v1.4.17 Diagnostics button
- `src/qml/settings/settings/Wifi.qml` — Mod 4 displayOff gate
- `src/qml/onboarding/Wifi.qml` — Mod 4 displayOff gate + W9 onboarding fix
- `src/config/config.{h,cpp}` — Mod 5 keeper QSettings preferences + Mod 6 suppressor QSettings preferences (v1.4.20) + showWifiEveryWhere (v1.4.21)
- `remote-ui.pro` — Mod 5 custom-file registration; v1.4.18 VERSION sync; bumped per-release v1.4.19+; Mod 6 custom-file registration (v1.4.20)
- `resources/qrc/main.qrc` — registers v1.4.17 WifiDiagnostics.qml + v1.4.19 ReconnectingHUD.qml + v1.4.21 WifiStatusChip.qml
- `src/qml/components/entities/BaseDetail.qml` — Mod 3 chip Loader + v1.4.21 WiFi chip Loader + warning predicate tweak
- `src/qml/settings/settings/Ui.qml` — v1.4.2 showVolumeOverlay toggle + v1.4.8 media button toggles + v1.4.21 showWifiEveryWhere toggle

Changed in the same period, but ours, not upstream files (none exists in upstream's v0.71.1 or v0.84.0):
`src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` (Mod 1 docked-rearm slider),
`src/ui/screensaverconfig.h` (Mod 1 `reopenWhileDockedSec` SCRN_INT) and
`src/qml/components/overlays/ReconnectingHUD.qml` (v1.4.19 initial impl + v1.4.21 prominence overhaul; removed in v1.6.0).
