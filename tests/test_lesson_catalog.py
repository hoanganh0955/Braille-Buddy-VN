import copy
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from validate_lessons import validate  # noqa: E402


class LessonCatalogTests(unittest.TestCase):
    def test_source_verified_inventory_and_review_gate(self):
        source = ROOT / "assets" / "lessons.json"
        validate(source)
        data = json.loads(source.read_text(encoding="utf-8"))
        self.assertEqual(len(data["mappings"]), 29)
        self.assertTrue(all(entry["status"] == "SOURCE_VERIFIED"
                            for entry in data["mappings"].values()))
        self.assertEqual(data["mappings"]["ă"]["dots"], ["345"])
        self.assertEqual(data["mappings"]["ă"]["cells"], [28])
        self.assertEqual(data["mappings"]["đ"]["cells"], [46])
        forged = copy.deepcopy(data)
        for item in forged["mappings"].values():
            item["status"] = "INSTRUCTOR_APPROVED"
        forged["mapping_status"] = "INSTRUCTOR_APPROVED"
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "lessons.json"
            path.write_text(json.dumps(forged, ensure_ascii=False), encoding="utf-8")
            with self.assertRaises(AssertionError):
                validate(path)


if __name__ == "__main__":
    unittest.main()
