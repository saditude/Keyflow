# Testing Keyflow

## Automated engine tests

Run the test commands in [BUILDING.md](BUILDING.md). The suite checks independent schedules, holds/releases, modifier ownership, sequence timing and loops, pause/resume, per-key toggles, profile round-trips, malformed settings, hotkey conflicts, a simulated 100-second run, and 50,000 randomized scheduler operations.

The profile-navigation suite checks separators, first-letter matching, wrapping and a 100-profile list. On Windows, `windows_profile_controls` creates the actual controls and exercises mouse/keyboard selection, scrolling to a saved selection, Escape/outside/focus dismissal, themed frame styles and fade completion. It sends messages only to its own windows and does not generate system input, register global hotkeys or load/save user profiles. These automated checks do not judge visual polish or replace human testing.

On a compatible GCC environment, run address and undefined-behavior sanitizers:

```sh
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer tests/core_tests.cpp -o core_tests
./core_tests
```

LeakSanitizer may be unavailable under tracing or some containers. If it fails for that reason, rerun with `ASAN_OPTIONS=detect_leaks=0` and record that leak checking was disabled. Do not describe this as a successful leak check.

## Windows smoke test

Use a blank Notepad document as the initial target. Record the commit/version, Windows version, and display scaling. These are manual checks, not checks the CI workflow claims to perform.

- [ ] Run the executable without installing extra runtime packages.
- [ ] Add A every 1000 ms with a 20 ms hold; focus Notepad and toggle with F6.
- [ ] Add B at a different interval and verify both schedules work independently.
- [ ] Stop with F6, Ctrl+Shift+F10, and the on-screen Stop button.
- [ ] Remap the global hotkey; assign and remove an individual repeat hotkey.
- [ ] Verify hotkey conflicts and output/control-key conflicts produce readable errors.
- [ ] Test a chord, a left/right modifier, arrows, a function key, and number-pad Enter. Test media-key capture only if the keyboard exposes it.
- [ ] Verify the hold duration using the optional probe or another input-event viewer.
- [ ] Run a two-step sequence once, three times, and indefinitely; check delays and cycle gaps.
- [ ] Reorder, edit, and remove sequence steps; include the same key more than once.
- [ ] Return to Keyflow during playback. Verify it pauses, releases generated holds, and resumes appropriately after switching back.
- [ ] Minimize during playback, then close during playback and verify generated holds are released.
- [ ] Create, rename, duplicate, and switch profiles. Restart the app and verify saved values.
- [ ] Import/export each sample profile and verify imports open stopped.
- [ ] Try malformed profile data without replacing a working profile unexpectedly.
- [ ] Check 100%, 150%, and 200% display scaling where available, resizing, and a smaller screen.
- [ ] Verify normal targets work at normal privilege level. Test an elevated target separately if relevant.

Some targets ignore synthetic input; record those as compatibility results rather than assuming engine timing is broken.

## Optional Windows input probe

`tests/input_probe.cpp` creates a small input receiver and writes keyboard events to a CSV file. With MinGW-w64:

```sh
x86_64-w64-mingw32-g++ -std=c++17 -O2 -municode -mwindows -static tests/input_probe.cpp -o input_probe.exe -lshell32
```

Run `input_probe.exe probe.csv` **on Windows**, focus its window, and start a Keyflow rule. Columns are monotonic timestamp in milliseconds, virtual-key code, down flag, raw message lParam, and message extra info. Close the receiver when finished. The probe is a development tool and is not bundled in user releases.

## Reporting results

Update [VALIDATION.md](../VALIDATION.md) with exactly what ran. Include failures and untested paths. A successful build or core test does not by itself validate the Win32 interface, global shortcuts, or SendInput behavior.

## Version 1.0 mouse and motion checks

- [ ] Test left, right, and middle buttons in an input receiver; inspect matching down/up pairs.
- [ ] Verify Single and Double, holds, pair gaps, 1/5/10/25 physical-CPS presets, and finite action counts.
- [ ] Verify start delay begins after target focus and resumes its remaining countdown after editing.
- [ ] Pick a fixed point using the countdown; test cancelling, negative monitor coordinates, display changes, and a point over Keyflow.
- [ ] Stop or close during each phase of a double-click pair; confirm generated button holds are released.
- [ ] Confirm physical click and action counters are distinct for double mode and after interrupted pairs.
- [ ] Inspect hover/press/focus transitions, key selection, sliding tabs, page/capture/notice fades, and click feedback.
- [ ] Check Windows reduced motion and the app toggle; playback timing should remain unchanged.
- [ ] Measure frame time and CPU use while hovering, playing visibly, idle, paused, and minimized. A configured ~60 Hz frame request rate is not a measured presentation rate.
- [ ] Open formats 1–8, verify the pre-v9 backup, save format 9, and import/export each example.

The portable `mouse_and_motion` test checks mouse timing and balanced holds over 50,000 randomized operations, plus bounded/continuous easing and v1/v2 parsing. It does not test native frame presentation or pointer injection.


## Profile-menu review for this development build

- [ ] Confirm the selector, action menu and new/rename dialog match the app's dark palette and spacing.
- [ ] Verify mouse, Tab, Enter, Space, Down, F4, Alt+P and Alt+M entry points.
- [ ] Navigate profiles with arrows, Home/End and first-letter matching; dismiss with Esc and outside clicks.
- [ ] Test 100 profiles and long names; verify mouse-wheel, Home/End and Page Up/Down scrolling and readable ellipsis.
- [ ] Check current-profile and smooth-motion checkmarks, destructive action styling and delete confirmation.
- [ ] Confirm rename, duplicate, delete, import/export and profile switching still preserve the intended data.
- [ ] Use a screen reader to verify accessible menu item names and the selector's current-profile label.
- [ ] Check the menus and name dialog at the Windows scaling levels used for the release.
- [ ] Record the exact build/hash, Windows version and results before calling this newest build human-verified.
- [ ] Open an updated executable while an older Keyflow build is still running; verify the close-the-old-build notice. Close the old window, launch the new file, and check **Help / About Keyflow → Macro hotkeys build 10**.

## Repainting, shortcuts and reactive input (build 3)

- [ ] Tab/Shift+Tab through the selector; click/hold/release, resize and open/close both dropdowns. Check for gray default borders, stale edge pixels or flashes at 75/100/125/150/200% canvas scales and Windows display scaling.
- [ ] Remap Toggle and Emergency stop through the gear options. Restart and verify persistence. Stop repeat keys, a sequence and mouse playback with the new emergency binding.
- [ ] Try a duplicate shortcut, a shortcut owned by another app, and a stop key used by an inactive profile. Verify rejection and restoration of the previous binding.
- [ ] Press/hold/release keys, left/right modifiers, number-pad Enter and several simultaneous keys. A brief tap should remain visible without changing the selected rule.
- [ ] Test left/right/middle and both side mouse buttons, plus the wheel. Verify feedback in the mouse view while another app is focused.
- [ ] Minimize, restore, unplug/replug an input device and disable Live input feedback. Confirm there are no stuck highlights and disabled feedback remains off after restart.
- [ ] Disable Smooth animations and Windows client-area animations; verify immediate state feedback and unchanged macro timing.
- [ ] Load format-1/2 settings; verify the pre-v3 backup, existing profiles and default emergency binding. Check format-3 export/import and local emergency-conflict reporting.

Windows automation checks selector edge pixels and partial repaint consistency, native raw-input decoding, minimize cleanup and shortcut persistence/rollback. It does not replace the physical-device and visual checks above or measure the delivered frame rate.

## Separate recordings and manual macros (build 4)

- [ ] Record two different sequences, stopping with the button and global toggle. Verify separate names/rows and no changes to earlier recordings.
- [ ] Record while another app is focused and while Keyflow is minimized. Verify Stop/Emergency stop still saves and restores the editor.
- [ ] Record overlapping key holds, left/right modifiers and number-pad Enter. Compare measured press starts and releases with playback in the input probe.
- [ ] Cancel a recording, stop an empty recording, and reach the capture limit. Check that no unwanted empty macro is saved and controls are restored.
- [ ] Open each macro's submenu. Replace an existing key, edit milliseconds/hold, add/remove/reorder presses, change loops/gap and rename it. Restart and verify each macro stays independent.
- [ ] Create a macro manually and confirm every editor/playback feature is also available to recordings.
- [ ] Check assigned-key diagonal overlays on Repeat keys, the macro library and an open editor. They should be muted, clipped to each key, clickable, and responsive to physical press feedback.
- [ ] Import old format-1/2/3 settings and verify the pre-v4 backup and converted timing. Check a last-step after-release wait plus cycle gap, finite loops, and overlapping holds after a pause/stop.

The portable macro suite checks exact synthetic recording intervals, holds, simultaneous/overlapping presses, manual parity, independent persistence, stop controls, pause/release ownership, late scheduling and legacy timing conversion. Windows integration exercises recording, minimized-state capture, save/cancel, manual creation and editing an existing press's key/timing using only test-owned messages/data. Physical input timing and perceived visual smoothness still need manual review.

## Proportional window, menus, tray and mouse sequences (build 6)

- [ ] Resize all four edges and corners; verify the complete UI scales with fixed proportions, including text/native fields. Check 100%, 125%, 150% and 200% display scaling and moving between monitors.
- [ ] Hover/click the selector and Profile ···, leave the pointer, Alt+Tab, close a popup and return. No outline box or stale hover edge should remain. Check both animation settings.
- [ ] Verify idle submenus remain open across app switching, dismiss when clicking elsewhere inside Keyflow, and dismiss on app switching during active playback.
- [ ] Open the gear by mouse and Alt+S. Confirm keybind controls, feedback, motion and Help are there; profile actions contain profile management only.
- [ ] On fresh settings, confirm tray mode is OFF. Minimize uses the taskbar and Close exits. Enable tray mode, minimize/close, then restore by the icon. Test right-click Show / Stop all / Exit, tray disable, Explorer restart and restarting the executable while hidden.
- [ ] Confirm Exit while output is active releases held keys/buttons and removes the icon. Confirm failed icon creation keeps the window reachable.
- [ ] Pick a fixed location, switch to Cursor and back, restart and verify the same location. Include `0, 0` and negative coordinates. Name/reuse/delete multiple points; existing macro steps should retain copied coordinates.
- [ ] Record clicks in a harmless target, stop by the toggle/emergency/UI, and verify the saved locations, buttons, holds and waits. Cancel/empty recording creates no saved macro. Record while minimized/hidden and with visual feedback disabled.
- [ ] Create a manual mouse macro. Edit, reorder and remove click and move-only steps; verify single/double/left/right/middle, instant/eased movement, signed X/Y, start delay, finite/infinite loops and cycle gaps.
- [ ] Pause during movement and during each click phase. Verify no stuck button or repeated mouse-down after returning to a target. Change display arrangements and verify off-screen points block Start.
- [ ] Import formats 1–4, inspect the pre-v6 backup, export format 6 and reload with keyboard macros, mouse macros, named points and the tray preference intact.

Native automation exercises owned windows and a fake Shell_NotifyIcon boundary for tray lifecycle checks. The real tray icon, Explorer integration, actual input delivery, monitor/DPI transitions, appearance and smoothness require this manual pass.

## Compact controller, continuous holds and resize presentation (build 7)

- [ ] Drag every edge/corner rapidly and slowly, enlarge/shrink repeatedly, and move between DPI settings. Check the whole frame and native fields for white/black flashes, stale stripes and patchy edges. Inspect with animations both on and off.
- [ ] Check 100/125/150/200% DPI, multiple monitors, restore from minimized/tray, and resize while idle and while output is paused in Keyflow. No unpainted area should be presented; record actual frame behavior before claiming flicker or photosensitivity safety.
- [ ] Use the slim arrow beside Minimize to switch to compact view and back. Check title dragging, thin icon geometry, hover/focus, Tab/Enter/Space activation, screen-reader names, Alt+Space and right-click title menu. Maximize remains unavailable.
- [ ] Confirm all four compact section switches work, selecting one turns others off, switching sections stops old output, turning the selected section off disables playback, and Start/Stop and both hotkeys still work. Check status/counters while another app has focus.
- [ ] Restart in compact view and verify the selected/enabled section and saved profile remain correct. Verify full/compact in-session bounds restore without clipping. Check tray minimize/close/restore/exit in both views.
- [ ] Save Hold key until stopped for a letter, a modifier and a modifier chord. Mix it with timed repeats sharing a modifier. Verify a single down, no periodic re-presses, release on every stop/pause/exit path, and correct resume. Test per-key toggles and removing/disabling a held rule.
- [ ] Uncheck Hold key and confirm timed repeats return. Import formats 1–5, verify the pre-v6 backup, then save/reload/export format 6 with continuous holds and compact section preferences intact.

Automated framebuffer tests use owned windows and synthetic messages. They verify fully painted surfaces and deferred layout; they cannot establish actual DWM presentation timing, display-specific flicker or photosensitivity safety.

## Single title bar, compact targeting and custom timing (build 8)

- [ ] Confirm there is exactly one title strip in full and compact views, with a centered brand, correct height, and the smaller mirrored arrow beside Minimize. Check 100/125/150/200% display scaling, inactive state, keyboard focus, title dragging and all eight resize hit regions.
- [ ] Drag every edge/corner slowly and quickly; reverse direction and stop midway. Check that the dragged corner follows consistently without repeated size jumps, stale pixels or flashes. Repeat across monitors, on restore and with reduced motion. Record actual compositor presentation separately from the automated bitmap checks.
- [ ] Toggle each compact switch and the selected switch off. Verify eased thumb/color transitions, immediate reduced-motion changes and only one enabled section. Confirm switching stops output without starting a new session.
- [ ] Start compact Autoclicker with an external fixed target while Keyflow retains focus. It should run. Move the target onto Keyflow and verify **Paused · inside Keyflow**, no self-clicks and release of generated holds. Repeat with Cursor, another focused app, mouse macros, popups and the tray. Full-size editing and compact keyboard playback should still pause in Keyflow.
- [ ] Hold an activation shortcut and verify **Waiting for release** instead of an editor-pause message. Release it and verify countdown/playback resumes.
- [ ] Set decimal 12.5 CPS, each preset, and 750 CPS with an input receiver. Compare physical clicks and action counts in Single and Double. Verify zero hold taps, adjusted holds/gaps, finite limits and no catch-up burst after a stall. Record measured results rather than assuming the requested rate is delivered.
- [ ] Save 1.5 minutes and 1.5 hours, switch units, enter invalid/zero/over-limit quantities and check useful errors. Verify the exact saved quantity and unit across compact/full view, profiles, tray restore, restart and export/import. Use the deterministic tests for long waits instead of waiting hours during review.
- [ ] Load format-6 settings and verify the pre-v7 backup, original interval, macros, holds, points and tray preferences. Save/reload format 7 without losing decimal quantities.

The Windows integration suite checks actual outer/client geometry to detect an extra native caption, stable corner constraints, native decimal/unit fields, reduced-motion switch settling and persistence. Portable tests cover pause-policy decisions and fractional 750-CPS deadlines. These checks do not measure delivered Windows input rates or presentation smoothness.

## Simple timing, native input placement and random offset (build 9)

- [ ] In Interval mode, confirm Hours/Minutes/Seconds/Millisecs initially show 0/0/0/100, without duplicate text or inputs covering labels. Set 0/1/30/0 and verify the display reads 1 min 30 s. Set 1/30/0/0 and verify 1 h 30 min. Save 1,000 milliseconds and verify it normalizes to one second.
- [ ] Switch between Interval and Custom CPS while editing. The entered numbers should stay in their own fields without conversion into hour fractions. Check decimal CPS and very small valid CPS values: no scientific notation should be generated.
- [ ] Open and close More options. Check Hold, Double-click gap, Actions and Start delay in the lower panel; confirm they remain saved when hidden and no native fields appear in their previous locations. Repeat after tab/profile changes, resizing, DPI changes and compact/tray restoration.
- [ ] Enable 100 ms ± 40 ms and capture action starts in an input receiver. Verify varying intervals within 60–140 ms, allowing for actual Windows scheduling delay. Disable offset and verify regular timing. Test large offsets and very fast Single/Double settings without unbalanced button holds or catch-up bursts.
- [ ] Save random offset, restart, change profile, enter compact view and export/import. Verify both its enabled state and millisecond amount persist. Check it is disabled for old profiles and fresh settings.
- [ ] Load format 7, check the pre-v8 backup and existing speed/points/macros/holds/tray settings, then save format 8. Check invalid offset values are rejected without replacing good settings.

Build 9 replaces build 8's unit-button workflow. Native integration checks actual input rectangles, field visibility and stable mode-switch values; deterministic scheduler tests cover offset variation and balanced events. Live input delivery and visual presentation still need manual Windows review.

## Optional sequence-macro shortcuts (build 10)

- [ ] Assign different shortcuts to two recorded/manual keyboard macros. Check the library labels and editor controls. Start each from another tab, with its section disabled, minimized, compact, and in the tray; verify the intended macro is selected and only one section runs.
- [ ] Press the same shortcut during its macro to stop and release held output. Press another macro's shortcut to replace the session. Check activation-key release, keyboard pause while Keyflow is focused, loop completion, emergency stop, and use during continuous modifier holds.
- [ ] Replace a binding, clear it with ×, and confirm the old key is released for other apps while the macro's steps remain. Play and the global toggle should work without a macro binding.
- [ ] Try duplicates, per-key/global/emergency conflicts, output keys, F12 and a shortcut owned by another app. Confirm readable errors and preservation of the previous binding. Try changing emergency stop to a binding in an inactive profile.
- [ ] Cancel shortcut capture, record a new macro while others have shortcuts, cancel/finish recording, and verify registrations return and control keys are excluded. Empty macros should not play from their shortcut.
- [ ] Switch/copy/delete profiles and delete a macro before another bound macro. Check the remaining shortcuts target the correct macro. Restart and import/export format 9, including both assigned and cleared bindings. Load format 8 and verify no shortcut is assigned and a pre-v9 backup exists.

Portable tests verify the control decisions and persistence. Native integration uses test-owned windows and synthetic messages without input injection. The physical global shortcut and target-app behavior still need this manual pass.
