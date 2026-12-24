import json
import sys
import unittest
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from validate_alphabet_audio import validate, zero_runs  # noqa: E402
from build_alphabet_audio import read_pcm, INTERNAL, TAIL  # noqa: E402


class AlphabetAudioTests(unittest.TestCase):
    def test_29_segmented_prompts_and_source_dots(self):
        self.assertEqual(validate(ROOT / "assets/audio_sd"), [])
        data = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(encoding="utf-8"))
        self.assertEqual(len(data["entries"]), 29)
        for entry in data["entries"]:
            self.assertEqual(entry["pronunciation_review_status"], "HUMAN_REVIEW_PENDING")
            self.assertTrue(unicodedata.is_normalized("NFC", entry["character"]))
            wav = ROOT / "assets/audio_sd/audio/letters" / Path(entry["audio_source"]).name
            runs = zero_runs(read_pcm(wav))
            self.assertEqual(runs.count(INTERNAL), 1)
            self.assertEqual(runs[-1], TAIL)

    def test_benchmark_inventory_has_case_variants_and_comparisons(self):
        items = json.loads((ROOT / "assets/alphabet_benchmark/manifest.json").read_text(encoding="utf-8"))
        isolated = [item for item in items if "character" in item]
        comparisons = [item for item in items if "comparison" in item]
        self.assertEqual(len(isolated), 104)
        self.assertEqual(len(comparisons), 5)
        self.assertTrue(all((ROOT / item["path"]).is_file() for item in items))


if __name__ == "__main__":
    unittest.main()
