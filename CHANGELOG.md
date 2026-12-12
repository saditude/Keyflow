# Changelog

## 1.0 development — optional sequence-macro hotkeys (December 12, 2026)

- Added an optional shortcut to each saved keyboard sequence macro. Set or replace it in the editor or selected-macro panel; the adjacent × removes only the shortcut. Bindings save immediately and appear in the library.
- A shortcut selects/starts its macro, stops it if already running, and replaces another automation session while preserving the one-section rule. Active-profile bindings work while minimized, compact or in the tray, and are suspended during recording/capture.
- Added duplicate, output-key, toggle, per-key, emergency and unavailable-Windows-shortcut checks, with rollback to the previous binding. Emergency changes consider inactive profiles too. Deleted macros release/reindex registered shortcuts; stale key messages are ignored. Held-modifier variants include macro shortcuts.
- Profile format 9 stores macro bindings and keeps them through import/export and profile copies. Formats 1–8 load with unassigned macro hotkeys and a pre-v9 backup. Product version remains 1.0 and development stays private.
- Added portable persistence/conflict/dispatch-decision tests and native capture, removal, reservation rollback, minimized selection, recording suspension, held-modifier and deletion/reindex checks.

## 1.0 development — simple timing and random offset (December 12, 2026)

- Replaced the converting unit buttons with separate whole-number Hours, Minutes, Seconds and Millisecs fields, plus a separate Custom CPS option. Switching options leaves the entered fields unchanged. Saved component values normalize into readable durations.
- Added optional random timing offset, disabled by default, with an editable ± millisecond amount. Each action interval varies within the requested range and the valid click-duration/seven-day bounds. Saved offsets apply in compact view too.
- Moved hold duration, double-click gap, action limit and start delay behind More options, keeping the default panel simple.
- Removed scientific notation and long converted hour fractions from the generated UI. Interval mode shows readable durations instead of tiny CPS values.
- Fixed overlapping native inputs by queuing each control once during layout and drawing stand-in text only while the native field is hidden.
- Profile format 8 stores the random-offset setting and amount. Formats 1–7 migrate with a pre-v8 backup. Product version remains 1.0, private development.
- Added deterministic offset bounds/repeatability, balanced double-click, disabled-offset, plain-number, duration-composition, format-7 migration, mode-switch field preservation and actual native-input position checks.

## 1.0 development — single title bar and custom CPS (December 12, 2026)

- Removed the original Windows non-client caption/frame and added explicit dragging/resize hit tests, leaving one 30-DIP themed title strip. Centered the brand and made the compact arrow smaller and horizontally mirrored beside Minimize.
- Made corner sizing independent of the previous window dimensions, avoiding the width/height switching feedback that caused size jumps. Retained buffered rendering and deferred native-control layout.
- Animated compact switch thumbs and colors with reduced-motion support. Kept the exclusive-section behavior.
- Corrected compact mouse pausing: Keyflow having focus alone no longer pauses it; the actual cursor/fixed/macro target inside a Keyflow window still pauses output. Added distinct target and activation-release status messages.
- Added decimal custom CPS and millisecond/second/minute/hour inputs in full view. Saved settings also apply in compact view. CPS counts physical clicks, including two per Double action; interval limits are 1 ms–7 days with up to 1,000 physical CPS. Added instant taps and fractional-period carry without catch-up bursts.
- Profile format 7 retains the timing unit and exact quantity. Formats 1–6 migrate with a pre-v7 backup. Product version remains 1.0 and the repository stays private without a release/tag.
- Added actual client/window geometry, corner stability, native timing controls, switch animation, pause-policy, high-rate scheduling and format-7 persistence checks.

## 1.0 development — compact controller and steady resize (December 12, 2026)

- Reworked resizing to retain complete frames, reserve the back buffer, compose child windows, hide native field/control surfaces during the live sizing loop, and batch layout/font updates when the drag ends. Removed forced discard of old window pixels.
- Added a themed title-bar control group with a thin diagonal compact/expand arrow beside Minimize. Kept close/tray behavior, edge resizing, title dragging, keyboard-accessible controls and an Alt+Space/title-bar menu.
- Added compact view with status, output count, Start/Stop, shortcut hints and four exclusive section switches. A selected section can be disabled; switching sections stops existing playback without starting the new section automatically.
- Added Hold key until stopped to Repeat key settings. Continuous holds use one key-down and balanced release on pause, per-key toggle, emergency stop, section change and exit, including shared modifiers.
- Profile format 6 persists compact-view, section enablement and per-key hold mode; formats 1–5 remain readable with a pre-v6 on-disk backup. Product version stays 1.0, private development.

## 1.0 development — mouse macros and tray (December 12, 2026)

- Rebuilt the profile selector as a custom flat control, with isolated paint/animation state and explicit hover/capture/focus cleanup. Rebuilt Profile ··· with the same stable surfaces, removing the old native outline path.
- Kept overall window resizing, locking width/height together and scaling all content with DPI/work-area-aware bounds.
- Added a gear beside Profile ···. Shortcut capture, feedback, motion and Help live there; the profile menu now holds profile actions only.
- Added optional minimize/close to system tray, OFF by default. Tray right-click offers Show Keyflow, Stop all and Exit Keyflow. Restore, disable, Explorer restart and icon-creation failure paths are handled.
- Idle submenus stay open across app switches and dismiss on an outside click within Keyflow. Active playback dismisses them when app focus changes.
- Renamed Mouse clicker to Autoclicker and removed the repeated stop hint from its Session panel.
- Fixed Cursor → Fixed point so it recalls the previous location. Added named reusable points with deletion.
- Added a Mouse macro tab with separate saved sequences, click recording, manual construction, step replacement/reordering/removal, click/move-only steps, smooth cursor travel, editable waits/holds/pair gaps, loops and start delay.
- Profile format 5 adds this data and tray preferences; formats 1–4 remain readable with a one-time pre-v5 backup. Product version remains 1.0 and the repository stays private.


## 1.0 — In development, unreleased

All current development builds remain version **1.0** until the maintainer is ready to release. Windows resources and build/package metadata use the equivalent numeric version `1.0.0` / `1.0.0.0`.

### Interface

- Sequence macro library with separate saved recordings and a shared editor for recorded/manual macros, including key replacement, millisecond intervals, holds, modifiers, ordering, naming and loops.
- Keyboard recording captures press starts and releases, preserves overlaps, ignores auto-repeat, and stops/saves through the on-screen control or toggle/emergency shortcut. Cancel discards a capture.
- Assigned keys use a muted theme-matched diagonal overlay when not selected, without blocking clicks or live press feedback.

- Profile selector uses a reusable full-surface buffer and suppresses native erase/default-button borders; popup frames and rows are buffered too.
- Physical keyboard keys and mouse buttons/wheel now react with held highlights and eased releases. Live feedback can be disabled and unregisters when the app is hidden or minimized.
- Toggle and emergency-stop shortcuts can both be captured from the main controls or profile actions. The emergency binding is shared across all profiles, checked for conflicts and restored if registration fails.

- Profile selector and actions now share the app's navy surfaces, lavender selection states, thin separators, checkmarks, typography and spacing.
- New/rename profile dialogs use matching fields and buttons.
- Both dropdowns now have fully themed rounded popup frames and a short fade; the remaining native Windows menu border is removed.
- Native list boxes retain accessible item names; keyboard navigation, scrolling and Escape/outside-click dismissal are preserved.
- Opening an updated build while an older one is running now explains how to close the old copy, instead of silently showing its window. Help identifies this revision as **Macro recorder build 4**, while the product stays version 1.0.
- Alt+P opens profiles; Alt+M opens profile actions. The selector supports Tab focus, Enter, Space, Down and F4.
- Eased hover/press/focus effects, sliding tabs, fades and live mouse feedback remain available, with reduced motion respecting Windows settings.

### Features

- Clickable keyboard and physical-key capture, independent repeat intervals and holds, modifiers and per-key toggles.
- Ordered macros with delays, cycle gaps, loop counts and reordering.
- Native mouse clicker with selectable buttons, single/double actions, intervals, holds, delays, finite counts and fixed-point picking.
- Remappable global toggle, Stop all shortcut, local profiles, import/export and recovery copies.
- Profile format 4 stores independent macros and press-start waits. Formats 1–3 remain readable; their single sequences migrate with timing preserved and receive a one-time pre-upgrade backup.
- Event-driven scheduler, on-demand frame clock, reusable drawing buffer and cached fonts.

### Repository

- Prominent **MADE WITH AI · TESTED BY A HUMAN** disclosure at the top of the README.
- Private development repository, version 1.0 throughout; public release preparation is manual.
- MIT license, third-party notices, contribution templates, CI, sample profiles and Windows testing checklist.

### Validation

The Windows x64 executable compiles and the keyboard, mouse/motion and sample-profile tests pass. Human testing is maintainer-reported; the newest interface changes need the maintainer's next Windows review. See [VALIDATION.md](VALIDATION.md).
