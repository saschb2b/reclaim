"""The storyboard of the first night: 27 pictures in three parts, docs/boards/first-night.md.

python tools/paint/boards/first_night.py FOLDER            all of them, about six minutes
python tools/paint/boards/first_night.py FOLDER 1.3 2.7    only part 1, picture 3, and part 2, picture 7

It needs numpy, scipy, numba and Pillow.
"""
import sys
from pathlib import Path

import first_night_1
import first_night_2
import first_night_3
import ink

PARTS = {1: (first_night_1, 's'), 2: (first_night_2, 'p'), 3: (first_night_3, 'd')}


def main(folder, *wanted):
    for name in wanted or [f'{part}.{number}' for part in PARTS for number in range(1, 10)]:
        part, number = (int(q) for q in name.split('.'))
        module, letter = PARTS[part]
        ink.STIFF[0] = .5
        out = Path(folder, f'{(part-1)*9+number:02}.png')
        out.parent.mkdir(parents=True, exist_ok=True)
        getattr(module, f'{letter}{number}')().save(out)
        print(out, flush=True)


if __name__ == '__main__':
    main(*sys.argv[1:])
