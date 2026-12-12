# Compatibility and behavior

## Windows target

Keyflow targets Windows 10 / 11 on x64. The application uses standard Windows libraries and SendInput. Linux is supported for cross-compilation and portable tests; macOS/Linux desktop applications are not supplied.

Secure desktop screens cannot be automated. Applications running at a higher privilege level may reject input from a normally started Keyflow process. Match the target's privilege level only when necessary.

Some games, anti-cheat systems, protected software, and raw-input paths ignore generated input. Keyflow provides no bypass for those restrictions. Notepad is a useful baseline target.

## Focus and holds

Keyboard output goes to the focused application. Keyboard playback and full-size mouse editing pause while a Keyflow window has focus and release generated holds. Compact mouse playback instead checks its actual cursor, fixed-point or macro target: a target inside Keyflow pauses it; Keyflow having focus alone does not. Repeat schedules restart on resume. A sequence interrupted during a key hold releases that key and advances to the next step; if that finishes a loop, the loop is counted. No further sequence progress happens while paused.

The scheduler tracks ownership of modifiers shared by several generated chords. Physical keyboard input can still interact with generated keys, particularly if you hold modifiers during playback. Avoid mixing physical shortcuts with active macros when their combined effect would be unwanted.

## Keyboard layout

The on-screen keyboard uses a US-style arrangement. Key labels and physical scan-code output may differ on another Windows keyboard layout. This is a key automation app, not a text-string typing engine. Numpad Enter is represented separately; Num Lock changes number-pad behavior. The laptop Fn key often never reaches Windows, while some Fn-generated media events do.

## Timing

Intervals and holds are best-effort requests to the Windows scheduler. System load, focus changes, and the target's event handling affect observed timing. Missed repeats are skipped rather than replayed in a burst. A 10 ms configured interval is not a guarantee of exactly 100 accepted events per second in every application.

## Distribution

Distributed binaries are currently unsigned. An unknown-publisher prompt may appear, and input-automation software can be treated differently by security tools or application policies. Check the source, origin, release notes, and published checksums when evaluating a download. The project does not claim universal antivirus clearance or compatibility with every application.

## Version 1.0 specifics

Mouse actions use SendInput too. Fixed points are virtual-desktop coordinates and may become invalid when displays move. Double-click recognition depends on the target and its configured threshold. The Windows animation setting can suppress app motion. Rendering uses native GDI+ with cached fonts and a persistent drawing buffer; frame rate is not certified, and perceived smoothness depends on the machine and display. See [mouse and motion behavior](MOUSE-AND-MOTION.md).
