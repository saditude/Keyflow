# Mouse autoclicker and animations

## Mouse quick start

1. Close any older Keyflow process before launching version 1.1.
2. Select **Mouse clicker**. Choose **Left**, **Right**, or **Middle**, then **Single** or **Double**.
3. Set the **Interval** between the starts of actions and the **Hold** for each physical click. A single click is one action; a double-click pair is also one action.
4. For double clicks, set the **Pair gap**, measured from the first release to the second press. The interval must exceed `2 × Hold + Pair gap`. The target's own double-click threshold still determines whether it recognizes a pair as a double click.
5. Set **Actions** to a finite count or `0` for continuous playback. Choose a **Start delay** from 0 to 60 seconds.
6. Click **Save clicker settings**, focus the target app, and press the toggle hotkey (**F6** by default).
7. Stop with the toggle or **Ctrl + Shift + F10** when available.

The start delay begins after activation keys/modifiers are released and a target outside Keyflow has focus. Returning to Keyflow pauses both the countdown and output. Closing stops playback and attempts to release any generated button hold.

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

**Fixed point** or **Pick location** opens a three-second picker. Keyflow minimizes, and a small countdown panel appears. Move the pointer to the desired location; do not click to select it. At the end, the screen coordinates are saved and Keyflow returns. Esc cancels when the temporary shortcut can be registered; the global toggle or Stop all shortcut also cancels.

Coordinates can be negative on another monitor. If a saved location is outside the current display arrangement, pick another one. Fixed-point clicks reposition the pointer to that point before each physical click. Output pauses if the fixed point lands on a Keyflow window, even when a different app has focus.

The session cards show **Clicks sent**, **Actions completed**, and **Next action**. The animation and next-action readout visualize the scheduler; they are not proof that a target accepted an event. If playback is interrupted during a partial double-click pair, the partial action is abandoned. A new full action starts on resume, so a paused run can have more physical clicks than completed pairs imply.

Repeat keys, sequence macros, and the mouse clicker are separate playback modes. Switching mode stops the previous mode; simultaneous keyboard-and-mouse playback is not configured in this version.

## Smooth motion

Version 1.0 adds eased button hovers and press feedback, animated keyboard selection, input focus rings, a sliding tab selector, page/entrance fades, capture-panel and notice fades, and mouse timing/click feedback.

The UI uses a high-resolution one-shot frame timer targeting roughly 60 frame requests per second during transitions or live visible mouse playback. It reuses its drawing buffer and font objects. The frame thread sleeps when animation settles, when minimized, or when motion is disabled. Playback timing runs separately from rendering.

Open **Profile ··· → Smooth animations** to disable motion. Windows' client-area animation accessibility setting takes precedence. Reduced motion changes visuals, not playback timing. Actual smoothness depends on the Windows machine, display, rendering load, and message scheduling; frame rate has not been measured here.

## Upgrading profiles

Version 1.0 reads profile formats **1 and 2** and writes **format 2**, which adds mouse settings and the animation preference. The `KEYFLOW 2` header is a file-format version, independent of the app's `1.0.0` release number.

When loading an existing format-1 settings file, the app preserves a one-time copy at:

```text
%LOCALAPPDATA%\Keyflow\profiles.kfp.v1-backup.kfp
```

Earlier keyboard-only development builds understand format 1 only, even if they also displayed version 1.0. App version 1.0 is being held throughout development; it is independent of the profile format. To return to a format-1-only prototype, close Keyflow, preserve the current settings separately, and restore the format-1 backup as `profiles.kfp`. Current builds import either format and export format 2.
