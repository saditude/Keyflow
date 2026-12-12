# Changelog

User-facing changes are listed here. Detailed development history is available in the repository commits.

## 1.0.0 — 2026-12-12

Initial release published with the maintainer's human review complete. The repository and release remain private; public visibility is a separate decision.

### Keyboard

- Independent repeat intervals, timed and continuous holds, modifiers, physical-key capture and optional per-key toggles.
- Separate recorded/manual sequence macros with editable press-start timing, overlapping holds, reordering, loops and optional removable macro hotkeys.
- Remappable global toggle and emergency stop with conflict checks and balanced releases.

### Mouse

- Single/double left, right or middle clicks; simple duration fields or custom CPS; optional random timing offset, action limits and start delay.
- Remembered fixed targets and named saved points, plus recorded/manual mouse macros with waits and smooth movement.
- Reactive mouse feedback includes corrected side-button highlight positions.

### Interface

- Dark lavender theme, eased interaction feedback, reactive physical keys/mouse and reduced-motion support.
- One custom title bar, proportional resizing and a compact controller with exclusive section switches.
- Profile management, optional system tray behavior and saved settings. Tray behavior is disabled by default.

### Distribution

- Portable Windows x64 executable, documented user ZIP, SHA-256 checksums, source and MIT license.
- Offline quick-start README, full user guide, example profiles and runtime notices in the user ZIP; developer tools remain in the source tree.
- Prominent **MADE WITH AI · TESTED BY A HUMAN** disclosure and a completed human-review record alongside automated test coverage.
- Profile format 9; formats 1–8 remain readable with a one-time backup before migration.
