# Keyflow 1.0.0 validation

Updated December 12, 2026. Development version: 1.0 (numeric build metadata 1.0.0). Target: Windows 10 / 11, x64.

## AI and human-testing disclosure

**Made with AI. Tested by a human.** This is the maintainer's description of the project: AI assisted development and a human maintainer performed manual testing. It is not a claim that the AI performed a human test. The latest window, profile control, tray, settings and mouse-macro changes need the maintainer's next Windows review before public release.

## Current revision: Macro hotkeys build 10

- Product version remains **1.0**, with private development and no public release/tag.
- Each sequence macro now has an optional shortcut with assign/replace and clear controls in its editor and selected-macro panel. Active-profile shortcuts select/start their macro, stop that same running macro, and replace another automation session. Recording/capture suspend them; keyboard foreground protection and activation-key release gates are retained.
- Shortcut validation includes all macro bindings before checking output keys. Duplicate, per-key, toggle, emergency, unavailable Windows and inactive-profile emergency conflicts are covered. Registration rolls back on failure, removes cleared/deleted bindings, updates shifted indices and includes held-modifier variants.
- Main rendering now uses a grow-only reserved bitmap, retains old window pixels until the replacement frame, and composes child windows. Interactive sizing renders native-control stand-ins as part of one canvas; fonts/child geometry are applied together after the drag. UI motion is suspended during the sizing loop.
- A single client-owned 30-DIP title strip replaces the native caption/frame. It centers the brand and contains a smaller, horizontally mirrored compact arrow beside Minimize, unavailable Maximize, and Close. Explicit hit tests preserve edge/corner sizing and dragging; the title menu, keyboard control activation and accessibility names/roles remain.
- Corner constraints project the proposed dimensions onto the fixed canvas ratio, without selecting a new dominant axis from the previous size. A regression check repeats the same proposal after changing the actual window dimensions and checks monotonic growth.
- Compact view has Start/Stop, status/counters, shortcut hints and four exclusive section switches. Thumb positions and colors ease over 200 ms; reduced motion snaps them. Switching section stops output; selecting a section does not auto-start it. View and section enablement persist.
- Compact mouse playback uses the actual cursor, fixed-point or macro target to block clicks into Keyflow. Own foreground focus alone no longer blocks compact mouse output. Keyboard playback and full-size editing retain focus protection. Status distinguishes editor pause, own target and activation-key release.
- Full-size Autoclicker now uses whole-number Hours/Minutes/Seconds/Millisecs fields and a separate decimal Custom CPS option. Mode changes do not convert entered fields. Hold, double-click gap, action limit and start delay are under More options. Generated UI numbers use fixed decimal notation or readable durations.
- Optional random offset adds a fresh integer-millisecond adjustment to each action interval and bounds it by the click duration/seven-day limit. It is disabled by default, persists per profile and applies in compact view. Deterministic tests check bounds, repeated/different seeds, disabled behavior, balanced fast double clicks and persistence.
- Native inputs are positioned once per layout, and parent-drawn stand-in text is omitted while the actual field is visible. The earlier bitmap checks did not detect fields placed at stale coordinates; current integration checks compare actual child-window rectangles after repeated resizing and verify hidden advanced inputs stay hidden.
- The scheduler retains 1 ms–7 day intervals, up to 1,000 physical CPS, instant taps and fractional-period carry between millisecond deadlines without catch-up bursts. Requested rates are not measured delivery guarantees.
- Repeat rules support continuous holding. The deterministic scheduler emits one down, sleeps without repeat deadlines, releases on pause/stop/toggle and reacquires on resume. Modifier ownership is shared with timed repeats.
- Format 9 adds optional macro bindings to the existing random-offset settings, mouse timing, holds, compact view and section enablement. Formats 1–8 load with unassigned macro shortcuts and a one-time pre-v9 backup before settings migrate on disk.
- Seven portable suites cover a deterministic 750-CPS fractional-deadline run, 1,000-CPS instant taps, long intervals, fixed-decimal formatting, duration composition, random-offset bounds, persistence, compact pause decisions, holds and migration. The Windows executable and native UI test cross-compile. Hosted outcomes for each commit are available in the [Actions history](https://github.com/saditude/Keyflow/actions/workflows/ci.yml).
- Native integration checks compare Windows outer/client dimensions and origins and reject WS_CAPTION. They cover caption-control dimensions, stable corner constraints, actual input rectangles, interval/CPS field preservation, advanced-option visibility, random-offset controls, compact switch interpolation/reduced motion and saved timing through view changes. Existing frame, deferred layout/allocation, hold, accessibility, profile, tray and macro workflows remain covered.
- Macro-hotkey checks include portable start/stop/ignore decisions, validation, format-8 migration and format-9 round trips. Native checks exercise capture completion, clear/release, blocked-shortcut rollback, minimized selection, recording exclusion/suspension, held-modifier variants and binding reindex after deletion. Synthetic messages select macros with the engine absent; they generate no system input. Real global-key delivery, target output and visual feel remain part of manual review.
- Source previews are illustrative code-layout renders. **Actual desktop-compositor presentation, resize flicker, photosensitivity safety, title-bar feel and hardware/input behavior need the maintainer's Windows review.** Geometry and bitmap checks do not certify those properties.

## Previously completed checks

- Compiled the native application with MinGW-w64 GCC 14, including the new mouse screen, animation frame clock, icon, resources, and DPI/privilege manifest.
- Built using the repository's MinGW helper and cross-compiled the application and all three test executables using CMake.
- Ran all three CMake test suites natively on Linux in Release mode, with assertions enabled: keyboard scheduler/profiles, mouse/motion, and sample profiles.
- Tested independent keyboard intervals, holds and shared modifiers, sequence timing and finite loops, pauses, per-key toggles, parser rejection, and a simulated 100-second run. The keyboard suite includes 50,000 randomized scheduler operations.
- Tested single/double mouse timing, finite counts, signed fixed-point coordinates, start delay, pause/resume, stalled scheduling without bursts, and balanced button releases over 50,000 randomized mouse operations.
- Tested continuous, bounded, monotonic easing and interruption/retargeting. Tested profile format-2 serialization, animation settings, transactional invalid-input rejection, and loading legacy format-1 data.
- Parsed all three shipped example profiles with the real parser. Simulated the finite keyboard sequence and finite mouse-click example to completion.
- Ran the portable keyboard, mouse/motion, and example tests with address and undefined-behavior sanitizers. Leak detection was disabled because this environment is traced; this is not a successful leak-check claim.
- Checked GitHub workflow syntax with actionlint and checked required files, consistent CMake/resource/manifest/help versions, action pins, and relative Markdown links with the repository checker.
- Generated interface previews directly from the source drawing layout. These approximate Windows fonts/native controls and are not screenshots of a running Windows executable.
- Prepared matching branding assets; the two promotional illustrations and their prompts are distinguished from the editable logo/wordmark assets and from UI previews.

Release packaging validates a PE32+ x64 header, ZIP integrity, executable byte equality, license/runtime notice inclusion, and SHA-256 checksums. The source-kit builder verifies every archived source/release file and explicitly requires both convenience build scripts and hidden GitHub workflow files. The previous kit's filename-filter omission is corrected by applying build-directory exclusions only to directory components.

## Windows runtime limits

**Interactive playback in target apps, the real Windows tray/Explorer, visual appearance, screen-reader behavior, fixed-point picking, monitor/DPI transitions, accessibility-setting integration, presented frame rate and CPU use still need manual Windows review.** The native control integration test verifies the popup's programmatic behavior and styles. The animation timer targets roughly 60 frame requests per second while needed; this is an implementation target, not a measured frame-rate guarantee. Automated tests do not establish how the app feels on a particular Windows machine.

An earlier Wine/virtual-display check could not run under the execution sandbox. The native Windows control tests now run successfully in GitHub Actions; end-to-end manual input testing remains separate.

Hosted Windows and Linux CI now run in the private repository. Their current results are available on the [Actions page](https://github.com/saditude/Keyflow/actions/workflows/ci.yml). Windows CI exposed a duplicate embedded manifest in the original build configuration; MSVC now uses the manifest already embedded by app.rc instead of generating a second resource. Repository visibility remains private until the maintainer changes it. Hosted workflows and any release status must be checked in GitHub; no public release is created by the local packaging scripts. The executable is unsigned.

## Before describing a release as Windows-tested

Complete [docs/TESTING.md](docs/TESTING.md), including its version-1.0 mouse and motion checklist. Record the commit, Windows build, display scaling, target applications, observed results, and any untested paths. Test in a blank Notepad document/input receiver before applying macros to a working application.
