"""Build conservative Vietnamese letter pronunciation inventory; no phonetic guesses."""
import json
import unicodedata
from pathlib import Path

from generate_catalog import SLUGS
from import_official_braille import DOTS

ROOT = Path(__file__).resolve().parents[1]
CONSONANT_NAMES = {
    "b": "bê", "c": "xê", "d": "dê", "đ": "đê", "g": "giê",
    "h": "hát", "k": "ka", "l": "e lờ", "m": "e mờ", "n": "en nờ",
    "p": "pê", "q": "quy", "r": "e rờ", "s": "ét xì",
    "t": "tê", "v": "vê", "x": "ích xì",
}
NAME_SOURCE = "https://oesr.thanhdo.edu.vn/wp-content/uploads/2025/12/Basic-Vietnamese-1755693547._print.pdf#page=56"


def generate() -> dict:
    entries = []
    for char, slug in zip(DOTS, SLUGS):
        display = unicodedata.normalize("NFC", char.upper())
        entries.append({"character": unicodedata.normalize("NFC", char),
                        "display_name": display,
                        "canonical_name": CONSONANT_NAMES.get(char, char),
                        "tts_input": CONSONANT_NAMES.get(char,char),
                        "lowercase_candidate": char,
                        "uppercase_candidate": display,
                        "pronunciation_override": None,
                        "provider": "Piper", "voice": "vi_VN-vais1000-medium",
                        "speaking_rate": 0.72, "emphasis_gain_db": 1.5,
                        "pronunciation_review_status": "HUMAN_REVIEW_PENDING",
                        "notes": "Phụ âm dùng tên chữ có nguồn; nguyên âm dùng ký tự đứng riêng. Cần nghe so chữ thường/hoa/tên chữ trước khi duyệt.",
                        "naming_source": NAME_SOURCE if char in CONSONANT_NAMES else None,
                        "audio_source": f"audio_sources/alphabet/{slug}.wav"})
    assert len(entries) == 29 and len({entry["character"] for entry in entries}) == 29
    result = {"schema": 1, "locale": "vi-VN", "mapping_status": "SOURCE_VERIFIED",
              "naming_policy": "Giữ nguyên tên chữ Unicode; chưa dùng phiên âm tự suy đoán hoặc tên tiếng Anh.",
              "entries": entries}
    path = ROOT / "assets/pronunciation/vi_alphabet.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return result


if __name__ == "__main__":
    print(f"Pronunciation dictionary: {len(generate()['entries'])} letters")
