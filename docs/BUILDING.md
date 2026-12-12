# Building Keyflow

## Requirements

The application uses C++17 and Windows system libraries: GDI+, common controls/dialogs, Shell, COM, DWM, GDI, and User32. No third-party GUI toolkit or package manager is needed to build the app. A Python 3.9+ interpreter is optional for release packaging and repository checks.

## Windows / Visual Studio

Install Visual Studio 2022 or Build Tools for Visual Studio 2022 with:

- Desktop development with C++ and the x64 MSVC toolchain.
- A Windows 10 or 11 SDK.
- CMake 3.20 or newer, available on PATH.

Run from a terminal in the repository root:

```bat
build-windows.cmd
```

The helper explicitly selects Visual Studio 2022 x64, builds Release, runs tests, then copies the application to `dist\Keyflow.exe`. The application uses the static MSVC runtime configuration. The core test executable is a development tool and is not included in user release packages.

Equivalent commands:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The executable is at `build/Release/Keyflow.exe`. For a different installed Visual Studio generator, use the manual commands with the corresponding generator name.

## Linux / MinGW-w64

On Debian or Ubuntu, a typical toolchain installation is:

```sh
sudo apt-get update
sudo apt-get install g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64 g++
```

Then run:

```sh
bash build-mingw.sh
```

If your distribution exposes only a suffixed compiler name:

```sh
CXX=x86_64-w64-mingw32-g++-posix bash build-mingw.sh
```

You can also override `WINDRES`. The script produces `dist/Keyflow.exe`, links GCC/C++/threading runtimes statically, and uses native `g++` to build and run portable tests. Cross-compilation does not run the Windows interface.

## Portable tests only

Using CMake on Linux:

```sh
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure
```

Or compile directly:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/core_tests.cpp -o core_tests
./core_tests
```

Test assertions remain enabled in Release CMake builds. Sanitizer options and Windows smoke tests are documented in [TESTING.md](TESTING.md).

## Package a release

From the repository root, using Python 3.9 or newer:

```sh
python scripts/check_repository.py
python scripts/package_release.py --binary dist/Keyflow.exe
```

For a Visual Studio build, use `--binary build/Release/Keyflow.exe`. The version defaults to the CMake project version. `--version` may be supplied, but must match it.

The script validates the binary's Windows x64 PE header and writes:

- `release/Keyflow.exe` — standalone executable.
- `release/Keyflow-v1.0.0-Windows-x64.zip` — executable, user documentation, sample profiles, and license/runtime notices.
- `release/SHA256SUMS.txt` — checksums for the standalone executable and ZIP.

Version numbers in these paths follow the current project version. GitHub provides separate source-code archives for a tagged release. Release packaging does not sign the executable or establish that runtime testing passed.

See [MAINTAINER.md](MAINTAINER.md) for publishing and version updates.

## Build a complete source kit

After packaging a release:

```sh
python scripts/make_source_kit.py --output release/Keyflow-Open-Source-Kit.zip
```

The kit includes a clean `Keyflow/` repository and `release-assets/`. Its archive check explicitly verifies both convenience build scripts and hidden GitHub workflow files are present. Directory exclusions apply only to directories, preserving filenames such as `build-mingw.sh`. Do not attach this full kit as the ordinary end-user download when a smaller Windows ZIP or executable is sufficient.
