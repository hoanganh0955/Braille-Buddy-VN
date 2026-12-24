import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from prepare_sdcard import assemble, safe_relative  # noqa: E402
from validate_sdcard import validate  # noqa: E402


class SdPackageTests(unittest.TestCase):
    def test_package_reports_missing_audio_and_rejects_corruption(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder) / "sdcard"
            package = assemble(root, Path(folder) / "no_audio")
            self.assertFalse(package["production_ready"])
            self.assertEqual(package["missing_audio_count"],
                             package["required_audio_count"])
            self.assertEqual(package["dataset_status"], "SOURCE_VERIFIED")
            self.assertTrue(any(x.startswith("MISSING") for x in validate(root)))
            target = root / "config" / "device.json"
            target.write_text("{}", encoding="utf-8")
            self.assertTrue(any(x.startswith("SHA256") for x in validate(root)))

    def test_path_traversal_rejected(self):
        for path in ("/audio/../secret", "../../secret", "/audio\\secret"):
            with self.assertRaises(ValueError):
                safe_relative(path)

    def test_invalid_manifest_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "manifest.json").write_text(json.dumps({"files": [], "package_version": 99}),
                                                encoding="utf-8")
            self.assertIn("unsupported package/schema version", validate(root))
