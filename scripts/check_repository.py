#!/usr/bin/env python3
"""Check required project files, release versions, action pins, and local doc links."""
from pathlib import Path
import re
from urllib.parse import unquote
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parent.parent


def require(condition, message):
    if not condition:
        raise ValueError(message)


def include_repository_file(path):
    rel = path.relative_to(ROOT)
    ignored = {".git", ".vs", ".vscode", ".idea", "build", "dist", "release", "out", "__pycache__", "CMakeFiles", "Testing"}
    if any(part in ignored or part.startswith("build-") for part in rel.parts[:-1]):
        return False
    if path.name in {"CMakeUserPresets.json", "CMakeCache.txt", ".DS_Store", "Thumbs.db", ".env", "core_tests"} or path.name.startswith(".env.") or ".recovery-" in path.name:
        return False
    if path.suffix.lower() == ".kfp" and rel.parts[0] != "examples":
        return False
    return path.suffix.lower() not in {".exe", ".dll", ".obj", ".o", ".pdb", ".res", ".pyc", ".log", ".ilk", ".exp", ".lib"}


def main():
    required = (
        "LICENSE", "README.md", "docs/GETTING-STARTED.md", "docs/FILES.md",
        ".github/CONTRIBUTING.md", ".github/SECURITY.md", ".github/CODE_OF_CONDUCT.md",
        "CHANGELOG.md", "docs/VALIDATION.md", "third_party/NOTICES.txt", "CMakeLists.txt",
        "src/main.cpp", "src/core.hpp", "src/engine.hpp", "src/app.rc", "src/app.manifest",
        "docs/assets/keyflow-preview.png", "docs/BUILDING.md", "docs/TESTING.md",
        "docs/MAINTAINER.md", "docs/COMPATIBILITY.md", "third_party/README.md",
        ".github/workflows/ci.yml", ".github/workflows/release.yml",
        "examples/independent-repeats.kfp", "examples/two-step-sequence.kfp",
        "examples/mouse-clicker.kfp", "src/mouse.hpp", "src/motion.hpp", "src/frame_clock.hpp", "src/ui_mouse.hpp",
        "docs/MOUSE-AND-MOTION.md", "src/ui_profiles.hpp", "src/ui_profile_popup.hpp", "src/profile_menu_model.hpp",
        "tests/profile_menu_tests.cpp", "tests/windows_ui_tests.cpp", "docs/branding/README.md",
        "src/input_feedback.hpp", "src/input_events.hpp", "src/paint_buffer.hpp", "tests/input_feedback_tests.cpp",
        "src/sequence_recorder.hpp", "src/ui_macros.hpp", "src/macro_actions.hpp", "tests/sequence_macro_tests.cpp", "tests/macro_hotkey_tests.hpp",
        "src/window_geometry.hpp", "src/ui_window.hpp", "src/playback_policy.hpp", "tests/compact_resize_tests.hpp", "tests/caption_rate_tests.hpp", "docs/assets/keyflow-compact-preview.png",
        "src/profile_accessibility.hpp",
        "src/mouse_macro.hpp", "src/ui_mouse_macros.hpp", "src/mouse_macro_actions.hpp", "src/ui_settings.hpp",
        "tests/mouse_macro_tests.cpp", "tests/window_settings_tests.hpp", "examples/mouse-point-sequence.kfp",
        "docs/branding/keyflow-mark.svg", "scripts/build-mingw.sh", "scripts/build-windows.cmd",
        "tests/mouse_motion_tests.cpp", "docs/assets/keyflow-keyboard-preview.png",
        "docs/USER-GUIDE.md", "docs/releases/1.0.0.md",
        "src/README.md", "tests/README.md", "scripts/README.md", "docs/README.md", "docs/assets/README.md", ".github/CONFIGURATION.md",
    )
    for path in required:
        require((ROOT / path).is_file(), f"Missing required file: {path}")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    match = re.search(r"project\(Keyflow VERSION (\d+\.\d+\.\d+)", cmake)
    require(match is not None, "CMake project version missing")
    version = match.group(1)
    rc = (ROOT / "src/app.rc").read_text(encoding="utf-8")
    comma = version.replace(".", ",") + ",0"
    for field in ("FILEVERSION", "PRODUCTVERSION"):
        require(re.search(rf"^{field}\s+{re.escape(comma)}\s*$", rc, re.M), f"{field} does not match CMake")
    for field in ("FileVersion", "ProductVersion"):
        require(f'VALUE "{field}", "{version}"' in rc, f"{field} string does not match CMake")
    manifest = ET.parse(ROOT / "src/app.manifest").getroot()
    identity = manifest.find("{urn:schemas-microsoft-com:asm.v1}assemblyIdentity")
    require(identity is not None and identity.get("version") == version + ".0", "Manifest version does not match CMake")
    short = ".".join(version.split(".")[:2])
    require(f"KEYFLOW {short}" in (ROOT / "src/main.cpp").read_text(encoding="utf-8"), "Help display version does not match major.minor")

    readme = (ROOT / "README.md").read_text(encoding="utf-8")
    require("MADE WITH AI · TESTED BY A HUMAN" in readme[:1500], "Prominent AI / human testing disclosure missing")

    guide = (ROOT / "docs/FILES.md").read_text(encoding="utf-8")
    for path in ROOT.rglob("*"):
        rel = path.relative_to(ROOT)
        if not path.is_file() or not include_repository_file(path):
            continue
        target = Path("..").joinpath(rel).as_posix()
        if rel.parts[0] == "docs":
            target = Path(*rel.parts[1:]).as_posix()
        require(f"]({target})" in guide, f"File explanation missing from docs/FILES.md: {rel}")

    links = 0
    for path in ROOT.rglob("*.md"):
        if any(part in {"build", "dist", "release"} or part.startswith("build-") for part in path.relative_to(ROOT).parts):
            continue
        text = re.sub(r"```.*?```", "", path.read_text(encoding="utf-8"), flags=re.S)
        for target in re.findall(r"\]\(([^\s)]+)(?:\s+\"[^\"]*\")?\)", text):
            target = target.strip("<>").split("#", 1)[0]
            if not target or re.match(r"[a-zA-Z][a-zA-Z0-9+.-]*:", target):
                continue
            resolved = (path.parent / unquote(target)).resolve()
            require(resolved.is_relative_to(ROOT), f"Doc link escapes repository: {path.name}: {target}")
            require(resolved.exists(), f"Broken relative link in {path.relative_to(ROOT)}: {target}")
            links += 1
    for path in (ROOT / ".github/workflows").glob("*.yml"):
        for action in re.findall(r"uses:\s*([^\s#]+)", path.read_text(encoding="utf-8")):
            require(re.fullmatch(r"[\w.-]+/[\w./-]+@[a-f0-9]{40}", action), f"Action is not pinned: {action}")
    require((ROOT / "docs/assets/keyflow-preview.png").read_bytes().startswith(b"\x89PNG\r\n\x1a\n"), "Invalid preview image")
    print(f"PASS: required files, version {version}, {links} local doc links, action pins, preview asset")


if __name__ == "__main__":
    main()
