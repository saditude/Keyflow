# Keyflow

**Your keys. Your timing.** A native Windows keyboard and mouse autoclicker with editable macros, a compact controller, and a dark lavender interface.

**Windows 10 / 11 · x64 · Version 1.0 · C++17 · MIT License**

> [!IMPORTANT]
> **MADE WITH AI · TESTED BY A HUMAN**
>
> Keyflow was developed with AI assistance. Its human maintainer completed hands-on review on **December 12, 2026**. See the [validation record](docs/VALIDATION.md) for the review and automated test coverage.

![Keyflow Autoclicker interface](docs/assets/keyflow-preview.png)

*Source-based interface preview; Windows fonts and native controls may differ.*

[Quick start](docs/GETTING-STARTED.md) · [User guide](docs/USER-GUIDE.md) · [Build from source](docs/BUILDING.md) · [Changelog](CHANGELOG.md)

## Download and run

**Keyflow 1.0 is available as a [GitHub release](https://github.com/saditude/Keyflow/releases/tag/v1.0.0).** The maintainer's human review is complete. Source and Windows downloads are public; no repository invitation is needed.

| File | Purpose |
| --- | --- |
| [Keyflow-v1.0.0-Windows-x64.zip](https://github.com/saditude/Keyflow/releases/download/v1.0.0/Keyflow-v1.0.0-Windows-x64.zip) | Recommended: the app, quick start, full user guide, examples and license notices. Extract it, then open `Keyflow.exe`. |
| [Keyflow.exe](https://github.com/saditude/Keyflow/releases/download/v1.0.0/Keyflow.exe) | Standalone Windows x64 application. No installer or separate runtime download. |
| [SHA256SUMS.txt](https://github.com/saditude/Keyflow/releases/download/v1.0.0/SHA256SUMS.txt) | SHA-256 checksums for the executable and ZIP. |

The app displays **1.0**; Windows and package metadata use **1.0.0**. Fully exit an older copy, including its tray icon if enabled, before starting an updated download. Existing supported profiles are retained.

## Windows SmartScreen warning

Keyflow is a local keyboard and mouse automation utility. It was built to automate input, with **no telemetry, network communication, update downloader, startup registration or background service**. Explicit macro recordings and profiles stay on your computer.

**The executable is unsigned because paid code signing is outside the maintainer's budget.** Windows may show **“Windows protected your PC”** when a downloaded file or publisher has little established reputation. That message alone does not mean a virus was detected. Microsoft's [SmartScreen explanation](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation) describes how signing and file reputation affect this warning.

The source and build instructions are available for inspection, and the maintainer has reviewed and tested the app. Check the download's origin and compare its hash with `SHA256SUMS.txt`. This project does not claim antivirus certification or an independent security audit; a checksum verifies matching bytes, not whether a program is safe. You do not need to disable Windows security to use this project.

## Features

| Section | What you can do |
| --- | --- |
| [Repeat keys](docs/USER-GUIDE.md#repeat-keys) | Give each key its own interval, hold, modifiers and optional toggle. Hold a key continuously until stopped. |
| [Sequence macro](docs/USER-GUIDE.md#sequence-macros) | Record keys and timing or add steps manually. Edit every saved macro and optionally assign or remove its own hotkey. |
| [Autoclicker](docs/USER-GUIDE.md#autoclicker) | Choose a mouse button, single/double clicks, simple duration fields or custom CPS, random timing offset, and cursor/fixed-point targeting. |
| [Mouse macro](docs/USER-GUIDE.md#mouse-macros) | Record clicks or build point sequences with editable waits, holds, movement times and loops. |

Compact view keeps Start/Stop, status and four exclusive section switches available. Profiles, named points, remappable stop controls, reactive input, optional system tray behavior and reduced-motion support are included. One playback section runs at a time.

## First macro

1. Open **Repeat keys**, click **A**, set **Repeat every** to `1000` ms and **Hold key for** to `20` ms.
2. Click **Add repeat key** and focus a blank Notepad document.
3. Press **F6** to start, then F6 again to stop. **Ctrl + Shift + F10** is the default emergency stop.

Use the gear to change either shortcut. Tray mode is **off by default**. Keyboard playback and full-size mouse editing pause in Keyflow; compact mouse playback pauses when its actual target is inside Keyflow. The [user guide](docs/USER-GUIDE.md) explains recording, editing, timing and all focus rules.

Profiles save locally to `%LOCALAPPDATA%\Keyflow\profiles.kfp`. Use **Profile ··· → Export profile** to make a portable backup or share a setup.

## Build and contribute

With Visual Studio 2022, a Windows SDK and CMake installed, run `scripts\build-windows.cmd` from the repository root. On Linux with MinGW-w64 and a native C++ compiler, run `bash scripts/build-mingw.sh`. Both helpers build the Windows executable and run the relevant tests.

See [Building](docs/BUILDING.md), [Testing](docs/TESTING.md), the [file guide](docs/FILES.md) and [Contributing](.github/CONTRIBUTING.md). Security reports follow [SECURITY.md](.github/SECURITY.md). The [documentation index](docs/README.md) covers the remaining guides.

Original source and project assets use the [MIT License](LICENSE). Keep the applicable [runtime notices](third_party/NOTICES.txt) with redistributed binaries. Editable logo assets are in [docs/branding](docs/branding/README.md).
