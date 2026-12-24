"""Preserve every stage of isolated-letter synthesis without promoting audio.

Run with: uv run --no-project --with piper-tts python tools/diagnose_alphabet.py
The diagnostic candidates deliberately receive no silence trimming or gain processing.
"""
import argparse
import array
import hashlib
import html
import json
import math
import shutil
import subprocess
import sys
import wave
from pathlib import Path

from build_alphabet_audio import ROOT, SEGMENTS, read_pcm, write_pcm
from normalize_wav import _active_bounds
from synthesize_audio import PiperProvider

OUT = ROOT / "audio_diagnostics"
RATE = 16000
GROUPS = {"a_aw_aa": "aăâ", "e_ee": "eê", "o_oo_ow": "oôơ",
          "u_uw": "uư", "d_dd": "dđ"}


def metrics(path: Path) -> dict:
    with wave.open(str(path), "rb") as wav:
        rate, channels, width = wav.getframerate(), wav.getnchannels(), wav.getsampwidth()
        count = wav.getnframes()
        data = array.array("h")
        if channels == 1 and width == 2:
            data.frombytes(wav.readframes(count))
            if sys.byteorder != "little":
                data.byteswap()
    result = {"path": str(path.relative_to(ROOT)).replace("\\", "/"),
              "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
              "sample_rate": rate, "channels": channels, "sample_width_bytes": width,
              "duration_s": round(count / rate, 4)}
    if not data:
        return result
    peak = max(abs(v) for v in data)
    threshold = max(96, peak * 0.012)
    window = 160
    active = [i for i in range(0, len(data), window)
              if math.sqrt(sum(v * v for v in data[i:i + window]) /
                           len(data[i:i + window])) >= threshold]
    result.update(rms=round(math.sqrt(sum(v * v for v in data) / len(data)), 2),
                  peak=peak, clipped_samples=sum(abs(v) >= 32760 for v in data),
                  estimated_voiced_s=round(len(active) * window / rate, 3),
                  leading_s=round(active[0] / rate, 3) if active else None,
                  trailing_s=round((len(data) - active[-1] - window) / rate, 3)
                  if active else None)
    return result


def convert_only(source: Path, target: Path) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run([shutil.which("ffmpeg") or "ffmpeg", "-hide_banner", "-loglevel", "error",
                    "-y", "-i", str(source), "-ac", "1", "-ar", "16000",
                    "-c:a", "pcm_s16le", str(target)], check=True)


def raw_candidate(provider: PiperProvider, char: str, label: str, utterance: str,
                  rate: float) -> Path:
    target = OUT / "candidates" / label / f"{char}.wav"
    if not target.exists():
        raw = OUT / "candidates_raw" / label / f"{char}.wav"
        provider.synthesize(utterance, raw, rate, 0.0)
        convert_only(raw, target)
    return target


def build(regenerate: bool = False) -> list[dict]:
    entries = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(
        encoding="utf-8"))["entries"]
    teaching_text = json.loads((ROOT / "assets/audio_text.json").read_text(
        encoding="utf-8"))["texts"]
    provider = PiperProvider()
    records = []
    for entry in entries:
        char, slug = entry["character"], Path(entry["audio_source"]).stem
        selected = entry["tts_input"] if entry["tts_input"] != char else char
        key = hashlib.sha256(f"{selected}\0{0.72}\0vi_VN-vais1000-medium".encode()).hexdigest()
        cached_raw = SEGMENTS / f"{key}.raw.wav"
        if not cached_raw.exists():
            provider.synthesize(selected, cached_raw, 0.72, 0.0)
        stages = {}
        for stage, source in (("raw_tts", cached_raw),
                              ("normalized", SEGMENTS / f"{key}.wav"),
                              ("final", ROOT / "assets/audio_sd/audio/letters" / f"{slug}.wav")):
            if source.exists():
                target = OUT / stage / f"{slug}.wav"
                target.parent.mkdir(parents=True, exist_ok=True)
                if regenerate or not target.exists():
                    shutil.copyfile(source, target)
                stages[stage] = metrics(target)
        raw = OUT / "raw_tts" / f"{slug}.wav"
        resampled = OUT / "resampled" / f"{slug}.wav"
        if regenerate or not resampled.exists():
            convert_only(raw, resampled)
        stages["resampled"] = metrics(resampled)
        samples = read_pcm(resampled)
        first, end = _active_bounds(samples)
        trimmed = OUT / "trimmed" / f"{slug}.wav"
        if regenerate or not trimmed.exists():
            write_pcm(trimmed, samples[first:end])
        stages["trimmed"] = metrics(trimmed)
        final = OUT / "final" / f"{slug}.wav"
        if final.exists():
            data = read_pcm(final)
            # Diagnostic only: first exact 600 ms run separates existing letter from instruction.
            zeros = array.array("h", [0] * 9600)
            at = data.tobytes().find(zeros.tobytes())
            if at >= 0:
                segmented = OUT / "segmented" / f"{slug}.wav"
                if regenerate or not segmented.exists():
                    write_pcm(segmented, data[:at // 2])
                stages["segmented"] = metrics(segmented)
        for stage_name, item in stages.items():
            item.update(input_text=teaching_text[f"/audio/letters/{slug}.wav"]
                        if stage_name == "final" else selected,
                        provider="Piper", voice="vi_VN-vais1000-medium",
                        speaking_rate="letter 0.72; instruction 0.81" if stage_name == "final" else 0.72)
        candidates = {}
        inputs = {"original_lower": (char, 0.90), "raw_lower": (char, 0.72),
                  "raw_upper": (char.upper(), 0.72),
                  "context_repeat": (f"{char.upper()}. {char.upper()}. {char.upper()}.", 0.72)}
        if entry["canonical_name"] != char:
            inputs["canonical_name"] = (entry["canonical_name"], 0.72)
        for label, (utterance, rate) in inputs.items():
            path = OUT / "candidates" / label / f"{slug}.wav"
            if regenerate and path.exists():
                path.unlink()
            raw_candidate(provider, slug, label, utterance, rate)
            raw_path = OUT / "candidates_raw" / label / f"{slug}.wav"
            candidates[label] = {"input_text": utterance, "speaking_rate": rate,
                                 "provider": "Piper", "voice": "vi_VN-vais1000-medium",
                                 "human_review_status": "HUMAN_REVIEW_PENDING",
                                 "raw_source": str(raw_path.relative_to(ROOT)).replace("\\", "/"),
                                 "raw_sha256": hashlib.sha256(raw_path.read_bytes()).hexdigest(),
                                 **metrics(path)}
        records.append({"character": entry["display_name"], "slug": slug,
                        "selected_old_input": selected, "stages": stages,
                        "trimmed_leading_samples": first,
                        "trimmed_trailing_samples": len(samples) - end,
                        "candidates": candidates, "recommendation": "HUMAN_SELECTION_REQUIRED"})
    # Keep complete utterances: extracting a single syllable from context requires
    # listening-confirmed boundaries, so comparison tracks contain whole candidates.
    for group, characters in GROUPS.items():
        for variant in ("raw_lower", "raw_upper", "context_repeat"):
            sequence = array.array("h")
            for index, character in enumerate(characters):
                entry = next(row for row in records if row["character"].lower() == character)
                sequence.extend(read_pcm(OUT / "candidates" / variant / f"{entry['slug']}.wav"))
                if index < len(characters) - 1:
                    sequence.extend([0] * RATE)
            sequence.extend([0] * 8000)
            write_pcm(OUT / "comparisons" / f"{group}_{variant}.wav", sequence)
    report = OUT / "reports"
    report.mkdir(parents=True, exist_ok=True)
    (report / "measurements.json").write_text(json.dumps(records, ensure_ascii=False, indent=2) + "\n",
                                                 encoding="utf-8")
    page = ["<!doctype html><html lang='vi'><meta charset='utf-8'><title>Nghe thử 29 chữ</title>",
            "<h1>So sánh phát âm 29 chữ cái</h1><p>Chỉ nghe thử; chưa thay âm thanh trên thẻ SD. "
            "Tất cả mẫu đều chờ người nghe duyệt.</p>"]
    page.append("<h2>Nhóm dễ nhầm</h2>")
    for group, characters in GROUPS.items():
        page.append(f"<h3>{html.escape(' — '.join(characters.upper()))}</h3>")
        for variant in ("raw_lower", "raw_upper", "context_repeat"):
            rel = f"../comparisons/{group}_{variant}.wav"
            page.append(f"<p>{variant} <audio controls src='{rel}'></audio></p>")
    for record in records:
        page.append(f"<section><h2>{html.escape(record['character'])}</h2>")
        for label, item in record["stages"].items():
            if label in ("raw_tts", "normalized", "segmented", "final"):
                rel = "../" + item["path"].removeprefix("audio_diagnostics/")
                page.append(f"<p>{label} ({item['duration_s']} s) "
                            f"<audio controls src='{html.escape(rel)}'></audio></p>")
        for label, item in record["candidates"].items():
            rel = "../" + item["path"].removeprefix("audio_diagnostics/")
            page.append(f"<p>{label}: {html.escape(item['input_text'])} "
                        f"({item['duration_s']} s) <audio controls src='{html.escape(rel)}'></audio></p>")
        page.append("</section><hr>")
    (report / "review.html").write_text("\n".join(page), encoding="utf-8")
    return records


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--regenerate", action="store_true")
    args = parser.parse_args()
    rows = build(args.regenerate)
    print(f"Preserved diagnostics for {len(rows)} letters at {OUT}; active SD audio unchanged")
