"""Build a separate, unapproved gTTS SD package for controlled development tests."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

from prepare_sdcard import ROOT
from validate_gtts_stage import validate as validate_stage
from validate_sdcard import validate as validate_package


def write_json(path: Path, data: object, compact: bool = False) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, ensure_ascii=False,
                               separators=(",", ":") if compact else None,
                               indent=None if compact else 2) + "\n", encoding="utf-8")


def prepare(target: Path) -> tuple[int, list[str]]:
    stage = ROOT / "assets/audio_work/gtts_stage"
    active = ROOT / "sdcard"
    if target.resolve() in (stage.resolve(), active.resolve(),
                            (ROOT / "assets/audio_sd").resolve()):
        raise ValueError("development package target must be separate from active audio")
    count, errors, _ = validate_stage()
    if errors:
        return count, errors
    if target.exists():
        raise ValueError("target already exists; use a fresh directory")
    rows = json.loads((ROOT / "audio_diagnostics/gtts/reports/stage_manifest.json")
                      .read_text(encoding="utf-8"))
    shutil.copytree(active, target)
    for row in rows:
        relative = row["resource_path"].lstrip("/")
        shutil.copyfile(stage / relative, target / relative)
    audio_manifest = json.loads((ROOT / "assets/audio_manifest.json").read_text(encoding="utf-8"))
    by_path = {row["resource_path"]: row for row in rows}
    for item in audio_manifest["files"]:
        row = by_path[item["path"]]
        item.update(sha256=row["sha256"], duration_seconds=row["duration_s"],
                    provider="gTTS (unofficial development stage)",
                    human_review_status="HUMAN_REVIEW_PENDING")
    write_json(target / "config/audio_manifest.json", audio_manifest)
    write_json(target / "config/device.json", {
        "schema": 1, "locale": "vi-VN", "spi_clock_hz": 4000000,
        "microphone_required": False})
    write_json(target / "config/gtts_development.json", {
        "purpose": "internal hardware test only",
        "human_review_status": "HUMAN_REVIEW_PENDING",
        "redistribution_rights_status": "UNVERIFIED",
        "source": "unofficial Google Translate interface",
        "production_ready": False})
    manifest = json.loads((target / "manifest.json").read_text(encoding="utf-8"))
    manifest["production_ready"] = False
    manifest["human_listening_status"] = "HUMAN_REVIEW_PENDING"
    manifest["audio_status"] = "VALIDATED_FORMAT"
    manifest["development_audio_source"] = "gTTS staging; unapproved"
    manifest["files"] = []
    for path in sorted(target.rglob("*")):
        if not path.is_file() or path.name == "manifest.json":
            continue
        relative = path.relative_to(target).as_posix()
        manifest["files"].append({"path": "/" + relative, "required": True,
                                  "size": path.stat().st_size,
                                  "sha256": hashlib.sha256(path.read_bytes()).hexdigest()})
    write_json(target / "manifest.json", manifest, compact=True)
    return count, validate_package(target)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--target", type=Path, default=ROOT / "sdcard_gtts_dev")
    args = parser.parse_args()
    n, issues = prepare(args.target)
    for issue in issues:
        print(issue)
    print(f"gTTS development SD: {n} WAV, {len(issues)} problems, production_ready=false")
    raise SystemExit(bool(issues))
