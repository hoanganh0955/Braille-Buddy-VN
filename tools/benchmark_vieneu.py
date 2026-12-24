"""Optional local Apache-2.0 Vietnamese TTS candidate; never promotes audio.

Use `uv run --no-project --python 3.13 --with vieneu python tools/benchmark_vieneu.py`.
Model download is cached locally. No paid API or microphone is used.
"""
import argparse
import html
import json
from pathlib import Path

from diagnose_alphabet import OUT, ROOT, convert_only, metrics


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--all", action="store_true", help="generate all 29 after a small trial")
    args = parser.parse_args()
    from vieneu import Vieneu

    entries = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(
        encoding="utf-8"))["entries"]
    if not args.all:
        entries = [entry for entry in entries if entry["character"] in "aăâêơưđ"]
    tts = Vieneu(mode="v3nano")
    results = []
    for entry in entries:
        slug = Path(entry["audio_source"]).stem
        for label, utterance in (("isolated", entry["display_name"]),
                                 ("context", f"{entry['display_name']}. " * 3)):
            raw = OUT / "alternative_raw" / "vieneu_v3nano" / label / f"{slug}.wav"
            converted = OUT / "alternative" / "vieneu_v3nano" / label / f"{slug}.wav"
            if not raw.exists():
                raw.parent.mkdir(parents=True, exist_ok=True)
                tts.save(tts.infer(utterance), str(raw))
            if not converted.exists():
                convert_only(raw, converted)
            results.append({"character": entry["display_name"], "variant": label,
                            "input_text": utterance, "provider": "VieNeu-TTS v3 Nano",
                            "voice": "default preset", "model_license": "Apache-2.0",
                            "human_review_status": "HUMAN_REVIEW_PENDING",
                            "raw": metrics(raw), "converted": metrics(converted)})
        print(f"Candidate {entry['display_name']}", flush=True)
    report = OUT / "reports" / "vieneu_v3nano.json"
    report.write_text(json.dumps(results, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    page = ["<!doctype html><html lang='vi'><meta charset='utf-8'><title>Giọng Việt thay thế</title>",
            "<h1>VieNeu-TTS v3 Nano — chỉ để nghe đối chiếu</h1><p>Chưa thay WAV trên SD; "
            "mọi mẫu chờ người nghe duyệt.</p>"]
    for row in results:
        rel = "../" + row["converted"]["path"].removeprefix("audio_diagnostics/")
        page.append(f"<p>{html.escape(row['character'])} — {row['variant']} "
                    f"({row['converted']['duration_s']} s) "
                    f"<audio controls src='{html.escape(rel)}'></audio></p>")
    (OUT / "reports" / "review_alternative.html").write_text("\n".join(page), encoding="utf-8")
    print(f"Saved {len(results)} alternative candidates; active audio unchanged")


if __name__ == "__main__":
    main()
