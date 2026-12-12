# Maintaining and releasing Keyflow

## Current state

The project is [saditude/Keyflow](https://github.com/saditude/Keyflow), branch `main`. **Keep it private for review.** Version 1.0 packages can be prepared without creating a tag, a GitHub release or changing visibility.

The application displays **1.0**. CMake, Windows resources and package filenames use **1.0.0**. The review executable identifies itself as **Release prep build 11** in Help. Profile format **9** is independent of those product numbers; formats 1–8 migrate with a pre-v9 backup.

## Prepare a review build

1. Follow [BUILDING.md](BUILDING.md) and run `python scripts/check_repository.py`.
2. Run the portable tests and the Windows build/integration tests. Review the exact commit in [Actions](https://github.com/saditude/Keyflow/actions/workflows/ci.yml).
3. Package with `python scripts/package_release.py --binary build/Release/Keyflow.exe` for MSVC, or `--binary dist/Keyflow.exe` for MinGW.
4. Inspect the three output assets listed below. Record manual results using [TESTING.md](TESTING.md) and [VALIDATION.md](../VALIDATION.md).
5. Review [the proposed release notes](releases/1.0.0.md) and complete [RELEASE-CHECKLIST.md](RELEASE-CHECKLIST.md).

No publication follows from these commands. Generated binaries stay out of source control.

| Output | Purpose |
| --- | --- |
| `release/Keyflow.exe` | Standalone Windows x64 application. |
| `release/Keyflow-v1.0.0-Windows-x64.zip` | Application, quick start, user documentation, sample profiles and redistribution notices. |
| `release/SHA256SUMS.txt` | SHA-256 hashes of the executable and ZIP. |

The end-user ZIP intentionally excludes build tools, test sources and promotional artwork. The source repository and GitHub source archives serve developers. The optional source-kit script is documented in [scripts/README.md](../scripts/README.md).

## Publish only after explicit approval

Keep the repository private until the maintainer approves both visibility and publication. Once the exact commit, manual review and CI are approved:

```sh
git tag -a v1.0.0 -m "Keyflow 1.0.0"
git push origin v1.0.0
```

Manually run **Actions → Prepare draft release** against that tag. The workflow verifies the version, builds/tests on Windows, packages the app and creates an **unpublished draft** using the checked-in release notes. A push or tag alone does not create a release. Review its assets, hashes, notes and source commit before publishing.

If a draft already exists, the workflow stops rather than overwriting it. Edit that draft deliberately. Repository visibility is a separate setting; review security reporting and repository metadata before making it public.

## Keep metadata consistent

For a future version change, update CMake, both numeric/string versions in `src/app.rc`, the assembly identity in `src/app.manifest`, Help, release-note filename and changelog together. Leave version 1.0 unchanged during this review.

Preserve the prominent AI/human-testing disclosure. Update [FILES.md](../FILES.md) when adding or moving a file. GitHub's file-list text is the latest commit message for that path, so write focused commit messages; per-file explanations belong in the file guide and folder READMEs. Do not rewrite published commit history just to change that column.

The repository description should accurately identify a native Windows keyboard/mouse autoclicker with editable macros. Suggested topics are `windows`, `cpp`, `win32`, `autoclicker`, `keyboard`, `macro`, `automation`. Do not claim code signing, antivirus clearance or measured frame rates without evidence.

## CI and trust

CI builds on Windows and runs portable tests on Linux. It uses read-only repository permissions, disables persisted checkout credentials and pins external actions. The manually invoked release job has the write permission needed for its draft.

Binaries are unsigned. If signing is introduced, sign the executable before packaging and hashing. Compare hashes using `Get-FileHash .\Keyflow.exe -Algorithm SHA256`. Hashes identify bytes, not publisher identity. Preserve [runtime notices](../third_party/README.md) for the toolchain used.
