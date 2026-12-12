# Third-party notices

Keyflow's original source and assets use the root [MIT License](../LICENSE). Compiler and runtime components have their own notices.

See [NOTICES.txt](NOTICES.txt) for the toolchain summary. MinGW-w64 builds use static C++ and threading runtimes. These files preserve the toolchain distribution's notices:

- [GCC-runtime-copyright.txt](GCC-runtime-copyright.txt) — GCC runtime copyright and GCC Runtime Library Exception text, together with the toolchain distributor's related notices.
- [MinGW-w64-copyright.txt](MinGW-w64-copyright.txt) — MinGW-w64 and its included third-party portions, including runtime/threading components described there.
- [GPL-3.txt](GPL-3.txt) — GPL version 3 text referenced by the GCC runtime notice.

These files are notice collections from the original build toolchain; their presence does not mean every component described in those collections is linked into Keyflow. The GCC Runtime Library Exception permits eligible independent applications to be distributed under their own terms. Windows system DLLs are imported from the operating system and are not bundled here.

Visual Studio builds use the runtime configuration selected in CMake instead. If adding or changing bundled dependencies or a distribution toolchain, review and preserve that toolchain's applicable notices in release packages.
