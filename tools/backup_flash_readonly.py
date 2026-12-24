"""Resumable, read-only ESP32-S3 flash backup. Private files stay in LOCALAPPDATA."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import uuid
from datetime import datetime, timezone
from pathlib import Path

FLASH_SIZE = 0x1000000
LARGE = 0x40000
SMALL = 0x10000
SECTOR = 0x1000
VERIFY_OFFSETS = (0, 0x8000, 0x9000, 0xE000, 0x10000, 0x3F0000, 0xFFF000)
MAC_PATTERN = re.compile(r"MAC:\s*([0-9a-f:]{17})", re.IGNORECASE)


def now() -> str:
    return datetime.now(timezone.utc).isoformat()


def digest(path: Path) -> str:
    result = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            result.update(block)
    return result.hexdigest()


def save(path: Path, state: dict) -> None:
    temporary = path.with_suffix(".json.tmp")
    temporary.write_text(json.dumps(state, indent=2, sort_keys=True), encoding="utf-8")
    temporary.replace(path)


def ranges(state: dict, directory: Path) -> list[tuple[int, int]]:
    result = []
    for item in state["chunks"]:
        start, length = item["offset"], item["length"]
        path = directory / item["file"]
        if start < 0 or length <= 0 or start + length > FLASH_SIZE:
            raise ValueError(f"Invalid range 0x{start:x}")
        if not path.is_file() or path.stat().st_size != length or digest(path) != item["sha256"]:
            raise ValueError(f"Previously verified chunk changed: {path}")
        result.append((start, start + length))
    result.sort()
    for previous, current in zip(result, result[1:]):
        if previous[1] > current[0]:
            raise ValueError(f"Overlapping chunks at 0x{current[0]:x}")
    return result


def covered(existing: list[tuple[int, int]], start: int, end: int) -> bool:
    position = start
    for left, right in existing:
        if right <= position:
            continue
        if left > position:
            break
        position = max(position, right)
        if position >= end:
            return True
    return False


def read(esptool: Path, args: argparse.Namespace, directory: Path, state: dict,
         offset: int, length: int, baud: int | None = None, label: str = "") -> dict | None:
    name = f"flash_{offset:06x}_{length:05x}{label}.bin"
    target = directory / name
    if target.exists():
        raise ValueError(f"Uncatalogued target exists: {target}")
    attempted = 0
    rates = (baud,) if baud is not None else (args.baud, 57600)
    for rate in rates:
        for retry in (1, 2):
            attempted += 1
            partial = directory / f"{name}.part"
            partial.unlink(missing_ok=True)
            command = [str(esptool), "--chip", "esp32s3", "--port", args.port,
                       "--baud", str(rate), "--before", "no-reset", "--after", "no-reset",
                       "--connect-attempts", "2", "read-flash", "--no-progress",
                       hex(offset), hex(length), str(partial)]
            started = now()
            try:
                completed = subprocess.run(command, capture_output=True, text=True,
                                           encoding="utf-8", errors="replace", timeout=args.timeout)
                output = completed.stdout + completed.stderr
                exit_code = completed.returncode
            except subprocess.TimeoutExpired:
                output, exit_code = "esptool timeout", -1
            actual = partial.stat().st_size if partial.exists() else 0
            macs = {value.lower() for value in MAC_PATTERN.findall(output)}
            good = exit_code == 0 and actual == length and args.expected_mac.lower() in macs
            state["attempts"].append({"offset": offset, "length": length, "actual_length": actual,
                                      "baud": rate, "retry": retry, "started_utc": started,
                                      "ended_utc": now(), "status": "PASS" if good else "FAIL",
                                      "exit_code": exit_code, "error": "" if good else output[-400:]})
            if good:
                partial.replace(target)
                return {"offset": offset, "length": length, "file": name,
                        "sha256": digest(target), "status": "PASS", "attempt_count": attempted,
                        "baud": rate, "completed_utc": now()}
            partial.unlink(missing_ok=True)
            print(f"FAIL offset=0x{offset:x} length=0x{length:x} baud={rate} retry={retry} exit={exit_code}", flush=True)
    return None


def seed(state: dict, directory: Path, source: Path) -> None:
    if covered(ranges(state, directory), 0, LARGE):
        return
    if not source.is_file() or source.stat().st_size != LARGE:
        raise ValueError("Seed must be an existing 262144-byte file")
    target = directory / "flash_000000_40000.bin"
    if target.exists():
        raise ValueError(f"Uncatalogued seed target exists: {target}")
    shutil.copyfile(source, target)
    state["chunks"].append({"offset": 0, "length": LARGE, "file": target.name,
                            "sha256": digest(target), "status": "PASS", "attempt_count": 1,
                            "baud": 460800, "completed_utc": now(),
                            "source": "earlier COM9 read; first 128 KiB matched COM10"})


def assemble(state: dict, directory: Path, args: argparse.Namespace, esptool: Path) -> None:
    existing = ranges(state, directory)
    position = 0
    for start, end in existing:
        if start != position:
            raise ValueError(f"Missing range at 0x{position:x}")
        position = end
    if position != FLASH_SIZE:
        raise ValueError(f"Missing range at 0x{position:x}")
    target = directory / "esp32s3_full_16mb.bin"
    if target.exists():
        record = state.get("assembled")
        if (not record or target.stat().st_size != FLASH_SIZE
                or digest(target) != record["sha256"]):
            raise ValueError(f"Existing assembled image cannot be trusted: {target}")
        if record.get("status") == "VERIFIED":
            print(f"BACKUP_VERIFIED size={FLASH_SIZE} sha256={record['sha256']} path={target}")
            return
    else:
        with target.open("xb") as output:
            for item in sorted(state["chunks"], key=lambda value: value["offset"]):
                with (directory / item["file"]).open("rb") as source:
                    shutil.copyfileobj(source, output)
    if target.stat().st_size != FLASH_SIZE:
        raise ValueError("Assembled size mismatch")
    state["assembled"] = {"path": str(target), "size": FLASH_SIZE,
                          "sha256": digest(target), "status": "UNVERIFIED"}
    save(directory / "manifest.json", state)
    print(f"ASSEMBLED_UNVERIFIED size={FLASH_SIZE} sha256={state['assembled']['sha256']}", flush=True)
    with target.open("rb") as image:
        for offset in VERIFY_OFFSETS:
            probe = read(esptool, args, directory, state, offset, SECTOR,
                         label=f"_verify_{uuid.uuid4().hex[:8]}")
            if probe is None:
                save(directory / "manifest.json", state)
                raise RuntimeError(f"Re-read failed at 0x{offset:x}; backup remains UNVERIFIED")
            data = (directory / probe["file"]).read_bytes()
            image.seek(offset)
            if data != image.read(SECTOR):
                raise RuntimeError(f"Re-read differs at 0x{offset:x}; backup remains UNVERIFIED")
    state["assembled"]["status"] = "VERIFIED"
    state["assembled"]["verified_utc"] = now()
    save(directory / "manifest.json", state)
    print(f"BACKUP_VERIFIED size={FLASH_SIZE} sha256={state['assembled']['sha256']} path={target}")


def main() -> int:
    local = Path(os.environ["LOCALAPPDATA"])
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="COM9")
    parser.add_argument("--expected-mac", required=True)
    parser.add_argument("--output-dir", type=Path, default=local / "BrailleBuddyVN/flash-backups/2026-12-16-resumable")
    parser.add_argument("--esptool", type=Path, default=local / "Arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool.exe")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--timeout", type=int, default=45)
    parser.add_argument("--seed-first-256k", type=Path)
    args = parser.parse_args()
    if args.timeout < 10 or args.timeout > 180:
        parser.error("--timeout must be 10..180 seconds")
    if not args.esptool.is_file():
        parser.error(f"esptool not found: {args.esptool}")
    directory = args.output_dir.resolve()
    directory.mkdir(parents=True, exist_ok=True)
    path = directory / "manifest.json"
    if path.exists():
        state = json.loads(path.read_text(encoding="utf-8"))
        if state["flash_size"] != FLASH_SIZE or state["expected_mac"].lower() != args.expected_mac.lower():
            raise ValueError("Manifest chip/size mismatch")
    else:
        state = {"schema_version": 1, "flash_size": FLASH_SIZE,
                 "expected_mac": args.expected_mac.lower(), "created_utc": now(),
                 "chunks": [], "attempts": [], "assembled": None}
    ranges(state, directory)
    if args.seed_first_256k:
        seed(state, directory, args.seed_first_256k)
        save(path, state)
    order = [0] + list(range(0x280000, 0x400000, LARGE))
    order += [offset for offset in range(0, FLASH_SIZE, LARGE) if offset not in order]
    for offset in order:
        existing = ranges(state, directory)
        if covered(existing, offset, offset + LARGE):
            continue
        subchunks = any(left >= offset and left < offset + LARGE for left, _ in existing)
        big = None if subchunks else read(args.esptool, args, directory, state, offset, LARGE)
        if big:
            state["chunks"].append(big)
            save(path, state)
            print(f"PASS offset=0x{offset:x} length=0x{LARGE:x} sha256={big['sha256']}", flush=True)
            continue
        for small_offset in range(offset, offset + LARGE, SMALL):
            if covered(ranges(state, directory), small_offset, small_offset + SMALL):
                continue
            small = read(args.esptool, args, directory, state, small_offset, SMALL)
            if small is None:
                save(path, state)
                raise RuntimeError(f"Stopped at 0x{small_offset:x}; manually re-enter ROM and resume")
            state["chunks"].append(small)
            save(path, state)
            print(f"PASS offset=0x{small_offset:x} length=0x{SMALL:x} sha256={small['sha256']}", flush=True)
    assemble(state, directory, args, args.esptool)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, RuntimeError) as error:
        print(f"STOP: {error}", file=sys.stderr)
        sys.exit(1)
