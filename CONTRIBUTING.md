# Contributing to Keyflow

Thank you for helping improve the project. Contributions are licensed under the repository's MIT License; submit only work you have the right to contribute. No separate contributor agreement is required.

## Report a bug

Use the bug report template. Include your Keyflow version, Windows version, display scaling, the relevant settings, steps to reproduce, and what you expected to happen. Test keyboard output in a blank Notepad document to distinguish app behavior from a target-specific input restriction.

Do not attach personal profile files, typed text, or screenshots containing private information. Create a small example profile that demonstrates the issue. Follow [SECURITY.md](SECURITY.md) for security reports.

## Make a change

1. Fork the repository and create a branch for one focused change.
2. Follow [BUILDING.md](docs/BUILDING.md) to build locally.
3. Run the existing core tests. Add a meaningful test when changing scheduling or profile parsing.
4. Follow the applicable steps in [TESTING.md](docs/TESTING.md) for interface, hotkey, or input changes.
5. Update user documentation and the Unreleased section of [CHANGELOG.md](CHANGELOG.md) when behavior changes.
6. Open a pull request describing the problem, the resulting behavior, your validation, and any remaining limits.

## Project structure

| Path | Purpose |
| --- | --- |
| `src/main.cpp` | Win32 interface, profile actions, hotkey registration, key capture |
| `src/engine.hpp` | Windows worker thread, waitable timers, input delivery |
| `src/mouse.hpp`, `src/motion.hpp` | Portable mouse scheduler and easing primitives |
| `src/frame_clock.hpp`, `src/ui_mouse.hpp` | On-demand animation clock and mouse interface |
| `src/core.hpp` | Portable scheduler, profile validation, serialization/parser |
| `src/app.rc`, `src/app.manifest` | Windows resources, icon, version, DPI and privilege settings |
| `tests/core_tests.cpp` | Deterministic and randomized scheduler/profile tests |
| `tests/input_probe.cpp` | Optional Windows input-event receiver |
| `scripts/package_release.py` | Validated Windows release ZIP and checksums |
| `scripts/make_source_kit.py` | Source kit with explicit archived build-script checks |
| `.github/workflows` | CI and draft-release automation |

## Implementation expectations

- Keep the portable scheduler independent of Win32, wall clocks, sleeping, and input hooks.
- Release generated holds when stopping, pausing, changing settings, or handling an input failure.
- Keep modifier ownership balanced across concurrent chords.
- Skip missed repetitions; do not replay them in a burst after a stall.
- Bound and validate profile data before replacing the current document.
- Keep the interface responsive and avoid busy-wait loops or permanent keyboard hooks.
- Match the surrounding C++17 style. Do not make unrelated formatting changes.
- Do not commit build products, user settings, credentials, or editor state.

GitHub CI compiles Windows code and runs core tests. It does not replace a manual test of the interface and real input on Windows. State clearly which checks you completed.
