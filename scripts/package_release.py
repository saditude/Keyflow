#!/usr/bin/env python3
"""Package a Windows x64 executable using only the Python standard library."""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import zipfile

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
        "README.md", "LICENSE", "THIRD-PARTY-NOTICES.txt", "VALIDATION.md",
        "CHANGELOG.md", "CONTRIBUTING.md", "CODE_OF_CONDUCT.md", "SECURITY.md",
    )]
    for directory in ("docs", "examples", "third_party", "branding"):
        files.extend(p for p in (ROOT / directory).rglob("*") if p.is_file())
    for path in files:
        if not path.is_file():
            raise ValueError(f"Missing release document: {path}")

    output = args.output_dir.resolve()
    output.mkdir(parents=True, exist_ok=True)
    (output / "Keyflow.exe").write_bytes(data)
    exe_hash = hashlib.sha256(data).hexdigest()
    archive_path = output / f"Keyflow-v{version}-Windows-x64.zip"
    with zipfile.ZipFile(archive_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        add_bytes(archive, "Keyflow.exe", data)
        add_bytes(archive, "SHA256SUMS.txt", f"{exe_hash}  Keyflow.exe\n".encode("ascii"))
        for path in sorted(files):
            add_bytes(archive, path.relative_to(ROOT).as_posix(), path.read_bytes())
    with zipfile.ZipFile(archive_path) as archive:
        if archive.testzip() is not None or archive.read("Keyflow.exe") != data:
            raise ValueError("Release ZIP validation failed")
    zip_hash = hashlib.sha256(archive_path.read_bytes()).hexdigest()
    sums = f"{exe_hash}  Keyflow.exe\n{zip_hash}  {archive_path.name}\n"
    (output / "SHA256SUMS.txt").write_text(sums, encoding="ascii")
    print(f"Packaged Keyflow {version} for Windows x64")
    for path in (output / "Keyflow.exe", archive_path, output / "SHA256SUMS.txt"):
        print(path)


if __name__ == "__main__":
    main()
