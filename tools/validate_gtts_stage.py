"""Validate the unapproved gTTS staging tree without mutating active audio."""
import hashlib
import json
from pathlib import Path

from generate_audio import DIAG, ROOT, STAGE, read_pcm
from validate_alphabet_audio import validate as validate_alphabet, pronunciation_warnings
from validate_audio import validate as validate_audio


def validate() -> tuple[int, list[str], list[str]]:
    errors = []
    warnings = []
    benchmark = json.loads((DIAG / "reports/benchmark.json").read_text(encoding="utf-8"))
    stage = json.loads((DIAG / "reports/stage_manifest.json").read_text(encoding="utf-8"))
    text = json.loads((ROOT / "assets/audio_text.json").read_text(encoding="utf-8"))["texts"]
    if len(benchmark) != 29 or any(len(item["variants"]) != 4 for item in benchmark):
        errors.append("alphabet benchmark must have 29 x 4 candidates")
    if len(stage) != 73 or {item["resource_path"] for item in stage} != set(text):
        errors.append("stage inventory mismatch")
    if len(list((DIAG / "playlists").glob("*.wav"))) != 24:
        errors.append("expected 6 groups x 4 comparison playlists")
    for row in benchmark:
        for variant in row["variants"].values():
            raw = ROOT / variant["raw_mp3"]
            decoded = ROOT / variant["path"]
            if not raw.exists() or not decoded.exists():
                errors.append(f"missing candidate {row['character']}")
                continue
            if hashlib.sha256(raw.read_bytes()).hexdigest() != variant["raw_mp3_sha256"]:
                errors.append(f"raw MP3 hash {row['character']}")
            if variant["duration_s"] < .2:
                warnings.append(f"short candidate {row['character']} {variant['input_text']}")
    for item in stage:
        target = STAGE / item["resource_path"].lstrip("/")
        if not target.is_file():
            errors.append(f"missing stage {item['resource_path']}")
            continue
        if hashlib.sha256(target.read_bytes()).hexdigest() != item["sha256"]:
            errors.append(f"stage hash {item['resource_path']}")
        if target.stat().st_size > 960128:
            errors.append(f"firmware WAV size limit {item['resource_path']}")
    count, format_errors = validate_audio(STAGE, check_metadata=False)
    errors.extend(format_errors)
    errors.extend(validate_alphabet(STAGE))
    warnings.extend(pronunciation_warnings(STAGE))
    return count, sorted(set(errors)), warnings


if __name__ == "__main__":
    import sys
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(errors="backslashreplace")
    count, errors, warnings = validate()
    for error in errors:
        print("ERROR", error)
    for warning in warnings:
        print("REVIEW", warning)
    print(f"gTTS stage: {count} WAV, {len(errors)} errors, {len(warnings)} review warnings; HUMAN_REVIEW_PENDING")
    raise SystemExit(bool(errors))
