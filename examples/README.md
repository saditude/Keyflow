# Example profiles

Import a sample with **Profile ··· → Import profile**. Import never starts playback. Use a harmless target and inspect its rules before starting.

The F7/F8/F9 repeat toggles belong to the **Independent repeats** profile. Switch profiles to choose which sample the global toggle controls.

| File | What it demonstrates |
| --- | --- |
| [independent-repeats.kfp](independent-repeats.kfp) | A every 100 ms, B every 1,000 ms and Space every 500 ms, with optional F7/F8/F9 per-key toggles. |
| [two-step-sequence.kfp](two-step-sequence.kfp) | A then B with different holds/delays, a cycle gap and three loops. Its older timing format migrates into an Imported sequence macro. |
| [mouse-clicker.kfp](mouse-clicker.kfp) | Ten cursor-following left Single actions at 250 ms intervals, 10 ms holds and a two-second start delay. |
| [mouse-point-sequence.kfp](mouse-point-sequence.kfp) | Two clicks with an eased Move-only waypoint, one loop and a two-second delay. Replace its example coordinates for your own desktop first. |

F6 is the global toggle; Ctrl+Shift+F10 is the default emergency stop when available. These are configuration files, not executable scripts. Their legacy headers also exercise migration in automated tests. Keyflow 1.0 reads formats 1–9 and exports format 9; older sequences keep their playback timing and acquire no automatic macro hotkey.

See the [user guide](../docs/USER-GUIDE.md) for editing rules and the [compatibility guide](../docs/COMPATIBILITY.md) for target/focus behavior.
