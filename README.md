# Keyflow

> [!IMPORTANT]
> ## MADE WITH AI · TESTED BY A HUMAN
> **Keyflow is built with AI assistance and manually tested by its human maintainer.**
> Human testing is separate from the automated checks listed in [VALIDATION.md](VALIDATION.md).
> **Version 1.0 is still in development. The repository stays private until the maintainer is ready to release it.**

**A smooth native keyboard and mouse autoclicker for Windows.**

Click a key, choose its timing, and toggle playback with a shortcut. Run several keys at different speeds, build an ordered sequence, or automate mouse clicks with live feedback. Eased transitions keep the existing dark lavender theme.

**Windows 10 / 11 · x64 · Version 1.0 (development) · C++17 · MIT licensed**

![Keyflow branding](branding/keyflow-banner.png)

![Keyflow interface preview](docs/assets/keyflow-preview.png)

*Source-based interface preview with example rules. Windows fonts and native controls may look slightly different.*

[Getting started](#getting-started) · [Repeat keys](#repeat-keys) · [Autoclicker](#autoclicker) · [Mouse macros](#mouse-macros) · [Options and tray](#options-and-system-tray) · [Sequences](#sequence-macros) · [Hotkeys](#hotkeys) · [Profiles](#profiles) · [Build](#build-from-source) · [Contribute](#contributing)

## Features

- **Clickable keyboard:** choose letters, function keys, modifiers, arrows, navigation keys, and number-pad keys.
- **Mouse autoclicker:** simple hours/minutes/seconds/milliseconds fields, separate custom CPS, optional random timing offset, left/right/middle, single/double, presets, and cursor/fixed-point targeting.
- **Smooth motion:** eased hover/press/focus effects, a sliding tab selector, fades, and live mouse timing feedback, with a reduced-motion option.
- **Live input feedback:** physical keys, mouse buttons and the wheel respond visually, with eased releases and an off switch.
- **Independent timing:** give each repeat key its own interval and hold duration.
- **Sequence macros:** record separate macros with press timing/holds, or build them manually; edit each in the same submenu.
- **Custom shortcuts:** remap the toggle and emergency stop; optionally assign removable shortcuts to individual repeat rules and saved sequence macros.
- **Mouse macros:** record clicks or build point sequences manually; edit locations, waits, holds, buttons, smooth movement, loops, and start delay.
- **Saved points:** name reusable locations; fixed mode remembers the previous target when switching back from Cursor.
- **Optional system tray:** off by default; enable minimize/close to tray, with Show, Stop all and Exit on right-click.
- **Compact view:** a slim title-bar arrow opens a small playback controller with status and one active section at a time.
- **Hold key:** keep a repeat key and its modifiers down until stopped; pause/stop releases them.
- **Proportional resizing:** drag edges or corners to scale the whole interface together, with a single composed resize frame.
- **Saved profiles:** create, rename, duplicate, import, and export configurations.
- **Native Windows interface:** dark theme, scalable layout, one executable, and no installer.
- **Event-driven scheduler:** one worker thread, waitable timers, and no busy-wait loop.

## Project status

The current development version is **1.0**, with an internal **Macro hotkeys build 10** marker in **⚙ → Help / About Keyflow**. Each saved sequence macro can now have an optional, removable shortcut. The simple Autoclicker, random offset, single title bar, proportional sizing and compact controller are retained. Current automated results are listed in [validation](VALIDATION.md). The newest changes still need the maintainer's hands-on Windows review. The repository remains private and no public release has been published.

## Getting started

1. During private development, use the supplied executable, download the build artifact from a successful [Actions → Build and test](https://github.com/saditude/Keyflow/actions/workflows/ci.yml) run, or [build from source](#build-from-source). Exit any older Keyflow process completely (use its tray menu if enabled) before opening an updated download. A public Releases download will be added when the maintainer is ready.
2. If you downloaded the ZIP, extract it first, then run `Keyflow.exe`.
3. Select **Repeat keys**, click **A** on the keyboard, and enter `1000` for **Repeat every** and `20` for **Hold key for**.
4. Click **Add repeat key**.
5. Open a blank Notepad window, then press **F6**. An A should appear about once per second.
6. Press **F6** again to stop. **Ctrl + Shift + F10** is the separate Stop all shortcut when available.

The app targets **Windows 10 or 11, 64-bit**. The supplied MinGW build requires no extra runtime download. Locally compiled builds follow the toolchain configuration in this repository. Release binaries are unsigned unless their release notes explicitly say otherwise; Windows may show an unknown-publisher or SmartScreen prompt.

> Playback sends keys to the **focused app**. It pauses while you edit a Keyflow window. Start playback, then switch to the window that should receive the keys.

## Repeat keys

Each enabled repeat rule runs on its own schedule.

1. Click a key on the on-screen keyboard. Use **Capture** for a physical key that is not shown, such as F13–F24 or a media key.
2. Set **Repeat every**: the time between the starts of successive presses, in milliseconds.
3. Set **Hold key for**: how long the key stays down before it is released.
4. Optionally enable **Ctrl**, **Alt**, **Shift**, or **Win** to send a chord.
5. Click **Add repeat key** or **Save key changes**.
6. Add more rules, then press the global toggle or click **Start repeat keys** and focus the target app.

Example configuration:

| Key | Repeat every | Hold key for | Approximate rate |
| --- | ---: | ---: | --- |
| A | 100 ms | 20 ms | 10 presses per second |
| B | 1,000 ms | 30 ms | Once per second |
| Space | 500 ms | 20 ms | Twice per second |

Click a saved rule to edit it. Its checkmark enables or disables it; the × removes it. A key can have one repeat rule per profile. Optional **Toggle this key** shortcuts start or stop individual enabled rules independently of the other repeat keys. Capture a shortcut, then save the rule to apply it.

| Setting | Allowed values |
| --- | --- |
| Repeat interval | 10–3,600,000 ms |
| Repeat hold | At least 1 ms and shorter than its interval |
| Modifier keys | Any combination of Ctrl, Alt, Shift, and Win |

Windows timing is best effort. The scheduler skips missed repetitions after a system stall instead of sending a catch-up burst. Target applications may process generated input differently.

## Autoclicker

1. Select **Autoclicker**. Choose a mouse **Button** and **Single** or **Double** click type.
2. Choose **Click interval** and fill in **Hours, Minutes, Seconds, Millisecs**. They add together: `0 / 1 / 30 / 0` means one minute and thirty seconds. Or choose **Custom CPS** and enter a rate such as `12.5`.
3. Optionally check **Random offset ±** and enter milliseconds. For example, `100 ms ± 40 ms` varies each interval between 60 and 140 ms. **More options** reveals Hold, Double-click gap, Actions and Start delay. These are optional; the default action count is continuous.
4. Choose **Cursor** or **Fixed point**. Fixed point restores your previous location. Use **Pick location** to replace it. The picker minimizes Keyflow and records the pointer location after three seconds; you do not click to select it.
5. Click **Save clicker settings**, focus your target, and press **F6** or your remapped toggle.

Interval and CPS are separate editing options. Switching between them does not rewrite your entered fields into converted fractions. Duration fields use whole numbers; Custom CPS supports decimals. Displays use ordinary numbers and readable durations, such as **100 ms** or **1 h 30 min**.

Custom CPS and the 1 / 5 / 10 / 25 CPS presets count **physical clicks per second**. A double-click pair is one action and two physical clicks: 10 CPS in Double mode is five pairs per second. The target decides whether a pair is recognized as a double click. Timing supports intervals from **1 ms to 7 days**, up to **1,000 physical CPS** (Double requires at least 2 ms per pair). Fast rates can shorten Hold/Double-click gap to fit; `0` hold sends an instant tap. Fractional CPS periods carry their remainder between millisecond deadlines. Random offset varies the time between action starts and is bounded so clicks can finish and the seven-day limit is respected. It is off by default. Windows timing and target acceptance are best effort. Switching modes stops the previous mode.

Click **Save clicker settings** before switching views. Timing, random offset, hold and other saved options remain applied in compact view and across restarts. Full-size editing pauses mouse output. **Compact mouse playback continues while Keyflow has focus if its actual cursor/fixed-point target is outside the app.** A target inside any Keyflow window pauses output and shows **Paused · inside Keyflow**. Activation keys must be released first; this shows **Waiting for release**. The start countdown pauses with output. Read [mouse timing, fixed points, and animations](docs/MOUSE-AND-MOTION.md) for ranges and pause behavior.

Use **Save fixed point…** to name the current target and **Saved points…** to reuse or delete named locations. Points belong to the current profile. Switching from Fixed point to Cursor preserves the saved coordinates, including across restarts. A point at `0, 0` is supported.

## Compact view and continuous holds

Click the **small, mirrored diagonal-arrow button immediately left of Minimize** to open compact view. The reverse arrow expands it again. A single 30-DIP title strip centers the brand (icon only in compact view) and groups the compact, minimize, unavailable-maximize and close controls at the right. Drag its empty area to move the window. Right-click the title bar or press **Alt+Space** for its menu.

![Compact controller](docs/assets/keyflow-compact-preview.png)

*Source-based layout preview; not a Windows runtime screenshot.*

Compact view shows the selected section, live Ready / Running / Paused status, output count, the main Start/Stop button, the toggle shortcut and emergency shortcut, plus four section switches. **Only one section can be enabled at a time.** Turn on a switch to select that section; switch the selected section off to disable all playback. Switching sections stops the previous session; it does not start output automatically. Start/Stop or the toggle shortcut controls the enabled section. Your full-size settings and last in-session window size are retained when changing views; the view preference and enabled section are saved across restarts.

Switch thumbs glide and their colors ease over 200 ms. Reduced motion makes the change immediate. Mouse playback uses its actual target to pause in compact view; keyboard playback still pauses whenever Keyflow has focus.

To continuously hold a key, open **Repeat keys → Key settings**, check **Hold key until stopped**, then save the rule. It sends one key-down when playback starts and leaves the key and selected modifiers down. The repeat interval and timed-hold fields are unused in this mode; uncheck the option to use timed repeats again. Other repeat rules can still run independently. Held modifiers are accounted for by the emergency shortcut; if Windows reserves a required combination, remap that shortcut before starting. The toggle, emergency stop, per-key toggle, changing section, pausing in Keyflow, or exiting releases held output. A paused continuous hold starts holding again only when playback resumes in the target app.

During interactive sizing, Keyflow renders its controls together on one buffered canvas, keeps the last complete frame available, reserves the drawing surface, and defers native control/font layout until the drag ends. Corner resizing projects the proposed dimensions onto the fixed aspect ratio without switching between width and height on successive events. The original native caption/frame is removed. Automated checks cover window geometry and composed pixels; actual display presentation still needs the manual resize review.

## Mouse macros

Open the **Mouse macro** tab. Each mouse macro is saved separately in its profile and can be selected by name. The path preview fits the saved positions to the panel; its geometry does not represent the size of your desktop.

![Mouse macro editor](docs/assets/keyflow-mouse-macro-preview.png)

*Source-based layout preview; not a Windows runtime screenshot.*

**Record clicks:** click **Record clicks**, then click in another application. Use your toggle, emergency stop, or **Stop & save** to save a new recording. Clicks on Keyflow are excluded. Recording saves each click's location, button, hold and wait after the previous release; leading silence is trimmed. The recorder captures sequential left/right/middle clicks, not overlapping drags, wheel events or a continuous pointer path. **Cancel recording** discards it. Recording is bounded to 500 clicks and one hour.

**Build or edit manually:** click **+ New**, then **+ Add a step**. Choose **Click** or **Move only**, enter X/Y or use **Pick location** / **Saved points…**, set the timings and click **Add step** or **Save step**. Both recorded and manual macros use this editor. Select a saved step to change it; arrows reorder steps and × removes them. Rename/delete operate on the selected macro.

| Field | Meaning |
| --- | --- |
| X / Y position | Screen coordinates, including negative coordinates on other monitors |
| Wait before | Delay after the previous completed action, before this step starts moving; 0–7,200,000 ms |
| Move time | Smooth eased travel to the point; 0–60,000 ms; 0 moves instantly |
| Hold | Mouse-down duration; 1–3,600,000 ms |
| Pair gap | First release to second press for Double; 1–1,000 ms |
| Click / Move only | Click at the destination, or move without clicking |
| Cycle gap | Wait after the last action before the next loop; 0–7,200,000 ms |
| Loops | 1 runs once; 0 repeats until stopped; maximum 1,000,000 |
| Start delay | Countdown after the target gains focus; 0–60 seconds |

A double-click step sends two clicks and completes one step. A pause releases held buttons. An interrupted click step is completed without replaying its already-sent mouse-down; an interrupted movement resumes toward the same point from the pointer's current location. Saved macro steps keep their own coordinates if a named point is later deleted. Keyboard macros, mouse macros and the autoclicker are separate playback modes.

## Options and system tray

Click the **gear icon to the right of Profile ···**, or press **Alt+S**. It contains the toggle and emergency-stop shortcut controls, live input feedback, smooth animations, and **Help / About Keyflow**. The profile menu contains profile management only.

**Minimize & close to system tray is OFF by default.** Enable it in the gear options to make both the title-bar Minimize and Close buttons hide Keyflow to the tray while its shortcuts and playback remain available. Right-click the tray icon for **Show Keyflow**, **Stop all**, or **Exit Keyflow**. Clicking the icon restores the window. Exit stops playback, releases generated holds, saves and quits. Turning tray mode off restores a hidden window and removes its icon. If Windows cannot create an icon, the app stays visible.

With tray mode off, minimizing uses the normal taskbar and Close exits. Switching to another app keeps the main window visible. An idle submenu stays open when you switch apps, but closes when you click elsewhere within Keyflow; while playback is active, switching apps dismisses it too. Esc closes a submenu.

Drag any window edge or corner to adjust its overall size. Width and height stay in the **1280:900 client-canvas ratio**, and controls, text and spacing scale together. Size limits adapt to the monitor work area and DPI. Maximize is omitted to keep the proportions consistent.

## Animations

The interface now eases hover colors, button presses, key selection, and input focus rings. The tab selector slides, pages and capture panels fade, and the mouse view adds timing rings and click feedback. Frames are requested at roughly 60 Hz while needed, with a reusable drawing buffer and cached fonts. Animation work sleeps after transitions settle, while hidden/minimized, or when motion is disabled.

Use **⚙ → Smooth animations** to switch motion off. Windows' client-area animation setting takes precedence. Playback uses its own worker and high-resolution clock; animation does not set the press/click rate. Actual Windows frame rate and perceived smoothness remain unmeasured here.

## Live input feedback

In **Repeat keys** and **Sequence macro**, physical keyboard presses light up the matching on-screen keys. Left/right modifiers and number-pad Enter remain distinct. In **Autoclicker**, left/right/middle and side buttons react on the mouse drawing; scrolling pulses the wheel. Press feedback is separate from the key selected for editing and never adds a macro rule.

Held keys stay lit; release fades settle and then stop requesting frames. Very brief taps still produce a short visual response. Windows reduced-motion settings and **Smooth animations** are respected. Use **⚙ → Live input feedback** to turn the feature off. It listens only while Keyflow is visible and clears when minimized, hidden or disabled. The feedback displays physical presses even while another app has focus; outside explicit macro recording, no typed text or input history is recorded.

## Sequence macros

Each recording is a **separate saved macro**. Open **Sequence macro** to see the macros in the current profile. Click a row or **Edit** to open its editor; **‹ Macros** returns to the list. **Play** or the global toggle runs the selected macro.

### Optional macro hotkeys

1. Open a saved macro and click **Macro hotkey · optional**, or use that control in the library's selected-macro panel.
2. Press and release the desired key or modifier combination. Accepted shortcuts save immediately; Esc cancels capture.
3. Press that shortcut to select and start its macro. Press it again while that macro is running to stop it. Starting another macro stops the previous automation session, so only one section runs at a time.
4. Click the adjacent **×** to remove the shortcut. The macro and its recorded steps stay saved, and Play / the normal global toggle remain available.

Bindings belong to the **active profile** and work while minimized, in compact view or in the system tray. They are suspended during recording and shortcut capture. Macros start without a binding by default, including macros loaded from older files. Duplicate, output-key and unavailable Windows shortcuts are rejected while keeping the previous binding. Changing profiles or deleting a macro updates the registered shortcuts. An empty macro needs a press before its shortcut can play it. Keyboard output still pauses whenever Keyflow has focus.

![Saved macro library](docs/assets/keyflow-macro-library-preview.png)

*Source-based layout preview with example macros; not a Windows runtime screenshot.*

### Record a macro

1. Click **Record a new macro**. Playback stops and the recording indicator appears.
2. Press your keys in order. You can type in another application or minimize Keyflow while recording.
3. Click **Stop & save recording**, or press your toggle shortcut. Emergency stop also ends and saves the recording.
4. The recording is saved as a new **Recording N** macro and opens in the editor. Your other macros stay separate.

Recording stores physical key presses, their hold durations and the milliseconds between press starts. Left/right modifiers and number-pad Enter stay distinct. Overlapping holds are preserved, including holding Ctrl while pressing other keys. Hardware auto-repeat does not add duplicate rows. Leading silence before the first key and trailing silence after the final release are trimmed. Control-shortcut keys are excluded, and modifiers used solely for the Stop shortcut are omitted.

**Cancel recording** discards the current capture. Stopping an empty recording creates no macro. A recording supports up to 500 presses and one hour; reaching the limit ends capture. A held key is released at the end of the recorded macro.

### Edit or build manually

Choose **Create manually** for a blank macro. It uses the **same editor and playback features** as a recording.

![Macro press and timing editor](docs/assets/keyflow-macro-editor-preview.png)

*Source-based layout preview with illustrative keys and timings. [Editable library artwork](docs/assets/keyflow-macro-library-preview.svg) · [Editable editor artwork](docs/assets/keyflow-macro-editor-preview.svg).*

1. Click a saved press to edit it, or **Add another step** to create one.
2. Click a keyboard key, or use **Capture**, to choose/change its key. Changing an existing row's key replaces that press.
3. Set **Time before this press** and **Hold key for** in milliseconds. Optional Ctrl/Alt/Shift/Win buttons create a chord.
4. Click **Save step changes** or **Add sequence step**. Arrow buttons reorder presses; × removes a press.
5. Set the macro's **Cycle gap** and **Loops**. Click its name to rename it, or rename it from the library.

**Time before this press is measured from the previous press start**, not from its release. The first row's time is an initial delay. Zero allows simultaneous presses; different keys can have overlapping holds. Pressing the same key again before its earlier hold ends is rejected until you shorten that hold or increase the interval.

| Example press | Time before press | Hold | Press starts at |
| --- | --- | --- | --- |
| Left Ctrl | 0 ms | 300 ms | 0 ms |
| A | 20 ms | 35 ms | 20 ms |
| B | 80 ms | 40 ms | 100 ms |

Here Ctrl stays held across both letter presses. The cycle finishes after every held key is released, then waits its **Cycle gap** before the next cycle. New recordings/manual macros default to **one loop**; `0` loops repeats until stopped. The first press's initial delay applies on each cycle.

| Setting | Range |
| --- | --- |
| Time before a press | 0–7,200,000 ms |
| Hold key for | 1–3,600,000 ms |
| Cycle gap | 0–7,200,000 ms |
| Loops | 0–1,000,000; 0 means forever |
| Saved macros | 100 per profile; 500 presses per macro; 50,000 saved presses across profiles |

### Assigned keys

Keys that already have assignments and are not selected show a muted gray/lavender wash with diagonal stripes. They remain clickable and still react to physical presses. The macro library shows assignments across its saved macros; an open macro editor shows that macro's keys. The selected key stays clear and highlighted.

## Hotkeys

| Control | Default behavior |
| --- | --- |
| **F6** | Toggle the current playback mode on or off |
| **Ctrl + Shift + F10** | Emergency stop for all keyboard and mouse playback; remappable |
| **Esc**, while Keyflow has focus | Stop playback; cancel a capture |
| **Start / Stop all** button | Start the current mode or stop everything |
| Optional per-key hotkey | Toggle that enabled rule in Repeat keys mode |
| Optional sequence-macro hotkey | Start its saved macro; stop it if already running |
| Close the app | Exit normally; hide to tray if tray mode is enabled |
| Alt+S | Open gear options |

Open **⚙ → Change toggle** or **Change emergency stop**. The shortcut labels beside Start/Stop also open these options. Press the desired function key or modifier combination, then release it. **Esc cancels capture.** Accepted changes save immediately. These controls have moved out of the profile actions menu.

The toggle belongs to the current profile. Emergency stop is shared across every profile and stops repeat keys, sequences and mouse playback, releasing generated holds. Its new binding is checked against all profiles. If another app owns a requested shortcut, the change is rejected and the previous binding is restored. Per-key shortcuts are saved with their rule.

- Windows reserves **F12** for debugging, so choose another key.
- Duplicate shortcuts are rejected. A control shortcut's main key cannot also be an output key in that profile, even with different modifiers. Emergency stop is checked across all profiles, including inactive ones.
- Registered shortcuts are reserved while Keyflow is open, including while playback is stopped.
- If a shortcut is already in use by another app, Keyflow reports the conflict. Choose a different one.
- If Stop all cannot be registered, Keyflow warns you; the global toggle and Stop button remain available.
- Laptop **Fn** keys usually operate in hardware and cannot be captured directly. Keys or media events they generate can be captured when Windows receives them.

## Profiles

Use **+ New** for a fresh profile and the profile selector to switch profiles. Both the selector and **Profile ···** menu use the same navy surfaces, lavender selection, spacing, and typography as the app. Both dropdowns have fully themed rounded frames and a short fade that respects reduced motion. The action menu offers rename, duplicate, delete, import and export. The selector and action button are flat custom surfaces with stable geometry. Hover, capture and press state reset on mouse leave, focus loss, popup closure and application deactivation; native button outlines are not used. New/rename dialogs follow the same theme.

![Themed profile menu preview](docs/assets/keyflow-profile-menu-preview.png)

*Source-based preview of the new menu; native Windows font rendering can differ. [Editable preview artwork](docs/assets/keyflow-profile-menu-preview.svg).*

Press **Alt+P** to open the profile selector or **Alt+M** for profile actions. Tab can focus the selector; Enter, Space, Down, or F4 opens it. Arrow keys navigate, a name's first letter jumps through matches, Enter selects, and Esc or an outside click dismisses it. Use the mouse wheel, Home/End or Page Up/Down for long profile lists. The current profile has a checkmark; deleting a profile keeps its separate confirmation.

If a download appears unchanged, close Keyflow fully before opening it again. The updated build warns when another build is still open; **⚙ → Help / About Keyflow** identifies this revision as **Macro hotkeys build 10**. The product version remains **1.0**.

Settings are saved in:

```text
%LOCALAPPDATA%\Keyflow\profiles.kfp
```

- Click **Add / Save** to commit key settings, or **Save clicker settings** for the mouse mode. Valid pending key edits are also saved when changing the selection or closing.
- Invalid unfinished key values on close leave the last saved rule intact.
- Imported profiles open with playback stopped.
- Export `.kfp` files to back up or share profiles. Four working samples are in [examples](examples/README.md).
- A profile supports **200 repeat rules**, **100 keyboard macros**, **100 mouse macros**, and **100 named points**. Each macro holds up to **500 steps**; up to **100 profiles** and **50,000 combined keyboard/mouse macro steps** can be stored.
- If a settings file cannot be loaded, the app preserves a recovery copy before opening defaults.

Switching profiles or playback modes stops active playback. Minimizing keeps playback available. Keyboard playback and full-size mouse editing pause in Keyflow and release generated holds; compact mouse playback pauses when its actual target is inside Keyflow. Repeat intervals restart on resume; a macro pause releases generated holds and preserves the remaining wait before its next unplayed press. If all presses in the loop have started, releasing its remaining holds completes that loop. No additional loops run while paused.

The current development build reads profile formats **1–9** and writes **format 9**, which adds optional sequence-macro hotkeys. Older mouse timing, random offsets, compact preferences, holds, macros, points and tray settings are retained. Earlier sequences migrate with their timing preserved and no assigned macro shortcut. A one-time pre-v9 backup protects older settings before migration. Close an older Keyflow process before launching the new executable. See [upgrade details](docs/MOUSE-AND-MOTION.md#upgrading-profiles) before downgrading.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| Nothing happens after Start | Release activation keys and focus the target app. In compact mouse mode, move the click target outside Keyflow. |
| Hotkey cannot be assigned | Another app may own it, or it conflicts with another rule. Choose a different shortcut. |
| A game ignores the keys | Some games and protected input paths reject synthetic input. Test in Notepad first. |
| An administrator-run app ignores input | Keyflow needs the same privilege level as that target. Run normally for normal apps. |
| Number-pad output is unexpected | Check Num Lock. Numpad Enter is separate from the main Enter key. |
| Timing varies | Check system load and the target app. Scheduling is not a hard real-time guarantee. |
| Windows shows an unknown publisher | The initial build is unsigned. Check where you obtained it and compare its published SHA-256 checksum. |

See [compatibility and limitations](docs/COMPATIBILITY.md) for more detail.

## Build from source

**Windows:** install Visual Studio 2022 or its Build Tools with **Desktop development with C++**, a Windows SDK, and CMake 3.20 or newer. Run:

```bat
build-windows.cmd
```

The script builds the app, runs the core tests, and places the executable at `dist\Keyflow.exe`.

**Linux:** install MinGW-w64's x64 C++ toolchain and a native `g++`, then run:

```sh
bash build-mingw.sh
```

Linux can build the Windows executable and run the portable tests; it is not a supported desktop target. See [building](docs/BUILDING.md) for exact commands, dependencies, CMake options, and release packaging.

## Privacy and implementation

Keyflow has no network features, telemetry, startup registration, service, or background installation. Its only persistent application data is the saved profile file and recovery copies. Profile import/export also reads or writes the locations you choose.

Live feedback registers keyboard/mouse raw input while Keyflow is visible, including when another app is focused. It keeps only current button/key states and animation values in memory; it does not translate, save or transmit typed text or an input history. Disable it in the gear options. Outside an explicit recording, registration is removed and feedback cleared when minimized, hidden or disabled; device changes clear stale states. Keyflow marks its own generated input so it is excluded from physical feedback.

An explicit macro recording keeps keyboard input active until Stop/Cancel, including while minimized. It saves virtual-key codes and timings to that macro; it does not translate them into typed text or transmit them. Recording is visibly indicated and is never started automatically.

A temporary keyboard hook is installed only during explicit single-key or hotkey capture. It is removed on completion, cancellation, focus loss, or timeout. Playback uses Windows `SendInput`, a waitable timer, and one worker thread. A separate on-demand frame thread services animation and sleeps when no frames are needed. The app tracks shared modifiers across overlapping chords and attempts to release generated key and mouse holds when stopping. It cannot automate Windows secure desktop screens.

## Contributing

Bug reports, documentation fixes, and focused pull requests are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md), [the testing guide](docs/TESTING.md), and [the code of conduct](CODE_OF_CONDUCT.md). For security issues, follow [SECURITY.md](SECURITY.md).

GitHub Actions builds the Windows app and runs the portable tests on Windows and Linux. Both jobs pass in the private repository; see the [build history](https://github.com/saditude/Keyflow/actions/workflows/ci.yml). Release preparation runs only when a maintainer manually starts it against a matching version tag, and creates an unpublished draft for review. Routine pushes and tags do not publish a release. Keep development at version **1.0** until the maintainer is ready. See [the maintainer guide](docs/MAINTAINER.md) for the release process.

## Branding

The [branding folder](branding/README.md) includes the banner, hero illustration, transparent PNG/SVG logo and wordmark variants, Windows icon, palette, and artwork prompts. These are project branding assets; the promotional illustrations are not runtime screenshots.

## License

Keyflow's application source and original project assets are available under the [MIT License](LICENSE). Keep the license notice when redistributing the project. Compiler/runtime notices are included separately in [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt) and [third_party](third_party/README.md).
