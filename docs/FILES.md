# Repository file guide

Each checked-in file has a specific responsibility below. Generated builds, personal profiles and release downloads are excluded.

Start with the [project README](../README.md), [quick start](GETTING-STARTED.md) or [build instructions](BUILDING.md). GitHub's adjacent file-list text is the latest commit message; this guide provides the lasting per-file explanation.

## Project files

| File | Responsibility |
| --- | --- |
| [.editorconfig](../.editorconfig) | Shared indentation, encoding and whitespace conventions for editors. |
| [.gitattributes](../.gitattributes) | Git line-ending normalization for source and Windows command scripts. |
| [.gitignore](../.gitignore) | Excludes compiled artifacts, local tools, credentials and private profiles from source control. |
| [CHANGELOG.md](../CHANGELOG.md) | User-facing features and distribution changes for the initial 1.0 release. |
| [CMakeLists.txt](../CMakeLists.txt) | C++17 targets, static runtime selection, Windows libraries and CTest registration. |
| [LICENSE](../LICENSE) | MIT terms for original application source and project assets. |
| [README.md](../README.md) | Project front page with reviewed release status, downloads, features and SmartScreen explanation. |

## GitHub and community

| File | Responsibility |
| --- | --- |
| [.github/CODE_OF_CONDUCT.md](../.github/CODE_OF_CONDUCT.md) | Participation standards, moderation boundaries and private concern reporting. |
| [.github/CONFIGURATION.md](../.github/CONFIGURATION.md) | Explains the GitHub workflows, issue forms, permissions and manual release boundary. |
| [.github/CONTRIBUTING.md](../.github/CONTRIBUTING.md) | How to report defects and submit focused, documented changes. |
| [.github/ISSUE_TEMPLATE/bug_report.yml](../.github/ISSUE_TEMPLATE/bug_report.yml) | Structured defect report with build, Windows/DPI, reproduction and result fields. |
| [.github/ISSUE_TEMPLATE/config.yml](../.github/ISSUE_TEMPLATE/config.yml) | Disables blank issues so the intended report forms are used. |
| [.github/ISSUE_TEMPLATE/feature_request.yml](../.github/ISSUE_TEMPLATE/feature_request.yml) | Enhancement form separating the user problem, proposed behavior and alternatives. |
| [.github/SECURITY.md](../.github/SECURITY.md) | Supported security scope, private reporting and unsigned-binary trust boundaries. |
| [.github/dependabot.yml](../.github/dependabot.yml) | Schedules GitHub Actions dependency-update proposals. |
| [.github/pull_request_template.md](../.github/pull_request_template.md) | Prompts reviewers for the behavior change, validation and version/disclosure checks. |
| [.github/workflows/ci.yml](../.github/workflows/ci.yml) | Builds and tests Windows/Linux, then packages three downloadable Windows artifacts. |
| [.github/workflows/release.yml](../.github/workflows/release.yml) | Manual matching-tag build that creates an unpublished draft from checked-in release notes. |

## Build and packaging tools

| File | Responsibility |
| --- | --- |
| [scripts/README.md](../scripts/README.md) | Commands, inputs and output contracts for repository and packaging tools. |
| [scripts/build-mingw.sh](../scripts/build-mingw.sh) | Linux/MinGW helper that cross-builds Windows and executes portable tests. |
| [scripts/build-windows.cmd](../scripts/build-windows.cmd) | Visual Studio x64 helper that builds, tests and copies the app to dist. |
| [scripts/check_repository.py](../scripts/check_repository.py) | Validates required files, versions, action pins, Markdown targets and file-guide coverage. |
| [scripts/package_release.py](../scripts/package_release.py) | Validates PE32+ x64 input and builds a clean offline user ZIP plus hashes. |

## User and developer documentation

| File | Responsibility |
| --- | --- |
| [docs/BUILDING.md](BUILDING.md) | Required toolchains and exact Windows, cross-build, test and package commands. |
| [docs/COMPATIBILITY.md](COMPATIBILITY.md) | Supported desktop target, focus/privilege/layout behavior and timing limitations. |
| [docs/FILES.md](FILES.md) | This complete per-file explanation index. |
| [docs/GETTING-STARTED.md](GETTING-STARTED.md) | First-run guide, remapped to the root README in the offline Windows ZIP. |
| [docs/MAINTAINER.md](MAINTAINER.md) | Version policy, verified release assets and manual publication steps. |
| [docs/MOUSE-AND-MOTION.md](MOUSE-AND-MOTION.md) | Detailed click/range/random-offset reference, fixed targets, feedback and settings migration. |
| [docs/README.md](README.md) | Documentation index routing users, contributors and maintainers to the right guide. |
| [docs/TESTING.md](TESTING.md) | Current automated commands and consolidated physical Windows release smoke checklist. |
| [docs/USER-GUIDE.md](USER-GUIDE.md) | Complete app controls: repeat keys, recordings, click timing, hotkeys, profiles, tray and compact view. |
| [docs/VALIDATION.md](VALIDATION.md) | Completed maintainer review, automated coverage, package checks and distribution status. |
| [docs/releases/1.0.0.md](releases/1.0.0.md) | Version 1.0 release notes with distinct asset descriptions and unsigned-build explanation. |

## Branding

| File | Responsibility |
| --- | --- |
| [docs/branding/README.md](branding/README.md) | Editable logo uses, app icon location, theme palette and asset licensing. |
| [docs/branding/keyflow-mark.svg](branding/keyflow-mark.svg) | Editable lavender K keycap vector for logos and avatars. |
| [docs/branding/keyflow-wordmark-dark.svg](branding/keyflow-wordmark-dark.svg) | Outlined editable wordmark with light lettering for dark backgrounds. |
| [docs/branding/keyflow-wordmark-light.svg](branding/keyflow-wordmark-light.svg) | Outlined editable wordmark with dark lettering for light backgrounds. |

## Interface previews

| File | Responsibility |
| --- | --- |
| [docs/assets/README.md](assets/README.md) | Preview-by-preview purpose and the difference between illustrations and runtime evidence. |
| [docs/assets/keyflow-compact-preview.png](assets/keyflow-compact-preview.png) | Raster source-layout preview of the small playback controller and exclusive section switches. |
| [docs/assets/keyflow-compact-preview.svg](assets/keyflow-compact-preview.svg) | Editable vector companion showing the small playback controller and exclusive section switches. |
| [docs/assets/keyflow-keyboard-preview.png](assets/keyflow-keyboard-preview.png) | Raster source-layout preview of repeat-key editing and keyboard selection. |
| [docs/assets/keyflow-macro-editor-preview.png](assets/keyflow-macro-editor-preview.png) | Raster source-layout preview of per-press timing, holds and the selected macro hotkey. |
| [docs/assets/keyflow-macro-editor-preview.svg](assets/keyflow-macro-editor-preview.svg) | Editable vector companion showing per-press timing, holds and the selected macro hotkey. |
| [docs/assets/keyflow-macro-library-preview.png](assets/keyflow-macro-library-preview.png) | Raster source-layout preview of independent saved keyboard macros and their optional shortcuts. |
| [docs/assets/keyflow-macro-library-preview.svg](assets/keyflow-macro-library-preview.svg) | Editable vector companion showing independent saved keyboard macros and their optional shortcuts. |
| [docs/assets/keyflow-mouse-macro-preview.png](assets/keyflow-mouse-macro-preview.png) | Raster source-layout preview of point/movement sequences and mouse step settings. |
| [docs/assets/keyflow-mouse-macro-preview.svg](assets/keyflow-mouse-macro-preview.svg) | Editable vector companion showing point/movement sequences and mouse step settings. |
| [docs/assets/keyflow-options-preview.png](assets/keyflow-options-preview.png) | Raster source-layout preview of gear options, remappable controls and tray preferences. |
| [docs/assets/keyflow-options-preview.svg](assets/keyflow-options-preview.svg) | Editable vector companion showing gear options, remappable controls and tray preferences. |
| [docs/assets/keyflow-preview.png](assets/keyflow-preview.png) | Raster source-layout preview of full Autoclicker controls and the simple interval/random-offset panel. |
| [docs/assets/keyflow-profile-menu-preview.png](assets/keyflow-profile-menu-preview.png) | Raster source-layout preview of themed profile selection and management actions. |
| [docs/assets/keyflow-profile-menu-preview.svg](assets/keyflow-profile-menu-preview.svg) | Editable vector companion showing themed profile selection and management actions. |

## Example profiles

| File | Responsibility |
| --- | --- |
| [examples/README.md](../examples/README.md) | Explains all four samples, their expected behavior and legacy-format migration. |
| [examples/independent-repeats.kfp](../examples/independent-repeats.kfp) | Three independently timed keyboard repeat rules with optional per-key toggles. |
| [examples/mouse-clicker.kfp](../examples/mouse-clicker.kfp) | Finite cursor-following left-click configuration with a start delay. |
| [examples/mouse-point-sequence.kfp](../examples/mouse-point-sequence.kfp) | Click/move waypoint example whose coordinates must be adapted to the desktop. |
| [examples/two-step-sequence.kfp](../examples/two-step-sequence.kfp) | Finite two-key legacy sequence used to demonstrate preserved timing on migration. |

## Application source

| File | Responsibility |
| --- | --- |
| [src/README.md](../src/README.md) | Source-layer overview and the shared-namespace UI-header convention. |
| [src/app.manifest](../src/app.manifest) | Declares DPI awareness, supported Windows behavior and normal-user privileges. |
| [src/app.rc](../src/app.rc) | Embeds the executable icon, manifest and Windows product/build metadata. |
| [src/core.hpp](../src/core.hpp) | Profile models, keyboard scheduler, modifier ownership, validation and format-9 persistence. |
| [src/engine.hpp](../src/engine.hpp) | Windows worker, deadline waits, pause checks and generated keyboard/mouse event delivery. |
| [src/frame_clock.hpp](../src/frame_clock.hpp) | One-shot frame-request worker that sleeps when visual motion settles. |
| [src/input_events.hpp](../src/input_events.hpp) | Raw-input registration/decoding and routing to feedback or explicit recorders. |
| [src/input_feedback.hpp](../src/input_feedback.hpp) | Current key/button/wheel states and brief-tap/release visual timing. |
| [src/keyflow.ico](../src/keyflow.ico) | Runtime icon resource referenced by app.rc. |
| [src/macro_actions.hpp](../src/macro_actions.hpp) | Create/open/record/rename/delete keyboard macros and assign/dispatch removable shortcuts. |
| [src/main.cpp](../src/main.cpp) | Application entry, main Win32 message loop, editor layout, hotkeys and shared UI state. |
| [src/motion.hpp](../src/motion.hpp) | Bounded easing/tween primitives used by interface transitions. |
| [src/mouse.hpp](../src/mouse.hpp) | Autoclicker settings, readable timing helpers, fractional/CPS scheduling and random offset. |
| [src/mouse_macro.hpp](../src/mouse_macro.hpp) | Saved mouse points, sequential click/move scheduler and explicit mouse recording. |
| [src/mouse_macro_actions.hpp](../src/mouse_macro_actions.hpp) | Mouse macro editing/recording plus named-point save, selection and deletion. |
| [src/paint_buffer.hpp](../src/paint_buffer.hpp) | Reusable grow-only GDI backing surface for complete buffered frames. |
| [src/playback_policy.hpp](../src/playback_policy.hpp) | Pure decision rules for editor, own-target and activation-key pauses. |
| [src/profile_accessibility.hpp](../src/profile_accessibility.hpp) | Accessible names, roles and states for custom profile/window controls. |
| [src/profile_menu_model.hpp](../src/profile_menu_model.hpp) | Portable menu-row search, separator skipping and selection navigation. |
| [src/sequence_recorder.hpp](../src/sequence_recorder.hpp) | Captures physical key starts/releases into independent editable sequence macros. |
| [src/ui_macros.hpp](../src/ui_macros.hpp) | Keyboard macro library, optional shortcut controls and assigned-key overlays. |
| [src/ui_mouse.hpp](../src/ui_mouse.hpp) | Autoclicker drawing/editor, point picking and physical-button highlight placement. |
| [src/ui_mouse_macros.hpp](../src/ui_mouse_macros.hpp) | Mouse sequence library/path preview and click/movement step editor. |
| [src/ui_profile_popup.hpp](../src/ui_profile_popup.hpp) | Themed popup frames/lists, navigation, dismissal and reduced-motion fades. |
| [src/ui_profiles.hpp](../src/ui_profiles.hpp) | Profile selector/action rendering, interaction cleanup and keyboard entry points. |
| [src/ui_settings.hpp](../src/ui_settings.hpp) | Gear menu, shortcut options and optional system-tray lifecycle/menu. |
| [src/ui_window.hpp](../src/ui_window.hpp) | Custom title controls, compact controller, exclusive section switches and view restoration. |
| [src/window_geometry.hpp](../src/window_geometry.hpp) | DPI/work-area bounds, proportional size constraints and caption/resize hit testing. |

## Verification

| File | Responsibility |
| --- | --- |
| [tests/README.md](../tests/README.md) | Maps all CTest suites and distinguishes automation from physical Windows review. |
| [tests/caption_rate_tests.hpp](../tests/caption_rate_tests.hpp) | Actual client/caption geometry, stable corner sizing and simple timing-field placement. |
| [tests/compact_resize_tests.hpp](../tests/compact_resize_tests.hpp) | Compact restoration/switches, continuous holds and composed resize-frame checks. |
| [tests/core_tests.cpp](../tests/core_tests.cpp) | Keyboard timing, ownership, continuous holds, stop behavior and profile rejection tests. |
| [tests/example_profiles.cpp](../tests/example_profiles.cpp) | Parses shipped samples with the real parser and runs finite examples to completion. |
| [tests/input_feedback_tests.cpp](../tests/input_feedback_tests.cpp) | Held/tap/wheel feedback settling and cross-profile emergency/conflict persistence. |
| [tests/input_probe.cpp](../tests/input_probe.cpp) | Optional manual Windows keyboard-event receiver; excluded from user downloads. |
| [tests/macro_hotkey_tests.hpp](../tests/macro_hotkey_tests.hpp) | Capture/clear/rollback, profile/minimized dispatch, held modifiers and deleted-binding reindex. |
| [tests/mouse_macro_tests.cpp](../tests/mouse_macro_tests.cpp) | Mouse-path playback/recording, saved points, interruption ownership and preference migration. |
| [tests/mouse_motion_tests.cpp](../tests/mouse_motion_tests.cpp) | Mouse click phases, long/fractional intervals, random offset and easing regression coverage. |
| [tests/profile_menu_tests.cpp](../tests/profile_menu_tests.cpp) | Portable first-letter search, wrapping, separators and long-list navigation. |
| [tests/sequence_macro_tests.cpp](../tests/sequence_macro_tests.cpp) | Recording/manual parity, overlapping holds, loops, legacy timing and macro hotkey decisions. |
| [tests/window_settings_tests.hpp](../tests/window_settings_tests.hpp) | Proportional window, hover/accessibility, options, points, mouse macros and controlled tray checks. |
| [tests/windows_ui_tests.cpp](../tests/windows_ui_tests.cpp) | Native integration entry point and owned-window controls, painting and raw-input checks. |

## Redistribution notices

| File | Responsibility |
| --- | --- |
| [third_party/GCC-runtime-copyright.txt](../third_party/GCC-runtime-copyright.txt) | GCC runtime distributor notices and Runtime Library Exception references. |
| [third_party/GPL-3.txt](../third_party/GPL-3.txt) | GPLv3 license text referenced by the included GCC runtime notices. |
| [third_party/MinGW-w64-copyright.txt](../third_party/MinGW-w64-copyright.txt) | MinGW-w64/runtime/threading copyright and license collection. |
| [third_party/NOTICES.txt](../third_party/NOTICES.txt) | Toolchain-specific redistribution summary distinguishing MinGW and MSVC runtime obligations. |
| [third_party/README.md](../third_party/README.md) | Explains which toolchain notice collections accompany compiled distributions. |
