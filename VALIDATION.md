# Keyflow 1.0.0 validation

Updated December 11, 2026. Development version: 1.0 (numeric build metadata 1.0.0). Target: Windows 10 / 11, x64.

## AI and human-testing disclosure

**Made with AI. Tested by a human.** This is the maintainer's description of the project: AI assisted development and a human maintainer performed manual testing. It is not a claim that the AI performed a human test. The latest macro recording, editor and assigned-key styling changes need the maintainer's next Windows review before public release.

## Current revision: Macro recorder build 4

- Product version remains **1.0**, with the repository private and no public release/tag created.
- Separate named macros are saved per profile. Recorded and manually created macros use the same editor, key replacement, hold/interval fields, modifiers, ordering, loops and cycle gap.
- Recording captures keyboard press/release timing only after Record is clicked. It continues while minimized, saves with Stop/toggle/emergency, cancels explicitly, and excludes control keys. Capture is bounded to 500 presses/one hour. The live-feedback preference remains separate.
- Macro playback supports overlapping holds and press-start intervals, balanced release ownership, pause/resume and no positive-interval catch-up bursts after a delayed wake.
- Assigned unselected keys have a theme-matched muted diagonal overlay, with clipped drawing, retained click targets and physical feedback.
- Cross-compiled the Windows x64 app and native UI test. All six portable suites pass, including recording/manual parity, independent serialization and legacy timing conversion. The existing randomized scheduler test now exercises overlapping sequence holds too.
- [Hosted CI run 48933910352](https://github.com/saditude/Keyflow/actions/runs/48933910352) passed Windows and Linux jobs, including native recording/editor workflow checks. These checks use synthetic data and owned windows; they do not claim human or hardware timing tests.
- Format 4 persists independent macros. Formats 1–3 are backed up and converted with their normal press timing preserved. Existing backups are retained.
- Source-based previews are illustrative layout renders, not Windows runtime screenshots or measured frame-rate results.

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
