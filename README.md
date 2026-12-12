# Keyflow

> [!IMPORTANT]
> ## MADE WITH AI · TESTED BY A HUMAN
> **Keyflow is built with AI assistance and tested by its human maintainer.**
> Automated checks and the remaining human release review are recorded in [VALIDATION.md](VALIDATION.md).

**Your keys. Your timing.** A native Windows keyboard and mouse autoclicker with editable macros, a compact controller, and a dark lavender interface.

**Windows 10 / 11 · x64 · Version 1.0 · C++17 · MIT License**

![Keyflow Autoclicker interface](docs/assets/keyflow-preview.png)

*Source-based layout preview. Windows fonts and native controls can differ; this image is not runtime test evidence.*

[Quick start](START-HERE.md) · [User guide](docs/USER-GUIDE.md) · [File guide](FILES.md) · [Build](docs/BUILDING.md) · [Release review](docs/RELEASE-CHECKLIST.md)

## Release status and downloads

**Version 1.0 is prepared privately for review. The repository remains private; no public release or tag has been created.**

Use the supplied review download or the artifact from a successful [Build and test](https://github.com/saditude/Keyflow/actions/workflows/ci.yml) run. The planned release has three distinct assets:

| File | Choose it for |
| --- | --- |
| `Keyflow.exe` | The standalone Windows x64 app; no installer or extra runtime download. |
| `Keyflow-v1.0.0-Windows-x64.zip` | The app with first-run instructions, the user guide, example profiles and license notices. Extract it before running. |
| `SHA256SUMS.txt` | Checking the downloaded executable and ZIP with SHA-256. |

The displayed product version is **1.0**; package and Windows metadata use **1.0.0**. Help identifies this review copy as **Release prep build 11**. Fully exit an older copy, including its tray icon if enabled, before starting an updated download. Binaries are currently unsigned.

## What Keyflow does

| Section | Controls |
| --- | --- |
| [Repeat keys](docs/USER-GUIDE.md#repeat-keys) | Pick keys on the keyboard; give each its own interval, hold, modifiers and optional toggle. Continuous holds are supported. |
| [Sequence macro](docs/USER-GUIDE.md#sequence-macros) | Record keys and timing or build steps manually. Edit each saved macro and optionally assign or remove its own hotkey. |
| [Autoclicker](docs/USER-GUIDE.md#autoclicker) | Choose a button, Single/Double, simple duration fields or custom CPS, optional random timing offset, and cursor/fixed-point targeting. |
| [Mouse macro](docs/USER-GUIDE.md#mouse-macros) | Record clicks or build point sequences with editable waits, holds, movement times and loops. |

The compact view keeps Start/Stop, status and four exclusive section switches available. Saved profiles, named points, remappable stop controls, reactive input, optional system tray behavior and reduced-motion support are included. Only one playback section runs at a time.

## First run

1. Run `Keyflow.exe`, select **Repeat keys**, and click **A** on the keyboard.
2. Set **Repeat every** to `1000` ms and **Hold key for** to `20` ms, then click **Add repeat key**.
3. Focus a blank Notepad document and press **F6**. Press F6 again to stop, or use **Ctrl + Shift + F10**.

Open the gear to remap shortcuts. Tray mode is **off by default**. Keyboard playback and full-size mouse editing pause in Keyflow; compact mouse playback pauses when its actual target is inside Keyflow. See the [user guide](docs/USER-GUIDE.md) for the complete behavior.

## Documentation

| Read this | For |
| --- | --- |
| [START-HERE.md](START-HERE.md) | Download contents, first launch, essential controls and saved settings. |
| [User guide](docs/USER-GUIDE.md) | Recording/editing, interval and CPS controls, macro hotkeys, compact view, tray and profiles. |
| [Compatibility](docs/COMPATIBILITY.md) | Focus rules, privilege levels, keyboard layouts and timing limits. |
| [FILES.md](FILES.md) | A distinct explanation of every repository file. GitHub's file-list text shows last commit messages, not per-file descriptions. |
| [Building](docs/BUILDING.md) | Visual Studio and MinGW builds, tests and packaging commands. |
| [Testing and validation](docs/TESTING.md) / [results](VALIDATION.md) | Automated coverage, manual checks and what has actually been verified. |
| [Maintainer guide](docs/MAINTAINER.md) / [release checklist](docs/RELEASE-CHECKLIST.md) | Private review, release assets and the separate publication decision. |

## Build and contribute

On Windows with Visual Studio 2022, a Windows SDK and CMake, run `build-windows.cmd`. On Linux with MinGW-w64 and a native C++ compiler, run `bash build-mingw.sh`. Both helpers build the Windows executable and run the relevant tests. See [BUILDING.md](docs/BUILDING.md) for exact requirements.

Focused contributions are welcome. Follow [CONTRIBUTING.md](CONTRIBUTING.md), the [code of conduct](CODE_OF_CONDUCT.md), and [SECURITY.md](SECURITY.md) for private security reports.

## Privacy and license

Keyflow has no telemetry, update downloader, startup registration or background service. Explicit macro recording stores virtual-key codes and timings in local profiles. Normal live feedback keeps current press states in memory. Details are in the [user guide](docs/USER-GUIDE.md#privacy-and-implementation).

Original application source and project assets use the [MIT License](LICENSE). Preserve [third-party runtime notices](THIRD-PARTY-NOTICES.txt) when distributing a binary. Branding assets and their provenance are described in [branding/README.md](branding/README.md).
