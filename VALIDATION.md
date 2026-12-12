# Keyflow 1.0.0 validation

Updated December 12, 2026. Development version: 1.0 (numeric build metadata 1.0.0). Target: Windows 10 / 11, x64.

## AI and human-testing disclosure

**Made with AI. Tested by a human.** This is the maintainer's description of the project: AI assisted development and a human maintainer performed manual testing. It is not a claim that the AI performed a human test. The latest window, profile control, tray, settings and mouse-macro changes need the maintainer's next Windows review before public release.

## Current revision: Titlebar & CPS build 8

- Product version remains **1.0**, with private development and no public release/tag.
- Main rendering now uses a grow-only reserved bitmap, retains old window pixels until the replacement frame, and composes child windows. Interactive sizing renders native-control stand-ins as part of one canvas; fonts/child geometry are applied together after the drag. UI motion is suspended during the sizing loop.
- A single client-owned 30-DIP title strip replaces the native caption/frame. It centers the brand and contains a smaller, horizontally mirrored compact arrow beside Minimize, unavailable Maximize, and Close. Explicit hit tests preserve edge/corner sizing and dragging; the title menu, keyboard control activation and accessibility names/roles remain.
- Corner constraints project the proposed dimensions onto the fixed canvas ratio, without selecting a new dominant axis from the previous size. A regression check repeats the same proposal after changing the actual window dimensions and checks monotonic growth.
- Compact view has Start/Stop, status/counters, shortcut hints and four exclusive section switches. Thumb positions and colors ease over 200 ms; reduced motion snaps them. Switching section stops output; selecting a section does not auto-start it. View and section enablement persist.
- Compact mouse playback uses the actual cursor, fixed-point or macro target to block clicks into Keyflow. Own foreground focus alone no longer blocks compact mouse output. Keyboard playback and full-size editing retain focus protection. Status distinguishes editor pause, own target and activation-key release.
- Full-size Autoclicker accepts decimal physical CPS and ms/second/minute/hour intervals. The same saved values apply in compact view. The scheduler supports 1 ms–7 day intervals, up to 1,000 physical CPS, instant down/up taps and fractional-period carry between millisecond deadlines, without catch-up bursts. Requested rates are not measured delivery guarantees.
- Repeat rules support continuous holding. The deterministic scheduler emits one down, sleeps without repeat deadlines, releases on pause/stop/toggle and reacquires on resume. Modifier ownership is shared with timed repeats.
- Format 7 adds the mouse timing unit and exact quantity to format 6's continuous holds, compact view and section enablement. Formats 1–6 load with a one-time pre-v7 backup before migration of settings on disk.
- Seven portable suites pass locally, including a deterministic 750-CPS fractional-deadline run, 1,000-CPS single/double instant taps, long intervals, unit persistence, compact target/focus pause decisions, continuous holds, shared modifiers and migration. The Windows executable and native UI test cross-compile. Hosted outcomes for each commit are available in the [Actions history](https://github.com/saditude/Keyflow/actions/workflows/ci.yml).
- Native integration checks now compare actual Windows outer/client dimensions and origins and reject WS_CAPTION. The previous build's bitmap-only title rendering checks missed the separate OS caption visible in the maintainer's screenshot. New checks cover caption-control dimensions, stable corner constraints, native decimal/unit fields, compact switch interpolation/reduced motion and saved timing through view changes. Existing full-frame pixel, deferred layout/allocation, hold, accessibility, profile, tray and macro workflows remain covered.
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
