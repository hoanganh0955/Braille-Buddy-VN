"""Measure every speech asset and update review metadata without claiming listening approval."""
import array
import hashlib
import json
import math
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "assets/audio_manifest.json"
TEXT = ROOT / "assets/audio_text.json"
ORIGINAL = ROOT / "assets/audio_original_text.json"


def measure(path: Path) -> dict:
    with wave.open(str(path), "rb") as wav:
        rate, width, channels = wav.getframerate(), wav.getsampwidth(), wav.getnchannels()
        samples = array.array("h")
        samples.frombytes(wav.readframes(wav.getnframes()))
    if sys.byteorder != "little":
        samples.byteswap()
    peak = max((abs(v) for v in samples), default=0)
    rms = math.sqrt(sum(v * v for v in samples) / len(samples)) if samples else 0
    first = next((i for i, v in enumerate(samples) if abs(v) > 96), len(samples))
    last = next((i for i in range(len(samples) - 1, -1, -1) if abs(samples[i]) > 96), -1)
    tail = len(samples) - 1 - next((i for i in range(len(samples) - 1, -1, -1)
                                    if samples[i] != 0), -1)
    # 100 ms window below -38 dB of peak; interior quiet speech may be counted.
    threshold = max(96, peak * 0.0126)
    quiet = 0
    longest = 0
    for start in range(first, max(first, last), 1600):
        part = samples[start:min(start + 1600, last + 1)]
        level = math.sqrt(sum(v * v for v in part) / len(part)) if part else 0
        quiet = quiet + len(part) if level < threshold else 0
        longest = max(longest, quiet)
    return {"duration_seconds": round(len(samples) / rate, 4), "sample_rate": rate,
            "bit_depth": width * 8, "channels": channels,
            "leading_silence_ms_estimate": round(first / rate * 1000),
            "trailing_silence_samples": tail,
            "trailing_silence_ms": round(tail / rate * 1000),
            "peak_dbfs": round(20 * math.log10(peak / 32768), 2) if peak else None,
            "rms_dbfs": round(20 * math.log10(rms / 32768), 2) if rms else None,
            "clipped_samples": sum(abs(v) >= 32760 for v in samples),
            "longest_interior_quiet_ms_estimate": round(longest / rate * 1000),
            "size_bytes": path.stat().st_size,
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}


def audit(audio_root: Path, update_manifest: bool = False) -> list[dict]:
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    refined = json.loads(TEXT.read_text(encoding="utf-8"))
    original = json.loads(ORIGINAL.read_text(encoding="utf-8"))
    alphabet = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(encoding="utf-8"))
    letters = {Path(entry["audio_source"]).stem: entry for entry in alphabet["entries"]}
    rows = []
    for item in manifest["files"]:
        path = item["path"]
        stats = measure(audio_root / path.lstrip("/"))
        row = {"audio_id": Path(path).stem, "path": path, "purpose": item["purpose"],
               "original_transcript": original["texts"][path],
               "refined_transcript": refined["texts"][path],
               "provider": refined["provider"], "voice_id": "vi_VN-vais1000-medium",
               "speaking_rate": refined["speaking_rate"], **stats,
               "generation_status": "GENERATED" if update_manifest else "PREVIOUS_GENERATION",
               "automated_validation": "PASS" if stats["trailing_silence_samples"] == 8000
                                       else "FAIL_TRAILING_SILENCE",
               "human_listening_review": "HUMAN_REVIEW_PENDING",
               "speech_end_detection": "ESTIMATE_ONLY",
               "pronunciation": "HUMAN_REVIEW_PENDING",
               "truncation": "HUMAN_REVIEW_PENDING"}
        if path.startswith("/audio/letters/"):
            letter = letters[Path(path).stem]
            row["alphabet_speaking_rate"] = letter["speaking_rate"]
            row["alphabet_emphasis_gain_db"] = letter["emphasis_gain_db"]
            row["internal_pause_samples"] = 9600
            row["dot_pause_samples"] = 5600
            row["canonical_character"] = letter["display_name"]
        rows.append(row)
        if update_manifest:
            item.update(row)
    if update_manifest:
        MANIFEST.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
                            encoding="utf-8")
    return rows


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--audio-root", type=Path, default=ROOT / "assets/audio_work/refined")
    parser.add_argument("--update-manifest", action="store_true")
    parser.add_argument("--report", type=Path, default=ROOT / "docs/audio_audit.json")
    args = parser.parse_args()
    rows = audit(args.audio_root, args.update_manifest)
    args.report.write_text(json.dumps(rows, ensure_ascii=False, indent=2) + "\n",
                           encoding="utf-8")
    print(f"Audited {len(rows)} WAV files")
