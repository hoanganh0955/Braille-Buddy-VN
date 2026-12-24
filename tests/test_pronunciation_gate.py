"""The current user-rejected pronunciation cannot be silently promoted."""
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from build_alphabet_audio import teaching
from diagnose_alphabet import GROUPS, metrics


class PronunciationGateTest(unittest.TestCase):
    def test_teaching_requires_human_approval_before_writing(self):
        entries = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(
            encoding="utf-8"))["entries"]
        with self.assertRaisesRegex(ValueError, "human pronunciation approval"):
            teaching(entries, None, {"a"})

    def test_diagnostic_artifacts_preserve_raw_and_active(self):
        report = json.loads((ROOT / "audio_diagnostics/reports/measurements.json").read_text(
            encoding="utf-8"))
        self.assertEqual(len(report), 29)
        self.assertEqual(len(GROUPS), 5)
        for row in report:
            for stage in ("raw_tts", "resampled", "trimmed", "normalized", "segmented", "final"):
                item = row["stages"][stage]
                self.assertEqual(metrics(ROOT / item["path"])["sha256"], item["sha256"])
            self.assertIn("raw_lower", row["candidates"])
            self.assertIn("context_repeat", row["candidates"])
            self.assertEqual(row["recommendation"], "HUMAN_SELECTION_REQUIRED")


if __name__ == "__main__":
    unittest.main()
