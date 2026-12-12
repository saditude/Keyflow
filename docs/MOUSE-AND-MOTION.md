# Mouse autoclicker and animations

## Mouse quick start

1. Close any older Keyflow process before launching version 1.0.
2. Select **Autoclicker**. Choose **Left**, **Right**, or **Middle**, then **Single** or **Double**.
3. Set the **Interval** between the starts of actions and the **Hold** for each physical click. A single click is one action; a double-click pair is also one action.
4. For double clicks, set the **Pair gap**, measured from the first release to the second press. The interval must exceed `2 × Hold + Pair gap`. The target's own double-click threshold still determines whether it recognizes a pair as a double click.
5. Set **Actions** to a finite count or `0` for continuous playback. Choose a **Start delay** from 0 to 60 seconds.
6. Click **Save clicker settings**, focus the target app, and press the toggle hotkey (**F6** by default).
7. Stop with the toggle or **Ctrl + Shift + F10** when available.

The start delay begins after activation keys/modifiers are released and a target outside Keyflow has focus. Returning to Keyflow pauses both the countdown and output. Closing exits unless tray mode is enabled. Tray mode is off by default; enable it in the gear options to hide on minimize/close. The tray menu includes Show, Stop all and Exit.

| Setting | Range / behavior |
| --- | --- |
| Interval | 10–3,600,000 ms |
| Hold | At least 1 ms, shorter than the interval |
| Pair gap | 1–1,000 ms; used by Double |
| Double timing | `2 × Hold + Pair gap < Interval` |
| Actions | 0–1,000,000; zero means until stopped |
| Start delay | 0–60 seconds |
| Rate presets | 1, 5, 10, or 25 actions per second |

Presets may reduce Hold and Pair gap to fit the selected interval. Double mode reports pairs per second; its physical click count is twice its completed-action count in an uninterrupted run. Timing is best effort under Windows scheduling and target behavior.

## Cursor or fixed point

**Cursor** sends clicks wherever the pointer currently is.

**Fixed point** restores the most recent fixed location. If no point has been picked, it starts the picker. **Pick location** always opens a three-second picker. Keyflow minimizes, and a small countdown panel appears. Move the pointer to the desired location; do not click to select it. At the end, the screen coordinates are saved and Keyflow returns. Esc cancels when the temporary shortcut can be registered; the global toggle or Stop all shortcut also cancels.

Switching to Cursor preserves the last fixed point, including `0, 0` and across restarts. **Save fixed point…** adds a named location to the profile; **Saved points…** reuses or deletes points. Mouse macro steps copy the location, so deleting a named point does not change their stored coordinates.

Coordinates can be negative on another monitor. If a saved location is outside the current display arrangement, pick another one. Fixed-point clicks reposition the pointer to that point before each physical click. Output pauses if the fixed point lands on a Keyflow window, even when a different app has focus.

The session cards show **Clicks sent**, **Actions completed**, and **Next action**. The animation and next-action readout visualize the scheduler; they are not proof that a target accepted an event. If playback is interrupted during a partial double-click pair, the partial action is abandoned. A new full action starts on resume, so a paused run can have more physical clicks than completed pairs imply.

Repeat keys, sequence macros, mouse macros, and the autoclicker are separate playback modes. Switching mode stops the previous mode; simultaneous keyboard-and-mouse playback is not configured in this version.

## Smooth motion

Version 1.0 adds eased button hovers and press feedback, animated keyboard selection, input focus rings, a sliding tab selector, page/entrance fades, capture-panel and notice fades, and mouse timing/click feedback.

The UI uses a high-resolution one-shot frame timer targeting roughly 60 frame requests per second during transitions or live visible mouse playback. It reuses its drawing buffer and font objects. The frame thread sleeps when animation settles, when hidden/minimized, or when motion is disabled. Playback timing runs separately from rendering.

Open **⚙ → Smooth animations** to disable motion. Windows' client-area animation accessibility setting takes precedence. Reduced motion changes visuals, not playback timing. Actual smoothness depends on the Windows machine, display, rendering load, and message scheduling; frame rate has not been measured here.

## Reactive mouse and keyboard

Physical mouse buttons light up independently of the clicker settings: left/right/middle, two side buttons, and wheel feedback. The keyboard views highlight the corresponding physical keys, including distinct left/right modifiers and number-pad Enter. Feedback never changes a rule or generates output. Toggle **⚙ → Live input feedback** to disable it. It uses current raw-input press states while the window is visible, including while another app is focused, and clears on minimize/hide/disable. Outside explicit macro recording, no typed text or input history is recorded. Generated Keyflow output is marked and excluded.

Held highlights are static after their transition. Releases fade for roughly 180 ms, then no more frames are needed. Very brief taps still show feedback; reduced motion uses immediate state changes. The mouse-motion stream does not trigger redraws when only the pointer moves.

## Remappable stop controls

Open **⚙ → Change toggle** to remap playback for the current profile, or **Change emergency stop** for the shared full-stop binding. The shortcut labels beside Start/Stop open these options too. Profile actions now contain profile management only. Defaults are F6 and Ctrl+Shift+F10. Emergency stop cancels keyboard and mouse playback and releases generated holds. Its binding is validated against every profile; a conflicting or unavailable shortcut leaves the previous binding intact.

## Upgrading profiles

Version 1.0 reads profile formats **1–6** and writes **format 6**. Format 2 added mouse settings and animation preferences; format 3 added the shared emergency binding and live-feedback preference; format 4 adds separate named macros and press-start timing. Format 5 adds mouse macros, named points, fixed-point recall and the tray preference. Format 6 adds compact-view and section preferences and continuous holds. The `KEYFLOW 6` header is a data-format version, independent of the app's `1.0.0` release number.

Loading a format-1/2/3/4/5 settings file preserves a one-time copy at:

```text
%LOCALAPPDATA%\Keyflow\profiles.kfp.pre-v6-backup.kfp
```

Earlier backups remain untouched. Close older Keyflow processes before launching this build. Older executables may not read format 6, even if they display version 1.0. Export a backup before downgrading; with Keyflow closed, the preserved older file can be restored.

An older sequence becomes a named **Imported sequence** macro. Its after-release waits are converted to intervals before the next press; the last after-release wait is included in its cycle gap. For example, old A (hold 30 ms, wait 100 ms), B (hold 50 ms, wait 200 ms), gap 500 ms becomes A (wait 0, hold 30), B (wait 130, hold 50), gap 700 ms. Its normal playback timing is preserved.

Exports include all macros in the selected profile and the source emergency binding so the file remains valid. Importing into an existing collection keeps that collection's emergency binding and feedback preference; conflicts with its stop shortcut are reported before adding profiles.

Macro recording is explicit and continues while minimized or another app has focus. Stopping saves a separate macro; Cancel discards the current recording. Live visual feedback still clears when hidden/minimized or disabled. See [recording and the shared editor](../README.md#sequence-macros) for the complete workflow.

## Mouse sequences and settings

See the [Mouse macro workflow](../README.md#mouse-macros) for recording, manual editing, point selection and all timing ranges. The scheduler eases movement using bounded 16 ms deadlines while traveling; idle waits use the worker's one-shot timer. Render animation can be disabled independently of the mouse macro's configured movement duration.

The [gear options](../README.md#options-and-system-tray) cover opt-in tray behavior, shortcut settings, submenu dismissal and proportional resizing. No startup entry or background service is installed.

## Compact controls and steady resizing

The [compact controller and Hold key option](../README.md#compact-view-and-continuous-holds) use the same saved configuration as full view. Only one playback section is enabled at a time. Continuous held keys release on pause/stop and reacquire on resume. Resize rendering retains a complete composed frame and defers native child layouts while the sizing loop is active. Framebuffer tests exercise repeated resizing, but real compositor behavior still requires a manual Windows pass.
