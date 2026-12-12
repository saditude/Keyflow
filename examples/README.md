# Example profiles

Import these with **Profile ··· → Import profile**. Import does not start playback. Test first in a blank Notepad document.

| File | Behavior |
| --- | --- |
| [independent-repeats.kfp](independent-repeats.kfp) | A every 100 ms, B every 1000 ms, Space every 500 ms; optional F7/F8/F9 per-key toggles |
| [two-step-sequence.kfp](two-step-sequence.kfp) | A, then B, with distinct holds and after-delays; 500 ms cycle gap; three loops |
| [mouse-clicker.kfp](mouse-clicker.kfp) | Ten left single-click actions every 250 ms, 10 ms holds, and a two-second start delay; follows the cursor |

F6 is the global toggle in all four profiles. Ctrl+Shift+F10 stops everything if available. `KEYFLOW` headers identify data-format versions. Version 1.0 reads formats 1–8 and exports format 8. These samples are configuration files, not executable scripts.

The older two-step sequence sample imports as an **Imported sequence** macro. Current builds read its legacy timing and convert it to press-start intervals automatically.

- [mouse-point-sequence.kfp](mouse-point-sequence.kfp): two clicks with an eased move-only waypoint, one loop and a two-second start delay. **Edit the example screen coordinates for your own desktop before starting.** Import never starts playback automatically.
