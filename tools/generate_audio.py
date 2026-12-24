"""Experimental gTTS audio preparation. Never writes assets/audio_sd or sdcard.

Install in uv's isolated environment:
  uv run --no-project --python 3.13 --with gTTS python tools/generate_audio.py --alphabet-only
  uv run --no-project --python 3.13 --with gTTS python tools/generate_audio.py --all
gTTS uses an unofficial Google Translate interface. Review all output before promotion.
"""
import argparse
import array
import hashlib
import html
import json
import shutil
import subprocess
import sys
import time
import unicodedata
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DIAG = ROOT / "audio_diagnostics/gtts"
STAGE = ROOT / "assets/audio_work/gtts_stage"
RATE = 16000
INTERNAL = 9600
TAIL = 8000
DOT_PAUSE = 5600
PIPELINE_VERSION = "gtts-stage-v1"
GROUPS = {"a_aw_aa": "aăâ", "e_ee": "eê", "o_oo_ow": "oôơ",
          "u_uw": "uư", "d_dd": "dđ"}


def key_for(text: str, slow: bool, provider_version: str = "2.5.4") -> str:
    if unicodedata.normalize("NFC", text) != text:
        raise ValueError("TTS input must be NFC")
    config = {"provider": "gTTS", "provider_version": provider_version,
              "language": "vi", "tld": "com", "text": text,
              "slow": slow, "pipeline": PIPELINE_VERSION}
    return hashlib.sha256(json.dumps(config, ensure_ascii=False, sort_keys=True).encode()).hexdigest()


def read_pcm(path: Path) -> array.array:
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getcomptype()) != (1, 2, RATE, "NONE"):
            raise ValueError(f"incompatible PCM {path}")
        data = array.array("h")
        data.frombytes(wav.readframes(wav.getnframes()))
    if sys.byteorder != "little":
        data.byteswap()
    return data


def write_pcm(path: Path, samples: array.array) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    data = array.array("h", samples)
    if sys.byteorder != "little":
        data.byteswap()
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(RATE)
        wav.writeframes(data.tobytes())


def decode_mp3(source: Path, target: Path) -> None:
    binary = shutil.which("ffmpeg")
    if not binary:
        raise RuntimeError("FFmpeg is required")
    target.parent.mkdir(parents=True, exist_ok=True)
    temp = target.with_suffix(".partial.wav")
    subprocess.run([binary, "-hide_banner", "-loglevel", "error", "-y",
                    "-i", str(source), "-ac", "1", "-ar", str(RATE),
                    "-c:a", "pcm_s16le", str(temp)], check=True, timeout=45)
    if not read_pcm(temp):
        temp.unlink(missing_ok=True)
        raise ValueError("decoded MP3 is silent or empty")
    temp.replace(target)


def exact_content(path: Path) -> array.array:
    """Remove only literal zero samples at boundaries; never use VAD on letters."""
    data = read_pcm(path)
    first = next((i for i, value in enumerate(data) if value != 0), len(data))
    del data[:first]
    while data and data[-1] == 0:
        data.pop()
    if not data or max(abs(v) for v in data) < 64:
        raise ValueError("silent decoded speech")
    return data


def with_tail(data: array.array) -> array.array:
    if not data or max(abs(v) for v in data) < 64:
        raise ValueError("silent speech")
    content = array.array("h", data)
    # Idempotent when called on a previously processed WAV.
    while content and content[-1] == 0:
        content.pop()
    content.extend([0] * TAIL)
    return content


def teaching_pcm(letter: array.array, instruction: array.array) -> array.array:
    if not letter or not instruction:
        raise ValueError("empty teaching segment")
    out = array.array("h", letter)
    while out and out[-1] == 0:
        out.pop()
    out.extend([0] * INTERNAL)
    first = next((i for i, value in enumerate(instruction) if value != 0), len(instruction))
    out.extend(instruction[first:])
    return with_tail(out)


class GttsProvider:
    def __init__(self, request_interval: float = 0.5, save_func=None,
                 version_override: str | None = None):
        if version_override is None:
            from gtts import __version__
            version_override = __version__
        self.version = version_override
        self.interval = request_interval
        self.last_request = 0.0
        self.save_func = save_func

    def synthesize(self, text: str, slow: bool) -> tuple[Path, Path]:
        text = unicodedata.normalize("NFC", text)
        key = key_for(text, slow, self.version)
        mp3 = DIAG / "raw_mp3/cache" / f"{key}.mp3"
        wav = DIAG / "decoded/cache" / f"{key}.wav"
        if not mp3.exists():
            mp3.parent.mkdir(parents=True, exist_ok=True)
            partial = mp3.with_suffix(".partial.mp3")
            for attempt in range(2):
                if self.last_request:
                    time.sleep(max(0.0, self.interval - (time.monotonic() - self.last_request)))
                try:
                    if self.save_func is None:
                        from gtts import gTTS
                        gTTS(text=text, lang="vi", slow=slow, tld="com",
                             lang_check=False, timeout=(5, 20)).save(str(partial))
                    else:
                        self.save_func(text, slow, partial)
                    self.last_request = time.monotonic()
                    if partial.stat().st_size < 128:
                        raise ValueError("empty MP3 response")
                    partial.replace(mp3)
                    break
                except Exception as exc:
                    partial.unlink(missing_ok=True)
                    self.last_request = time.monotonic()
                    # Do not evade rejection/rate limits. Resume later using cache.
                    status = getattr(getattr(exc, "rsp", None), "status_code", None)
                    if status in (403, 429) or "429" in str(exc) or "403" in str(exc) or attempt == 1:
                        raise RuntimeError(f"gTTS request stopped for {key[:12]}: {type(exc).__name__}") from exc
                    time.sleep(3)
        if not wav.exists():
            decode_mp3(mp3, wav)
        return mp3, wav


def alias(source: Path, target: Path) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists() or hashlib.sha256(target.read_bytes()).digest() != hashlib.sha256(source.read_bytes()).digest():
        shutil.copyfile(source, target)


def inventory() -> tuple[list[dict], dict, dict]:
    entries = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(encoding="utf-8"))["entries"]
    lessons = json.loads((ROOT / "assets/lessons.json").read_text(encoding="utf-8"))
    text = json.loads((ROOT / "assets/audio_text.json").read_text(encoding="utf-8"))["texts"]
    manifest = json.loads((ROOT / "assets/audio_manifest.json").read_text(encoding="utf-8"))
    if len(entries) != 29 or len(text) != len(manifest["files"]) or len(text) != 73:
        raise ValueError("audio inventory mismatch")
    if {p for p in text} != {item["path"] for item in manifest["files"]}:
        raise ValueError("audio path mismatch")
    return entries, lessons, text


def alphabet(provider: GttsProvider, entries: list[dict], selected: set[str] | None = None) -> list[dict]:
    from diagnose_alphabet import metrics
    records = []
    for entry in entries:
        char = entry["character"]
        if selected is not None and char not in selected and entry["display_name"] not in selected:
            continue
        slug = Path(entry["audio_source"]).stem
        variants = {}
        for case, value in (("lower", char), ("upper", entry["display_name"])):
            for speed, slow in (("normal", False), ("slow", True)):
                label = f"{case}_{speed}"
                mp3, wav = provider.synthesize(value, slow)
                raw = DIAG / "raw_mp3/alphabet" / label / f"{slug}.mp3"
                decoded = DIAG / "decoded/alphabet" / label / f"{slug}.wav"
                alias(mp3, raw)
                alias(wav, decoded)
                variants[label] = {"input_text": value, "slow": slow,
                                   "provider": "gTTS", "language": "vi", "tld": "com",
                                   "raw_mp3": str(raw.relative_to(ROOT)).replace("\\", "/"),
                                   "raw_mp3_sha256": hashlib.sha256(raw.read_bytes()).hexdigest(),
                                   "human_review_status": "HUMAN_REVIEW_PENDING", **metrics(decoded)}
        records.append({"character": entry["display_name"], "slug": slug,
                        "recommended_for_review": "upper_slow (technical starting point only)",
                        "approved_candidate": None, "variants": variants})
        print(f"Alphabet {entry['display_name']}: 4 variants", flush=True)
    return records


def playlists(records: list[dict], entries: list[dict]) -> None:
    by_char = {row["character"].lower(): row for row in records}
    groups = dict(GROUPS)
    if len(records) == 29:
        groups["all_29"] = "".join(entry["character"] for entry in entries)
    for name, characters in groups.items():
        if any(char not in by_char for char in characters):
            continue
        for variant in ("lower_normal", "lower_slow", "upper_normal", "upper_slow"):
            pcm = array.array("h")
            for position, char in enumerate(characters):
                path = ROOT / by_char[char]["variants"][variant]["path"]
                pcm.extend(exact_content(path))
                if position < len(characters) - 1:
                    pcm.extend([0] * RATE)
            write_pcm(DIAG / "playlists" / f"{name}_{variant}.wav", with_tail(pcm))


def preview(records: list[dict]) -> None:
    page = ["<!doctype html><html lang='vi'><meta charset='utf-8'><title>gTTS: nghe 29 chữ</title>",
            "<h1>Gói nghe thử gTTS tiếng Việt</h1>",
            "<p>Chưa được người nghe duyệt. Đề xuất nghe trước: chữ hoa, chế độ chậm. "
            "Mẫu cũ được giữ để so sánh, không làm nguồn cho mẫu mới.</p>"]
    for row in records:
        page.append(f"<section><h2>{html.escape(row['character'])}</h2>")
        slug = row["slug"]
        old = ROOT / "audio_diagnostics/segmented" / f"{slug}.wav"
        if old.exists():
            page.append(f"<p>Piper cũ <audio controls src='../../segmented/{slug}.wav'></audio></p>")
        for label, variant in row["variants"].items():
            rel = "../../" + variant["path"].removeprefix("audio_diagnostics/")
            page.append(f"<p>{label}: {html.escape(variant['input_text'])}, "
                        f"{variant['duration_s']} s <audio controls src='{html.escape(rel)}'></audio></p>")
        page.append("</section><hr>")
    page.append("<h2>Playlist nhóm</h2>")
    for wav in sorted((DIAG / "playlists").glob("*.wav")):
        page.append(f"<p>{html.escape(wav.stem)} <audio controls "
                    f"src='../playlists/{html.escape(wav.name)}'></audio></p>")
    target = DIAG / "reports/review.html"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("\n".join(page), encoding="utf-8")


def build_stage(provider: GttsProvider, entries: list[dict], lessons: dict,
                texts: dict, records: list[dict], selected: set[str] | None = None) -> list[dict]:
    from diagnose_alphabet import metrics
    by_char = {row["character"].lower(): row for row in records}
    dots = {"1": "một", "2": "hai", "3": "ba", "4": "bốn", "5": "năm", "6": "sáu"}
    output = []
    for path, transcript in texts.items():
        if selected and path not in selected:
            continue
        target = STAGE / path.lstrip("/")
        if path.startswith("/audio/letters/"):
            entry = next(e for e in entries if Path(e["audio_source"]).stem == Path(path).stem)
            char = entry["character"]
            mapping = lessons["mappings"][char]
            if mapping["status"] != "SOURCE_VERIFIED" or len(mapping["dots"]) != 1:
                raise ValueError("unsupported Braille mapping")
            if not transcript.startswith(entry["display_name"] + ". "):
                raise ValueError("letter transcript identity mismatch")
            letter = ROOT / by_char[char]["variants"]["upper_slow"]["path"]
            _, prefix = provider.synthesize("Tổ hợp phím gồm", True)
            instruction = exact_content(prefix)
            instruction.extend([0] * 3200)
            for index, dot in enumerate(mapping["dots"][0]):
                _, dot_wav = provider.synthesize("chấm " + dots[dot], True)
                instruction.extend(exact_content(dot_wav))
                if index < len(mapping["dots"][0]) - 1:
                    instruction.extend([0] * DOT_PAUSE)
            data = teaching_pcm(exact_content(letter), instruction)
            selection = "upper_slow (UNAPPROVED STAGING)"
        else:
            slow = path.startswith(("/audio/lessons/", "/audio/practice/", "/audio/study/"))
            _, wav = provider.synthesize(transcript, slow)
            data = with_tail(exact_content(wav))
            selection = "slow" if slow else "normal"
        write_pcm(target, data)
        output.append({**metrics(target), "resource_path": path,
                       "transcript": transcript, "provider": "gTTS",
                       "selection": selection, "human_review_status": "HUMAN_REVIEW_PENDING"})
        print(f"Stage {path}", flush=True)
    report = DIAG / "reports/stage_manifest.json"
    if selected is not None and report.exists():
        existing = json.loads(report.read_text(encoding="utf-8"))
        merged = {item["resource_path"]: item for item in existing}
        merged.update({item["resource_path"]: item for item in output})
        output = [merged[path] for path in texts if path in merged]
    report.write_text(json.dumps(output, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return output


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--provider", choices=("gtts",), default="gtts")
    parser.add_argument("--alphabet-only", action="store_true")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--preview", action="store_true")
    parser.add_argument("--resume", action="store_true")
    parser.add_argument("--select", action="append", default=[])
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    entries, lessons, texts = inventory()
    if args.dry_run:
        print(json.dumps({"alphabet": len(entries), "assets": len(texts),
                          "stage": str(STAGE), "active_audio_untouched": True}))
        return
    if not shutil.which("ffmpeg"):
        raise RuntimeError("FFmpeg not found")
    provider = GttsProvider()
    if args.select and not args.all and any(value.startswith("/audio/") for value in args.select):
        selected_paths = set(args.select)
        if selected_paths - set(texts):
            raise ValueError("unknown audio resource")
        selected_letters = {next(e["character"] for e in entries
                                 if Path(e["audio_source"]).stem == Path(path).stem)
                            for path in selected_paths if path.startswith("/audio/letters/")}
        if not selected_letters:
            selected_letters = set()
    else:
        selected_paths = None
        selected_letters = None if not args.select or args.all else set(args.select)
    records = alphabet(provider, entries, selected_letters)
    manifest = DIAG / "reports/benchmark.json"
    manifest.parent.mkdir(parents=True, exist_ok=True)
    if selected_letters is not None and manifest.exists():
        existing = json.loads(manifest.read_text(encoding="utf-8"))
        merged = {row["character"]: row for row in existing}
        merged.update({row["character"]: row for row in records})
        records = [merged[e["display_name"]] for e in entries if e["display_name"] in merged]
    manifest.write_text(json.dumps(records, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    playlists(records, entries)
    preview(records)
    if args.all or selected_paths:
        build_stage(provider, entries, lessons, texts, records, selected_paths)
    print(f"gTTS benchmark {len(records)} letters; staged WAV "
          f"{len(list(STAGE.rglob('*.wav'))) if STAGE.exists() else 0}; active audio untouched")


if __name__ == "__main__":
    main()
