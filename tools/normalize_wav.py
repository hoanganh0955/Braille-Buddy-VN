"""Convert speech to device PCM and append exactly 8,000 silent samples."""
import argparse
import array
import math
import shutil
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

RATE = 16000
TAIL = 8000
WINDOW = 160


def _pcm(source: Path) -> array.array:
    with tempfile.TemporaryDirectory() as temp:
        converted = Path(temp) / "converted.wav"
        ffmpeg = shutil.which("ffmpeg")
        if not ffmpeg:
            raise RuntimeError("ffmpeg is required")
        subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", "-y",
                        "-i", str(source), "-ac", "1", "-ar", str(RATE),
                        "-c:a", "pcm_s16le", str(converted)], check=True)
        with wave.open(str(converted), "rb") as wav:
            samples = array.array("h")
            samples.frombytes(wav.readframes(wav.getnframes()))
    if sys.byteorder != "little":
        samples.byteswap()
    return samples


def _active_bounds(samples: array.array) -> tuple[int, int]:
    peak = max((abs(v) for v in samples), default=0)
    if peak < 64:
        raise ValueError("silent input")
    threshold = max(96, peak * 0.012)
    active = []
    for start in range(0, len(samples), WINDOW):
        part = samples[start:start + WINDOW]
        rms = math.sqrt(sum(v * v for v in part) / len(part))
        if rms >= threshold:
            active.append(start)
    if not active:
        raise ValueError("no detectable speech")
    first = max(0, active[0] - 320)
    end = min(len(samples), active[-1] + WINDOW + 1280)
    return first, end


def normalize(source: Path, target: Path) -> dict:
    samples = _pcm(source)
    first, end = _active_bounds(samples)
    speech = samples[first:end]
    while speech and speech[-1] == 0:
        speech.pop()
    if not speech:
        raise ValueError("silent input")
    rms = math.sqrt(sum(v * v for v in speech) / len(speech))
    if rms < 16:
        raise ValueError("speech level too low")
    gain = min(4125 / rms, 23170 / max(abs(v) for v in speech), 4.0)
    output = array.array("h", (round(v * gain) for v in speech))
    if output and abs(output[-1]) > 128:
        fade = min(160, len(output))
        for index in range(fade):
            at = len(output) - fade + index
            output[at] = round(output[at] * (fade - index) / fade)
    while output and output[-1] == 0:
        output.pop()
    output.extend([0] * TAIL)
    if sys.byteorder != "little":
        output.byteswap()
    target.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(target), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(RATE)
        wav.writeframes(output.tobytes())
    return {"frames": len(output), "trailing_samples": TAIL,
            "trimmed_leading_samples": first,
            "trimmed_trailing_samples": len(samples) - end,
            "gain": round(gain, 4)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("target", type=Path)
    args = parser.parse_args()
    print(normalize(args.source, args.target))
