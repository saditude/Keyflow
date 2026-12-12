# Version 1.0 release review

**Status: prepared privately; publication is not authorized.** Product version 1.0, package version 1.0.0, profile format 9. This checklist is a review record, not evidence that unchecked human checks passed.

## Prepared materials

- [x] User-focused README, first-run instructions and detailed user guide.
- [x] A distinct explanation for every repository file and folder guides for source, tests, scripts and assets.
- [x] Proposed release notes with separate explanations of the executable, ZIP and checksums.
- [x] MIT license, compiler/runtime notices, contribution/security guidance and issue templates.
- [x] CI and a manually invoked unpublished-draft workflow; normal pushes do not publish.
- [x] Side-button highlight positions swapped; physical raw-input identifiers retained.

## Verify the exact release candidate

- [ ] Record the final source commit and green Windows/Linux CI run.
- [ ] Extract the user ZIP into a clean directory and follow START-HERE without build tools installed.
- [ ] Perform the Windows smoke pass in [TESTING.md](TESTING.md), including physical side-button feedback and shortcut stop/release behavior.
- [ ] Check full/compact/tray restoration, menus and resize presentation on the maintainer's display and DPI settings.
- [ ] Verify supported profile migration and import/export using a copy of existing settings.
- [ ] Inspect the executable and ZIP hashes and ensure their bytes match the intended toolchain's build.
- [ ] Update [VALIDATION.md](../VALIDATION.md) with the human test environment and results. Keep untested paths explicit.

## Separate publication decision

- [ ] Maintainer approves the source commit and Windows results for version 1.0.
- [ ] Maintainer explicitly approves changing repository visibility.
- [ ] Review repository description/topics and enable private vulnerability reporting when available.
- [ ] Create `v1.0.0` only for the approved commit, then run Prepare draft release.
- [ ] Inspect the unpublished draft's three assets, notes and source tag.
- [ ] Maintainer explicitly approves publication; publish the draft and verify its download links.

Do not turn these unchecked items into claims in the README or release notes. Use [MAINTAINER.md](MAINTAINER.md) for the commands and workflow behavior.
