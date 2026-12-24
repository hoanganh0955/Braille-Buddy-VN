"""Assemble a bounded, copyable FAT32 resource tree; never formats a card."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path, PurePosixPath

from validate_audio import validate as validate_audio
from validate_lessons import validate as validate_lessons

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets" / "lessons.json"
AUDIO = ROOT / "assets" / "audio_manifest.json"


def put_json(root: Path, relative: str, value: object, compact: bool = False) -> None:
    target = root / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    options = {"separators": (",", ":")} if compact else {"indent": 2}
    target.write_text(json.dumps(value, ensure_ascii=False, **options) + "\n", encoding="utf-8")


def safe_relative(value: str) -> Path:
    path = PurePosixPath(value)
    if not value.startswith("/") or ".." in path.parts or "\\" in value:
        raise ValueError(f"unsafe resource path: {value}")
    return Path(*path.parts[1:])


def assemble(target: Path, audio_root: Path) -> dict:
    validate_lessons(SOURCE)
    lesson_data = json.loads(SOURCE.read_text(encoding="utf-8"))
    audio_data = json.loads(AUDIO.read_text(encoding="utf-8"))
    audio_text = json.loads((ROOT / "assets" / "audio_text.json").read_text(encoding="utf-8"))
    target.mkdir(parents=True, exist_ok=True)
    put_json(target, "config/device.json", {"schema": 1, "locale": "vi-VN",
                                            "spi_clock_hz": 4000000,
                                            "microphone_required": False})
    put_json(target, "config/audio.json", {"schema": 1, "pcm": "s16le",
                                           "sample_rate_hz": 16000, "channels": 1})
    put_json(target, "datasets/braille_vi.json", {
        "schema": 1, "source": "https://datafiles.chinhphu.vn/cpp/files/vbpq/2019/10/15-bgddt.signed.pdf",
        "approval_status": lesson_data["mapping_status"],
        "mappings": lesson_data["mappings"]})
    put_json(target, "datasets/tone_marks.json", json.loads(
        (ROOT / "assets" / "tone_marks.json").read_text(encoding="utf-8")))
    put_json(target, "datasets/symbols_vi.json", json.loads(
        (ROOT / "assets" / "braille_symbols.json").read_text(encoding="utf-8")))
    for lesson in lesson_data["lessons"]:
        number = lesson["number"]
        put_json(target, f"lessons/lesson{number:02d}.json", {
            "schema": 1, "number": number, "letters": lesson["letters"],
            "intro_audio": f"/audio/lessons/lesson{number:02d}_intro.wav"})
    put_json(target, "modules/study.json", {"schema": 1, "handler": "native_study"})
    put_json(target, "modules/practice.json", {"schema": 1, "handler": "native_practice"})
    for folder in ("audio/system", "audio/study", "audio/practice",
                   "audio/lessons", "audio/chars", "audio/letters", "audio/feedback"):
        (target / folder).mkdir(parents=True, exist_ok=True)
    files = []
    for item in audio_data["files"]:
        relative = safe_relative(item["path"])
        source = audio_root / relative
        destination = target / relative
        if source.is_file():
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, destination)
        files.append((relative.as_posix(), True))
    for relative in sorted(target.rglob("*.json")):
        if relative.name != "manifest.json":
            files.append((relative.relative_to(target).as_posix(), True))
    records = []
    for path, required in sorted(set(files)):
        file = target / path
        records.append({"path": "/" + path, "required": required,
                        "size": file.stat().st_size if file.is_file() else None,
                        "sha256": hashlib.sha256(file.read_bytes()).hexdigest()
                        if file.is_file() else None})
    count, problems = validate_audio(target)
    package = {"package_version": 2, "firmware_schema": 1,
               "profile": "PROFILE_STANDALONE_NO_MIC",
               "dataset_status": lesson_data["mapping_status"],
               "audio_status": "VALIDATED_FORMAT" if not problems else "INCOMPLETE",
               "human_listening_status": audio_text["human_listening_status"],
               "production_ready": lesson_data["mapping_status"] == "INSTRUCTOR_APPROVED" and
               not problems and audio_text["human_listening_status"] == "APPROVED",
               "required_audio_count": count,
               "missing_audio_count": sum(p.startswith("MISSING ") for p in problems),
               "files": records}
    put_json(target, "manifest.json", package, compact=True)
    return package


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--target", type=Path, default=ROOT / "sdcard")
    parser.add_argument("--audio-root", type=Path, default=ROOT / "assets" / "audio_sd")
    args = parser.parse_args()
    result = assemble(args.target, args.audio_root)
    print(f"SD package: {len(result['files'])} entries, "
          f"{result['missing_audio_count']} missing WAV, "
          f"production_ready={result['production_ready']}")
