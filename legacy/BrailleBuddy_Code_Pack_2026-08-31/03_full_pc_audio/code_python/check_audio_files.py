#!/usr/bin/env python3
"""Check BrailleBuddy PC-audio tree, especially mode-switch files."""
from pathlib import Path
import argparse

CORE = [
    'system/power_on_intro.wav', 'system/welcome_back.wav',
    'system/unknown_pattern.wav', 'system/goodbye.wav',
    'system/no_learned_items.wav',
    'study/study_intro.wav', 'study/switch_study.wav',
    'study/study_next_or_repeat.wav', 'study/continue_next.wav',
    'study/repeat_lesson.wav',
    'practice/practice_intro.wav', 'practice/switch_practice.wav',
    'practice/wrong_03.wav',
]

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('audio_root', nargs='?', type=Path,
                        default=Path(__file__).resolve().parent.parent/'audio')
    args = parser.parse_args()
    root = args.audio_root.resolve()
    print('Audio root:', root)
    missing = []
    for rel in CORE:
        p = root/rel
        print(('OK      ' if p.is_file() else 'MISSING '), rel)
        if not p.is_file(): missing.append(rel)
    print(f'\nCore files: {len(CORE)-len(missing)}/{len(CORE)} found')
    if missing:
        print('Missing files:')
        for x in missing: print(' -', x)
        return 1
    return 0

if __name__ == '__main__':
    raise SystemExit(main())
