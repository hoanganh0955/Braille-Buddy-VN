import json
import struct
import shutil
import subprocess
import sys
import tempfile
import unittest
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from validate_audio import MANIFEST, validate  # noqa: E402
from normalize_wav import normalize  # noqa: E402


class AudioCatalogTests(unittest.TestCase):
    def test_inventory_and_wav_validation(self):
        data = json.loads(MANIFEST.read_text(encoding="utf-8"))
        self.assertGreaterEqual(len(data["files"]), 57)
        count, errors = validate(ROOT / "assets" / "audio_sd", inventory_only=True)
        self.assertEqual((count, errors), (len(data["files"]), []))
        with tempfile.TemporaryDirectory() as temp:
            sd = Path(temp)
            for index, item in enumerate(data["files"]):
                path = sd / item["path"].lstrip("/")
                path.parent.mkdir(parents=True, exist_ok=True)
                with wave.open(str(path), "wb") as wav:
                    wav.setnchannels(1)
                    wav.setsampwidth(2)
                    wav.setframerate(16000)
                    wav.writeframes(struct.pack("<h", 1000 + index) * 160 + b"\0\0" * 8000)
            self.assertEqual(validate(sd, check_metadata=False), (len(data["files"]), []))
            first = sd / data["files"][0]["path"].lstrip("/")
            first.unlink()
            _, errors = validate(sd, check_metadata=False)
            self.assertIn(f"MISSING {data['files'][0]['path']}", errors)
            second = sd / data["files"][1]["path"].lstrip("/")
            with wave.open(str(second), "wb") as wav:
                wav.setnchannels(1)
                wav.setsampwidth(2)
                wav.setframerate(16000)
                wav.writeframes(struct.pack("<h", 1000) * 480001)
            _, errors = validate(sd, check_metadata=False)
            self.assertIn(f"TOO_LONG {data['files'][1]['path']}", errors)
            third = sd / data["files"][2]["path"].lstrip("/")
            with wave.open(str(third), "wb") as wav:
                wav.setnchannels(1)
                wav.setsampwidth(2)
                wav.setframerate(16000)
                wav.writeframes(struct.pack("<h", 32767) * 160)
            _, errors = validate(sd, check_metadata=False)
            self.assertIn(f"CLIPPED {data['files'][2]['path']}", errors)

    @unittest.skipUnless(shutil.which("ffmpeg"), "ffmpeg not installed")
    def test_normalize_recording(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "source.wav"
            target = Path(temp) / "out.wav"
            with wave.open(str(source), "wb") as wav:
                wav.setnchannels(2)
                wav.setsampwidth(2)
                wav.setframerate(8000)
                wav.writeframes(b"\0\0\0\0" * 80 +
                                (struct.pack("<hh", 1000, 1000) * 800))
            normalize(source, target)
            with wave.open(str(target), "rb") as wav:
                self.assertEqual((wav.getnchannels(), wav.getsampwidth(),
                                  wav.getframerate()), (1, 2, 16000))
                self.assertGreater(wav.getnframes(), 0)
                pcm = wav.readframes(wav.getnframes())
                self.assertEqual(pcm[-16000:], b"\0" * 16000)
                self.assertNotEqual(pcm[-16002:-16000], b"\0\0")

    @unittest.skipUnless(shutil.which("ffmpeg"), "ffmpeg not installed")
    def test_tail_idempotent_with_existing_silence(self):
        with tempfile.TemporaryDirectory() as temp:
            source, first, second = (Path(temp) / name for name in ("in.wav", "one.wav", "two.wav"))
            with wave.open(str(source), "wb") as wav:
                wav.setnchannels(1)
                wav.setsampwidth(2)
                wav.setframerate(16000)
                wav.writeframes(b"\0\0" * 4000 + struct.pack("<h", 8000) * 3200 +
                                b"\0\0" * 24000)
            normalize(source, first)
            normalize(first, second)
            with wave.open(str(first), "rb") as a, wave.open(str(second), "rb") as b:
                self.assertEqual(a.getnframes(), b.getnframes())
                self.assertEqual(a.readframes(a.getnframes())[-16000:], b"\0" * 16000)

    @unittest.skipUnless(shutil.which("ffmpeg"), "ffmpeg not installed")
    def test_silent_input_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "silent.wav"
            with wave.open(str(source), "wb") as wav:
                wav.setnchannels(1)
                wav.setsampwidth(2)
                wav.setframerate(16000)
                wav.writeframes(b"\0\0" * 10000)
            with self.assertRaises(ValueError):
                normalize(source, Path(temp) / "out.wav")

    @unittest.skipUnless(shutil.which("ffmpeg"), "ffmpeg not installed")
    def test_short_speech_and_insufficient_tail(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "short.wav"
            target = Path(temp) / "normalized.wav"
            with wave.open(str(source), "wb") as wav:
                wav.setnchannels(1)
                wav.setsampwidth(2)
                wav.setframerate(16000)
                wav.writeframes(struct.pack("<h", 7000) * 960 + b"\0\0" * 2000)
            normalize(source, target)
            with wave.open(str(target), "rb") as wav:
                pcm = wav.readframes(wav.getnframes())
                self.assertEqual(pcm[-16000:], b"\0" * 16000)
                self.assertNotEqual(pcm[-16002:-16000], b"\0\0")

    def test_invalid_wav_input_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "bad.wav"
            source.write_bytes(b"not a wave")
            with self.assertRaises((subprocess.CalledProcessError, wave.Error)):
                normalize(source, Path(temp) / "out.wav")


if __name__ == "__main__":
    unittest.main()
