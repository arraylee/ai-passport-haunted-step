#!/usr/bin/env python3
"""Verify that a single-file web image cannot reach AI PASSPORT identity data."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path


PROTECTED_START = 0x356000


def verify_web_image(image_path: Path, manifest_path: Path | None = None) -> dict:
    image_path = Path(image_path)
    data = image_path.read_bytes()
    if len(data) <= 0x10000:
        raise ValueError("web image is too short to contain the application")
    if len(data) > PROTECTED_START:
        raise ValueError("web image reaches protected identity range")
    if data[0] != 0xE9:
        raise ValueError("bootloader ESP image magic is missing at 0x0")
    if data[0x8000:0x8002] != b"\xaa\x50":
        raise ValueError("partition table magic is missing at 0x8000")
    if data[0x10000] != 0xE9:
        raise ValueError("application ESP image magic is missing at 0x10000")
    digest = hashlib.sha256(data).hexdigest()
    if manifest_path is not None:
        manifest = json.loads(Path(manifest_path).read_text(encoding="utf-8"))
        expected = manifest.get("web_bin", {}).get("sha256")
        if expected != digest:
            raise ValueError("web image SHA-256 does not match manifest")
    return {"path": str(image_path), "size": len(data), "sha256": digest}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("image", type=Path)
    parser.add_argument("--manifest", type=Path)
    args = parser.parse_args()
    print(json.dumps(verify_web_image(args.image, args.manifest), indent=2))


if __name__ == "__main__":
    main()
