# Testing Keyflow

This guide separates deterministic automated checks from physical Windows verification. Record results in [VALIDATION.md](../VALIDATION.md); do not turn a successful build into a claim that all hardware/display behavior was tested.

## Automated checks

Follow [BUILDING.md](BUILDING.md) for commands. CMake runs seven portable suites on Linux and Windows; Windows adds `windows_profile_controls`, for eight total. [tests/README.md](../tests/README.md) maps each suite and integration header to its purpose.

```sh
python scripts/check_repository.py
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure
```

On Windows, configure with the Visual Studio x64 generator and test the Release configuration as described in the build guide. Assertions remain enabled in Release test executables. The Windows suite uses owned windows/messages and a controlled tray boundary; it does not send generated input to other apps or use the user's saved settings.

For a compatible GCC environment, optional address/undefined-behavior checks can be run with:

```sh
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer tests/core_tests.cpp -o core_tests
./core_tests
```

If leak checking is disabled because the environment cannot support it, record that limit explicitly. Sanitizers do not replace Windows input/UI review.

## Record the human test environment

- Source commit, executable SHA-256 and Help build marker.
- Windows version, display resolution/scaling, monitor arrangement and reduced-motion setting.
- Keyboard/mouse model, target app and whether either app is elevated.
- Results, failures and paths not exercised.

Use a blank Notepad document or a disposable input receiver first. Preserve a copy of real settings before migration tests. The user download should run after extraction without installing development tools.

## Keyboard repeats and sequences

- [ ] Add A every 1,000 ms with a 20 ms hold, then B at a different rate. Verify independent schedules in Notepad.
- [ ] Test modifiers, a left/right modifier, arrows, function/media keys exposed by the device, and distinct number-pad Enter. Check Num Lock behavior.
- [ ] Toggle with the default and a remapped global key; use emergency stop and the on-screen button. Check unavailable/duplicate shortcuts and output-key conflicts.
- [ ] Use a continuous hold alone and with timed rules sharing a modifier. Stop, pause, disable, remove, change section/profile and exit; generated holds should release. Resume should reacquire only in the target.
- [ ] Record two independent macros, including overlapping holds and a repeated key. Stop by button/toggle/emergency, cancel a recording, stop an empty recording and record while minimized. Control keys and auto-repeat should be excluded.
- [ ] Create a manual macro; edit/replace keys, waits, holds, modifiers, ordering, name, loops and gap. Compare recorded/manual playback, finite loops, pause mid-hold and a long system stall.
- [ ] Assign different optional hotkeys to two macros. Trigger from another section, compact mode, minimized and tray. The same shortcut stops its running macro; another replaces the session. Check held modifiers, empty macros, clear/replace/cancel, reservation rollback, profile switching and deletion/reindex.

## Autoclicker and mouse macros

- [ ] Test left/right/middle and Single/Double with matching down/up pairs and finite counts. Distinguish physical clicks from completed double-click actions.
- [ ] Set duration fields to 0/1/30/0 and 1/30/0/0; check readable values and normalization. Switch to Custom CPS without converting the entered fields. Test 12.5 CPS, presets, fast instant taps and invalid values; no generated scientific notation should appear.
- [ ] Enable 100 ms ± 40 ms offset, observe varying action periods, then disable it. Account for Windows scheduling delay; inspect very fast Double and large offsets without unbalanced holds or catch-up bursts.
- [ ] Open/close More options. Check hold, gap, count and start delay remain saved while hidden and inputs occupy one correct location after resize/DPI/view changes.
- [ ] Test Cursor and Fixed point, picker cancellation, remembered 0/0 and negative coordinates, named points and a changed display arrangement.
- [ ] In compact view, keep Keyflow focused with a target outside the app: mouse playback should continue. A target inside any Keyflow window must pause it and release holds. Full-size editing and keyboard playback keep their focus protection. Test the activation-key release status separately.
- [ ] Record clicks in a harmless target and while minimized; cancel/empty recording should create no unwanted macro. Build/edit/reorder/remove Click and Move-only steps, waits, movement time, holds, buttons, gaps, delay and loops.
- [ ] Pause/stop during movement and each double-click phase; resume without a repeated already-sent down. Verify copied points survive deletion of a named point.

## Appearance, feedback and window behavior

- [ ] Press/release brief taps, held keys, multiple modifiers and number-pad Enter; feedback should remain separate from selection and assignments. Test feedback off, minimize, device reconnect and reduced motion.
- [ ] Press both physical mouse side buttons separately. Confirm the upper/lower highlights now match the device, while left/right/middle and wheel feedback still work.
- [ ] Inspect assigned-key stripes, menu hover/press/focus cleanup, outside-click dismissal, idle submenu persistence and capture/name dialogs.
- [ ] Drag all edges/corners slowly and quickly, reverse direction, restore from tray/minimized and move across DPI settings. Check for duplicate captions, stale pixels, patchy areas or flashing. Bitmap checks alone do not establish real display presentation.
- [ ] Test compact/full restoration, the mirrored arrow, all exclusive switches, Start/Stop, title dragging, Alt+Space, keyboard activation and accessible names.
- [ ] Verify tray mode starts off. Enable it, minimize/close, restore, Stop all, Exit, disable it and restart Explorer. A missing tray icon must leave the app reachable. Switching apps should keep the main window visible.
- [ ] Check 100/125/150/200% DPI where available and measure idle, active, paused, animation and minimized CPU/frame behavior if making performance claims.

## Profiles, migration and package review

- [ ] Create, copy, rename, delete and switch profiles; restart and import/export each sample. Verify macro hotkeys, random offset, holds, fixed points and preferences persist without auto-starting imported output.
- [ ] Load supported older formats using copies, inspect the pre-v9 backup and verify converted timing. Reject malformed/conflicting input without replacing good profiles.
- [ ] Run the extracted user ZIP, follow START-HERE, open its local documentation/examples and compare the supplied checksums.
- [ ] Confirm product version 1.0 and Help marker Release prep build 11. Open an updated file while an old copy is running and check the close-the-old-copy notice.

## Optional Windows keyboard input probe

[tests/input_probe.cpp](../tests/input_probe.cpp) builds a small input receiver that records keyboard event timestamps and down/up information:

```sh
x86_64-w64-mingw32-g++ -std=c++17 -O2 -municode -mwindows -static tests/input_probe.cpp -o input_probe.exe -lshell32
```

Run `input_probe.exe probe.csv` on Windows, focus it and start a harmless rule. Close it when finished. It is a development tool, not part of the user package. A target rejecting synthetic input is a compatibility result; record the target rather than assuming scheduler timing failed.
