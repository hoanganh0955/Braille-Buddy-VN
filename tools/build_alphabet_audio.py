"""Benchmark isolated Vietnamese letters and build segmented teaching prompts."""
import argparse
import array
import hashlib
import json
import shutil
import sys
import wave
from pathlib import Path

from normalize_wav import normalize
from synthesize_audio import PiperProvider, ROOT

RATE = 16000
TAIL = 8000
INTERNAL = 9600
DOT_PAUSE = 5600
DOT_WORDS = {"1": "một", "2": "hai", "3": "ba", "4": "bốn", "5": "năm", "6": "sáu"}
BENCH = ROOT / "assets/alphabet_benchmark"
LIBRARY = ROOT / "audio_sources/alphabet"
SEGMENTS = ROOT / "assets/audio_work/alphabet_segments"
TEACHING = ROOT / "assets/audio_work/refined/audio/letters"


def read_pcm(path: Path) -> array.array:
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (1, 2, RATE):
            raise ValueError(f"incompatible WAV {path}")
        data = array.array("h")
        data.frombytes(wav.readframes(wav.getnframes()))
    if sys.byteorder != "little":
        data.byteswap()
    return data


def write_pcm(path: Path, samples: array.array) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    data = array.array("h", samples)
    if sys.byteorder != "little":
        data.byteswap()
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(RATE)
        wav.writeframes(data.tobytes())


def speech(path: Path) -> array.array:
    data = read_pcm(path)
    if len(data) <= TAIL or data[-TAIL:] != array.array("h", [0] * TAIL):
        raise ValueError(f"expected exact 500 ms tail: {path}")
    data = data[:-TAIL]
    first = next((i for i, value in enumerate(data) if value != 0), len(data))
    data = data[first:]
    while data and data[-1] == 0:
        data.pop()
    if not data:
        raise ValueError(f"silent segment {path}")
    return data


def synth(provider: PiperProvider, text: str, rate: float) -> Path:
    key = hashlib.sha256(f"{text}\0{rate}\0vi_VN-vais1000-medium".encode()).hexdigest()
    output = SEGMENTS / f"{key}.wav"
    if not output.exists():
        raw = SEGMENTS / f"{key}.raw.wav"
        provider.synthesize(text, raw, rate, 0.0)
        normalize(raw, output)
    return output


def emphasize(data: array.array, decibels: float) -> array.array:
    scale = 10 ** (decibels / 20)
    if max(abs(v) for v in data) * scale > 26000:
        scale = 26000 / max(abs(v) for v in data)
    return array.array("h", (round(v * scale) for v in data))


def benchmark(entries: list[dict], provider: PiperProvider) -> None:
    groups = {"a_aw_aa": "aăâ", "e_ee": "eê", "o_oo_ow": "oôơ",
              "u_uw": "uư", "d_dd": "dđ"}
    outputs = []
    for entry in entries:
        slug = Path(entry["audio_source"]).stem
        variants = [("baseline_lower", entry["character"], 0.90),
                    ("refined_lower", entry["lowercase_candidate"], 0.72),
                    ("refined_upper", entry["uppercase_candidate"], 0.72)]
        if entry["tts_input"] != entry["character"]:
            variants.append(("refined_name", entry["tts_input"], 0.72))
        for variant, text, rate in variants:
            source = synth(provider, text, rate)
            target = BENCH / variant / f"{slug}.wav"
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, target)
            outputs.append({"character": entry["display_name"], "variant": variant,
                            "path": str(target.relative_to(ROOT)).replace("\\", "/"),
                            "tts_input": text, "speaking_rate": rate,
                            "provider": "Piper", "voice": "vi_VN-vais1000-medium",
                            "human_review_status": "HUMAN_REVIEW_PENDING"})
        # A benchmark is evidence for listening, never an automatic canonical choice.
    for name, chars in groups.items():
        sequence = array.array("h")
        for char in chars:
            entry = next(e for e in entries if e["character"] == char)
            variant = "refined_name" if entry["tts_input"] != entry["character"] else "refined_lower"
            sequence.extend(speech(BENCH / variant / Path(entry["audio_source"]).name))
            sequence.extend([0] * 12800)
        if sequence:
            del sequence[-12800:]
        sequence.extend([0] * TAIL)
        target = BENCH / "comparisons" / f"{name}.wav"
        write_pcm(target, sequence)
        outputs.append({"comparison": name, "expected_characters": [c.upper() for c in chars],
                        "path": str(target.relative_to(ROOT)).replace("\\", "/"),
                        "human_review_status": "HUMAN_REVIEW_PENDING"})
    (BENCH / "manifest.json").write_text(json.dumps(outputs, ensure_ascii=False, indent=2) + "\n",
                                         encoding="utf-8")


def teaching(entries: list[dict], provider: PiperProvider,
             selected: set[str] | None = None) -> None:
    pending = [entry["display_name"] for entry in entries
               if (selected is None or Path(entry["audio_source"]).stem in selected)
               and entry.get("pronunciation_review_status") != "HUMAN_REVIEW_PASS"]
    if pending:
        raise ValueError("human pronunciation approval required before teaching synthesis: " +
                         ", ".join(pending))
    dataset = json.loads((ROOT / "assets/lessons.json").read_text(encoding="utf-8"))
    for entry in entries:
        char = entry["character"]
        slug = Path(entry["audio_source"]).stem
        if selected is not None and slug not in selected:
            continue
        mapping = dataset["mappings"][char]
        if mapping["status"] != "SOURCE_VERIFIED" or len(mapping["dots"]) != 1:
            raise ValueError(f"unsupported mapping for {char}")
        dots = list(mapping["dots"][0])
        if not dots or any(dot not in DOT_WORDS for dot in dots):
            raise ValueError(f"invalid dots for {char}")
        letter = emphasize(speech(LIBRARY / f"{slug}.wav"), entry["emphasis_gain_db"])
        output = array.array("h", letter)
        output.extend([0] * INTERNAL)
        output.extend(speech(synth(provider, "Tổ hợp phím gồm", 0.81)))
        output.extend([0] * 3200)
        for index, dot in enumerate(dots):
            output.extend(speech(synth(provider, f"chấm {DOT_WORDS[dot]}", 0.81)))
            if index != len(dots) - 1:
                output.extend([0] * DOT_PAUSE)
        output.extend([0] * TAIL)
        write_pcm(TEACHING / f"{slug}.wav", output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--phase", choices=("benchmark", "teaching"), required=True)
    args = parser.parse_args()
    entries = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(encoding="utf-8"))["entries"]
    provider = PiperProvider()
    if args.phase == "benchmark":
        benchmark(entries, provider)
    else:
        teaching(entries, provider)
    print(f"Alphabet {args.phase}: {len(entries)} letters")
