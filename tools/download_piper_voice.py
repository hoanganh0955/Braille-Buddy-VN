"""Download a pinned Vietnamese Piper voice into an ignored development cache."""
import hashlib
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = "https://huggingface.co/rhasspy/piper-voices/resolve/main/vi/vi_VN/vais1000/medium/"
TARGET = ROOT / "assets" / "tts_model"
MODEL = "vi_VN-vais1000-medium.onnx"
SHA256 = "0567643f67b8329a46b3f0b549befc58e1e7e21ef558677768068d23a41d8471"


def download() -> None:
    TARGET.mkdir(parents=True, exist_ok=True)
    for name in (MODEL, MODEL + ".json", "MODEL_CARD"):
        path = TARGET / name
        if not path.is_file():
            urllib.request.urlretrieve(BASE + name, path)
        if name == MODEL:
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
            if digest != SHA256:
                raise ValueError("Piper model SHA256 mismatch")
    print(f"Piper vi_VN-vais1000-medium ready; SHA256 {SHA256}")


if __name__ == "__main__":
    download()
