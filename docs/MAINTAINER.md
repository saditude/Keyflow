# Publishing and maintaining Keyflow

## Private development repository

The project lives at [saditude/Keyflow](https://github.com/saditude/Keyflow) on the `main` branch. Keep the repository private and all development builds at version **1.0** until the maintainer is ready for release.

To work locally:

```sh
git clone https://github.com/saditude/Keyflow.git
cd Keyflow
```

The repository already contains the README, MIT license, source, build scripts, tests, branding and hidden GitHub configuration. Preserve third-party notices and the prominent **MADE WITH AI · TESTED BY A HUMAN** disclosure.

Issues and Actions are available in the private repository. Check the Actions history for hosted build/test results. A successful automated run does not replace the manual Windows UI review in [TESTING.md](TESTING.md). When the repository becomes public, enable private vulnerability reporting if available.

Repository description: **Minimal Windows keyboard and mouse autoclicker. AI-built, human-tested. Version 1.0 development.** Suggested future topics: `windows`, `cpp`, `win32`, `autoclicker`, `keyboard`, `macro`, `automation`.

## CI

The CI workflow runs on pushes, pull requests, and manual dispatch. Windows builds the GUI and portable tests. Linux runs the portable tests and repository checks. The Windows build artifact is available from the completed workflow run; it is not automatically a published release.

CI has read-only repository permission. Checkout disables persisted Git credentials. Third-party actions are pinned to commit hashes, and Dependabot proposes action updates. Review those updates normally.

## Release only when ready

Keep the displayed app version at **1.0** and numeric build version at **1.0.0** during development. Do not create a tag or public release for routine edits. When the maintainer explicitly decides to release and the Windows smoke test and CI are complete:

```sh
git tag -a v1.0.0 -m "Keyflow 1.0.0"
git push origin v1.0.0
```

After creating the tag, manually run **Actions → Prepare draft release** against that tag. Pushing a tag by itself does not run the release workflow. It checks that the tag matches the CMake version, builds and tests the Windows app, packages it, and creates an **unpublished draft** with the ZIP, standalone executable, and SHA-256 checksums. Tags and source remain private while the repository is private. Changing repository visibility is a separate maintainer decision.

Open **Releases**, review the draft, and publish it when ready. Mark it as a prerelease if runtime testing is incomplete. No automatic publication or code signing is configured.

If the draft already exists, the workflow stops rather than overwriting its assets. Review the existing draft and replace assets deliberately if needed. Automatic source archives come from the tagged repository, which includes the complete application source and license.

## Version hold and future version changes

Until release is explicitly approved by the maintainer, leave all current versions at 1.0 / 1.0.0. For a future version change, update these together:

- `project(Keyflow VERSION ...)` in `CMakeLists.txt`.
- `FILEVERSION`, `PRODUCTVERSION`, and string versions in `src/app.rc`.
- `assemblyIdentity` version in `src/app.manifest`.
- The `KEYFLOW 1.0` help heading in `src/main.cpp` when its displayed version changes.
- `CHANGELOG.md` and the validation record.

The `KEYFLOW 9` **profile file header** is a data-format version, not the application release version. It stores keyboard and mouse macros, named points, fixed-point recall, tray preferences, the emergency binding, feedback preference, compact view, section enablement, continuous hold mode, mouse timing metadata the optional random timing offset and optional sequence-macro hotkeys. Formats 1–8 remain readable and receive a pre-v9 backup before migration; their old sequence timing is converted, not reinterpreted. Do not change the file-format version solely to bump the app version.

Run `python scripts/check_repository.py`, build/test, commit, then create the matching `vMAJOR.MINOR.PATCH` tag. A release workflow accepts only that stable tag shape. Prerelease labels can be set on the draft; prerelease tag syntax is not configured in this initial workflow.

## Checksums and releases

The packaging script writes `SHA256SUMS.txt` for the binary and ZIP. On Windows, compare a downloaded file with:

```powershell
Get-FileHash .\Keyflow.exe -Algorithm SHA256
```

Checksums compare bytes; they do not prove publisher identity. If code signing is added later, sign first, then generate packages and hashes. Never describe a binary as signed or Windows-tested unless those checks were actually completed.
