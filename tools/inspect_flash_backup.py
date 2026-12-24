"""Inspect verified local flash chunks without exposing NVS or application bytes."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import struct
import subprocess
import zlib
from pathlib import Path

from backup_flash_readonly import FLASH_SIZE, covered, digest, ranges

REGIONS = {"bootloader": (0x0, 0x8000),
           "app0": (0x10000, 0x150000),
           "app1": (0x150000, 0x290000)}


def extract(state: dict, directory: Path, start: int, end: int) -> bytes:
    if not covered(ranges(state, directory), start, end):
        raise ValueError(f"Region 0x{start:x}..0x{end:x} not fully backed up")
    output = bytearray(end - start)
    for item in state["chunks"]:
        left = max(start, item["offset"])
        right = min(end, item["offset"] + item["length"])
        if left >= right:
            continue
        with (directory / item["file"]).open("rb") as stream:
            stream.seek(left - item["offset"])
            output[left - start:right - start] = stream.read(right - left)
    return bytes(output)


def main() -> None:
    local = Path(os.environ["LOCALAPPDATA"])
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--directory", type=Path,
                        default=local / "BrailleBuddyVN/flash-backups/2026-12-16-resumable")
    parser.add_argument("--esptool", type=Path,
                        default=local / "Arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool.exe")
    args = parser.parse_args()
    directory = args.directory.resolve()
    state = json.loads((directory / "manifest.json").read_text(encoding="utf-8"))
    if state["flash_size"] != FLASH_SIZE:
        raise ValueError("Unexpected flash size")
    for label, (start, end) in REGIONS.items():
        try:
            data = extract(state, directory, start, end)
        except ValueError as error:
            print(f"{label}: NOT_AVAILABLE ({error})")
            continue
        if data[0] != 0xE9:
            print(f"{label}: NO_IMAGE_HEADER first_byte=0x{data[0]:02x}")
            continue
        image = directory / f"{label}_extracted_private.bin"
        if image.exists() and digest(image) != hashlib.sha256(data).hexdigest():
            raise ValueError(f"Existing extracted image differs: {image}")
        if not image.exists():
            image.write_bytes(data)
        result = subprocess.run([str(args.esptool), "--chip", "esp32s3", "image-info", str(image)],
                                capture_output=True, text=True, encoding="utf-8", errors="replace")
        log = directory / f"{label}_image_info.txt"
        log.write_text(result.stdout + result.stderr, encoding="utf-8")
        print(f"{label}: image_info_exit={result.returncode} bytes={len(data)} sha256={digest(image)} log={log}")
    try:
        ota = extract(state, directory, 0xE000, 0x10000)
        for index, base in enumerate((0, 0x1000)):
            seq = struct.unpack_from("<I", ota, base)[0]
            state_value = struct.unpack_from("<I", ota, base + 24)[0]
            recorded_crc = struct.unpack_from("<I", ota, base + 28)[0]
            expected_crc = zlib.crc32(ota[base:base + 4], 0xFFFFFFFF)
            crc_valid = seq not in (0, 0xFFFFFFFF) and recorded_crc == expected_crc
            print(f"otadata[{index}]: seq=0x{seq:08x} state=0x{state_value:08x} "
                  f"crc_valid={crc_valid} (active-slot selection not asserted)")
    except ValueError:
        print("otadata: NOT_AVAILABLE")


if __name__ == "__main__":
    main()
