"""Verify package checksums, paths, inventory and explicit readiness status."""
import argparse
import hashlib
import json
from pathlib import Path

from prepare_sdcard import safe_relative
from validate_audio import validate as validate_audio


def validate(root: Path) -> list[str]:
    problems = []
    try:
        manifest_path = root / "manifest.json"
        if manifest_path.stat().st_size > 32768:
            return ["manifest oversized"]
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        if manifest.get("package_version") not in (1, 2) or manifest.get("firmware_schema") != 1:
            problems.append("unsupported package/schema version")
        records = manifest["files"]
        if not isinstance(records, list) or len(records) > 128:
            return ["invalid file inventory"]
        seen = set()
        for record in records:
            relative = safe_relative(record["path"])
            if record["path"] != "/" + relative.as_posix():
                problems.append(f"noncanonical path {record['path']}")
            if relative in seen:
                problems.append(f"duplicate {relative}")
            seen.add(relative)
            path = root / relative
            if path.is_symlink():
                problems.append(f"symlink {relative}")
                continue
            if not path.is_file():
                if record["required"]:
                    problems.append(f"MISSING {relative}")
                continue
            if path.stat().st_size != record["size"]:
                problems.append(f"SIZE {relative}")
            if hashlib.sha256(path.read_bytes()).hexdigest() != record["sha256"]:
                problems.append(f"SHA256 {relative}")
        dev_audio_manifest = root / "config/audio_manifest.json"
        _, wav_problems = validate_audio(
            root, manifest_path=dev_audio_manifest if dev_audio_manifest.exists() else None)
        problems.extend(wav_problems)
        if manifest.get("production_ready") and (problems or manifest.get("dataset_status") != "INSTRUCTOR_APPROVED" or
                                                  manifest.get("human_listening_status") != "APPROVED"):
            problems.append("false production_ready flag")
        if manifest.get("missing_audio_count") != sum(p.startswith("MISSING ") for p in wav_problems):
            problems.append("missing_audio_count mismatch")
        if manifest.get("audio_status") == "VALIDATED_FORMAT" and wav_problems:
            problems.append("false audio validation status")
    except (OSError, ValueError, TypeError, KeyError, json.JSONDecodeError) as exc:
        problems.append(f"invalid package: {exc}")
    return problems


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path,
                        default=Path(__file__).resolve().parents[1] / "sdcard")
    args = parser.parse_args()
    errors = validate(args.root)
    for issue in errors:
        print(issue)
    print(f"SD package validation: {len(errors)} problems")
    raise SystemExit(bool(errors))
