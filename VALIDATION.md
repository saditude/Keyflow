# Validation record

Prepared December 12, 2026 for private review of **Keyflow 1.0**, package version **1.0.0**, profile format **9**, Help marker **Release prep build 11**.

## AI and human testing

**MADE WITH AI · TESTED BY A HUMAN.** Development is AI-assisted. The maintainer has tested prior review builds and reported the remaining mouse side-button orientation issue. This revision swaps those two visual highlights. The latest physical-button check and final Windows release smoke pass still require the maintainer's review.

Automated test success is separate from human testing. The repository remains private and no publication is authorized by this document.

## Automated coverage

| Environment | Coverage |
| --- | --- |
| Windows x64 / Visual Studio 2022 | Application build, seven portable suites, native Win32 integration, PE/ZIP packaging and artifact creation. |
| Linux / native C++ | Seven portable suites, repository/version/link checks and sample-profile parsing. |
| MinGW-w64 cross-build | Windows x64 executable and locally executed portable suites; cross-compilation alone does not run the Windows app. |

The [Actions history](https://github.com/saditude/Keyflow/actions/workflows/ci.yml) records outcomes for each exact commit. The pre-cleanup Macro hotkeys build 10 passed all eight Windows and seven Linux suites; review the current commit's run before distributing this candidate.

The portable tests cover independent repeat schedules, timed/continuous holds, shared modifiers, sequence recordings and overlaps, optional macro shortcuts, pause/resume, finite/infinite loops, fractional CPS, random timing offset, single/double clicks, mouse paths, migration, invalid-input rejection and sample profiles. Several suites also exercise randomized operations.

The Windows suite uses owned windows and synthetic messages to check actual caption/client geometry, native field positions, composed painting, profile navigation/accessibility, raw-input decoding, shortcut capture/conflict rollback, minimized macro selection, recording suspension, held-modifier variants and tray lifecycle through a controlled Shell boundary. It does not inject input into other applications.

The side-button correction changes only which highlight reads XBUTTON1 versus XBUTTON2. Raw decoding remains unchanged and retains its existing tests. No new test simply mirrors this two-line visual swap.

## Packaging and documentation checks

- Product/CMake/resource/manifest versions match; external Actions remain pinned.
- Local Markdown targets and complete file-guide coverage are checked.
- The packaged input must be a PE32+ x64 executable.
- The user ZIP is checked for integrity, executable byte equality and bundled local documentation targets.
- SHA-256 hashes are generated for the executable and ZIP. User packages omit developer tools and promotional artwork.
- The optional source kit checks archive contents, included build helpers and GitHub configuration.

## Remaining human verification

Use [TESTING.md](docs/TESTING.md) and [RELEASE-CHECKLIST.md](docs/RELEASE-CHECKLIST.md). Record the commit/hash, Windows version, display scaling, input devices, target apps, results and untested paths.

Physical shortcut delivery, actual target acceptance, real Explorer tray behavior, side-button orientation, screen-reader quality, monitor/DPI transitions, compositor presentation, perceived smoothness, frame rate and CPU use are not established by the automated checks. The binary is unsigned; code signing and universal input/security-tool compatibility are not claimed.
