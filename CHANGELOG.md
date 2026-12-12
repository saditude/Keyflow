# Changelog

## 1.0 — In development, unreleased

All current development builds remain version **1.0** until the maintainer is ready to release. Windows resources and build/package metadata use the equivalent numeric version `1.0.0` / `1.0.0.0`.

### Interface

- Profile selector and actions now share the app's navy surfaces, lavender selection states, thin separators, checkmarks, typography and spacing.
- New/rename profile dialogs use matching fields and buttons.
- Both dropdowns now have fully themed rounded popup frames and a short fade; the remaining native Windows menu border is removed.
- Native list boxes retain accessible item names; keyboard navigation, scrolling and Escape/outside-click dismissal are preserved.
- Opening an updated build while an older one is running now explains how to close the old copy, instead of silently showing its window. Help identifies this revision as **Profile UI build 2**, while the product stays version 1.0.
- Alt+P opens profiles; Alt+M opens profile actions. The selector supports Tab focus, Enter, Space, Down and F4.
- Eased hover/press/focus effects, sliding tabs, fades and live mouse feedback remain available, with reduced motion respecting Windows settings.

### Features

- Clickable keyboard and physical-key capture, independent repeat intervals and holds, modifiers and per-key toggles.
- Ordered macros with delays, cycle gaps, loop counts and reordering.
- Native mouse clicker with selectable buttons, single/double actions, intervals, holds, delays, finite counts and fixed-point picking.
- Remappable global toggle, Stop all shortcut, local profiles, import/export and recovery copies.
- Profile format 2 supports mouse settings and animations, with legacy format-1 import and a one-time backup.
- Event-driven scheduler, on-demand frame clock, reusable drawing buffer and cached fonts.

### Repository

- Prominent **MADE WITH AI · TESTED BY A HUMAN** disclosure at the top of the README.
- Private development repository, version 1.0 throughout; public release preparation is manual.
- MIT license, third-party notices, contribution templates, CI, sample profiles and Windows testing checklist.

### Validation

The Windows x64 executable compiles and the keyboard, mouse/motion and sample-profile tests pass. Human testing is maintainer-reported; the newest interface changes need the maintainer's next Windows review. See [VALIDATION.md](VALIDATION.md).
