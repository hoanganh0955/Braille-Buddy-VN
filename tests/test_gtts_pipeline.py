import array
import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import generate_audio as ga


class GttsPipelineTest(unittest.TestCase):
    def test_stage_inventory_and_active_audio_unchanged(self):
        benchmark = json.loads((ROOT / "audio_diagnostics/gtts/reports/benchmark.json").read_text(encoding="utf-8"))
        stage = json.loads((ROOT / "audio_diagnostics/gtts/reports/stage_manifest.json").read_text(encoding="utf-8"))
        old = json.loads((ROOT / "audio_diagnostics/reports/measurements.json").read_text(encoding="utf-8"))
        self.assertEqual((len(benchmark), len(stage)), (29, 73))
        for row in old:
            target = ROOT / "assets/audio_sd/audio/letters" / (row["slug"] + ".wav")
            self.assertEqual(hashlib.sha256(target.read_bytes()).hexdigest(),
                             row["stages"]["final"]["sha256"])

    def test_provider_cache_and_unicode(self):
        self.assertNotEqual(ga.key_for("Ă", True), ga.key_for("Ă", False))
        self.assertNotEqual(ga.key_for("Ă", True), ga.key_for("Ă", True, "other"))
        with self.assertRaises(ValueError):
            ga.key_for("A\u0306", True)
        with tempfile.TemporaryDirectory() as temp:
            original = ga.DIAG
            ga.DIAG = Path(temp)
            try:
                src = Path(temp) / "tone.wav"
                pcm = array.array("h", [1200] * 3200)
                ga.write_pcm(src, pcm)
                mp3 = Path(temp) / "tone.mp3"
                subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
                                "-i", str(src), str(mp3)], check=True)
                calls = []

                def save(text, slow, target):
                    calls.append((text, slow))
                    target.write_bytes(mp3.read_bytes())

                provider = ga.GttsProvider(0, save, "fixture")
                raw, wav = provider.synthesize("A\u0306", True)
                self.assertTrue(raw.exists())
                self.assertTrue(ga.read_pcm(wav))
                provider.synthesize("Ă", True)
                self.assertEqual(calls, [("Ă", True)])  # NFC and resume from cache
                self.assertEqual(hashlib.sha256(raw.read_bytes()).digest(),
                                 hashlib.sha256(mp3.read_bytes()).digest())
            finally:
                ga.DIAG = original

    def test_failed_request_stops_and_no_partial_cache(self):
        with tempfile.TemporaryDirectory() as temp:
            original = ga.DIAG
            ga.DIAG = Path(temp)
            try:
                def rejected(_text, _slow, _target):
                    raise RuntimeError("429 rate limited")
                with self.assertRaisesRegex(RuntimeError, "request stopped"):
                    ga.GttsProvider(0, rejected, "fixture").synthesize("Ă", True)
                self.assertEqual(list(Path(temp).rglob("*.mp3")), [])
            finally:
                ga.DIAG = original

    def test_segments_exact_pauses_and_idempotent_tail(self):
        letter = array.array("h", [1000] * 10000)
        instruction = array.array("h", [0] * 100 + [800] * 8000)
        data = ga.teaching_pcm(letter, instruction)
        self.assertEqual(data[10000:19600], array.array("h", [0] * 9600))
        self.assertEqual(data[-8000:], array.array("h", [0] * 8000))
        self.assertEqual(len(data), 10000 + 9600 + 8000 + 8000)
        self.assertEqual(ga.with_tail(data), data)
        with self.assertRaises(ValueError):
            ga.with_tail(array.array("h", [0] * 100))


if __name__ == "__main__":
    unittest.main()
