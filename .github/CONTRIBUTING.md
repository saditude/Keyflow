# Contributing to Keyflow

Contributions to the original application use the repository's MIT License. Submit work you have the right to contribute; no separate contributor agreement is required. Keep the prominent AI/human-testing disclosure accurate.

## Report a problem

Use the bug report template and include the Help version, Windows version/DPI, target app, relevant settings and a small reproduction. Check ordinary keyboard output in a blank Notepad document before reporting a target-specific restriction as an engine failure.

Use a disposable example instead of private profile files, typed text or screenshots containing personal information. Security issues follow [SECURITY.md](SECURITY.md), rather than a public bug report.

## Submit a change

1. Fork the repository or create a feature branch for one focused change, then open a pull request to `main`. Protected-branch rules require passing Windows/Linux checks and resolved conversations before merging.
2. Follow [BUILDING.md](../docs/BUILDING.md) and run the applicable existing suites. Add meaningful coverage when changing scheduling, parsing, shortcut registration or control behavior.
3. Complete the relevant manual checks in [TESTING.md](../docs/TESTING.md) for Windows input or visual changes.
4. Update the user guide/changelog when behavior changes and [FILES.md](../docs/FILES.md) when files are added or moved.
5. Open a pull request explaining the problem, resulting behavior, checks performed and remaining limits. Label illustrations as source-based previews when they are not runtime captures.

## Source boundaries

Portable models/schedulers accept supplied timestamps and emit events. [engine.hpp](../src/engine.hpp) owns the Windows worker and input delivery. The [source guide](../src/README.md) explains the UI fragments, and [tests/README.md](../tests/README.md) maps the verification layers.

- Keep platform APIs, sleeps and hooks out of deterministic schedulers.
- Release generated holds on stop, pause, profile/section changes and input failure; preserve shared modifier ownership.
- Skip missed repetitions rather than sending catch-up bursts.
- Validate bounded profile data transactionally and retain working shortcuts if registration fails.
- Keep animations on demand and respect reduced motion. Preserve the surrounding C++17 style without unrelated reformatting.
- Do not commit binaries, user settings, credentials, editor state or generated build directories.

GitHub's file-list text is the last commit message for each path. Use specific messages for coherent changes; use the file guide for lasting per-file explanations. Keep version metadata consistent and release publication manual. Repository visibility changes require the maintainer's authorization.

Automated Windows integration does not replace physical input/display review. Report exactly what ran. Follow the [code of conduct](CODE_OF_CONDUCT.md) in all project spaces.
