"""Validate an SD card audio tree against the generated WAV manifest."""
import argparse
import array
import hashlib
import json
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "assets" / "audio_manifest.json"


def validate(sd_root: Path, inventory_only: bool = False,
             check_metadata: bool = True, manifest_path: Path | None = None) -> tuple[int, list[str]]:
    manifest = json.loads((manifest_path or MANIFEST).read_text(encoding="utf-8"))
    paths = [item["path"] for item in manifest["files"]]
    errors = []
    if len(paths) != len(set(paths)) or any(not p.startswith("/audio/") for p in paths):
        errors.append("duplicate or invalid manifest paths")
    if len(paths) < 57:
        errors.append(f"expected at least 57 paths, found {len(paths)}")
    if inventory_only:
        return len(paths), errors
    hashes = {}
    for item in manifest["files"]:
        path = sd_root / item["path"].lstrip("/")
        if not path.is_file():
            errors.append(f"MISSING {item['path']}")
            continue
        try:
            with wave.open(str(path), "rb") as wav:
                if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (1, 2, 16000):
                    errors.append(f"FORMAT {item['path']}")
                if wav.getnframes() < 8001:
                    errors.append(f"EMPTY {item['path']}")
                if wav.getnframes() > 480000:
                    errors.append(f"TOO_LONG {item['path']}")
                if wav.getcomptype() != "NONE":
                    errors.append(f"COMPRESSED {item['path']}")
                peak = 0
                squared = 0
                samples = 0
                clipped = 0
                trailing = 0
                while True:
                    frames = wav.readframes(4096)
                    if not frames:
                        break
                    pcm = array.array("h")
                    pcm.frombytes(frames)
                    for value in pcm:
                        magnitude = abs(value)
                        peak = max(peak, magnitude)
                        squared += value * value
                        samples += 1
                        if magnitude >= 32760:
                            clipped += 1
                        trailing = trailing + 1 if value == 0 else 0
                if samples and (peak < 64 or squared < samples * 16 * 16):
                    errors.append(f"SILENT {item['path']}")
                if clipped > max(4, samples // 1000):
                    errors.append(f"CLIPPED {item['path']}")
                if trailing != 8000:
                    errors.append(f"TAIL {item['path']}: {trailing} samples")
                digest = hashlib.sha256(path.read_bytes()).hexdigest()
                if digest in hashes:
                    errors.append(f"DUPLICATE {item['path']} and {hashes[digest]}")
                hashes[digest] = item["path"]
                if check_metadata and item.get("sha256") and digest != item["sha256"]:
                    errors.append(f"SHA256 {item['path']}")
                if check_metadata and item.get("duration_seconds") is not None and abs(samples / 16000 - item["duration_seconds"]) > 0.001:
                    errors.append(f"DURATION {item['path']}")
        except (wave.Error, OSError, EOFError):
            errors.append(f"INVALID {item['path']}")
    return len(paths), errors


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--sd-root", type=Path, default=ROOT / "assets" / "audio_sd")
    parser.add_argument("--inventory-only", action="store_true")
    args = parser.parse_args()
    count, problems = validate(args.sd_root, args.inventory_only)
    for problem in problems:
        print(problem)
    print(f"checked {count} catalog paths, {len(problems)} problems")
    raise SystemExit(1 if problems else 0)
