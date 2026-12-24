"""Validate inventory only; does not approve Vietnamese Braille mappings."""
import json
from pathlib import Path

EXPECTED = list("aăâbcdđeêghiklmnoôơpqrstuưvxy")


def validate(path: Path) -> None:
    data = json.loads(path.read_text(encoding="utf-8"))
    lessons = data["lessons"]
    assert len(lessons) >= 6
    assert [x["number"] for x in lessons] == list(range(1, len(lessons) + 1))
    letters = [letter for lesson in lessons for letter in lesson["letters"]]
    assert letters == EXPECTED, (letters, EXPECTED)
    assert len(set(letters)) == 29
    mappings = data["mappings"]
    assert set(mappings) == set(letters)
    verified = set()
    for letter, entry in mappings.items():
        if entry["status"] == "PENDING_REVIEW":
            assert all(entry[key] is None for key in
                       ("cells", "source", "page", "reviewer", "reviewed_at"))
        else:
            assert entry["status"] in ("SOURCE_VERIFIED", "INSTRUCTOR_APPROVED", "TEST_FIXTURE")
            cells = entry["cells"]
            assert isinstance(cells, list) and 1 <= len(cells) <= 4
            assert all(isinstance(mask, int) and 1 <= mask <= 63 for mask in cells)
            assert all(entry[key] for key in ("source", "page", "reviewer", "reviewed_at"))
            if entry["status"] == "INSTRUCTOR_APPROVED":
                assert entry.get("instructor") and entry.get("approved_at")
            if entry["status"] == "SOURCE_VERIFIED":
                dots = entry.get("dots")
                assert isinstance(dots, list) and len(dots) == len(cells)
                assert entry.get("unicode_braille") == [chr(0x2800 + mask) for mask in cells]
                for value, mask in zip(dots, cells):
                    assert value and len(set(value)) == len(value)
                    assert all(dot in "123456" for dot in value)
                    assert sum(1 << (int(dot) - 1) for dot in value) == mask
            cell_key = tuple(cells)
            assert cell_key not in verified, f"duplicate verified cells: {letter}"
            verified.add(cell_key)
    statuses = {entry["status"] for entry in mappings.values()}
    assert statuses in ({"PENDING_REVIEW"}, {"SOURCE_VERIFIED"},
                        {"INSTRUCTOR_APPROVED"}, {"TEST_FIXTURE"})
    assert data["mapping_status"] == next(iter(statuses))
    if path.resolve() == (Path(__file__).resolve().parents[1] / "assets" / "lessons.json"):
        assert "TEST_FIXTURE" not in statuses


if __name__ == "__main__":
    validate(Path(__file__).resolve().parents[1] / "assets" / "lessons.json")
    print("29 letters / 6 lessons inventory valid; instructor approval checked separately")
