import hashlib
import importlib.util
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "verify_web_image", ROOT / "scripts" / "verify_web_image.py"
)
VERIFY = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(VERIFY)


def valid_image(length=0x18000):
    data = bytearray(b"\xff" * length)
    data[0] = 0xE9
    data[0x8000:0x8002] = b"\xaa\x50"
    data[0x10000] = 0xE9
    return data


class ReleaseVerifierTest(unittest.TestCase):
    def test_accepts_safe_web_image_and_matching_manifest(self):
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "web.bin"
            image.write_bytes(valid_image())
            digest = hashlib.sha256(image.read_bytes()).hexdigest()
            manifest = Path(directory) / "manifest.json"
            manifest.write_text(json.dumps({"web_bin": {"sha256": digest}}))
            result = VERIFY.verify_web_image(image, manifest)
            self.assertEqual(result["size"], 0x18000)
            self.assertEqual(result["sha256"], digest)

    def test_rejects_image_that_reaches_protected_identity(self):
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "web.bin"
            image.write_bytes(valid_image(0x356001))
            with self.assertRaisesRegex(ValueError, "protected"):
                VERIFY.verify_web_image(image)

    def test_rejects_wrong_magic(self):
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "web.bin"
            data = valid_image()
            data[0x8000] = 0
            image.write_bytes(data)
            with self.assertRaisesRegex(ValueError, "partition"):
                VERIFY.verify_web_image(image)

    def test_rejects_manifest_hash_mismatch(self):
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "web.bin"
            image.write_bytes(valid_image())
            manifest = Path(directory) / "manifest.json"
            manifest.write_text(json.dumps({"web_bin": {"sha256": "0" * 64}}))
            with self.assertRaisesRegex(ValueError, "SHA-256"):
                VERIFY.verify_web_image(image, manifest)

    def test_release_records_version_and_physical_flash_status(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            build = root / "build"
            (build / "bootloader").mkdir(parents=True)
            (build / "partition_table").mkdir(parents=True)
            (build / "bootloader/bootloader.bin").write_bytes(b"\xe9" + b"\x00" * 63)
            (build / "partition_table/partition-table.bin").write_bytes(
                b"\xaa\x50" + b"\xff" * 62
            )
            (build / "luigi_haunted_step.bin").write_bytes(b"\xe9" + b"\x00" * 63)
            out = root / "out"
            subprocess.run(
                [
                    sys.executable, str(ROOT / "scripts/release.py"),
                    "--build-dir", str(build),
                    "--out-dir", str(out),
                    "--version", "9.8.7",
                    "--device-flashed",
                ],
                check=True,
            )
            manifest = json.loads(
                (out / "luigi-haunted-step-9.8.7-esp32c3.manifest.json").read_text()
            )
            install = (out / "luigi-haunted-step-9.8.7-esp32c3-INSTALL.txt").read_text()
            self.assertTrue(manifest["device_flashing_performed"])
            self.assertIn("Luigi Haunted Step 9.8.7", install)
            self.assertIn("flashed to and boot-tested", install)


if __name__ == "__main__":
    unittest.main()
