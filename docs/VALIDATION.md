# Release validation

**Keyflow 1.0 · package version 1.0.0 · profile format 9**

## Human review complete

**MADE WITH AI · TESTED BY A HUMAN.** Development was AI-assisted. On **December 12, 2026**, the human maintainer reported completing hands-on review of the application and finding it clean. No outstanding application issue was reported in that review. The version 1.0 review is recorded as **complete**.

This is a maintainer-reported review, not an independent security audit. A detailed machine, display/DPI and device matrix was not supplied, so this record does not invent those results. The release cleanup changes documentation, repository layout, packaging and version labels; it does not change playback behavior.

## Automated coverage

| Environment | Release checks |
| --- | --- |
| Windows x64 / Visual Studio 2022 | Application build and **8 test suites**: seven portable suites plus native Win32 integration; PE/ZIP packaging and build artifacts. |
| Linux / native C++ | **7 portable suites**, repository/version/link checks and sample-profile parsing. |
| MinGW-w64 cross-build | Windows x64 executable and seven locally executed portable suites; cross-compilation does not run the Windows interface. |

[Build and test](https://github.com/saditude/Keyflow/actions/workflows/ci.yml) records results for each exact source commit. Automated checks and the maintainer's hands-on review are distinct parts of validation.

Portable coverage includes independent repeat schedules, timed/continuous holds, shared modifiers, sequence recordings and overlaps, optional macro shortcuts, pause/resume, loops, fractional CPS, random timing offset, single/double clicks, mouse paths, migration, invalid-input rejection and sample profiles.

Native Windows coverage uses owned windows and synthetic messages for caption/client geometry, field positions, composed painting, profile navigation/accessibility, raw-input decoding, shortcut capture/conflict rollback, minimized macro selection, recording suspension, held-modifier variants and tray lifecycle through a controlled Shell boundary. It does not inject input into other applications.

## Release package checks

- Product, CMake, resource and manifest versions agree; external Actions are pinned.
- Local documentation links and every checked-in file's explanation are checked.
- Packaging accepts only PE32+ Windows x64 executables.
- ZIP integrity, every bundled file's bytes and offline documentation links are verified.
- SHA-256 values identify the supplied executable and ZIP. The ZIP omits build tools, test programs and promotional artwork.

The repeatable physical test procedure is in [TESTING.md](TESTING.md). These automated checks do not measure presented frame rate, CPU use, every hardware/display combination or universal target acceptance. Binaries are unsigned; no antivirus certification is claimed.

## Distribution status

Version 1.0 is published as [Keyflow 1.0](https://github.com/saditude/Keyflow/releases/tag/v1.0.0) with human review complete. The repository remains **private** under the maintainer's existing instruction; only people with repository access can download its release assets. Public repository visibility remains a separate decision. Release steps are in [MAINTAINER.md](MAINTAINER.md).
