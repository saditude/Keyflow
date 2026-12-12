# Publishing and maintaining Keyflow

## First repository setup

1. Create an empty **private** GitHub repository, for example `Keyflow`. Keep it private until the maintainer is ready for release. Do not add another license or generated README.
2. Extract the supplied source ZIP and work inside its `Keyflow` folder. Upload **all** files and directories, including `.github`, `.gitignore`, and `.gitattributes`, or use Git as shown below.
3. Keep the MIT license unless you deliberately choose a different licensing arrangement for work you control. The default notice uses `Keyflow contributors`; a personal name is not required to use this prepared package. Preserve third-party notices.
4. Enable Issues and GitHub Actions. Enable private vulnerability reporting if available so the security policy has a private reporting route.
5. Run the Windows smoke test in [TESTING.md](TESTING.md) and update [VALIDATION.md](../VALIDATION.md). The interface preview is source-based; replace it with a clearly labeled real screenshot when available.
6. Let CI finish before creating the first version tag. Hosted workflows have not been executed as part of preparing this archive.

Using Git from the repository folder:

```sh
git init -b main
git add .
git commit -m "Prepare Keyflow 1.0 development source"
git remote add origin https://github.com/saditude/Keyflow.git
git push -u origin main
```

Replace `https://github.com/saditude/Keyflow.git` with the URL shown by GitHub. No account name or repository URL is hard-coded into the workflows. The remote is not created or pushed by any local build script.

Suggested repository description: **Minimal Windows keyboard and mouse autoclicker. AI-built, human-tested. Version 1.0 development.** Optional topics: `windows`, `cpp`, `win32`, `autoclicker`, `keyboard`, `macro`, `automation`.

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

The `KEYFLOW 2` **profile file header** is a format version, not the application release version. Do not change it just to bump an app version.

Run `python scripts/check_repository.py`, build/test, commit, then create the matching `vMAJOR.MINOR.PATCH` tag. A release workflow accepts only that stable tag shape. Prerelease labels can be set on the draft; prerelease tag syntax is not configured in this initial workflow.

## Checksums and releases

The packaging script writes `SHA256SUMS.txt` for the binary and ZIP. On Windows, compare a downloaded file with:

```powershell
Get-FileHash .\Keyflow.exe -Algorithm SHA256
```

Checksums compare bytes; they do not prove publisher identity. If code signing is added later, sign first, then generate packages and hashes. Never describe a binary as signed or Windows-tested unless those checks were actually completed.
