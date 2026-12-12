# Repository and packaging scripts

These Python tools use the standard library and run from the repository root. They prepare files locally; they do not publish a release or change GitHub visibility.

| Tool | Input | Output and validation |
| --- | --- | --- |
| [check_repository.py](check_repository.py) | Source tree | Checks required files, consistent versions, action pins, local Markdown links and the file guide. |
| [package_release.py](package_release.py) | `--binary` Windows x64 executable | Verifies the PE header and creates the standalone app, user ZIP and SHA-256 manifest. Checks ZIP integrity, executable equality and bundled documentation. |
| [make_source_kit.py](make_source_kit.py) | Prepared release directory | Creates an optional source/release kit, preserving build helpers and GitHub configuration, then checks archived bytes and required entries. |

```sh
python scripts/check_repository.py
python scripts/package_release.py --binary dist/Keyflow.exe
python scripts/make_source_kit.py --output release/Keyflow-Open-Source-Kit.zip
```

For Visual Studio, pass `--binary build/Release/Keyflow.exe`. Package filenames use the CMake version; a supplied `--version` must match it. The user ZIP contains app instructions, examples and redistribution notices, while source/build/test files belong in the repository or optional developer kit. See [BUILDING.md](../docs/BUILDING.md) and [MAINTAINER.md](../docs/MAINTAINER.md).

The root `build-windows.cmd` and `build-mingw.sh` compile the app and run tests; they are source files and must not be filtered out as generated build directories.
