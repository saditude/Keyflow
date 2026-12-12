# Test suites and input probe

The seven portable suites use supplied timestamps and returned events, so they run without a Windows desktop. Windows adds one integration executable that creates owned windows and checks controls/messages without injecting system input.

After configuring a build, `ctest --test-dir build -C Release -N` lists its registered suites without running them. Use the configured build directory, such as `build-tests` on Linux, when following the commands in the build guide.

| CTest name | Source | Checks |
| --- | --- | --- |
| `scheduler_and_profiles` | [core_tests.cpp](core_tests.cpp) | Repeat scheduling, modifier ownership, holds, stop/pause behavior and profile validation. |
| `mouse_and_motion` | [mouse_motion_tests.cpp](mouse_motion_tests.cpp) | Click phases, fractional CPS, random timing offset, bounded timing and easing. |
| `profile_menu_navigation` | [profile_menu_tests.cpp](profile_menu_tests.cpp) | Search, separators, wrapping and long profile lists. |
| `input_feedback_and_shortcuts` | [input_feedback_tests.cpp](input_feedback_tests.cpp) | Held/tap/wheel visual states and shared shortcut conflicts. |
| `recorded_and_manual_macros` | [sequence_macro_tests.cpp](sequence_macro_tests.cpp) | Recorded/manual timing parity, overlaps, loops, macro bindings and migration. |
| `mouse_paths_and_preferences` | [mouse_macro_tests.cpp](mouse_macro_tests.cpp) | Point movement/click sequences, recording, pause ownership and saved preferences. |
| `sample_profiles` | [example_profiles.cpp](example_profiles.cpp) | Real parsing and finite playback of shipped examples. |
| `windows_profile_controls` | [windows_ui_tests.cpp](windows_ui_tests.cpp) | Real Win32 control geometry, painting, accessibility, profile controls, raw-input decoding and included workflows. |

The Windows executable includes [compact_resize_tests.hpp](compact_resize_tests.hpp), [caption_rate_tests.hpp](caption_rate_tests.hpp), [macro_hotkey_tests.hpp](macro_hotkey_tests.hpp) and [window_settings_tests.hpp](window_settings_tests.hpp). Those headers are test fragments, not standalone programs. They cover compact/hold behavior, caption/timing fields, macro shortcut registration/rollback, mouse sequences and tray lifecycle.

[input_probe.cpp](input_probe.cpp) is an optional manual Windows keyboard-event receiver. It is not a test that CI runs and is not bundled in the end-user ZIP. Build/use instructions and the human smoke pass are in [TESTING.md](../docs/TESTING.md).

Assertions remain enabled for CMake Release test builds. Automated pixel/geometry checks do not establish presented frame rate, physical mouse orientation, real target acceptance or screen-reader quality. Record those observations separately in [VALIDATION.md](../docs/VALIDATION.md).
