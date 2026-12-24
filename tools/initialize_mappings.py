"""Add empty per-letter review records without overwriting reviewed content."""
import json
from pathlib import Path

path = Path(__file__).resolve().parents[1] / "assets" / "lessons.json"
data = json.loads(path.read_text(encoding="utf-8"))
letters = [char for lesson in data["lessons"] for char in lesson["letters"]]
records = data.setdefault("mappings", {})
for char in letters:
    records.setdefault(char, {"status": "PENDING_REVIEW", "cells": None,
                              "source": None, "page": None, "reviewer": None,
                              "reviewed_at": None})
data.pop("braille_cells", None)
data.pop("mapping_source", None)
data.pop("reviewer", None)
data.pop("reviewed_at", None)
path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
