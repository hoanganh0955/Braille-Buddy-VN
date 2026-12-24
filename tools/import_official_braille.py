"""Transcription of official PDF page 4; SOURCE_VERIFIED is not instructor approval."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
URL = "https://datafiles.chinhphu.vn/cpp/files/vbpq/2019/10/15-bgddt.signed.pdf"
DOTS = {
    "a": "1", "ă": "345", "â": "16", "b": "12", "c": "14",
    "d": "145", "đ": "2346", "e": "15", "ê": "126", "g": "1245",
    "h": "125", "i": "24", "k": "13", "l": "123", "m": "134",
    "n": "1345", "o": "135", "ô": "1456", "ơ": "246", "p": "1234",
    "q": "12345", "r": "1235", "s": "234", "t": "2345", "u": "136",
    "ư": "1256", "v": "1236", "x": "1346", "y": "13456",
}
TONES = {"huyền": "56", "sắc": "35", "hỏi": "26", "ngã": "36", "nặng": "6"}
PUNCTUATION = {"?": "26", "!": "235", ",": "2", ";": "23", ":": "25",
               "-": "36", ".": "256", "/": "34"}
CAPITAL = {"initial": "46", "all_letters": "456"}


def mask(dots: str) -> int:
    assert dots and len(set(dots)) == len(dots) and all(c in "123456" for c in dots)
    return sum(1 << (int(dot) - 1) for dot in dots)


def entry(dots: str, page: int) -> dict:
    value = mask(dots)
    return {"status": "SOURCE_VERIFIED", "dots": [dots], "cells": [value],
            "unicode_braille": [chr(0x2800 + value)], "source": URL,
            "page": f"PDF {page} (trang văn bản {page-2})",
            "reviewer": "Đối chiếu bản quét nguồn; chưa có giáo viên phê duyệt",
            "reviewed_at": "2026-12-09"}


def import_content() -> None:
    path = ROOT / "assets" / "lessons.json"
    data = json.loads(path.read_text(encoding="utf-8"))
    assert set(data["mappings"]) == set(DOTS)
    data["mappings"] = {char: entry(DOTS[char], 4) for char in data["mappings"]}
    data["mapping_status"] = "SOURCE_VERIFIED"
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    tones = {name: entry(dots, 4) for name, dots in TONES.items()}
    (ROOT / "assets" / "tone_marks.json").write_text(json.dumps({
        "schema": 1, "approval_status": "SOURCE_VERIFIED", "marks": tones,
        "placement_rules": [
            {"id": "vowel_only", "page": "PDF 7 (trang văn bản 5)",
             "rule": "Dấu thanh đứng trước phần vần khi tiếng không có phụ âm đầu."},
            {"id": "with_initial", "page": "PDF 7 (trang văn bản 5)",
             "rule": "Dấu thanh đứng sau phụ âm đầu và trước phần vần."},
            {"id": "qu", "page": "PDF 7 (trang văn bản 5)",
             "rule": "Viết qu, sau đó dấu thanh, rồi phần vần; lược u đầu phần vần."},
            {"id": "gi", "page": "PDF 7–8 (trang văn bản 5–6)",
             "rule": "Vị trí dấu phụ thuộc phần vần bắt đầu bằng i hay không; xem ví dụ nguồn."}
        ], "source": URL}, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    symbols = {symbol: entry(dots, 5) for symbol, dots in PUNCTUATION.items()}
    (ROOT / "assets" / "braille_symbols.json").write_text(json.dumps({
        "schema": 1, "approval_status": "SOURCE_VERIFIED", "punctuation": symbols,
        "capitalization": {name: entry(dots, 5 if name == "initial" else 6)
                           for name, dots in CAPITAL.items()},
        "source": URL}, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    import_content()
    print("Transcribed 29 letters, 5 tones and selected symbols as SOURCE_VERIFIED")
