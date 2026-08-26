#!/usr/bin/env python3
"""Create deterministic safe-web and split-image release artifacts."""

from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import sys
import zipfile
from pathlib import Path

from verify_web_image import verify_web_image


SEGMENTS = (
    ("bootloader", 0x0, "bootloader/bootloader.bin"),
    ("partition_table", 0x8000, "partition_table/partition-table.bin"),
    ("application", 0x10000, "luigi_haunted_step.bin"),
)
PROTECTED = {"start": "0x356000", "size": "0x4000", "end_exclusive": "0x35a000"}


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def merge_web(build_dir: Path, output: Path) -> list[dict]:
    resolved = []
    end = 0
    for name, address, relative in SEGMENTS:
        path = build_dir / relative
        data = path.read_bytes()
        resolved.append((name, address, path, data))
        end = max(end, address + len(data))
    merged = bytearray(b"\xff" * end)
    metadata = []
    for name, address, path, data in resolved:
        merged[address:address + len(data)] = data
        metadata.append({
            "name": name,
            "address": hex(address),
            "size": len(data),
            "sha256": hashlib.sha256(data).hexdigest(),
            "filename": path.name,
        })
    output.write_bytes(merged)
    return metadata


def write_deterministic_zip(zip_path: Path, files: list[tuple[Path, str]]) -> None:
    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for source, archive_name in sorted(files, key=lambda item: item[1]):
            info = zipfile.ZipInfo(archive_name, (1980, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            archive.writestr(info, source.read_bytes())


def source_files(project_root: Path) -> list[tuple[Path, str]]:
    excluded_parts = {
        "build", "build-host", "managed_components", "releases", ".git", "__pycache__"
    }
    files = []
    for path in project_root.rglob("*"):
        relative = path.relative_to(project_root)
        if not path.is_file() or any(
            part in excluded_parts or part.startswith("release-")
            for part in relative.parts
        ):
            continue
        if path.name in {".DS_Store", "sdkconfig.old"} or path.suffix == ".pyc":
            continue
        files.append((path, str(Path("luigi-haunted-step-firmware") / relative)))
    return files


def build_release(build_dir: Path, out_dir: Path, version: str,
                  device_flashing_performed: bool = False) -> dict:
    out_dir.mkdir(parents=True, exist_ok=True)
    stem = f"luigi-haunted-step-{version}-esp32c3"
    web_path = out_dir / f"{stem}-web.bin"
    segments = merge_web(build_dir, web_path)
    manifest_path = out_dir / f"{stem}.manifest.json"
    manifest = {
        "product": "AI PASSPORT Luigi Haunted Step",
        "version": version,
        "chip": "esp32c3",
        "flash_size": "8MB",
        "flash_mode": "dio",
        "flash_frequency": "80MHz",
        "protected_identity": PROTECTED,
        "web_bin": {
            "filename": web_path.name,
            "address": "0x0",
            "size": web_path.stat().st_size,
            "sha256": sha256(web_path),
        },
        "segments": segments,
        "device_flashing_performed": device_flashing_performed,
    }
    manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    verify_web_image(web_path, manifest_path)

    instructions = out_dir / f"{stem}-INSTALL.txt"
    flash_status = (
        "This exact version was flashed to and boot-tested on a physical device.\n"
        if device_flashing_performed else
        "This package was built but was not flashed to a physical device.\n"
    )
    instructions.write_text(
        f"AI PASSPORT Luigi Haunted Step {version}\n\n"
        "Web: choose the *-web.bin file in the FoloToy landing-page flasher.\n"
        "CLI split addresses: bootloader 0x0, partition table 0x8000, app 0x10000.\n"
        "Never erase the whole flash. Never write 0x356000..0x359fff.\n"
        + flash_status,
        encoding="utf-8",
    )
    zip_path = out_dir / f"{stem}.zip"
    zip_files = [(web_path, web_path.name), (manifest_path, manifest_path.name),
                 (instructions, instructions.name)]
    for segment in segments:
        source = next(build_dir / relative for name, _, relative in SEGMENTS if name == segment["name"])
        zip_files.append((source, f"split/{segment['filename']}"))
    write_deterministic_zip(zip_path, zip_files)
    with zipfile.ZipFile(zip_path) as archive:
        if archive.read(web_path.name) != web_path.read_bytes():
            raise RuntimeError("ZIP web image does not match standalone web image")
        if archive.read(manifest_path.name) != manifest_path.read_bytes():
            raise RuntimeError("ZIP manifest does not match standalone manifest")
    source_zip = out_dir / f"{stem}-source.zip"
    write_deterministic_zip(source_zip, source_files(Path(__file__).resolve().parents[1]))
    return {
        "web_bin": str(web_path),
        "manifest": str(manifest_path),
        "zip": str(zip_path),
        "zip_sha256": sha256(zip_path),
        "source_zip": str(source_zip),
        "source_zip_sha256": sha256(source_zip),
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--build-dir", type=Path, default=Path("build"))
    parser.add_argument("--out-dir", type=Path, default=Path("releases"))
    parser.add_argument("--version", default="0.1.3")
    parser.add_argument("--device-flashed", action="store_true")
    args = parser.parse_args()
    print(json.dumps(build_release(
        args.build_dir, args.out_dir, args.version, args.device_flashed), indent=2))


if __name__ == "__main__":
    main()
