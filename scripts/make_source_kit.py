#!/usr/bin/env python3
"""Build a source/release kit, preserving convenience scripts and hidden config."""
import argparse
import hashlib
from pathlib import Path
import zipfile
from package_release import project_version
from check_repository import main as check_repository

ROOT = Path(__file__).resolve().parent.parent


def include_source(path):
    rel = path.relative_to(ROOT)
    # Apply directory rules to directories ONLY: build-mingw.sh and
    # build-windows.cmd are source files and must never match build-* folders.
    if any(part in {".git", "build", "dist", "release", "__pycache__"} or part.startswith("build-") for part in rel.parts[:-1]):
        return False
    if path.name == ".env" or path.name.startswith(".env."):
        return False
    return path.suffix.lower() not in {".exe", ".dll", ".obj", ".o", ".pdb", ".res", ".pyc"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--release-dir", type=Path, default=ROOT / "release")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    check_repository()
    version = project_version()
    release = args.release_dir.resolve()
    expected_assets = [release / "Keyflow.exe", release / f"Keyflow-v{version}-Windows-x64.zip", release / "SHA256SUMS.txt"]
    for path in expected_assets:
        if not path.is_file():
            raise ValueError(f"Run package_release.py first; missing {path.name}")
    for line in (release / "SHA256SUMS.txt").read_text(encoding="ascii").splitlines():
        digest, name = line.split()
        path = (release / name).resolve()
        if not path.is_relative_to(release) or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError("Release checksum verification failed")
    files = [(p, "Keyflow/" + p.relative_to(ROOT).as_posix()) for p in sorted(ROOT.rglob("*")) if p.is_file() and not p.is_symlink() and include_source(p) and p.resolve() != args.output.resolve()]
    files.extend((p, "release-assets/" + p.name) for p in expected_assets)
    files.extend((ROOT / name, "release-assets/" + name) for name in ("LICENSE", "THIRD-PARTY-NOTICES.txt"))
    files.extend((p, "release-assets/third_party/" + p.name) for p in sorted((ROOT / "third_party").iterdir()) if p.is_file())
    instructions = f"""# Keyflow {version} open-source kit

## Contents

- **Keyflow/**: upload its contents to a public source repository, including hidden .github, .gitignore, and .gitattributes files. This folder includes source, build scripts, tests, README, documentation, MIT license, sample profiles, and branding.
- **release-assets/**: standalone Windows x64 executable, user ZIP, SHA-256 checksums, and redistribution notices. Attach these assets to a release; do not commit generated binaries to the source tree.

Start with Keyflow/README.md, then Keyflow/docs/MAINTAINER.md for GitHub setup. The project is in private development. Preparing this archive does not publish a release.

## Development version and disclosure

All current builds stay at version 1.0 until the maintainer is ready to release. The README prominently states: **MADE WITH AI · TESTED BY A HUMAN**. Human testing is maintainer-reported; see VALIDATION.md for the status of the newest changes.

## Upgrading and motion

Close the older Keyflow process before opening the new executable. Version 1.0 supports keyboard modes, a simple autoclicker with duration fields/custom CPS/random timing offset, mouse macros and optional tray behavior. It reads profile formats 1–9 and writes format 9, preserving a one-time pre-v9 backup of old settings. Read docs/MOUSE-AND-MOTION.md for controls and downgrade instructions.

Animations use eased transitions and an on-demand frame timer targeting roughly 60 frame requests per second. Windows UI/input behavior and actual frame rate remain unverified in this environment. Binaries are unsigned. See VALIDATION.md for completed checks and docs/TESTING.md for the remaining Windows checks.

## Branding

Keyflow/branding contains the banner, hero artwork, transparent PNG/SVG logo and wordmark variants, icon, palette, and generation prompts. The README previews are source-based renders; promotional illustrations are not screenshots.

Convenience build scripts are included in this kit; the earlier kit's filename filter incorrectly omitted them. The source-kit script now checks their presence in the ZIP.
"""
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        archive.writestr("START-HERE.md", instructions)
        for path, name in files:
            archive.write(path, name)
    with zipfile.ZipFile(args.output) as archive:
        if archive.testzip() is not None:
            raise ValueError("Source ZIP integrity check failed")
        for path, name in files:
            if archive.read(name) != path.read_bytes():
                raise ValueError(f"Source ZIP byte mismatch: {name}")
        for required in ("Keyflow/build-mingw.sh", "Keyflow/build-windows.cmd", "Keyflow/.github/workflows/ci.yml", "Keyflow/src/ui_mouse.hpp", "Keyflow/src/ui_profiles.hpp"):
            if required not in archive.namelist():
                raise ValueError(f"Missing required archived source: {required}")
    print(f"Verified {len(files)} source/release files: {args.output}")


if __name__ == "__main__":
    main()
