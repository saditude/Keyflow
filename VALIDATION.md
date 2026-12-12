# Keyflow 1.0.0 validation

Updated December 11, 2026. Development version: 1.0 (numeric build metadata 1.0.0). Target: Windows 10 / 11, x64.

## AI and human-testing disclosure

**Made with AI. Tested by a human.** This is the maintainer's description of the project: AI assisted development and a human maintainer performed manual testing. It is not a claim that the AI performed a human test. The latest interface, shortcut and physical-input feedback changes need the maintainer's next Windows review before public release.

## Current revision: Reactive UI build 3

- Product version remains **1.0** (numeric metadata 1.0.0); the repository stays private and no public release is created.
- Profile selector painting uses a reusable full-surface buffer and blocks classic default-button/non-client repainting. Popup frames and list rows are buffered as well.
- Toggle and emergency-stop bindings can both be captured. The toggle stays per profile; emergency stop applies across all profiles, rejects output/control conflicts, and restores its previous registration when a requested key is unavailable.
- Physical keyboard, mouse buttons and wheel feedback use current raw-input states, respect reduced motion, and stop listening when minimized, hidden or disabled. Generated Keyflow events are tagged and excluded. No text or input history is stored.
- Cross-compiled the Windows x64 app and native-control test executable. All five portable Linux suites passed: scheduler/profiles, mouse/motion, navigation, feedback/shortcuts and sample profiles.
- [Hosted CI run 48929820360](https://github.com/saditude/Keyflow/actions/runs/48929820360) passed all six Windows tests and all five Linux tests. Windows integration checks passed for selector pixels at 75/100/125/150/200% canvas scale, partial repaints, raw decoding, minimized-state cleanup, shortcut persistence and failed-registration rollback.
- Profile format 3 persists the emergency binding and feedback setting; formats 1 and 2 remain readable, with a one-time pre-upgrade backup.
- Source-based previews are layout renders, not screenshots or measurements of Windows runtime smoothness.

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

**Interactive playback in target apps, visual appearance, screen-reader behavior, fixed-point picking, accessibility-setting integration, presented frame rate, and CPU use still need manual Windows review.** The native control integration test verifies the popup's programmatic behavior and styles. The animation timer targets roughly 60 frame requests per second while needed; this is an implementation target, not a measured frame-rate guarantee. Automated tests do not establish how the app feels on a particular Windows machine.

An earlier Wine/virtual-display check could not run under the execution sandbox. The native Windows control tests now run successfully in GitHub Actions; end-to-end manual input testing remains separate.

Hosted Windows and Linux CI now run in the private repository. Their current results are available on the [Actions page](https://github.com/saditude/Keyflow/actions/workflows/ci.yml). Windows CI exposed a duplicate embedded manifest in the original build configuration; MSVC now uses the manifest already embedded by app.rc instead of generating a second resource. Repository visibility remains private until the maintainer changes it. Hosted workflows and any release status must be checked in GitHub; no public release is created by the local packaging scripts. The executable is unsigned.

## Before describing a release as Windows-tested

Complete [docs/TESTING.md](docs/TESTING.md), including its version-1.0 mouse and motion checklist. Record the commit, Windows build, display scaling, target applications, observed results, and any untested paths. Test in a blank Notepad document/input receiver before applying macros to a working application.
