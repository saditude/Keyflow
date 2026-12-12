# Start using Keyflow 1.0

Keyflow is a portable Windows 10/11 x64 keyboard and mouse autoclicker. It does not need an installer.

> [!IMPORTANT]
> **MADE WITH AI · TESTED BY A HUMAN.** The human maintainer completed review on December 12, 2026.

## Pick your download

| File | Contents |
| --- | --- |
| `Keyflow.exe` | The standalone application. Double-click it to run. |
| `Keyflow-v1.0.0-Windows-x64.zip` | The application, this guide, detailed controls, examples and license notices. Extract the ZIP first. |
| `SHA256SUMS.txt` | SHA-256 values for the standalone app and ZIP. |

Close an older Keyflow process completely before opening an update. If tray mode is enabled, right-click its icon and choose **Exit Keyflow**. Your saved profiles remain in `%LOCALAPPDATA%\Keyflow\profiles.kfp`; older supported formats receive a backup when migration is needed.

## Try one key

1. Open **Repeat keys**, click **A**, enter `1000` for Repeat every and `20` for Hold key for.
2. Click **Add repeat key** and focus a blank Notepad document.
3. Press **F6** to start, then F6 again to stop.

## Essential controls

| Control | Default behavior |
| --- | --- |
| F6 | Toggle the selected section. |
| Ctrl + Shift + F10 | Emergency stop and release generated holds. |
| Gear icon | Change shortcuts, animations, feedback and tray options. |
| Slim arrow beside Minimize | Switch between full and compact view. |
| Profile / Profile ··· | Switch, create, rename, copy, import or export profiles. |

Tray mode starts **disabled**. When enabled, Minimize and Close hide the app; right-click the tray icon for Show, Stop all or Exit. Only one section runs at a time. Keyboard playback pauses while Keyflow has focus. Compact mouse playback can continue with Keyflow focused when the target is outside the app.

## Mouse and macros

**Autoclicker:** enter Hours/Minutes/Seconds/Millisecs, or choose Custom CPS. Random offset optionally varies each interval by ± milliseconds. More options holds the click duration, double-click gap, count and start delay. Save before starting.

**Sequence macro:** Record → press your keys → Stop & save. Each recording is separate. Open a macro to edit its keys and timing, assign an optional macro hotkey, or clear that binding with ×.

**Mouse macro:** record clicks or add steps manually. Set the locations for your own display before playing an imported point sequence.

Read the [user guide](USER-GUIDE.md) for all controls and the [compatibility guide](COMPATIBILITY.md) for focus and timing behavior. The [example profiles](../examples/README.md) are optional starting points; imports never start playback automatically.

## Verify a download

In PowerShell, run `Get-FileHash .\Keyflow.exe -Algorithm SHA256` and compare it with the supplied checksum file. The application is unsigned because paid code signing is outside the maintainer's budget. **“Windows protected your PC”** can be a SmartScreen reputation warning, rather than a virus detection. Keyflow is a local automation tool with no telemetry, network communication or background installation. Read Microsoft's [SmartScreen explanation](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation). Human review is complete; it is not antivirus certification.

Application source uses the [MIT License](../LICENSE). Runtime redistribution notices are in [third-party notices](../third_party/NOTICES.txt) and [third_party](../third_party/README.md).
