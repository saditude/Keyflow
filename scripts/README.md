# Build and packaging tools

Run these commands from the repository root. Python tools use the standard library. These tools prepare local builds and do not publish a release.

The Windows and MinGW build helpers locate the project root from their own script path, so they also work when invoked from another directory. Relative `--binary` and `--output-dir` arguments to the Python packager follow the terminal's current directory.

| Tool | Responsibility |
| --- | --- |
| [build-windows.cmd](build-windows.cmd) | Configures Visual Studio 2022 x64, builds Release, runs all Windows tests and copies the app to `dist`. |
| [build-mingw.sh](build-mingw.sh) | Cross-builds the Windows app with MinGW-w64 and runs seven native portable suites. |
| [check_repository.py](check_repository.py) | Checks required files, matching versions, pinned Actions, documentation links and file-guide coverage. |
| [package_release.py](package_release.py) | Validates a Windows x64 PE, creates the user ZIP and hashes, and verifies every archived byte and offline link. |

```sh
python scripts/check_repository.py
python scripts/package_release.py --binary dist/Keyflow.exe
```

For a Visual Studio build, pass `--binary build/Release/Keyflow.exe`. Package filenames use the CMake version; an explicit `--version` must match it. Build tools and tests belong in source control, while release downloads contain the app, instructions, samples and licenses.

See [BUILDING.md](../docs/BUILDING.md) for requirements and [MAINTAINER.md](../docs/MAINTAINER.md) for release steps.
