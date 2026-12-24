#!/usr/bin/env python3
from pathlib import Path
import argparse
import winsound


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--wav', type=Path, help='WAV can test, vd switch_practice.wav')
    p.add_argument('--freq', type=int, default=880)
    p.add_argument('--ms', type=int, default=700)
    args = p.parse_args()

    print('=== PC SPEAKER TEST ===')
    if args.wav:
        path = args.wav.resolve()
        print('WAV:', path)
        if not path.is_file():
            raise SystemExit(f'Khong tim thay file: {path}')
        winsound.PlaySound(str(path), winsound.SND_FILENAME | winsound.SND_NODEFAULT)
        print('WAV OK')
    else:
        print(f'Beep {args.freq} Hz / {args.ms} ms')
        winsound.Beep(args.freq, args.ms)
        print('BEEP OK')

if __name__ == '__main__':
    main()
