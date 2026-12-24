"""Local listening helper; never used by ESP32 firmware."""
import argparse
import json
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--select", action="append", default=[], help="full /audio/... path")
    parser.add_argument("--root", type=Path, default=ROOT / "assets/audio_sd")
    parser.add_argument("--benchmark", action="store_true", help="play alphabet benchmark samples")
    parser.add_argument("--character", help="Vietnamese letter to preview in benchmark")
    parser.add_argument("--variant", choices=("baseline_lower", "refined_lower", "refined_upper", "refined_name"))
    parser.add_argument("--comparison", help="comparison group such as a_aw_aa")
    args = parser.parse_args()
    player = shutil.which("ffplay")
    if not player:
        raise RuntimeError("ffplay is required for local preview")
    if args.benchmark:
        entries = json.loads((ROOT / "assets/alphabet_benchmark/manifest.json").read_text(encoding="utf-8"))
        for item in entries:
            if args.character and item.get("character", "").casefold() != args.character.casefold():
                continue
            if args.variant and item.get("variant") != args.variant:
                continue
            if args.comparison and item.get("comparison") != args.comparison:
                continue
            if not args.comparison and "comparison" in item:
                continue
            print(item, flush=True)
            subprocess.run([player, "-nodisp", "-autoexit", "-loglevel", "error",
                            str(ROOT / item["path"])], check=True)
        return
    manifest = json.loads((ROOT / "assets/audio_manifest.json").read_text(encoding="utf-8"))
    paths = {item["path"] for item in manifest["files"]}
    if any(path not in paths for path in args.select):
        raise ValueError("selected path is not in the audio manifest")
    for item in manifest["files"]:
        if args.select and item["path"] not in args.select:
            continue
        print(f"{item['path']} — {item.get('refined_transcript', '')}", flush=True)
        subprocess.run([player, "-nodisp", "-autoexit", "-loglevel", "error",
                        str(args.root / item["path"].lstrip("/"))], check=True)


if __name__ == "__main__":
    main()
