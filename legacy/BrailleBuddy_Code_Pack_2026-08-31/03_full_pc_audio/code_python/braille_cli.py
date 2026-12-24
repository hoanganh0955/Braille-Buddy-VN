#!/usr/bin/env python3
"""Serial CLI and laptop WAV player for BrailleBuddy_JP."""

from __future__ import annotations

import argparse
import io
from pathlib import Path, PurePosixPath
import sys
import threading
import time

try:
    import winsound
except ImportError:
    winsound = None

try:
    import serial
    from serial.tools import list_ports
except ModuleNotFoundError:
    serial = None
    list_ports = None


def configure_utf8_console() -> None:
    if hasattr(sys.stdout, "buffer"):
        sys.stdout = io.TextIOWrapper(
            sys.stdout.buffer,
            encoding="utf-8",
            errors="replace",
            line_buffering=True,
        )
    if hasattr(sys.stderr, "buffer"):
        sys.stderr = io.TextIOWrapper(
            sys.stderr.buffer,
            encoding="utf-8",
            errors="replace",
            line_buffering=True,
        )


def print_ports() -> None:
    ports = list(list_ports.comports())
    if not ports:
        print("シリアルポートが見つかりません。")
        return
    for port in ports:
        print(f"{port.device}  {port.description}")


def send_line(
    connection: serial.Serial,
    write_lock: threading.Lock,
    line: str,
) -> None:
    with write_lock:
        connection.write((line + "\n").encode("utf-8"))
        connection.flush()


def resolve_audio_path(audio_root: Path, requested: str) -> Path | None:
    normalized = requested.strip().replace("\\", "/")
    normalized = normalized.lstrip("/")
    if normalized.lower().startswith("audio/"):
        normalized = normalized[6:]

    relative = PurePosixPath(normalized)
    if not relative.parts or ".." in relative.parts:
        return None

    root = audio_root.resolve()
    candidate = root.joinpath(*relative.parts).resolve()
    try:
        candidate.relative_to(root)
    except ValueError:
        return None
    return candidate


def play_wav(audio_root: Path, requested: str) -> bool:
    if winsound is None:
        print("[音声エラー] winsoundはWindowsでのみ使用できます。")
        return False

    path = resolve_audio_path(audio_root, requested)
    if path is None or not path.is_file():
        print(f"[音声ファイルなし] {requested}")
        return False

    try:
        print(f"[音声再生] {path}")
        winsound.PlaySound(
            str(path),
            winsound.SND_FILENAME | winsound.SND_NODEFAULT,
        )
        return True
    except RuntimeError as error:
        print(f"[音声エラー] {path}: {error}")
        return False


def play_tone(request: str) -> bool:
    if winsound is None:
        print("[トーンエラー] winsoundはWindowsでのみ使用できます。")
        return False
    try:
        _, frequency_text, duration_text = request.split("|", 2)
        frequency = int(frequency_text)
        duration = int(duration_text)
        if not 37 <= frequency <= 32767 or not 1 <= duration <= 10000:
            raise ValueError("周波数または再生時間が範囲外です")
        print(f"[トーン再生] {frequency} Hz、{duration} ms")
        winsound.Beep(frequency, duration)
        return True
    except (ValueError, RuntimeError) as error:
        print(f"[トーンエラー] {error}")
        return False


def reader_loop(
    connection: serial.Serial,
    stop_event: threading.Event,
    audio_busy: threading.Event,
    write_lock: threading.Lock,
    audio_root: Path,
) -> None:
    while not stop_event.is_set():
        try:
            raw = connection.readline()
        except (serial.SerialException, OSError) as error:
            if not stop_event.is_set():
                print(f"通信エラー：{error}")
            stop_event.set()
            return

        if not raw:
            continue

        line = raw.decode("utf-8", errors="replace").rstrip("\r\n")
        try:
            if line.startswith("AUDIO|"):
                audio_busy.set()
                # Acknowledge receipt before the blocking Windows playback.
                # Firmware can then distinguish a long WAV from a lost request.
                send_line(connection, write_lock, "audio_started")
                try:
                    success = play_wav(audio_root, line.split("|", 1)[1])
                    send_line(
                        connection,
                        write_lock,
                        "audio_done" if success else "audio_error",
                    )
                finally:
                    audio_busy.clear()
                continue

            if line.startswith("TONE|"):
                audio_busy.set()
                send_line(connection, write_lock, "audio_started")
                try:
                    success = play_tone(line)
                    send_line(
                        connection,
                        write_lock,
                        "audio_done" if success else "audio_error",
                    )
                finally:
                    audio_busy.clear()
                continue

            if line == "PC_AUDIO_WAIT":
                print("PC音声との接続を待っています。")
                # The ESP32 sends PC_AUDIO_WAIT after every physical reset.
                # The serial port can stay open while the ESP32 restarts, so
                # the one-time handshake from main() is no longer sufficient.
                # Reply here as well to make RST recover without restarting
                # this Python CLI.
                # A hardware reset is also a new interaction session.
                send_line(connection, write_lock, "pc_session_start")
                send_line(connection, write_lock, "pc_audio_ready")
                print("新しいPCセッションをESP32へ送信しました。")
                continue
            if line == "PC_AUDIO_READY":
                print("PC音声：準備完了")
                continue
            if line == "PC_AUDIO_OFFLINE":
                print("PC音声：未接続")
                continue
            if line.startswith("PC_AUDIO_NOT_READY|"):
                # Recover the connection for the next request. The current
                # request has already been rejected by the firmware, so it is
                # deliberately not acknowledged as AUDIO_DONE here.
                print("PC音声：再接続します。")
                send_line(connection, write_lock, "pc_audio_ready")
                continue

            print(line)
        except (serial.SerialException, OSError) as error:
            audio_busy.clear()
            if not stop_event.is_set():
                print(f"送信エラー：{error}")
            stop_event.set()
            return


def parse_args() -> argparse.Namespace:
    default_audio_root = Path(__file__).resolve().parent.parent / "audio"
    parser = argparse.ArgumentParser(
        description="Braille Buddy PCオーディオ付きシリアルCLI",
    )
    parser.add_argument("--port", help="例：COM9")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument(
        "--audio-root",
        type=Path,
        default=default_audio_root,
        help=f"audioフォルダー（既定：{default_audio_root}）",
    )
    parser.add_argument("--list-ports", action="store_true")
    return parser.parse_args()


def main() -> int:
    configure_utf8_console()
    args = parse_args()

    if serial is None or list_ports is None:
        print("pyserial がありません。pip install -r requirements.txt", file=sys.stderr)
        return 2
    if winsound is None:
        print("このCLIの音声再生はWindowsで実行してください。", file=sys.stderr)
        return 2
    if args.list_ports:
        print_ports()
        return 0
    if not args.port:
        print("--port を指定してください。例：--port COM9", file=sys.stderr)
        return 2

    audio_root = args.audio_root.resolve()
    if not audio_root.is_dir():
        print(f"audioフォルダーが見つかりません：{audio_root}", file=sys.stderr)
        return 2

    try:
        connection = serial.Serial(
            port=args.port,
            baudrate=args.baud,
            timeout=0.20,
            write_timeout=2.0,
        )
    except (serial.SerialException, OSError) as error:
        print(f"{args.port} を開けません：{error}", file=sys.stderr)
        print("Arduino IDE のシリアルモニターを閉じてください。", file=sys.stderr)
        return 1

    stop_event = threading.Event()
    audio_busy = threading.Event()
    write_lock = threading.Lock()

    # The previous CLI can be closed while ESP32 is waiting for a WAV such as
    # lesson10_title.wav. Discard bytes that were already queued on the host
    # before starting the reader, otherwise the new CLI may immediately replay
    # that stale AUDIO request.
    try:
        connection.reset_input_buffer()
    except (serial.SerialException, OSError):
        pass

    # Establish a new interaction boundary BEFORE the reader starts consuming
    # AUDIO lines. Firmware will abort any old blocking request, return the UI
    # to HOME and reset only the lesson selector (progress is preserved).
    send_line(connection, write_lock, "pc_session_start")
    send_line(connection, write_lock, "pc_audio_ready")

    reader = threading.Thread(
        target=reader_loop,
        args=(connection, stop_event, audio_busy, write_lock, audio_root),
        daemon=True,
    )
    reader.start()

    print(f"{args.port} を {args.baud} baud で開きました。")
    print(f"PC音声フォルダー：{audio_root}")
    print("終了：Ctrl+C　コマンド一覧：help")

    try:
        while not stop_event.is_set():
            try:
                command = input()
            except EOFError:
                break

            if command.strip().lower() in {"quit", "exit"}:
                break

            while audio_busy.is_set() and not stop_event.is_set():
                time.sleep(0.02)
            if stop_event.is_set():
                break

            try:
                send_line(connection, write_lock, command)
            except (serial.SerialException, OSError) as error:
                print(f"送信エラー：{error}", file=sys.stderr)
                break
    except KeyboardInterrupt:
        pass
    finally:
        stop_event.set()
        try:
            send_line(connection, write_lock, "pc_audio_offline")
        except (serial.SerialException, OSError):
            pass
        connection.close()
        reader.join(timeout=1.0)
        print("終了しました。")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
