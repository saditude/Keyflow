# Maintaining and releasing Keyflow

## Version 1.0

The human maintainer completed review and authorized public distribution on December 12, 2026; see [VALIDATION.md](VALIDATION.md). The repository is [saditude/Keyflow](https://github.com/saditude/Keyflow), branch `main`, and the source and version 1.0 downloads are public.

The interface displays **1.0**. CMake, Windows resources and package filenames use **1.0.0**. Help shows **Version 1.0.0**. Profile format **9** is independent; formats 1–8 migrate with a pre-v9 backup.

## Build a release

1. Follow [BUILDING.md](BUILDING.md), then run `python scripts/check_repository.py`.
2. Run the portable and native Windows tests; check the exact source commit in [Actions](https://github.com/saditude/Keyflow/actions/workflows/ci.yml).
3. Run `python scripts/package_release.py --binary build/Release/Keyflow.exe` for MSVC, or use `--binary dist/Keyflow.exe` for MinGW.
4. Check the executable, extract the ZIP, follow its README and compare both assets against `SHA256SUMS.txt`.
5. Keep [release notes](releases/1.0.0.md), [validation](VALIDATION.md) and the [changelog](../CHANGELOG.md) accurate. Use [TESTING.md](TESTING.md) for behavioral changes.

| Output | Purpose |
| --- | --- |
| `release/Keyflow.exe` | Standalone Windows x64 application. |
| `release/Keyflow-v1.0.0-Windows-x64.zip` | App, quick start, user documentation, samples and redistribution notices. |
| `release/SHA256SUMS.txt` | SHA-256 hashes of the executable and ZIP. |

Generated builds stay out of source control. Developers use the repository or GitHub's source archives; no separate source-kit bundle is needed.

## Protected main

Changes to `main` go through pull requests. The Windows x64 build/eight suites and Linux portable tests/repository checks must pass, the branch must be up to date, and review conversations must be resolved. Force pushes and branch deletion are blocked. The rules apply without a bypass list.

The required approval count is zero for the current single-maintainer project, so the maintainer can merge their own pull requests after the checks pass. Add a reviewer requirement when another active maintainer is available. Use feature branches; do not disable protection for routine edits.

## Future releases

The `v1.0.0` tag and Keyflow 1.0 release are already published. Do not move the tag or silently replace its assets. For a future version, create and push a matching annotated `vMAJOR.MINOR.PATCH` tag at the approved, verified commit.

Manually run **Actions → Prepare draft release** against that tag. The workflow checks the tag/version, builds and tests on Windows, packages the app and creates an **unpublished draft** with the checked-in notes. A normal push or tag does not publish anything. An existing draft is not silently overwritten.

Inspect the draft's three assets, notes, checksums and source commit before publishing. Keep the repository description, topics and security-reporting instructions current. Suggested topics are `windows`, `cpp`, `win32`, `autoclicker`, `keyboard`, `macro`, `automation`.

## Maintain consistent metadata

For a future version, update CMake, numeric/string resource versions, manifest identity, Help, release-note filename and changelog together. The internal BuildId distinguishes an already-running older executable and is independent of the public version.

Preserve the prominent AI/human-review disclosure. Update [FILES.md](FILES.md) when adding, moving or removing files. Use focused commit messages; GitHub's file-list column shows commit history, while the file guide contains lasting explanations.

## Signing and CI

CI has read-only repository permissions, does not persist checkout credentials and pins external actions. The manual draft job alone has the contents-write permission needed for its release.

Binaries are unsigned because paid signing is outside the maintainer's budget. Keep the README's SmartScreen explanation accurate. Do not claim antivirus clearance or measured frame rates without evidence. If signing is added, sign **before** packaging and hashing. Preserve the applicable [runtime notices](../third_party/README.md) for the build toolchain.
