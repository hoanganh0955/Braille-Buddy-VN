"""Validate character identity, source dots and exact segment pauses."""
import array
import json
import re
import unicodedata
from pathlib import Path

from build_alphabet_audio import INTERNAL, DOT_PAUSE, TAIL, read_pcm, ROOT
from validate_audio import validate as validate_audio


def zero_runs(samples: array.array) -> list[int]:
    runs = []
    count = 0
    for sample in samples:
        if sample == 0:
            count += 1
        elif count:
            runs.append(count)
            count = 0
    if count:
        runs.append(count)
    return runs


def validate(root: Path) -> list[str]:
    problems = []
    dictionary = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(encoding="utf-8"))
    lessons = json.loads((ROOT / "assets/lessons.json").read_text(encoding="utf-8"))
    text = json.loads((ROOT / "assets/audio_text.json").read_text(encoding="utf-8"))["texts"]
    entries = dictionary["entries"]
    if len(entries) != 29 or len({e["character"] for e in entries}) != 29:
        return ["dictionary must contain 29 distinct characters"]
    for entry in entries:
        char = entry["character"]
        slug = Path(entry["audio_source"]).stem
        path = f"/audio/letters/{slug}.wav"
        expected = f"{char.upper()}. Tổ hợp phím gồm "
        if not unicodedata.is_normalized("NFC", char) or text.get(path, "").startswith("Chữ") or \
                not text.get(path, "").startswith(expected):
            problems.append(f"TRANSCRIPT {path}")
        if entry["pronunciation_review_status"] not in ("HUMAN_REVIEW_PENDING", "HUMAN_REVIEW_PASS"):
            problems.append(f"REVIEW_STATUS {path}")
        dots = lessons["mappings"][char]["dots"]
        if len(dots) != 1 or len(dots[0]) < 1:
            problems.append(f"DOTS {path}")
            continue
        from generate_audio_text import DOT_NAMES
        spoken = re.findall(r"chấm (một|hai|ba|bốn|năm|sáu)", text[path])
        if [DOT_NAMES[d] for d in dots[0]] != spoken:
            problems.append(f"DOT_SEQUENCE {path}")
        try:
            samples = read_pcm(root / path.lstrip("/"))
            runs = zero_runs(samples)
            if runs[-1] != TAIL or runs.count(INTERNAL) != 1:
                problems.append(f"PAUSE {path}: tail={runs[-1]} internal={runs.count(INTERNAL)}")
            if runs.count(DOT_PAUSE) != len(dots[0]) - 1:
                problems.append(f"DOT_PAUSE {path}: {runs.count(DOT_PAUSE)}")
        except (OSError, ValueError) as exc:
            problems.append(f"WAV {path}: {exc}")
    _, wav_problems = validate_audio(root, check_metadata=False)
    return problems + wav_problems


def pronunciation_warnings(root: Path) -> list[str]:
    """Waveform warnings only; they never certify or reject pronunciation."""
    dictionary = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(encoding="utf-8"))
    warnings = []
    for entry in dictionary["entries"]:
        slug = Path(entry["audio_source"]).stem
        path = root / "audio/letters" / f"{slug}.wav"
        if not path.exists():
            continue
        samples = read_pcm(path)
        marker = array.array("h", [0] * INTERNAL).tobytes()
        at = samples.tobytes().find(marker)
        if at >= 0 and at // 2 < 3200:
            warnings.append(f"REVIEW_SHORT_LETTER {entry['display_name']}: {at / 32000:.3f}s")
    return warnings


if __name__ == "__main__":
    import argparse
    import sys
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(errors="backslashreplace")
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, default=ROOT / "assets/audio_work/refined")
    args = parser.parse_args()
    errors = validate(args.root)
    for error in errors:
        print(error)
    for warning in pronunciation_warnings(args.root):
        print(warning)
    print(f"Alphabet validation: 29 letters, {len(errors)} problems")
    raise SystemExit(bool(errors))
