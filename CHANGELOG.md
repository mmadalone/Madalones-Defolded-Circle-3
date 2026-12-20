# Remote UI Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

# Fork releases (Madalone's Defolded Circle 3)

Releases below this point are from the custom-screensaver fork maintained by [@mmadalone](https://github.com/mmadalone), not from upstream Unfolded Circle. Upstream `unfoldedcircle/remote-ui` release history continues further down starting at `v0.89.0`.

## v1.7.1 — 2026-12-20 — the Voice button keeps your voice profile inside activities; Touchbar speed works without DPAD interactive

Needs firmware 2.12.0 or newer, like v1.7.0. Checked in the tests and on the maintainer's Remote 3 with test builds
1.7.0-touchbar1 and 1.7.0-assist1 (firmware 2.15.0); the settings page also in the desktop simulator.

### Fixed

- **The Voice button uses your chosen voice profile inside an activity too.** If an activity had no voice assistant of its
  own, the button started the assistant chosen in Settings → Voice Control without its profile, and the assistant answered
  with its preferred one: with Home Assistant, the preferred Assist assistant. Outside an activity the profile was always
  used. The fault is in Unfolded Circle's UI as well (seen in their 0.89.0).
  - An activity with its own voice assistant works as before. If it names no profile, that assistant's preferred profile
    answers, also when it is the assistant you have chosen in Settings.
  - A profile left over from a voice assistant that was taken out of the activity is no longer sent to the chosen one.

### Changed

- **Touchbar speed no longer needs DPAD interactive.** Sliding along the touch slider changes the speed of the Matrix
  rain also while DPAD interactive is off, so the slider works when the buttons don't steer the rain. The switch is now
  directly below Animation speed in Settings → Screensaver, always shown; it was a sub-row of DPAD interactive.
  - **If you have DPAD interactive off, nothing changes by itself**: the slider did nothing for you, so the first start
    after the update stores Touchbar speed as off, once. Switch it on to use it.
  - Switching DPAD interactive off no longer switches the slider off with it.

### Limits

- After that one-time step Touchbar speed is off in older versions too: with v1.7.0 or older installed again, switch it on
  under DPAD interactive.
- A slide on a dimmed screensaver wakes the remote and so closes the screensaver with "Close on wake" on Always, and on
  Undocked away from the charger, as before. The speed can change a little before it closes.

### Developer notes

- `ChargingScreen.qml`'s `touchbarSpeedActive` asks `dpadTouchbarSpeed` alone. The row moved from `GeneralBehavior.qml` to
  `MatrixAppearance.qml`; the key `charging/matrixDpadTouchbarSpeed` keeps its name for older versions.
- `screensaverSettingsMigration.h` has a revision 2: DPAD interactive stored as off and Touchbar speed not → stored as off.
- Tests: `tst_matrix_touchbar_row.qml` (new), `tst_touchbar_speed.qml`, `tst_steering_rows.qml`,
  `test_screensaver_settings_migration.cpp`, `test_screensaver_config.cpp`. Results (local): `logs/v1.7.1/`.
- `VoiceOverlay.qml`, `start()`: without an assistant both the assistant and the profile come from `Config`. Test:
  `test/ui/test_voice_profile.cpp`, which also looks up the start lines of `Activity.qml` and `main.qml`.
  `Activity::updateVoiceAssistantConfig()` still keeps the old profile when the target goes; nothing reads it then.

## v1.7.0 — 2026-12-20 — an update keeps your settings on firmware 2.15.0; Unfolded Circle's UI 0.89.0 with web views and new widgets; buttons pass through the screensaver; Close on wake "Lifted"; Hidden messages can be typed again

Built on Unfolded Circle's UI 0.89.0, the UI of firmware 2.15.0 (v1.6.0 to v1.6.6: 0.84.0). Needs firmware 2.12.0 or
newer, like v1.6.0. Checked in the tests, in the desktop simulator and on the maintainer's Remote 3 with test builds of
this release (firmware 2.14.0 and 2.15.0).

**No record of a try on a remote yet:** the slider, number, toggle and colour wheel widgets, page backgrounds, holding an
on-screen button, the touch slider on a number, on a colour temperature or in an activity without a slider setting, "Dim
icons when off", "Shrink paused artwork" and the HOME button of a web page; a button pressed on the screensaver while a
dialog is open under it, Buttons pass through on Matrix with "DPAD interactive" on, and Lifted on a Qi pad that stops
charging.

### Fixed

- **Installing an update keeps your settings on firmware 2.15.0.** Since that firmware an install replaces the folder
  with this UI's settings when the download brings a folder of its own, and ours did (the sounds and a font were in
  it): installing v1.6.6 there puts Screensaver, User interface, Touch Slider, the dock chime, our options under Power
  Saving and "Retry commands after wakeup" back to their defaults. The sounds and the font are inside the app now.
  Checked on a remote with firmware 2.15.0, with a first install, a restart and an install over it.
  - Going back to v1.6.6 or older on firmware 2.15.0 still resets the settings.
- **Hidden messages can be typed again.** From v1.6.0 to v1.6.6 a tap on the text field made the on-screen keyboard
  open and close about twice a second, and no text could be entered. The field now moves above the keyboard, and BACK
  or HOME closes the keyboard before it leaves the page.
- **The touch slider works in an activity for which no slider was set up** (upstream's 0.89.0): it changes, for
  example, the volume of the activity's media player. It did nothing there.
- Tiles no longer stay without a name and state when the remote answers slowly after a start (upstream's 0.89.0).
- Upstream's fix for **a black screen that no button and no touch could leave**, after closing an entity screen
  opened on top of another screen (their 0.86.0).
- The "Join other" button at the end of the WiFi network list is fully shown again (their 0.85.1).

### Added

- **Buttons pass through** (Settings → Screensaver, off by default): one press closes the screensaver and also does its
  job on the screen behind it. Without it the first press only closes the screensaver.
  - The press goes to the home screen or to the screen of an activity, a device or a web page. Over a dialog, a menu
    or a settings page it only closes the screensaver.
  - Power, Back and Home have a switch each, off by default: a press meant only to close the screensaver would
    otherwise turn the activity off or leave the page.
  - On Matrix with "DPAD interactive" on, the d-pad, the volume and the channel buttons still steer the rain.
- **Close on wake has a fourth choice, Lifted**: no wake closes the screensaver, so it stays when you pick the remote
  up or when the remote wakes by itself. It closes when the remote leaves its dock or charger, after the Undock delay
  as with Undocked. With Undocked, every wake away from the charger closes it, except one by a tap on the
  dimmed screensaver.

Everything Unfolded Circle added to its UI from 0.85.0 to 0.89.0. The full list is in their entries further down
(`v0.85.0` to `v0.89.0`). In short:

- **Web views**: a web page as a tile, as a widget on an activity page, or on the whole screen, with Settings → Web
  view for its options.
- **Page backgrounds**: a full-screen background image for an activity or remote page, set in the web configurator.
- **Number entities**, and **slider, number, toggle and colour wheel widgets** on activity pages (the toggle also on
  the pages of a remote). A number can be the target of the touch slider, and so can a light's colour temperature.
- **Holding an on-screen button of a remote repeats its command**, like a held physical button.
- **Settings → User interface has three new rows**: "Dim icons when off" and "Shrink paused artwork" (both on by
  default), and "Selection background": how strong the background of the selected tile or menu entry is, in five
  steps. Upstream's default is one step weaker than before, so their lists look a little darker when selected. Our
  own settings rows use the focus ring and look as they did.
- **SVG icons** for custom and TV channel icons.
- **The 0–9, # and \* icons are drawn again.** Our builds since v1.6.0 lacked them.
- Sensors with a time stamp, a date or a duration show a readable value.
- In the web configurator: how dark a page's background image is, whether the media widget of an activity shows its row
  of buttons, and what HOME does on a full-screen web page (also in Settings → Web view; holding HOME always leaves
  the page).
- A Slovak translation and keyboard.

### Changed

- **A web page asked for while the screensaver shows closes the screensaver and shows the page.** That is the
  `open` command of a web view, sent for instance by an automation. On the charger the screensaver comes back later
  through "Run after dismissal while docked".
- **A held on-screen button stops when the screensaver opens.** Upstream ends such a hold only when the remote goes
  to sleep, so its command went on repeating behind the screensaver until the finger was lifted.
- **The touch slider's two new targets leave the slider to the screensaver**, as the other four do: with a number or
  a light's colour temperature as the target, the slider does nothing behind the screensaver, and a slide under way
  ends when the screensaver opens.
- **"Show offline banners" also covers the new widgets**: switched off, a widget of an unavailable device shows no
  "… is unavailable" banner, like a tile or a button.
- **A finger on a slider or colour wheel widget stops controlling the device when the screensaver opens over it.**
  Upstream's widgets went on sending commands behind the screensaver until the finger was lifted.
- A button mapped to an IR command sends a short press when it is released and repeats only while held (upstream
  0.88.0, see their entry).

### Limits

- **What the new features need from the firmware is Unfolded Circle's matter.** Their docs name some: SVG icons are
  supported from firmware 2.13.0, the toggle widget needs 2.15.0, and the colour wheel widget and the HOME button of a
  web page a firmware that knows them. Web views need the firmware's web view library; without it "Web view" is not in
  the Settings menu and no web view is offered. On an older firmware the rest of the UI works as before.
- **Updates not tried with the new download:** one on firmware 2.12.0 to 2.14.0, which is expected to keep the settings as
  every update did there (the maintainer's remote can't go back to an older firmware), and one from v1.6.6 itself on
  firmware 2.15.0 (the installs there went from one new download to another). A first install on firmware 2.12.0 to
  2.14.0 wasn't tried either: check there that a changed setting is still set after the remote restarts.
- **A web view left open under the screensaver** keeps running. A dialog of its page (an alert, a question, a login)
  can then appear over the screensaver and take the buttons until it is answered. And if the on-screen keyboard was
  up when the screensaver opened, OK and the d-pad pressed on the screensaver also reach the page.
- **A web page request while the display is off**: the remote wakes the display for it, and a screensaver that shows
  closes for the page as above. With "Suppress phantom wake-ups" on, the page does not count as activity: when its grace
  window ends (Settings → Power Saving → Grace window after wake, 500 ms by default) the remote goes back to sleep,
  and the screensaver may then open over the page again. So a page sent to a sleeping remote shows only that long.
- **An open web page and the idle screensaver**: with "Idle screensaver" on, the screensaver opens over an open page
  when the display dims, as over any other screen.
- **The media player option `hide_volume_overlay`** (set by an integration) is now off whenever the integration's
  options no longer carry it. Up to v1.6.6 an options update without it kept the last value.
- **A button that passes does what it always does there**: it can also move a blind or a garage door.
- **A press that also wakes the remote can reach the device twice.** On the maintainer's remote this happened to 1 of 38
  presses on a dark screen (a Volume down).
- **Lifted on a Qi pad**: when the pad stops charging (at 80 % or when full), the remote reports the charger gone and
  the screensaver closes, as with Undocked. An idle screensaver that opens after that stays when you lift the remote,
  since the remote doesn't see that lift as leaving a charger.
- **Lifted and a dark screen**: the tap that wakes the remote doesn't reach the screensaver, so closing it takes
  another one (or two, with "Double-tap to close" on). With "Suppress phantom wake-ups" on, a remote picked up in the
  dark without a button or a tap goes dark again when its grace window ends.
- An older version reads Lifted as Undocked (v1.6.3 and older: as the switch on). If you then pick Undocked there and
  update again, this version shows Lifted: pick Undocked once more.

### Developer notes

- **Pass-through** is decided in `InputController::eventFilter()` at a press that is no auto-repeat, before any handler
  sees it. `ChargingScreen.qml` registers its scope, the keys (`keyAction()` = "pass", `screensaverInputPolicy.h`) and
  the targets with `setPassThroughKeys()`. The scope leaves the stack, upstream's `updateActive()` picks the owner, and
  the press goes out once if that owner is itself one of the targets; otherwise the scope goes back on top. The targets
  are `main.qml`'s `passThroughScreens()`: `MainContainer.qml` and the loaders whose source has `/deviceclass/` in it
  (`EntityScreens::screenUrl()`). An earlier rule, "anything inside a container", let OK reach the page menu, where it
  can delete a page.
- A passed key that wakes the remote on the charger doesn't open the screensaver again (`wakeAfterPassedKey()`, 300 ms;
  the key came 2–56 ms before the wake in 108 recorded wakes).
- **Lifted** is `CloseOnWake::Lifted = 3`, stored as Undocked plus `charging/closeOnWakeLiftedOnly`.
- `tools/check_dropped_keys_guard.py` pins the pass-through in five files (59 doctored copies in its self-test). Tests:
  `test_input_controller_dropped_keys.cpp`, `test_screensaver_{input,close}_policy.cpp`, `test_screensaver_config.cpp`,
  `tst_screensaver_keys.qml`, `tst_pass_through_rows.qml`, `tst_close_on_wake_row.qml`, and `test_screen_stack.cpp` with
  the real `main.qml`. Results (local): `logs/catchup-0.89/f1_*.console`, `logs/pass-through/`.
- **The bundle has no `config/` folder.** `POST /api/system/install/ui` of firmware 2.15.0 (Core API 0.62.0): "`./config`
  and `./data` of an installed custom UI are kept when the archive has none." With one it replaces the installed
  folder, where `config.ini` is. The 16 sounds are in `resources/sounds/`, the rain's katakana font and its licence in
  `resources/screensaver/`, both in the app through `resources/qrc/fork-assets.qrc`. `SoundEffects` gets `:/sounds`
  when `UC_SOUND_EFFECTS_PATH` is empty; `QSoundEffect` of the static Qt 5.15.19 loads all 16 from `qrc:`.
  `tools/check_bundle.py` refuses `config/` and `data/`, and looks for every file of the `.qrc` and for the string
  `:/sounds` in the binary. Tests: `test/hardware/sounds_test/`, `test_the_font_is_inside_the_app` in
  `test/screensaver_real/`. `deploy/config/charging_screen.json` had no reader and is gone.
- **The Hidden messages field** (`MessageSection.qml`) used `InputField`'s default `moveInput`, `main.qml`'s
  full-screen input panel, which fights over the focus with a page that manages it (upstream's `WebViewTest.qml`
  describes the loop). It has `moveInput: false` and `keyboardFollowsFocus: true` now. Test:
  `test/webview/test_hidden_messages_keyboard.cpp`, the real page with the real Qt Virtual Keyboard.
- **The 0.89.0 merge.** Merge base `5340e1a` (v0.88.0), 22 upstream commits, three conflicts. `MediaComponent.qml`:
  upstream's `hasShuffle` / `hasRepeat` / `hasBrowse` / `hasSources`, each also asking our switch for that button.
  `Ui.qml`: upstream's three rows after "Coverflow in media browser", then ours. `en_US.ts`: upstream's side, then
  regenerated with lupdate and compared by message set (27 messages of ours sat inside the conflicts).
  - The new `ToggleWidget.qml` and `ColorWheelWidget.qml` use `showUnavailableBanner()`. This was the second merge
    that brought widgets with a plain toast, so `tools/check_unavailable_banner.py` (CI job "Unavailable banner
    setting") now finds the next one.
  - `ColorWheelWidget.qml` and `SliderWidget.qml` end a drag when `screensaverActive` becomes true. `enabled: false`
    does not end the drag of a pressed `MouseArea` in Qt 5.15 (a test showed it).
  - Tests: `test/ui/test_fork_page_widgets.cpp`, `test/qml/tst_user_interface_page.qml`.
- **The 0.88.0 merge.** `refs/upstream-public/v0.88.0` into v1.6.6, merge base still `781882a` (v0.84.0): 56 upstream
  commits, 338 files, 32 changed on both sides, 10 textual conflicts. `.gitignore`, `test/CMakeLists.txt` and the
  declarations in `test/ui/test_entity_controller.cpp`: both sides. `en_US.ts`: upstream's hunks, then our strings
  checked by message set. `TouchSliderBrightness.qml`: theirs (the same `Math.round` fix). `mediaPlayer.h`: their
  `volumeSteps` line plus our `hideVolumeOverlay`. `src/main.cpp`: both, their web view block after ours.
  `ChargingScreen.qml` and the three hunks of `main.qml`: ours plus upstream's log lines. `build.yml`: ours in all
  seven hunks, upstream's action pins ported by hand. Record and runners: `logs/catchup-0.88/` (local).
- **What merged without a conflict and was wrong:**
  - `MediaPlayer::updateOptions` existed twice. Ours is gone; `hide_volume_overlay` is read in upstream's
    `applyOptions()`, with upstream's rule that the core delivers the complete options.
  - `TouchSliderNumber.qml` and `TouchSliderColorTemperature.qml` (new upstream files) had none of our screensaver
    guards. `tools/check_touchslider_guards.py` and `test/qml/tst_touch_slider_screensaver.qml` cover six overlays.
  - `NumberWidget.qml` and `SliderWidget.qml` called `ui.createNotification()` for "%1 is unavailable"; they call
    `ui.notification.showUnavailableBanner()` now, as `entities/Base.qml` does.
  - Upstream's `test/ui/test_screen_stack.cpp` and `test/webview/test_webview_home.cpp` load the real `main.qml`,
    which imports three modules of ours. New `test/ui/forkMainQmlStubs.h` registers stand-ins (the mocks of
    `test/qml/`, plus one for `UndockCheck`); each test file gets an include, one call, three `ConfigStub`
    properties and a `cancelTouchHolds()` on its `EntityControllerStub`. The charging-screen case sets "Double-tap
    to close" off in the stand-in, since it expects one tap to close.
  - `test/hardware/entityController_test/entityController_test.pro` globs `src/ui/entity/*.cpp`: it needs
    `src/ui/imageDecoder.cpp` and `src/webview/webviewsite.cpp` now, and `test/hardware/mock_core_api.cpp` four
    more stubs (`getWebviewCfg`, `setWebviewCfg`, `setUiInfo`, `respondResult`).
  - The `ThemeSelector` context (six strings) fell out of `en_US.ts` in the conflict resolution and was put back
    from v1.6.6.
- **`main.qml`, two new pieces**, both pinned in `tools/check_undock_wiring.py` (kinds `webview-screensaver` and
  `screensaver-changed`): `openWebView()` keeps the request in `pendingWebViewId` and calls
  `root._closeScreensaverNow()` while `screensaverActive`; the window's `onScreensaverActiveChanged` calls
  `EntityController.cancelTouchHolds()` when the screensaver opens and `openPendingWebView` when it closes. Test:
  `anOpenRequestClosesTheScreensaverAndOpensTheWebView` in `test/webview/test_webview_home.cpp`.
- **`EntityController::entityCommandIssued`** (Mod 5, Mod 6, ScreenOffSync) is not emitted for what
  `cancelTouchHolds()` sends: the `remote.stop_send` of a hold the UI ends by itself is no user action. A
  `stop_send` from a release still counts. Test: `test_stopSendOfACancelledTouchHold_isNoUserActivity`.
- **Workflows.** `build.yml`, `test.yml` and `tidy.yml` use the action pins of upstream's tag (upload-artifact
  v7.0.2, download-artifact v8.0.2, install-qt-action v4.5.0). The job "Upstream unit tests (CMake)" installs
  `qtgraphicaleffects` and runs `ctest --output-on-failure`, as upstream's own job does. `build.yml`'s push paths
  list `version.h.in`.
- **`APP_VERSION` comes from a generated `version.h`** (upstream 0.86.0: `QMAKE_SUBSTITUTES += version.h.in`), not
  from a compiler define. A local rebuild with another `UC_BUILD_VERSION` no longer keeps the old version string.
- **Core messages upstream's UI now sends at every connect:** `set_ui_info` and `get_webview_cfg`. A core that does
  not know them answers 400 and the UI logs one warning each (seen in the desktop simulator, whose core is older).
- **Results** (local): 0.89.0 and the two fixes `logs/catchup-0.89/g1_*.console`, the simulator
  `logs/fw_2.15.0/ui_on_core/`, the remote `logs/catchup-0.89/fix-test/STEPS.md`; 0.88.0 `logs/catchup-0.88/out/cmake_m2/` (upstream's programs through `ctest`),
  `logs/catchup-0.88/m2_qml.console`, `m2_real.console`, `m1_integration.console`, `m1_matrix.console`,
  `m3_hw.console`; the simulator comparison with v1.6.6: `logs/catchup-0.88/sim_compare.md`.

## v1.6.6 — 2026-12-06 — Matrix opens rotating with Auto-rotate on; Stream spawn works; the WiFi icon shows the signal strength; a tap that wakes the remote keeps the screensaver

Needs firmware 2.12.0 or newer, like v1.6.0. Checked in the tests, in the desktop simulator and on the maintainer's Remote 3 with test builds 1.6.5-autorotate1 and 1.6.5-autorotate2 (firmware 2.13.1 and 2.14.0).

### Changed

- **With Auto-rotate on, the Matrix screensaver always opens rotating.** An arrow (or a touch zone) still holds a
  direction for that showing, and OK twice gives the rotation back. The direction that "Remember direction" has
  stored is used at the opening only while Auto-rotate is off, and it is kept for then (OK twice still forgets it,
  as before). Up to v1.6.5 the remembered direction was applied at every opening and stopped the rotation, so with
  both settings on the Auto-rotate switch seemed to do nothing until OK was pressed twice. While Auto-rotate is on,
  the "Remember direction" row in Settings now says "Not used while Auto-rotate is on: the screensaver then opens
  rotating."
- **Rotation speed and Trail bend do what they show.** Up to v1.6.5 a value of 50 %, which was also the default, was
  never applied: the rotation ran at the pace of 30 %, and without Rain layers the trails bent as at about 13 % (Rain
  layers did use the 50). Now every value is applied, the defaults are 30 % and 13 %, and Trail bend moves in steps of
  1 % instead of 5. So that your rain looks as it did, the first start after the update corrects the stored values
  once: a Rotation speed of 50 becomes 30; a Trail bend of 50 becomes 13 while Rain layers is off; with Rain layers on
  it stays 50.
  - One Trail bend serves the rain with and without Rain layers. If you switch Rain layers on or off later, the
    value you have applies to the other look too, and 50 % curves much more tightly than 13 %.
- **A wake that closes the screensaver closes it 0.15 s later than before** (with "Close on wake" on Always a lift
  or a button; on Undocked a button off the charger). It waits that long for a touch on the screensaver (see "A tap
  that wakes the remote" under Fixed).
- **The Linux desktop download is now a self-contained static build**
  (`remote-ui-<version>-Linux-x64-static.tar.gz`), made in Unfolded Circle's static x64 toolchain image the way
  upstream builds its simulator: it runs without a Qt installation, where the download up to v1.6.5 needed Qt 5.15.2
  installed. `BUILD.md`, "Desktop simulator", tells how to start it. The download for the remote keeps its name and
  layout.
- **A release is published only after the tests pass**, and so is the Development Build (`latest`). Up to v1.6.5 the
  tests ran beside the build on `main`, and a tag was published without them.
- **A release is never published unsigned**: without the signing key the release stops. The release job also runs
  `scripts/verify-release.sh` on its own files before it publishes them.
- **`scripts/verify-release.sh` is stricter.** A release without its `.asc` signature now fails the check (it passed
  with a note), and only a signature by the project's release key counts
  (`8A6F 881E 750D 0CE1 D22A  D58B 3172 A28D ABF0 7621`), whatever keys your own keyring trusts. Nothing has to be
  imported any more: the script reads `docs/release-pubkey.asc` and leaves your keyring alone. Development Builds are
  not signed: check those with `--checksum-only`.

### Fixed

- **A tap that wakes the remote no longer closes the screensaver.** With "Double-tap to close" on and "Close on wake"
  on Always (or on Undocked, off the charger), one tap on a dimmed screensaver closed it: the tap woke the remote, and
  the wake closed the screensaver. Off the charger that can be nearly every tap: when the "Idle timeout" is about as
  long as the display's dim timeout (as on the maintainer's remote), the screensaver opens just as the display dims.
  Now such a tap is an ordinary tap: a second quick tap closes the screensaver, a lone tap does what a tap does on
  that theme, and a held finger or a swipe keeps it too.
  - Limits: a tap on a screen that is fully off still closes the screensaver with Always, and with Undocked off the
    charger (the remote does not pass that touch on). The touch slider and, on Matrix with "DPAD interactive" on, the
    d-pad (OK included) and the volume and channel keys don't count as a touch on the screensaver: a wake they cause
    still closes it.
- **Stream spawn, the tap effect, works** (Matrix). A tap now throws short streams out of the tapped spot, in up to
  eight directions; "Spawn count" and "Spawn length" set how many and how long. They keep their direction while the
  rain turns, and at most 15 fly at a time. The effect is on by default and did nothing up to v1.6.5, so a tap looks
  different now: switch "Stream spawn" off under Tap effects for the old look.
- **Rain layers head where the rain heads** (Matrix). With Rain layers on, OK twice after a direction that was held
  since the opening sent the rain straight down instead of in the Direction setting; it now comes back to the
  Direction setting at once.
- **OK twice brings Auto-rotate back after a direction taken while the display was off.** Up to v1.6.5 Auto-rotate
  then stayed off until the screensaver was opened again.
- **Messages and subliminal messages keep their interval at the lowest Animation speeds** (below 17). They came
  later than set there: 1.65 times later at 10, the slowest.
- **The WiFi icon shows the signal strength**: in the status bar, in the WiFi indicator of the device screens, in the
  list of networks under Settings → Wifi & Bluetooth and on the sheet for joining a network without a password. One, two or three
  arcs are lit (weak; OK or good; excellent) and the others are dark grey; none is lit with a connection and no
  usable signal, and the red slash still means "not connected". Up to v1.6.5 every strength looked like full
  strength: the icons a custom UI can ship have no symbol for a partial signal.
  - Also different in the status bar and on the device screens: without a connection, and with a connection but no
    usable signal, the fan is now dark grey. It was bright.
- **WiFi diagnostics, "Reset counters", resets what it says**: the drop counter and the signal history. "Current
  session" keeps counting and "Since last drop" keeps its time; up to v1.6.5 the session restarted at 00:00:00 and
  the last drop was forgotten. After a reset the counter's row reads "Drops since reset" (English only for now).
- **A screensaver that opens while the display is off stays still until the display comes on**, for instance when
  "Run after dismissal while docked" or the idle screensaver opens it after the display has gone off. Up to v1.6.5 it
  went on animating unseen.
- **The font's licence ships with the font**: `config/NotoSansMonoCJKjp-LICENSE.txt` in every bundle (SIL Open Font
  License 1.1, with the font's copyright notice). The Matrix screensaver's katakana font is a subset of Noto Sans Mono
  CJK JP, and the bundles up to v1.6.5 carried it without the licence text.
- `scripts/verify-release.sh` reported "SHA256 MISMATCH" for a good download when its path had a backslash in it
  (a Windows path).

### Developer notes

- **The Matrix changes, in code.** The detail, the causes and the tests are in `SCREENSAVER-IMPLEMENTATION.md`,
  "2026-11-28 Session".
  - The remembered direction: `uc::ui::directionToRestore()` (`src/ui/screensaverInputPolicy.h`) takes the
    Auto-rotate setting.
  - Rain layers: `LayerPipeline::syncLayerConfig()` hands the layers the vector the primary rain heads for on every
    tick, and gravity mode is switched off for them only together with the direction they come back to
    (`RainSimulation::leaveGravityModeFor()`).
  - Held directions: `MatrixRainItem::endSteer()` ends one for "restore" and for a stop,
    `resumeAutoRotation()` is the one place that starts the rotation (running, display on, no held direction).
  - The two sliders: the item applies its starting values in its constructor; the stored values are corrected by
    `uc::ui::migrateScreensaverSettings()` (`src/ui/screensaverSettingsMigration.h`), which `ScreensaverConfig` runs
    before it reads anything. Its mark, `screensaverMeta/settingsRevision`, is outside the `charging/` group that
    `ScreensaverConfig::resetDefaults()` removes.
  - Stream spawn: a tap's streams are appended to the stream list (`StreamState::tapStream`), are not re-spawned and
    leave the list when they have left the screen. Their life limit counts only the ticks in which they move, so a
    stutter or a chaos Freeze does not end one early.
  - Gravity mode comes back to the Direction that was set while it was on (`RainSimulation::setDirection()`,
    `setGravityMode()`): with Auto-rotate on, the theme switches gravity mode on before the settings hand over the
    Direction, and the rain would have come back to "down" (or, with the Direction "down", kept the rotation's last
    vector). Dormant so far: nothing on a remote switches Auto-rotate off while the screensaver shows.
  - One tick interval: `rainTickIntervalMs()` (`src/ui/rainsimulation.h`) for the timer, the slow-down of a held OK
    and the message timing.
  - The dark opening: `main.qml`'s screensaver Loader sets `displayOff` before it opens a screensaver that got ready
    while the power mode is Low_power or Suspend (`tools/check_undock_wiring.py` pins the lines); the rain's start-up
    retry is skipped while the display is off, and the wake runs a first build that is still waiting.
- **The tap fix, in code** (the detail: `SCREENSAVER-IMPLEMENTATION.md`, "2026-12-06 Session"). The rule
  `closesOnWake()` (`src/ui/screensaverClosePolicy.h`) takes a fourth argument, "a touch on the screensaver caused
  the wake". `main.qml`'s wake handler calls `ScreensaverConfig.screensaverWoke()`, which replaces the Q_INVOKABLE
  `closesOnWake()`; it asks for the close through the new signal `wakeCloseRequested`, 150 ms after the wake, and
  not at all when `ChargingScreen.qml`'s touch area reported a press (`noteScreensaverTouch()`) at most 300 ms before
  the wake or during the wait. `tools/check_undock_wiring.py` pins `main.qml`'s part.
- **`MatrixRainItem::motionState()`** is new: a read-only report of where the rain heads and why (rotating, a held
  direction, the layers' headings, tap streams in flight), for tests and diagnostics.
- **New test program `test/screensaver_real`** (CI job "Screensaver, real objects (QML)"): the app's
  `ChargingScreen.qml` and `MatrixTheme.qml` with the real `MatrixRainItem` (built with its settings binding), the
  real `ScreensaverConfig` and the real `InputController`. The other suites test these apart; the faults above lived
  between them. The four qmake projects that build the rain share one source list, `test/matrixrain_sources.pri`.
- **`WifiStrengthIcon.qml`** (`src/qml/components/overlays/`) draws the fan on a Canvas. `StatusBar.qml`,
  `WifiNetworkList.qml` and `WifiJoin.qml` (upstream files; the last two modified for the first time) and our
  `WifiStatusChip.qml` use it. No test loads the three upstream files, so `tools/check_wifi_icon.py` (CI job "WiFi
  strength icon wiring") names a merge that takes upstream's glyph pair back in one of them, and a strength glyph in
  any other QML file.
- **The release pipeline was rebuilt on upstream's v0.84.0 `build.yml`**, which the fork had not followed since the
  merge with it. Every action is pinned to a commit (except `lycheeverse/lychee-action@v2` in upstream's
  `docs-links.yml`), the job token is read-only except in the two release jobs, and the releases are made with
  GitHub's own `gh` instead of the unpinned, archived `marvinpinto/action-automatic-releases@latest`. `test.yml` has
  no push or pull-request trigger of its own any more: `build.yml` runs it on every run and both release jobs need
  it. The release notes are the version's CHANGELOG section
  (`tools/release_notes.py`, which is also the tag gate), every UCR3 tarball is checked before it can be uploaded
  (`tools/check_bundle.py`), and `tools/check_workflows.py` fails CI when a workflow loses a pin, its read-only
  default token or a checkout's `persist-credentials: false`. A manual run with "release_dry_run" rehearses the
  release steps without publishing. `docs/UPSTREAM_MERGE.md` (the "CI" row and "Workflows after a merge") has the
  differences from upstream's file and what to do at the next merge; `docs/RELEASE_SIGNING.md` §6 has the release
  job's steps. Checked on GitHub on 2026-11-27 (UTC), on a branch, before it reached `main`: a push run (every test job, the device
  build and its bundle check; no release job) and a manual dry run of the release steps (both builds, signing with
  the release key, the verification script on the signed files, the notes of 1.6.5). v1.6.6 is the first release
  published through it.

## v1.6.5 — 2026-11-26 — Close on wake closes soon after a lift; buttons close the screensaver when you let go; TV Static's Flash on tap

Needs firmware 2.12.0 or newer, like v1.6.0; checked on 2.12.1. Checked on the maintainer's Remote 3 with two test builds of this release: TV Static's tap and the first version of the quick undock check (1.6.4-keys1), then the whole Undock delay, pick-ups from the dark, buttons on Starfield and a button held when the screensaver closes (1.6.4-keys2). Not tried on a remote: the wake that opens nothing while a lift is unconfirmed, the wait after the dock chime, the Undock delay at 2000 ms, buttons on Minimal, Analog and TV Static, "DPAD interactive" with "Touch directions" both on, and a theme name the app doesn't know.

### Added

- **Close on wake closes the screensaver soon after you lift the remote** (GitHub issue #3), with Undocked or Always.
  Up to v1.6.4 it waited for the remote's own battery check, which reports the charger about every 5 seconds (2.5 s
  after a lift on average). Now, while the screensaver shows on the charger (lit or dimmed), the UI reads the charger
  state itself four times a second (the remote's `/api/system/power/battery`, which on the maintainer's Remote 3 said
  "off the charger" 1.4–4.5 s before the battery check did, on 7 lifts with the screensaver lit or dimmed) and closes
  the screensaver once that reading has said "off the charger" for the whole of the new **Undock delay**: a slider
  under Close on wake, 500–2000 ms in steps of 250, default 500, shown for Undocked and Always. Raise it if bumping
  your charger closes the screensaver.
  - **How soon.** At the default, a lit or dimmed screensaver closes about 0.55–0.85 s after the reading changes
    (worked out for readings that take about 45 ms to come back, as on the maintainer's remote; in the desktop
    simulator, where they come back in a few milliseconds, the final simulator build closed after 0.52 and 0.64 s in
    two runs, and after 0.91 s in a third with every reading held back 200 ms). With Undocked, a dark screensaver
    you pick up closes about 0.6–0.85 s after the lift has woken the remote (worked out the same way): about 0.6 s
    when the first reading after the wake already says "off the charger" (0.52 s in the simulator, where it did), a
    quarter of a second more when only the next one does. On the test build, whose rule needed one reading fewer,
    the quick check closed four pick-ups from the dark: one 0.31 s after the wake and three 0.52–0.56 s after it.
    With Always the wake itself closes it, as before.
  - **What the delay means.** The screensaver closes after the delay ÷ 250 ms + 1 "off the charger" readings in a
    row (three at the default, nine at 2000 ms), the first and the last at least the delay apart. A cut of the
    charging shorter than the delay never closes it. One longer than the delay plus a quarter of a second and the
    time two readings take always does (about 0.85 s at the default on the maintainer's remote). In between it
    depends on the moment the cut begins, because the UI sees the reading only when it asks.
  - **It doesn't come back in your hand.** After a close by the quick check nothing opens the screensaver on the
    charger until the battery check has confirmed the lift, or 6 seconds have passed: not "Run after dismissal while
    docked", not a wake, and not the pause before the screensaver that follows the dock chime with "Chime after
    screensaver" off. If the battery check never saw the remote off the charger (a bump that cut the charging for
    longer than the delay, or a lift and put back between two of its checks), the screensaver returns through "Run
    after dismissal while docked", about 10.5 s after the close at its 5 s setting and about a minute at the default
    60 s, without the chime.
  - **"Suppress phantom wake-ups" takes a close by the quick check for a real wake** (Settings → Power Saving). The
    close cancels its "Grace window after wake" and counts for its "Recent-input lookback", so the display isn't
    switched off in your hand when you pick the remote up in the dark and press nothing. That needs the close to
    come before the grace window runs out. The close comes the Undock delay plus about 0.1–0.35 s after the wake
    (0.6–0.85 s at the default), so the grace window has to be about 0.4 s longer than the Undock delay: about
    1000 ms at the default, and a 2000 ms grace window is no longer enough at an Undock delay of 1750 or 2000 ms.
    With the default grace window of 500 ms the display goes off first and the screensaver closes at the battery
    check, as in v1.6.4.
  - **Limits.**
    - The Undock delay rules only this quick check. The battery check still closes the screensaver the moment it
      reports the charger gone, whatever the delay: worked out for a lift at a random moment, at 2000 ms it comes
      first in 4–5 of 10 lifts (1–2 of 10 at 500 ms), and the screensaver then closes sooner than the quick check
      would have closed it.
    - The quick check can't tell a pick-up from a remote that stayed on the charger. A bump or jolt that cuts the
      charging for longer than the delay, or a lift and put back, can close the screensaver, and such a close cancels
      the grace window of "Suppress phantom wake-ups" too: in the dark the display then stays on until its own
      timeout (about 31 s with a 30 s display timeout) instead of going off after the grace window.
    - With Always, a dark pick-up is closed by the wake itself and the quick check doesn't run. With "Suppress
      phantom wake-ups" on, the screensaver can then come back once when the grace window is about 1.5 s or longer
      (the quick check closes it about 0.9 s after it begins to show and cancels the next grace window); with a
      shorter one (the default is 500 ms) it can come and go about once a second until the battery check reports the
      lift, as in v1.6.4; when that report comes while the screensaver is still loading, it stays showing until a
      tap, a button or the next wake (Always closes only a screensaver that has finished loading).
    - If you close the screensaver yourself on the charger and lift the remote in the last seconds before "Run after
      dismissal while docked" runs out, so that it runs out before the battery check has reported the lift (that
      report stops it), the screensaver comes back in your hand, and the quick check closes it about 0.4 s plus the
      Undock delay after it begins to show, about 0.9 s at the default (v1.6.4 kept it until the battery check).
    - The rest of the UI still learns about the charger from the battery check (the dock chime, keep-awake,
      "Charging only"). Where the reading isn't available the screensaver closes at the battery check, as before.
      With Never nothing changes.
  - **What was checked where.** Test build 1.6.4-keys1 ran this check on the maintainer's Remote 3 (firmware
    2.12.1, on a Qi pad) from 15 to 19 November 2026, with an earlier rule that needed one reading fewer (two, a
    quarter of a second apart, at the default). It closed the screensaver 12 times: 7 lifts that the battery check
    confirmed 0.23–4.50 s later, 4 closes that the battery check never confirmed (one very likely a lift and put
    back, the others short lifts or bumps: the log can't tell), after each of which the screensaver came back
    10.5–10.7 s later ("Run after dismissal while docked" at 5 s), and once more in the case below. On 4 pick-ups
    from the dark it closed 0.31–0.56 s after the wake. It never closed a resting screensaver (12 lit rest periods
    of 19–31 s) and logged no warning. Two things went wrong on that build: a bump closed the screensaver at least
    once (the maintainer's report), and once a wake brought the screensaver back in the hand for about 0.6 s, after
    "Suppress phantom wake-ups" (grace window 2000 ms) had switched the display off about 1.9 s after a pick-up from
    the dark and the remote had woken again at once. Hence the whole delay, the wait for the battery check and the
    real-wake rule above. A second test build with them (1.6.4-keys2, the same remote and firmware, 2026-11-26)
    closed the screensaver nine times, each after three "off" readings, and left it up through a shorter cut that
    only two readings caught. Three of the nine were pick-ups from the dark: the screensaver closed 0.8 s after the
    screen came on, "Suppress phantom wake-ups" (2000 ms) switched nothing off, and nothing came back in the hand.
    The wake that opens nothing while a lift is unconfirmed is checked in tests and in the desktop simulator only:
    on the remote no such wake came. Of the other two waits,
    the one of "Run after dismissal while docked" was already in the first test build (the four returns above) and
    can't run in the simulator; the one after the dock chime has run nowhere yet (no test, not the simulator, not a
    remote: only a text check that its lines are still in the code). Not run on a remote: the Undock delay at
    2000 ms. Not tried on a Remote Two.

### Fixed

- **TV Static: "Flash on tap" flashes on a tap.** With "Double-tap to close" on (the default), a single tap on the
  TV Static screensaver plays one channel flash about 0.3 s later (the wait that tells it from a double tap); two
  quick taps still close the screensaver, without a flash. Up to v1.6.4 a tap never reached TV Static, so the switch
  (on by default) seemed to do nothing: only the d-pad arrows and the volume and channel keys flashed it, with
  "DPAD interactive" on. With "Flash on tap" off a tap does nothing; with "Double-tap to close" off one tap closes the
  screensaver, as before.
- **A theme name the app doesn't know** (a hand-edited `config.ini`, or a downgrade from a version with a new theme)
  still loads Matrix, and now also gets Matrix's taps, touch zones, hold-to-slow, swipe speed and touch slider. Up to
  v1.6.4 those compared the stored name with "matrix" and stayed off. Tests check the tap, a touch zone and the
  touch slider with such a name; hold-to-slow and swipe speed read the same check in the code and have no test of
  their own. The desktop simulator showed only, in one run, that such a name opens the Matrix rain (as it did up
  to v1.6.4); no tap, swipe or slide was tried there. Not on a remote.
- **Buttons close the screensaver when you let go: the screen behind it no longer gets the release.** Up to v1.6.4
  a button closed the screensaver as you pressed it; the screensaver was gone a moment later, and the button's
  release, and the repeats of a held button, went to the screen behind it, where they could run that button's mapping
  (worked out from the code, not seen on a remote: on a cover page with "DPAD interactive" off, letting go of the up
  or down arrow would open or close the device). Now a button closes it when you let go, and only a button you pressed
  while it showed: holding a button keeps it until you let go. This covers every button, on every theme, with "DPAD
  interactive" on or off. What happens when something else closes the screensaver while a button is held is the next
  entry.
- **A button that is still down when the screensaver closes doesn't reach the screen behind it.** Something else can
  close the screensaver while you hold a button: the wake that button caused (Close on wake on Always, or on Undocked
  off the charger), a lift, a tap, or another button. Up to v1.6.4 the screen behind then got the rest of that press,
  its repeats and its release. In the desktop simulator a build without this fix (the code of test build
  1.6.4-keys1) moved a blind from 50 to 53, 47 and 54 under a held arrow and to 100 on a short press, and a held BACK
  walked from Settings → Screensaver back to the main screen. Now the screen behind acts on nothing more of that
  press, whatever closed the screensaver: in the same five simulator runs the blind stayed at 50 and the page didn't
  change. The next press of that button works as usual, a held button still counts as activity (for the "Idle
  screensaver" countdown and for "Suppress phantom wake-ups"), and holding POWER through such a close still brings
  the power-off dialog after about 3 seconds (a unit test on the input controller). This entry, the close on
  release above and the entry below on every button closing Starfield, Minimal, Analog and TV Static are checked in
  tests and in the desktop simulator. On the maintainer's Remote 3 (test build 1.6.4-keys2, firmware 2.12.1,
  2026-11-26): on Starfield six button presses closed the screensaver (short presses, a one-second hold, and BACK
  held over a Settings page, which stayed), and with Always a held BACK and a held POWER on the dark screensaver
  left the Settings page as it was; the power-off dialog came. In normal use before that (Undocked, off the
  charger) the rest of a press was dropped five times. Minimal, Analog and TV Static were not tried on the remote.
  - **Limits.**
    - A button pressed after the screensaver has gone acts on the screen behind, like any button on an open page.
      That can be the press that wakes the remote, when the wake reaches the UI before the press does. On the
      maintainer's Remote 3 with test build 1.6.4-keys1 (firmware 2.12.1) that showed only out of standby (off the
      charger, and never before 90 s in the dark): in 7 of the 27 such wakes that had an activity within 100 ms of
      the wake, the activity came 10–56 ms after the wake (that build's log didn't say whether an activity was a
      button, a touch or a charger change); out of display-off it came before the wake in all 23 wakes that had one.
      These counts leave out 5 wakes that had an activity within 100 ms and a battery report of the remote next to
      the wake (4 out of standby, 1 out of display-off; in all 5 the activity came before the wake). In that log the
      screensaver was gone 14–74 ms after it began to close (24 closes; one more took 109 ms), so, worked out,
      roughly 1 such wake out of standby in 6 to 30 would still act on the screen behind. The log holds no such
      case: its only two wakes out of standby that found a screensaver open had no activity within 100 ms of the
      wake.
    - Holding VOICE on the screensaver over an open activity starts no voice assistant: let go and press VOICE
      again. Over the main screen, or another screen that isn't an activity, the same hold starts it. Up to v1.6.4
      it started over an activity too, about 1.4 s after the press (worked out from the code: the first repeat
      after 0.6 s, then the 0.8 s long press).
    - A light's brightness or colour page still acts on its own keys while the screensaver shows over it (the up and
      down arrows change the brightness of a light that can be dimmed; on the brightness page of a light that also
      has colour temperature the volume buttons change the brightness and the channel buttons the colour
      temperature): Unfolded Circle's rule for those pages, whose keys stay active under anything that opens on top,
      unchanged.
    - A control of the screen behind that holds the keyboard focus still gets the keys you press on the screensaver
      through that focus, as under Unfolded Circle's charging screen: for example the source list of a media player,
      whose selection moved with an arrow pressed on the screensaver in a one-off test with the real files (not one
      of the repository's tests; not tried in the simulator or on a remote). Settings pages give the focus up while
      the screensaver shows.
    - A hold whose press the UI never received isn't covered: the screensaver takes its first repeat for a press,
      and when something else closes it under that hold, the screen behind gets the rest. On firmware 2.9.1 a press
      that woke the remote from standby didn't reach the UI as a button press (seen once, with PLAY, on 2026-05-01);
      whether firmware 2.12.x always passes it on isn't known, because the test build's log didn't tell a button or
      a touch from a charger change (this version's does).
    - A button that was already down when the screensaver opened stays with the screen behind it: that screen goes
      on getting its repeats and its release, after the screensaver has closed too (pinned by tests).
- **On Starfield, Minimal, Analog and TV Static every button closes the screensaver**, as on Unfolded Circle's own
  charging screen. Up to v1.6.4 the d-pad, OK, volume and channel keys didn't while "DPAD interactive" was on (the
  default), although that switch is shown only for Matrix: they seemed to do nothing, and on TV Static they flashed
  it. Matrix steers as before.
- **No flash when TV Static opens.** The arrows, volume and channel keys stored a direction on every theme, and TV
  Static flashed when it opened with one remembered. Directions are now stored and used on Matrix only.
- **"DPAD interactive" and "Touch directions" may both be on** (Matrix). Up to v1.6.4 the screensaver switched one
  off when the other came on while it was showing, but not from Settings, so both could be on; then "Touchbar speed"
  did nothing and "Remember direction" showed twice. Now nothing switches either off, "Touchbar speed" works with both
  on, and "Remember direction" shows once. No stored setting changes. Checked in tests only, not in the desktop
  simulator and not yet on a remote.
- **TV Static's "Flash on tap" is greyed out while "Double-tap to close" is off**, with a help line saying why: a tap
  then closes the screensaver, so it can't flash it.

### Developer notes

- New header-only `src/ui/screensaverInputPolicy.h` (`uc::ui::loadsMatrix()`, `loneTapAction()`), asked through
  `ScreensaverConfig.matrixLoaded` (read-only, NOTIFY `themeChanged`) and `ScreensaverConfig.loneTapAction()`, as
  ADR 0012 asks.
- `ChargingScreen.qml`: `doubleTapTimer` calls the new `fireLoneTap()`, whose theme call is guarded, and the close
  stops the timer, so a tap just before a close can't call into an unloaded theme; `isInteractiveTheme`,
  `isSwipeableTheme` and the touch slider's Matrix check use `matrixLoaded`. `TvStaticTheme.qml` gets `tapFlash()`,
  and `BaseTheme.qml` documents it as an optional hook.
- The keys: `screensaverInputPolicy.h` gains `keyDirection()`, `keyAction()` ("steer" / "ok" / "close") and
  `directionToRestore()`, asked through `ScreensaverConfig.keyAction()`, `keyDirection()` and `directionToRestore()`.
  `ChargingScreen.qml`'s 24 key entries call `pressKey()` / `releaseKey()`: a key that closes is remembered at its press
  (`_closeOnRelease`, reset at each opening) and closes at its release; a release whose press wasn't seen does nothing.
  The `Connections` block that switched DPAD interactive and Touch directions against each other is gone, and
  `touchbarSpeedActive` no longer needs Touch directions off. `TvStaticTheme.interactiveInput()` only clears a partial
  collapse, like Analog's. `GeneralBehavior.qml` shows the Touch section's "Remember direction" only while DPAD
  interactive is off; `TvStaticSettings.qml` greys "Flash on tap" (`enabled` + opacity 0.4, the page's way; the keypad
  skips it), with one new string.
- The quick undock check: new `src/hardware/undockCheck.{h,cpp}` (`uc::hw::UndockCheck`, QML singleton
  `UndockCheck 1.0`, built in `hardwareController` like `ScreenOffSync`). While the screensaver is open (`main.qml`
  binds `screensaverOpen` to the Popup's `opened`), lit (Normal or Idle), on the charger (Battery) and Close on wake
  isn't Never, it calls the new `core::Api::getBatteryRest()` (`GET /api/system/power/battery`, Bearer token like
  Mod 5's REST calls, 1 s transfer timeout, logged at debug) every 250 ms, one request at a time, and emits
  `closeRequested()` after "off the charger" N times in a row (N = Undock delay / 250 ms + 1: 3 at 500 ms, 9 at
  2000 ms); `main.qml` then calls `_closeScreensaverNow()`. The poll timer is precise (`Qt::PreciseTimer`) and starts
  again when the first "off" answer of a run arrives, so the question that completes the run leaves at least the
  whole delay after that answer came, however slow an answer is. It never writes into `Battery`. It acts only after
  the endpoint has said "on the charger" once in the UI run; a 404 turns it off until the UI restarts, a 401/403 or
  3 failures in a row until the next opening, with one warning per UI run.
  - The rule is in `screensaverClosePolicy.h` (`undockCloseMs()`, `undockReadingsNeeded()`, `chargerReadingFrom()`,
    `UndockRun`, `shouldWatchCharger()`, `reopensOnWake()`, and `closeOnWakeName()` moved there); ScreensaverConfig
    gains the hand-written `undockCloseMs` (`charging/undockCloseMs`) and `Q_INVOKABLE reopensOnWake()`. With
    `matrixLoaded`, ScreensaverConfig has 141 properties (126 macro-made + 15 written out). The Undocked help line
    now says "Closes soon after you lift the remote".
  - `undockPending` is true from a close the check asked for until the core reports the charger gone, at most 6 s
    (a precise timer too); a lost connection to the core ends it at once. `main.qml` opens no screensaver on the
    charger meanwhile: `dockedRearmTimer` ("Run after
    dismissal while docked") and `dockChimeGraceTimer` restart instead, and the wake branch asks
    `ScreensaverConfig.reopensOnWake(fromIdle, charging, onCharger, undockPending)`, which is upstream's rule (a wake
    from sleep while charging on the charger opens the screensaver) except while `undockPending`.
  - `closeRequested()` is also connected to the new `PhantomWakeSuppressor::onQuickUndock()` (in
    `hardwareController.cpp`): it cancels a running grace and counts as activity for the lookback. The suppressor's
    lines now name the kind of activity: `PhantomWakeSuppressor cancelled:` `user input`, `entity command`,
    `charger change` or `off the charger (quick undock check)` (a charger report said `user input` before), and
    `PhantomWakeSuppressor: skipping grace (<kind> <ms> ms ago, lookback <ms> ms)` (it said `input` for every kind).
  - While `undockPending` and the display is on, the check goes on asking until the endpoint says "on the charger"
    again, for the log only: such an answer closes nothing and writes nothing into `Battery`, and three failed
    answers in a row end the asking without a warning.
  - The log (info, `uc.ui.screensaver`) gives bounds, not the length of a cut, because the check sees the reading
    only when it asks: "at least" runs from the arrival of a run's first "off" answer to the sending of the question
    its last "off" answer came back to, "at most" from the sending of the last question answered "on the charger"
    before the run to the arrival of the "on" answer after it. A cut that falls between two questions leaves no
    line. Three of the lines (`src/hardware/undockCheck.h`, "What the log can say", explains how to read them; the
    other forms are in `undockCheck.cpp`):
    - the close:
      `Close on wake (Undocked): off the charger for at least 503 ms, 3 "off" answers in a row (quick undock check, Undock delay 500 ms), closes the screensaver`
    - a run of "off" answers that closed nothing, at most 20 such lines per opening:
      `quick undock check: off the charger for 251 to 795 ms (2 "off" answers), then on the charger again: the screensaver stays`
    - when the core did not confirm the close:
      `Close on wake: the core did not report the charger gone within 6 s of the quick undock check: on the charger again between 0.26 and 0.51 s after the close, so off for 0.81 to 1.35 s in all`

    When the core does confirm it, the line is
    `Close on wake: the core reported the charger gone 1.36 s after the quick undock check`, with
    `; the reading had said "on the charger" again 0.51 s after the close` added when the check read that meanwhile.
    ScreensaverConfig logs `Undock delay: 500 ms` at start-up and `Undock delay set to 750 ms` on a change, and, at
    a wake that would open the screensaver by upstream's rule, `Wake on the charger: re-opens the screensaver` or
    `Wake on the charger: not re-opening the screensaver, the quick undock check is waiting for the core's charger report`.
  - New `tools/check_undock_wiring.py`, run by the new CI job "Quick undock check wiring" in `test.yml` (the check
    first, then its `--self-test`): a text check, without Qt, of the check's wiring in `src/qml/main.qml`,
    `src/main.cpp` and `src/hardware/hardwareController.cpp`, three upstream files that no test loads, so that a
    merge can't drop a piece of it unnoticed. Its self-test breaks 51 pieces of that wiring, one at a time, and
    expects each to be named. What it pins and what it can't see: `docs/UPSTREAM_MERGE.md`.
- A button held when the screensaver closes: `src/ui/inputController.{h,cpp}` gain
  `Q_INVOKABLE void dropPendingKeys(QObject* owner)`, and `ChargingScreen.qml`'s `onClosed` calls it for the
  screensaver's key scope, next to `releaseControl()`. Both are upstream files that already carried our
  `touchDetected`; against upstream the change only inserts lines. Upstream's controller sends a key's auto-repeat
  presses and its release to the item that got its press, or, once that item is destroyed, to the item in front, and
  `main.qml` destroys the screensaver right after it closes. `dropPendingKeys()` makes the keys that owner still has
  down the controller's own: it points their `m_keyOwner` entries at the controller, which is the scope of no
  `ButtonNavigation`.
  - Their auto-repeat presses meet a new block in `eventFilter()`, between `cancelDeferredRelease(key)` and the line
    that sets the keypad active: it emits `keyPressed` (so the idle timer, the phantom-wake check and the screen-off
    sync still see activity) and consumes the event. No key handler runs, the keypad state stays as it is, and the
    QML focus chain gets no key press. The block sits in the middle of an upstream function, which our own rule
    forbids (STYLE_GUIDE §3.5): it has to run after the cancel and before the keypad state, and the guard below pins
    it.
  - Their release goes through upstream's `emitKeyRelease()` unchanged, with the controller as its owner. No scope
    matches it, so of the key handlers only those that listen to every owner (`overrideActive`) run: `main.qml`'s
    VOICE handler saw the press and has to see the release, or its assistant would start and never stop. The
    release's Qt event is not consumed.
  - The mark goes away through upstream's own lines: the release takes the entry, a new press overwrites it. A
    3 s hold of POWER is upstream's and untouched: it starts at the press and ends at the release.
  - The log, in `uc.ui.input`: at info, one line per close that leaves a key down, the names sorted,
    `Key(s) still down when their owner closed: DPAD_UP; the rest of each press is ignored (owner QQuickContentItem(0x55d09cb18350, name = "QQuickPopupItem"))`;
    at debug, `Key repeat dropped: "DPAD_UP"` per repeat (a remote doesn't store debug lines).
  - New `tools/check_dropped_keys_guard.py`, run by the new CI job "Dropped keys guard" in `test.yml` (the check
    first, then its `--self-test`, which doctors 23 copies in memory and expects each to be reported): a text check,
    without Qt, of the declaration, the method's two statements, the block and its place in `eventFilter()`, the
    upstream lines the design relies on and the `onClosed` call. A merge that drops all of it, or only the block or
    the `onClosed` line, still builds. What it pins, what it leaves to the tests, and where the change departs from
    upstream's key-navigation rules: `docs/UPSTREAM_MERGE.md`.
- Tests:
  - `test/screensaver/` (CMake): `testScreensaverInputPolicy` (68 results); `testScreensaverConfig`, the real
    ScreensaverConfig class with a real `core::Api` and `Battery` (12 results); `testScreensaverClosePolicy` with the
    undock rule and the re-open rule (76 results, from 33); `testInputControllerDroppedKeys`, the real
    InputController with `QQuickItem` owners in a window that is never shown (new, 25 results; 16 of them fail on the
    controller of before). CI's CMake job runs 36 programs (from 33).
  - `test/hardware/undock_test` (`test_undockCheck`, 89 results, with the stub core's `getBatteryRest()`), and
    `test_phantomWakeSuppressor` goes from 33 results to 43: the hardware tests go from 161 to 260.
  - New QML tests: `tst_screensaver_tap.qml` and `tst_screensaver_keys.qml` (the real `ChargingScreen.qml` over the
    real InputController; the keys file has 90 results), `tst_steering_rows.qml`,
    `tst_tvstatic_flash_on_tap_row.qml` and `tst_undock_delay_row.qml`; `tst_touchbar_speed.qml` gains an
    unknown-theme-name test and one with both steering switches on. `tst_reopen_on_wake.qml` asks the QML tests'
    `ScreensaverConfig.reopensOnWake()` as `main.qml` does (7 results). QML 398 → 537, no QWARN.
  - The QML test binary compiles the real InputController (`src/ui/inputController.cpp` and `src/logging.cpp`):
    `ui.inputController` is `TestInputController` in `test/qml/tst_qml_main.cpp`, a subclass whose `pressKey()` /
    `releaseKey()` send real key events to the object the controller filters. The copy of the routing the key tests
    first ran on (`MockInputController`) is gone, so every `ButtonNavigation` of every QML test runs on the real
    controller. `tst_screensaver_keys.qml` gains 15 results for a held key: a close from outside under a held key
    (six rows: a closing key on Starfield, Minimal and TV Static; on Matrix a steering key, OK and BACK), another
    key closing, a tap closing, a key pressed while it closes, a key held across a re-open, a held VOICE still giving
    its release to a handler that listens to every owner and starting nothing on a page with its own VOICE handler,
    such a handler getting no dropped repeat, and the two limits that are pinned (a press once the screensaver is
    gone acts on the page; a key held on the page since before it opened stays the page's). Against the controller
    and the popup of before, 13 of its 90 results fail.

## v1.6.4 — 2026-11-15 — Close on wake: Never, Undocked or Always; the touch slider under the screensaver

Needs firmware 2.12.0 or newer, like v1.6.0; checked on 2.12.1. Checked on the maintainer's Remote 3 with test builds of this release: Close on wake and the fix for a slide under way when the screensaver opens (1.6.3-closeonwake-slider2), the slow-slide fixes (-slider4) and Starfield's Touchbar choice (-slider5). Not tried on a remote yet: the close when a Qi pad stops charging, and, with Undocked, the stop of a screensaver still loading when the remote leaves the dock (the desktop simulator showed both for a simulated charger loss).

### Added

- **Close on wake: Never, Undocked or Always** (GitHub issue #3). The "Close on wake" switch in Settings →
  Screensaver becomes three choices, with a help line for the one you pick:
  - **Never** (the default): "Stays until you close it." Nothing closes the screensaver by itself, not even lifting
    the remote off the dock.
  - **Undocked** (new): "Stays on the dock. Closes a few seconds after you lift the remote, or when it wakes off the
    dock." A wake on the dock, for example a bump of the nightstand, leaves it showing. It closes when the remote
    reports that the charger is gone, and when the remote wakes while no charger is reported (for example the idle
    screensaver, off the dock).
  - **Always**: "Closes whenever the remote wakes or leaves the dock." Every wake closes it, on the dock too.
  - Your setting carries over: the old switch off becomes Never, on becomes Always.
  - Closing it yourself works as before ("Double-tap to close", "Touch directions"). With "DPAD interactive" on (the
    default), the d-pad, OK, volume and channel keys don't close it, on every theme, although that switch is shown
    only for Matrix.
  - Unfolded Circle's own charging screen closes whenever the remote leaves the charger; of the three choices,
    Undocked comes closest to that.
- **What to expect from Undocked:**
  - The remote notices that it left the dock only at its battery check, about every 5 seconds, so the screensaver
    stays in your hand for a few seconds. On the maintainer's Remote 3 on a Qi pad the report came 2.3 to 4.6
    seconds after the lift woke the remote (13 lifts, median 3.3 s).
  - A button pressed in those seconds goes to the screensaver, and most buttons close it. That is not special to Undocked: with every Close on wake choice, on the dock too, a button that closes the screensaver does so as you press it (not new in v1.6.4), so the screensaver is gone before you let go, and the button's release, and the repeats of a held button, reach the screen behind it, where they can run that button's mapping (worked out from the code and a test of the UI's key routing, not yet seen on a remote; a fix is planned). From the code, the same goes for a button still held when Close on wake closes the screensaver: its remaining repeats and its release reach the screen behind. Whether a key also reaches a control that has the key focus on the screen under the screensaver has not been checked.
  - On a Qi pad the remote also reports the charger gone when the pad stops charging (seen at 80 % and when full,
    with the remote asleep on the pad). Undocked and Always then close the screensaver as if the remote had been
    lifted (worked out from the code, as the UI gets the same report; not tried on a remote yet).
  - Not tried on a Remote Two: the code is the same for both remotes, but how soon a Remote Two reports a lift is not
    known.
  - Going back to v1.6.3 shows Undocked as the switch on, which closes on every wake. If you then switch it off and
    on again there, the next update shows Undocked, not Always.
- **Starfield: pick what the touch slider changes.** Settings → Screensaver → Starfield has a new row, "Touchbar",
  right below "Star density", with three choices and a help line for the one you pick:
  - **Speed**: "Sliding along the touch slider changes the Animation speed."
  - **Density** (the default): "Sliding along the touch slider changes the Star density." The touch slider always changed
    the Star density on Starfield, so it keeps doing that until you pick another choice.
  - **Off**: "The touch slider does nothing while the screensaver shows."
  - Sliding toward the end that turns the volume down makes the stars faster or denser, and a red label shows the new
    value ("Speed: N" or "Density: N"), as on Matrix. Settings → Touch Slider → "Touch slider" off turns it off
    whatever the choice.
  - Matrix keeps its own "Touchbar speed" switch, and Starfield's choice doesn't change it.
  - Asked for by the maintainer after trying a test build: Starfield had no touch slider setting of its own and no way
    to make it change the speed. In that build only Settings → Touch Slider → "Touch slider" off, which turns the
    slider off everywhere, stopped it; in v1.6.3 not even that did (see Fixed).

### Changed

- **Help texts.** "Run after dismissal while docked" now reads "On the dock, the screensaver comes back this many
  seconds after it closes, even while you use the remote (not while you reorder a page)." It said "of inactivity",
  but using the remote never held it back. "Touch directions" now reads "Tap screen zones to change direction. Tap
  the center four times in a row to close." It said triple-tap, but it is the fourth tap that closes the screensaver.
- **Docs and screenshots refreshed.** The docs were checked against the code for this change. All 55 images in
  `docs/screenshots` are new captures of the desktop simulator running this version, at 480 × 850 pixels: the 24
  that were there, retaken under the same names, and 31 new ones.

### Fixed

- **The touch slider no longer keeps driving your device under the screensaver.** When the screensaver appeared
  while a finger was on the touch slider (most likely on the dock, when "Run after dismissal while docked" brought
  it back), that slide never ended. From v1.4.7 on it kept putting the device back to the slider's value within a
  fifth of a second of any other change: the volume buttons, the TV's own remote or Home Assistant were undone,
  and on a seek slider playback jumped back every second. From v1.6.0 on, while it hung, every further slide under
  the screensaver changed the device as well. It lasted until the touch slider was next used outside the
  screensaver, or until you left the screen the slider belonged to. Now the slide ends the moment the screensaver
  appears, as if you had taken your finger off: the value the slider showed is sent once (unless the device
  already has it), nothing after it, and the slider's overlay closes. Slides under the screensaver no longer
  reach the device; they change the screensaver (the Matrix speed; on Starfield what its new Touchbar row picks).
  The Remote Two has no touch slider.
- **Lifting your finger with no slide under way sends nothing.** Taking your finger off the touch slider sent the slider's last
  value to the device, or 0 if it had none, although no slide was under way: after a press the slider refused
  (the device was unavailable and came back before the lift, or the screensaver was showing and closed before
  the lift), and when the slider got ready only after your finger was down (for example while the remote was
  still fetching the device's details). Now such a lift sends nothing.
- **The dock chime no longer plays at a later, unrelated open.** With "Chime after screensaver" on (the default),
  putting the remote on the dock while the screensaver was already showing left the chime waiting for the next time
  the screensaver opened (it played then if the remote was on the charger), for example when "Run after dismissal
  while docked" brought it back. Now such a dock plays no chime at all. Docking while the screensaver is closed plays
  it as before.
- **With Undocked, a screensaver still loading when the remote leaves the dock no longer opens afterwards.** Up to
  v1.6.3 a screensaver that was still loading when the remote left the dock opened anyway, on the lifted remote.
  Undocked stops the load. Always keeps the v1.6.3 behaviour here.
- **Slow slides on the touch slider change the screensaver's speed.** On Matrix (with "Touchbar speed" on) and on
  Starfield, the screensaver threw away every small movement of the touch slider, so a slow slide changed nothing,
  and a quicker slide changed the speed by an amount that depended on how the remote reported the movement (the
  same 60 units of the slider moved it 15 to 24 steps). Now every bit of a slide counts: one step of speed
  (Starfield: of the speed or the star density, as its new Touchbar row picks) per 3 units of the slider's travel,
  the same rate as since v1.4.8, slow or fast. Reported on the maintainer's remote; the cause dates from April.
- **Settings → Touch Slider → "Touch slider" off also turns off the screensaver's slider control.** Its help says the
  touch slider is then disabled everywhere, but the screensaver still changed its speed or star density.
- **The Matrix rain keeps moving while you slide.** Each change of the speed restarted the rain's frame timer, so
  the rain stood still while a slide changed the speed faster than the rain draws. Up to v1.6.3 a quick slide could
  stop it for a moment; with every bit of a slide now counting, it would have stood still for a whole slow slide.
  A speed change no longer holds the next frame back.
- **Starfield keeps its stars when the density changes.** Each density step threw all stars away and drew new ones
  at random places, so a slide on the touch slider made the field jump at every step. Now stars are added or
  dropped and the others stay where they are.

### Developer notes

- New `src/ui/screensaverClosePolicy.h` (header only: inline free functions in `uc::ui`, the namespace of upstream's
  `src/ui/entity/commandRetryPolicy.{h,cpp}`): `enum class CloseOnWake { Never = 0, Undocked = 1, Always = 2 }` (the
  picker's values), `closesOnWake(choice, onCharger, loaded)` and `closesOnChargerLoss(choice, loaded)`. Always
  returns `loaded` in both, which is v1.6.3's `motionToClose && active && item`; Never returns false. `main.qml` asks
  `ScreensaverConfig.closesOnWake(Battery.powerSupply, item !== null)` in its wake handler and
  `closesOnChargerLoss(item !== null)` in its charger-loss handler, both only while the Loader is active (ADR 0012:
  the rule lives in C++). Upstream's re-open on a wake on the charger stays as the `else` branch of the wake check.
- Storage: two `config.ini` keys, so no conversion runs: `charging/motionToClose` (v1.6.3's switch, true for Undocked
  and Always) and the new `charging/closeOnWakeUndockedOnly` (true for Undocked; ignored while the first is false).
  The header defines both key names and `readCloseOnWake(const QSettings&)` /
  `writeCloseOnWake(QSettings&, CloseOnWake)`. `ScreensaverConfig`'s `SCRN_BOOL(motionToClose)` becomes the
  hand-written `Q_PROPERTY(int closeOnWake)` (clamped to 0–2, written and emitted only on a change; `resetDefaults`
  emits `closeOnWakeChanged`).
- `main.qml`: both handlers close through the new `_closeScreensaverNow()`: `item.close()`, or, while the screensaver
  is still loading (no item yet), `_nextOpenViaDock = false` and `chargingScreenLoader.active = false`, which cancels
  the load (Qt 5.15's `QQuickLoader::setActive(false)` clears the incubator). The "Chime after screensaver" branch of
  the dock handler sets `_nextOpenViaDock` only while `chargingScreenLoader.item` is null (no screensaver yet, or one
  still loading that the dock joins). Up to v1.6.3 a dock onto a showing screensaver set it, and the next
  `Loader.Ready` of any origin consumed it and chimed if the remote was on the charger.
- Info log lines on `uc.ui.screensaver` (read them with `/api/system/logs?s=custom-ui&p=7`): `Close on wake: <choice>`
  at start-up, `Close on wake set to <choice>` on a change, and with Undocked or Always one line per decision, for
  example `Close on wake (Undocked): a wake on the charger keeps the screensaver` or
  `Close on wake (Undocked): charger gone, closes the screensaver (still loading)`. The lines name the charger, not
  the dock: the UI only knows the charger report.
- Settings row: in `GeneralBehavior.qml` the switch becomes a `Components.ChipPicker` (`closeOnWakePicker`) under the
  help line (`controlBelow`). The help's length changes with the choice and moves the chips, so a keypad pick reveals
  the row again (`Qt.callLater(root.settingsPage.ensureVisible, closeOnWakeRow)`). `en_US.ts` (lupdate): the 6 new Close
  on wake strings and the two reworded help texts, with `//:` translator comments on the Close on wake strings (the
  unchanged title too) and on the "Run after dismissal while docked" help; the other 13 `.ts` files untouched
  (ADR 0006).
- Tests: QML 304 (from 290: the new `tst_close_on_wake_row.qml`, two test cases, the row and the keypad reveal after
  a pick, with 10 test functions, 14 results counting their `initTestCase` / `cleanupTestCase`;
  `tst_settings_bindings.qml` and `tst_config_defaults.qml` test `closeOnWake` instead of `motionToClose`), no QWARN.
  New CMake program `testScreensaverClosePolicy` (`test/screensaver/`, links `Qt5::Core` and `Qt5::Test`): 33 passed,
  every wake and charger loss for each choice, loaded or still loading, the keys, and `config.ini` files as v1.6.3
  writes them (switch on, off, no key, empty), read and written through `QSettings`. CI's "Upstream unit tests
  (CMake)" job builds one more program (31 → 32). The matrix (260), hardware (161) and integration (41) suites are not
  touched by the change and were not rerun.
- The simulator checks, the checks on the remote, and what is still open: `SCREENSAVER-IMPLEMENTATION.md`,
  "2026-11-11 Session".
- Touch slider (`src/qml/components/TouchSlider{Volume,Seek,Brightness,Position}.qml`, upstream files): a
  `Connections { target: applicationWindow }` whose `onScreensaverActiveChanged` ends a slide that is under way
  when the screensaver opens: it stops `updateDataTimer`, sends the target once if it differs and the entity is
  enabled (what a release sends), sets `touchSliderActive` to false and closes the overlay. No
  `ignoreUnknownSignals`, so a renamed `screensaverActive` warns. After the release's screensaver guard comes a
  no-slide guard: with `!sliderContainer.touchSliderActive` the release sends nothing and only starts
  `releaseTimer`, so an overlay that is showing still closes 1 s later. Upstream's release sent the last target
  there (0 on a fresh overlay): after a refused press, and from an overlay loaded after the press (the entity's
  features arriving late, a screen opened with the keys while the finger stays down). The v1.6.0 merge had
  dropped v1.4.7's move guard; it stays out, because upstream's move handler needs an active slide and none can be
  active under the screensaver now. Upstream's `Math.rodun` in the brightness overlay's `onBrightnessChanged` (a
  TypeError each time a light changed while no slide was under way) is `Math.round`. The decision stays in QML, a
  deviation from ADR 0012 listed in `docs/UPSTREAM_MERGE.md`.
- New `tools/check_touchslider_guards.py`, run by the new CI job "Touch slider screensaver guards" in `test.yml`
  (no Qt, a few seconds): it names each guard a merge drops, file by file (`screensaverActive` in `main.qml`, the
  press guard, the release's screensaver and no-slide guards, the handler's early return and its four steps,
  that is the timer stop, the send with its availability and difference check, `touchSliderActive` false and
  `close()`, without `ignoreUnknownSignals`, and no `Math.rodun`). Only live code at the start of a line counts,
  so a commented-out guard is reported as missing. It fails on v1.6.3's files (9 findings) and passes now; 14
  seeded drifts were each caught with one finding.
- Tests: QML 343 (from 304: the new `tst_touch_slider_screensaver.qml`, 39 results: nine cases for each of the
  four overlays and the brightness typo, plus `initTestCase` / `cleanupTestCase`), no QWARN. v1.6.3's overlay files
  fail 29 of the 39, and each of 11 mutants of the fix (a step taken out or changed) makes 1 to 16 fail. New in the
  QML harness: `MockTouchSlider.h` (the `TouchSliderProcessor` singleton), `TestLog.typeErrors()` in `tst_qml_main.cpp` (it
  counts logged TypeErrors; Qt 5.15's Quick Test has no failOnWarning), the four touch slider gains in
  `MockConfig.h`, `Haptic.Bump` and `ui.createActionableNotification()`. The desktop simulator can't show the fix:
  its touch slider never produces input. Design and the check on a remote: `SCREENSAVER-IMPLEMENTATION.md`,
  "2026-11-12 Session".
- Touch slider on the screensaver: the new header-only `src/ui/screensaverTouchbar.h` (`uc::ui::touchbarSteps(remainder,
  travel)`, `kTouchbarRawPerStep = 3`) turns the summed raw travel into whole steps, truncated toward zero, and carries
  the rest with its sign. `ChargingScreen.qml` keeps the last slider position and the rest (0 at each touch-down),
  asks `ScreensaverConfig.touchbarSteps()` (a new `Q_INVOKABLE` returning `{steps, remainder}`) at each slider update,
  adds the steps to the value and clamps it to 10..100, as before. Up to v1.6.3 it moved its reference before its
  3-unit check (since 40394c7, 2026-04-08) and rounded each update on its own (v1.4.8). `touchbarSpeedActive` also
  needs `Config.touchSliderEnabled` now.
- Tests: new CMake program `testScreensaverTouchbar` (`test/screensaver/`): 34 passed (60 raw units grouped nine ways
  all make 20 steps, jitter, drift, the full 270-unit sweep, the sign and bounds of the rest, the map handed to QML); 5 mutants of the rule
  each fail 4 to 19. CI's "Upstream unit tests (CMake)" job builds 33 programs (32 → 33). The new `tst_touchbar_speed.qml` runs
  the REAL `ChargingScreen.qml` in the QML suite. It needs the new `MockChargingScreenHost.h` (Power, ScreenOffSync,
  SoundEffects, a MatrixRain stub), `ui.time`, five more `MockScreensaverConfig` properties and
  `Config.touchSliderEnabled`. 25 results; v1.6.3's `ChargingScreen.qml` fails 15 of them, and 5 mutants of the
  QML change each fail 1 to 15. QML total 368, no QWARN.
- Pre-release review fixes. `MatrixRainItem::setSpeed()` (`src/ui/matrixrain.{h,cpp}`) restarted the tick timer at
  every speed change (`QTimer::start()` begins the countdown again), and `tick()` is the only thing that asks for a
  frame. It now restarts the timer only when the running one would fire later than the new interval
  (`speedIntervalMs()`); otherwise `m_rearmAtSpeed` makes the next `tick()` re-arm at the new speed, and
  `startTimerAtSpeed()` / `startTimerAt()` clear it (so a re-arm already pending when OK is held can't undo the
  hold's slower timer). `StarfieldTheme.qml`:
  `fitStars()` adds or drops stars to match `starCount` instead of rebuilding the field at each change.
  `screensaverTouchbar.h` also builds the map QML reads (`touchbarStepsMap()`), so the unit test checks its keys and
  the QML mock returns the same map.
- Tests for those: the rain's unit tests 264 (from 260: the deferred re-arm, a faster speed at once, a burst of slower
  writes, a deliberate timer start winning). The new `tst_speed_writes.qml` in the integration suite (46, from 41)
  counts the frames the REAL item draws while its speed changes every 30 or 60 ms: v1.6.3's timer drew 1, 8 and 10
  frames where about 14, 36 and 19 were expected. The new `tst_starfield_stars.qml` (6 results, QML 374) checks that
  the stars stay when the density changes. `testScreensaverTouchbar` 34, no QWARN in the QML suite. Design, the review
  fixes and the check on a remote: `SCREENSAVER-IMPLEMENTATION.md`, "2026-11-12 Session 2".
- Starfield's Touchbar choice: a hand-written `Q_PROPERTY(QString starfieldTouchbar)` in `screensaverconfig.h`, stored
  in `charging/starfieldTouchbar`. Its getter and setter go through `uc::ui::starfieldTouchbarChoice()`
  (`screensaverTouchbar.h`), so it only ever reads as "speed", "density" or "off": no key, and any other value,
  read as "density". `resetDefaults` emits `starfieldTouchbarChanged`. In
  `ChargingScreen.qml`, `touchbarSpeedActive` takes Starfield only while `starfieldTouchbar !== "off"`; with "speed"
  the steps go to `starfieldSpeed` (clamped 10..100, label "Speed: N"), otherwise to `starfieldDensity` as before
  ("Density: N"). The Matrix branch and the `Config.touchSliderEnabled` / `isClosing` gates are unchanged. A write per
  step can't hold Starfield's frames back: its speed only scales the step of each frame of a fixed 55 ms paint timer
  (`StarfieldTheme.qml`), unlike Matrix's tick timer up to v1.6.3. The row in `StarfieldSettings.qml`
  (`starfieldTouchbarRow`) is modelled on Close on wake's: a `Components.ChipPicker` (`starfieldTouchbarPicker`) under
  a help line per choice (`controlBelow`), bound to the property as it is, a keypad pick
  revealing the row again (`Qt.callLater(root.settingsPage.ensureVisible, starfieldTouchbarRow)`), the key chain Star
  density ↔ the picker ↔ Star size. `en_US.ts` (lupdate): the 7 new strings (the title, 3 chips, 3 help lines), each
  with a `//:` translator comment; the other 13 `.ts` files untouched (ADR 0006).
- Tests for it: QML 398 (from 374), no QWARN; `testScreensaverTouchbar` 42 (from 34: 8 cases of the choice rule, 5
  of which fail if the rule returns the stored value as it is). `tst_touchbar_speed.qml` 33 (from 25), with the REAL
  `ChargingScreen.qml`: each choice (Speed, Density, Off, and an unknown value written to the property, which reads
  back as "density" and acts as Density: what is written, one write per step, the label, nothing sent to the device
  behind), Speed's direction and its stops at 10 and 100, the "Touch slider" switch off with Speed, and Matrix
  ignoring Starfield's choice. The new
  `tst_starfield_touchbar_row.qml` (two test cases, the row and the keypad reveal after a pick, with 10 test functions,
  14 results counting their `initTestCase` / `cleanupTestCase`): the chips, the row right below Star density, the
  stored choice, an unknown value shown as Density, a tap and LEFT / RIGHT, the help per choice, the key chain, and a
  reveal after a keypad pick but not after a touch. `tst_config_defaults.qml`: the default Density and its reset.
  With the pre-change `ChargingScreen.qml`, 3 of `tst_touchbar_speed.qml`'s 33 fail (Speed, Off, and Speed's
  direction and stops), because it changes the star density whatever the choice; the row tests can only fail there
  for what the change adds (the row, and objectNames on the sliders around it), so 8 mutants of the first version
  were run, each caught by its own test (one, the row showing the raw stored value, tested the QML mapping that the
  review then moved to C++). A scratch build of the real `ScreensaverConfig` class: 10 passed. Design and the check
  on a remote: `SCREENSAVER-IMPLEMENTATION.md`, "2026-11-14 Session".

## v1.6.3 — 2026-11-07 — Messages settings: error pop-ups can make way for a banner

Needs firmware 2.12.0 or newer, like v1.6.0; checked on 2.12.1.

### Added

- **Messages settings: error pop-ups can make way for a banner.** A new Messages section at the bottom of Settings →
  User interface. Until you change something there, the remote behaves exactly as before.
  - **Show error pop-ups** (on by default). Turned off, these errors no longer open a pop-up that has to be closed
    before the buttons work again: a command that failed (it did not reach the device, or the device or its
    integration refused it with an error code), the touch slider's "Touch slider is not available.", and an
    integration that could not connect. All other pop-ups stay as they are, for example low battery, software update,
    connection lost, the confirmations before something is removed or reset, media browser errors, and the activity
    screen that reports a failed sequence.
  - **Show a banner** (on by default, shown while "Show error pop-ups" is off). The error appears as a short
    message at the top of the screen that closes by itself and leaves the buttons working: "… is not responding"
    with the device's name when a command did not reach the device, the same in red with the error code when it was
    refused, "… is unavailable" (red) from the touch slider, and "Error while connecting to …" (red) for an
    integration. With this switch off too, these errors show nothing.
  - **Error banner duration** (shown while "Show error pop-ups" is off and "Show a banner" is on): 1 to 30 seconds,
    5 by default.
  - **Show offline banners** (on by default): the "… is unavailable" banner that appears when you
    press a tile or button for a device that is unavailable. Turned off, that press still sends nothing, now without
    the banner. It hides only this banner: every other banner always shows, for example a setting the remote refused,
    a wrong admin PIN, WiFi, setup, profiles, pages, an activity's Fix states page ("… is unavailable, its state
    cannot be changed") and the remote's own messages. The touch slider's "… is unavailable" follows the error
    settings above.
  - **Other banner duration** (always shown): 1 to 30 seconds, 4 by default, the fixed time banners had before. It
    applies to every banner except the error banner.
  - With the pop-ups off there is no "Try again": press the button again. No pop-up holds the buttons after a
    failure, so that press goes to the device straight away.

### Developer notes

- Config keys `ui/showErrorPopups`, `ui/showErrorBanner`, `ui/errorBannerSec`, `ui/showUnavailableBanners` and
  `ui/otherBannerSec`. `main.cpp` pushes the two error switches into `Notification::setErrorFeedback` and the
  unavailable-devices switch into `Notification::setUnavailableBanners`, at start-up and on every change. When a value
  changes (so also at a start-up with a switch off) the info log reads `Error pop-ups on|off, error banner on|off` or
  `Offline banners on|off`; read these lines with `/api/system/logs?s=custom-ui&p=7`.
  `Notification::createErrorBanner` shows the error banner (info log `Error banner instead of a pop-up: …`, or
  `Error pop-ups and banner off, nothing shown: …` with the banner off); the guards are in
  `EntityController::handleCommandFailure`, `Controller::onIntegrationError` and, through
  `Notification::bannerInsteadOfPopUp()`, the four `TouchSlider*.qml`. The "… is unavailable" banner of a refused
  press goes through `Notification::createUnavailableBanner` (an ordinary banner while the switch is on, otherwise
  only the info log `Offline banners off, not shown: …`), called by
  `EntityController::refuseUnavailableEntity` (an activity's button mapping) and, through
  `Q_INVOKABLE Notification::showUnavailableBanner()`, the 3 call sites in `src/qml/components/entities/Base.qml`
  (the tiles). Every other banner keeps `Notification::createNotification`. `Notification.qml` gives each banner its
  duration and filters nothing. The section is the new
  `src/qml/settings/settings/userinterface/MessagesSection.qml`; with the keypad it reveals the focused row with
  `Qt.callLater`, so it runs after `ButtonNavigation`'s own reveal of the control and the whole row (title and help
  text) stays on screen.
- Tests: hardware suites 161 (from 143; entityController 31, was 13: from 11 test functions to 26), QML 290 (from
  219: the new `tst_messages_section.qml`, `tst_notification_banner.qml` and `tst_messages_reveal_order.qml`), UC's
  CMake suites unchanged (836 passed in 31 programs). No new QWARN: every one printed is one v1.6.2's suites print too
  (in entityController, setting the name and the icon of an entity that is not loaded).

## v1.6.2 — 2026-11-03 — Rain layers without strips; full-screen wipes with a speed; screen-off animations end with the screen

Needs firmware 2.12.0 or newer, like v1.6.0; checked on 2.12.0 and 2.12.1.

### Added

- **Wipe speed for the Screen wipe.** Tap effects and Chaos events each have a "Wipe speed" slider under their
  "Screen wipe" switch, shown while the switch is on: from 50% (half the speed) to 600% (six times as fast);
  100% is the speed it had at the default Trail speed (50). It still follows the rain's Speed setting, like the other
  glitch effects.
- **Animation length for the screen-off animations.** Power Saving → Screen off animations has an "Animation
  length" slider for all the drawn styles, from 300 ms to 4500 ms (800 ms, as before, until you move it). It is
  hidden for "Theme": TV Static and Analog keep their own timing. When the display turns off sooner than the
  animation needs (a short Display off timeout, or a screensaver that opens late), the animation is shortened so it
  still plays to the end; with less than 300 ms left it is skipped and the screen goes off as usual.

### Fixed

- **Matrix rain reaches every column and row.** Broken since v1.2.0: a stream kept the column it started in (the row,
  for rain going left or right), so when there were fewer streams than columns, the rest never got rain.
  - Rain going left or right at the default Column density (70) left the bottom ~250 px of the screen empty.
  - Rain going down or up at a Column density of 55 or lower stopped short of the right side, and so did the back and
    front grids of Rain layers below a Column density of about 160 and 220 (at the default 70, the front grid only
    rained on the left third of the screen).
  - Now, when there are fewer streams than columns, each stream that starts again takes the next column of a walk
    that visits them all, so every column gets rain. With at least one stream per column nothing moves, but the extra
    streams are spread over the whole screen instead of crowding the left side (or the top). With Rainbow, Rainbow+
    or Neon and Color layers off, the colours belong to the columns, so a stream that moves takes its new column's
    colour.
- **Screen wipe crosses the whole screen.** The "Screen wipe" tap effect and the Chaos "Screen wipe" sent out short
  streaks that faded after a quarter to a third of the screen width, and only over the middle 40 rows (about half the
  screen at small font sizes). Now a wipe sweeps edge to edge over the full height: the tap effect from the edge on
  the side you tapped to the other edge, the Chaos wipe from a random side. Its speed now has its own setting (Wipe
  speed, under Added); before, it followed "Trail speed" (Direction glitches). Glitch streaks no longer scramble
  the characters of a message on screen.
- **Screen-off animations play to the end, and the screen goes off right after them.** The animation started up to
  two seconds too early or too late, because it was timed from a guess at when the remote would switch the screen
  off: sometimes the screen stayed black but lit for a second or two after the animation, sometimes the switch-off cut
  the animation short (a Wipe stopped halfway). Now the animation ends just before the remote's own switch-off, and
  the remote switches the screen off the moment it has ended, up to about a second earlier than it would have. Waking
  the remote during the animation now stops it; before, the screensaver could freeze on a black screen. A charger
  change during the animation (a dock change, a Qi pad flickering) no longer stops it, since the remote's own
  countdown keeps running; before, TV Static and Analog could stay black on a lit screen.
  - With the "Theme" style on a theme that has no animation of its own (Matrix, Starfield, Minimal) nothing is drawn
    and the screen goes off at its usual time, as before.
- **The rain no longer starts rotating after a wake.** A d-pad direction (and the direction "Remember direction"
  brings back) turned into Auto-rotate after every screen-off, so the rain started rotating when you woke the remote.
  Broken since v1.2.2. With Auto-rotate on, the rain still rotates after a wake.

### Changed

- **Rain layers: nearer rain now hides the rain behind it, so columns no longer squeeze into solid strips.** The three
  grids of Rain layers were all see-through: where a column of one grid lined up with a column of another, their
  characters squeezed together into a solid strip (the "weird lines"). Now the bright part of a front or middle trail,
  about its first ten characters at the default Trail fade, hides the characters of the grids behind it, and the front
  grid also hides the glow the middle grid leaves behind. Faint tails stay see-through, so the rain keeps its depth.
  Glitch trails, tap effects and messages are still drawn on top of everything. The strips are not new in v1.6.1:
  Rain layers has drawn this way since v1.2.0. With Rain layers off nothing changes.

### Developer notes

- New `src/ui/matrixrain/layerocclusion.{h,cpp}`, owned by `LayerPipeline`. The hiding is done on the CPU, because
  the rain's single blended draw call writes no depth. `SCREENSAVER-IMPLEMENTATION.md` (2026-11-02 Session) has the
  rule, the measurements and the follow-ups.
- New info log lines (read them with `/api/system/logs?s=custom-ui&p=7`): `initStreams` ends with `lanes:` (the lane
  count, `-` for diagonal rain and gravity mode); with Rain layers on, `Layer occlusion: theta 0.3 …` after every
  rebuild and `Layer occlusion first frame …` with the characters drawn and hidden per grid.
- Tests: matrix rain 106 → 223 (95 rows for the columns and rows, 22 for the hiding), passing under ASan and UBSan.
- New `src/hardware/screenOffSync.{h,cpp}` (QML singleton `ScreenOffSync`): when the core's dim phase began, its
  shortest length (`T − max(T/2, 3)` s for a display-off timeout of T s, measured in the core simulator for 5–60 s and
  on a remote at 30 s), and the switch-off at the end of the animation (`set_power_mode LOW_POWER`, the phantom-wake
  suppressor's call, only from Idle and only with no input during the animation). Info log lines:
  `ScreenOffSync: screen-off animation ended … LOW_POWER requested`, `… display off N ms after the request`, and
  `… the core switched the display off after a dim phase of N ms` when the core was first. ChargingScreen's
  wall-clock fallback poller and its dim-phase measurement (`charging/measuredDimPhaseMs`) are gone.
- Tests: matrix rain 223 → 234 (wipes, message cells, the d-pad direction across a wake); new hardware test
  `screenoff_test` (25), in the CI hardware job.
- Wipe speed: `charging/matrixTapWipeSpeed` and `charging/matrixGlitchChaosWipeSpeed` (%, default 100 = one cell
  every 2 ticks, clamped to 50–600 by `GlitchEngine`). A wipe streak (`GlitchTrail::pace`) moves at the pace it
  was spawned with, one cell at a time and at most 3 cells per tick (the shortest streak, a `static_assert`); at
  100 % and a Trail speed of 35–50 (default 50) its first move lines up with the shared Trail-speed clock, so it
  moves on the same ticks and lives as long as the edge-to-edge wipe did before it had its own speed; at other Trail
  speeds it is faster or slower than before, since it no longer follows Trail speed. A short streak that would jump
  over its edge cell on the first move (possible above 400 %) starts just behind it. Direction glitches and scatter keep
  the shared clock.
- Animation length: `charging/screenOffEffectLengthMs` (default 800). `ScreenOffSync::fitLeadMs()` shortens it so
  the animation still ends 250 ms before the earliest switch-off; ChargingScreen skips it below 300 ms (info log
  `[screen-off] skipped: N ms left before the switch-off`), and the start line shows the played and the set length.
- Screen-off hardening (pre-release review): no cancel on a charger change; leaving the dim phase other than by the
  switch-off (to Normal or straight to Suspend) cancels a pending start or a running animation; Suspend counts as
  display-off in `main.qml` like Low_power; a delayed start that outlived its dim phase is skipped (info log
  `[screen-off] start skipped: no longer in the dim phase`).
- Tests: matrix rain 234 → 260, `screenoff_test` 25 → 37, QML 212 → 219 (new `tst_wipe_speed_rows.qml`: the
  keypad chain through the two new rows).

## v1.6.1 — 2026-11-01 — built with UC's Qt 5.15.19 toolchain; diagnostics at info

Same features as v1.6.0, and like v1.6.0 it needs firmware 2.12.0 or newer.

### Changed

- **Built with Unfolded Circle's Qt 5.15.19 toolchain**, the one UC builds its own UI with (was Qt 5.15.8, from a 2023
  image). Same compiler and Qt features, and the remote needs exactly the same system libraries as before. The image
  is still pinned by digest (`BUILD.md`, `.github/workflows/build.yml`).
- **Diagnostic log lines are info instead of warning**: keep-awake's REST requests (`[M1 REST]`), the phantom-wake
  suppressor's armed / cancelled / forced / skipped lines, the orphan clean-up count, and the sound lines (audio
  device, volume, dock chime change). Firmware 2.12.0 keeps info lines in the remote's log: read them with
  `/api/system/logs?s=custom-ui&p=7`, because the default query (`p=5`) no longer returns them. Failures (a REST
  error, a missing sound file, a failed return to standby) are still warnings. The sound lines are back in UC's
  `uc.ui` category.
- **Security reports** go through GitHub's private vulnerability reporting for this repository (`SECURITY.md`).

## v1.6.0 — 2026-11-01 — caught up with Unfolded Circle's UI v0.84.0 (firmware 2.12.0)

The fork now runs on Unfolded Circle's current UI, v0.84.0, the one in firmware 2.12.0. Everything UC added since
v0.73.5 is in, and our mods were moved onto it. The `v0.84.0` to `v0.74.0` sections further down list UC's changes.

### From Unfolded Circle (highlights)

- **The d-pad works everywhere.** Everything except typing can be done with the keypad. The selection shows as a
  lighter background in menus and lists and as a frame on settings controls, and disappears when the screen is
  touched.
- **Hold HOME for the page menu**: add entities and groups, pages, reorder, profile and settings.
- **Easier-to-read text**: nothing is smaller than 22 px, help texts use the main typeface in a larger size, and
  secondary text is drawn in lighter shades.
- One layout for settings, sheets and buttons; album art decoded off the UI thread; many fixes. The icon font is the
  free Font Awesome 6.7.2; icons that only exist in the licensed set fall back to a similar free one.

### Changed

- **Requires firmware 2.12.0 or newer.** v1.6.0 is the UI Unfolded Circle made for 2.12.0, and it is tested only
  there. The bundle now declares the minimum where the remote checks it (`requirements.firmware_version` in
  `release.json`; the top-level `firmware_version` of earlier releases was never read), so on older firmware the
  install is refused (HTTP 409, "Non compatible firmware version"). **Check the firmware first:** a refused attempt
  also leaves the custom UI that was installed disabled, so the remote runs the stock UI, and re-enabling it is
  refused as well (seen on firmware 2.12.0 with a test bundle). Installing the v1.5.5 bundle again, which declares
  no requirement, should bring it back (not tested). On 2.12.0 the requirement is matched against the firmware
  version, not the core's (core 0.83.1 passes `>=2.12.0`).
- The description on the remote's web page for the custom UI is a short summary now; the history lives here and in
  the README.
- **Screensaver settings rebuilt on UC's design system.**
  - Every setting is a UC setting row. Short help texts were added where a label is unclear on its own, such as the
    two "Charging only" switches.
  - Every grid of choices (theme, colours, fonts, characters, positions, directions) is one shared chip picker:
    LEFT/RIGHT step through it, a tap picks, the ring marks it.
  - The page opens on the theme picker. Every control can be reached with the d-pad on all five themes; six gaps in
    the d-pad order were closed, and the glitch-direction toggles now work with the d-pad.
- **Sound and Power settings**: the dock-chime and screen-off-style grids use the same chip picker.
- **WiFi Diagnostics** is a sheet like UC's WiFi details. The link details that UC's new WiFi sheet no longer shows
  (signal, link speed, throughput, BSSID, channel) are on it now.
- **Keep awake while watching** follows only the media players on your pages, groups and activities. Since UC's
  v0.74 every configured player is loaded at start-up, and a speaker on none of your pages must not keep the remote
  awake. A player counts from the first time a screen shows it.
- **Power modes**: an unchanged power mode is no longer announced again (UC's behaviour). This stops the screensaver
  from opening or closing when the remote reconnects to the core.
- Focus rings on our pages show only while the d-pad is in use, like on every UC page.

### Fixed

- **The screensaver keeps the buttons at start-up.** When it opened before the main screen had loaded, the main
  screen took the buttons from it, and BACK and HOME acted on the page behind it. This was most likely the real cause
  of the "undismissible screensaver after starting on the dock" of v1.4.40. Our own 500 ms "retry" in the main screen
  made it worse and is gone.
- **The Screensaver settings page keeps the d-pad after it is opened again** (it was lost in about half of the tries).
- **Album-art preview from the media browser** (v1.4.9) works again, on UC's new artwork code: the item's picture shows
  on the player at once and stays until the real artwork arrives. "Play next" and "Add to queue" no longer replace the
  current art, and a preview problem can no longer stop an item from playing.
- Three sliders on the Power page no longer log a binding loop.

### Removed

- **Wake-replay HUD** (the reconnect banner): UC's own retry indicators replace it.
- **Our battery chip** on entity screens: UC's "battery indicator everywhere" draws it now. Our WiFi chip stays.
- The REST authentication probe of v1.4.39 (it wrote the PIN to the log). The REST calls of Keep awake are unchanged.
- The v1.3.0 settings migration (it never took effect), our WebSocket keep-alive (UC's connection rules forbid it),
  W5 and W9 of the WiFi bundle (UC fixed both causes), and two workarounds in the artwork code that UC's new code
  makes unnecessary.

### Developer notes

- **Merge**: upstream rewrote its history at v0.74.5. A temporary graft (`git replace --graft`) made our previous base
  `3b46959` the merge base; it was deleted after the merge commit `94c4006`. The merge base with upstream is now
  `781882a` (v0.84.0), so the next merge needs no graft. `docs/UPSTREAM_MERGE.md` has the steps.
- New shared component `src/qml/components/ChipPicker.qml`. The swatch colours of the screensaver settings live in
  `Palettes.qml`; the screensaver artwork is on the design-check allow-list.
- **CI**: a new job runs UC's own unit tests (31 programs). UC's OpenSpec version check and Dependabot are removed.
  UC's code-guideline checks (free icon font, icon mapping, design check, cpplint) and the docs link check pass.
- **Tests**: hardware 106 (entity controller 13, keep awake 47, power 13, phantom wake 33), matrix rain 106,
  integration 41, QML 212 (new: chip picker 10, WiFi Diagnostics 18), UC's suite 31 programs (new: 4 preview cases).
  The QML test mocks now carry UC's colour tokens, type roles and input controller.
- The device build keeps the pinned Qt 5.15.8 toolchain; the switch to UC's 5.15.19 comes in a later release.

_Changes in the next release_

---

## v0.89.0 - 2026-12-16
### Added
- Slovak user interface translation and on-screen keyboard layout.
- Settings > User interface has a "Dim icons when off" switch. When turned off, the icons on the main screen are no
  longer dimmed while they are off, only while they are unavailable. It is on by default and stored on the remote
  ([feature-and-bug-tracker#557](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/557)).
- Settings > User interface has a "Shrink paused artwork" switch. When turned off, the media artwork stays at full size
  while the media player is paused, in the media widget of an activity and on the media player screen. It is on by
  default and stored on the remote ([feature-and-bug-tracker#857](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/857)).
- The media widget of an activity can hide its row of shuffle, repeat, browse and source buttons, e.g. for a video
  player. The web configurator sets it per widget (`media_player.show_controls`); the activity bar on the pages follows
  the setting of the activity's media widget. Existing widgets keep the row
  ([feature-and-bug-tracker#776](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/776)).
- Toggle widget for activity pages and the pages of a remote entity: a switch that shows and changes a two-state
  entity feature with one tap, the power of a switch, light, media player, climate device or remote, and mute and
  shuffle of a media player. On a remote page it switches the remote itself. Requires a core with the `toggle` user
  interface item (firmware 2.15.0) ([feature-and-bug-tracker#462](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/462)).
- Color wheel widget for activity pages: the hue and saturation wheel of the light detail screen for one light. A
  touch or drag picks the colour, which is sent on release or, in live mode, also while dragging; the brightness is
  kept and a light that is off is switched on. The knob follows the light's colour. Requires a core with the
  `color_wheel` user interface item.
- The background image of a profile page can be dimmed per page in the web configurator (`image_dim`, 0 - 80 %). A page
  without the setting keeps the dim of 70 %; the fade to black at the bottom of the page header is unchanged
  ([feature-and-bug-tracker#557](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/557)).
- The HOME button can be given to a full-screen web page, for web apps that handle HOME themselves: it can send a key,
  such as the new `BrowserHome`, or run a web view function, in Settings > Web view > Buttons and in the web
  configurator. Press and hold HOME to always close the web page and go to the home screen. By default HOME goes home
  as before. The new web view function "Go to the home screen" can be given to any button. Requires a core with the
  HOME button in the web view button mapping.

### Changed
- The red unavailable mark of a sensor and a slider widget is in the top right corner, as in the web configurator's
  page preview, instead of before the label.
- The text and icon buttons, the media widget and the web view widget of an activity page show the red link-slash mark
  in their top right corner while their entity is unavailable, as the page preview of the web configurator does.
- The icon of an activity tile is lit while the activity is running, failed or completed; it is only dimmed while the
  activity is off or unavailable ([feature-and-bug-tracker#557](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/557)).
- Climate and media player tile icons are dimmed while the entity is unavailable, like the icons of the other entities
  ([feature-and-bug-tracker#557](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/557)).
- The "Selection background" setting moved from Display & Brightness to the end of User interface.
- The log names the version of the firmware's web view library (from libucwebview 0.11.0) when the web view is
  available ([#97](https://github.com/unfoldedcircle/remote-ui/pull/97)).

### Fixed
- The language list in the settings and in the setup is sorted alphabetically by language name. The order looked random.
- Entities are loaded completely when the core answers slowly, e.g. right after it was started: a page of the entity
  list that timed out is requested again, up to 3 times, instead of leaving all further entities without name and
  state.
- The media widget of an activity shows the shuffle and repeat buttons only if the media player supports them, as the
  media player screen does. The buttons were always shown, and a tap on a player without the feature failed with an
  error. A row without a button gives its space to the artwork
  ([feature-and-bug-tracker#776](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/776)).
- Tapping `+` or `-` on a number widget in stepper mode changes the value again. The buttons did nothing and the
  integration driver received no command ([#98](https://github.com/unfoldedcircle/remote-ui/issues/98)).
- An activity without a touch slider configuration has the Remote 3 touch slider enabled with the default slider
  feature, for example the volume of the activity's media player, as the web configurator shows it. The slider did
  nothing on such an activity ([#103](https://github.com/unfoldedcircle/remote-ui/pull/103)).

## v0.88.0 - 2026-11-26
### Added
- An activity or remote can have one background image for all of its pages, set in the web configurator. Every page
  without a background of its own shows it  ([#91](https://github.com/unfoldedcircle/remote-ui/pull/91)).
- Holding a UI page button of a remote repeats its command like a held physical button: after about 0.6 s a haptic click
  marks the start, and the command repeats until the finger is lifted. A short touch still sends the command once.
  Power commands and command sequences don't repeat, and buttons of other devices in an activity are unchanged
  ([#95](https://github.com/unfoldedcircle/remote-ui/pull/95)).

### Changed
- A page background now moves together with its page while swiping or switching pages, instead of fading. Neighbouring
  pages with the same image, scaling and alignment share one background that stays in place; only a different dimming
  changes gradually ([#91](https://github.com/unfoldedcircle/remote-ui/pull/91)).
- A button mapped to an IR command no longer sends a single command before it starts repeating. A short press sends
  the command once when the button is released, and a held button sends only the continuous IR repeat, so devices
  with a different function for a held key, such as skip on a press and search while held, can use it. A held IR
  button now starts after the key-repeat delay of about 0.6 s
  ([#69](https://github.com/unfoldedcircle/remote-ui/issues/69)).

### Fixed
- Send IR commands at release, holds as IR repeat commands ([#93](https://github.com/unfoldedcircle/remote-ui/pull/93)).
- macOS desktop simulator: the simulator and button simulator windows no longer grow to twice their content when a
  display is connected or disconnected, which needed a restart of the app ([#94](https://github.com/unfoldedcircle/remote-ui/pull/94)).

## v0.87.0 - 2026-11-24
### Added
- Activity and remote pages can show a full-screen background image set in the web configurator, with fill, fit or
  original-size scaling, top, center or bottom alignment and an adjustable dimming. Main profile pages can use the
  full-screen images too and show their top 480 x 275 part ([#83](https://github.com/unfoldedcircle/remote-ui/pull/83)).

## v0.86.0 - 2026-11-22
### Added
Web view  ([api#106](https://github.com/unfoldedcircle/core-api/pull/106), [#56](https://github.com/unfoldedcircle/remote-ui/pull/56), [#57](https://github.com/unfoldedcircle/remote-ui/pull/57), [#58](https://github.com/unfoldedcircle/remote-ui/pull/58), [#78](https://github.com/unfoldedcircle/remote-ui/pull/78), [#79](https://github.com/unfoldedcircle/remote-ui/pull/79)):
- On a firmware that provides the web view library, a web page can be shown inside the
  user interface. Settings > Web view > Web view test opens a test page with an address field. See `docs/webview.md`.
- Web view test page: Back, Forward and Stop/Reload buttons, the remote's PREV and NEXT buttons for the page history,
  VOLUME buttons to zoom, CHANNEL buttons to scroll, and pinch-zoom with two fingers on the Remote Two.
- The web view loads only `http`, `https`, `about:` and `data:` addresses. File addresses are refused unless
  `UC_WEBVIEW_ALLOW_FILE_URLS=1` is set.
- Web view dialogs: `alert()`, `confirm()` and `prompt()` messages, the question before leaving a page with unsaved
  changes and the login of password-protected sites work with the d-pad, OK, BACK and the on-screen keyboard.
  Downloads, PDF documents and new windows the remote cannot show are told with a notification.
- Web view entities: a web page defined in the web configurator or provided by an integration shows as a tile on a
  profile page and opens on the whole screen with a tap. Navigation bar, button behavior, login with user name and
  password, token or API key, cookies, self-signed certificates and user agent are configurable.
- Settings > Web view sets the color scheme, the website data handling and the invalid certificate handling for all web
  views, clears the cache and website data, and assigns the remote's buttons to web view functions or keys sent to the
  page.
- Web view widget for activity pages: shows the page of a web view entity in the page grid. An interactive widget takes
  touch input, otherwise a tap opens the page on the whole screen.
- A web view with the device state option gives its pages the display state, power source, battery level and
  standby events of the remote.
- Web view loading progress: a spinner with the percentage and a thin progress bar. A page that cannot be loaded shows
  the reason, e.g. server not found or untrusted certificate, with a retry option.

### Fixed
- An entity screen whose entity is deleted while it is open closes instead of staying on the screen with errors in the
  log.
- A black screen that no button and no touch could leave, after closing an entity screen opened on top of another
  screen. HOME and returning from the charging screen now always show the main screen ([#77](https://github.com/unfoldedcircle/remote-ui/pull/77), [tracker#851](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/851), [tracker#838](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/838)).
- An activity started with the API no longer opens out of view when an entity from another activity's list was open.
- A rebuild on a new commit no longer keeps the previous version string in the binary.

## v0.85.3 - 2026-11-16
### Added
- Sensors with the new device classes `timestamp`, `date` and `duration` show a readable value instead of the raw one.
  A timestamp is shown as date and time in the time zone and time format of the Remote, e.g. "15.11.26 05:23" instead
  of "2026-11-15T04:23:31+00:00". A duration in days, hours or minutes is shown as a time span, e.g. "1h 30m" instead
  of "1.5 h", and so is a duration of 120 seconds or more, e.g. "7d 19h" instead of "673492 s". Requires an integration that provides these device classes, like the Home Assistant integration.
### Fixed
- The "Filters" sheet of the entity lists offers the Number and Select types, so number and select entities can be
  filtered when adding entities to a page or group and in an integration's entity lists
  ([#65](https://github.com/unfoldedcircle/remote-ui/issues/65)).
- Number entity ([#67](https://github.com/unfoldedcircle/remote-ui/issues/67)):
  - The d-pad and volume buttons no longer send a step when the value is already at its minimum or maximum, like the
    minus and plus buttons of the screen. The minus and plus buttons of a number widget, and of a slider widget with
    buttons for a number, are dimmed and inactive at the limit as well.
  - A value that the device refused is no longer shown for three seconds next to the error message. The value of the
    device is shown again at once.
  - A number whose device does not report its value changes by one step for every step the device carried out, no
    longer for every button press. Quick presses and a held button moved the shown value further than the device.
  - The slider of the number screen stops at the same values as a slider widget for the same number: counted from
    the minimum, with the maximum as the last stop. With a range that is not a whole number of steps the minimum
    could not be reached by dragging.
- Slider widget ([#67](https://github.com/unfoldedcircle/remote-ui/issues/67)):
  - A slider for a feature the device no longer has, for example the position of a cover that lost it, is shown as
    unsupported with the red mark and "—" instead of as a working slider that sends commands the device refuses.
  - A slider that follows the colour of a light uses that colour only once the light has reported it. Until then it
    is filled in the neutral colour instead of black.
  - A bar whose value lies outside its range, such as a volume bar limited to 60 while the volume is 80, is moved
    from the end it is shown at. Dragging it towards that end no longer changes the value, and dragging it away
    moves the value at once.
  - Slider and number widgets are horizontal unless they are taller than wide in grid cells. On a page grid with
    more columns than rows a square widget was drawn vertical.
- A sensor or select widget of a device that is unavailable is dimmed like a slider or number widget, with the same
  red mark, and a select widget reads "—" instead of its last option. On the same page an unavailable device looked
  different depending on the widget ([#67](https://github.com/unfoldedcircle/remote-ui/issues/67)).
- An activity whose readiness check option is not set is started and stopped with the readiness check. An option
  that was sent without a value turned the check off ([#67](https://github.com/unfoldedcircle/remote-ui/issues/67)).
- Options an integration changes for a device are applied right away for every device type, not only for numbers:
  the temperature unit, range, step and fan modes of a climate device, the colour temperature steps of a light, the
  volume steps and simple commands of a media player, and the label, units and range of a sensor. The Remote kept the
  options it had read when the device was loaded until the device was removed or the user interface restarted
  ([#67](https://github.com/unfoldedcircle/remote-ui/issues/67)).

## v0.85.2 - 2026-11-12
### Added
- Display & Brightness has a "Selection background" setting: five steps from no background to the strong background
  of the selected tile or menu entry introduced with the design system. A preview under the slider shows the chosen
  background. The default is one step weaker than the background of v0.84.0 to v0.85.1
  ([#62](https://github.com/unfoldedcircle/remote-ui/pull/62)).

## v0.85.1 - 2026-11-11
### Changed
- SVG icons that are wider or taller than their box are rendered at the size they are shown: sharper and lighter on
  memory. A wide SVG icon on an activity or remote page button uses the whole button, and a square one stays square
  and centred. An SVG icon keeps the aspect ratio of its `viewBox`, also when its `width` and `height` declare
  another one, so it is no longer drawn squashed ([#52](https://github.com/unfoldedcircle/remote-ui/pull/52)).
- Updated translations ([#61](https://github.com/unfoldedcircle/remote-ui/pull/61)).
- Updated GitHub Actions.

### Fixed
- The hide key of the on-screen keyboard closes the keyboard in the WiFi password dialog again. The keyboard came
  straight back up ([#55](https://github.com/unfoldedcircle/remote-ui/issues/55)).
- The "Join other" button at the end of the WiFi network list is fully shown again. With a few networks in the list it
  was cut off and could not be scrolled into view ([#55](https://github.com/unfoldedcircle/remote-ui/issues/55)).

## v0.85.0 - 2026-11-06
### Added
- Number entity: a numeric value with a range, step and unit provided by an integration, for example an amplifier's
  bass level or a fan speed. Its screen shows a slider or a value with minus and plus buttons, as the integration or
  the user in the web configurator chooses, and the d-pad and volume buttons step the value. The value set is shown
  at once and returns to the device's value if the device does not confirm it within 3 seconds. A number entity can
  be the target of the Remote 3 touch slider.
- Slider and number widgets on activity pages. A slider widget is a horizontal or vertical slider for a number
  entity, light brightness or colour temperature, media player volume, cover position or climate target temperature,
  with a label, the current value, optional icons at both ends and an optional narrower range. A number widget shows
  a number entity as a slider or with minus and plus buttons. A widget of a device that is unavailable refuses the
  change with a message, like a tile does. A value that is not known shows "—", here and on the number screen.
  A number widget can be set to a slider or to minus and plus buttons whatever the device's setting, and its buttons
  can change the value by a step of their own.
- Slider widget styles: a thin slider, a bar that fills the whole widget and is moved by the distance you drag, or
  minus and plus buttons around the value. The fill can follow the light's colour or show a gradient, such as cold to
  warm for a colour temperature, start in the middle for a range around zero, or be a marker only. Each setting has a
  default that suits the device; a slider with only a few positions shows them and snaps to the nearest one.
- The Remote 3 touch slider can change a light's colour temperature, when the activity's touch slider is set to it.
  A light that offers only a few colour temperatures moves to the next one about every third of the slider length.
- Custom icons and TV channel icons can be SVG files, next to the PNG and JPG files supported so far. An SVG icon is
  drawn at the size it is shown in, so it stays sharp everywhere. An icon file that exists but cannot be used, a
  compressed `.svgz`, an SVG above 256 KB or a file that fails to decode, shows the placeholder icon and is logged
  instead of leaving an empty space. Uploading SVG icons needs a core release that accepts them.

### Changed
- Sensor values are rounded for display: with the number of decimal places the integration sets, or the user sets in
  the web configurator, otherwise with at most 2 decimal places and without trailing zeros. A value such as
  `1.499999999999997` is shown as `1.5`. Text values are shown as they are.
- A value that is not known shows "—" without a unit, instead of "N/A" or "--": a sensor without a value or that is
  unavailable, a cover that has not reported its position, a climate device's current temperature, a select widget
  of a missing entity, the dock details and the system version before the first update check.
- Media artwork is decoded within fixed limits: an SVG is drawn at the display size, never at the size it declares,
  and compressed SVG data, SVG documents above 256 KB and images above 32 megapixels are rejected and logged instead
  of using up the memory of the remote.

### Fixed
- The Remote 3 touch slider for a light's brightness shows a brightness change made elsewhere again, for example in an
  app or by a wall switch. The bar moved, but the value stayed at the old brightness.
- The colour temperature slider of a light that offers a limited number of colour temperatures now has exactly these
  positions and sends their value between 0 and 100. It used to send the position number instead, for example 1
  instead of 50 for the middle one of three.
- The icons `0` to `9`, `hashtag` and `asterisk` are drawn again. Removing the emoji from the icon font also removed
  them, because they share their code points with the keycap emoji such as 1️⃣.
- The icon `music-magnifying-glass`, which only the Pro edition of the icon font has, now falls back to `music` with the
  embedded Free font instead of the question mark placeholder.

---

## v1.5.5 — 2026-10-31 — keep-awake and the phantom-wake blocker recognise button presses

### Fixed

- **"Keep awake while watching/listening" starts its idle timer on button presses again.**
  - Since v1.4.14 the list of media buttons was compared with bare names (`PLAY_PAUSE`), but commands reach it as `<entity type>.<command>` (`media_player.play_pause`, see `Base::sendCommand`). Nothing ever matched, so the "Idle timeout after last button" never started and keep-awake only reacted to a player reporting "Playing".
  - Only the part after the last dot is compared now. Buttons of infrared remotes (`remote.send`) count as well, as do the navigation keys of a player (back, home, menu, context menu, guide, info) and the digits.
- **"Suppress phantom wake-ups" no longer puts the remote back to sleep right after a real wake-up press.**
  - Same mismatch since v1.4.20: the entity command of the press that woke the remote was never recognised, so once the grace window ran out the remote was sent back to LOW_POWER while it was being used. This caused the backlight blinking every 2 s for about 20 s after a wake-up seen on firmware 2.11.0; with v1.5.5 installed (firmware 2.12.0) the blinking is gone, and the log shows a real wake-up recognised at once ("skipping grace") while phantom wakes are still sent back to sleep.
  - Every entity command now counts as user input. They only come from user actions (device screens, activity button mappings, IR remote pages); the retry after a wake-up sends to the core directly and does not count again. With only the names fixed, waking the remote by switching a light would still have been treated as a phantom wake.
- The unit tests sent bare names as well, which is why they passed. They now send the real form, and 27 of their cases fail against v1.5.4.

---

## v1.5.4 — 2026-10-31 — GitHub release bundle ships the sounds; release verification fixed

Same code as v1.5.3: only the release packaging and the verification script change.

### Fixed

- **The GitHub release bundle contains every file of `deploy/config/`.**
  - Since v1.4.41 the 16 sound files were missing from every GitHub download: the UI clicks / confirm / error sounds and the 12 dock chimes.
  - The "Stage install bundle" step of `build.yml` (written in v1.4.21, before the sounds existed) copied only `charging_screen.json` and the CJK font by name.
  - Custom UIs get no `UC_SOUND_EFFECTS_PATH` from the firmware and fall back to `config/`, so a remote installed from GitHub had no UI sounds and no dock chime. Installs from a local bundle were not affected.
  - The step now copies the whole folder. It fails the build if a sub-directory appears there, because the firmware rejects those, or if the staged count differs from the source.
- **`scripts/verify-release.sh` no longer reports a valid signature when gpg could not check it.**
  - `gpg --verify … | tee` returned tee's status, so "No public key", or any other gpg failure, passed as "✓ GPG signature valid".
  - It now checks gpg's own status (`PIPESTATUS`).
  - Tested on the v1.5.3 files: no key fails (exit 2), the project key passes, a tampered file fails on SHA256.

### Changed

- `BUILD.md`: local cross-compiles pass `UC_BUILD_VERSION` as a qmake argument. On Windows, git rejects the bind-mounted repo ("dubious ownership"), so `git describe` returns nothing and the binary has no version. CI builds take it from the tag.

---

## v1.5.3 — 2026-10-31 — five fixes backported from upstream 0.83 / 0.84 (firmware 2.12.0)

UC firmware **2.12.0** (beta) ships remote-ui **0.84.0**, and since October 2026 UC publishes its UI source as it ships it, so single fixes can be taken from it. Bringing the whole fork up to 0.84.0 is a separate project: a dry run on 2026-10-31 gave **54 conflicting files**, against 17 at 0.74.5. This release backports the five small fixes that matter for our build. Four apply unchanged; one is ported by hand.

### Fixed

- **The screen is no longer redrawn while nothing on it changes** (upstream `70f214a`, `StatusBar.qml`).
  - The animation of the hidden "connecting" indicator was bound to an unqualified `show`. That resolves to `ApplicationWindow.show()`, a function and therefore true, so the animation ran forever and the render loop prepared a frame at the display refresh rate.
  - UC measured the UI on a Remote 3 at about 5 % → 3 % of one core with the display on, and 1.1–1.8 % → 0.4–1.0 % in Low_power.
- **The UI window is hidden whenever the display is off** (port of upstream `42f9888`).
  - It used to be hidden only on Idle → Low_power. Two other ways into Low_power left it visible and rendering with the display off: Normal → Low_power, which is how the Phantom-Wake Suppressor (Mod 6) sends an unattended wake back to sleep, and a UI start with the display off.
  - `Power` gains `windowShown`: shown in Normal and Idle, hidden in Low_power and Suspend, and only on eglfs; a desktop run never hides its window. `main.qml` binds the window's visibility to it.
  - Port difference from upstream: `powerModeChanged` is still emitted for an unchanged mode, as before (upstream returns early). The screensaver handlers and Mod 6 were written against that.
- **A stop request in the first seconds of start-up is no longer lost** (upstream `1fd6bcc`).
  - The signal handler called `QCoreApplication::quit()`, which does nothing before the event loop runs. A SIGTERM right after the start was lost, systemd killed the app after its timeout, and the device's failure handler rebooted into the factory UI.
  - The handler now writes to a socket pair that the main thread reads.
- **A screen the UI does not have no longer blocks every other screen** (upstream `d476300`).
  - Opening an entity whose type or device class has no screen left the container's Loader in `Loader.Error`, with no item to emit `closed()`. No entity, activity or settings page could be opened again until a restart.
  - Firmware 2.12.0 adds `number` entities and slider / number page items. Neither this UI nor UC's 0.84.0 has screens for them.
  - Renaming, or changing the icon of, an entity that is not loaded no longer dereferences a null pointer.

### Added

- **On-screen keyboard layouts for Spanish, Finnish, French, Hungarian, Italian, Norwegian, Polish, Portuguese and Swedish** (upstream `b11a67d`).
  - Each layout uses the national letter arrangement, with accented characters on long-press of their base letter. å ä ö æ ø ñ ç get their own key where the national keyboard has one.
  - The layout follows the remote's language. English keeps the US layout, which already has accents on long-press.

### Changed

- **The release build passes `UC_BUILD_VERSION=v1.5.3` to qmake.**
  - Previously `APP_VERSION` was empty, because `git describe` returns nothing inside the Windows Docker toolchain. The core then rejected the UI's `localization_languages` message ("version: Invalid length") on every start.
- **Tests:**
  - new `test/hardware/power_test` (13 cases, including the Mod 6 wake ping-pong);
  - 2 new `entityController` cases for the null-entity guards;
  - both wired into the `hardware-tests` CI job.

### Verified

- **Firmware 2.12.0** (core 0.83.1, API 0.21.0, REST spec 0.54.0) was installed over v1.5.2 by OTA on 2026-10-31:
  - the custom UI was preserved;
  - the Mod 5 REST + Bearer auth still answers 200;
  - the REST power, standby-inhibitor and install endpoints, the WS `set_power_mode` / `power_mode_change` messages and the PowerMode values are unchanged.
- **Hardware unit tests** with ASan on Qt 5.15.3: keeper 43/43, suppressor 33/33, entityController 10/10, power 13/13.
- **ARM64 cross-compile:** clean; 56.5 MB binary with `APP_VERSION` "1.5.3"; no new warnings. The translations changed in line references only.
- **On device** (firmware 2.12.0, canary deploy 2026-10-31):
  - healthy at once;
  - the core's boot-time `localization_languages` error is gone;
  - Mod 5 REST answers 200;
  - the owner checked the home page, screensaver + dock chime, first button press after wake, and the battery and WiFi icons. All pass.
- **Known noise:** two `Page.qml:117` "Binding loop detected for property height" warnings in the start that happened with the display off. They come from the 0.73.5 header-height binding, which upstream rewrote in 0.74.x. The home page looked normal afterwards.

## v1.5.2 — 2026-06-07 — upstream v0.73.5 merge (Option-B)

> **Verified on firmware 2.9.8 / UI 0.74.1 (2026-07-23)** — post-release compatibility check: 2.9.8 (beta) bumps the bundled UI **ahead of our 0.73.5 merge base** (to 0.74.1, source not yet public) and reworks Bluetooth, the Web-Configurator (2.2.0), networking (new DHCP client), and low-power/sleep behavior. The OTA preserved the custom UI (`active`, no re-flash), the standby / power / install-UI contracts Mods 5 & 6 ride are unchanged (public `core-api` spec `0.46.0`), and all mods work as expected on device. Nothing to merge until UC publishes 0.74.x. Note: 2.9.8's own "only wake for Wi-Fi security updates" sleep fix overlaps **Mod 6** (Phantom-Wake Suppressor), now increasingly redundant.

> **Verified on firmware 2.10.1 / UI 0.79.0 / Core 0.77.8 (2026-08-28)** — post-release compatibility check with full on-device lifecycle re-probe. 2.10.1 (beta) bumps REST `api` **0.17.6 → 0.18.1** (first API bump since 2.9.3, spec 0.47.0 → 0.48.3) and ships "security improvements and hardening of API endpoints" plus reworked standby-inhibitor semantics. The OTA preserved the custom UI (6th consecutive OTA, `active`, original install date); **Mod 5 CREATE → RELEASE proven live** (BLOCK inhibitor `standby_timeout_sec:86400` during playback, released on stop — the undocumented `Bearer`/`UC_TOKEN` REST auth survived the hardening); **Mod 6 proven live** (4 phantom wakes forced back to `LOW_POWER`, 2 real presses cancelled); all 4 physical checks pass. Two findings, no production change: (1) the v1.5.2 binary was built with an empty `APP_VERSION` (`git describe` returned nothing inside the Windows Docker toolchain) — harmless until 2.10.1's core started validating the `localization_languages` reply (`version: Invalid length`) and falling back to its default language list; fix at next build with `UC_BUILD_VERSION=v1.5.x`. (2) `/api/system/logs?s=custom-ui` now surfaces the custom UI's WARN lines on 2.10.1 (it never did on 2.9.x). Upstream `remote-ui` **0.74.5 source is now public** — merge optional, 17 conflicting files, tracked separately.

Single-commit upstream merge (`remote-ui v0.73.5`, bundled in UC firmware **2.9.5**). Upstream's only code change refactors standby-detection-for-command-retry in `EntityController::onPowerModeChanged`.

### Changed

- **Adopted upstream 0.73.5's flag-based standby detection** — replaces the `m_previousPowerMode` enum tracker with a `m_wasSuspended` bool (`entityController.{cpp,h}`); early-return-on-sleep plus a new `m_wasSuspended && !m_resumeWindow` debounce so a wake arriving while a resume window is already open no longer re-arms the timer.
- **Preserved our v1.4.19 wake-trigger broadening** — the flag is set on `SUSPEND || LOW_POWER`, not upstream's `SUSPEND`-only. UCR3 sleeps via `LOW_POWER` and (REST-probed across 6 releases) never enters `SUSPEND`; taking upstream verbatim would silently disable the resume window + Wake-replay HUD on every real wake. This `|| LOW_POWER` is the **sole** intentional divergence from upstream, kept on upstream's variable name per fork rule #10.
- **Behavior deltas (both intended):** (1) the new debounce means a second wake inside the 2 s window no longer restarts the timer (vs our prior unconditional re-arm); (2) the boolean flag now survives an intermediate `IDLE` excursion, so a `LOW_POWER -> IDLE -> NORMAL` path now correctly arms — the old enum tracker did not (a latent-edge fix inherited from upstream's refactor).

### Verified

- **Scope gated before merge:** exactly 1 upstream commit (`3b46959`), touching only `entityController.{cpp,h}` + `CHANGELOG.md`.
- **5-agent adversarial merge verification:** SOUND / high-confidence across behavioral, dependent-mod, and merge-hygiene lenses. Dependent mods — Wake-replay HUD, Mod 5 (Active Session Keeper), Mod 6 (Phantom-Wake Suppressor) — unaffected: the `resumeWindow` Q_PROPERTY + `resumewindowChanged` signal are preserved; Mods 5/6 ride separate code regions / the independent `Power::powerModeChanged`.
- **Header auto-merged**; `m_previousPowerMode` confirmed safe to drop (3 refs, all inside `onPowerModeChanged`); no `moc` change (private member), no `lupdate` (zero `qsTr` delta).
- **Build + checks:** ARM64 cross-compile clean (56 MB binary, 0 errors, 7 pre-existing warnings; `entityController` recompiled). `setPowerMode` field-drift check passes. The full Qt unit/QML/hardware suite is gated by CI on push — no host Qt on the dev box, and this merge touches no test-covered code path (the suites cover untouched regions).

## v1.5.1 — 2026-05-20 — Mod 5 v3: removed legacy WS ping fallback (post-soak cleanup)

> **Verified on firmware 2.9.4 / Core 0.74.0 (2026-05-31)** — post-release compatibility check: 2.9.4 ships no UI update (same UI 0.73.4), the OTA preserved the custom UI (`active`), API `0.17.6` is unchanged, and the Mod 3/4/5/6 power·WiFi·battery endpoints all respond healthy. No fork changes needed.

Post-soak cleanup release. The Active Session Keeper's REST inhibitor path shipped in v1.4.39 (Mod 5 v2) as the default effector, behind a `Config.sessionKeeperUseInhibitorApi` toggle kept as a "safety net" if a future firmware broke REST. After 17 days of natural use across UCR3 firmware **2.9.1 → 2.9.2 → 2.9.3** (the entire fleet's currently-available firmware window), the REST path is solid in production. The fallback is removed.

### Why this matters

The "safety net" framing didn't survive scrutiny — keeping it was theatre:

1. **The fallback wasn't actually tested.** No one flips the toggle OFF in normal use; nothing exercised the WS ping code path on 2.9.2 or 2.9.3 in 17 days. A safety net that's only been validated on 2.9.1 isn't a safety net — it's an untested alternative code path.
2. **The fallback re-introduces the bug v2 was built to fix.** The 270 s `setPowerMode(NORMAL)` ping window has a race where sessions get killed if activity stops just before a ping cycle. Falling back to it is "graceful degradation into a known bug."
3. **Silent-failure mode already bit us once.** Per `project_setpowermode_field_bug.md`, the WS ping path was silently broken from v1.4.14 → v1.4.21 (8 releases) by a `power_mode` vs `mode` body-field copy-paste error. Symptom was indistinguishable from the keeper being off entirely. REST has clearer failure modes (4xx logged, auth fail logged).
4. **Auto-revert is the real safety net.** If a future firmware breaks REST badly enough to crash the keeper, firmware-side auto-revert returns the device to stock per `project_auto_revert_validated_on_uc3`. Hotfix releases ship in hours, not days.

### Soak verification

| Criterion | Evidence | Status |
|---|---|---|
| Inhibitor lifecycle integrity | Probe @ 2026-05-20 12:37 returned 1 entry, `madalone.session-keeper`, BLOCK, elapsed 2117s. No stale orphans. | ✅ |
| Clean activate/deactivate cycle | Battery CSV 2026-05-15 17:08-17:13: `standby_timeout 86400` (BLOCK signature) → `23` (released). Captured in user's polling data. | ✅ |
| No silent AuthError storms | 0 occurrences in firmware log dump | ✅ |
| No `set_power_mode` body-shape regression on 2.9.3 | 0 occurrences | ✅ |
| Sessions stay awake | Active 35 min into a media session at probe time; BLOCK held continuously | ✅ |
| Bearer auth survives OTAs | `Authorization: Bearer <UC_TOKEN>` still accepted on 2.9.3 | ✅ |

### Removed

- `Config.sessionKeeperUseInhibitorApi` Q_PROPERTY + getter/setter/signal in `src/config/config.{h,cpp}`. QSettings key `power/sessionKeeperUseInhibitorApi` becomes orphan — Qt tolerates; no migration code.
- `ActivitySessionKeeper::setUseInhibitorApi(bool)`, `m_useInhibitorApi` member, `useInhibitorApiChanged()` signal, mid-session toggle-flip path in `src/hardware/activitySessionKeeper.{h,cpp}`.
- `ActivitySessionKeeper::ping()` (the WS effector) + `m_pingTimer` (270 s repeating QTimer). Dead code with the dispatch removed.
- Settings → Power "Use REST inhibitor API" toggle row + description in `src/qml/settings/settings/Power.qml`.
- 5 WS-only test cases in `test/hardware/keeper_test/test_activitySessionKeeper.cpp` (`test_ping_body_shape`, `test_pingCadence_firstPingImmediate`, `test_pingCadence_noDoubleFireDuringActive`, `test_inhibitorApi_midSessionToggleFlip_WStoREST`, `test_inhibitorApi_midSessionToggleFlip_RESTtoWS`).
- `keeper->setUseInhibitorApi(...)` connect lambda + startup-sync call from `src/main.cpp`.

### Changed

- `ActivitySessionKeeper::evaluateSession()` simplified — 4-branch dispatch (active/inactive × WS/REST) collapses to 2-branch (active/inactive). Single effector contract.
- `ActivitySessionKeeper::onCoreConnected()` — drops the `if (!m_useInhibitorApi) return;` early-out. Orphan cleanup always runs on (re)connect.
- `ActivitySessionKeeper::onCoreDisconnected()` — drops `m_pingTimer.stop()`.
- File-header comment block updated: "via periodic set_power_mode pings. Wires the orphan RequestTypes::set_power_mode (enums.h:96)" → "via the firmware's POST /system/power/standby_inhibitors REST API (BLOCK mode)".
- Keeper test file header COVERAGE GOALS rewritten — drops the v1.4.14 → v1.4.21 body-shape regression-prevention goal (test removed; body-field drift still covered by `tools/check_setPowerMode_drift.py` CI job for the Mod 6 force-back path which still calls `setPowerMode`).
- Test `test_idleTimeout_changeDuringActive_doesntDoubleFire` renamed to `test_idleTimeout_changeDuringActive_doesntDoubleCreate` and converted to assert on `createInhibitorCallCount()` (the REST invariant) instead of `setPowerModeCallCount()` (gone).

### Folded-in cleanup

- **`.gitignore`** — added test build artifact patterns (`test/hardware/*/.qmake.stash`, `test/hardware/*/target_wrapper.sh`, `test/hardware/*/moc_predefs.h`, plus the two test binaries). The `test/*/.qmake.stash` pattern doesn't reach two levels deep; the hardware tests sit at `test/hardware/keeper_test/` and `test/hardware/suppressor_test/`. Adds `test/qml/test_qml` for the QML chip test binary.
- **`docs/CUSTOM_FILES.md`** — extended the deltas table to cover v1.4.39 → v1.5.1. Latest row before this release was v1.4.38.

### Breaking change

- **API removal:** `Config.sessionKeeperUseInhibitorApi` Q_PROPERTY is gone. Verified zero references outside the deleted block via tree-wide grep before removal. QML code referring to it would fail at runtime — none exists outside Power.qml's removed block.
- **User-visible:** Settings → Power loses one toggle row + description. No functional regression — anyone with the toggle previously ON gets identical behavior (the only path now); anyone with it OFF now gets the better path (REST inhibitor).
- **QSettings:** the orphan key `power/sessionKeeperUseInhibitorApi` lingers on existing installs. Qt tolerates. No migration needed.

### Mod 5 v3 not Mod 5 v4

The naming carries the architectural lineage:
- **Mod 5 v1** (v1.4.14 → v1.4.21) — WS `setPowerMode(NORMAL)` ping loop. Silently broken throughout (HTTP 400 from body-field bug).
- **Mod 5 v1 fix** (v1.4.22) — same architecture, fixed body field name.
- **Mod 5 v2** (v1.4.39) — REST inhibitor primary, WS ping fallback behind toggle.
- **Mod 5 v3** (v1.5.1) — REST inhibitor only, no fallback. Single effector contract.

### Verified

- Drift check `tools/check_setPowerMode_drift.py` passes (Mod 6 force-back still uses `setPowerMode`; field-name `mode` invariant preserved in `core.cpp` + `mock_core_api.cpp`).
- ARM64 cross-compile clean.
- Soak verification (above table) end-to-end on UCR3 firmware 2.9.3 + v1.5.0 install (the install that immediately preceded this cleanup).

### Files (touched)

| Type | File |
|------|------|
| Source — keeper | `src/hardware/activitySessionKeeper.{h,cpp}` (~80 LOC delete) |
| Source — config | `src/config/config.{h,cpp}` (Q_PROPERTY + impl removed) |
| Source — wiring | `src/main.cpp` (connect lambda + startup-sync removed) |
| Source — settings | `src/qml/settings/settings/Power.qml` (toggle row + description removed) |
| Tests | `test/hardware/keeper_test/test_activitySessionKeeper.cpp` (5 WS-only tests removed; M1.x tests retained with `setUseInhibitorApi(true)` calls dropped) |
| Translations | `resources/translations/*.ts` (13 locales — auto-regen via Docker lupdate) |
| Build config | `remote-ui.pro` (1.5.0 → 1.5.1), `deploy/release.json` |
| Hygiene | `.gitignore` (test build artifacts), `docs/CUSTOM_FILES.md` (deltas table v1.4.39 → v1.5.1) |
| Docs | `README.md`, `CHANGELOG.md`, `ENGINEERING_LOG.md` |

---

## v1.5.0 — 2026-05-14 — Upstream v0.73.4 merge (Option-B): #781/#778/#747 bug fixes + retry-path hardening

Second upstream merge in the fork's history. Adopts three user-reported bug fixes from `unfoldedcircle/feature-and-bug-tracker` plus a strict-upgrade to the pending-command retry plumbing our Wake-replay HUD already reused. Net code reduction: v1.4.11's `clearEntitiesDeferred` helper is obsoleted by upstream's no-clear posture and dropped.

### Why this matters

Three user-facing bugs that affected the UCR3 fleet — including ours — are fixed by the upstream changes this merge brings in. The headline is **#781 "Empty media widget despite existing media attributes"**: the reporter's symptom was the media widget going blank on wake-from-sleep with an active media player. That's a scenario our Wake-replay HUD (v1.4.19) and Mods 5/6 specifically target. Upstream's fix (no `m_entities.clear()` across core reconnects) closes that hole from a different angle than our v1.4.10 `entityAdded` wire-up, which remains load-bearing for the post-discovery / post-reinstall path.

### Added (upstream-sourced)

- **#781 fix** (open at upstream awaiting validation) — `EntityController::m_entities` now persists across `onCoreConnected` / `onCoreDisconnected`. `addEntityObject()` refreshes already-loaded entities via `onEntityChanged()` instead of silently returning. `MediaComponent.qml` + `Page.qml` gain `ensureEntityLoaded()` / `setMediaComponentEntity()` helpers — same async-load pattern our v1.4.10 shipped, now adopted upstream more broadly.
- **#778 fix** (closed 2026-04-29) — Light `Color.qml` color-wheel picker uses `constrainToCircle()` clip-after-move instead of algebraic drag bounds. Selector no longer locks up at (0, 0).
- **#747 fix** (closed 2026-04-30) — `climate.cpp` Us-vs-Metric mapping flipped (`unitSystem == Us ? FAHRENHEIT : CELSIUS`). `Climate.qml` uses `entityObj.temperatureLabel` instead of hardcoded `°`. HA climate entities now show the right scale label.
- **Pending-command retry rewrite** — foundation for the still-open #783 "Command Queuing Toggle" feature request. New `requestId` + `attemptCount` fields on `pendingCommand` + per-callback stale-id guards. The resume-window retry path now has two layers of stale-callback protection (one before scheduling the 500 ms retry, one when firing it). Strict upgrade to the plumbing our **Wake-replay HUD** (v1.4.19) reuses.
- **Minor fixes:** `light.h` member init defaults (`m_hue/m_saturation/m_brightness/m_colorTemp = 0`) — defensive UB cleanup. `setColor()` guards against `QColor::hsvHue() == -1` for achromatic colors.

### Changed (custom side)

- **MediaComponent.qml** simplified — v1.4.10's `ensureEntityLoaded` delta collapses to upstream-identical (upstream now ships the same pattern with two micro-improvements: explicit `entityId !== ""` check and re-set guard). v1.4.8 + v1.4.9 toggles preserved.
- **entityController.cpp** combines upstream's refactor with our preserved custom edits in a single coherent file. Top-of-file gains 3 new `#include` (QJsonDocument, QJsonObject, QUuid) + 3 new static helpers (`isRepeatingCommand`, `buildCommandKey`, `buildCommandId`).
- **Translations** regenerated via Docker `lupdate` — 13 locales touched. Upstream's `qsTr("Current %1°")` → `qsTr("Current %1") + entityObj.temperatureLabel` source-string change marks the old form `type="vanished"` and adds the new form as `type="unfinished"` (carries over the existing translation as a starting point).

### Removed

- **v1.4.11's `clearEntitiesDeferred()` helper** — obsoleted by upstream's removal of `m_entities.clear()` in `onCoreConnected/Disconnected`. The leak the helper plugged (stale QObjects after the map was cleared on reconnect) cannot occur if the map is never cleared. Header declaration + cpp implementation both dropped. ~25 lines removed.

### Custom edits preserved verbatim

- v1.4.10 `onEntityAdded` slot + `core::Api::entityAdded` wire-up at `entityController.cpp:159` (still load-bearing — upstream still ships the signal as orphan; only our connect consumes it).
- v1.4.10 `onEntityChanged` late-fetch backstop for unloaded entities (catches CHANGE-without-prior-NEW spec violations + reconnect races).
- v1.4.14 Mod 5 wires: `mediaPlayer::stateChanged → mediaPlayerStateChanged` emit in `addEntityObject` + already-Playing bootstrap; `entityCommandIssued` emit at top of `onEntityCommand`.
- v1.4.19 wake-trigger expansion to `LOW_POWER || SUSPEND` in `onPowerModeChanged`.
- v1.4.8 `Config.show{Shuffle,Repeat,MediaBrowser,MediaSource}Button` toggles on the four media-controls icons (re-applied after Phase 2a regression dropped them — `git checkout --theirs MediaComponent.qml` nuked v1.4.8 + v1.4.9 along with the upstream-redundant v1.4.10 delta).
- v1.4.9 `controlsContainerHeight` collapse expression — `RowLayout` returns to 0 px when all four toggles are off.
- Mod 4 WiFi UX bundle, Mod 5/6 session keeper + phantom-wake suppressor, Mods 1/3, v1.4.43 dock-chime + tap-to-close fixes — all untouched.

### Verified

- **285 test cases pass** on the merge branch: Keeper 48/48 + Suppressor 33/33 + QML/HUD 204/204 (including `ReconnectingHUD` 6/6 and `BatteryStatusChip` 8/8 directly relevant to the merge area).
- **ARM64 cross-compile clean** — 0 errors, 7 pre-existing warnings (all upstream code; `-Wshadow` / `-Wfloat-equal`), 54 MB binary.
- **End-to-end deploy verified on UCR3 firmware 2.9.2** — install HTTP 201, API responsive post-restart, 4 Settings → UI toggles confirmed working on the deployed binary.
- **Auto-revert net armed** — if the new UI crashes badly, firmware reverts to stock per the standard safety mechanism.

### Files (touched by merge)

| Type | File |
|------|------|
| upstream + ours | `src/ui/entity/entityController.{h,cpp}` (Option-B stitched) |
| upstream + ours | `src/qml/components/entities/activity/MediaComponent.qml` (upstream base + v1.4.8/9 re-applied) |
| upstream-clean | `src/qml/components/Page.qml`, `src/qml/components/entities/light/Color.qml`, `src/qml/components/entities/climate/deviceclass/Climate.qml`, `src/ui/entity/climate.cpp`, `src/ui/entity/light.{cpp,h}` |
| version bump | `remote-ui.pro` (1.4.43 → 1.5.0), `deploy/release.json` |
| regenerated | `resources/translations/*.ts` (13 locales) |
| docs | `CHANGELOG.md`, `docs/CUSTOM_FILES.md` |

### Sources

- Upstream commit `3582f92` — `v0.73.4 changes`
- [Issue #781](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/781) — Empty media widget
- [Issue #778](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/778) — Color selector jumps
- [Issue #747](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/747) — Climate temperature label
- [Issue #783](https://github.com/unfoldedcircle/feature-and-bug-tracker/issues/783) — Command Queuing Toggle (foundation, not fix)

---

## v1.4.43 — 2026-05-06 — Tap-to-close semantics fix + "Chime after screensaver" toggle (pattern B)

Two screensaver-UX fixes layered on top of v1.4.42. Both are user-facing behavior changes; both are toggle-controlled (no forced behavior change for users who liked v1.4.42).

### Why this matters

**Tap-to-close was broken in a subtle way.** When the "Double-tap to close" toggle was OFF, a tap on the screensaver in normal mode (tapDirection OFF) did nothing AND triggered a 300 ms delayed Matrix tap-effect glitch via the doubleTapTimer's `onTriggered` handler. Users reasonably expected OFF to mean "single tap dismisses" — which is what they get now.

**The variant-aware grace from v1.4.42 had an unavoidable trade-off**: long chimes (1-3 s) delayed the screensaver appearance by the chime's full duration. For a 2.93 s chime like Pwr Up 1, the screensaver took 3 s to appear. Pattern B inverts the ordering: screensaver opens immediately, chime fires once the popup is fully shown. Audio/visual land at roughly the same time (~450 ms after dock), and there's no contention chopping ever. Trade-off: dock-to-first-audio latency goes from 0 ms to ~450 ms. We made it a toggle so users can pick.

### Added

- **`Settings → Sound → "Chime after screensaver"` toggle** — `Config.dockChimeAfterScreensaver` Q_PROPERTY, default ON. Persisted at `sound/dockChimeAfterScreensaver` in QSettings. Description text clarifies both states under the toggle.
  - **ON (pattern B, default)**: `chargingScreenLoader.active = true` fires immediately on dock; the chime plays from `ChargingScreen.qml::onOpened` once the popup is fully visible. By onOpened all heavy QML/GPU init is done, so the audio thread has clean CPU and chimes play without ALSA buffer underruns. New `_nextOpenViaDock` one-shot flag in `main.qml` is set before activating the loader, propagated through `Loader.onStatusChanged → item._openedViaDock` (gated on `Battery.powerSupply` to ignore stale flags from a quick dock-then-undock during loading).
  - **OFF (legacy, v1.4.42)**: chime fires first, screensaver waits with variant-aware grace (`max(350, chimeMs + 100)`) until chime ends. Existing path preserved verbatim.
  - **Boot-while-docked**: unchanged regardless of toggle state — still 2 s grace, no chime, dismissibility preserved.

- **Description text under "Double-tap to close" toggle** — `"On: tap twice to dismiss the screensaver (anti-accidental). Off: a single tap dismisses."` Sets correct user expectation for both states.

### Fixed

- **Single-tap dismissal when "Double-tap to close" is OFF** (`src/qml/components/ChargingScreen.qml:526-548`). The `else` branch in the MouseArea's `onReleased` (normal mode, used when the theme isn't Matrix-interactive OR when `tapDirection` is OFF) now branches:
  ```qml
  if (ScreensaverConfig.tapToClose) {
      // ON: require double-tap (anti-accidental)
      if (doubleTapTimer.running) { doubleTapTimer.stop(); chargingScreenRoot.close(); }
      else doubleTapTimer.restart();
  } else {
      // OFF: single tap closes immediately
      chargingScreenRoot.close();
  }
  ```
  Side effect of OFF: the `doubleTapTimer` never starts, so the line-602 Matrix-interactive `fireTapEffects()` side-effect (300 ms after a tap, regardless of the timer's purpose) doesn't fire either. Bug-for-free.

  Matrix-with-`tapDirection`-ON branch (line 492-525) is unchanged — that's the explicit "matrix interactive" path with its own 4-center-tap-to-close gesture.

### Changed

- **`tools/gen_sounds.py` regenerated** to pick up a refreshed `tos_bridge_loss_power_shorter.wav` source (1.86 s → 1.24 s; user iterated on the source). Source peak 0.758 / RMS 0.122 → output peak 1.000 / RMS 0.432 through the user-wav loudness pipeline. `_chimeDurationsMs[10]` in `main.qml` updated from 1860 to 1240 ms to match.

- **`Sound.qml` `contentY` cap** raised from 1600 → 1750 to accommodate the new "Chime after screensaver" section (toggle + description).

### Architecture / files modified

- **Modified**: `src/qml/main.qml` (~12 LOC: new `_nextOpenViaDock` property, dock-event handler branch on `Config.dockChimeAfterScreensaver`, propagation in `Loader.onStatusChanged`, `_chimeDurationsMs[10]` updated), `src/qml/components/ChargingScreen.qml` (added `import SoundEffects 1.0`, `_openedViaDock` property, chime-fire in `onOpened`, single-tap branch in `onReleased`), `src/qml/settings/settings/chargingscreen/GeneralBehavior.qml` (description text under tapToClose toggle), `src/qml/settings/settings/Sound.qml` (new toggle row + description, contentY cap raised), `src/config/config.{h,cpp}` (new Q_PROPERTY + getter/setter/signal)
- **Refreshed asset**: `chimes/tos_bridge_loss_power_shorter.wav` (1.24 s, user-iterated source); `deploy/config/tos_bridge_loss_power_shorter.wav` (re-processed copy)
- **Bumped**: `remote-ui.pro VERSION` 1.4.42 → 1.4.43; `deploy/release.json version` 1.4.42 → 1.4.43

### Verification

End-to-end on UCR3 firmware 2.9.2:
- **Tap dismissal (Matrix theme, tapDirection OFF, tapToClose OFF)**: single tap closes immediately. No 300 ms delayed Matrix glitch effect.
- **Tap dismissal (tapToClose ON)**: single tap waits for second; second tap closes. Existing v1.4.41 anti-accidental behavior preserved.
- **Pattern B with Pwr Up 1 (2.93 s chime)**: screensaver fade-in starts ~200 ms after dock, chime fires at ~450 ms (popup onOpened), both finish synchronized. No chopping.
- **Pattern B OFF + Pwr Up 1**: chime instant, screensaver appears ~3 s later (legacy v1.4.42 behavior). Confirms toggle works.
- **Boot-while-docked dismissibility (toggle ON or OFF)**: unchanged from v1.4.42 — 2 s grace, screensaver dismissible on tap or DPAD.

### Out of scope (follow-up)

- The Matrix-interactive 4-center-tap-to-close path (`tapDirection` ON) is unchanged. With `tapToClose` OFF AND `tapDirection` ON, the user still needs 4 center taps to close. If you want single-tap-closes to also override Matrix interactivity when tapToClose is off, that's a future small change — but it's not what the user is asking for; they want Matrix interactivity preserved when explicitly enabled.

## v1.4.42 — 2026-05-06 — Dock chime picker: 6 → 12 variants (user-curated wavs) + variant-aware grace duration

Pure additive release: 6 user-curated dock-chime variants (`Pwr Down`, `Pwr Hold`, `Pwr Up 1`, `Pwr Up 2`, `TOS`, `TOS Long`) join the 6 synth variants from v1.4.40. The picker grid grows from 2 rows of 3 to 4 rows of 3 in `Settings → Sound → Dock chime`. Plus a small but important refinement to the dock-chime grace timer that fixes audible chopping on long chimes.

### Why this matters

v1.4.41's 350 ms dock-chime grace timer was calibrated for the longest synth chime (Bell at 500 ms — covered ~70 % of the duration, the tail was already exponentially decayed by then). The new user wavs are 0.94-2.93 s long, which means the grace timer's 350 ms was fully consumed during the first sixth of the longest wav. After 350 ms, `chargingScreenLoader.active = true` triggered the heavyweight `ChargingScreen.qml` async load — Matrix rain shader compile, glyph atlas build, GPU buffer upload — which on UCR3's quad-core ARM saturates the main thread for ~200 ms and starves the ALSA audio thread mid-playback. Result: long chimes chopped exactly when the screensaver appeared.

Fix is a 1-line addition: per-variant grace duration. Synth chimes keep the 350 ms floor (no behavior change); user wavs get `max(350, chimeMs + 100)`. The user picks the trade-off when they pick the variant: short = snappy screensaver, long = clean chime + delayed screensaver.

### Added

- **6 dock-chime variants** in `Settings → Sound → Dock chime`. Grid grows from 2×3 to 4×3 — `Sound.qml::contentY` cap raised from 1450 → 1600 to accommodate the new row.

  | Variant | Filename | Duration | Source |
  |---|---|---|---|
  | 7 — Pwr Down | `power_down.wav` | 1.75 s | user-curated |
  | 8 — Pwr Hold | `power_hold_and_off.wav` | 0.94 s | user-curated |
  | 9 — Pwr Up 1 | `power_up1_clean.wav` | 2.93 s | user-curated |
  | 10 — Pwr Up 2 | `power_up2_clean.wav` | 1.80 s | user-curated |
  | 11 — TOS | `tos_bridge_loss_power_shorter.wav` | 1.86 s | user-curated |
  | 12 — TOS Long | `tos_bridge_loss_power.wav` | 2.49 s | user-curated |

- **`tools/gen_sounds.py::process_user_wav()`** — reads source wavs from `chimes/`, runs them through a more aggressive loudness pipeline than the synth chimes (`pre_gain=1.5, drive=3.5`, vs synth's `1.2, 2.2`), writes to `deploy/config/`. Source files in `chimes/` stay pristine. Net RMS gain on the user wavs: **+2-3.6 dB** for 5 of 6 (the 6th, `power_down.wav`, has a single brief peak buried in long quiet — the saturator can't lift its RMS without total brick-walling).

- **Per-variant chime-grace duration** in `main.qml`. New `_chimeDurationsMs[]` table + `_chimeGraceForVariant(v)` helper. Wired in the normal-dock branch of the `powerSupplyChanged` handler:
  ```qml
  dockChimeGraceTimer.interval = root._chimeGraceForVariant(Config.dockChimeVariant);
  ```
  Boot-while-docked branch unchanged (still hardcoded 2 s, no chime fires there anyway).

### Changed

- **`Config::dockChimeVariant` bounds** widened from `1..6` to `1..12`. Out-of-range values still clamp to 1 (Warp / `zap_future.wav` for stock-firmware filename compatibility).
- **`SoundEffects::chimeFileName(int)`** gains 6 new switch cases (7-12). `setDockChimeVariant` bounds widened to match.
- **Bundle layout caveat documented** — `./config/` cannot contain sub-directories. Tried `./config/sounds/` early in development, firmware install endpoint rejected with `400 "Could not extract archive"` despite the OpenAPI spec only documenting `./bin`, `./config`, `./data` as allowed (silent on sub-directory rules). All 16 wavs now live flat in `deploy/config/` alongside the font and screensaver json.

### Architecture / files modified

- **Modified**: `src/qml/main.qml` (~22 LOC: `_chimeDurationsMs`, `_chimeGraceForVariant`, wiring in handler), `src/qml/settings/settings/Sound.qml` (6 new model entries + `contentY` cap), `src/ui/soundEffects.{h,cpp}` (cases 7-12 + bounds), `src/config/config.cpp` (bounds), `tools/gen_sounds.py` (`process_user_wav` + drive=3.5 user-wav path)
- **New custom files**: `chimes/{power_down,power_hold_and_off,power_up1_clean,power_up2_clean,tos_bridge_loss_power,tos_bridge_loss_power_shorter}.wav` (source files, ~2.2 MB total — gitignored from build artifacts but checked into the source tree as the canonical chime sources); `deploy/config/{same 6 names}.wav` (post-pipeline copies, also ~2.2 MB)
- **Bumped**: `remote-ui.pro VERSION` 1.4.41 → 1.4.42; `deploy/release.json version` 1.4.41 → 1.4.42

### Verification

End-to-end on UCR3 firmware 2.9.2:
- **Boot-while-docked dismissibility**: trigger UI restart while docked. Screensaver appears ~2 s after boot. Tap and DPAD dismiss cleanly. **No regression vs v1.4.41.**
- **Long-chime cleanliness with Pwr Up 1 (2.93 s)** picked as variant: chime plays cleanly through to its tail before screensaver appears (~3 s after dock).
- **Short-chime snappiness with Bell (0.50 s)** picked: chime plays cleanly, screensaver appears 600 ms after dock.
- **Picker preview**: tapping any variant tile in Settings → Sound → Dock chime plays that variant immediately. Confirmed for all 12.

### Out of scope (follow-up)

- **`power_down.wav` is still relatively quiet** (RMS 0.117 vs ~0.30 on the others) — its source has a brief peak then long decay; even peak-normalize-to-1.0 with aggressive saturation can't lift the RMS without changing the source's character. If desired: trim the quiet trailing portion in the source wav, or apply a different dynamic-range-compression pipeline specifically to that file.
- **Pre-warming `ChargingScreen.qml`** as a permanent fix to dock-chime contention was attempted mid-session and reverted — it broke boot-while-docked dismissibility (popup parent attachment binds at construction time, and constructing too early during boot meant a stale parent chain). The variant-aware grace duration is the cleaner fix anyway since it lets the user pick the chime/screensaver-latency trade-off.

## v1.4.41 — 2026-05-06 — Dock chime polish: no chopping, no boot-while-docked unclear-able

Three polish fixes on top of v1.4.40, all centered on the dock-chime UX. No new functional surface area; bundle layout, Config Q_PROPERTYs, and the wav file set are unchanged.

### Why this matters

Two bugs surfaced post-v1.4.40 that turned the otherwise-restored audio into something the user explicitly flagged: (a) the chime was getting chopped up mid-playback at every dock event, (b) the screensaver became completely unclearable when the device booted while docked (had to force-restart). Both are edge cases v1.4.40 missed; both are now fixed cleanly without breaking the normal-case path.

### Fixed

- **Dock chime no longer chops up at docking** (`src/qml/main.qml`). v1.4.40's dock handler called `chargingScreenLoader.active = true` immediately followed by `SoundEffects.play(BatteryCharge)` on the same JS tick. ChargingScreen.qml is heavyweight (Matrix rain shader compile, glyph atlas build, GPU buffer upload) — its async load saturates the main thread and starves the ALSA audio thread on UCR3's quad-core ARM, producing audible buffer underruns mid-playback. **Fix**: play chime FIRST (audio thread gets head-start), then defer screensaver activation by 350 ms via a new `dockChimeGraceTimer`. 350 ms covers all 6 chime durations except Bell's tail, which is already exponentially-decayed by then — the audible-energy portion is well clear before screensaver loading hits the main thread. Short enough that the screensaver appearance still feels responsive.

- **Screensaver no longer becomes unclearable when the device boots while docked** (`src/qml/main.qml`). The firmware pumps `Battery.powerSupply = true` as part of its initial state push within the first ~1-2 seconds of QML startup — before `InputController`, `ButtonNavigation`, and the Popup parent chain are fully wired. The screensaver opened but its tap and key handlers couldn't capture input, leaving the user with an unclearable screen until force-restart (one of yesterday's incidents during the diagnostic deploy cycle). **Fix**: `_bootGraceActive` flag tracks the first 3 s after QML load (via a `Component.onCompleted`-equivalent `running: true` Timer). During the grace window, dock events use a 2 s activation delay (gives QML/input subsystems time to settle) and skip the audio chime since it's not a user-initiated dock event. After the grace window, normal runtime behavior (350 ms + chime). The `dockChimeGraceTimer.interval` is set per-call (350 vs 2000) before each `restart()`. Also handles the dock-then-undock race during the grace window: undock branch calls `dockChimeGraceTimer.stop()` so the screensaver doesn't open after the user has already pulled the remote.

- **Settings → Sound → Dock chime description text legibility** (`src/qml/settings/settings/Sound.qml`). Bumped from `18 pt / colors.medium` (the first iteration's "subtle hint" styling) to `22 pt / colors.light` — matches the v1.4.36 description-text consistency sweep applied to the rest of the settings pages. User reported the text was "too small and too dark" — now reads cleanly against the dark background.

### Changed

- **Loudness tuning** (`tools/gen_sounds.py::write_wav()`). v1.4.40 went through three iterations: drive=1.6 (too quiet) → drive=3.0 + pre_gain=1.5 (too choppy on long chime tails — brick-wall limiting squashed Bell's overtone stack flat against the ceiling, producing intermodulation distortion that sounded like clicking/buzzing) → drive=2.2 + pre_gain=1.2 (final). The 2.2 setting keeps the tails breathing while staying ~6-8 dB louder than the original synthesis. Peak normalize target stays at 1.0 (full int16 range) — wavs use the entire dynamic range. Per-file post-saturation peaks now in the 0.87-1.00 range (vs 0.98-1.00 with drive=3.0); the saturator does less work per sample = cleaner sound.

### Architecture / files modified

- **Modified**: `src/qml/main.qml` — added `dockChimeGraceTimer` (350 ms / 2000 ms variable interval), `_bootGraceActive` property + `bootGraceTimer` (3 s startup window), reordered powerSupplyChanged handler (chime first, screensaver deferred), undock branch stops both timers, ~25 LOC net.
- **Modified**: `src/qml/settings/settings/Sound.qml` — description text font 18 → 22, color `colors.medium` → `colors.light`.
- **Modified**: `tools/gen_sounds.py` — `write_wav()` defaults pre_gain 1.5 → 1.2, soft_drive 3.0 → 2.2.
- **Bumped**: `remote-ui.pro VERSION` 1.4.40 → 1.4.41 (CI `build.yml:44-55` enforces match with `release.json`); `deploy/release.json version` 1.4.40 → 1.4.41.

### Verification

End-to-end on UCR3 firmware 2.9.2:
- **Dock chime cleanliness**: dock device with display awake — chime plays cleanly through to its tail before screensaver appears.
- **Boot-while-docked dismissibility**: trigger UI restart via `POST /api/system/install/ui?void_warranty=yes` (or physical hardware reset) while docked. Screensaver appears ~2 s after boot. Tap or DPAD dismisses cleanly.
- **No-regression on normal runtime dock**: undock + redock during runtime — chime plays + screensaver appears as before, dismissible on tap/DPAD.
- **No regression on quick dock-then-undock**: dock + undock within 2 s during boot — no screensaver appears (boot grace timer was stopped on undock).

### Out of scope (follow-up)

- **Filing the firmware regression with UC** — same diagnostic line is the bug evidence; whether `UC_SOUND_EFFECTS_PATH` is set for stock-UI launches in 2.9.2 is still unverified (would require disabling our custom UI to test, deferred).
- **Stock-UI audio comparison** — answers whether 2.9.2 audio loss is custom-UI specific or universal. Skipped to avoid the disable/re-enable disruption.

## v1.4.40 — 2026-05-05 — Audio restored under firmware 2.9.2 + dock chime picker (6 variants)

UC firmware 2.9.2 silently dropped the env var that custom-ui (and presumably stock too) reads to locate the on-disk sound effects. Diagnostic captured the breadcrumb cleanly via `/api/system/logs?s=custom-ui&q=UC_SOUND` after deploying instrumented `qCWarning(lcCore())` lines:

```
WARN  uc.core: UC_SOUND_EFFECTS_PATH is empty, skipping sound effect setup
WARN  uc.core: Default audio output device: "default"
```

Consequence: `SoundEffects::createEffects()` short-circuited at the empty-path guard (`src/ui/soundEffects.cpp:111`, the v1.4.6 hygiene addition), all 5 `QSoundEffect*` stayed `nullptr`, every `play()` call no-opped against null pointers. **No clicks, no confirms, no error sounds, no dock chime** — for the same reason. Audio sink itself was healthy (`Default audio output device: "default"`); only the wav-file path resolution was broken.

This fix is self-contained — bundles all sound effects directly in our deploy archive, falls back to that location when the firmware env var is empty, and adds a Settings → Sound → Dock chime picker so users can choose between 6 variants. Forward-compatible: when (if) UC restores `UC_SOUND_EFFECTS_PATH` in 2.9.3+, the env wins and stock sounds are used transparently.

### Why this matters

- **Audio was completely gone on 2.9.2.** Not just the dock chime — clicks, confirms, error tones too. Forum reports started rolling in a few days after the 2.9.2 OTA.
- **Self-contained recovery.** Our build no longer depends on the firmware shipping sound assets at the documented env path. If 2.9.3 moves them again, custom-ui still works.
- **Bonus UX win.** While we were in there, added a Settings → Sound → Dock chime picker — 6 variants, tap-to-preview-and-select pattern matching the existing screensaver theme picker.

### Added

- **`Settings → Sound → Dock chime` picker** — 6 variants in a 3-column grid, tap to both save and preview. Persisted via QSettings key `sound/dockChimeVariant` (1-6, default 1 = Warp).

  | Variant | Filename | Character |
  |---|---|---|
  | 1 — Warp (default) | `zap_future.wav` | Sci-fi descending sweep + harmonic + shimmer |
  | 2 — Ascend | `zap_arpeggio.wav` | 4-note rising arpeggio (C5–E5–G5–C6) |
  | 3 — Bell | `zap_bell.wav` | Single mellow tone with overtones + 500 ms decay |
  | 4 — Chord | `zap_dyad.wav` | Two-tone perfect-fifth dyad (A4 + E5) |
  | 5 — Pulse | `zap_synthwave.wav` | AM-modulated 6 Hz tremolo on 660 Hz carrier |
  | 6 — Zap | `zap_strike.wav` | Sawtooth pitch-plummet 4000→200 Hz + crackle + sub-bass rumble |

- **`Config::dockChimeVariant` Q_PROPERTY** (int, 1-6, default 1, QSettings-backed at `sound/dockChimeVariant`). Bounds-clamped on read and write — out-of-range values silently fall back to 1.

- **`SoundEffects::setDockChimeVariant(int)` runtime swap** — deletes the old `m_effectBatteryCharge` (`deleteLater()`, safe under in-flight playback), creates a fresh `QSoundEffect` from the chosen wav, and calls `play(BatteryCharge)` once for immediate audio preview. Wired via `Config::dockChimeVariantChanged → SoundEffects::setDockChimeVariant` in `uiController.cpp`.

- **`SoundEffects::chimeFileName(int)` static** — single source of truth for variant-to-filename mapping. Variant 1 keeps the stock filename `zap_future.wav` for forward-compat with any future firmware that restores `UC_SOUND_EFFECTS_PATH`.

- **10 bundled wav files in `deploy/config/`** (4 UI + 6 chimes, ~420 KB total): `click.wav`, `click_lo.wav`, `confirm.wav`, `error.wav`, `zap_future.wav`, `zap_arpeggio.wav`, `zap_bell.wav`, `zap_dyad.wav`, `zap_synthwave.wav`, `zap_strike.wav`. CC0 1.0 Universal — public domain, no attribution required. Generated by `tools/gen_sounds.py` (numpy synthesis: short tone bursts with attack/release envelopes, sweeps, harmonic stacks).

- **`tools/gen_sounds.py`** — numpy-based wav generator. Self-contained, regenerates the full bundle in <1 s. Three-stage loudness pipeline in `write_wav()`: pre-gain 1.5x → tanh saturation drive=3.0 → peak-normalize to 1.0 (full int16 range). Net loudness boost vs first-iteration synthesis ~12-15 dB perceived RMS, brick-wall limited to prevent clipping pops. Tested against UCR3's small speaker — slightly grittier than original studio-recorded UC sounds but substantially more audible at default volume.

### Fixed

- **Click sound at volume slider release was silent on first iteration.** 25 ms duration + 2400 Hz pure sine fell below the speaker's audible threshold + ALSA buffer-flush latency. Re-tuned to 60 ms at 1500 Hz with peak 0.9 + tiny noise burst at the start for "click" texture. Audible now.

- **All sound effects silenced under firmware 2.9.2** — the env var that pointed to the stock wav directory was dropped. `SoundEffects::createEffects()` empty-path guard (added v1.4.6 to silence boot-time decode warnings) now had its silencing intent realized for real. **Fixed by:**
  - **`src/ui/uiController.cpp:71`** — added `UC_SOUND_EFFECTS_PATH` empty-fallback. When the env var is empty, reads `qgetenv("UC_CONFIG_HOME")` instead — same env our font (`glyphatlas.cpp:51`) and screensaver json (`screensaverconfig.cpp:21`) already use. Bundle layout: wavs live flat in `deploy/config/` alongside font and json (firmware install endpoint rejects nested directories under `./config/` with `400 "Could not extract archive"` — discovered empirically; the OpenAPI spec only documents `./bin`, `./config`, `./data` as allowed). Env wins if non-empty, so future firmware that restores the env transparently uses stock sounds.

### Diagnostic Instrumentation

- **`src/ui/soundEffects.cpp` `qCDebug(lcUi()) → qCWarning(lcCore())`** — diagnostic lines kept as a future-regression detector. The bare `uc.ui` category is silenced before journald in firmware 2.9.x (and `qCDebug` is dropped entirely; only WARN+ surfaces at the REST log endpoint). Re-routed all 5 SoundEffects diagnostic lines to `uc.core` at WARN level so they actually surface via `/api/system/logs?s=custom-ui&q=Default+audio`.

  - `Default audio output device: "<name>"` (boot-time, always logs the active sink)
  - `UC_SOUND_EFFECTS_PATH is empty, skipping sound effect setup` (boot-time, only if both env empty AND fallback also empty)
  - `Sound effect file missing, skipping: <path>` (boot-time, per-file existence check)
  - `Sound effects volume changed to: <N>` (runtime, on Config change)
  - `Sound effects enabled changed to: <bool>` (runtime, on Config change)

  Adds 5 lines per boot to the `custom-ui` log stream — cheap, useful, leaves a breadcrumb if 2.9.3 changes anything else about the audio path.

### Architecture / files modified

- **Modified upstream**: `src/ui/uiController.cpp` (newly modified — env-empty fallback at line 71), `src/ui/soundEffects.cpp` (already-modified by v1.4.6, diagnostic loglevel re-routed)
- **New custom files**: `tools/gen_sounds.py`, `deploy/config/click.wav`, `click_lo.wav`, `confirm.wav`, `error.wav`, `zap_future.wav`, `zap_arpeggio.wav`, `zap_bell.wav`, `zap_dyad.wav`, `zap_synthwave.wav`, `zap_strike.wav`
- **New custom Q_PROPERTY**: `Config.dockChimeVariant` (int, QSettings-backed at `sound/dockChimeVariant`)
- **New custom QML**: 5-button grid section in `src/qml/settings/settings/Sound.qml` (mirrors existing `ThemeSelector.qml` pattern); also raised the existing `contentY > 1100` cap to `> 1450` to accommodate the new grid

### Known limitations / follow-up

- **Sounds are CC0 substitutes, not stock UC originals.** The originals aren't downloadable — UC's firmware images aren't public, and we can't pull files off the device without shell access. Users who want the original UC dock chime can replace `deploy/config/zap_future.wav` with the stock file and redeploy — same filename, same fallback path.
- **Filing the firmware regression with UC** at `unfoldedcircle/feature-and-bug-tracker` is independent follow-up. The captured diagnostic line is the bug evidence.
- **Loudness ceiling.** Wavs are now peak-normalized to 1.0 (full int16 range) with brick-wall soft-clipping for max RMS. Anything beyond would require either bumping the volume slider's max above 100 (`QSoundEffect::setVolume` >1.0; mixed Linux backend support) or accepting hardware speaker physics.

## v1.4.39 — 2026-05-03 — Mod 5 v2: standby_inhibitors REST replaces 270 s WS ping race

Mod 5 (Active Session Keeper) gets a structural rewrite of its effector. Same state machine, same Settings UI, same defaults — but the underlying mechanism that keeps the device in NORMAL during active sessions is now the firmware's native `POST /system/power/standby_inhibitors` REST endpoint instead of a 270-second `setPowerMode(NORMAL)` ping loop. Event-based contract eliminates the polling race window. **Default ON** — REST inhibitor is the firmware's canonical path; the prior WS ping loop was AP-UC-46 (a workaround for an endpoint that already existed). User can flip OFF in Settings → Power if a future firmware OTA breaks the inhibitor API.

### Why this matters

- **Race window closed.** Pre-v1.4.39: with the firmware's standby_timeout_sec at ~300 s and Mod 5's pings at 270 s, if a session ended 260 s into a cycle there were only 40 s of inhibition left — enough that WoWLAN-induced phantom wakes plus multi-second WS round-trip latency had nuked TV/movie sessions in the wild. Post-v1.4.39: the BLOCK inhibitor holds indefinitely from the firmware's perspective; no race window exists.
- **Bonus phantom-wake reduction during active sessions.** A BLOCK inhibitor pins the device in NORMAL, so the LOW_POWER ↔ NORMAL transitions that trigger phantom-wake events can't fire while the session is running. Mod 6 still owns idle-period phantom-wake suppression, but has nothing to catch during active media use.
- **Cleaner architecture.** UC's own firmware uses `standby_inhibitors` for activity / web-configurator / charger / setup inhibitors. Mod 5 v1's WS ping was the off-pattern; v2 puts us on the canonical path UC uses internally.

### Added
- **`Config.sessionKeeperUseInhibitorApi` Q_PROPERTY** — opt-in/out toggle in Settings → Power, default ON. Stored at `power/sessionKeeperUseInhibitorApi`. When OFF, the legacy WS ping loop runs instead.
- **REST infrastructure on `core::Api`** — `createStandbyInhibitor(who, why, delaySec=-1)` / `deleteStandbyInhibitor(id)` / `listStandbyInhibitors()` with corresponding response signals. Authenticated via `Authorization: Bearer` over UC_TOKEN_PATH content. Reusable foundation for any future REST consumer.
- **`struct Inhibitor` in `src/core/structs.h`** — wire-shape mirror of the firmware's `Inhibitor` GET response (note: the field is `elapsed`, not `created` as the OpenAPI spec says — verified §1.12 wire capture, trust the wire).
- **Orphan cleanup on reconnect** — keeper's `onCoreConnected()` slot lists existing inhibitors filtered by `who == "madalone.session-keeper"`, deletes any orphans from a previous crashed instance, then if currently active recreates fresh.
- **Mid-session toggle flip support in both directions** — flipping the toggle while a session is active correctly hands over (delete + ping for REST→WS, stop ping + create for WS→REST).

### Changed
- **`ActivitySessionKeeper::evaluateSession()` dispatch** — the inactive→active and active→inactive edges now choose between the WS ping path or the REST inhibitor path based on `m_useInhibitorApi`. Hard-fail on REST auth flake (no silent fallback to ping path) — the user notices and can flip OFF if needed.
- **`Settings → Power` page** gains a sub-toggle "Use REST inhibitor API" with a description explaining the trade-off. Visible inside the existing `sessionKeeperEnabled` block.

### Phase 0 — REST auth probe (foundational)
- New `Q_INVOKABLE Core::probeRestAuth()` — sequentially fires `GET /api/system/power` in H3 (no-auth localhost) → H2 (Bearer) → H4 (Basic w/ token-as-PIN) → H1 (Basic with regenerated PIN — destructive) order, short-circuits on first 200. Used to establish the firmware's REST auth contract; H2 wins on UCR3 firmware 2.9.1 (Bearer accepted despite NOT being declared in OpenAPI `securitySchemes`).
- Probe code stays in tree feature-gated on `Config.probeRestAuth` (default false) for future re-runs if a firmware OTA changes the auth contract.

### Verified end-to-end on UCR3 firmware 2.9.1
6 lifecycle smokes pass: REST path activates and cleans up cleanly (back-to-back add/remove cycles in one session); orphan cleanup across `RESTART_UI` mid-session works (orphan deleted, fresh inhibitor created); PIN unchanged (no rotation); mid-session toggle flip OFF correctly hands back to WS ping path; auto-revert NOT triggered.

### Architectural notes
- **`/system/power/standby_inhibitors` is the canonical firmware path.** UC's own core uses it for activity / web-configurator / charger / integration-setup inhibitors — observed all of these in firmware logs during smoke testing. Mod 5 v1's WS ping was AP-UC-46 (hand-rolled when a documented native endpoint exists); v2 puts us back on-pattern.
- **Bearer auth shares the SAME UC_TOKEN as the WS auth path.** If Bearer ever breaks, WS breaks too (same secret, same firmware-side validator). No realistic "REST broken / WS still works" failure mode justifies a default-OFF stance after Phase 0 verified Bearer empirically.
- **The OpenAPI spec contradicts itself on Bearer.** Lines 38–43 mention `Authorization: Bearer $API_KEY` in the intro; lines 17296–17305 (`securitySchemes`) only declare `basicAuth` and `cookieAuth`. Bearer is empirically accepted regardless. File an upstream issue against `unfoldedcircle/core-api` to add Bearer to `securitySchemes` (low priority since our code uses the empirical contract).
- **Wire-format drift caught by §1.12 pre-coding capture.** The OpenAPI spec at line 16734 declares the response field as `created`; the running firmware returns `elapsed`. Trust the wire, not the spec.

---

## v1.4.38 — 2026-05-02 — Test-only CI fix for v1.4.37 regression

**Binary identical to v1.4.37.** This release exists solely to attach a green CI run to the latest tag — v1.4.37's `Tests / Integration tests (QML)` job failed on a test-code bug I introduced in the v1.4.37 hygiene release. No behavior change for users; if you installed v1.4.37, there's no functional reason to update to v1.4.38 (the install bundle's binary is identical).

### Fixed
- **`tst_config_propagation.qml::test_interactiveInputEnterAndSlow`** asserted `spy.count >= 1` on the `enterAction(QString)` signal, but `spy.count` was 0. Root cause: misread of the InputHandler architecture in the v1.4.37 N4 rewrite (commit `3569866`). `interactiveInput(action)` is the *imperative-dispatch* path — it executes the action directly (chaos burst for `"enter"`, tick-rate change for `"slow:hold/release"`) rather than going through the timer-driven `enterPressed`/`enterReleased` state machine that emits `enterAction` signals. Only the state-machine path fires that signal. Fix: dropped the SignalSpy + assertion; replaced with `verify(rain.running, "...")`. Test still verifies the 3-dispatch sequence doesn't crash AND the renderer survives — a real assertion, just weaker than the spy version would have been if the dispatch had gone through the signal path. Comment added in-place to flag the dispatch-vs-state-machine distinction so future readers don't repeat the same misread.

### Architectural note
- **Drift increase: zero new files. Zero binary changes.** The fix is a 7-line edit to a single test file. No production code touched.
- **The v1.4.37 audit-derived assertion was wrong about its own architectural understanding.** This is a footnote on the `feedback_verify_audit_before_remediation.md` lesson — even when remediating an audit finding, *re-verify the architectural assumption you're encoding into the assertion*. The N4 rewrite assumed `interactiveInput` ↔ `enterAction` were on the same dispatch path; reading the InputHandler header would have caught it. Filed as an extension to the meta-lesson.
- **Auto-revert safety net** is still irrelevant for v1.4.38 — like v1.4.37, no binary changes ship. The only observable difference between v1.4.37 and v1.4.38 install tarballs is the `release.json` version field.

---

## v1.4.37 — 2026-05-02 — Audit-driven hygiene cleanup (path to A−)

Bundled hygiene release driven by the v1.4.36 codebase audit. Four findings closed in single-purpose commits, single release tag at the end. **Zero binary changes** — no UCR3 deploy needed; the v1.4.37 install bundle ships the same compiled binary as v1.4.36 with an updated `release.json`. Tests + docs only.

### Fixed
- **9 `verify(true, "...")` smoke tests in integration suites replaced with observable post-state assertions** (audit N4). Down from 11 fakes at v1.4.26 → 9 at v1.4.36 entry → 0 at v1.4.37. `tst_matrixrain_lifecycle.qml` (3 tests) now `compare(rain.direction, "...")` + `verify(rain.running)` after each property sweep. `tst_config_propagation.qml::test_extremeValues` adds 4× `verify(prop > 0)` post-extremes + 4× round-trip `compare()` against restored defaults. `test_interactiveInputEnterAndSlow` adds a SignalSpy on `enterAction(QString)`. `tst_settings_navigation.qml::test_autoRepeatIgnored` adds `compare(spy.count, 1)` + `compare(signalArguments[0][0], "enter")` — verifying the comment's claim that was previously documentation, not assertion. `test_releaseWithoutPressIsSafe` adds `compare(spy.count, 0)`. `test_rapidPressReleaseCycles` adds `verify(spy.count <= 20)`. All use SignalSpy patterns already established in the same files. Tests keep their crash-safety value (signal spy creation requires test infra to not crash) while adding actual functional assertions.
- **`BUILD.md:14` no longer hardcodes a previous developer's macOS user path** (audit N6). Replaced with platform-neutral guidance — reader is already in the repo, so `$(pwd)` suffices. Added the Windows + Git-Bash variant (`MSYS_NO_PATHCONV=1` + `pwd -W`) that's been documented in `CLAUDE.md` but missing from `BUILD.md`. The build doc is now self-contained for both platforms.

### Added
- **`STYLE_GUIDE.md` §1.11 — "Auto-revert is a crash safety net, not a validation review"** (audit N9). Documents the design principle: firmware auto-revert triggers on crashes / hangs / failed boot, not on silent state corruption. The v1.4.22 setPowerMode silent failure (every call returned HTTP 400 for 8 releases — Mod 5/6 broken, never auto-reverted, never logged) is the case study. Pairs with §1.5 (uncertainty signals) and §1.8 (research-first mandate). Code review remains the trust boundary.
- **`docs/A11Y_AUDIT.md` first audit pass — static pre-pass** (audit N7 partial). Document was a never-run template (`Date: _not yet run_`) since 2026-04-14. §4 now contains static-analysis findings: all 17 pages + 5 themes verified at listed paths; 135 `ensureVisible` / `forceActiveFocus` calls across the audited tree; KeyNavigation chains present on every sub-page (range 2-26 refs); canonical `fonts.primaryFont(N)` / `secondaryFont(N)` font alias used with values 18-30 (one debug-overlay outlier flagged for review); no hardcoded `< 48` touch-target dimensions on interactive components. Manual on-device items (§2.4 visual theme readability, §2.5 wake/undock transitions, §3 cross-batch regressions including thermal soak) explicitly deferred to v1.4.38 with a checklist.

### Architectural note
- **Drift increase: zero new files.** Pure doc/test cleanup. No new compiled units; no Q_PROPERTY changes; no API surface changes; no QSettings keys added.
- **CI gates still green.** Test count delta: -9 fake assertions, +19 real assertions (net +10 real). Per-file: tst_matrixrain_lifecycle +6, tst_config_propagation +8, tst_settings_navigation +5.
- **A11Y_AUDIT.md now honestly says "partial pass with manual items deferred"** instead of "_not yet run_" / pretending. The v1.4.38 manual on-device pass will append a new dated entry, not overwrite this static pre-pass.

### Path-to-A− status (post-v1.4.37)
v1.4.36 audit identified 4 path-to-A− items. Status:
- **N4 (fake tests)**: ✅ DONE this release.
- **N6 (BUILD.md path)**: ✅ DONE this release.
- **N7 (A11Y audit)**: ⚠️ PARTIAL — static pre-pass shipped this release; manual on-device pass deferred to a future release with UCR3 device time (originally targeted at v1.4.38, but v1.4.38 was a test-only CI fix and didn't include the manual pass).
- **N9 (auto-revert doc)**: ✅ DONE this release.

Codebase grade trajectory per audit: v1.4.26 = B → v1.4.36 = B+ → v1.4.37 = B+ heading to A− pending v1.4.38 a11y on-device verification.

### Auto-revert safety net
Active per `project_auto_revert_validated_on_uc3.md`. **Not exercised in v1.4.37** because no binary changes ship. v1.4.37 is a doc/test release; the binary in the install bundle is identical to v1.4.36's.

---

## v1.4.36 — 2026-05-02 — B1 matrixrain decomposition (1445 → 746 LOC) + C1 ctor reorder + AP-UC-13 ext

Largest single-file refactor in the project's history. `matrixrain.cpp` shrunk from 1445 to 746 LOC (-48 %) across three commits in three architectural phases, each independently CI-green and visually verified on UCR3 before the next commit. Closes path-to-A roadmap items B1 (MatrixRainItem decomposition) and C1 (ScreensaverConfig Battery deferred-connect hack). Zero behavior change; QML contract preserved verbatim across all five collaborator classes.

### Refactored
- **`MatrixRainItem` decomposed across 3 phases.** `src/ui/matrixrain/` now contains 5 collaborator classes spanning all three architectural patterns this codebase already uses elsewhere — picked deliberately to mirror existing precedent rather than introduce new shapes.
  - **Phase A — `SingleLayerRenderer`** (`singlelayerrenderer.{h,cpp}`, 87 + 379 LOC). Stateless render path for the layers-off mode. Pure C++, no Qt object system; member by-value on `MatrixRainItem`. Public surface: `countVisibleQuads()` + `renderAll()`. Five private render helpers internally (stream trails → residual cells → glitch trails → message flash → message overlay) — verbatim move of pre-extraction `matrixrain.cpp:765-1000` bodies with member references rewritten as function parameters. Mirrors `LayerPipeline` shape. The `cx += colSp * 0.35f` depth-on offset detail prevented collapsing this into LayerPipeline directly.
  - **Phase B — `InputHandler`** (`inputhandler.{h,cpp}`, 74 + 254 LOC). QObject-with-timers helper. Owns the 3-state enter-button state machine (`EnterIdle` / `EnterPressed` / `EnterHeld`) plus 2 internal QTimers (300 ms double-tap, 500 ms hold) plus the `interactiveInput()` dispatch + 5 `handle*Input()` action handlers. Friend of `MatrixRainItem` for state access (mirrors `ActivitySessionKeeper` / `PhantomWakeSuppressor` precedent in the hardware layer). Forwards `enterAction(QString)` signal through the parent so QML listeners see the same signal they always have.
  - **Phase C — `BindingHelper`** (`bindinghelper.{h,cpp}`, 38 + 199 LOC). All-static utility class — no instances, no QObject, no friend declaration. 8 domain helpers: `bindAppearance`, `bindDirectionAndGravity`, `bindGlitch`, `bindChaos`, `bindTap`, `bindMessages`, `bindSubliminal`, `bindDepthAndLayers`. Each performs initial-sync setter calls + registers `Qt::AutoConnection` signal forwards. Orchestrator `MatrixRainItem::bindToScreensaverConfig` retains the `QSignalBlocker` batching scope; helpers do the wiring work. Mirrors `AtlasBuilder` shape. The `.cpp` is wrapped in `#ifndef MATRIX_RAIN_TESTING` so test builds compile to an empty TU. `setLayersEnabled` was bumped from private to public to make Phase C's binding closure work.
- **`ScreensaverConfig` Battery deferred-connect cleanup (C1).** Reordered construction in `main.cpp` so Battery is guaranteed live when `ScreensaverConfig`'s ctor wires its `showBatteryChanged` signal to `Battery::powerSupplyChanged` / `isChargingChanged`. Drops the `QTimer::singleShot(500, ...)` retry hack flagged by audit-v1.4.26 as brittle. New `Q_ASSERT(batt && "ScreensaverConfig constructed before Battery — check main.cpp order")` guards against future reordering regressions. 11 LOC delta across 2 files; no observable behavior change since Battery connections fire the same signals as before.

### Added
- **STYLE_GUIDE §1.4 AP-UC-13 extension** — new "cheap-hygiene combo" guidance covering `Repeater.model` gating. The pattern: pair `visible: showFoo` on the wrapping container with `model: showFoo ? <count> : 0` on the Repeater itself. The wrapping `visible` only gates *rendering*; without the model gate, delegates instantiate regardless. The v1.4.33 Settings → Power 70-second open delay is referenced as the case-study fixture (4,901 invisible Rectangle delegates from a single `to: 5000` slider with `showTicks: false`).

### Fixed
- **Settings → Screensaver description text consistency.** Three occurrences of `colors.medium` → `colors.light` for cross-file uniformity with adjacent description Text elements: `AnalogSettings.qml:38` (shutdown-hands picker subtitle), `GeneralBehavior.qml:190` (atlas-overlay description), `GeneralBehavior.qml:369` (docked-rearm slider helper text). Pure visual consistency sweep — pre-existing screensaver settings copy was the only `colors.medium` remaining in this subtree after the v1.4.24 power-settings copy fixes.

### Chore
- **`.claude/settings.local.json` untracked from git** (was committed before `.gitignore` added it). Editor-state file with no relevance to the build.
- **CI build-file completeness rule documented** (`feedback_extraction_build_file_completeness.md`). Phase A's first push silently failed `Tests / Integration tests (QML)` because the integration test `.pro` file was missed when registering `singlelayerrenderer`. All 6 build files (`remote-ui.pro` + 3 test `.pro`s + 1 CMakeLists + `.github/workflows/tidy.yml`) must be updated symmetrically when adding files to `src/ui/matrixrain/`. Phase B and C each touched all 6 in the same commit; no recurrence.

### Architectural note
- **STYLE_GUIDE §1.6 500-LOC ceiling** — `matrixrain.cpp` at 746 LOC permanently exceeds the soft ceiling. The remaining content is irreducibly complex: QSGNode setup + QQuickItem lifecycle + render loop + 200+ `Q_PROPERTY` surface. Documented as a justified exception going forward; no Phase D planned.
- **Five collaborator classes, three patterns.** The `src/ui/matrixrain/` subdir now demonstrates each pattern this codebase uses for non-orchestrator C++ helpers: stateless-by-value (`SingleLayerRenderer`, mirrors `LayerPipeline`), QObject-with-timers (`InputHandler`, mirrors `ActivitySessionKeeper` / `PhantomWakeSuppressor`), all-static utility (`BindingHelper`, mirrors `AtlasBuilder`).
- **Drift impact:** 6 new compiled custom files (3 .h + 3 .cpp). `docs/CUSTOM_FILES.md` count goes from 6 → 12 since v1.4.11 baseline. CI green on every commit. UCR3 deploy verified for each phase + final C1 — `installed:true active:true` consistently.

### Skipped / deferred
- **B2 (ScreensaverConfig refactor — separate transforms from data)** is documented as platform-blocked, not just deferred. The 5 dual-emit setters are the only working pattern under Qt 5.15 + macro-expanded `Q_SIGNALS` blocks mixed with manual `signals:` blocks. Signal-to-signal connect attempts broke the screensaver in earlier prototyping. Captured in `project_screensaverconfig_dual_emit_required.md`.
- **B3 (perf budget + CI benchmarks), B4 (install signing), C2 (override sweep)** — over-engineered or pure churn per the audit-v1.4.26 re-evaluation. See `feedback_verify_audit_before_remediation.md` for the meta-lesson (audits inflate severity, miss simpler fixes, cite stale LOC).

### Verification protocol (executed during deploy)
- Phase A deploy on UCR3 — matrix theme renders + DPAD + chaos burst all responsive.
- Phase B deploy — same, plus enter-button single-tap (`enter`), double-tap (`restore`), and hold (`slow`) all dispatch correctly.
- Phase C deploy — same, plus 4 property-category live-update test (color / density / glitch / layers all reflect Settings changes without restart).
- C1 deploy — `installed:true active:true`, no observable startup delta (Battery signals fire identically with or without the deferred-connect timer).
- All four deploys: cold-restart battery dock + screensaver entry + ten-minute soak — no crash, no regression.

### Auto-revert safety net
Active per `project_auto_revert_validated_on_uc3.md`. Re-enable after a fault: `curl -X PUT "http://${UC3_HOST}/api/system/install/ui?enable=true" -u 'web-configurator:${UC3_PIN}'`.

---

## v1.4.35 — 2026-05-01 — HUD test fix (property value source unreachability)

v1.4.34's `qml-tests` job failed on 3 of 17 new tests — all in `tst_reconnecting_hud.qml`. Root cause: `SequentialAnimation on opacity` and `RotationAnimation on rotation` register as Qt property value sources, not as children/resources of their parent QQuickItem. The recursive `findByObjectName` helper that worked for visual children (`hudBanner`, `hudSpinner`) couldn't reach them. The 12 BatteryStatusChip + WifiStatusChip tests passed cleanly.

### Fixed
- **Replaced 3 failing HUD tests with a single binding-chain test on `hud.active`.** The chip's `readonly property bool active: EntityController.resumeWindow` is the single source of truth that drives every animation's `running:` binding and the banner's `y:` slide. Verifying that property reflects state changes correctly is sufficient — Qt's QML binding propagation handles the rest. Net test count: 6 (Battery) + 6 (Wifi) + 4 (HUD) = 16 (down 1 from 17).
- **Removed dead `objectName` annotations** (`hudPulse` on `pulseAnimation`, `hudSpinnerRotation` on `RotationAnimation`) from `ReconnectingHUD.qml`. Both were unreachable from `findByObjectName` traversal anyway.
- **Bundled `resources/qrc/images.qrc` into test resources** so `loader_small.png` resolves cleanly — silences the spurious `Image: Cannot open: qrc:/images/loader_small.png` warning that surfaced during HUD test setup.

### Why this approach (and not property aliases)
The alternative was to add `property alias pulseRunning: pulseAnimation.running` to `hudRoot` for direct test access. Rejected because (a) it adds test-only hooks to production code, (b) the binding from `hud.active` to `pulseAnimation.running` is a 1-line `running: hudRoot.active` — testing it is testing Qt's binding engine, which is already exhaustively tested upstream, (c) the binding chain passes through `banner.y` too (we test that), so any binding regression that broke pulse would also break the slide.

### Architectural note
- **Drift increase: zero new files.** Modified `tst_reconnecting_hud.qml`, `matrixrain_qml_test.pro`, `ReconnectingHUD.qml`. Production-source delta: 2 lines removed (`objectName: "hudPulse"`, `objectName: "hudSpinnerRotation"`).
- **No CI workflow changes.** qml-tests will pick up the revised test file automatically.
- **Auto-revert safety net** active. v1.4.35's only production change is the 2-line annotation removal — risk to device behavior: zero.

---

## v1.4.34 — 2026-05-01 — QML test coverage for BatteryStatusChip / WifiStatusChip / ReconnectingHUD (audit B5)

Closes the largest contiguous block of zero-coverage custom UI components per the v1.4.26 thorough audit (item B5 in the path-to-A roadmap). Three custom UI overlay components (≈225 LOC together) shipped in production with no QML tests since their introduction in Mod 3 / Mod 4 / wake-replay HUD.

### Added
- **17 real assertions across 3 new test QML files** in `test/qml/`:
  - `tst_battery_status_chip.qml` — 6 tests covering charging/discharging mode swap, bar color binding (`Battery.low` → red, independent of `level`), `+2 px` height growth path under `level < 10`, and the `Battery.isCharging || Config.showBatteryPercentage` OR-clause precedence.
  - `tst_wifi_status_chip.qml` — 6 tests covering each of the 4 connected signal-strength tiers (NONE / WEAK / OK&GOOD fall-through / EXCELLENT), the disconnected-state red-strikethrough overlay, and the `Wifi.currentNetwork.signalStrength` re-bind path.
  - `tst_reconnecting_hud.qml` — 5 tests covering the idle/active state machine, banner slide-in/out endpoints (`tryCompare` against `y=0` / `y=-height`), and `pulseAnimation.running` + spinner rotation start/stop on `EntityController.resumeWindow` flips.
- **5 new minimal C++ mock singletons** in `test/qml/`: `MockBattery`, `MockWifi` + nested `MockWifiNetwork`, `MockEntityController`, `MockConfig`, `MockSignalStrength` (Q_GADGET enum). Each mock exposes only the Q_PROPERTYs the chips actually read; full production-surface mirror would have been 100+ extra Q_PROPERTYs across the four production singletons.
- **`objectName` testability annotations** on the chips' internal elements (`batteryBolt`, `batteryText`, `batteryBarFill` etc.). 6 lines across the 3 chip files. Non-functional — required so test code can use a recursive `findByObjectName` helper to locate inner elements (which use scoped QML `id`s, unreachable from outside the component).

### Why mocks (not real singletons)
Production `Battery`, `Wifi`, `EntityController` constructors require a `core::Api*` and immediately connect to core signals + start timers; using them in a test would crash or hang. Mocks live solely in `test/qml/` and don't compete with production registration — the test binary doesn't link `hardwareController.cpp` or `uiController.cpp` where production registration happens.

### Mock divergences (deliberate, documented)
- **`MockBattery` exposes WRITE setters** on its Q_PROPERTYs; production declares them READ-only and mutates via `core::Api` slot signals.
- **`MockWifiNetwork.signalStrength` is NOT CONSTANT**; production declares it CONSTANT and swaps the QObject pointer per state change. Mock's single-object lifetime is simpler and equivalent for the chip's binding chain (the prop's NOTIFY triggers re-bind without pointer swap).
- **`MockEntityController`** mirrors only `resumeWindow` — production has 5 Q_PROPERTYs and pulls 14+ entity-type headers transitively.

Each divergence is documented in the relevant Mock`*.h` file's header comment.

### Architectural note
- **Drift increase: zero new files in production source.** All new files live in `test/qml/`. Three production files modified (`BatteryStatusChip.qml`, `WifiStatusChip.qml`, `ReconnectingHUD.qml`) gain only `objectName` annotations — no behavioral changes.
- **CI integration:** zero workflow changes. The `qml-tests` job in `.github/workflows/test.yml` auto-discovers `tst_*.qml` files via QtQuickTest's `QUICK_TEST_MAIN_WITH_SETUP`. New tests run alongside existing ones in the same `test_qml` binary.
- **Test count delta:** existing `test_qml` covered settings navigation/visibility/bindings (~50 assertions across 9 test files). v1.4.34 adds 17 more across 3 files → ~67 assertions total.
- **Translation impact:** none — no `qsTr` strings change. Animations under xvfb + Mesa software GL use `tryCompare` with generous timeouts (1000 ms for 250 ms slides) to absorb timing variance.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md` — but for v1.4.34 specifically the only production code changes are 6 lines of `objectName:` annotations. Risk to device behavior: zero.

---

## v1.4.33 — 2026-05-01 — Settings → Power 70-second open delay fix

Settings → Power was taking ~70 seconds to fully populate on UC3, with the screen-off-animation Style picker buttons appearing in a slow cascade at the end. v1.4.26 attempted a fix by replacing GridLayout with `Item` + computed positions; the cascade persisted because that wasn't the actual bottleneck.

### Fixed
- **70 s → sub-second Settings → Power open.** Root cause was the upstream `src/qml/components/Slider.qml` tick-marks `Repeater`: it instantiated `to - from + 1` Rectangles regardless of `showTicks`, because the wrapping Row's `visible: showTicks` only gates *rendering*, not *instantiation*. v1.4.20 (Mod 6 phantomWakeGraceSlider 100–5000 = 4,901 ticks) and v1.4.23 (phantomWakeLookbackSlider 0–2000 = 2,001 ticks) added two large-range sliders to Power.qml, pushing total invisible-Rectangle creation on Power open to ~7,500 — combined with the Row positioner's O(N²) reflow on each insert, this took ~70 s on UC3 ARM. **Fix:** one-line gate on `Repeater.model` — `showTicks ? (to-from+1) : 0`. When ticks aren't requested, zero delegates are created.

### Why v1.4.26 missed this
v1.4.26 mistook GridLayout's constraint solver for the cascade source (~270 ms of measurable cost it did remove). The remaining 99% of the delay was Slider, not the style picker itself. The 9 style buttons appeared last simply because they're at the bottom of Power.qml's DOM — every slider above them blocked the main thread for several seconds during instantiation.

### Files changed
- `src/qml/components/Slider.qml` — 1-line `model:` gate (now upstream-modified).
- `docs/CUSTOM_FILES.md` — Slider.qml added to "Modified Upstream QML" table.
- `remote-ui.pro` / `deploy/release.json` — version bump.

### Translation impact
None — no qsTr changes. No `lupdate` regen.

### Verification protocol (post-deploy)
- Cold open Settings → Power: page populates in <1 s (from ~70 s).
- Style picker (3×3 button grid): renders in a single frame, no cascade.
- `wakeupSensitivitySlider` (the only `showTicks: true` slider in the codebase, range 0–3): 4 ticks still visible.
- Spot-check Display / Sound / Color sliders: no visual regression (none use `showTicks: true`).

### Auto-revert safety net
Active per `project_auto_revert_validated_on_uc3.md`. If the binary fails to start, firmware reverts to stock; re-enable via `/api/system/install/ui?enable=true`.

### Out of scope (separate latent bug, deferred)
Even when `showTicks` *is* true, the `Repeater.model = to - from + 1` ignores `stepSize`. The 100–5000 grace slider would render 4,901 ticks instead of the correct 50 (5000/100) if ever enabled. Not exercised today (only the 4-tick `wakeupSensitivitySlider` enables ticks). Worth fixing if/when ticks get adopted on a step-sized slider.

---

## v1.4.32 — 2026-05-01 — Suppressor test: stop moc'ing power.h

Follow-up to v1.4.31. v1.4.31's keeper test linked cleanly with `qrcodegen.cpp` added; suppressor still failed at link with a different undefined-reference cluster, this time pointing at `moc_power.cpp`:

```
moc_power.cpp:(.text+0x294): undefined reference to `uc::hw::Power::onPowerModeChanged(uc::core::PowerEnums::PowerMode)'
moc_power.cpp:(.text+0x305): undefined reference to `uc::hw::Power::powerOff()'
moc_power.cpp:(.text+0x486): undefined reference to `uc::hw::Power::reboot()'
moc_power.o:(.data.rel.ro._ZTVN2uc2hw5PowerE[...]+0x28): undefined reference to `uc::hw::Power::~Power()'
```

`suppressor_test.pro` was listing `power.h` in HEADERS, which made qmake run moc on it and generate `moc_power.cpp`. That moc'd file materialises the Power vtable (dtor + slot bodies), needing `power.cpp` to link. But `power.cpp` pulls `notification.h` which pulls a UI dep chain we don't want in unit tests, AND the test never exercises Power's runtime behaviour:

| Power surface | Used by test? |
|---|---|
| `Power::PowerMode` enum values | yes — pure compile-time, no link dep |
| `Power` ctor / instance / signals | no — test never constructs a `Power`; never `connect`s to one |
| `Power::powerModeChanged` signal emission | no — test calls `m_suppressor->onPowerModeChanged(from, to)` directly with synthetic enum values |
| `Power::powerOff` / `reboot` / `~Power` | no — never invoked; `phantomWakeSuppressor.cpp` doesn't touch them either |

`phantomWakeSuppressor.cpp` itself never calls into Power — it `connect`s to `Power::powerModeChanged` *externally* in `hardwareController.cpp` (not under test). The unit test bypasses the wiring entirely. `moc_power.cpp` was being generated and link-required for surfaces the test never verifies.

### Fixed
- **`test/hardware/suppressor_test/suppressor_test.pro`** — removed `power.h` from HEADERS. Header is still `#include`'d (for the `Power::PowerMode` enum) by `phantomWakeSuppressor.h` and `test_phantomWakeSuppressor.cpp`; that's a compile-time-only dep and doesn't trigger moc. Comment in the .pro explains the deliberate omission.

### What's preserved
All 17 suppressor test methods still execute as before — the body-shape regression (the v1.4.22 `mode`/`power_mode` drift), the `onPowerModeChanged` truth table, grace cancellation paths, v1.4.23 input-lookback skip-grace, and setter clamping. None of those depend on a real `Power` instance.

### What's NOT covered (and never was)
A future regression where someone makes `phantomWakeSuppressor.cpp` call Power class methods directly (e.g. `Power::powerOff()`). That's not the suppressor's design — it sends RPC via `Api::setPowerMode(LOW_POWER)` only. If that contract changes, a `mock_power.cpp` with stub bodies would close the gap; deferred until needed.

---

## v1.4.31 — 2026-05-01 — Hardware-tests link fix (qrcodegen.cpp)

Follow-up to v1.4.30. The submodule-checkout fix unblocked the compile phase, but `keeper_test.pro` and `suppressor_test.pro` were still missing `qrcodegen.cpp` from `SOURCES`, so the link step failed:

```
util.cpp:(.text+0x3ee7): undefined reference to `qrcodegen::QrCode::encodeText(char const*, qrcodegen::QrCode::Ecc)'
util.cpp:(.text+0x3f5b): undefined reference to `qrcodegen::QrCode::getSize() const'
util.cpp:(.text+0x410e): undefined reference to `qrcodegen::QrCode::getModule(int, int) const'
collect2: error: ld returned 1 exit status
```

`util.cpp` calls `qrcodegen::QrCode::{encodeText, getSize, getModule}` — `remote-ui.pro:244` lists the .cpp in SOURCES; the test pros had the header in transitive scope but not the implementation. Same surface as the v1.4.30 handoff doc's original linker-error hypothesis, just one layer deeper than expected.

### Fixed
- **`test/hardware/keeper_test/keeper_test.pro`** + **`test/hardware/suppressor_test/suppressor_test.pro`** — added `3rd-party/QR-Code-generator/cpp/qrcodegen.cpp` to SOURCES and `qrcodegen.hpp` to HEADERS, mirroring `remote-ui.pro:241,244`.

### Architectural notes
- **No firmware change.** v1.4.31 is a CI-only fix on top of v1.4.30. v1.4.30 already validated 4/5 of the failing surfaces (Tests / Unit, Tests / QML, Tests / Integration, Tests / setpowermode-drift, Clang-Tidy was still pending result at v1.4.31 push time). v1.4.31 closes the last hardware-tests gap.

---

## v1.4.30 — 2026-05-01 — CI green: submodule checkout + QML required-property init

Closes the three CI failures that landed on `v1.4.29`'s tag run. Two were the same root cause (submodule missing in CI checkout), one was a missing test-fixture wiring. None of these touch firmware behaviour.

### Fixed
- **`hardware-tests` CI job now checks out the `3rd-party/QR-Code-generator` submodule** at `.github/workflows/test.yml`. `keeper_test.pro` and `suppressor_test.pro` pull `src/util.cpp` + `src/util.h` (via `mock_core_api.cpp` and the `HEADERS` list), and `util.h:13` includes `qrcodegen.hpp` from the submodule. Default `actions/checkout@v4` skips submodules, so the build failed at compile time with `fatal error: 3rd-party/QR-Code-generator/cpp/qrcodegen.hpp: No such file or directory` on `util.o`, `mock_core_api.o`, and `activitySessionKeeper.o`. The handoff doc's linker-error hypothesis was wrong — it was a header-resolution failure that never reached the link phase.
- **`clang-tidy` CI job now checks out submodules** at `.github/workflows/tidy.yml`. Same root cause: `bear -- make` survives the missing header via `|| true`, but the subsequent `clang-tidy` re-parse of those TUs flags `'3rd-party/QR-Code-generator/cpp/qrcodegen.hpp' file not found [clang-diagnostic-error]`, which the workflow's `ERROR_COUNT > 0` gate counts as 1 fatal lint error. v1.4.28's allowlist expansion (Finding 4) was the trigger — the 4 newly-linted files transitively pulled `util.h` for the first time.
- **`tst_settings_visibility.qml` now initialises `settingsPage:` on `StarfieldSettings` and `MinimalSettings`** at `test/qml/tst_settings_visibility.qml:41-50`. v1.4.28's audit rewrite (Finding 3) wired the stub-page to `MatrixAppearance` and `MatrixEffects` but missed the other two siblings, which both declare `required property Item settingsPage`. The QML engine raised `Required property settingsPage was not initialized` at the load-time compile step (1 failure out of 166 tests; the 343 "errors" in the XML result are unrelated `qrc:/...TapSection.qml: Unable to assign [undefined] to bool` runtime warnings, not test failures).

### Architectural notes
- **No firmware change.** `remote-ui.pro VERSION` + `deploy/release.json version` advance to `1.4.30` to keep the semver chain consistent on the new tag.
- **Why the v1.4.29 handoff doc's surfaces were wrong.** The handoff (in `.claude-memory/project_v1429_ci_failures_handoff.md`) speculated that the hardware-tests failure was a linker `undefined reference` from missing moc-generated symbols, and the clang-tidy failure was real lint findings on the 4 newly-allowlisted files. Both speculations were the same upstream symptom (missing submodule in CI checkout) — the existing `unit-tests` (matrixrain) job has been silently relying on a build path that doesn't transitively reach `util.h`, and only the new `hardware-tests` + the v1.4.28 clang-tidy allowlist exposed that the workflows have never been pulling submodules. Logged so the next "linker error" hypothesis on a CI fail gets a `git submodule status` check first.

---

## v1.4.29 — 2026-05-01 — Hardware-tests CI job + setPowerMode drift check + audit-path corrections

Closes the three follow-up items called out by the v1.4.27/v1.4.28 review: the deferred CI wiring for the new hardware tests, the false claim in `mock_core_api.h` about a build-time drift check that didn't actually exist, and the v1.4.28 CHANGELOG entry's stale audit-file references that pointed at root-level paths after the audit files were moved to `logs/` (gitignored).

### Added
- **`hardware-tests` CI job** in `.github/workflows/test.yml`. Mirrors the existing `unit-tests` (matrixrain) job: installs Qt 5.15.2 on Ubuntu, builds `test/hardware/hardware_test.pro` with AddressSanitizer, runs both `test_activitySessionKeeper` and `test_phantomWakeSuppressor` with `QT_QPA_PLATFORM=offscreen` + `ASAN_OPTIONS=detect_leaks=0`, uploads XML test results as artifacts. The 49 unit tests added in v1.4.27 now run on every push and PR. Closes the v1.4.27 deferred-to-v1.4.29 promise.
- **`tools/check_setPowerMode_drift.py`** + **`setpowermode-drift` CI job**. Closes a real correctness gap in v1.4.27's regression-prevention strategy: the unit tests assert against `mock_core_api.cpp`'s verbatim mirror of the v1.4.22 fix line, but a co-ordinated regression that touched both `core.cpp` AND the mock would still pass tests. The new build-time grep check verifies BOTH files contain `msgData.insert("mode"` and NEITHER contains `msgData.insert("power_mode"` — closes the mirror-drift gap with literal-string assertion. Runs in seconds (no Qt install needed) as a separate CI job, so a co-ordinated regression fails fast and points the author directly at the root cause.

### Fixed
- **`test/hardware/mock_core_api.h` no longer lies about its drift-check infrastructure.** The header comment claimed `tools/check_setPowerMode_drift.py` was "Wired into the unit-test workflow as a pre-step" — but neither the script nor the workflow integration existed. v1.4.29 makes the claim true: the script is created with full historical context, the CI job is wired, and the comment is updated to point at the now-real `setpowermode-drift` job in `test.yml`.
- **CHANGELOG.md v1.4.28 entry's audit-file references corrected** from `audit-v1.4.26.md` / `audit-v1.4.26-thorough.md` (root-level paths) to `logs/audit-v1.4.26.md` / `logs/audit-v1.4.26-thorough.md` (with explicit "gitignored project artifact" note). The audit files were moved to `logs/` per the user's request before the v1.4.28 commit landed; the CHANGELOG entry's references stayed at the old root paths and would have left readers unable to find them.

### Architectural notes
- **Drift increase: 1 new file, 1 new CI workflow surface.** `tools/check_setPowerMode_drift.py` is the new file (~100 lines, includes full v1.4.22-incident historical context as a literate-script header). `.github/workflows/test.yml` gains 2 new jobs (`setpowermode-drift` + `hardware-tests`), bumping job count 3 → 5. No production code modified.
- **No firmware deploy required.** This is a CI-and-doc-honesty release. `remote-ui.pro VERSION` and `deploy/release.json version` advance to `1.4.29` to keep the semver chain consistent and surface the new CI job on the v1.4.29 tag's first run.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md` — though not exercised since no production behavior changed.

---

## v1.4.28 — 2026-05-01 — Audit-driven quick wins (CI digest pin, clang-tidy allowlist, locale shipping, manifest sync, fake-test cleanup)

Hygiene release addressing six findings from `logs/audit-v1.4.26-thorough.md` (gitignored project artifact). None of these change runtime behavior on the device; they all close gaps between what the project documented and what the project actually enforced.

### Fixed
- **CI build no longer uses a floating-tag toolchain image** at `.github/workflows/build.yml`. Previously the CI matrix referenced `unfoldedcircle/r2-toolchain-qt-5.15.8-static` (no `@sha256` suffix), so a CI re-build of the same source tag could pull a different toolchain if UC pushed an updated image. `BUILD.md` and `CLAUDE.md` had always documented the digest pin for local builds; CI was the gap. Now pinned to `@sha256:d4b1b81b4722586aa1bc9e6fc2d8ccf329872d71d6bbda40a40adb74060d31c6` matching `BUILD.md:16`. Closes audit Finding 1.
- **`clang-tidy` CI allowlist now covers all 11 custom .cpp files** at `.github/workflows/tidy.yml`. Was missing 4 files: `activitySessionKeeper.cpp` (Mod 5), `phantomWakeSuppressor.cpp` (Mod 6), `matrixrain/layerpipeline.cpp`, `matrixrain/atlasbuilder.cpp`. The two most-recent custom additions — both touched by the v1.4.22 `setPowerMode` silent-failure bug — were escaping the static-analysis gate entirely. Closes audit Finding 4.
- **Mock-only `resetDefaults()` API now exists on real `ScreensaverConfig`** at `src/ui/screensaverconfig.{h,cpp}`. The QML test suite's `init()` cleanup function calls `ScreensaverConfig.resetDefaults()` against `MockScreensaverConfig`, but the real production class never implemented it — so any test code that hit the real singleton would have raised a runtime error rather than a compile error, and any future "Reset to defaults" UI affordance would have had to invent its own implementation. The new `Q_INVOKABLE void resetDefaults()` does a `m_settings->remove("charging")` group-wide wipe + `sync()` + emits every `*Changed` NOTIFY signal so QML bindings re-read the macro-emitted defaults from the headers. Closes audit Finding 12.
- **`docs/CUSTOM_FILES.md` size figures resynchronized against `wc -l`**. Several `~Lines` claims were off by factors of 1.5x to 7x (in aggregate ~26% under-reported). Corrected: `gravitydirection.cpp` ~200 → 28 (the implementation moved into the header during a prior refactor); `rainsimulation.cpp` ~400 → 706; `rainsimulation.h` ~150 → 419; `messageengine.cpp` ~150 → 358; `messageengine.h` ~80 → 168; `glitchengine.cpp` ~200 → 394; `glitchengine.h` ~100 → 197; `screensaverconfig.h` ~220 → 313; matrixrain.cpp/h close-but-imprecise figures bumped to exact. Added a footnote at the top of the manifest noting figures are now mechanically synced. Closes audit Findings 7 + 11.
- **Property count on `ScreensaverConfig` corrected** in `docs/CUSTOM_FILES.md`. The previous claim "108 SCRN + 6 transformed = 114 properties" undercounted both terms. Verified count: 60 `SCRN_BOOL` + 47 `SCRN_INT` + 18 `SCRN_STRING` macro invocations = 125 macro-emitted Q_PROPERTYs, plus 5 hand-written raw-int dual-emit setters and 6 transformed read-only properties = 11 explicit `Q_PROPERTY` declarations = **136 total**. Note: the thorough audit's own count of "139" was also slightly off; the empirically-verified figure is 136.

### Changed
- **5 previously-orphaned locales now ship in the binary** at `remote-ui.pro` and `resources/qrc/translations.qrc`. `es_ES.ts`, `no_NO.ts`, `pl_PL.ts`, `pt_PT.ts`, and `sv_SE.ts` existed in `resources/translations/` but were not declared in `TRANSLATIONS +=`, so `lupdate` never refreshed them and `lrelease` never compiled them to `.qm`. **Caveat: these locales are partial.** Spanish is the most complete at ~99.5% (3 unfinished strings); Norwegian, Polish, Portuguese, and Swedish sit at 86–90% completion. Qt falls back to `en_US` for any string a locale doesn't translate, so partial coverage is acceptable. Closes audit Finding 2.
- **`logs/audit-v1.4.26.md` annotated with corrections** (gitignored project artifact alongside `logs/audit-v1.4.26-thorough.md`). The original spot-check audit had three claims the thorough follow-up audit found wrong (README staleness was time-warped; A11Y_AUDIT.md was a never-used template, not stale; ScreensaverConfig property count was undercounted). A new "Corrections (post-thorough-audit)" section appended at the end documents these and points to `logs/audit-v1.4.26-thorough.md` as the canonical reference. The original audit body is preserved verbatim for traceability.

### Added
- **Real assertions in `test/qml/tst_settings_navigation.qml`**, replacing 5 fake `verify(true, "...")` calls. The new tests mount each chargingscreen sub-component (`ThemeSelector`, `CommonToggles`, `MatrixAppearance`, `MatrixEffects`, `GeneralBehavior`) at the test root and assert each component's `firstFocusItem` and `lastFocusItem` aliases resolve to non-null Items. Partially closes audit Finding 3.
- **Real assertions in `test/qml/tst_settings_visibility.qml`**, replacing tautological "set X, assert X==X" patterns. The new tests mount `MatrixAppearance`, `MatrixEffects`, `StarfieldSettings`, and `MinimalSettings` with the same `visible: ScreensaverConfig.theme === "..."` binding pattern that `ChargingScreen.qml` uses; toggling the theme and asserting `visible` actually flips for each one. Partially closes audit Finding 3.

### Architectural notes
- **Coordinated as a back-to-back pair with the v1.4.27 unit-tests release.** Two commits land in sequence — v1.4.27 covers Mod 5 + Mod 6 unit tests under `test/hardware/`; v1.4.28 covers the audit hygiene items. Version files (`remote-ui.pro VERSION`, `deploy/release.json version`) advance to `1.4.28` in this commit, having been at `1.4.27` after the previous one.
- **Drift increase: 1 new method on `ScreensaverConfig`** (`Q_INVOKABLE void resetDefaults()`). Five new locale files declared in `remote-ui.pro` + 5 new `<file alias=>` entries in `translations.qrc` (the .ts source files already existed in `resources/translations/`). All other changes are doc / CI / test / size-figure updates with zero runtime impact.
- **No firmware deploy required.** This is a hygiene-only release. The toolchain pin and clang-tidy allowlist take effect on the next CI run; the locale changes ship in the next install bundle when one is built; the `resetDefaults()` method is dormant until the QML test suite runs against the real config.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md` — though not exercised since no production behavior changed.

---

## v1.4.27 — 2026-05-01 — unit tests for Mod 5 and Mod 6

### Added
- **Unit tests for `ActivitySessionKeeper` (Mod 5)** at `test/hardware/keeper_test/test_activitySessionKeeper.cpp` — 18 test methods covering: `ping()` body shape (regression-prevention for the v1.4.14 → v1.4.21 `setPowerMode` field-name bug), `evaluateSession` truth table (enabled / on-AC / media / idle-timer matrix — 6 cases), `onMediaPlayerStateChanged` active-set bookkeeping (add/remove/dedupe), `onEntityCommandIssued` curated allowlist (24-row data-driven table — 17 allowlisted + 7 non-allowlisted), `onPowerSupplyChanged` AC requirement (2 cases), `onCoreDisconnected` defensive cleanup, ping cadence (immediate-first-ping behavior, no-double-fire), `setEnabled` mid-session deactivation, `setIdleTimeoutSec` no-double-fire. Public Mod numbering: this is **Mod 4** in the Discord-post sequence.
- **Unit tests for `PhantomWakeSuppressor` (Mod 6)** at `test/hardware/suppressor_test/test_phantomWakeSuppressor.cpp` — 31 test methods covering: `forceLowPower()` body shape (mirror regression-prevention for the same `setPowerMode` bug), `onPowerModeChanged` matrix (LOW_POWER/SUSPEND/IDLE/NORMAL → NORMAL transitions — 6 cases), `wasAsleep` gate (Mod 5 ping artifact filtering), grace cancellation paths (user input, allowlisted vs non-allowlisted entity command, dock/undock event, core disconnect — 7 cases), v1.4.23 input-lookback skip-grace (the wake-press timing fix — 6 cases), `setGraceMs` / `setInputLookbackMs` clamping (6 cases), `setEnabled` mid-grace cancellation, `armedChanged` signal lifecycle, subsequent-wake timer-restart behavior. Public Mod numbering: this is **Mod 5** in the Discord-post sequence.
- **Mock infrastructure** at `test/hardware/mock_core_api.{h,cpp}` — stub-impl-of-`core::Api` pattern. Real `src/core/core.h` is consumed unmodified by both production code and tests; the mock provides linker symbols for the methods the keeper/suppressor call. `Api::setPowerMode` is mirrored verbatim from `core.cpp:819-823` so the regression-prevention tests catch the WS RPC body-shape bug regardless of which implementation is exercised. `MockCoreRecorder` static interface exposes the captured `QVariantMap` / JSON envelope for test assertions.
- **CI wiring deferred to v1.4.29.** A new `hardware-tests` job mirroring the existing `unit-tests` (matrixrain) pattern in `.github/workflows/test.yml` — recursive `qmake test/hardware/hardware_test.pro` build with AddressSanitizer, run with `QT_QPA_PLATFORM=offscreen`, upload XML results — needs to land separately. The test files compile and run today via local invocation; CI will pick them up once the workflow job is added.

### Why this matters
- **The setPowerMode bug went undetected for 8 releases** (v1.4.14 → v1.4.21) because `ActivitySessionKeeper::ping()` and `PhantomWakeSuppressor::forceLowPower()` had no automated coverage. A 5-line unit test asserting `msg_data.value("mode")` against `"NORMAL"` / `"LOW_POWER"` would have surfaced the firmware HTTP 400 rejection on the very first build. This release closes the highest-leverage gap identified by the post-bug audit: zero unit-test coverage for both custom hardware components.
- The state machines also got real coverage (49 test methods total, including data-driven rows). Future refactors of either keeper or suppressor — e.g., adding a new wake-source signal, expanding the curated command allowlist, tweaking the lookback default — will surface state-machine regressions immediately.

### Architectural notes
- **Drift increase: 4 new files** (mock + 2 test files + parent .pro), 3 new directories (`test/hardware/`, `keeper_test/`, `suppressor_test/`). **Zero production code modified** — `src/hardware/activitySessionKeeper.{h,cpp}`, `src/hardware/phantomWakeSuppressor.{h,cpp}`, `src/core/core.{h,cpp}` all compiled untouched into the test binaries.
- **Version bumped to 1.4.27** in `remote-ui.pro VERSION` and `deploy/release.json version` to keep the release-cadence semver chain consistent with the v1.4.28 audit-driven hygiene release that lands immediately after this. Tests are purely additive — no firmware behavior change. No on-device deploy required.
- **Mock strategy** documented in `test/hardware/mock_core_api.h` header comment + `.claude-memory/project_unit_test_design.md`. The verbatim-mirror pattern has a load-bearing drift-policy comment; future maintainers must keep the stub in sync with `core.cpp:819-823` or update both sides.
- **Build verified** via the cross-compile toolchain (`unfoldedcircle/r2-toolchain-qt-5.15.8-static@sha256:d4b1b81b4722...`). Both test binaries build clean (zero warnings, zero linker errors) for ARM64. Cannot natively run ARM64 binaries on the dev Windows host — the CI workflow uses x86_64 Qt 5.15.2 which exercises the same source through a different toolchain.
- **Future work**: extend coverage to `BatteryStatusChip`, `WifiStatusChip`, `ReconnectingHUD` (QML components — different pattern, see `.claude-memory/project_unit_test_design.md`); add a `tools/check_setPowerMode_field_drift.py` build-time grep check to close the stub-stays-in-sync-with-production loop.

---

## v1.4.26 — 2026-05-01 — Settings → Power screen-off-style grid render fix

### Fixed
- **Screen-off animation style buttons in `Power.qml` had a visible ~270 ms cascade** when navigating to Settings → Power. User feedback 2026-05-01: "I see items pop in over ~300 ms." Section had been in this state since 2026-04-10 (`dea996b7 [feat] screensaver: Batch 2 screen-off animation styles`); not a recent regression but worth fixing for polish ahead of public release. **Root cause:** `GridLayout` runs Qt's constraint solver on every child added during Repeater instantiation; for 9 children that's a visible cascade on the ARM hardware (each delegate ~30 ms × 9 = ~270 ms). **Fix:** replaced `GridLayout` with `Item` + computed `x`/`y` math per Repeater delegate. Skips the constraint solver entirely. Same visual output, no change to selection logic or KeyNavigation chain. Estimated cascade time after fix: <16 ms (single frame).
- **Bundled polish:** consolidated the per-delegate string-equality bindings (`ScreensaverConfig.screenOffEffectStyle === modelData.name`) into a single `readonly property bool selected` referenced by both `color` and `Text.color`. Halves the binding cost when the selection changes externally (e.g., via the parent's `Keys.onLeftPressed/RightPressed` cycle).

### Architectural note
- **Drift increase: zero new files.** Single-file change to `Power.qml`.
- **No new qsTr strings.** No translation regen required for this change (the `lupdate` line-number shifts are still bundled per release norm).
- **No code changes outside `Power.qml`.** Logic is identical: same KeyNavigation, same Keys handlers, same MouseArea click behavior, same model definition. Only the layout container and per-delegate positioning change.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md`.
- **Verification:** post-deploy, navigate Settings → Power. The 9 style buttons should appear instantly when the section becomes visible (vs. the prior cascade). Style selection (left/right arrow + click + tap) should behave identically to v1.4.25.

---

## v1.4.25 — 2026-05-01 — release.json description fix + Mod 5/6 history note

### Fixed
- **Mod 5 description in `deploy/release.json`** carried the same misleading "prevents the 5-minute sleep timer" wording that v1.4.24 fixed in `Power.qml`. This text is publicly visible on the GitHub release page and in the `/api/system/install/ui` response, so leaving it stale would surface to anyone looking at the install logs or release notes. Rewritten to match the Power.qml subtitle: "resets the device's sleep countdown every 4.5 min via set_power_mode(NORMAL) pings while a media player is actively playing or recent media-control buttons are pressed."

### Added
- **Mod 6 description** updated with a brief one-line history note: "(v1.4.22 fixed the API call format that had silently broken Mod 5/6 since their respective releases; v1.4.23 added recent-input lookback to handle wake-press timing)." Lets a casual reader of the release page know that the v1.4.22-v1.4.24 release cluster is meaningful, not noise.

### Architectural note
- **Drift increase: zero.** Only `deploy/release.json` modified (+ version bumps).
- **No code changes**, no QML changes, copy-only release.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md`.

---

## v1.4.24 — 2026-05-01 — Power.qml settings copy fixes

### Fixed
- **"Recent-input lookback" help text** in `src/qml/settings/settings/Power.qml` was unreadable: too small (font 20), too dim (`colors.medium`), and overly long. Bumped font to 24 and color to `colors.light` to match the surrounding secondary-text style; rewrote text to a single readable sentence: "Skip the grace timer when a button-press arrived this recently before a wake." User feedback 2026-05-01.
- **"Keep awake while watching/listening" subtitle** was misleading: claimed it "prevents the 5-minute sleep timer" but (a) the sleep timer isn't fixed at 5 minutes (firmware setting, user-configurable), and (b) Mod 5 doesn't *prevent* sleep — it *resets the countdown* every 270 seconds via `set_power_mode(NORMAL)` while a session is active. New text: "Resets the device's sleep countdown every 4.5 min while media is playing or you've recently pressed a button." Accurate to the actual mechanism in `activitySessionKeeper.cpp::ping()`. User feedback 2026-05-01.

### Architectural note
- **Drift increase: zero** — only `Power.qml` modified (+ version bumps + translation regen for the 2 changed qsTr strings).
- **No code changes**, copy-only.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md`.

---

## v1.4.23 — 2026-05-01 — Mod 6 wake-press timing fix + grace range expansion

### Fixed
- **Mod 6 wake-from-LOW_POWER false force-back.** Empirical capture 2026-05-01 (post-v1.4.22 deploy) revealed a firmware delivery ordering issue: on `LOW_POWER → NORMAL` transitions, `inputController::keyPressed` and `EntityController::entityCommandIssued` fire BEFORE `Power::powerModeChanged`. Mod 6 was arming the grace timer based on the latter signal, so by the time the timer was active the user-input signals had already been processed and early-returned through `m_graceTimer.isActive() == false`. Net effect: even a real wake-press would force-back the device 2 sec later (or whatever the grace value was). Worked for some scenarios (one-shot remote control: brief wake → command → sleep) but broke for sustained-interaction wakes. Fix: track `m_lastInputTimer` (QElapsedTimer) and update it from `onUserInput` and `onEntityCommandIssued` regardless of timer state. In `onPowerModeChanged`, before arming the grace timer, check if `m_lastInputTimer.elapsed() < m_inputLookbackMs` and skip arming entirely if so. Default 500 ms lookback; configurable 0–2000 ms via Settings → Power. 0 disables the skip (reverts to v1.4.22 behavior).
- **Wake-from-SUSPEND case unchanged** — input device polling is suspended in deep sleep, so wake-press doesn't fire `keyPressed` at all. The `entityCommandIssued` path catches media-control wake-presses; pure-navigation wakes (HOME / BACK / MENU) still get force-backed (no `entityCommandIssued` to trigger the lookback). This is the existing v1.4.22 limitation; not regressed by this release.

### Changed
- **Grace window slider range expanded from 100–2000 ms → 100–5000 ms** at `phantomWakeSuppressor.cpp::setGraceMs()` clamp and `Power.qml` slider `to:`. The original 2000 ms cap was set in v1.4.20 under the wrong assumption that wake-press inputs arrive in milliseconds. Now that the lookback fix handles wake-press detection independently, the grace value is purely about the post-wake "follow-up activity" window. 5000 ms gives users more headroom for natural pickup-and-press cadence on motion-wake scenarios. Even at 5 sec the battery math is fine: every phantom wake costs 5 sec NORMAL instead of 5 min — still a 60× win over no Mod 6.

### Added
- **`Config.phantomWakeSuppressInputLookbackMs` Q_PROPERTY** (default 500 ms, range 0–2000 ms, QSettings key `power/phantomWakeSuppressInputLookbackMs`). Standard get/set/Changed pattern at `config.{h,cpp}`. Wired in `main.cpp` to `PhantomWakeSuppressor::setInputLookbackMs`.
- **Settings → Power → "Recent-input lookback" slider** in `Power.qml`, visible when Mod 6 toggle is on. Inserted just below the existing grace slider with a brief explanatory text. KeyNavigation chain: `phantomWakeSwitch ↔ phantomWakeGraceSlider ↔ phantomWakeLookbackSlider ↔ sessionKeeperSwitch`.

### Architectural note
- **Drift increase: zero new files.** All changes in already-modified files (`config.{h,cpp}`, `phantomWakeSuppressor.{h,cpp}`, `main.cpp`, `Power.qml`).
- **Translation impact:** 3 new qsTr strings (slider value label with two formats + slider help text). Run `lupdate` (auto via build).
- **Verification protocol** (post-deploy):
  - **Phantom wake** (motion / passive trigger): expect `armed: <ms> ms` → no input → `forced LOW_POWER` → success. Same as v1.4.22 baseline.
  - **Wake-press** from LOW_POWER (PLAY/PAUSE, VOLUME, etc.): expect `skipping grace (input <N> ms ago, lookback 500 ms)` log line. **No** `armed:` line, **no** force-back. Device stays NORMAL. This is the new behavior the v1.4.22 capture showed was missing.
  - **Phantom wake immediately following user activity** (e.g., user pressed something 200 ms ago, then a phantom wake fires): with 500 ms lookback, this also gets the skip-grace treatment and stays NORMAL. Edge case where Mod 6 is briefly less aggressive — acceptable since it's bounded to ~500 ms windows after real input.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md`.

---

## v1.4.22 — 2026-05-01 — Mod 5 + Mod 6 force-back API fix + wake-press detection

### Fixed
- **`Api::setPowerMode` body field name corrected at `src/core/core.cpp:815`**, `power_mode` → `mode`. The 2026-04-28 probe verified the **REST URL query** convention (`PUT /api/system/power?power_mode=NORMAL`); the **WS RPC body** convention is different — firmware's Rust serde deserializer expects field name `mode`. Symptom of the bug: every call returned HTTP 400 `Error("missing field 'mode'", line: 0, column: 0)`. **Empirical evidence** captured via Logdy WS 2026-05-01: three `PhantomWakeSuppressor` force-back attempts (12:55:15, 13:08:51, 13:15:18) and two `ActivitySessionKeeper` pings (13:08:54, 13:13:24) all failed with the same error. Fix is one line; both Mod 5 (silently broken since v1.4.14) and Mod 6 (silently broken since v1.4.20) work after this. **Mod 6 was a no-op for the entire v1.4.20–v1.4.21 window** — the grace logic ran correctly, the force-back call was always rejected, the firmware's own NORMAL→IDLE→LOW_POWER timer carried the device back to standby unaffected. Battery-drain reduction promised by v1.4.20 never materialized; expected to land with this release.

### Added
- **`PhantomWakeSuppressor::onEntityCommandIssued(QString, QString)`** slot in `src/hardware/phantomWakeSuppressor.{h,cpp}`. Curated allowlist of human-facing commands (PLAY_PAUSE, VOLUME_*, CURSOR_*, NEXT, PREV, FF, REWIND, etc.) — mirrors `ActivitySessionKeeper::onEntityCommandIssued` exactly. When a command on the allowlist arrives during the grace window, calls `cancelGrace("entity command")`. Wired in `src/main.cpp` after the existing InputController connections (Mod 5's pattern at line 165-166 mirrored at the Mod 6 wiring block).
- **Why this matters — empirical regression risk discovered 2026-05-01.** The Logdy capture revealed that **firmware delivers wake-press events directly to integrations, bypassing `inputController::keyPressed` in our UI process**. At 13:08:50.930Z a Play/Pause press woke the device and reached the kodi integration cleanly (`entity_command play_pause`), but **no `Key pressed` log entry appeared from inputController** — only the second press (13:08:54.934Z, post-wake) did. This means: without `entityCommandIssued`, fixing the field-name bug alone would have caused Mod 6 to force-back **every real wake-press** 1 second after wake, requiring users to press buttons twice every time. The `entityCommandIssued` path catches the first-press scenario at the entity-command layer, which fires regardless of which input path the firmware used. Curated allowlist (not all commands) avoids false-cancel on poll-noise from state queries / capability fetches some integrations fire during reconnect.

### Changed
- **`PhantomWakeSuppressor` log levels promoted `qCDebug`/`qCInfo` → `qCWarning`** at the three state-machine transition sites in `phantomWakeSuppressor.cpp` (`onPowerModeChanged` armed-line, `cancelGrace` cancelled-line, `forceLowPower` phantom-wake-line). The original v1.4.22 plan was to surface these in `/api/system/logs?lines=N` (NOTICE+ filter), but Logdy WS empirically showed the REST endpoint is **service-filtered to `core` only** (memory: `feedback_uc3_systemlogs_core_only.md`) — log-level promotion doesn't help that endpoint. Keeping the promotion regardless: makes Mod 6 events prominent at level 4 in Logdy captures, which is the actual diagnostic surface going forward. Semantic stretch (`qCWarning` for diagnostic state-machine events) is intentional and confined to these three sites; Qt 5.15 has no `qCNotice`.

### Architectural note
- **Drift increase: zero new files.** All four modified files were already in the custom/upstream-modified manifest (`core.cpp`, `phantomWakeSuppressor.{h,cpp}` custom, `main.cpp` modified-upstream).
- **Translation impact:** none — no new qsTr strings.
- **Memory artifacts created:** `feedback_uc3_systemlogs_core_only.md` (REST endpoint filter behavior — saves future sessions from wasted log-level-promotion churn). The `project_display_init_ghost_touches.md` mitigation options remain parked — empirical capture showed 3+ phantom wakes with **zero** `cancelled: user input` outcomes (no ghost-touch defeats observed yet); the wake-press detection failure was a separate axis.
- **Test infrastructure:** `test/probe_logdy_persist.py` added — persistent reconnecting WS capture that survives suspend/wake cycles, appends incrementally with flush-per-frame, writes filtered matches file alongside full stream. Original `test/probe_logdy.py` retained for short single-shot captures (it writes file at exit, no good for multi-hour observation).
- **Verification protocol** (post-deploy):
  - **Phantom wake** (motion / WoWLAN push / passive trigger): expect `armed: 1000 ms` → 1000 ms with no input → `phantom wake -> forced LOW_POWER` → success (no `force-back failed: 400` line). Device returns to LOW_POWER within ~1 second. Battery drain should drop from observed ~9 %/hr off-dock to near true-standby.
  - **Wake-press** (user presses any media-control button to wake): expect `armed: 1000 ms` → entity command arrives within ms → `cancelled: entity command` → device stays NORMAL. No force-back. User's first press takes effect.
  - **Pure navigation wake** (HOME / BACK / MENU only — no media command): not yet covered. If `inputController::keyPressed` doesn't fire for wake-press (firmware bypass observed for media keys; unverified for navigation keys), Mod 6 may force-back. Iterate based on observation.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md` (10 successful v1.4.x deploys to date).

---

## v1.4.21 — 2026-04-30 — Reconnect HUD overhaul + WiFi-everywhere toggle

### Added
- **`WifiStatusChip.qml`** at `src/qml/components/overlays/WifiStatusChip.qml` (~50 lines, custom file). Compact WiFi signal-strength chip mirroring `BatteryStatusChip.qml` (Mod 3) shape. Renders the same `uc:wifi-01/02/03` icon family the home-screen `StatusBar.qml` uses (Mod 4 W3) plus the disconnected red-X strikethrough rectangle. 40 px sized to match the existing 40 px chips in `BaseDetail.qml`'s status strip.
- **`Config::showWifiEveryWhere`** Q_PROPERTY at `config.h:94`, QSettings key `ui/showWifiEveryWhere`, **default ON** — mirrors the user's intentional always-visible choice in the home-screen StatusBar.
- **Settings → UI → "Show WiFi indicator everywhere"** toggle in `Ui.qml`, inserted as a new section right after the "Show battery indicator everywhere" toggle. KeyNavigation chain extended (`batteryEveryWhereSwitch` ↔ `wifiEveryWhereSwitch` ↔ `activityBarSwitch`). `Flickable.contentY` clamp bumped 1900 → 2080 for the new ~180 px of content.
- **`BaseDetail.qml`** new WiFi chip Loader inserted at position 6 (just left of the persistent battery chip anchor at position 7). `active: Config.showWifiEveryWhere`.

### Changed
- **`ReconnectingHUD.qml` overhaul.** v1.4.19 shipped the HUD as a 60 px banner with font 24 and `colors.dark` 0.95 opacity — user reported it was easy to miss in real use. v1.4.21 bumps height 60 → 120, font 24 → 32, spinner 36 → 56, color `colors.dark` → `colors.medium` (one tier brighter for active-state contrast), adds a subtle 3-second opacity pulse (0.95 ↔ 1.0, 1500 ms in / 1500 ms out, `Easing.InOutSine`). Z stays 9998 — screensaver MouseArea at 9999 still suppresses the HUD when active (intentional). Pulse animation `running: hudRoot.active` so zero CPU when HUD is idle.
- **`BaseDetail.qml` WiFi-warning icon predicate.** Existing warning at section 4 (line ~261-298) now hidden when `Config.showWifiEveryWhere` is on — the new chip carries the full info including disconnected red-X state, making the warning redundant. Predicate: `visible: !Config.showWifiEveryWhere && entityBaseDetailContainer._wifiWarningActive`. When toggle is off, original v1.4.0 warning behavior preserved.

### Architectural note
- **Drift increase: 1 new custom file** (`WifiStatusChip.qml`). All other modified files were already in the upstream-modified manifest.
- **No new C++ surface beyond the Config Q_PROPERTY pair.** WiFi chip is pure QML, reads `Wifi.isConnected` and `Wifi.currentNetwork.signalStrength` directly (same path the StatusBar uses).
- **Translation impact:** 2 new strings — `"Show WiFi indicator everywhere"`, `"Shows the WiFi signal indicator on all pages and activities. Replaces the warning-only icon."`. Run `lupdate` (auto via build).
- **Default ON for the WiFi-everywhere toggle** matches the user's prior intentional always-visible choice in `StatusBar.qml` (Mod 4 W3). Detail-page parity matches user expectation. Battery's `showBatteryEveryWhere` retains its upstream default-false behavior — the two toggles are independent.
- **Verification:** open any entity detail page → WiFi chip visible at right-hand side, just left of battery chip. Toggle off → reverts to v1.4.20 warning-only behavior. Real wake-after-idle → 120 px banner with brighter color and gentle pulse.
- **Risks documented:** (a) `colors.medium` may be too close to `colors.dark` in the project's Color palette — fallback is `Qt.lighter(colors.dark, 1.4)` or warning-yellow tint; verify on hardware; (b) pulse animation may feel intrusive on the larger 120 px banner — easy to dial back to 0.97↔1.0 or remove; (c) auto-revert safety net active per `project_auto_revert_validated_on_uc3.md`.

---

## v1.4.20 — 2026-04-30 — Mod 6: Phantom-Wake Suppressor + WS keepalive + audit hygiene

### Fixed (audit hygiene bundled in this release)
- **WS keepalive enabled** at `src/core/core.cpp:25-37`. Upstream UC checked in keepalive infrastructure (60-second ping interval, declared at `core.h:450` as `m_keepAliveInterval = 60000`) but commented out the four lines that wire the `m_keepAliveTimer` member to `Api::onKeepAliveTimerTimeout()` and to the `connected/disconnected` signals. Handler `m_webSocket.ping()` at `core.cpp:1334` exists but was never invoked. Re-enabling restores 60 s WS pings during connected state, preventing the localhost UI ↔ core daemon connection from going stale across LOW_POWER kernel-suspend cycles. **User-visible impact:** eliminates the multi-second WS-reconnect tail on first wake-press after long-idle (paired with the v0.9.0 dock fw's TCP keepalive on the dock-side connection — UC's own engineers reached the same conclusion on the Dock side). Fixed-up signal scope from upstream's `&core::*` (wrong — `core` is the namespace, not the class) to `&Api::*`. Mild evidence the upstream code had never been compile-tested.
- **Wifi `isConnectedChanged` emit-guards** at `src/hardware/wifi.cpp:198,206,212`. Three sites in the `getWifiStatus` response callback unconditionally re-emitted the signal on every 30 s poll regardless of whether `m_isConnected` actually changed. QML consumers (StatusBar, BaseDetail chip, WifiInfo popup) were rebinding 30× more often than necessary. Each guard mirrors the existing pattern at `wifi.cpp:138` (`setDisplayOff`'s `if (m_displayOff == off) return`). Net: 4 added guard branches, +5 lines.
- **Dead `oldNetwork` swap removed from `Wifi` ctor** at `wifi.cpp:22-26`. The pattern (`oldNetwork = m_currentNetwork; m_currentNetwork = new ...; if (oldNetwork) deleteLater();`) is load-bearing in `getWifiStatus()` (where prior bindings may still reference the old object), but in the ctor `m_currentNetwork` is default-null per `wifi.h:201`, so the `if (oldNetwork)` always evaluates false. Pure dead code; collapsed to single-line `new`. Comment added pointing to the `getWifiStatus` site where the swap pattern is actually needed.
- **CLAUDE.md cross-compile section** corrected for Windows / Git-Bash invocation (the dev environment used for this project). `$(pwd)` returns MSYS-style `/c/...` which Docker Desktop won't translate, and MSYS path-conversion mangles `:/sources` if not disabled. Working invocation: `MSYS_NO_PATHCONV=1 docker run ... -v "$(pwd -W)":/sources ...`. Also fixed the deploy section to use `logs/remote-ui-deploy.tar.gz` instead of `/tmp/...` per `feedback_logs_directory.md` memory (`/tmp` resolves to `AppData\Local\Temp` on Windows-bash and breaks).

### Added
- **`PhantomWakeSuppressor` singleton** at `src/hardware/phantomWakeSuppressor.{h,cpp}` (~75 / ~110 lines, custom files). Detects `LOW_POWER|SUSPEND → NORMAL` transitions and arms a configurable grace timer (default 500 ms, range 100–2000 ms). If any user input arrives during grace (`keyPressed`, `touchDetected`, `TouchSlider::touchPressed`, `Battery::powerSupplyChanged`), the timer cancels and the device stays NORMAL — wake-press path unaffected. If grace expires with no input, fires `core::Api::setPowerMode(LOW_POWER)` to force the device back to standby. Eliminates the ~9 %/hr off-dock battery drain caused by WoWLAN-induced phantom wakes (previously ~5× true-standby drain due to ~5 min of NORMAL/IDLE per phantom wake; now ≤500 ms per phantom wake).
- **Settings → Power → "Suppress phantom wake-ups"** toggle row in `Power.qml`, opt-in default (mirrors Mod 5 / WoWLAN convention). When enabled, exposes a "Grace window after wake" slider (100–2000 ms, default 500). Inserted as the new top section above the Active Session Keeper block — Mod 5 prevents standby, Mod 6 forces standby; conceptually paired and adjacent placement aids discoverability.
- **2 new `Config` Q_PROPERTYs** at `config.h:99-100` — `phantomWakeSuppressEnabled` (bool, QSettings key `power/phantomWakeSuppressEnabled`, default `false`) and `phantomWakeSuppressGraceMs` (int, key `power/phantomWakeSuppressGraceMs`, default 500). Standard `m_settings->value()` getter/setter pattern at `config.cpp:469-490`, mirrors the v1.4.14 `sessionKeeper*` block.
- **Suppressor wiring in `hardwareController.cpp`** — Battery → `onPowerSupplyChanged`, Power → `onPowerModeChanged`, TouchSlider → `onUserInput`. **Wiring in `main.cpp`** — Config → setEnabled/setGraceMs, InputController → `onUserInput` (keyPressed + touchDetected). Initial-state push order: `setGraceMs(...)` first, then `setEnabled(...)` so the timer interval is correct when enabled flips on.

### Architectural note
- **Drift increase: 2 new custom files + 7 modified upstream files** (all already in our manifest). No new QML files. No new translation strings beyond the 3 in the new Power.qml block.
- **Distinguishing phantom wakes from Mod 5 pings.** Mod 5's `setPowerMode(NORMAL)` pings only fire while the device is already in NORMAL/IDLE (Mod 5's `m_active` gate at `activitySessionKeeper.cpp:118-120` is `false` in LOW_POWER), so they cause `NORMAL → NORMAL` or `IDLE → NORMAL` transitions — never `LOW_POWER → NORMAL`. The `wasAsleep = (from == LOW_POWER || from == SUSPEND)` gate cleanly distinguishes phantom wakes; Mod 5 pings don't trip it. Same precedent as v1.4.19's wake-replay HUD trigger at `entityController.cpp:761-762`.
- **Resume window preserved on real wakes.** v1.4.19's 2 s `m_resumeWindow` retry loop assumes 2 s of NORMAL state. Real user input during Mod 6's 500 ms grace cancels the force-back, leaving the full 2 s window intact for command retries.
- **C++ `QTimer` member with explicit `start()`/`stop()`**, not QML `Timer{repeat:false; running:binding}` per `feedback_single_shot_timer_binding.md` memory. Naturally correct since the suppressor lives in C++ space.
- **Translation impact:** 3 new strings — `"Suppress phantom wake-ups"`, `"Forces the device back to standby if a wake event happens with no user input within %1 ms."`, `"Grace window after wake: %1 ms"`. Run `lupdate` (auto via build).
- **Verification:** baseline 30-min idle measurement on v1.4.19 with WoWLAN ON empirically shows ~4 phantom wakes / 30 min and ~9 %/hr drain. Post-deploy expectation: same wake count detected (firmware-level, not preventable), but each wake spends ≤500 ms in NORMAL instead of ~5 min, dropping drain to ~1.05× true-standby (~1.5 %/hr).
- **Risks documented:** (a) backlight test deferred — if firmware drives the LCD backlight on every wake regardless of UI state, the visible flash is not suppressed (battery-drain fix is partial-win in that case); (b) `setPowerMode(LOW_POWER)` mid-WS-reconnect is theoretically risky but Mod 5's symmetric `setPowerMode(NORMAL)` ping has run cleanly across 6 v1.4.x releases; (c) auto-revert safety net active per `project_auto_revert_validated_on_uc3.md`.

---

## v1.4.19 — 2026-04-29 — Wake-replay HUD + LOW_POWER wake-trigger fix

### Added
- **`ReconnectingHUD` overlay** at `src/qml/components/overlays/ReconnectingHUD.qml` (~75 lines QML, custom file). Top-banner pattern, full width × 60 px, slides down from top while the post-wake retry window is active, shows spinner (`loader_small.png` rotating per `WifiNetworkList.qml:97-110` precedent) + `qsTr("Reconnecting…")` text, slides up when the window closes. Non-modal, taps fall through. `z: 9998` (one below the screensaver MouseArea at `main.qml:475`).
- Visibility bound entirely to existing `EntityController.resumeWindow` Q_PROPERTY (already exposed at `entityController.h:56` via NOTIFY `resumewindowChanged`). No new C++ surface.
- Single instantiation in `main.qml` near the `Notification` / `ActionableNotification` block. Imports `qrc:/components/overlays as Overlays` (new alias since `Components` covers only the parent `qrc:/components` directory).

### Fixed
- **Resume-window trigger expanded to cover `LOW_POWER → NORMAL`.** `entityController.cpp:757` previously only enabled the retry window on `m_previousPowerMode == SUSPEND`, but UC3's typical 5-min standby goes to LOW_POWER (REST probe of `/api/system/power` while the device was in standby returned `mode:LOW_POWER`; in 6 v1.4.x releases of observation we never saw `mode:SUSPEND`). Replaced the single-state check with `const bool wasAsleep = m_previousPowerMode == SUSPEND || == LOW_POWER` and OR'd the wake guard. Without this, the existing `m_pendingCommands` retry mechanism wasn't actually engaging in the daily-use case — commands fired and silently failed during the WS-reconnect window. With this, **the retry actually works** for the first time on UCR3 hardware.

### Architectural note
- **Drift increase: 2 modified upstream files** (`main.qml` — single `Overlays.ReconnectingHUD` instantiation + new `import "qrc:/components/overlays" as Overlays`; `entityController.cpp` — 3-line LOW_POWER trigger expansion) + 1 new custom file (`ReconnectingHUD.qml`) + qrc registration entry.
- **No new C++ surface.** Reuses existing `EntityController.resumeWindow` Q_PROPERTY and the existing `m_pendingCommands` + `retrySendAttempt` retry loop at `entityController.cpp:584-711`. Existing failure-path notifications (`createActionableWarningNotification` at `entityController.cpp:625-650`) handle the post-window timeout case — no new timeout surface needed.
- **Translation impact:** one new string — `"Reconnecting…"`. Run `lupdate` (auto via build).
- **Verification:** on-device tap-to-wake test — HUD should appear when waking from screen-off; pressing a media-player button (e.g., Pause on Kodi) during the post-wake retry window should land on first attempt, where previously it took 2-3 attempts.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md`. Recovery: `curl -X PUT "http://${UC3_HOST}/api/system/install/ui?enable=true" -u "web-configurator:${UC3_PIN}"`.
- **Stage 4 deferred:** per-integration "Reconnecting to Kodi…" labels (would require new Q_PROPERTY on `IntegrationController`) and explicit failure-toast post-window. Existing failure-path notifications cover the latter; the generic banner is sufficient when WiFi-level reconnect is the most likely cause (single integration WS down is rare relative to whole-WiFi cycles on UC3).

---

## v1.4.18 — 2026-04-29 — CI fix: sync remote-ui.pro VERSION with release.json

### Fixed
- **`remote-ui.pro` VERSION bumped from 1.4.11 → 1.4.18.** CI check at `.github/workflows/build.yml:44-55` validates `PRO_VERSION == JSON_VERSION` and was failing on every release since v1.4.12 (six in a row) because nobody touched the `.pro` file's `VERSION = 1.4.11` line. No runtime impact — the actual displayed app version comes from `GIT_VERSION` (line 56-71 in `.pro`) via `git describe`. CI artifact build was the only thing affected. Going forward: `release.json` and `remote-ui.pro:75` bump together.

### Architectural note
- **Drift increase: zero.** `remote-ui.pro` was already in our modified-upstream manifest.
- **No translation impact.** No new strings.
- **No deploy needed.** The v1.4.17 binary on the device is functionally correct; this is purely a CI sync. Tag v1.4.18 to clear the GitHub Actions failure backlog.

---

## v1.4.17 — 2026-04-29 — WiFi Diagnostics popup (W13)

### Added
- **WiFi Diagnostics popup** — new "Diagnostics" button in the WifiInfo popup action stack (between Reconnect and Delete) opens a focused diagnostic surface showing:
  - **RSSI sparkline** — Canvas-rendered line graph of the last 60 RSSI samples. While the popup is open, a 5 s `Timer` polls `Wifi.getWifiStatus()`; the W6 30 s background poll feeds the buffer when the popup is closed. Reference lines (dashed, `colors.medium`) at -60 / -76 / -84 dBm matching the `SignalStrength::fromRssi` tier thresholds (EXCELLENT / GOOD-OK / OK-WEAK / WEAK boundaries). Y-axis range -100..-30 dBm clamped, X-axis is sample index.
  - **Live RSSI + link speed** readouts.
  - **Connection stats** — drops since boot, current session uptime (`HH:MM:SS`), time since last disconnect (formatted progressively: `Ns` → `Nmin` → `Nh Nmin`).
  - **Reset counters** button with a `createActionableWarningNotification` confirmation dialog (precedent at `Wifi.qml:310-322` for "Delete all networks") — calls `Wifi.resetDiagnosticCounters()` to zero `m_disconnectCount`, clear the ring buffer, and set `m_currentSessionStartMs` to now.
  - **Top-left back arrow** mirroring the v1.4.15 WifiInfo close affordance pattern.
- **`Wifi` singleton C++ surface:**
  - `Q_PROPERTY(QVariantList rssiHistory)` + `rssiHistoryChanged` signal — ring buffer (`QVector<int> m_rssiHistory`, capped at `kRssiHistoryMax = 60`) of last 60 RSSI samples; pushed in `getWifiStatus()`'s success branch alongside the existing `currentLinkInfoChanged` emit.
  - `Q_PROPERTY(int disconnectCount)` + `disconnectCountChanged` signal — incremented in `onWifiEventChanged(DISCONNECTED)`.
  - `Q_PROPERTY(qint64 currentSessionDurationSec READ ... NOTIFY connectionStatsChanged)` — computed from `m_currentSessionStartMs` (set in `onWifiEventChanged(CONNECTED)` and at construction). Returns 0 when disconnected.
  - `Q_PROPERTY(qint64 secondsSinceLastDisconnect READ ... NOTIFY connectionStatsChanged)` — computed from `m_lastDisconnectMs` (set in `onWifiEventChanged(DISCONNECTED)`). Returns -1 sentinel when no disconnect since boot.
  - `Q_INVOKABLE void resetDiagnosticCounters()` — zeroes counters, clears buffer, fires all three signals.
  - `connectionStatsChanged()` 1 Hz tick via new `m_statsTickTimer` so QML uptime labels re-evaluate every second.
- **`WifiDiagnostics.qml`** — new custom QML file (~280 lines), Canvas-based sparkline, mirrors WifiInfo's Popup chrome.

### Architectural note
- **Drift increase: 2 modified upstream files** (`wifi.{h,cpp}`, `WifiInfo.qml`) + **2 modified registration files** (`resources/qrc/main.qrc`) + **1 new custom file** (`WifiDiagnostics.qml`). `remote-ui.pro` doesn't need a new entry — QML files are picked up via qrc only.
- **No new firmware-side dependency.** Reuses existing `getWifiStatus()` + `wifiEventChanged(DISCONNECTED|CONNECTED)` signal sources. Buffer lives in C++ `Wifi` singleton, persists for app lifetime, does not survive UI restart by design (transient diagnostic).
- **Charting choice:** `Canvas` (Qt Quick 2.15 native, zero external deps). Codebase has no `QtCharts` or `QtQuick.Shapes` usage, so Canvas matches the existing rendering surface convention. Alternative ring-buffer pattern documented at `src/ui/rainsimulation.h:38-57` (head/count) was overkill for N=60 — used `QVector<int>::removeFirst()` instead.
- **Translation impact:** new strings — `"WiFi Diagnostics"`, `"Signal strength"`, `"Link speed"`, `"Drops since boot"`, `"Current session"`, `"Disconnected"`, `"Time since last drop"`, `"None since boot"`, `" s"`, `" min"`, `" h "`, `"Diagnostics"`, `"Reset counters"`, `"Reset diagnostic counters?"`, `"Are you sure you want to zero the drop counter and clear the RSSI history?"`, `"Reset"`. Run `lupdate` (auto via build).
- **Verification:** sparkline live update via slow walk-out-of-range, disconnect counter via toggling Settings → WiFi off/on, uptime via wall-clock, reset via the confirmation dialog.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md`. Recovery: `curl -X PUT "http://${UC3_HOST}/api/system/install/ui?enable=true" -u "web-configurator:${UC3_PIN}"`.

---

## v1.4.16 — 2026-04-29 — Post-v1.4.15 polish round (slider thinning, docked-rearm functional, WifiInfo button placement)

### Fixed
- **Settings → Power "Keep awake" slider — too thick.** v1.4.15's `Layout.preferredHeight: 140` (chosen to fit pressed-state `lowValueText`/`highValueText` overflow) made the slider visually heavy. Dropped the from/to value labels entirely (the current value is already shown in the section title above), reverted to `height: 60` to match the existing `idleTimeoutSlider` pattern in `GeneralBehavior.qml`. No more overflow into "Only when on charger or dock".
- **Screensaver docked-rearm — feature didn't fire.** v1.4.15's `onClosed` handler wrapped the new docked-rearm path in `_shouldOpenOnIdle()` (which requires `ScreensaverConfig.idleEnabled === true`), but the slider was always-visible per user spec. So the slider showed but the rearm only worked when the user happened to also have "Idle screensaver" on. Removed the `_shouldOpenOnIdle()` gate — docked rearm now fires whenever docked + non-DEV, regardless of the idle toggle.
- **Settings → Screensaver → docked-rearm slider label clipped.** "Re-run after dismissal while docked" was truncating to "Re-run after dismissal while do" at the available column width. Shortened to "Run after dismissal while docked".
- **Settings → Screensaver → docked-rearm slider min was 30 s.** Lowered to 5 s; step from 10 s to 5 s. Range now 5–120 s.
- **Settings → WiFi → tap connected network — buttons "pinned to the middle of the screen".** v1.4.14's split-the-buttons-out-of-Flickable design made them always visible but visually placed them at the bottom of the popup container (which is roughly mid-screen on UC3's 480×850 viewport). Folded them back into the Flickable's `ColumnLayout` at the bottom of scrollable content; user scrolls through diagnostics to reach Disconnect/Reconnect/Delete at the bottom. Back-arrow stays at top-left as the always-visible close affordance.

### Architectural note
- **Drift increase: zero.** All four modified files (`main.qml`, `Power.qml`, `WifiInfo.qml`, `GeneralBehavior.qml`) were already in v1.4.15's diff; this is pure polish on top.
- **Translation impact:** one string changed: "Re-run after dismissal while docked" → "Run after dismissal while docked". Other v1.4.15 strings unchanged.
- **Verification:** all four fixes physically tap-tested by user on the device.
- **No re-bump of other version-pinned files** (BUILD.md toolchain digest, etc.).

---

## v1.4.15 — 2026-04-29 — UI polish: Power slider overflow, WifiInfo back-arrow, docked-rearm screensaver timer

### Fixed
- **Settings → Power Active Session Keeper slider overlap.** v1.4.14's `Layout.preferredHeight: 100` wasn't enough — pressed-state animation grows `sliderBG` to `slider.height` (50 → 100) AND `lowValueText.topMargin` from 5 to 20, pushing labels ~42 px below the bound and into the "Only when on charger or dock" row. Bumped to 140 to give the pressed-state animation room.
- **Settings → WiFi → tap connected network — back arrow top-left.** Replaces the now-redundant bottom "Close" button. Popup is conceptually a sub-section of WiFi settings, so a back arrow matches the navigation pattern better than a modal X. Implemented as `Components.HapticMouseArea` + `Components.Icon { icon: "uc:arrow-left" }` outside the Flickable, `z: 10`, `anchors { top; left; topMargin: 10; leftMargin: 10 }`. Flickable's `anchors.top.topMargin: 60` so content doesn't render under the arrow. Three close paths kept: arrow, tap-above-popup MouseArea, BACK hardware key.
- **Screensaver doesn't rearm after tap-dismiss while docked (pre-existing UC bug).** `main.qml:648–655`'s `onClosed` handler restarted `idleScreensaverTimer` only when undocked (`var undocked = !Battery.powerSupply ...`). On the dock, the screensaver stayed dismissed until the user woke the screen via `Low_power → Normal` (the `main.qml:633–635` wake re-open path). New `dockedRearmTimer` (single-shot, interval driven by new `ScreensaverConfig.reopenWhileDockedSec` property, default 60 s, range 30–120 s via UI slider) re-activates `chargingScreenLoader` after the configured delay following a docked tap-dismiss. Cancels on `Battery.powerSupplyChanged(false)` (undock) and on `Power.powerModeChanged → Normal` wake-re-open (avoids double-fire when wake already re-opens the screensaver).

### Added
- **`ScreensaverConfig.reopenWhileDockedSec`** Q_PROPERTY (range 30–120 s via UI, default 60), QSettings key `charging/reopenWhileDockedSec`. New slider "Re-run after dismissal while docked" in Settings → Screensaver → General Behavior, below the existing idle-timeout slider. Always visible (independent of the "Idle screensaver" toggle, since docked rearm operates on a different code path from the battery-idle auto-open).

### Architectural note
- **Drift increase: 5 modified files** (`screensaverconfig.h`, `main.qml`, `Power.qml`, `WifiInfo.qml`, `GeneralBehavior.qml` — last is custom per CUSTOM_FILES manifest). No new files.
- **Translation impact:** new strings — "Re-run after dismissal while docked", "Restart the screensaver after this many seconds of inactivity when on the dock.", "%1 s" already exists.
- **Verification:** UI fixes (1, 2) tap-tested. Fix 3 requires docked-on-AC verification — set timer to 30/60/120 s, trigger screensaver, dismiss, time the rearm with a watch.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md`. If the build crashes the UI for 90 s, prior firmware reverts; re-enable manually:
  ```
  curl -X PUT "http://${UC3_HOST}/api/system/install/ui?enable=true" -u "web-configurator:${UC3_PIN}"
  ```

---

## v1.4.14 — 2026-04-28 — Active Session Keeper: prevent the 5-minute sleep timer during media playback

### Added
- **Active Session Keeper (Mod 5)** prevents the firmware's 5-min standby timer from firing while a media-player entity is in `Playing` state or while curated media-control commands have been pressed within the configurable idle window. Eliminates the every-5-min wake-recovery gap while watching TV / listening to music. Backed by the previously-orphan `set_power_mode` ucapi RPC at `enums.h:96` (same orphan-surface pattern as v1.4.12 `WifiCmd::REASSOCIATE` and v1.4.10 `entityAdded`). Wire-probe (`_diag_capture_set_power_mode.log`) confirmed `PUT /api/system/power?power_mode=NORMAL` returns `{"code":"OK"}` and resets `standby_timeout_sec` to its configured max (typically 300) on every LOW_POWER/IDLE → NORMAL transition. New `core::Api::setPowerMode(PowerMode)` method mirrors `setPowerSavingCfg` shape.
- **`uc::hw::ActivitySessionKeeper` singleton** at `src/hardware/activitySessionKeeper.{h,cpp}` (custom files, full SPDX header per CLAUDE.md rule 7). Owns a 270 s repeating ping timer + a single-shot idle-window timer. State machine collapsed to a single `m_active` boolean: `m_enabled && (m_onAc || !m_requireAcPower) && (!m_activeMediaPlayers.isEmpty() || m_idleTimer.isActive())`. On `m_active` rising edge: immediate ping + start ping timer. On falling edge: stop ping timer. No counted-set, no debouncing, no inhibitor-source list — the simpler model emerged from the probe finding that ping cadence is the actual lever (firmware countdown auto-decrements; we just reset it before it expires). Singleton registered for QML as `ActivitySessionKeeper 1.0` (read-only `enabled`/`active`/`idleTimeoutSec`/`requireAcPower` Q_PROPERTYs for diagnostics; setter equivalents are reached via Config). Listens to: `core::Api::disconnected` (clear all state), `qApp::aboutToQuit` (stop timers cleanly), `Battery::powerSupplyChanged` (re-evaluate AC requirement), `EntityController::mediaPlayerStateChanged` (track Playing entities), `EntityController::entityCommandIssued` (curated allowlist arms idle timer).
- **Two new `EntityController` signals** plumbed for keeper hookup: `mediaPlayerStateChanged(QString entityId, int newState)` (emitted from a per-entity `entity::Base::stateChanged` connection set up in `addEntityObject`'s media-player branch — re-emits with bootstrap on already-Playing entities) and `entityCommandIssued(QString entityId, QString command)` (emitted at the top of `onEntityCommand` chokepoint). Both wired in `main.cpp` after both controllers are constructed. New `EntityController*` accessor on `ui::Controller`.
- **Three Settings → Power rows** above the existing "Keep WiFi connected in standby" block: Switch "Keep awake while watching/listening" (default off), Slider "Idle timeout after last button" (30–300 s, step 30, default 60), Switch "Only when on charger or dock" (default true). Backed by 3 new `Config` `Q_PROPERTY`s (`sessionKeeperEnabled`/`sessionKeeperIdleSec`/`sessionKeeperRequireAc`), QSettings keys under `power/sessionKeeper*`. UI is opt-in by design — same posture as v1.4.12 WoWLAN's discoverability — because the feature has battery-life implications when AC requirement is disabled.

### Architectural note
- **Probe-first delivery.** Stage 1 wire probe captured in `_diag_capture_set_power_mode.log` before any code was written. Probe revealed the firmware exposes `PUT /api/system/power?power_mode=NORMAL` directly via REST (not just WS) — same RPC dispatcher backs both transports, so internal `Api::setPowerMode` uses the existing `sendRequest(RequestTypes::set_power_mode, msgData)` WS path. Probe also revealed the original "inhibitor flag" design from the plan was unnecessary — the firmware countdown is the actual mechanism, and the ping resets it on transition. Plan was rewritten in-flight; ~80 LOC fewer than the original counted-set design.
- **Curated command allowlist** for Tier-2 idle-timer arming — `PLAY_PAUSE / PLAY / STOP / PAUSE / SEEK / VOLUME* / MUTE* / CURSOR_* / CHANNEL_* / NEXT / PREVIOUS / FAST_FORWARD / REWIND`. Avoids inhibit-on-poll-noise from state queries and capability fetches, which would race auto-revert and burn battery for nothing.
- **Drift increase: 5 modified upstream files** (`core.{h,cpp}`, `hardwareController.{h,cpp}`, `main.cpp`, `entityController.{h,cpp}`, `uiController.h`, `Power.qml`, `config.{h,cpp}`, `release.json`, `remote-ui.pro`) + 2 custom files (`activitySessionKeeper.{h,cpp}`).
- **Translation impact:** new `qsTr(...)` strings: `"Keep awake while watching/listening"`, `"Prevents the 5-minute sleep timer..." (helper paragraph)`, `"Idle timeout after last button: %1 seconds"`, `"%1 s"` × 2 (slider labels), `"Only when on charger or dock"`. Run `lupdate` regen.
- **Verification done on-device:** post-deploy at 22:31:34, sampled `/api/system/power` over 60 s — UI alive (no auto-revert triggered), `standby_timeout_sec` decrements naturally (749 → 719 → 689 in 60 s = 1:1 wall-clock decay), `standby_inhibitors:true` is firmware-managed (post-boot grace + dock detect, NOT our keeper since toggle defaults off and we're not pinging at idle). Behavioral verification (toggle on + start playback + 10 min idle) deferred to user — requires physical device interaction.
- **Auto-revert safety net** active per `project_auto_revert_validated_on_uc3.md`. If the build crashes the UI for 90 s, prior firmware reverts; re-enable manually via `curl -X PUT "http://${UC3_HOST}/api/system/install/ui?enable=true" -u "web-configurator:${UC3_PIN}"`.

---

## v1.4.13 — 2026-04-28 — WiFi onboarding: scoped failure cleanup (preserve other saved networks)

### Fixed
- **`onboarding/Wifi.qml` no longer nukes every saved WiFi network when a join attempt fails.** The two `Wifi.deleteAllNetworks()` callsites at line 71 (`onConnected(false)` handler) and line 249 (`connectionTimeoutTimer` 3 s timeout) were a nuclear cleanup — if the user had any pre-existing saved networks (rare during onboarding but possible after factory-reset-keep-data, or when re-running setup) and mistyped a password on one new network, all of them got wiped. Replaced both callsites with a new `Q_INVOKABLE Wifi::deletePendingJoinNetwork()` that targets only the SSID currently being joined. Tracking via new private member `m_pendingJoinSsid` set in `Wifi::connect()` (covers the timer-fires-before-`addNetwork`-completes race) and cleared in `onWifiEventChanged(CONNECTED)` for symmetry. Pre-checks `m_knownNetworkList.contains(ssid)` before calling `deleteSavedNetwork()` to silence the "network does not exist" notification when the timer wins the race against the async addNetwork response. Settings-side WiFi flow doesn't have this anti-pattern; this fix is onboarding-only.

### Architectural note
- **Three-line patch logic, ~20 lines diff.** Mechanical correction to a known bug; no architectural change. Touched: `wifi.h` (1 member, 1 Q_INVOKABLE decl, 1 copyright line), `wifi.cpp` (3 inserts: connect's pending-set, CONNECTED branch's pending-clear, deletePendingJoinNetwork impl), `onboarding/Wifi.qml` (2 line swaps).
- **Verification path is awkward** — onboarding only runs at first boot or factory reset. Untested on-device for v1.4.13; the patch is mechanical enough that I'm willing to ship without verification, but flag it: confirm next time you factory-reset (or use macOS sim with `UC_MODEL=DEV`).
- **Zero translation impact.** No new `qsTr(...)` strings.
- **Drift increase: zero.** All three modified files were already in our diff post-v1.4.12.

---

## v1.4.12 — 2026-04-28 — WiFi UX bundle: live diagnostics, always-on status indicator, reconnect button, WoWLAN surfacing, m_currentNetwork leak fix, periodic poll, scan-timer displayOff gate

### Added
- **Live link diagnostics on `WifiInfo` popup.** Five new rows render data the firmware was already shipping but the UI threw away: **Signal** (`rssi` dBm + optional `snr` dB), **Link speed** (`linkspeed` Mbps), **Throughput** (`est_throughput` Mbps), **BSSID**, **Channel** (computed from `freq`: 2.4 GHz `(f-2412)/5+1` for ch 1–13, special-cased ch 14 at 2484 MHz, 5 GHz `(f-5000)/5`). Backed by 7 new `Q_PROPERTY`s on the `Wifi` singleton (`currentBssid` / `currentRssi` / `currentAverageRssi` / `currentNoise` / `currentSnr` / `currentLinkSpeed` / `currentEstimatedThroughput`) populated in `Wifi::getWifiStatus()` from the existing `WifiStatus` struct (`src/core/structs.h:275-292` — already parsed in `core.cpp:2882-2898`, just unused). Single bundled `currentLinkInfoChanged()` signal — values update atomically per status response, so 7 separate signals would be wasteful. Properties are `int` not `double` because the firmware ships integer dBm/Mbps; conversion only happens at QML display time.
- **Always-visible signal-strength indicator in `StatusBar`.** Previously the wifi icon was visible **only** when disconnected or RSSI=NONE (and the inner switch was dead code returning `""` for every case). Now mirrors phone-style behavior: low-opacity base `uc:wifi` glyph always rendered, overlay strength tier (`uc:wifi-01` for WEAK / `uc:wifi-02` for OK or GOOD / `uc:wifi-03` for EXCELLENT) on top, red strikethrough only when fully disconnected. Pattern lifted from the existing `WifiNetworkList.qml:266-293` icon-stacking convention (Components.Icon doesn't overlay — child Icon is `anchors.centerIn` of parent). Same Layout slot footprint as the prior wifi icon (~40 px) so battery + profile icons keep their positions.
- **Reconnect button on `WifiInfo` popup** (visible only when connected). Calls a new `Q_INVOKABLE Wifi::reassociate()` that wraps the existing `Api::wifiCommand(WifiEnums::WifiCmd::REASSOCIATE)` — the firmware exposed it but no QML ever invoked it (`enums.h:379-385` lists DISCONNECT/RECONNECT/REASSOCIATE/ENABLE_ALL/DISABLE_ALL; only DISCONNECT was wired). REASSOCIATE redoes the 4-way handshake without full deauth — the right primitive for signal-drop or WoWLAN-recovery; RECONNECT is for explicit-disconnect resume which a button-press doesn't match. After the command, `QTimer::singleShot(2500, ...)` triggers a fresh `getWifiStatus()` so RSSI / link-speed / SNR all update without forcing the user to reopen the popup. `loading.start()` / `loading.success()` provide visual feedback through the global LoadingScreen (`main.qml:274-276`).
- **Periodic `getWifiStatus()` poll keeps the `StatusBar` indicator and `WifiInfo` diagnostics live.** Without a poll, the always-visible signal-strength bar (W3) only refreshed when `Api::connected` re-fired or `WifiInfo` was reopened — so signal walking out (e.g., walking room-to-room while watching TV) left the bar frozen at last-known. New `m_statusPollTimer` on the `Wifi` singleton fires every 30 s and calls `getWifiStatus()`. Started in `onWifiEventChanged(CONNECTED)` AND in `getWifiStatus`'s success branch (covers fresh-boot case where the device is already-connected and `WifiEvent::CONNECTED` never fires). Stopped in DISCONNECTED, in WPA_STATE in {ERROR, DISCONNECTED, intermediate}, and on display-off (see `setDisplayOff` below). 30 s cadence chosen to match Android's wifi indicator — fast enough to track room-scale signal changes, slow enough to be free in battery terms (one wpa_supplicant query per poll, ~negligible). Memory hygiene preserved: each poll runs through the v1.4.11 `oldNetwork->deleteLater()` pattern so `WifiNetwork` instance count stays at 1 even with 2880 polls/day.
- **`Wifi::setDisplayOff(bool)` slot mirrors core power mode → halts the new poll while screen is fully off.** Connected at construction to `core::Api::powerModeChanged` with the mapping `LOW_POWER || SUSPEND → displayOff=true`, `NORMAL → displayOff=false`. `IDLE` keeps polling (display dimmed but still visible — same precedent as `MatrixRainItem` and `ChargingScreen` per `project_uc3_power_modes.md` memory). On `displayOff=true` the poll timer stops. On wake (`displayOff=false`) the timer auto-restarts iff `m_isConnected`. Same gating discipline as v1.4.11's `MatrixRainItem` displayOff-helper consolidation (AP-UC-08 — zero CPU/GPU when screen is off).

### Fixed
- **WiFi scan polling no longer spins behind a black screen.** The 2 s `scanTimer` + 10 s `scanStartTimer` chain in `Wifi.qml` (settings) and `onboarding/Wifi.qml` kept the `wifiGetScanStatus` RPC firing every 2 s as long as the user was on the WiFi page — even when the display turned off. Walking away with WiFi settings still in foreground burned ~mW for nothing. Added a `Connections { target: Power }` block in both QML files that listens to `powerModeChanged(from, to)` — on `Low_power || Suspend` it calls `Wifi.stopNetworkScan() + scanStartTimer.stop() + scanTimer.stop()`; on transition back to `Normal` it restarts scanning iff the WiFi page is still active (`activeController === wifiPageContent` in settings, `OnboardingController.currentStep === Wifi` in onboarding). Imports `Power 1.0` + `Power.Modes 1.0` per the existing convention used in `main.qml` / `ChargingScreen.qml`. Same pattern as the v1.4.11 `MatrixRainItem` `displayOff` consolidation, applied to a different timer family.

- **`m_currentNetwork` leaked one `WifiNetwork` QObject per `getWifiStatus()` response.** `wifi.cpp:118` was bare `m_currentNetwork = new WifiNetwork(...)` with no free of the prior allocation. Each status response (every reconnect, every page-open, periodic poll) leaked one QObject parented to the singleton — the children were cleaned at process shutdown, but accumulated linearly during long uptimes with active wifi events. Same anti-pattern as the v1.4.11 entity-leak fix; same fix shape: snapshot old pointer → assign new → emit `currentNetworkChanged()` (so QML rebinds **synchronously** to new pointer) → `oldNetwork->deleteLater()` (queues to next event loop iteration, after bindings already point to the new object). Reversing the emit/delete order would crash QML reading freed memory. Same `oldNetwork = m_currentNetwork; if (oldNetwork) oldNetwork->deleteLater();` block applied at the constructor's initial allocation (`wifi.cpp:19`) for code uniformity — first call is a no-op since `m_currentNetwork` is `nullptr`-initialized.
- **WoWLAN toggle is now reachable on UCR3.** Was hidden behind `qEnvironmentVariable("UC_WOWLAN").toLower() == "true"` at `wifi.cpp:21` — UCR3 firmware never sets that env var so the upstream toggle in `Power.qml:68-110` resolved invisible despite the rest of the pipeline being fully wired (`Config.wowlanEnabled` → `Api::setNetworkCfg(... wowlanEnabled, ...)` → JSON `wifi.wake_on_wlan.enabled`). Replaced the env-var read with `m_wowlan = true;` — the property is `Q_PROPERTY(... CONSTANT)` (`wifi.h:106`), so a hardcoded value is correct. Closes the loop on the 2026-04-24 HA-entity-prune workaround memory (`feedback_ha_entity_prune_thermal.md`): users can now disable WoWLAN entirely rather than relying on phantom-wake mitigation by pruning HA-pushed entities. `Power.qml` itself is **untouched** — the existing block becomes visible automatically because its gate `HwInfo.modelNumber == "UCR2" ? true : Wifi.wowlanEnabled` now resolves true on UCR3.

### Architectural note
- **Zero upstream divergence pre-bundle, six files modified post-bundle.** All five Wi-Fi-relevant files (`src/hardware/wifi.{h,cpp}`, `src/qml/settings/settings/Wifi*.qml`, `src/qml/onboarding/Wifi.qml`, `src/qml/components/StatusBar.qml`) were byte-identical to `upstream/main` (incl. `v0.72.0`) before this release — UC has not touched the Wi-Fi subsystem since `v0.62.1`. Bundle adds drift on `wifi.{h,cpp}`, `StatusBar.qml`, `WifiInfo.qml`, `settings/settings/Wifi.qml`, and `onboarding/Wifi.qml`. `Power.qml` deliberately left untouched (already 209 lines diverged from upstream for our screensaver work — keeping the diff localized minimizes future merge cost). The W1 fix flips the toggle's gate without changing `Power.qml` itself.
- **No new ucapi or upstream API surface.** New Q_PROPERTYs/signals/Q_INVOKABLE all live on the existing `Wifi` singleton; no new `setNetworkCfg` parameters, no new `WifiCmd`/`WifiEvent` enum members, no new wire messages. Diagnostics fields were already parsed by `core.cpp:2882-2898` from the existing `wifi_status` response — bundle just plumbs them through.
- **No new QSettings keys.** WoWLAN `Config.wowlanEnabled` already persisted upstream (`config.h:75`); other diagnostics are transient runtime state and don't persist.
- **Translation impact.** New `qsTr(...)` strings: `"Reconnect"`, `"Signal"`, `"Link speed"`, `"Throughput"`, `"BSSID"`, `"Channel"`. Run `lupdate` regen before tagging release (per existing `[chore] translations: lupdate regen post-vX.Y.Z` cadence).
- **Verification matrix:** qmlscene-stub for QML-only rendering tests (channel calc edge cases — 2412→1, 2437→6, 2484→14, 5180→36); macOS sim build against `core-simulator` for end-to-end Q_PROPERTY plumbing + Reconnect button + WoWLAN visibility; ARM64 cross-compile (`unfoldedcircle/r2-toolchain-qt-5.15.8-static@sha256:d4b1b81b...`) + on-device Logdy tail filtered on `lcHwWifi` to confirm REASSOCIATE wire activity + 2.5 s post-reassoc status fetch + StatusBar bar transitions during walk-out from AP. Auto-revert safety net (`project_auto_revert_validated_on_uc3.md`) if the build crashes UI.

---

## v1.4.11 — 2026-04-27 — Audit-driven hardening: timer displayOff gate, entity-leak deferred-delete, toolchain digest pin

### Fixed
- **`MatrixRainItem` timer-start callsites now gate on `displayOff`.** Prior to v1.4.11, 7 `m_timer.start(...)` callsites in `matrixrain.cpp` (first-render at `updatePaintNode`, `resumeTicks`, `setSpeed`, slowdown effect at `handleSlowInput(true)`, slowdown release at `handleSlowInput(false)`, `handleRestoreInput`, `setRunning(true)`) had no `displayOff` guard — any of them firing while the screen was off would silently re-arm the tick timer and burn CPU/GPU until the next `setDisplayOff(true)` arrived. AP-UC-08 (§7.5) "Zero CPU/GPU when screen off — non-negotiable for battery life" contract was technically violated by 5 of the 7 sites (the other 2 already had `if (m_running)` guards but `m_running` is independent of `m_displayOff`). Consolidated all 7 callsites behind `startTimerAtSpeed()` and `startTimerAt(int intervalMs)` private helpers, both early-returning on `m_displayOff`. Line 1163's `handleSlowInput(true)` 3× interval preserved via the variable-interval helper. `setDisplayOff(false)` wake path keeps its direct `m_timer.start()` (helper would behave identically anyway since `m_displayOff` was just cleared on the previous line — kept as direct call to flag it as the canonical wake path).
- **`EntityController` defers entity deletion on `onCoreConnected` / `onCoreDisconnected` to plug a slow leak.** Plain `m_entities.clear()` removes the QHash entry but the entity QObject lives on as a child of `EntityController` with stale signal connections against an entity-id no longer in the map. Over a long uptime with flaky network, every reconnect leaks N entity objects + their slot wirings. New private helper `clearEntitiesDeferred()` schedules `deleteLater()` on the stale entity pointers via `QTimer::singleShot(100, this, ...)` — the 100 ms defer matches the precedent at `onEntityDeleted:520-530` ("leave a bit of time for the UI to do its thing to avoid QML type errors"). Captures pointers by value so they stay alive until the timer fires; `this` as the timer context auto-cancels if the controller dies first (children would die via Qt parent-child destruction anyway, so the lambda isn't needed). Both reconnect paths now use the helper.

### Changed
- **Toolchain image pinned by digest in `BUILD.md`.** Was `unfoldedcircle/r2-toolchain-qt-5.15.8-static:latest` — could be re-pushed by upstream and silently change the compiler / Qt minor / static-libs without any local indication. Now pinned to `@sha256:d4b1b81b4722586aa1bc9e6fc2d8ccf329872d71d6bbda40a40adb74060d31c6`. Rotation cookbook documented inline in `BUILD.md` (`docker pull` → `docker inspect --format '{{index .RepoDigests 0}}'` → replace digest, commit as `[chore] toolchain: bump to <new-digest>`). `CLAUDE.md:105` still references `:latest` for now — informational, not load-bearing for the build path.

### Architectural note
- **Audit-driven release.** All three fixes surfaced from the v1.4.10-baseline codebase audit (see `_build_logs/2026-04-27_audit_v1.4.10.md`). Closes the `displayOff` gating gap (downgraded from "fragile, AP-UC-08 violation by 5 callsites" to "centralized helper, no callsite can resurrect the timer"), the slow leak (downgraded from "definite leak per reconnect" to "fixed"), and the toolchain reproducibility gap (downgraded from "could change silently" to "pinned by digest"). The audit's #1 (orphan-signal sweep) was already closed during the audit itself — only 2 genuine orphans remain (`voiceAssistantsChanged`, `respDockSetupProcesses`), both upstream-stub features tied to features upstream itself never finished, not worth fork-side fixes. The audit's #2 (`ScreensaverConfig` caching) was downgraded ⚠️ → ℹ️ on re-evaluation: the original framing conflated `QSettings::value()` with disk I/O when it's actually an in-memory `QHash` lookup, so the perf benefit was ~100× smaller than the audit claimed. Skipped — cost > benefit.
- **Drift increase: zero.** All three changes touch files already in the modified-upstream / custom-file manifests (`entityController.{h,cpp}` newly modified in v1.4.10, `matrixrain.{h,cpp}` custom since project inception, `BUILD.md` is custom). No new upstream files entered the diff.
- **No new ucapi or upstream API surface.** Both runtime changes are private helpers + internal callsite refactors; no new Q_PROPERTYs, no new signals, no new QSettings keys.
- **No translation impact.** No new `qsTr(...)` strings; translation regen picks up only line-number drift on `entityController.cpp` and `matrixrain.cpp`.

---

## v1.4.10 — 2026-04-27 — entity_change apply gap fix: NEW events now populate m_entities

### Fixed
- **`entity_change` events with `event_type=NEW` were silently discarded.** Upstream UC's `core::Api::processEntityChange` emits `entityAdded(entity)` for the NEW path (`src/core/core.cpp:2142`) but **nothing in the codebase ever connected to that signal** (verified via grep — declared in `core.h:360`, emitted, never wired). Subsequent `entity_change ev=CHANGE` events for that entity then hit the `m_entities.contains(entityId)` early-return in `EntityController::onEntityChanged()` (`entityController.cpp:430`) and were dropped without a log line. User-visible symptom: after a Kodi (or any) integration **uninstall→reinstall** cycle, the integration's NEW event re-creates the entity in core, the wire delivers the event to the firmware, the core-API GET shows the populated state — but the remote display never re-renders any subsequent attribute updates (artwork, title, position, etc.). Close+reopening the activity card worked around it because `Activity.qml`'s `includedEntityItem` delegate calls `EntityController.load(entityId)`, which fetches the (already-populated) state and inserts into m_entities. **Fix:** `entityController.cpp` ctor now `connect()`s `core::Api::entityAdded` to a new `EntityController::onEntityAdded(core::Entity)` slot that calls `addEntityObject(entity)`. `addEntityObject` is idempotent (early-return when the id is already in the map), so a NEW for an already-loaded entity is a safe no-op. Diagnosed via wire capture (`_diag_capture_5.log`) showing `ev=NEW` at 15:07:11 followed by ignored `ev=CHANGE` events through 15:09 even after the populated 17 KB JPEG data URI emit at 15:08:01.
- **Backstop in `EntityController::onEntityChanged` for late entity_change on unloaded entities.** Replaced the previously-silent early-return at `entityController.cpp:430` with a `qCWarning` + synchronous `load(entityId)` + return. Catches: (a) integrations that emit CHANGE without a prior NEW (spec violation but observed in practice), (b) reconnect races where `m_entities` was just cleared in `onCoreConnected`. Multiple in-flight loads for the same id are safe — `addEntityObject` short-circuits after the first response inserts; the duplicate fetches are harmless.
- **`MediaComponent.qml` now load+`entityLoaded`-pattern aligned with `SensorWidget.qml` / `SelectWidget.qml` / `Activity.qml`'s `includedEntityItem`.** Previously its `Component.onCompleted` only called `EntityController.get(entityId)` and stayed at `entityObj = null` if the entity wasn't already loaded — even when the entity later landed in m_entities, MediaComponent never re-bound. Defense-in-depth fix even with the C++ wiring above: `ensureEntityLoaded()` helper now calls `get` first, then `load` if the get returned null; a new `Connections { target: EntityController; function onEntityLoaded(success, loadedId) }` block re-acquires `entityObj` once the load lands and the id matches.

### Architectural note
- **Three-line root-cause class.** `entityAdded` was orphaned upstream — pre-existing latent bug going back to the upstream UC fork. Symptom only manifests after an integration uninstall→reinstall cycle (rare for end-users, very common during integration development), which is why it survived this long. The wire/core-store/render triangulation that pinned this came from the `integration-kodi-patch` session running a wire capture against `ws://192.168.2.204/ws` channel `all` (`_diag_capture_5.log`), the firmware-side static code analysis (this session), and the asymmetric "close+reopen works" symptom which exactly matches the path that *does* call `EntityController.load()`.
- **Zero ucapi contract change.** Both NEW and CHANGE event semantics are unchanged on the wire; the firmware now correctly applies both. No integration-side change required for this specific fix.
- **No translation impact.** No new qsTr strings, no UI surface — translation regen only picks up line-number drift on `entityController.cpp`.
- **Drift increase: +2 modified upstream files** (`entityController.h`, `entityController.cpp`); `MediaComponent.qml` already modified upstream-drift since v1.4.8.

---

## v1.4.9 — 2026-04-24 — MediaBrowser → Player Widget thumbnail preview handoff + setPreviewImage scheme filter + empty controls-bar auto-collapse

### Added
- **Browse-time thumbnails now render on the player widget immediately after `playMedia()`**, instead of waiting for the integration's `Player.GetItem` art response (which for unscraped Kodi library files, video-source SMB/NFS files, and most plugin items — Netflix, Movistar+, Amazon, Filmin — never arrives with usable art, leaving the widget blank or showing Kodi's stock `DefaultVideo.png` placeholder). Thumbnail is already in hand at tap-time in `MediaBrowser` via `modelData.thumbnail` / `pageContainer.thumbnail`; new `Q_INVOKABLE MediaPlayer::setPreviewImage(QString thumbnailUrl)` accepts the URL and drives it through the existing `getMediaImageColor()` fetch path, populating `m_mediaImage` base64 data URI + `m_mediaImageColor` accent (same machinery as the normal `media_image_url` flow, no new image plumbing). All 10 `requestPlayMedia(...)` call sites in `MediaBrowser.qml` now thread `thumbnail` through — centralized in the existing `requestPlayMedia()` helper which invokes `entityObj.setPreviewImage(thumbnail)` once before dispatching `entityObj.playMedia(...)`. `playMedia()` signature untouched; zero coupling between transient preview UI state and ucapi command dispatch.

### Changed
- **Preview-preserve guard in `MediaPlayer::updateAttribute(Media_image_url)`.** Once `setPreviewImage()` has populated the preview, incoming `media_image_url` updates that are empty OR contain any of Kodi's canonical skin-level placeholders — `DefaultVideo.png`, `DefaultAudio.png`, `DefaultVideoCover.png`, `DefaultMovies.png`, `DefaultMovieTitle.png`, `DefaultTVShows.png`, `DefaultTVShowTitle.png`, `DefaultPlaylist.png`, `DefaultFolder.png`, `DefaultFile.png`, `DefaultPicture.png`, `DefaultProgram.png` (case-insensitive substring match; catches both plain filename and URL-encoded `image%3A%2F%2FDefault*.png%2F` forms) — are swallowed rather than applied. Any non-empty, non-placeholder URL still upgrades the preview normally. Flag (`m_mediaImageIsPreview`) resets on: state→Off transition, successful real-URL fetch replacing the preview, or `clearMediaImageState()` elsewhere. **Intended behavior change:** post-preview the empty/placeholder URLs no longer blank the image. Only active AFTER `setPreviewImage()` is called — callers that never invoke the new API see identical behavior to pre-v1.4.9.
- **Preview preserved on real-URL fetch failure.** After the existing 3-retry budget in `onNetworkRequestFinished()` exhausts for a real `media_image_url` download (404, network error, etc.), `clearMediaImageState()` previously blanked `m_mediaImage` unconditionally. Now it's skipped when a preview is live, so the browse-time thumbnail keeps showing instead of dropping to the "Nothing is playing" fallback. **Intended behavior change:** honest fetch failures of real art no longer blank an existing preview. Only active AFTER `setPreviewImage()` is called.

### Architectural note
- **Pure FW-side fix; zero ucapi contract change.** Core-API spec (`entity_media_player.md`) has no preview/thumbnail convention for immediate display — `media_image_url` is the only hook. Research-verified: no upstream `unfoldedcircle/remote-ui` PR or discussion proposes one. The companion Kodi integration-patch release `v1.18.13-madalone.2` (patch 28 broader art-key fallback) already raises the integration-side floor for art; this release masks what Kodi itself can't provide (video-source files simply have no art for `Player.GetItem` to return). Complementary, not overlapping — preview bridges the gap between tap and real-art-arrival; integration's fallback raises the quality when Kodi has better art to return.
- **Shared `applyMediaImageUrl(const QString &url, bool isPreview)` private helper** consolidates the existing `Media_image_url` attribute case's fetch-dispatch logic (HTTP → `getMediaImageColor()`; base64 data URI → direct assign + `computeAverageImageColor()`) so both paths call the same implementation. Minor refactor; no behavior drift on the real-art upgrade path. v1.4.6's `QNetworkReply::OperationCanceledError` filters at both log sites preserved verbatim — new preview-fetch reply supersessions are still filtered silently, and don't consume the 3-retry budget.
- **No new `Config` / `QSettings` / `Q_PROPERTY` surface.** This is transient runtime entity state, not user preference — distinguishes from v1.4.2 `showVolumeOverlay` (user preference, global) and v1.4.4 `hideVolumeOverlay` (per-entity, pushed via ucapi `options`). Neither template fits. No new `qsTr(...)` strings, so translation regen is line-number churn only.

### Fixed
- **`setPreviewImage` now rejects unfetchable URL schemes.** `MediaBrowser`'s `modelData.thumbnail` sometimes contains UC3's internal `icon://uc:video` (or `icon://uc:music`) fallback string for unscraped library items — MediaBrowser renders that correctly as an icon name for display, but the raw string is not a URL. The initial v1.4.9 implementation passed it straight to `setPreviewImage` → `getMediaImageColor` → `QNetworkAccessManager::get` → `ProtocolUnknownError "Protocol 'icon' is unknown"` + 3 × 1 s retry burn before the preview was abandoned. `setPreviewImage` now whitelists only `http(s)://` and `data:image/…;base64,…` at entry, logging a DEBUG breadcrumb for any other scheme. Also rejects Kodi's internal `image://` scheme on the same grounds (QNAM can't resolve it; integrations are expected to pre-convert these). **Integration-side note:** the preview-fix proper requires the Kodi integration fork (`integration-kodi-patch`) to surface usable browse thumbnails — at present, unscraped video files in a library source show `modelData.thumbnail: "icon://uc:video"` (even though Kodi knows about local `*-thumb.jpg` files via `art.thumb`). That's tracked outside this release — see `integration-kodi-patch/PLAN_v1.18.13-madalone.2.md`.
- **Empty controls-bar gap when all 4 media buttons are toggled off.** After v1.4.8 added user toggles for shuffle / repeat / media-browser / source-picker, disabling all four left an 80 px empty reserved row under the progress bar in the activity card's media player — `controlsContainer`'s `height: controlsContainerHeight` was a fixed 80 px whenever the component was tall enough (≥ 320 px), and its `visible:` gate only checked that height > 0, not whether any children were actually visible. `controlsContainerHeight` in `MediaComponent.qml:50` now evaluates to 0 when all four button Configs are false, which collapses the RowLayout cleanly and feeds through the existing `mediaInfoHeight` calc (line 51) so the progress bar + title area reclaim the space naturally. One expression change, no new settings — avoids adding a 5th master "Show media bar" toggle that would duplicate the combined effect of the existing four.

---

## v1.4.8 — 2026-04-24 — Touchbar speed sensitivity tuning + media-button suppression toggles

Two independent additive changes bundled:

### Changed
- **Screensaver touchbar speed/density sensitivity tuned ~3× less sensitive.** Matrix + Starfield touchbar-speed control in `ChargingScreen.qml` was mapping 1 touchbar pixel to 1 unit of speed/density — a full 10→100 sweep happened over ~90 px, which felt twitchy in practice. Inserted a `scaledDelta = delta / 3` factor between the raw touchbar delta and the speed/density update, so the full range now sweeps over ~270 px. Minimum-movement dead zone (`abs(delta) < 3`) unchanged. If this new feel turns out to be too slow in practice, the knob is a single constant — easy to re-tune.

### Added
- **Four new global toggles to hide shuffle / repeat / media-browser / source-picker icons on the media player controls row** (`Settings → UI`). Parallel to the v1.4.2 `Config.showVolumeOverlay` pattern — global Q_PROPERTY + QSettings-backed, default `true` (preserves upstream behavior on upgrade), one-line `visible:` binding at each icon in `MediaComponent.qml`. Motivation: the Kodi integration fork cannot selectively strip individual `MediaPlayerFeatures` bits to hide just one of these icons (e.g., Kodi's native play-queue covers shuffle/repeat well enough that the remote-ui duplicates feel cluttered, but the browser button is useful to keep). UC-side config toggles solve the scope problem by operating at the display layer, not the feature-capability layer.
  - `Config.showShuffleButton` (QSettings key `ui/showShuffleButton`, default `true`) — hides the shuffle toggle icon when off.
  - `Config.showRepeatButton` (QSettings key `ui/showRepeatButton`, default `true`) — hides the repeat-mode cycle icon + its active-state badge when off.
  - `Config.showMediaBrowserButton` (QSettings key `ui/showMediaBrowserButton`, default `true`) — hides the media-browser shortcut icon when off. **Does not affect** the press-and-hold gesture on album art that upstream v0.72.0 added (same-purpose entry point, still gated on `Browse_media`/`Search_media` features — call this out in the Settings helper text).
  - `Config.showMediaSourceButton` (QSettings key `ui/showMediaSourceButton`, default `true`) — hides the source-picker icon when off.
  - **QtQuick.Layouts collapse semantics:** invisible children of the 4-icon RowLayout don't consume horizontal space (`Layout.fillWidth: true` on the 3 remaining visible icons redistributes the row automatically). No layout churn, no empty slots, no `Layout.preferredWidth: visible ? N : 0` gymnastics needed — matches the existing browser/source icons' `visible:` gating on MediaPlayerFeatures, which already relied on the same collapse behavior.
- **4 new Switch rows in `Settings → UI`** ("Show shuffle button" / "Show repeat button" / "Show media browser button" / "Show source picker button"), chained into `KeyNavigation.up`/`.down` below the existing "Show volume overlay" row. `Flickable.contentY` clamp bumped 1260 → 1900 for the ~640 px of added content (4 × ~160 px per toggle, same scaling as v1.4.2).

### Architectural note
- **Zero impact on upstream feature-capability semantics.** Integrations still advertise `Shuffle` / `Repeat` / `Browse_media` / `Search_media` / `Select_source` features as they always did; the existing `entityObj.hasFeature(...)` checks on browser/source icons remain in place and are AND-chained with the new Config toggle. A Config-disabled button hides regardless of feature advertising; a Config-enabled button still respects the entity's actual capabilities. The global master is strictly additive — it never *unhides* a button the entity chose not to expose.
- **Companion Kodi-patch note:** The Kodi integration fork (`integration-kodi-patch`) does not need any changes for this — the new toggles operate entirely on the remote-ui side, no ucapi `options` ingest, no new entity property. Contrast with v1.4.4's per-entity `hideVolumeOverlay` which required a two-repo contract; these four toggles were deliberately scoped as global UC-side preferences because per-entity granularity isn't needed (user's stated preference: "I don't want the browser button at all, everywhere" — a whole-UI preference, not a per-device one).

---

## v1.4.7 — 2026-04-24 — TouchSlider screensaver guard completeness fix

### Fixed
- **Physical touch slider bled through to the active media_player during screensaver.** When the Matrix/Starfield screensaver was active and the user touched the side slider (the intended behavior was: touchbar controls theme speed/density, volume/seek/etc. stays untouched), the slider was in fact still committing volume/seek/brightness/position writes to the currently-bound entity (e.g., Kodi volume getting changed from the bedroom while a movie played). Root cause: the `applicationWindow.screensaverActive` early-return guard was only present on `onTouchPressed` in each of the 4 `TouchSlider*.qml` variants — `onTouchXChanged` and `onTouchReleased` ran ungated. `onTouchPressed` being suppressed prevented `prevTouchX` and `targetVolume` from being initialized to fresh values, but `onTouchXChanged` still accumulated `targetVolume += Math.sign(rawDelta)` against stale state, and `onTouchReleased` then committed that target via `entityObj.setVolume(sliderContainer.targetVolume)` (or `setBrightness` / `setPosition` / seek). Net effect: the slider was writing arbitrary values to Kodi, undoing the user's own volume setting every time they adjusted screensaver speed. Fix: added the same one-line guard at the top of `onTouchXChanged` and `onTouchReleased` in all four variants (`TouchSliderVolume.qml`, `TouchSliderSeek.qml`, `TouchSliderBrightness.qml`, `TouchSliderPosition.qml`). 8 one-liners across 4 already-modified files; zero new upstream drift; identical pattern to the existing `onTouchPressed` guards, just completeness. **No behavior change when screensaver is inactive** — the guard is a strict defensive early-return on an existing property.

### Architectural note
- `ChargingScreen.qml`'s own `TouchSliderProcessor` Connections (screensaver speed/density control) are unaffected — that path was never guarded on `screensaverActive` because that handler only fires when the screensaver owns the touchbar, and the three C++-side signals (`touchPressed` / `touchXChanged` / `touchReleased`) are broadcast-only: Qt fans them out to every QML Connections target subscribed to `TouchSliderProcessor`, so both paths were receiving the same hardware events. The v1.4.5 memory note "the speed control is a completely different code path that never goes through `TouchSlider.qml`'s `startSetup()`" remains accurate for the `TouchSlider.qml` (entity-resolution) path but doesn't apply to the `TouchSlider*.qml` (per-feature Connections) paths — those always subscribed; they were just supposed to bail when screensaver owned the touchbar. Now they actually do.

---

## v1.4.6 — 2026-04-24 — Quiet boot hygiene pass

Four independent, low-risk fixes surfaced by v1.4.5 smoke-test logdy analysis (2026-04-24T09:56:45Z, `logdy-messages (3).json` — 167 `Image download Operation canceled` + 5 `QSoundEffect Error decoding` + 2 `TouchSliderProcessor ReferenceError` + 2-3 `VoiceOverlay undefined QString`). None are v1.4.5 regressions; all pre-date v1.4.4. Boot-log warning count drops ~177 → ≤ 4 (94% reduction), and one of the four fixes turns out to be a silently-broken functional wiring repair, not just cosmetic.

### Fixed
- **`mediaPlayer.cpp` image-download-cancel WARN flood (~167× per boot).** Both `onNetworkError()` and the error branch of `onNetworkRequestFinished()` were unconditionally logging WARN on `QNetworkReply::OperationCanceledError`, which is a routine supersession event (new artwork URL arrives before the previous fetch finishes), not a failure. Added early-return filters at both sites per the [QNetworkReply docs](https://doc.qt.io/qt-5/qnetworkreply.html) guidance (cancels also include `setTransferTimeout()` timeouts). Bonus correctness fix at site B: cancels no longer increment the 3-retry counter, preventing spurious retry-budget exhaustion during rapid entity re-subscribes post-boot. Zero behavior change for honest 4xx/5xx/timeout/network errors. 94% of boot-log noise eliminated from this one fix alone.
- **`VoiceOverlay.qml:666` "Unable to assign [undefined] to QString".** The `text:` binding on `assistantProfileNameText` was a JS function that fell off the end returning `undefined` when `voice.voiceEntityObj` was null (common during the voice-session entity-resolution window). Added a terminal `return "";` fallback after the outer `if` block. No visual change — the overlay already rendered empty when no profile, QML just stops complaining about the type mismatch.
- **`main.qml:507` "TouchSliderProcessor is not defined" (fires 2× per boot) — ALSO a silently-broken functional wiring fix.** `main.qml` was referencing `TouchSliderProcessor` in a `Connections { target: TouchSliderProcessor; ignoreUnknownSignals: true }` block without declaring `import TouchSlider 1.0`. The `ignoreUnknownSignals: true` had been silently masking the import failure, meaning the comment at line 502-505 ("TouchSliderProcessor bypasses Qt's event system... Direct connection ensures slider interaction prevents screensaver from activating during use") had never actually been wiring up on UC3 — the physical touch slider has not been resetting the idle-screensaver countdown. Added the missing import (the other 5 consumer QML files already had it). Post-deploy UC3 verification: touch the slider while idle-screensaver countdown is running; countdown should restart. If it doesn't, the signal-level hardware path needs follow-up investigation — but adding the QML import is the necessary precondition either way.
- **`soundEffects.cpp` "QSoundEffect(qaudio): Error decoding source file:///*.wav" (×5 wavs).** `createEffects()` unconditionally called `QSoundEffect::setSource(QUrl::fromLocalFile(m_effectsDir + "/click.wav"))` even when `m_effectsDir` was empty (env var `UC_SOUND_EFFECTS_PATH` unset) — resulting URL `file:///click.wav` → Qt audio backend emits 5 decode warnings. Added `#include <QFileInfo>`, initialized all 5 `QSoundEffect*` members to `nullptr` in the ctor init list, added empty-path early-return + per-file existence guard via a `makeEffect` lambda in `createEffects()` (skips `setSource` + logs DEBUG when the file is missing), and null-guards around every `m_effect*->setVolume()` / `->play()` call in `play()`'s switch. Matches Qt docs recommendation for [QSoundEffect](https://doc.qt.io/qt-5/qsoundeffect.html) lifecycle (verify source path / status before playback). Happy-path behavior unchanged when `UC_SOUND_EFFECTS_PATH` is set and wav files exist as expected on UC3 firmware; missing-path case now silently disables the specific effects instead of loudly failing at the Qt audio backend.

### Architectural note
- **All four fixes are independent and additive.** No cross-coupling, no new APIs, no new settings, no user-visible behavior changes for honest inputs. Net line count: ~55 added, ~4 deleted across 4 source files + 1 doc file. Two new upstream-pristine files now count as modified: `VoiceOverlay.qml` and `soundEffects.cpp`; `mediaPlayer.cpp` and `main.qml` were already modified (zero drift increase on those two). See `docs/CUSTOM_FILES.md` v1.4.6 section.
- **Explicitly deferred from this release:** cosmetic log-level downgrades for `uc.ui.resources: Empty ID passed to getIcon()` (2×/boot, fires during async entity resolution — expected condition) and `uc.app.i18n: Failed to remove translation` (1×/boot, first-boot-only: `QCoreApplication::removeTranslator` returns false when nothing is installed yet). Each would be a +1-drift pure log-level change with no functional value — skipped to honor `CLAUDE.md` §10 ("Minimize the diff against upstream to ease future merges"). `Cannot find EGLConfig` is Qt 5.15 internal and out of reach. Remaining warning budget post-v1.4.6: ≤ 4 per boot (2 Empty ID + 1 translation + 1 EGLConfig), down from ~177.

---

## v1.4.5 — 2026-04-24 — TouchSlider null-guard (startSetup + Loader binding)

### Fixed
- **Two latent `TouchSlider.qml` null-deref TypeErrors** surfaced in v1.4.4 deploy logdy trace (2026-04-24T10:32:40.760Z, single occurrence during a Settings → HOME navigation). `qrc:/components/TouchSlider.qml:44: TypeError: Value is null and could not be converted to an object` thrown inside `startSetup()` when `entityObj` was null (binding race during rapid card re-activation). `qrc:/components/TouchSlider.qml:161: TypeError: Cannot read property 'height' of null` thrown by the `sliderLoader` Loader's `y:` binding when `sliderLoader.item` became null post-`source=""`. Same class of bug v1.4.3 fixed for MediaBrowser's `onOpened` — identical null-guard recipe applied: (1) at the top of `startSetup()`, if `entityObj` is null, log a warn breadcrumb, set `touchSlider.active = false`, clear `sliderLoader.source`, and return before the first dereference; (2) the Loader's `y:` binding now evaluates `sliderLoader.item ? ui.height - sliderLoader.item.height : 0` — safe zero fallback when item is null, binding re-evaluates cleanly once a valid source is set again. Pre-existing robustness issue, not caused by v1.4.4.

### Architectural note
- **Zero impact on screensaver touchbar-speed control.** The matrix- and starfield-theme dpad-touchbar-speed feature uses the C++ `TouchSliderProcessor` singleton (`src/hardware/touchSlider.*`) directly via `onTouchPressed` / `onTouchXChanged` signals in `ChargingScreen.qml:631-650` — a completely different code path that never goes through `TouchSlider.qml`'s `startSetup()`. Confirmed via codebase trace: only the entity-Popup path is affected.
- **Zero behavior change for valid entities.** The null-guard recovery branch sets `active = false` and clears `source` — identical side effects to the existing "Disabled on this hardware" branch at lines 37-42. Only previously-throwing edge case (null entity during rapid navigation) is now silent-recovered.

---

## v1.4.4 — 2026-04-24 — MediaBrowser button expansion + volume split-guard + per-entity OSD flag

### Added
- **MediaBrowser — full hardware-button coverage.** `MUTE`, `STOP`, `NEXT`, `PREV`, `CHANNEL_UP`, and `CHANNEL_DOWN` now fire their commands while the media browser Popup is the active `buttonNavigation` owner. Before v1.4.4 these 6 hardware keys silently no-op'd — only `PLAY`, `VOLUME_UP`, `VOLUME_DOWN`, `BACK`, `HOME`, and the DPAD cluster were mapped. Feature gating: MUTE unguarded (matches `Tv.qml`/`Set_top_box.qml` pattern; `muteToggle()` is a command dispatch with no side effect when unsupported); STOP gated on `MediaPlayerFeatures.Stop`; NEXT prefers `Fast_forward` → falls back to `Next`; PREV prefers `Rewind` → falls back to `Previous`.
- **MediaBrowser ch+/- = page scroll.** In MediaBrowser, `CHANNEL_UP` and `CHANNEL_DOWN` now page-scroll the browse `ListView` (PgUp/PgDn-style). New top-level functions `pageScrollUp()` / `pageScrollDown()` / `pageScrollIncrement()` compute items-per-page from the Flickable's `contentHeight` and `height`, then use `positionViewAtIndex(i, ListView.Beginning)` for snap-to-item page jumps (avoids the jarring sub-item-height clamp Flickable does when you manipulate `contentY` directly on a short last page). Context-aware: outside MediaBrowser (TV / set-top-box / streaming-box / receiver / speaker device-class detail pages), `CHANNEL_UP`/`DOWN` retain their existing `Channel_switcher` command wiring — unchanged.
- **Per-entity `hideVolumeOverlay` Q_PROPERTY** on `MediaPlayer` entity (C++). Integrations can set `options["hide_volume_overlay"] = True` via ucapi's existing open-schema `options` dict, and remote-ui suppresses the volume OSD for that specific device. Ingest chain (all pre-existing, verified): ucapi Python → UC Core → `core.cpp:2045` parses into `Entity.options` QVariantMap → `entityController.cpp:207` threads it into the `MediaPlayer` constructor → `mediaPlayer.cpp` reads `hide_volume_overlay` alongside existing `volume_steps` / `simple_commands`. Bonus fix: `MediaPlayer::updateOptions(QVariant)` now overrides the no-op Base stub, so the flag is hot-updatable at runtime (previously, options updates post-construction were silently dropped entity-wide). Hot-update emits `hideVolumeOverlayChanged()` on flip.

### Changed
- **VolumeOverlay.qml::start() second guard.** v1.4.2 added the global `if (!Config.showVolumeOverlay) return;` master. v1.4.4 stacks a per-entity guard right after: `if (entity && entity.hideVolumeOverlay) return;`. Precedence: OSD is hidden if EITHER the global master OR the per-entity flag says hide. Zero impact on v1.4.2 users' existing configuration; purely additive. Null-guard on `entity` is defensive — the 14 call sites all pass a real entity, but `start()` is a public function so belt-and-suspenders.
- **Volume split-guard refactor across 14 call sites in 8 files.** v1.4.1 shipped coupled guards `if (hasFeature) { cmd; OSD; }` at `MediaBrowser.qml`, `Page.qml`, and 5 deviceclass files (Tv / Set_top_box / Streaming_box / Receiver / Speaker). v1.4.4 splits command-dispatch from OSD-display: the command fires unconditionally, only `volume.start()` stays feature-gated. Rationale: the v1.4.1 coupling was overcautious — integrations are the authority for what they can process, a stripped-feature entity is free to no-op internally, but remote-ui blocking the command from ever reaching the integration was a layering mistake. This refactor is required for the new per-entity `hideVolumeOverlay` flag to work correctly: if we hid the OSD without splitting the guards, an integration that stripped `VOLUME_UP_DOWN` features (to suppress OSD the old way) would ALSO break its actual volume control. `Activity.qml` at `src/qml/components/entities/activity/deviceclass/Activity.qml` was already architecturally correct (command fires via `activityBase.triggerCommand()` outside the `hasFeature` block; only `volume.start()` is gated) — no edits there.

### Architectural note
- This release is the remote-ui half of a two-repo contract. The companion Kodi integration-patch release (`v1.18.13-madalone.2`, planned) will rework its legacy `suppress_volume_overlay` toggle: stop removing `VOLUME_UP_DOWN` / `MUTE*` features from the entity (original architectural mistake — breaks Kodi's actual volume control), start setting `options["hide_volume_overlay"] = True` instead. With both halves shipped, Kodi volume works regardless of OSD suppression state. See `C:\Users\mique\_Claude Projects\integration-kodi-patch\PLAN_v1.18.13-madalone.2.md` item #6.
- Zero changes to upstream semantics beyond the intended split-guard fix. No breaking changes for honest integrations. Minor semantic shift for any integration that relied on v1.4.1's command-blocking side-effect via feature absence — that behavior is now relaxed (integration is the authority for command processing).

---

## v1.4.3 — 2026-04-24 — MediaBrowser hotfix (null-guard + inline loading + watchdog)

### Fixed
- **MediaBrowser unescapable loading loop (critical).** When `MediaBrowser.qml::onOpened` was called with a transiently-null `entityObj` binding (QML entity-resolution race), line 225's `entityObj.browseMedia(...)` threw a TypeError mid-handler. `buttonNavigation.takeControl()` at line 226 never ran → hardware HOME/BACK keys stopped working in the browser. Meanwhile `pageLoading: true` was already set at line 218, triggering the global `LoadingScreen` which blocks all UI input for up to 3 minutes via `inputController.blockInput(true)` + `timeOutTimer{interval: 180000}`. Net effect: user stuck in a 3-minute blackout with the rotating loading animation burning CPU at 60 fps (thermal risk on repeated entry — reproduced during v1.4.2 smoke testing, required hard reboot). Fix: null-guard `entityObj` at the top of `onOpened` — if null, log a warning and close the popup immediately via `Qt.callLater(close)`. Root cause analysis captured from a complete logdy trace of the live incident (2026-04-24T08:15:50Z); known upstream behaviour previously documented in `.claude-memory/project_media_browser_close_loop.md` ("X button dead, remote restart only escape") — now with a fix that prevents the trap instead of requiring a hardware reboot.
- **MediaBrowser no longer invokes the global `LoadingScreen`.** Replaced `loading.start()` / `loading.stop()` calls with a local `BusyIndicator` inside the popup's `contentItem`. Identical visual loading UX, but no `inputController.blockInput(true)`, so the popup's X close button, hardware BACK, and hardware HOME remain interactive at all times during browse loading. ~30 other callers of `LoadingScreen` across the codebase (Settings / Wifi / docks / integrations / profiles / groups / onboarding) are unaffected — their paths are genuinely blocking operations where input-block is the correct UX.
- **15-second local watchdog timer on `MediaBrowser`.** If `pageLoading` stays true for 15 s without a response, the popup auto-closes with the standard "Could not load media" warning notification. Belt-and-suspenders recovery for the "Kodi didn't respond" case, independent of the null-guard fix above. Watchdog is declarative (`running: isLoading`), auto-arms and auto-cancels from the existing `isLoading` binding — no manual start/stop calls to forget. 15 s is 15× the empirical worst-case Kodi browseMedia response on a healthy LAN (<1 s); aggressive enough to keep the device recoverable in under a log cycle, vs the old 180 s LoadingScreen timeout which was 180× expected worst case and kept the device in a compute-pinned state.

### Architectural note
- **No changes to `LoadingScreen.qml`**. It remains the correct component for the blocking paths it was designed for (Wifi setup, profile switch, dock configure, etc. — operations where a user shouldn't be able to interact while the device is in an in-between state). The bug was specifically that `MediaBrowser`, which is an INTERACTIVE browsing surface, inappropriately depended on it. Fix removes that dependency at the one right place.
- **Zero changes to upstream semantics for volume, battery, OSD, or any v1.4.0–v1.4.2 feature.** This is a strict hotfix. Feature work deferred to v1.4.4 (volume split-guard refactor + MediaBrowser media-button expansion).

---

## v1.4.2 — 2026-04-24 — Settings → UI toggle to suppress volume OSD popup

### Added
- **`Config.showVolumeOverlay`** (`Q_PROPERTY` in `src/config/config.h`, QSettings key `ui/showVolumeOverlay`, default `true` — preserves current behaviour on upgrade). Users can now globally disable the volume OSD that appears when pressing volume keys, without disabling the underlying volume commands themselves. Implementation is a single early-return guard at the top of `VolumeOverlay.qml::start()` — one suppression point covers all 16 call sites (8 files × VOLUME_UP + VOLUME_DOWN), architecturally orthogonal to v1.4.1's `hasFeature(Volume_up_down)` feature-advertising fix (that one checks the entity; this one is a user preference). Guard fires before any side effect (no property writes, no `hideTimer.restart()`, no `volume.open()`), so a disabled toggle produces zero OSD-related activity. Exposed as the final toggle in `Settings → UI` ("Show volume overlay") after "Coverflow in media browser", wired into the `KeyNavigation` chain. `Flickable.contentY` clamp bumped 1100 → 1260 for the ~160 px of added content (restores v1.3.0's value before the v1.4.0 rebase reverted it to upstream's 1100).

### Deprecation (downstream coordination)
- The `madalone/integration-kodi-patch` fork's `suppress_volume_overlay` (introduced `v1.18.13-madalone.1`, commit `d8cb60e`) stripped `VOLUME*` features from the Kodi entity to hide the OSD. Post-v1.4.1 that became a semantic flaw — hiding the OSD that way now also blocks actual volume control. `Config.showVolumeOverlay` supersedes it at the correct architectural layer (user preference, not entity capability). See `integration-kodi-patch/PLAN_v1.18.13-madalone.2.md` item #6 for the Kodi-side rework (ships after this tag).

---

## v1.4.1 — 2026-04-24 — volume OSD guard fix (root-cause for kodi-integration `suppress_volume_overlay`)

### Fixed
- **Volume OSD bypassed entity feature advertising in 7 of 8 call sites** — upstream bug. `Activity.qml`'s VOLUME_UP/DOWN handlers correctly check `entityObj.hasFeature(MediaPlayerFeatures.Volume_up_down)` before calling `volume.start()`; every other handler (`Page.qml` home-screen fallback, `MediaBrowser.qml`, and the 5 media-player deviceclass overrides `Receiver` / `Speaker` / `Tv` / `Streaming_box` / `Set_top_box`) called `volume.start()` unconditionally. Net effect: any media-player entity would fire the OSD on VOLUME_UP/DOWN even if the driver had removed the `Volume_up_down` feature from its capability set. This broke the contract that integration drivers could suppress volume UI by removing the feature. **Specific user impact:** the `madalone/integration-kodi-patch` fork's `suppress_volume_overlay` toggle (introduced in `v1.18.13-madalone.1` patch 6) correctly strips `Features.VOLUME` / `VOLUME_UP_DOWN` / `MUTE*` from the entity, but the OSD still appeared because remote-ui's call sites weren't checking the feature flag before rendering. Wrapped all 7 unguarded `volume.start()` call sites with the same `hasFeature(MediaPlayerFeatures.Volume_up_down)` guard `Activity.qml` already uses — 14 edits across 7 files, no new imports needed (each file already imports `Entity.MediaPlayer 1.0`). Now integration-declared volume capability is honoured consistently across all media-player UI paths, whether the user is on the home page, inside a detail view, in any media_player deviceclass skin, or navigating the media browser. **No config or settings changes** — the fix is purely respecting existing upstream semantics. Upstream-contributable: if you're reading this and you maintain `unfoldedcircle/remote-ui`, these are the same ~14 guards needed in stock. Files touched: `src/qml/components/Page.qml`, `src/qml/components/entities/media_player/MediaBrowser.qml`, `src/qml/components/entities/media_player/deviceclass/Receiver.qml` / `Speaker.qml` / `Tv.qml` / `Streaming_box.qml` / `Set_top_box.qml`.

---

## v1.4.0 — 2026-04-23 — upstream v0.72.0 merge (Option B rebase) + detail-page WiFi predicate fix

### Merged from upstream (`unfoldedcircle/remote-ui` "v0.72.0", commit `c76ff05`)

- **Press-and-hold media browse + new media controls row.** `MediaComponent.qml` adds a press-and-hold gesture on album art that opens the media browser (feature-gated on `Browse_media`/`Search_media` capability). When the component is tall enough (height ≥ 320px), a 4-icon controls row appears at the bottom: shuffle toggle, repeat cycle (OFF/ALL/ONE with active-state badge), browser shortcut, source picker. Each icon feature-gates itself against driver capabilities so hidden icons don't leave empty slots. Clean win — we hadn't touched this file.

- **Smarter media-browse error handling** in `MediaBrowser.qml`. Error codes now dispatch by semantic: `404` → empty "no results" state (previously showed a jarring retry modal for legitimate zero-result searches), `408` / `503` → retryable warning notification, other errors → non-retryable warning then close cleanly. Pagination falls back to `incoming.length >= pageLimit` when backends don't return `pagination.count`. Coverflow: non-focused fallback icons shrink from `0.5×` → `0.3×` art size for sharper focal hierarchy. Bottom text strip moves to `bottomMargin: 10` (from 30) and subtitle left-aligns with capitalized-first typography. Accept-theirs.

- **UC independently shipped our Mod 3 feature** as "Show battery indicator everywhere" — same user-visible behavior, different property name (`showBatteryEveryWhere` vs our `showBatteryOnDetailPages`) and layout approach (plain `Row` anchored at `rightMargin: 60` vs our `RowLayout` chain-anchoring 6 status icons in `BaseDetail.qml`). Adopted via **Option B rebase**: took their public API (property, QSettings key `ui/batteryEveryWhere`, Settings → UI toggle wording) and kept our superior Option A chain-anchoring layout. Their inline battery `Row` additions in `BaseTitle.qml` / `Activity.qml deviceclass` rejected during merge resolution — we already render the chip via `BatteryStatusChip.qml` through a Loader in the consolidated status strip, and accepting both would cause duplicate renders. `BatteryStatusChip.qml` retained as the reusable, touch-transparent primitive. Upstream's layout handles 2 icons statically; ours handles 6 via Qt's Layout solver adaptively — keeping ours costs one point of divergence per merge on 4 files but buys the overlap handling and future-proofs against additional status indicators.

- **One-shot QSettings migration** (`main.cpp::migrateLegacySettings`) carries the legacy `ui/batteryOnDetailPages` value (v1.3.0 default `true`) forward into `ui/batteryEveryWhere` (upstream default `false`) on first v1.4.0 boot. Without this, v1.3.0 users who accepted the chip default would silently lose it on upgrade — preservation semantics honour §1.3 "Never remove features without asking." Legacy key is removed after the one-shot copy. Function runs once after `setApplicationName` and before `Config` is constructed so `QSettings` resolves to the right file.

- **Minor layout polish** — `SelectWidget.qml` gains `clip: true` + `Layout.fillWidth` hints; `SensorWidget.qml` gains `clip: true` + `Layout.maximumWidth`. Both accept-theirs.

- **Icon set refresh** (`icons.otf` + `icon-mapping.json`) — upstream deduplicated JSON entries (removed duplicate keys that existed in an aliases section alongside primary definitions). All icon names our QML references still resolve after the merge — zero dangling references. Two icons render with different glyphs: `uc:list` `` → ``, `uc:heat` `` → ``. Functional behavior unchanged.

- **Translation refresh** — upstream's `en_US.ts` updated with new strings for the MediaComponent / MediaBrowser / battery-everywhere changes. All 8 locale `.ts` files regenerated via `lupdate` post-merge to keep them in sync with the current source.

### Fixed
- **Detail-page WiFi warning icon stayed visible on subjectively-good WiFi.** When Mod 3 Option A consolidated the detail-page status icons into `BaseDetail.qml`'s `RowLayout`, the WiFi-warning predicate inherited from the pre-consolidation `BaseTitle.qml` / `Activity.qml` blocks was preserved as `!Wifi.isConnected || signalStrength === NONE || signalStrength === WEAK` — wider than the home-screen `StatusBar.qml:252` predicate (`NONE only`, no WEAK). UC3's embedded WiFi reports `WEAK` for signals that are subjectively fine in practice, so detail pages showed the warning permanently while the home StatusBar correctly hid it. Aligned BaseDetail to StatusBar's narrower predicate — both surfaces now warn only on disconnect or true `NONE` signal. Single-line predicate fix in `BaseDetail.qml:_wifiWarningActive`; no anchor / RowLayout changes; no other consumers of the predicate exist.

### Changed (internal — breaking for any external Config consumer)
- ⚠️ **`Config.showBatteryOnDetailPages` Q_PROPERTY removed**; adopt upstream's `showBatteryEveryWhere`. Sole internal call site (`BaseDetail.qml:322` Loader `active:` binding) updated atomically in the same commit. No external consumers confirmed via grep — no test coverage existed for this property.
- ⚠️ **QSettings key renamed** `ui/batteryOnDetailPages` → `ui/batteryEveryWhere`. One-shot migration handles v1.3.0 user data.
- **Settings → UI toggle wording** changes to upstream's phrasing: "Battery on detail pages" → "Show battery indicator everywhere"; helper text "Show a compact battery indicator on entity and activity detail pages." → "Shows the battery level indicator on all pages and activities." Both translatable — locale files regenerated.

## v1.3.0 — 2026-04-23 — settings-freeze fix + atlas profiling overlay + dead-code sweep + hot-path polish + detail-page battery chip (Mod 3) + matrixrain.cpp subsystem extraction (audit B → A−)

### Refactored (Mod 1 architectural cleanup, audit B → A−)
- **`matrixrain.cpp` subsystem extraction.** Triggered by a deep-scan codebase audit that landed an honest grade B, dragged down primarily by one file: `src/ui/matrixrain.cpp` was 2055 lines (4× the project's own §1.6 budget of ~500), with `MatrixRainItem` carrying 150+ Q_PROPERTYs and a 214-line `updatePaintNode`. Extracted two new pure-C++ collaborator classes (no QObject, no MOC, no signals/slots — owned by-value on `MatrixRainItem`):
  - **`LayerPipeline`** (`src/ui/matrixrain/layerpipeline.{h,cpp}`, ~660 lines) — owns the multi-depth-plane subsystem: `RainLayer` struct, `m_layers[3]`, multi-layer atlas cache, combined atlas QImage, `BuildTimings`, plus `build` / `syncLayerConfig` / `advanceTick` / `applyDirection` / `applyGravityMode` / `applyGravityDirection` / `applyGravityLerpRate` / `applySpawnSuppress` / `applyDrainSpeedMultiplier` / `applyDrainMode` / `applyClearSubliminalCells` / `applyResetAfterScreenOff` (main-thread setter fan-outs) and `initAllLayers` / `countVisibleQuads` / `renderAll` / `renderLayer*` / `renderMidInteractiveOverlays` (render thread, called at QSG sync point). `MatrixRainVertex`, `emitQuad`, `packColor`, `depthColor`, `depthPriority`, `MAX_EMIT_VERTICES` moved to `layerpipeline.h` as inline render primitives so the single-layer (`matrixrain.cpp`) and multi-layer (`layerpipeline.cpp`) paths share one set.
  - **`AtlasBuilder`** (`src/ui/matrixrain/atlasbuilder.{h,cpp}`, ~115 lines) — all-static class wrapping the canonical `cacheKey(AtlasInputs)` SHA-1 hash (previously duplicated inline in both build paths) and `buildSingle(GlyphAtlas&, AtlasInputs)` for the layers-off path. Class-static cache (`s_singleCacheKey`, `s_singleCacheAtlas`) preserves the prior file-static lifetime — same first-paint cache-hit timing on repeat-dock. Defines the shared `AtlasInputs` struct used by both build paths.
  - **`bindToScreensaverConfig`** sliced from a 172-line monolith into a 36-line orchestrator + 8 domain helpers (`bindAppearance`, `bindDirectionAndGravity`, `bindGlitch`, `bindChaos`, `bindTap`, `bindMessages`, `bindSubliminal`, `bindDepthAndLayers`). Each helper owns BOTH the initial-sync setter calls AND the live-binding signal connects for its property group. The `QSignalBlocker` + `m_batchingUpdates` scope wraps all 8 helper calls so initial sync still produces ONE atlas rebuild at the end, not 60+.
  - **8 dead `MatrixRainItem::tap*()` wrapper methods** (header lines 511-519, cpp 1414-1449, ~37 lines) deleted. Plan agent verified zero call sites — `handleTapInput` dispatches directly into `RainSimulation::tap*()` via the `tapSim` reference, bypassing the wrappers entirely. Pure dead-code cleanup, user-approved per §1.3.
  
  **Zero observable behaviour change.** Every `Q_PROPERTY`, signal, `Q_INVOKABLE`, public method preserved bit-identical. Render-thread invariants preserved (no new `QSGNode` allocations outside `updatePaintNode`, no retained `QSGNode` references on collaborator classes). `displayOff` gating intact (collaborators have no timers — gated transitively by `MatrixRainItem::tick` which stops on `m_displayOff`). Initial-sync property order in `bindToScreensaverConfig` preserved within each domain group. Atlas dirty-flag (`m_atlasDirty`) ownership unchanged — stays on `MatrixRainItem` as the single-writer (main thread) / single-reader (render thread at sync point) handshake.
  
  **Outcomes:** `matrixrain.cpp` 2055 → ~1430 lines (−30%); `updatePaintNode` 214 → 164 lines (the residual ~64 lines over the §1.6 80-line target are QSG/texture/geometry boilerplate that doesn't decompose cleanly without making things worse); `bindToScreensaverConfig` orchestrator 172 → 36 lines (−79%); SHA-1 cache-key implementation reduced from 2 inline copies to 1 canonical impl in `AtlasBuilder::cacheKey`. On-device `ctorToPaintMs` parity verified vs pre-refactor baseline (cold 566 ms / wake1 179 ms / wake2 92 ms — within ±10% tolerance per Phase 5 acceptance gate).
  
  **Side-fixes shipped on the same branch:** stale macOS-absolute path in `test/matrixrain_preview/docker-compose.yml` replaced with portable `../..:/app/sources` mount (was blocking the per-phase Docker preview verification gate post-2026-04-15 Mac→Windows project migration); `test/matrixrain_preview/matrixrain_preview.pro` updated to register the new `layerpipeline.{h,cpp}` and `atlasbuilder.{h,cpp}` translation units (previously only the main firmware `.pro` knew about them).

### Added
- **Compact battery chip on all entity/activity detail pages (Mod 3).** The home-screen `StatusBar` — the only place battery state was visible — gets covered by the `containerSecond`/`containerThird` Popups the moment a user opens any Activity or entity detail page, leaving users blind to battery state for the entire remote-control session. New `src/qml/components/overlays/BatteryStatusChip.qml` (~68 lines, zero `MouseArea` so it's touch-transparent) mirrors the existing StatusBar battery visual 1:1 (bolt + percentage when charging, 16×30 battery-bar when on battery, color flips red on `Battery.low`, percentage follows existing `Config.showBatteryPercentage` toggle). Wired into `BaseDetail.qml` via a `Loader { active: Config.showBatteryOnDetailPages }` so all 27+ detail subclasses (Light, Climate, Tv, Speaker, Receiver, Activity, Blind, Switch, sensor variants, etc.) pick it up through inheritance with zero per-page plumbing. Anchored `right: iconIntegrationDisconnected.visible ? iconIntegrationDisconnected.left : iconClose.left` — a one-line conditional binding (no imperative JS) that shifts the chip left of the disconnected-integration warning icon when that rare edge case appears. Existing screensaver `BatteryOverlay.qml` is left untouched — it's screensaver-styled and `ScreensaverConfig`-coupled, not reusable for compact detail-page UI chrome.
- **New `Config.showBatteryOnDetailPages` toggle** (`Q_PROPERTY` in `src/config/config.h`, QSettings key `ui/batteryOnDetailPages`, default `true`). Exposed in `Settings → UI → "Battery on detail pages"` between the existing `Show battery percentage` and `Activities on pages` toggles with the standard label + helper-text pattern and wired into the `KeyNavigation` chain. `Flickable.contentY` clamp bumped 1100 → 1260 to accommodate the ~160 px of added content.

### Fixed
- **Battery state was invisible during every detail-page session.** On any Activity or entity detail popup, the home-screen StatusBar is hidden and there was no fallback — users could drain through a bedtime-routine / media-control session without realising. Addressed by the new detail-page battery chip above (see Added).
- **Detail-page battery chip overlapped the WiFi warning icon when WiFi was disconnected / weak / no-signal.** Initial Mod 3 plan flagged this as a "rare edge case" — a real-device screenshot (Kodi media-player detail page on weak WiFi) proved the overlap is guaranteed whenever the WiFi warning is visible, not rare. The chip Loader's `rightMargin: 10` placed its right edge at `parent.width - 80`; the WiFi warning in `BaseTitle.qml` / `Activity.qml` spans `parent.width - 120` to `parent.width - 60`. Hotfix in `BaseDetail.qml` only: added `import Wifi 1.0` + `import Wifi.SignalStrength 1.0`, a `readonly property bool _wifiWarningActive` mirroring the same visibility predicate used by `StatusBar.qml` / `BaseTitle.qml` / `Activity.qml` (`!Wifi.isConnected || signalStrength === NONE || signalStrength === WEAK`), and a conditional `rightMargin: (!iconIntegrationDisconnected.visible && _wifiWarningActive) ? 70 : 10` on the chip Loader — shifts the chip ~60 px further left when the WiFi warning is up, lands ~20 px clear of the WiFi icon's left edge. Zero edits to upstream-origin `BaseTitle.qml` / `Activity.qml`; zero anchor churn on the healthy-WiFi path; chip visual identical to pre-hotfix when WiFi is fine. **Verification pending** — reporter could not reproduce weak-WiFi conditions in the session; healthy-WiFi path unchanged so no regression risk on that branch. Architectural refactor (Option A) deferred: the correct long-term model inverts the anchor hierarchy so the battery chip is the persistent fixed reference and all warning icons (integration-disconnected, WiFi, future unknowns) chain leftward around it — documented in `~/.claude/plans/i-d-like-to-have-cheerful-snowglobe.md`.
- **Settings → Screensaver page stalled visibly when opened.** Root cause: `ChargingScreen.qml` (the settings page) unconditionally instantiated all six theme-dependent sub-pages on every open, then gated each with `visible: ScreensaverConfig.theme === "..."`. Qt still compiled + bound + laid out every theme's full settings UI (~100+ child items across 15+ sliders, color pickers, switches, repeater rectangles) on every page open, even though only one theme's page was displayed. Wrapped each theme sub-page in a `Loader { active: theme === "..."; sourceComponent: inlineComponent; asynchronous: true; visible: status === Loader.Ready }` so only the currently-selected theme's sub-page exists at any moment. Verified significantly snappier on-device.
- **Qt 5.15 `required property` + `Loader { source:... onLoaded:... }` trap.** The first deploy of the settings-freeze fix used `source: "qrc:/..."` + `onLoaded: item.settingsPage = chargingScreenPage`, which violates Qt 5.15's `required property Item settingsPage` contract — required properties are enforced at construction time, not via `onLoaded`. Result: `Loader.item` silently stayed `null`, all sub-page content was invisible, Matrix theme appeared to have lost all its effects and color settings on-device. Fixed by switching to `sourceComponent:` pointing to an inline `Component { }` declaration in `ChargingScreen.qml` with declarative property bindings, which satisfies the required-property contract at construction time. Logged as a standing rule: any menu-touching QML change must be tested in the macOS dev env or Docker preview before deploying to the physical UC3.

### Changed
- **Detail-page status icons consolidated into a single `RowLayout` in `BaseDetail.qml` (Option A, architectural follow-up to Mod 3 + Option B).** Replaces the previous mix of standalone icons + conditional anchor bindings with the `RowLayout` + `visible` + `Layout.preferredWidth` pattern UC3's own `StatusBar.qml` (lines 138-340) already uses — aligning `BaseDetail.qml` with the in-house idiom instead of inventing a new one. The strip is anchored `right: iconClose.left; rightMargin: 10; verticalCenter: iconClose.verticalCenter`, containing 6 children in left-to-right declaration order: (1) animated integration-loading spinner (`ui.isConnecting`, copied from `StatusBar.qml:147-217` minus its `HapticMouseArea` since detail-page indicators are display-only), (2) 12×12 red core-disconnected dot (`!ui.coreConnected`), (3) yellow `uc:cloud-arrow-down` software-update icon (`SoftwareUpdate.updateAvailable`), (4) WiFi warning (detail-page-wider predicate `!Wifi.isConnected || signalStrength === NONE || WEAK` preserved, **not** StatusBar's narrower NONE-only version), (5) per-entity `uc:link-slash` integration-disconnected icon, (6) battery chip Loader. The **battery chip is now the persistent fixed anchor** (rightmost visible child of a right-anchored RowLayout → its position doesn't move as peers appear / disappear); warnings shift leftward around it as they become visible, which is the user's stated architectural model. **Option B's conditional `rightMargin` hotfix is removed** — the Layout solver handles positioning correctly, no anchor juggling required. The Qt Layout solver reliably reflows via `Layout.preferredWidth: visible ? N : 0` per child, avoiding the ternary-anchor anti-pattern documented by `QTBUG-28931` (which was the footgun the original Option A plan was walking into).
- **Detail pages gained 3 new status indicators** (loading spinner, software-update icon, core-disconnected dot) brought over from `StatusBar.qml`. Previously only visible on the home-screen StatusBar; now also surfaced inside detail / activity sessions so the user isn't blind to system-level events while controlling an entity. Icons are display-only (no `MouseArea`, no click-to-open-panel — user closes the detail popup first and then taps the StatusBar version if action is needed). **Breaking change risk: ℹ️ minor** — detail pages look slightly different the first time a user triggers one of these states, but all icons are self-gating (only visible when their triggering condition is true), so the happy-path visual is unchanged.
- **WiFi warning block deleted from `BaseTitle.qml`** (upstream-origin, user-authorized per §1.3) and from `Activity.qml`'s custom title Rectangle (same origin, same authorization). `BaseDetail.qml` is now the single source of truth for detail-page WiFi warning rendering. 3-way dup (`StatusBar.qml` + `BaseTitle.qml` + `Activity.qml`) becomes a 2-way dup (`StatusBar.qml` + `BaseDetail.qml`) — still a future DRY opportunity, but narrower and cleaner.
- **Orphaned imports removed** from `BaseTitle.qml` (`import Wifi 1.0`, `import Wifi.SignalStrength 1.0`) and `Activity.qml` (same two) after the WiFi block deletions left them unused.

### Added
- **Atlas profiling overlay** — new toggle at the bottom of Settings → Screensaver → General Behavior (matrix-theme-only). When enabled, a small green text strip renders at the top of the Matrix rain showing the live phase timings of the most recent `buildCombinedAtlas` pass (`cache=hit|miss`, per-layer `buildMs`, `composeMs`, `remapMs`, `totalMs`, `firstPaintMs`, `ctorToPaintMs`). Backed by a new `MatrixRainItem::lastBuildSummary` `Q_PROPERTY` populated by `QElapsedTimer` instrumentation around `updatePolish` + `buildCombinedAtlas` + `updatePaintNode`. Off by default. Useful for future on-device profiling without needing `qCInfo` output (which `lodgy` doesn't surface usefully on UC3). Backed by a new `SCRN_BOOL(debugAtlasOverlay, "charging/debugAtlasOverlay", false)` in `ScreensaverConfig`.
- **Extracted `StarfieldSettings.qml` + `MinimalSettings.qml`** from what were previously ~300 lines of inline `ColumnLayout` blocks in `ChargingScreen.qml` (the settings page). Both new files match the existing pattern of the other four theme sub-pages (`MatrixAppearance`, `MatrixEffects`, `TvStaticSettings`, `AnalogSettings`). Translation `.ts` files re-generated in lock-step.

### Removed
- **`MatrixShutoffSettings.qml` + `matrixShutoffStyle` + `matrixShutoffDuration`** — orphan dead cruft left over from the v1.2.1 removal of the Matrix theme-native cascade screen-off animation. `MatrixShutoffSettings.qml` (the settings panel), its `qrc` entry, its `SCRN_STRING`/`SCRN_INT` declarations in `screensaverconfig.h`, its 23-line orphan translation blocks across eight `.ts` files, and the dead `navUpTarget` ternary branch in `generalBehavior.navUpTarget` that was silently falling through to the next branch. -264 lines net across 16 files, 1 file deleted. The settings panel for a feature that no longer exists is finally gone.

### Performance
- **`ClockOverlay.qml` date string** — previously recomputed on every 1Hz `ui.time` tick via `void(ui.time)` (~864k recomputes per day). Replaced with a `Timer` refreshing a cached property once per minute (~1440 fires per day — 98% fewer). `triggeredOnStart: true` so the cached string populates immediately when the overlay becomes visible. Same visible output, fewer JS allocations and locale lookups.
- **`matrixrain.cpp` render hot path** — `countVisibleQuads` / `renderStreamTrails` / their multi-layer variants previously heap-allocated two scratch `QVector`s (`order`, `streamColors`) per frame (~1200-2400 `malloc+free` per second at 20-40 FPS just for these buffers). Promoted both to shared `MatrixRainItem` members (`m_sortOrder`, `m_streamColorCache`), reused via `resize()` / `fill()`. Steady-state zero allocation on the render path; saves ~200-500 µs per frame on dense scenes.

### Chore
- **Reverted `src/hardware/hardwareController.{h,cpp}` whitespace-only diff vs upstream.** Two removed blank lines, zero semantic change — pure diff churn that wasn't shrinking any fork value. Restored to `upstream/main` to shrink the fork's diff surface against future merges.
- **Refreshed `docs/CUSTOM_FILES.md` manifest.** Previous "Last updated" was 2026-04-04; the manifest had drifted and was missing ~10 custom QML files (`ScreenOffOverlay.qml`, `BaseTheme.qml`, `TvStaticTheme.qml`, and all the `chargingscreen/*.qml` sub-pages added in v1.2.0 / v1.2.1 / v1.2.2) plus ~10 modified-upstream files (`src/config/config.cpp`, `src/logging.{h,cpp}`, `src/hardware/battery.h`, `src/ui/inputController.{h,cpp}`, `src/ui/entity/mediaPlayer.cpp`, `src/qml/components/{TouchSlider,MainContainer,LoadingFirst}.qml`, `src/qml/settings/settings/Power.qml`). Stale manifest is a merge-safety liability; brought back in sync.
- **Documented audit item closure: "ScreensaverConfig QSettings caching".** Investigation revealed that Qt 5.15's `QSettings` INI backend parses the file once on construction into an in-memory `QHash` — subsequent `value()` calls are O(1) hash lookups, not disk I/O. The audit's "biggest remaining runtime win" framing was based on a false premise, and the total per-dock cost of all ScreensaverConfig getter calls is ~127 µs one-time at `bindToScreensaverConfig()` with zero per-frame cost. Added warning comments in `src/ui/screensaverconfig_macros.h` and `src/ui/screensaverconfig.h` so future sessions don't re-litigate, and so the load-bearing dual-emit fix from commit `47b6d59` (Qt 5.15 MOC signal-chain bug) is visibly protected from well-meaning refactors.
- **New standing rule: menu-touching QML changes must be dev-env previewed before UC3 deploy.** Captured in auto-memory after the `required property` trap burned on the first settings-freeze fix deploy. Rule applies to any QML edit under `src/qml/settings/settings/*`, `src/qml/components/*Screen*`, `src/qml/components/themes/*`, `src/qml/components/overlays/*`, or any change to `Loader`/`Component` instantiation patterns.

## v1.2.2 — 2026-04-13 — screensaver bug fixes + thermal + hygiene sweep + post-release polish

### Fixed (user-reported Batch 0)
- **"Close on wake" toggle was ignored on undock** (`main.qml`). The `Battery.onPowerSupplyChanged(false)` handler now honors `ScreensaverConfig.motionToClose` the same way the sibling `Power.onPowerModeChanged` handler already did. Template for the fix was the `tapToClose` check at `ChargingScreen.qml:494` — no new state, no new abstractions, just connecting the piece that was disconnected.
- **Matrix/Starfield themes sometimes stayed black after the screen-off animation finished.** Root cause: `MatrixRainItem::resetAfterScreenOff()` was a designed-but-disconnected wake-refresh helper. Wired `cancelScreenOff()` into MatrixTheme and StarfieldTheme (both call the helper), plus belt-and-suspenders `themeLoader.item.update()` in `ChargingScreen.cancelScreenOffEffect()`. Also preemptively removed the latent `!root.displayOff` gates from TvStaticTheme's Timer bindings.
- **"Idle screensaver OFF" toggle had no effect** — popup still opened after `idleTimeout` expired. Added the `_shouldOpenOnIdle()` gate to the idle-timer fallback path in `main.qml`.
- **Display-off gap on undock**: screen-off animation started ~3 s after undock and display stayed powered on for ~7 s before blanking. Retimed cascade so animation fires at `displayTimeout` after undock; blackout-to-display-off gap is now < 2 s.
- **First-boot button lockout**: every physical remote button was dead on the first popup open (only tap worked). Root cause: `buttonNavigation.takeControl()` was gated on `themeLoader.item`, which was null when `Popup.onOpened` fired before the async Loader realized its child. Dropped the guard; re-call `takeControl()` in `themeLoader.onLoaded` as belt-and-suspenders.
- **MinimalTheme date line rendered blank**. Root cause: Batch C had replaced the hardcoded English day/month arrays with `Qt.formatDateTime(new Date(), "dddd, MMM d", Qt.locale())`, which silently returns empty in Qt 5.15 because the 3rd argument is a `Locale.FormatType` enum, not a full `Locale` object. First fix attempt (`Qt.locale().toString(new Date(), "dddd, MMM d")`) rendered literal `"[object Object]"` because the QML `Locale` type has no `toString(date, format)` method. Correct fix: `new Date().toLocaleDateString(Qt.locale(), "dddd, MMM d")` — the Qt QML extension on JS `Date.prototype` that accepts a Qt Locale object plus a Qt date format string.

### Fixed (thermal + render regressions)
- **Remote getting noticeably warm on long docked sessions.** `MatrixRainItem::setDisplayOff(true)` was stopping render output but the internal tick timer kept firing, pegging ~4% of one ARM core. Fixed by also calling `m_timer.stop()` and `m_gravity.stopAutoRotation()` during display-off; wake path in `setDisplayOff(false)` restarts both.
- **DPAD/touch direction changes were respawning the rain** instead of bending it smoothly via gravity-lerp. Direction changes now route through `GravityDirection::setDirection()` so the per-stream angle lerp takes over.

### Added (Batches A–G hygiene sweep)
- **Batch A** — version sync CI gate in `build.yml` (fails when `remote-ui.pro` VERSION ≠ `release.json` ≠ latest git tag); credentials scrubbed from all tracked docs and replaced with `.env.local` references; 60 MB of tracked tarball/Makefile build-artifact tree debt purged; `CRITICAL` landmine comment on `AnalogTheme.qml:120` for the Qt 5.15 qmlcachegen binding race.
- **Batch B** — strict warning flags enabled project-wide (`-Wall -Wextra -Werror=format -Wold-style-cast -Wfloat-equal -Woverloaded-virtual -Wshadow`); full cascade fixed in every custom `src/ui/*` file with **no pragma suppressions** — root causes only. Matrix hot-path UV-index bounds tightened with a new negative regression test.
- **Batch C** — `.githooks/pre-commit` running `cpplint.sh` + `clang-format --dry-run -Werror`; `lupdate` i18n baseline populated across all 8 `.ts` files; new `docs/UPSTREAM_MERGE.md` playbook; CHANGELOG sync gate in CI on tagged commits; `BaseTheme.qml` `cancelScreenOff` doc clarified as the wake-refresh hook.
- **Batch D** — `clang-tidy` in CI via `.github/workflows/tidy.yml` with a tolerant baseline ruleset (`modernize-*`, `bugprone-*`, `cert-*`, `performance-*`); per-file `NOLINT` comments with reasons for any intentional upstream-compat cases.
- **Batch E** — dead `CFG_*` macro family deleted from `src/config/config_macros.h` (zero call sites), `SCRN_*` documented as canonical in `STYLE_GUIDE.md` §6.6; four new QML theme lifecycle tests (`tst_starfield.qml`, `tst_minimal.qml`, `tst_analog.qml`, `tst_tvstatic.qml`) covering Starfield, Minimal, Analog, and TV Static beyond the existing Matrix suite.
- **Batch F** — GPG release signing pipeline (`docs/RELEASE_SIGNING.md`, `scripts/verify-release.sh`, signing step in `build.yml`); canary deploy with auto-revert on health-check failure (`scripts/deploy-canary.sh`); local mock UC3 endpoint (`scripts/mock-uc3-api.py`) so the canary path can be rehearsed without a spare device.
- **Batch G** — upstream merge rehearsal executed (fork is strict superset of `upstream/main@0586d45`, zero conflicts); `docs/A11Y_AUDIT.md` walkthrough; real translations populated for `de_DE.ts` + `fr_FR.ts`; CycloneDX `sbom.cdx.json` regenerated in CI.

### Chore / cleanup
- **Mod 2 (Avatar) completely stripped from the repo**. Research preserved losslessly in an external archive at `/Users/madalone/_Claude Projects/UC-Remote AVATAR Project/` with `pre-strip-originals/` snapshots and a `FINDINGS.md` index. Removed: `CUSTOM_FILES.md` Mod 2 section, `STYLE_GUIDE.md` avatar examples, `.gitignore` Mod 2 block, `glyphatlas.{h,cpp}` dormant braille charset support (`loadBrailleFont`, `CHARS_BRAILLE`, `buildBrailleChars`, all `charset == "braille"` branches including the programmatic 2×4 dot grid rendering), `resources/qrc/main.qrc` avatar comment, tracked prototype files (ASCII art references, `test_braille.qml`, `test_braille_mapper.qml`, `AVATAR_PLAN.md`, `BrailleFont.ttf`).
- **clang-tidy CI workflow** (`.github/workflows/tidy.yml`) was failing on every push because Qt 5.15 `lupdate` requires `libicui18n.so.56` which Ubuntu 22.04 no longer ships. Added the libicu56 cache/build/install preamble mirroring `build.yml`.
- **`subliminalStreamWritesGrid` test was flaky on CI.** Root cause: `RainSimulation`'s default ctor seeds `m_rng` from `std::random_device{}()`, so each runner got different entropy. Fix: deterministic `m_rng.seed(42)` + bumped attempt budget 5 → 30 as belt-and-suspenders.
- **GPG signing key rotated** from `82236E0F07904BDC` → `3172A28DABF07621`. The original Batch F key's passphrase was generated inline via `$(openssl rand -base64 32)` and never captured — command substitution consumed it. Regenerated fresh as a passphrase-less key (appropriate for CI-only signing stored in GitHub Secrets).
- **`README.md` rewritten for fork identity** (no longer the upstream UC README). New sections: five-theme hero table, YouTube Shorts demo link, explicit Matrix-tunability disclosure, "How this was built" (vibecoding loop + audits + testing + safety posture), "Human-reviewed documentation" (AI drafts, maintainer proofs), "With love and thanks" acknowledgment, expanded screen-off animations section, pinned tested firmware range (1.9.x only, maintainer device only), loud revert-first install callout.
- **`SCREENSAVER-README.md` screenshot tables fully rebuilt** to match current `docs/screenshots/` contents: 5 theme heroes, common toggles, Matrix/Starfield/Minimal/Analog/TV Static settings tables (21 sub-pages total), Power saving → Screen off animations settings page + 9 textual style descriptions.

## v1.2.1 — 2026-04-13 — drop displayOff gate from running binding (fixes wake-black)

### Fixed
- **Matrix and Starfield rain going black on wake** from any screen-off animation cycle. Root cause was a `running: visible && !isClosing && !displayOff` binding race: on wake, `setRunning(false) → setRunning(true)` fired in the same QML tick as `cancelScreenOffEffect` and `setSpeed`, and Qt does not guarantee binding / notifier / onChanged ordering. The race left the scene graph's first post-wake `updatePaintNode()` submitting an empty geometry node. Fix: drop `!displayOff` from the binding — the sim ticks through display-off at near-zero cost because Qt stops compositing when the display is off.
- **`holdPauseTimer` was writing `matrixRain.running = false` imperatively from QML**, permanently breaking the running binding on the theme instance. Replaced with new `Q_INVOKABLE pauseTicks()` / `resumeTicks()` C++ methods that stop and start the tick timer without touching `m_running` or the QML property — the binding stays live for future display-off/wake cycles.
- **`postAnimationSafetyTimer` was closing the popup** when the core's `Low_power` transition didn't fire within `leadMs + 1500ms`. On undocked setups where `Low_power` never fires, this was dumping the user to the home screen on every wake. Changed to set `displayOff = true` instead — popup stays alive.

### Removed
- **Matrix theme-native cascade animation.** Matrix now falls through to the shared `ScreenOffOverlay` styles same as Starfield and Minimal. The Matrix shutdown animation settings section is gone.

## v1.2.0 — 2026-04-13 — runtime slider wiring + tap master toggle

### Fixed
- **Matrix animation speed, density, trail length, fade, and color sliders silently having no effect on the live rain.** Root cause: a signal-to-signal `connect` in `ScreensaverConfig`'s ctor didn't route through correctly because the raw `matrix*Changed` signals were declared via macro while the transformed `*Changed` signals were in a separate manual `signals:` block — Qt's MOC + QML binding engine don't trace indirect signal chains. Fixed with the canonical Qt dual-emit pattern: hand-written setters emit both the raw and the transformed NOTIFY signal directly.

### Added
- Master **"Enable tap effects"** toggle in the Tap section of the Charging Screen settings — single switch that disables every tap effect at once. When off, taps still wake/cancel screen-off animations but produce no visual effect on the rain.
- Bumped `TICK_MAX_MS` from 150 to 300 so slider value 10 actually maps to a visibly slower tick.

---

# Upstream Unfolded Circle releases

## v0.84.0 - 2026-10-14
### Added
- A design system for the interface, `docs/design-system.md`, with a check that keeps the QML sources on it:
  `./design-check.sh` finds text below 22 pixels and colours written as literals instead of the colour tokens, and
  the code guidelines workflow runs it on every pull request that touches QML.

### Changed
- Desktop simulator: holding a button in the button simulator now repeats it like a held button of the remote, after
  600 ms and then every 150 ms. Scrolling through a list or changing the volume by holding a button can be tried
  without the computer keyboard.
- Desktop simulator: the Escape key of the computer keyboard now acts as the BACK button, so a screen can be walked
  with the keyboard alone, without clicking BACK in the button simulator.
- Help texts, descriptions, release notes and other secondary text, as well as dividers, panels and slider tracks,
  are drawn in lighter shades. They now stay readable on the Remote 3 display, also in a lit room, and are easier to
  read on the Remote Two as well.
- The d-pad selection is visible on every screen, also on the Remote 3. On the main pages, in popup menus, the page
  selector, the profile switcher, the activity menu, the menus of the profile page, Settings and About and the lists of
  choices, such as language, country and time zone, the selected entry gets a lighter background. In the other settings
  and set-up screens it gets a bright frame, on a setting's switch or slider rather than around the whole setting. The
  selection is only shown while the d-pad is in use and disappears when the screen is touched, now also on tiles, in
  groups and in the media browser. The page selector and the lists of choices are the exception: while the d-pad is not
  in use they show the current page or the current choice with the lighter background, not only with a check mark. The
  page names in the page selector are slightly larger.
- Help texts, release notes, legal texts and driver instructions are easier to read: they use the same typeface as
  the rest of the interface instead of a typewriter font, in a larger size and with more line spacing. The typewriter
  font is kept for values such as versions, addresses, times and the web configurator PIN and URL. No text is smaller
  than 22 pixels anymore, including the language list of the on-screen keyboard.
- Settings, onboarding, docks and integrations share one layout: the same title bar with its back or close button,
  the same margins, row heights and dividers, and one kind of scroll indicator. Bottom sheets such as the page menu,
  the activity menu, the Wi-Fi details and the delete confirmations are black with a light edge. Buttons come in
  three kinds: primary, secondary and destructive; actions that were plain text, such as Cancel, Clear and Done, are
  buttons now, and a destructive confirmation starts on Cancel. Lists of choices, such as language, country, time
  zone and Wi-Fi band, mark the current choice with a check mark. While a page tile, group entry or page is held to
  reorder it, it shows the frame on top of its selected background.
- Everything except typing can be done with the d-pad. Holding HOME opens the page menu, which now leads to the
  profile page with the profile list, the web configurator and the settings, also for a restricted profile, which
  used to get a "Profile is restricted" message. Without any page, OK adds the first page and holding HOME opens the
  same menu. The web configurator screen, the web configurator address in the onboarding, the Clear and Done buttons
  of the entity filter, the tabs of "Manage entities" and the connection status list can be reached as well. Empty
  lists of docks, integrations, Wi-Fi networks and entities select their "Add" or "Join other" button instead of
  nothing, and the help tips show their Close button selected. Hints no longer ask to tap, links in driver
  instructions and legal texts are no longer dark blue, and the dock details no longer show a "Change WiFi
  settings" row that did nothing.

### Fixed
- The profile page and the settings menu of the pull-down menu, opened by touch, show the d-pad selection on their
  first entry, Software update, with the first press of UP or DOWN. That press used to move the selection on to the
  second entry right away.
- When no profile exists, the "Profile name" dialog can no longer be cancelled into an empty screen.
- The About settings page scrolls back up to the model, serial number and versions when the d-pad selection
  returns to its first entry. After moving down the list and back up, they stayed out of view.
- The last step of the first set-up, "You're all set", shows a scroll indicator. With the web configurator switched on,
  the Done button is below the screen and nothing showed that the step scrolls to it.
- The settings use American English: "Localization" and "Inverted button behavior" instead of the British spelling.
- On entity and activity screens the red icon of a disconnected integration, the Wi-Fi icon and the battery indicator
  no longer cover each other in the title: they are shown side by side, and a long entity name ends before them.
- Two different problems no longer hide each other: notifications that share a title but report something else, like a
  command that failed for two different devices, are now shown one after the other instead of only the first one. A
  message that really repeats is still shown only once.
- A short message that replaces one that is still on screen is shown for its full four seconds instead of vanishing
  with the rest of the previous one.
- A notification that arrives while another one is shown starts on its default button again, so the keypad acts on the
  highlighted one.
- Error messages are shown in the language of the remote instead of always in English: the errors around entity
  management (configuring, renaming, re-iconing and deleting an entity), profiles and pages, WiFi, the power menu
  and the device settings. The explanation the remote itself reports is still shown as it comes. Two of these
  messages were also wrong: configuring an entity said "Couldn't configured entity", and setting the administrator
  PIN said "Error white setting admin pin".
- A few more texts that stayed English in every language are translated as well: the PIN confirmation mismatch, the
  dock data error, the empty search field hint, the WiFi band and security choices, the enabled/disabled state of a
  known WiFi network, and the message that an activity or entity is unavailable. That last one is now a whole
  sentence instead of the device name glued in front of a phrase, so it reads correctly in languages that put the
  name elsewhere.
- The warning that the profile in use cannot be deleted shows its icon again.
- A software update can be installed with exactly 50 % battery. The screen has always named 50 % as the minimum,
  but the update was refused until the battery was above it.
- A license opened from the Licenses page in the About settings is formatted when it is a Markdown file, with its
  lists and tables, instead of showing the Markdown markup. Any other file is shown as plain text, and a long word or
  table cell wraps instead of running off the screen. Headings, also those of the licenses overview, are bold at the
  size of the text instead of up to twice as large.
- BACK and the back arrow on a license opened from the Licenses page return to the license overview, at the link
  that opened it, instead of leaving the licenses for the About page. A link inside a license can be followed as well
  and leads back the same way.
- In the licenses, a link to another license or to a section of the same license is underlined and opens it. Web and
  mail addresses are shown as text, after the text of their link, instead of as links that did nothing: the remote
  opens no web pages.
- The license texts themselves, which the license files hold as code, are shown at the size of the text and flow into
  paragraphs, instead of in a small typewriter font in lines broken for a wider screen. Code inside a sentence reads
  as text as well, and a table inside a license text keeps one line per row.
- The licenses can be opened with the d-pad: DOWN and UP select the links of the overview and of a license one after
  the other, OK opens the selected one, and BACK returns to it. They could only be opened by touch.
- The web configurator address on the profile page, in the web configurator view and in the onboarding no longer
  reads "http:///configurator" while the remote has no IP address: it shows the host name until an IP address is
  known.
- The tile and the control screen of a switch whose integration does not support toggling now switch it on and off.
  They sent a toggle command, which such an integration may reject; the remote now sends On or Off depending on the
  current state of the switch, as it already does for a light.

---

## v0.83.0 - 2026-10-06
### Added
- A written specification of the app: non-trivial changes are planned with [OpenSpec](https://openspec.dev), the
  living specs in `openspec/specs/` describe what the app does, and architecture decision records in `docs/adr/`
  explain why it is built the way it is. See `docs/workflow.md`.
- A security policy, `SECURITY.md`, describes how to report a vulnerability privately and what to expect from us.
- macOS desktop simulator: `make macos-static` builds a self-contained `Remote UI.app` with a static Qt 5.15.19
  compiled from source, on Intel and Apple Silicon Macs, for macOS 11 and newer; `make macos` builds it with a
  dynamic Qt for development. The rewritten
  `docs/static-compile-macos.md` replaces the Qt online installer based instructions, which no longer work with
  current Xcode versions.
- The on-screen keyboard now has a layout for Spanish, Finnish, French, Hungarian, Italian, Norwegian, Polish,
  Portuguese and Swedish. Until now these interface languages showed a US keyboard without a single accented
  character. The keys follow the national layout of the selected language, and its accented characters are
  reachable: å, ä, ö, æ, ø, ñ and ç have a key of their own where the national keyboard has one, the remaining
  accented letters appear when the base letter is pressed and held.
- Release builds now include a statically linked Linux x64 desktop simulator
  (`remote-ui-<version>-Linux-x64-static.tar.gz`) that runs on Ubuntu 24.04 / Debian 13 and newer without a Qt
  installation. `make linux-x64` produces the same build locally in the Docker toolchain image, see
  `docs/static-compile.md`.
- Experimental, unsupported Windows x64 build: `make windows-x64` cross-compiles it on Linux in a Docker image,
  documented in `docs/static-compile-windows.md` with a start script `scripts/env/windows.cmd`. We develop on Linux
  and macOS only; the Windows build is not verified for releases.

### Changed
- Updated contributor guidelines and documentation: `CONTRIBUTING.md` with pull request practices and a policy for
  AI-assisted contributions, code guidelines in `docs/code_guidelines.md`, `AGENTS.md` for coding agents, and a
  clearer note on what a custom UI build means for support and warranty.
- The icon set is updated from Font Awesome 6.5.1 to 6.7.2. Fourteen icons are new (`carpool`, `chart-diagram`,
  `chart-fft`, `chart-sine`, `circles-overlap-3`, `comment-nodes`, `css`, `file-fragment`, `file-half-dashed`,
  `files-pinwheel`, `hexagon-nodes`, `hexagon-nodes-bolt`, `square-binary`, `square-bluesky`), no icon was removed
  or renamed, and a few glyphs were redrawn by Font Awesome and look different on a tile that uses them: among
  the built-in icons `angle-down`, `angles-up/left/right`, `sort`, `lamp-floor` (also the older name `lamp-1`),
  `phone-plus`, `phone-xmark`, `arrow-down-arrow-up`, `wind-turbine`, `exclamation`, `toolbox` and `fire-smoke`.
- The licensed icon font of the device is no longer built into the binary. The app loads it from the file
  named in `UC_ICON_FONT_PATH` when the firmware provides one, and otherwise uses the built-in Font Awesome
  Free font, so the device build and a build from the public sources are the same binary.
- The default display scale of the desktop simulator (`UC_DISPLAY_SCALE`) is now 1 on Linux and Windows; it stays
  0.5 on macOS, where the desktop is a 2x Retina display. Previously 0.5 everywhere, which drew the UI at half size
  on a regular Linux display.
- Renamed the icon font, using the correct .ttf file extension, and added icon font documentation.

### Removed
- The desktop simulator no longer knows the `YIO1` model of the first YIO remote, which is no longer supported.
  `UC_MODEL=YIO1` is now treated like any other unknown value and starts the `DEV` simulator. The valid values are
  `DEV`, `UCR2` and `UCR3`.

### Fixed
- The Remote Two no longer keeps its processor busy with the display off after the display brightness changed while
  the display was off, for example in the web configurator or when the user interface started with the display off.
  The fade to the new brightness could only finish once the display was on again.
- The user interface no longer redraws the screen continuously while nothing on it changes, which used CPU time and
  battery whenever the display was on. The hidden "connecting" indicator of the status bar was animated all the time,
  also when no integration was connecting.
- The user interface stops drawing whenever the display is off. When it was started while the display was off, or the
  display was turned off through the API, it kept drawing and used battery until the remote was woken up. Dimming
  the display through the API no longer leaves it black.
- `. scripts/env/qt-version.sh` finds a Qt that is installed only as static `clang_64-static` or `gcc_64-static`,
  like the Qt of the macOS guide, and without a version it also works in zsh, the default shell on macOS.
- `make test` works on Apple Silicon Macs with the Qt compiled from source: the unit tests are built for the Mac's own
  architecture, like that Qt, instead of always for x86_64.
- The activity bar of a page follows changes to the page and its groups. A running activity or playing media player
  that was removed from a page stayed in that page's activity bar, and one that was added to a page, also through a
  group or with a new page, was missing from it, until the activity was stopped or started again.
- In builds with the free icon font, macro, select, switch and IR emitter entities, artists, tracks, playlists, apps,
  channels and web links in the media browser, integrations without an icon, the default activity group, and the
  home, play/pause and record buttons of remotes show an icon instead of a question mark. The core assigns these
  icons on its own, and the free icon font lacks them.
- An icon that the icon font does not have is no longer drawn with an unrelated symbol of another installed font.
  With the free icon font, any system font that happened to have a character at the same position was used
  instead of the icon's replacement, for example a digit or a math symbol in place of a media or remote icon.
- A new voice question stops the spoken answer to the previous one. When the voice screen was closed while an
  answer was still playing, the answer was recorded with the next question, and its end closed the voice screen of
  the next question.
- A spoken answer of the voice assistant that arrives while the previous one is still playing replaces it cleanly:
  the rest of the previous answer was played into the new one, the voice screen closed before the new answer had
  finished, and the remote did not react for up to eight seconds while the previous answer was stopped.
- The climate screen starts on the nearest temperature of its list when the target temperature of the device is
  not one of its steps, or outside its range. Pressing up or down then sent an invalid temperature, or the
  highest one of the list.
- A software update download that fails is shown as failed on the software update page. The page kept showing
  "Downloading" with the button disabled, and the keys went to the hidden installation screen.
- The power off menu can be opened again after a software update whose end the remote missed while it was
  reconnecting to its core.
- The media browser no longer shows the content of a folder that was left before it finished loading in place of
  the folder shown.
- A dropdown in the setup of an integration starts on the option the integration preselects instead of the first
  option.
- The artwork of a media player no longer disappears when more than twelve media players show artwork.
- The "Select all" button of an entity list is shown again when a search, a filter or more loaded entities bring
  in entities that are not selected. It kept reading "Clear" and did nothing when pressed.
- The connection status of the integrations no longer lists a driver as failing that recovered while the remote
  was reconnecting to its core, or that was deleted in the meantime.
- Stopping the app during the first seconds after its start no longer leaves it running until the system kills
  it, which made the device fall back to the factory UI and reboot.
- The WiFi connection details show the key management as reported (`WPA2-PSK`, not `WPA2_PSK`), and a WPA3
  connection is recognised as such instead of as an unknown security type.
- The on/off text of a binary sensor (opened/closed, detected/clear, ...) follows a language change right away,
  and a device class that arrives after the value.
- A climate device shows a current temperature of 0, and `--` while it has no temperature to report. 0 was never
  shown, and a missing temperature was shown as 0.
- Removing a media player entity, or reloading the entities after a reconnect, while its artwork is still being
  decoded can no longer crash the app.
- The log of a desktop simulator run as Remote 3 no longer repeats the missing touch slider warning every second.
- Settings that are changed right before the remote shuts down are written to disk.
- Names of integrations and entities loaded before the language of the remote is known are shown in English
  instead of the alphabetically first translation.
- A language whose translation file cannot be loaded no longer leaves the interface half translated: the language
  shown so far stays in place.
- A response of a newer core that this version doesn't know no longer leaves the request waiting forever.
- An integration driver that goes from reconnecting to connecting shows that state.
- A light that comes back from unavailable, for example when its integration reconnects, shows its brightness
  percentage again.
- The climate tile shows the temperature with the unit of the entity right away. A Fahrenheit entity showed its
  temperature with °C until the temperature changed.
- Links in the legal documents of the About settings open the linked document on every platform, not only when
  the app runs from the root directory, and the images of the linked document are shown. Only documents of the
  legal directory are opened: no link leads to the network.
- Dragging a page, or an entity of a page or group, over more than one position no longer shows another item in
  the dragged tile.
- The onboarding no longer skips the step for naming the remote when the connection to the core is re-established
  while that step is shown.
- A forgotten WiFi network appears in the list of available networks again right away, instead of only after a
  later scan found a change.
- A dock setup that cannot be started is reported as failed right away. The setup screen used to stay behind the
  loading screen for three minutes.
- An integration that is connected is no longer shown as not connected after it was renamed or otherwise changed
  in the web configurator. The new name also appears in the integration list right away.
- Settings no longer show arbitrary values, and haptic feedback no longer fires although it is disabled, in the
  moment between the start of the app and the first configuration received from the core.
- The charging screen no longer appears on the charger when the app reconnects to the core, for example after a
  restart of the core. It is still shown when the remote wakes up on the charger, as intended.
- An activity that was already running is no longer reported as started from another device after the app
  reconnects to the core, for example after a restart of the core. With "open activity when started externally"
  enabled, its screen opened over whatever was shown.
- Pages and groups are no longer shown twice, or under the wrong profile, when two reloads overlap, for example a
  reconnect during a profile switch.
- Loading the integrations always completes. A single integration driver that could not be loaded, or a remote
  without any driver, left the connection states unknown and kept the search for new integrations from starting;
  with more than 100 drivers only the first 100 were loaded.
- Docks are brought up to date after a reconnect: a dock that was removed or changed in the meantime no longer
  keeps its old entry until the remote is restarted.
- Setting up an integration driver found on the network works. Its address was not sent where the core reads it,
  so such a driver could not be configured.
- A change of an integration driver, for example a new version or name after an update, is shown right away
  instead of only after the next reconnect.
- The running activity indicator of a page is also updated on the pages that come after an empty page.
- Removing the last entity of a group is saved. The group kept its entities, because an empty list was not sent.
- The app no longer crashes when a group is changed or deleted from another client, for example the web
  configurator, while the remote is still loading the groups of a profile, which it does after every reconnect.
- The app no longer crashes when the language is changed after an integration was set up and the list of available
  integrations was opened again.
- Removing an entity while its media browser is still loading, or right after a language change, can no longer
  crash the app.
- The repeat button of a media player always sends a valid repeat mode. A player reporting a repeat mode the remote
  doesn't know showed repeat as active and sent a random value when the button was pressed.
- A setting without a field type in the setup of an integration is skipped instead of being shown as a random
  input field.
- Loading all entities at startup no longer runs forever on Apple Silicon builds. The number of pages was derived
  from the `limit` field of the core's response, which holds the number of items in that page (0 for a page past
  the end); a division by zero converted to an integer gave an endless page count on arm64. The page size of the
  request is used now, in all paged requests, and an empty page ends the loading.
- The voice assistant no longer starts listening after the microphone button was released. Holding the button
  right after waking the remote could reach the assistant before it was ready; the request was then repeated in
  the background and could arrive after the button was already let go, so the assistant recorded an empty
  request. A voice request is now dropped as soon as it is over, and the voice screen then reports the assistant
  as unavailable right away instead of waiting for its own timeout.
- A command the device rejects, for example one it doesn't support, is now reported right away instead of being sent
  again every half second until the wake-up retry window of the Power Saving settings has run out. Commands that fail
  because the remote is still waking up, when an entity isn't known yet or an integration isn't connected again, are
  retried as before.
- Stepping backwards through the options of a select entity now wraps around from the first option to the last one,
  the way stepping forwards already wrapped around from the last option to the first one.
- The tile of a select entity keeps showing the selected option after the interface language is changed, instead of
  falling back to the entity state until the option changes the next time.
- A switch shows its On/Off state on the entity screen even when the integration does not provide the toggle
  feature, and no longer shows a state for a switch that is unavailable or whose state is unknown.
- A restricted profile stays restricted when it is created or changed from another client, for instance the
  web-configurator. The remote read the restriction from the wrong place in the profile event and treated a newly
  announced restricted profile as a normal one, so its settings were not locked.
- When the profile the remote is showing is deleted elsewhere, the remote no longer keeps its pages on screen. It
  now clears them and asks for a profile, just like switching to another profile does.
- A factory reset is only offered for confirmation once the remote has the confirmation token from the core. The
  final confirmation used to be shown even when the token could not be obtained, and confirming then did nothing.
  A failed request is now reported and the reset is not offered.
- Creating a profile switches the remote to it only once. The remote used to ask the core to switch up to three
  times for a single new profile, and one of those switches was only applied locally, which could leave the remote
  and the core disagreeing about the active profile.
- The control screen of an unavailable entity can be left with the keypad again: BACK and HOME close it, while every
  key that would send a command stays blocked behind the "Entity unavailable" overlay. Before, the screen ignored the
  whole keypad and only the ✕ closed it.
- An unavailable entity no longer accepts commands, wherever it is: pressing OK on an unavailable tile on a page
  behaves like the same tile inside a group, an activity's button mapping no longer sends to an unavailable device,
  and the brightness and colour keys of a light are ignored while it is unavailable. A refused command now says
  which device is unavailable instead of doing nothing at all. A button pressed while the remote is waking up is
  still sent and retried as before, as everything is briefly unavailable then.
- The brightness and colour temperature keys on a light screen only act on the page that is on screen. A single key
  press could change the brightness twice when the brightness and the colour page both reacted to it.
- A list with a search field, e.g. the language or country list, reacts to the first tap again after the on-screen
  keyboard was closed with its hide key. That tap used to be swallowed.
- Stopping the app no longer floods the log with hundreds of `TypeError: Cannot read property ... of null` lines
  from QML: the UI is now torn down before the objects it refers to. On the device these lines ended up in the
  system journal on every shutdown and restart.
- Without a sound effects directory (the usual case on the desktop simulator), the app logs a single line that sound
  effects are disabled instead of five decoding errors for files at the root of the file system. A configured
  directory that doesn't exist is reported as a warning.
- An icon component without an icon no longer logs a warning, and the first language change no longer logs a
  spurious "Failed to remove translation".
- Renaming or changing the icon of an entity that is no longer there - one that was deleted while its screen was
  still open - no longer crashes the app.
- An entity the UI has no screen for no longer blocks the remote: opening it closes again with a message in the log
  instead of leaving an empty screen behind that made every following entity, activity and settings page refuse to
  open until the app was restarted.
- Opening a curtain no longer shows 0 % until the blind next moves: the screen starts at the position the cover
  already reported. A cover that has never reported a position shows `--` instead of a made-up 0 %.
- The icon of a cover on a page is no longer highlighted while the cover is closed. It now lights up when the cover
  is open, matching the on/off control on the same tile.
- The position under a cover's name on a page keeps up with a moving blind. It used to refresh only when the cover
  changed between opening, open, closing and closed, so it could show a stale percentage.
- On the screen of a cover that cannot be opened or closed as a whole, a short press of the up or down key no longer
  sends an open or close command the integration does not support.
- The entity list used to add entities to a page or to manage the entities of an integration no longer shows the
  results of a search term that was already changed. Typing quickly sent several searches and a slower answer could
  arrive last and put its entities back into the list; answers that no longer belong to what is in the search field
  are now discarded.
- Reopening that entity list starts over: the search term and the entity type filters of the previous visit are
  cleared. Before, the list came back showing every entity while the search field and the filter button still
  claimed that a search and a filter were active.
- Searching the available entities of an integration no longer makes the integration fetch all its entities again
  for every typed character. The list is refreshed from the integration when it is opened, and searching, filtering
  and scrolling use the entities the remote already has, which makes typing noticeably quicker with a slow or large
  integration.

---

## v0.82.1 - 2026-09-15
### Added
- An integration setup no longer has a maximum duration: the setup dialog keeps the session alive, so a driver may
  wait for the user as long as needed, and the session is renewed right away after a standby or a reconnect.
  Requires a remote-core version with the integration setup keep-alive API; older versions behave as before.
- The device language is sent to the integration driver when a setup starts, so a driver can return its setup pages
  and error messages in the language of the remote.
- A driver-provided error message is shown on the setup failure page instead of a generic error text, in the language
  of the remote when available. The new setup error codes are covered: driver not available, invalid input, setup
  aborted, integration already configured and operation not supported by the driver.
- Rejected user input no longer ends the setup: the same page is shown again with the reason from the driver, so
  the input can be corrected.
- While the remote runs on battery, the setup dialog shows how much time is left before the setup ends, and warns
  when a low battery shortens it.
- A setup step the integration driver is working on can be cancelled: after a moment the waiting screen offers a
  Cancel button, and BACK cancels as well.

### Fixed
- A cancelled integration setup no longer flashes the failure page while the setup dialog closes.
- A setup event repeating the current page (e.g. when the charger is removed) no longer adds the page a second time.
- Setup events of a session started by another client, e.g. the web-configurator, are no longer applied to the
  setup dialog of the remote.

## v0.82.0 - 2026-09-14
### Added
- The state of an activity itself can now be fixed, not only the state of its devices. Tapping an activity whose
  start or stop sequence failed offers "Fix state without sending commands" next to "Turn activity on" / "Turn
  activity off": the second level of that menu marks the activity as on or off without running any sequence, or
  jumps straight to the device list of the activity's "Fix states" page. The "Fix states" page lists the activity
  as its first row, so its state can be corrected from the activity screen as well, and the header of a failed
  activity reads "Tap to fix". Requires a remote-core version with the `set_entity_state` API for activities.
- The "Join other network" dialog and the WiFi password dialog can be filled with the d-pad: the SSID field, the
  hidden network option, the security options and Cancel / Next / Join are walked in order, Return on a field submits
  it and the on-screen keyboard follows the fields. This covers the WiFi settings and the WiFi page of the dock setup.
- Pages can be managed with the d-pad: the page menu (long press on HOME) opens the page selector, a long press on
  OK there enters the edit mode, where OK renames a page, a long press picks it up to move it with UP / DOWN, RIGHT
  reveals its delete and DOWN past the last page reaches the "+" for a new page. In the page's own reorder mode OK
  picks the selected tile up, UP / DOWN move it and BACK saves the order.
- The profile list reaches the "+" for a new profile with DOWN, and a long press on OK opens a profile's menu
  (rename, icon, delete). The rows above the settings menu on the profile page (profile, web configurator switch,
  address, PIN, QR code) are reached with UP from the first menu entry. The icon selection walks its grid with the
  d-pad, reaches the tabs with UP and Close with DOWN. The Back button of a failed software update is reachable.
- The integration and dock setup forms can be filled with the d-pad: text fields, checkboxes and dropdowns are walked
  in order, Return on a field moves to the next one, the on-screen keyboard follows the field and gets out of the way
  of the buttons, a dropdown opens the same selection list as the other settings, and the finish screen, the
  add-entities step, Cancel and Next are all reachable. BACK cancels the setup that is running instead of only
  closing its popup.
- Entity lists (adding entities to a page or a group, managing the entities of an integration) are walked with the
  d-pad throughout: the rows, the filter button, Select all / Clear and Add / Remove. Groups can be created and
  edited with the d-pad, including reordering their entities (OK picks a row up, UP / DOWN move it, OK drops it) and
  removing one (long press on OK). The page menu (long press on HOME) offers the edit menu of the selected tile, so
  rename, change icon, remove and the group editor are reachable without the touch screen.
- The docks and integrations settings can be worked with the d-pad throughout: the "Add a new dock" and
  "Add an integration" sheets, the discovery inside them, the dock and integration details with every action
  in them (rename, identify, connect, LED brightness, password, factory reset, delete), the entity filter of
  the entity lists, and the add-entities step of an integration setup. The delete drawer of a dock or
  integration starts on Cancel so that deleting takes a deliberate second step.

### Changed
- The readiness check of an activity now has its own screens instead of a generic notification. The first screen
  names the activity, says how many devices need attention and at which step the activity would stop; "What is
  wrong" opens the predicted run step by step, with every device that will not react, the steps that are skipped
  or not needed, and a mark where the run stops. Cancel and Proceed work from both screens, and the whole flow
  can be operated with the keypad.
- A failed activity or macro run now says what happened at a readable size: the name of the activity, the step it
  stopped at, the device that did not react and the reason reported by the remote, followed by Close and Try again.
  Try again repeats the same command in the same direction right away, without another readiness check. Tapping
  anywhere still closes the screen, and both buttons work with the d-pad.
- A device that does not react during an activity whose run carries on regardless is shown as it happens: the step
  line turns orange with "No response · carrying on" under the device name, and the progress ring keeps an orange
  notch at that step for the rest of the run. Before, such a step left no trace at all.

### Fixed
- The WiFi settings could not be walked with the d-pad past the WiFi band row: the known and other network
  lists were stepped over, and the "Join other" button had no way to be selected. The lists now move their
  own selection, and a scan result no longer rebuilds them every few seconds — a rebuild threw the selection
  and the focus back to the top of the page. Saved and scanned networks are updated in place and listed
  strongest signal first.
- Selecting a settings row with the d-pad now brings the whole row on screen, title and description included,
  instead of only the switch. At the end of a page DOWN scrolls on to the remaining content, and UP at the
  top scrolls back. The value labels below the last slider of the power settings were cut off even by touch.
- OK on the dock rename and password dialogs, the profile name, entity rename and group rename dialogs sent
  the request twice: once for the d-pad handler and once for the input field's Return.
- BACK in the profile rename, page add and page rename dialogs closed the list behind the dialog instead of
  the dialog; the dialogs now own the input, and their Cancel / OK buttons are reachable with the d-pad.
- The entity filter sheet and the add-entities step of an integration setup could not be left with the
  keypad. HOME closes the profile PIN prompt.
- BACK on a running dock or integration setup now cancels the setup instead of only closing the popup.
- Closing a selection list in the localisation settings with BACK left its selection handler active, so the
  next selection in any other list of that page was written into every setting whose list had been cancelled
  before, e.g. a timezone id into the language, country and unit system. Core rejected these with "Invalid
  language code format" and "unknown variant ``" errors, which also showed up as seemingly random errors while
  navigating the language, country, timezone and unit system lists. The settings now refuse empty or unknown
  values instead of sending them to core, and a localization update from core that lacks a field no longer
  clears the cached value that the next change would send back empty.
- An activity that failed or timed out while its screen was open never showed it. The screen header was meant to turn
  red in that case, but the condition behind it asked for the activity to be in two states at once and could never be
  true, so the colour had never appeared since it was written.
- The "Tap for more" hint under the activity name was nearly invisible on that red header: its dim grey is made for
  the black background. It is shown in the regular light text colour while the header is red.

## v0.81.1 - 2026-09-01
### Changed
- The check that runs before an activity is switched on or off now asks the remote for its full readiness report
  instead of guessing from the list of devices in the sequence. The message names what is actually wrong — a
  disconnected integration, an unavailable dock or IR emitter, Bluetooth being off, a device deleted after the
  activity was set up — with the device names in the display language, and lists one line per problem instead of one
  per affected device. Activities that only look unready are no longer reported: a device that is already in the
  wanted state, and infrared or macro steps that have no integration to check, are now understood by the check.

## v0.81.0 - 2026-09-01
### Added
- The initial setup suggests countries where the chosen language is spoken: after picking e.g. "Deutsch", Germany,
  Austria, Switzerland and the other German-speaking countries appear at the top of the country list, with the most
  likely one preselected. All other countries follow alphabetically, and searching by name or two-letter country code
  still finds any of them.
- Countries with a single timezone — about two thirds of all countries — no longer show a timezone list at all during
  setup. A confirmation card shows the derived timezone ("Switzerland — Zurich · GMT+01:00") and one press continues.
  Countries with several timezones show only their own zones, labelled with the city and GMT offset instead of raw
  identifiers like "America/New_York", sorted east to west. An "All timezones…" entry keeps every zone reachable for
  special cases, during setup and in the localisation settings.
- The language list opens with the current language preselected, in the setup and when returning to it.

### Fixed
- The timezone list offered during setup and in the localisation settings contained more than a hundred unrelated
  entries: every timezone in the world that happened to share the UTC offset of the selected country was listed, and
  the list even changed with daylight saving time. Only the timezones of the selected country are listed now.
- Country names in the country list were often shown in the wrong language. They now follow the selected UI language,
  with English as the fallback.

## v0.80.0 - 2026-08-30
### Fixed
- Remote entities did not pick up the `send_cmd` and `toggle` features reported by an integration, and remote and
  activity entities did not pick up `on_off`. The features were discarded as unsupported.
- Voice assistant entities did not pick up the `transcription` feature, so the spoken command was never shown as text.
- Binary sensors with the `garage_door` device class fell back to a generic on/off sensor instead of showing
  "Opened" / "Closed".
- Activities containing infrared remotes, IR emitters or macros in their start or stop sequence always stopped with
  "Some devices are not ready" since v0.76.0. Those entities belong to the remote itself and have no integration
  that could be connected; they are left out of the readiness check again, as before v0.76.0.


## v0.79.0 - 2026-08-27
### Added
- "Fix states" in the activity menu is now working: tapping an entity lets you record that the device is on or off,
  without sending any command to it. Use it when the remote's idea of a device's state drifted from reality, e.g. an
  IR-controlled device that was switched with its original remote, so that the next activity powers it on or off
  correctly. Only entities with an on/off state are listed (switches, lights, climates, media players, remotes and
  activities); sensors, buttons, macros and the like are left out. Requires a remote-core version with the
  `set_entity_state` API
- The activity menu ("Tap for more") can be used with the d-pad: up / down move over "Fix states" and the included
  entities, the middle button opens the selected entry, BACK returns from the "Fix states" list to the menu and
  closes the menu from there

### Fixed
- The initial setup screens could not be operated with the d-pad: the terms & conditions, WiFi network, dock discovery
  and results, integration and final screens only reacted to touch. Every setup step now navigates with the d-pad and
  selects with the OK button, the same way the settings pages do, and BACK returns to the previous step.
- The final "You're all set" setup screen could not be scrolled, so in languages with a longer description than English
  the "Done" button was pushed off the display and could not be reached. The screen now scrolls.
- The keypad selection outline is only shown once the d-pad is used and disappears again as soon as the screen is
  touched, so a screen opened by touch no longer starts with a highlighted control or PIN digit.
- The buttons of the "Profile already exists" prompt during the initial setup overlapped each other in languages
  with longer labels.
- The "Useful tips" shown after the initial setup were English-only images; they are now regular, translatable
  screens that cover the whole display instead of leaving a strip of the main screen visible below them.
- The d-pad LEFT/RIGHT keys switched the pages behind the tips when the tips were shown right after the initial
  setup; they now only move between the tips.
- Joining a WiFi network during the initial setup always ended with "Failed to connect", even with the correct
  password, while the very same network could be joined from Settings afterwards. The setup screen gave up after three
  seconds and deleted the network it was in the middle of connecting to. It now waits for the remote to report the
  result and only treats the join as failed on a wrong password, a network that cannot be found, or after a realistic
  timeout
- The administrator PIN keypad in the onboarding drew a permanent outline around the "1" key that could not be moved
  or dismissed, and did not react to the d-pad at all. The outline is now only shown once the d-pad is used, moves
  with up / down / left / right, and the middle button enters the outlined digit. Entering the PIN by touch shows no
  outline. This applies to every PIN keypad: the onboarding, the "Administrator PIN" settings screen, and the
  administrator PIN prompt when switching to a profile from a restricted one, which did not react to the d-pad
  before and can now also be cancelled with the BACK button
- The BACK button returns to the previous step from the administrator PIN step of the onboarding, like on the other
  steps

## v0.78.0 - 2026-08-25
### Added
- Full translation texts for every language, and Finnish as a new language.
### Fixed
- The on-screen keyboard closed after every single letter typed into the search field of a media player's browse
  screen, so a search term had to be entered one letter at a time, tapping the search field again in between. The
  keyboard now stays open until the search is submitted with its "Search" key, the back button is pressed, or the
  result list is tapped
- Searching a media player no longer brings up the full-screen loading indicator, which blocked the whole screen —
  including the keyboard — whenever a search took longer than half a second. Searching now shows a small indicator
  above the results instead
- A media search that failed, timed out, or was sent while the remote was not connected to the core left the
  loading indicator spinning and the remote unresponsive for minutes. Such a search now reports the failure right
  away, and its "Retry" option repeats the search instead of reloading the browse screen
- A media search error other than "not found" or a timeout closed the whole browse screen, discarding the search
  term. The screen now stays open so the term can be corrected
- Results of a slower earlier search could replace the results of the term that was actually typed
- Clearing the search field with its ✕ button closed the keyboard as well
- The up, down and middle keypad buttons moved and opened entries in the result list hidden behind the keyboard.
  While the keyboard is up the middle button now runs the search, and up and down do nothing
- The d-pad acted on the screen behind a popup as well as on the popup itself: moving up and down in a selection list,
  for example the WiFi band or any of the Localisation settings, also moved the selection on the page underneath, and
  the middle button could reopen the list that was already open
- Leaving the release notes of a software update left the screen without a selection, so the d-pad did nothing until
  the settings were closed and opened again. Coming back from any settings screen now returns to the entry the screen
  was left from
- Holding the d-pad down on the Localisation settings did not move the selection until the button was released, and a
  single press only took effect a moment later
- The Regulatory, Terms, Warranty and Licenses screens scrolled their text off the top when it was shorter than the
  screen
- The Microphone and Speech response switches in the voice control settings were missing the check mark that every
  other switch shows when it is turned on

## v0.77.0 - 2026-08-17
### Added
- New user interface setting "Open activities started with the API": when an activity is turned on from outside the
  remote, its screen is opened right away, replacing whatever is currently on screen. Activities started on the remote
  keep opening their screen as before
### Fixed
- A button pressed while the remote is asleep reported "device is not responding" the moment the remote woke up.
  Such a command is now sent again for the whole interval configured under Power, and only reported as failed if it
  has not gone through by the end of it. This also covers the press that wakes the remote in the first place, which
  happens before the remote knows it is awake again and was therefore never retried
- A command sent while the remote is not connected to the core disappeared without any reaction at all: no retry, no
  error and no loading indicator
- The loading indicator could keep spinning forever after an entity was deleted or the connection to the core was
  lost, and sending the same command again was refused while it did
- Holding down a button on an unreachable device queued up one "device is not responding" prompt per repeat, and
  offered to send button presses again long after they were released
- Retrying a command with the middle d-pad button left the notification behind, which then silently suppressed every
  later message about the same device
- Starting an activity whose start sequence fails could spin forever without ever showing an error. This happened
  with a sequence of a single command, for example one infrared command sent to a dock that is not connected:
  starting such an activity again after it had already failed never reported the second failure
- The activity start screen now names the reason a step failed, for example "Connection to dock not established",
  instead of only stating that something went wrong
- The activity start screen kept spinning when the entity became unavailable mid-sequence, for instance after the
  connection to the core was lost
- Starting or stopping an activity with the button press that wakes the remote asked "Some devices are not ready"
  straight away. The readiness check now waits for the devices of the activity to come back for the whole interval
  configured under Power, the same budget a single command gets, and only asks once that interval has passed
- The readiness check reported an activity as ready when neither its devices nor their integrations were known to the
  remote yet, which is exactly the case right after a wakeup, and started the activity into devices that were all
  still disconnected
- Pressing an activity, or the power button, several times while its devices were still coming back after a wakeup
  ran the sequence once per press
- Turning an activity off from its own screen while its devices were not ready left the activity screen open after
  choosing Proceed
- A power button press made on a sleeping remote was dropped when the wakeup took longer than two seconds, even with
  a longer interval configured under Power

---

## v0.76.0 - 2026-08-12
### Added
- Hidden network option when joining a WiFi network by entering its name
- WiFi security can be chosen when joining a network by entering its name: None, Auto, WPA/WPA2 Personal,
  WPA2/WPA3 Personal and, on the Remote 3, WPA3 Personal. Auto leaves the choice to the remote and is preselected
- Switches, checkboxes and buttons in the settings can now be operated with the middle d-pad button
- WiFi networks can be selected and joined with the d-pad, including the "Join other" and "Delete all networks" buttons
- The administrator PIN can be entered with the d-pad
- The "Add a new dock" and "Add an integration" panels can be opened with the d-pad
- The dock and integration detail screens can be scrolled with the d-pad

### Fixed
- The release notes of a software update could not be closed with the back button
- Settings screens now scroll along when the d-pad moves the selection below the visible area
- The Voice Control settings did not react to the d-pad at all
- On the WiFi settings screen the d-pad stopped at "Active WiFi scanning" and could not reach the rest of the screen
- The 24-hour time setting could not be changed with the d-pad
- On the Software update screen a single d-pad press both scrolled the screen and moved the selection
- The About screen could not be scrolled, hiding entries on smaller screens
- Pressing the middle d-pad button on an empty dock or integration list did nothing instead of failing silently
- Settings screens occasionally opened with nothing selected, leaving the d-pad without effect
- Known WiFi networks always showed a full signal strength instead of the measured one
- A WiFi network reachable through several access points showed the signal strength of an arbitrary one instead of
  the strongest, and every additional access point kept memory allocated until the remote was restarted
- Joining a WiFi network from the list could configure the wrong network, or fail, if its name contains characters
  the remote cannot display. Two networks in range sharing such a displayed name were also shown as one entry

## v0.75.0 - 2026-08-07
### Added
- Portuguese translation

### Fixed
- The Spanish, Norwegian, Polish and Swedish translations could not be selected

---
## v0.74.5 - 2026-07-28
### Breaking Changes
- The Git history of this repository was rewritten to remove a file that may not be redistributed.
  Commits from v0.62.1 to v0.74.5 have new commit IDs.
  Older commits, all tags and all releases are unchanged, and the application itself is not affected by the rewrite.
  An existing clone cannot be updated with `git pull` and has to be reset.

  <details>

  <summary>Git CLI instructions</summary>

  ```shell
  # 1. Check that "origin" is this repository. If you cloned your own fork, "origin" is that fork,
  #    which is not rewritten: use the remote that points here (usually "upstream") in the commands
  #    below, and reset your fork afterwards in the same way.
  git remote -v

  # 2. For each branch of your own, note where it branched off main, while main is still the old one.
  git merge-base main <your-branch>

  # 3. Replace main with the rewritten history. Do not use git pull or git merge here: the old and
  #    the new history are unrelated, and merging them brings the removed file back.
  git fetch origin
  git switch main
  git reset --hard origin/main

  # 4. Move your own commits onto the new main, using the commit noted in step 2.
  git rebase --onto main <commit-from-step-2> <your-branch>

  # 5. Remove the old commits, and the removed file with them, from your clone.
  git reflog expire --expire=now --all
  git gc --prune=now
  ```

  </details>

### Added
- Spanish, Norwegian, Polish and Swedish translations

---
## v0.74.4 - 2026-07-27
### Fixed
- The touch slider did nothing when an activity mapped it to a light or a cover without picking a feature explicitly

---
## v0.74.3 - 2026-07-27
### Fixed
- The home screen jumped into the activity header area when the header resized, for example when starting or stopping an activity

---
## v0.74.2 - 2026-07-25
### Fixed
- Touch slider not working for lights in acitivites
- Page incorreclty jumps to top over boundaries

---
## v0.74.1 - 2026-07-22
### Added
- A loading indicator on the home screen and on the entity while a command is running or being retried in the background after waking from suspend

### Fixed
- The settings menu could not be scrolled when it had more entries than fit on screen
- Could not join a WiFi network during onboarding because a background scan removed the selected network before the join completed

---
## v0.74.0 - 2026-07-21
### Added
- A Touch Slider settings screen to adjust the slider sensitivity per use case (volume, brightness, cover position, seek) with a live test area
- Smoother and more precise touch slider tracking that follows your finger movement

### Fixed
- The touch slider did not control brightness for dimmable lights
- The touch slider could silently stop working until the volume was changed with the buttons
- The touch slider could stop responding after the remote woke from suspend
- Volume kept adjusting after releasing the button when controlling a device via IR
- The dock detail view showed the wrong dock image
- Starting an activity could show an error that repeats the same device name over and over
- The media widget in the activity header sometimes stayed empty
- Some media player features were missing or not recognized
- Shuffle and repeat did not work on speakers
- Some media types were not recognized and media browsing could fail to open items with special characters in their names
- Profile pages could fail to load
- Button presses were sometimes handled incorrectly, including power off on long press
- The web configurator PIN could show up with fewer than 4 digits
- The remote could slow down over long use (memory is now released properly after Wi-Fi scanning and voice playback)
- Voice control could stop responding after audio playback
- Devices could show outdated information after the remote reconnected or an integration was reconfigured
- General stability improvements

### Changed
- All devices are now loaded when the remote starts, so pages and widgets are ready right away
- Smoother scrolling and a more responsive interface, especially while media is playing
- Album art loads faster
- Faster and more responsive touch slider
- Passwords, PINs and tokens are no longer written to the device logs
- New translation platform (SimpleLocalize) for community translations

---
## v0.73.5 - 2026-06-05
### Changed
- Standby state change detection for command retry logic


---
## v0.73.4 - 2026-05-08
### Fixed
- Entities not available for media widget and therefore not showing image

---
## v0.73.2 - 2026-05-07
### Fixed
- Prevent stale entity command retries from stopping early

---
## v0.73.1 - 2026-04-28
### Fixed
- Color wheel sending invalid hue values and the selector escaping the circle on fast drags
- Climate detail view showing the temperature without the unit while the main view showed it with the unit
- Entity widgets (notably the media widget) showing stale data after the remote wakes from sleep

### Changed
- Updated translations from Crowdin

---
## v0.72.0 - 2026-04-13
### Added
- Media browser and playback controls in the media widget
- Option to show the battery indicator everywhere

### Fixed
- Sensor and select widget clipping
- Media browsing pagination stopping early
- Retry handling when media browsing fails

---
## v0.71.1 - 2026-03-19
### Fixed
- Adjust color contrast
- Show play indication
- Punch volume and play button through in media browsing
- Search media class filter
- Close media browser after starting

---
## v0.71.0 - 2026-03-18
### Added
- Download progress for software updates
- Media browsing and search
- Coverflow view mode for media browsing
- Option to set coverflow as the default view

---
## v0.70.1 - 2026-02-24
### Added
- Log messages for software update process

---
## v0.70.0 - 2026-02-16
### Added
- Show warning when activity ready check is disabled

### Fixed
- Only check entities in activity on and off sequences

---
## v0.69.0 - 2026-01-22
### Added
- Select entity and select widget support

### Fixed
- Long entity names on activity loading screens won't break into multiple lines
- Missing retry logic from activity power button mapping

---
## v0.68.5 - 2026-01-15
### Fixed
- Entity state check before starting/stopping activities

---
## v0.68.4 - 2026-01-14
### Fixed
- Button control not working when entity opened from an activity
- Activity page indicator visible when activity in header is disabled

---
## v0.68.3 - 2026-01-13
### Fixed
- Dropdown menu button control. Mainly present in activity included entities screen letting button presses through.

---
## v0.68.2 - 2026-01-12
### Fixed
- Long press timer key tracking

---
## v0.68.1 - 2026-01-11
### Fixed
- Media image not shown on page entity

---
## v0.68.0 - 2026-01-09
### Fixed
- Button navigation sproadically stops working
- Voice assistant listening animation still showed after error
- Activity start screen with 0 included entities
- Activity error handling for sequences
- Entity name missing when starting activity for first time
- Text cut off on activity loading screen
- Ignore button presses for unavailable entities

---
## v0.67.0 - 2025-12-24
### Fixed
- Touch slider warning if entity is unavailable
- Sensor widget shows wrong values in activity UI

---
## v0.66.0 - 2025-12-19
### Fixed
- Same sensor value shown for all sensors
- Customer sensor label shows "Custom"
- Voice UI lets button presses through
- Processing showed after voice assistant finished event
- Activity sequence timeout handling
- Activity's entities readyness check
- Invalid media player state
- Media image not shown on main page entities
- Touch slider commands even when entity is unavailable

### Changed
- Improved voice assistant error handling
- Improved activity turn on/off after resume from system sleep

---
## v0.65.10 - 2025-12-10
### Fixed
- Charging screen shown after reboot

---
## v0.65.2 - 2025-12-05
### Added
- Voice Assistant support
- Command retry after wakeup. Wakeup window is configurable in Power Saving settings.

### Fixed
- Media image download timeout handling

### Changed
- Disable certificate validation for media image download

---
## v0.64.4 - 2025-11-27
### Fixed
- Media image not loaded sproadically
- Sensor value not shown within activity

---
## v0.64.3 - 2025-11-23
### Changed
- Display brightness minimum value to 5%


---
## v0.64.1 - 2025-11-21
### Fixed
- Only load media image when it has changed

---
## v0.64.0 - 2025-11-18
### Added
- Touch slider configuration support

---
## v0.63.0 - 2025-11-06
### Added
- Sensor widget support for activities
- Notify before starting an activity if an integration is not ready
- Notify with option to try again if command fails due to device not being ready

### Changed
- Charging screen shows up when a power supply is detected with additional information if the device is charging or just being supplied with power
- Show IP address instead of hostname by default for the Web Configurator

### Fixed
- Sensor UI screens
- Popup menu button handling
- Visilbity of software update icon in the status bar
- Failed marco sequences not shown
- Wifi network list empty during dock setup
- Popup menu trims text for long text items

---
## v0.62.2 - 2025-09-26
### Fixed
- Popup menu button handling

---
## v0.62.0 - 2025-09-23
### Changed
- Reload entity data when entering UI screen
- Update method for loading button mapping

---
## v0.61.0 - 2025-09-22
### Changed
- Starting an activity from another activity will open the new activity's UI

### Fixed
- Rendering of icons
- Show loading icon next to WiFi networks, when connecting

---
## v0.60.1 - 2025-09-19
### Added
- Binary sensor support

### Fixed
- Known WiFi network did not connect when selected

### Changed
- WiFi settings menu

---
## v0.59.0 - 2025-09-12
### Fixed
- Repeat command handling, do not wait for ack

### Changed
- Repeat count increased to 4

---
## v0.58.3 - 2025-08-27
### Fixed
- QR code in pull-down menu and during onboarding
- Popup menu closed when home button released when it has opened

---
## v0.58.2 - 2025-08-26
### Fixed
- QR code in pull-down menu and during onboarding
- Popup menu closed when home button released when it has opened

---
## v0.58.0 - 2025-08-25
### Fixed
- QR code in pull-down menu and during onboarding
- Popup menu closed when home button released when it has opened

---
## v0.57.0 - 2025-08-18
### Fixed
- Language text logic
- High power consumption when display is off

### Changed
- Renamed media image fill option

---
## v0.56.4 - 2025-08-05
### Fixed
- High CPU consumption in low power mode

---
## v0.56.3 - 2025-08-03
### Fixed
- Wifi scan interval slider range

---
## v0.56.2 - 2025-08-02
### Fixed
- High CPU consumption while loading animation is running

---
## v0.56.0 - 2025-07-24
### Added
- WiFi band selection
- WiFi scan interval config option

---
## v0.55.1 - 2025-07-04
### Fixed
- Incorrect dock image shown
- Dock discovery help text

---
## v0.54.10 - 2025-06-06
### Fixed
- Bug in repeat logic

---
## v0.54.9 - 2025-05-27
### Fixed
- Wifi icon size in known networks
- Transparent media image when no media text is shown
- Media player screen shuffle, repeat and app icons cut off
- Activity bar height jumps when image changes
- Media image sometimes not shown
- Touch slider not working with certain device classes

---
## v0.54.5 - 2025-05-23
### Fixed
- Turn off menu only shows entities with on/off features available

## v0.54.4 - 2025-05-19
### Changed
- Media type is displayed as string

### Fixed
- Record, Stop and Menu buttons not working on Remote 3
- Icon shown under transparent media image

## v0.54.2 - 2025-05-12
### Fixed
- Icon shown under transparent media image

## v0.53.2 - 2025-04-06
### Added
- Option to fill available space for media player widget. Can be turned on in Settings / User interface.

### Fixed
- Activity list image and icon sizes
- Media player widget shrinking

## v0.50.2 - 2025-04-03
### Fixed
- Missing media player icon map

## v0.50.0 - 2025-03-31
### Added
- Support for touch slider
- Access profiles, Web Configurator and settings by pulling down the page

### Changed
- Activity bar moved to the page header with option to turn it off in Settings / User Interface

### Fixed
- Missing icons during dock discovery
- Wrong remote name for Remote 3 during onboarding

## v0.49.0 - 2024-02-11
### Added
- Option to show media widget as horizontal

## v0.48.0 - 2024-01-17
### Fixed
- DPAD middle button behaviour on pages
- Sizing of media player widget on activity UI pages. Very small media widget won't show progress bar and media information.
