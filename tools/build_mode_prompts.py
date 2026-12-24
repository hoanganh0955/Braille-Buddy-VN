"""Add mode-change prompts (gTTS, development only) to a copy of the SD package.

  uv run --no-project --python 3.13 --with gTTS==2.5.4 python tools/build_mode_prompts.py
The base package and all its WAV files are copied unchanged. The target must not exist.
"""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

from generate_audio import ROOT, GttsProvider, exact_content, read_pcm, with_tail, write_pcm
from prepare_gtts_dev_sdcard import write_json
from validate_sdcard import validate as validate_package

TEXTS = ROOT / "assets/mode_prompts.json"


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build(base: Path, target: Path, provider: GttsProvider) -> list[str]:
    if target.exists():
        raise ValueError("target already exists; use a fresh directory")
    issues = validate_package(base)
    if issues:
        return issues
    texts = json.loads(TEXTS.read_text(encoding="utf-8"))["texts"]
    # Files that are already in the base package are kept, never made again.
    texts = {path: text for path, text in texts.items() if not (base / path.lstrip("/")).exists()}
    if not texts:
        raise ValueError("nothing to add")
    # All network work happens before the package is created.
    speech = {path: with_tail(exact_content(provider.synthesize(text, False)[1]))
              for path, text in texts.items()}
    shutil.copytree(base, target)
    config = target / "config/audio_manifest.json"
    audio = json.loads(config.read_text(encoding="utf-8"))
    manifest = json.loads((target / "manifest.json").read_text(encoding="utf-8"))
    for path, data in speech.items():
        wav = target / path.lstrip("/")
        write_pcm(wav, data)
        audio["files"].append({"path": path, "purpose": "mode change", "required": True,
                               "refined_transcript": texts[path],
                               "provider": "gTTS (unofficial development stage)",
                               "duration_seconds": len(read_pcm(wav)) / 16000,
                               "sha256": sha256(wav),
                               "human_review_status": "HUMAN_REVIEW_PENDING"})
    write_json(config, audio)
    manifest["required_audio_count"] = len(audio["files"])
    manifest["files"] = [{"path": "/" + p.relative_to(target).as_posix(), "required": True,
                          "size": p.stat().st_size, "sha256": sha256(p)}
                         for p in sorted(target.rglob("*"))
                         if p.is_file() and p != target / "manifest.json"]
    write_json(target / "manifest.json", manifest, compact=True)
    return validate_package(target)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--base", type=Path, default=ROOT / "sdcard_gtts_dev")
    parser.add_argument("--target", type=Path, default=ROOT / "sdcard_gtts_dev_v3")
    args = parser.parse_args()
    problems = build(args.base, args.target, GttsProvider())
    for problem in problems:
        print(problem)
    print(f"{args.target.name}: {len(problems)} problems, production_ready=false")
    raise SystemExit(bool(problems))
