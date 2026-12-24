"""Generate firmware inventory and audio manifest without inventing Braille cells."""
import json
from pathlib import Path

from validate_lessons import validate

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets" / "lessons.json"
SLUGS = "a aw aa b c d dd e ee g h i k l m n o oo ow p q r s t u uw v x y".split()
SYSTEM = (
    "boot", "login", "pin_setup", "pin_repeat", "pin_wrong", "pin_locked",
    "home", "study", "practice", "message", "no_content", "sd_error",
    "lesson_complete", "all_complete", "replay", "offline", "idle_wake",
    "network_online", "network_error", "storage_error", "message_confirm",
    "message_sent", "message_failed", "message_unknown", "message_cancelled",
    "inbox_empty", "contact_missing", "ai_review", "ai_timeout",
    "tts_unavailable", "pin_digit", "pin_change",
    "draft_changed",
)
FEEDBACK = ("correct", "wrong_01", "hint", "wrong_03", "invalid_cell")


def generate() -> None:
    validate(SOURCE)
    data = json.loads(SOURCE.read_text(encoding="utf-8"))
    letters = [(lesson["number"], char)
               for lesson in data["lessons"] for char in lesson["letters"]]
    assert len(letters) == len(SLUGS) == 29
    lines = [
        f"// Generated from assets/lessons.json; status: {data['mapping_status']}.",
        "#pragma once", '#include "OfflineLearning.h"', "namespace bb {",
        "#if defined(BB_ALLOW_SOURCE_VERIFIED_CONTENT)",
        "constexpr bool bbSourceContentEnabled = true;",
        "#else", "constexpr bool bbSourceContentEnabled = false;", "#endif",
        "constexpr Letter vietnameseLetters[29] = {",
    ]
    files = []
    for (lesson, char), slug in zip(letters, SLUGS):
        path = f"/audio/letters/{slug}.wav"
        mapping = data["mappings"][char]
        approved = mapping["status"] == "INSTRUCTOR_APPROVED"
        source_verified = mapping["status"] == "SOURCE_VERIFIED"
        cells = mapping["cells"] if (approved or source_verified) else []
        padded = cells + [0] * (4 - len(cells))
        files.append({"path": path, "purpose": f"letter {char}", "required": True})
        gate = "true" if approved else ("bbSourceContentEnabled" if source_verified else "false")
        lines.append(f"  {{{json.dumps(char, ensure_ascii=False)},{lesson},"
                     f"{{{','.join(map(str, padded))}}},{len(cells)},"
                     f"{json.dumps(path)},{gate}}},")
    lines.extend(["};", "} // namespace bb", ""])
    (ROOT / "firmware" / "VietnameseCatalog.h").write_text(
        "\n".join(lines), encoding="utf-8")
    for number in range(1, 7):
        files.append({"path": f"/audio/lessons/lesson{number:02d}_intro.wav",
                      "purpose": f"lesson {number} introduction", "required": True})
    for name in SYSTEM:
        files.append({"path": f"/audio/system/{name}.wav",
                      "purpose": f"system {name}", "required": True})
    for name in FEEDBACK:
        files.append({"path": f"/audio/feedback/{name}.wav",
                      "purpose": f"feedback {name}", "required": True})
    manifest_path = ROOT / "assets" / "audio_manifest.json"
    if manifest_path.exists():
        previous = json.loads(manifest_path.read_text(encoding="utf-8"))
        prior_inventory = [{key: item[key] for key in ("path", "purpose", "required")}
                           for item in previous["files"]]
        if prior_inventory != files:
            raise ValueError("audio inventory changed; migrate reviewed metadata explicitly")
        manifest = previous
        manifest["mapping_status"] = data["mapping_status"]
    else:
        manifest = {"version": 1, "format": "RIFF PCM signed 16-bit mono 16000 Hz",
                    "mapping_status": data["mapping_status"], "files": files}
    manifest_path.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    generate()
    print(f"Generated 29 reviewed-status letter entries and {len(json.loads((ROOT / 'assets' / 'audio_manifest.json').read_text(encoding='utf-8'))['files'])} required audio paths")
