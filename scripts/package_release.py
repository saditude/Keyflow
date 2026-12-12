#!/usr/bin/env python3
"""Package a Windows x64 executable using only the Python standard library."""
import argparse
import hashlib
import posixpath
from pathlib import Path
import re
import struct
import zipfile
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parent.parent


def project_version():
    source = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    match = re.search(r"project\(Keyflow VERSION (\d+\.\d+\.\d+)", source)
    if not match:
        raise ValueError("Cannot find the CMake project version")
    return match.group(1)


def check_pe(data):
    if len(data) < 64 or data[:2] != b"MZ":
        raise ValueError("Input is not a Windows PE executable")
    offset = struct.unpack_from("<I", data, 0x3C)[0]
    if offset + 26 > len(data) or data[offset:offset + 4] != b"PE\0\0":
        raise ValueError("Input has an invalid PE header")
    machine = struct.unpack_from("<H", data, offset + 4)[0]
    magic = struct.unpack_from("<H", data, offset + 24)[0]
    if machine != 0x8664 or magic != 0x20B:
        raise ValueError("Keyflow releases must be PE32+ Windows x64 builds")


def add_bytes(archive, name, data):
    # Stable ZIP metadata; this does not make compiler output reproducible.
    info = zipfile.ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
    info.compress_type = zipfile.ZIP_DEFLATED
    info.external_attr = 0o100644 << 16
    archive.writestr(info, data)


def check_bundled_links(contents):
    """Keep the offline user package self-contained for local Markdown links."""
    for name, data in contents.items():
        if not name.endswith(".md"):
            continue
        text = re.sub(r"```.*?```", "", data.decode("utf-8"), flags=re.S)
        for target in re.findall(r"\]\(([^\s)]+)(?:\s+\"[^\"]*\")?\)", text):
            target = unquote(target.strip("<>").split("#", 1)[0])
            if not target or re.match(r"[a-zA-Z][a-zA-Z0-9+.-]*:", target):
                continue
            resolved = posixpath.normpath(posixpath.join(posixpath.dirname(name), target))
            if resolved.startswith("../") or (resolved not in contents and not any(p.startswith(resolved.rstrip("/") + "/") for p in contents)):
                raise ValueError(f"Missing bundled documentation target: {name}: {target}")


def relocate_document(data, source_name, archive_name, destinations):
    """Keep local links correct when the quick start becomes the ZIP's README."""
    def replace(match):
        target = match[1]
        file, marker, fragment = target.partition("#")
        if not file or re.match(r"[a-zA-Z][a-zA-Z0-9+.-]*:", file):
            return match[0]
        source_target = posixpath.normpath(posixpath.join(posixpath.dirname(source_name), unquote(file)))
        destination = destinations.get(source_target, source_target)
        relative = posixpath.relpath(destination, posixpath.dirname(archive_name) or ".")
        return "](" + relative + (marker + fragment if marker else "") + ")"
    text = data.decode("utf-8")
    return re.sub(r"\]\(([^\s)]+)\)", replace, text).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--version", default=None)
    parser.add_argument("--output-dir", type=Path, default=ROOT / "release")
    args = parser.parse_args()
    version = project_version()
    if args.version is not None and args.version != version:
        parser.error("--version must match the CMake project version")
    data = args.binary.read_bytes()
    check_pe(data)

    files = [ROOT / name for name in (
        "docs/GETTING-STARTED.md", "LICENSE",
        "docs/USER-GUIDE.md", "docs/COMPATIBILITY.md", "docs/MOUSE-AND-MOTION.md",
        f"docs/releases/{version}.md",
    )]
    files.extend(p for p in (ROOT / "docs/assets").iterdir() if p.is_file() and p.suffix in {".png", ".svg"})
    for directory in ("examples", "third_party"):
        files.extend(p for p in (ROOT / directory).rglob("*") if p.is_file())
    for path in files:
        if not path.is_file():
            raise ValueError(f"Missing release document: {path}")

    output = args.output_dir.resolve()
    output.mkdir(parents=True, exist_ok=True)
    (output / "Keyflow.exe").write_bytes(data)
    exe_hash = hashlib.sha256(data).hexdigest()
    contents = {"Keyflow.exe": data, "SHA256SUMS.txt": f"{exe_hash}  Keyflow.exe\n".encode("ascii")}
    destinations = {p.relative_to(ROOT).as_posix(): p.relative_to(ROOT).as_posix() for p in files}
    destinations["docs/GETTING-STARTED.md"] = "README.md"
    for path in sorted(files):
        source_name = path.relative_to(ROOT).as_posix()
        archive_name = destinations[source_name]
        payload = path.read_bytes()
        if path.suffix == ".md":
            payload = relocate_document(payload, source_name, archive_name, destinations)
        contents[archive_name] = payload
    check_bundled_links(contents)
    archive_path = output / f"Keyflow-v{version}-Windows-x64.zip"
    with zipfile.ZipFile(archive_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for name, payload in contents.items():
            add_bytes(archive, name, payload)
    with zipfile.ZipFile(archive_path) as archive:
        if archive.testzip() is not None or archive.read("Keyflow.exe") != data:
            raise ValueError("Release ZIP validation failed")
        for name, payload in contents.items():
            if archive.read(name) != payload:
                raise ValueError(f"Release document byte mismatch: {name}")
    zip_hash = hashlib.sha256(archive_path.read_bytes()).hexdigest()
    sums = f"{exe_hash}  Keyflow.exe\n{zip_hash}  {archive_path.name}\n"
    (output / "SHA256SUMS.txt").write_text(sums, encoding="ascii")
    print(f"Packaged Keyflow {version} for Windows x64")
    for path in (output / "Keyflow.exe", archive_path, output / "SHA256SUMS.txt"):
        print(path)


if __name__ == "__main__":
    main()
