"""Synthesize static Vietnamese prompts with a pinned local Piper voice."""
import argparse
import json
import hashlib
import shutil
import time
import wave
from pathlib import Path

from download_piper_voice import MODEL, SHA256, TARGET
from validate_audio import validate
from normalize_wav import normalize

ROOT = Path(__file__).resolve().parents[1]


class PiperProvider:
    name = "Piper vi_VN-vais1000-medium"

    def __init__(self) -> None:
        self.model = TARGET / MODEL
        self.config = TARGET / (MODEL + ".json")
        if not self.model.is_file() or not self.config.is_file():
            raise FileNotFoundError("run tools/download_piper_voice.py first")
        if not shutil.which("ffmpeg"):
            raise RuntimeError("ffmpeg is required")
        try:
            from piper_tts.voice import PiperVoice
        except ImportError as exc:
            raise RuntimeError("run with uv run --with piper-tts python") from exc
        self.voice = PiperVoice.load(self.model, config_path=self.config)

    def synthesize(self, text: str, target: Path, rate: float, pause: float) -> None:
        from piper_tts.config import SynthesisConfig
        target.parent.mkdir(parents=True, exist_ok=True)
        with wave.open(str(target), "wb") as wav:
            self.voice.synthesize_wav(text, wav,
                                      syn_config=SynthesisConfig(length_scale=1 / rate,
                                                                 sentence_silence=pause))


def synthesize(limit: int | None = None, force: bool = False,
               selected: set[str] | None = None, dry_run: bool = False) -> int:
    data = json.loads((ROOT / "assets" / "audio_text.json").read_text(encoding="utf-8"))
    assert data["model_sha256"] == SHA256
    provider = None if dry_run else PiperProvider()
    produced = 0
    work = ROOT / "assets" / "audio_work"
    cache = work / "source_cache"
    stage = work / "refined"
    rate = float(data.get("speaking_rate", 0.9))
    pause = float(data.get("sentence_pause_seconds", 0.25))
    if not 0.8 <= rate <= 1.1:
        raise ValueError("speaking_rate outside supported range")
    if not 0 <= pause <= 0.6:
        raise ValueError("sentence pause outside supported range")
    if selected and selected - set(data["texts"]):
        raise ValueError("selected path is not in the audio catalog")
    letter_slugs = set()
    for path, text in data["texts"].items():
        if selected and path not in selected:
            continue
        target = stage / path.lstrip("/")
        if dry_run:
            print(f"DRY RUN {path}: {text}")
            continue
        if path.startswith("/audio/letters/"):
            letter_slugs.add(Path(path).stem)
            continue
        if target.exists() and not force:
            continue
        cache_key = hashlib.sha256(f"{SHA256}\0{rate}\0{pause}\0{text}".encode()).hexdigest()
        raw = cache / f"{cache_key}.wav"
        if not raw.exists():
            assert provider is not None
            temporary = cache / f"{cache_key}.partial.wav"
            for attempt in range(3):
                try:
                    provider.synthesize(text, temporary, rate, pause)
                    temporary.replace(raw)
                    break
                except (OSError, RuntimeError):
                    temporary.unlink(missing_ok=True)
                    if attempt == 2:
                        raise
                    time.sleep(attempt + 1)
        normalize(raw, target)
        produced += 1
        print(f"WAV {path}", flush=True)
        if limit is not None and produced >= limit:
            break
    if dry_run:
        return 0
    if letter_slugs:
        from build_alphabet_audio import teaching
        dictionary = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(encoding="utf-8"))
        assert provider is not None
        teaching(dictionary["entries"], provider, letter_slugs)
        produced += len(letter_slugs)
    count, problems = validate(stage, check_metadata=False)
    print(f"Synthesis: {produced} new; format inventory {count}; {len(problems)} problems")
    if problems and limit is None and not selected:
        raise RuntimeError("staged audio validation failed: " + ", ".join(problems[:5]))
    return produced


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--limit", type=int)
    parser.add_argument("--force", action="store_true")
    parser.add_argument("--select", action="append", default=[], help="full /audio/... path")
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    synthesize(args.limit, args.force, set(args.select) or None, args.dry_run)
