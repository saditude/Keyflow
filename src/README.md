# Native application source

The application is compiled from `main.cpp` and `app.rc`. The other headers separate responsibilities; UI fragments share the private application namespace and are included by the main translation unit, not compiled on their own.

| Area | Responsibility |
| --- | --- |
| Portable models and schedulers | `core.hpp`, `mouse.hpp`, `mouse_macro.hpp`, `sequence_recorder.hpp`: validation, profile data, deterministic playback and explicit recordings. |
| Windows playback | `engine.hpp`: worker thread, waitable deadlines, pause decisions and SendInput delivery with balanced releases. |
| Window and rendering | `window_geometry.hpp`, `ui_window.hpp`, `paint_buffer.hpp`, `motion.hpp`, `frame_clock.hpp`: proportional geometry, compact controls, buffering and animation scheduling. |
| Input and profiles | `input_events.hpp`, `input_feedback.hpp`, `ui_profiles.hpp`, `ui_profile_popup.hpp`, `profile_menu_model.hpp`, `profile_accessibility.hpp`: physical feedback, themed navigation and accessible control behavior. |
| Editors and actions | `ui_mouse.hpp`, `ui_macros.hpp`, `ui_mouse_macros.hpp`, `macro_actions.hpp`, `mouse_macro_actions.hpp`, `ui_settings.hpp`: editing, capture, saved points, hotkeys, options and tray lifecycle. |

Windows resources hold the icon, product version, DPI awareness and normal-user privilege request. Raw side-button identities remain XBUTTON1/XBUTTON2; the mouse drawing maps them to the lower/upper highlights respectively.

Physical input feedback is separate from saved assignments: lighting a key never adds a playback rule or changes the selected key. Keep that boundary intact when editing the keyboard and mouse views.

See [FILES.md](../docs/FILES.md) for every individual file, [BUILDING.md](../docs/BUILDING.md) for compiler commands, and [tests/README.md](../tests/README.md) for verification boundaries. Keep platform calls out of the portable schedulers and release generated holds on stop/pause/error paths.
