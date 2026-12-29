"""Walk past two joins in the village in the rain. Needs shot and ffmpeg."""

from pathlib import Path
import subprocess
import sys
import tempfile


def reflected(picture, left, right, top, bottom):
    # The overcast sky is grey. The square is brown. Count enough sky to rule out
    # a few streaks of rain or the thin threads of water running across dry ground.
    strip = f'crop={right - left}:{bottom - top}:{left}:{top}'
    rgb = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', picture, '-vf', strip,
                                   '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'])
    sky = sum(b > 65 and max(r, g, b) - min(r, g, b) < 20 for r, g, b in zip(rgb[::3], rgb[1::3], rgb[2::3]))
    return sky / ((right - left) * (bottom - top))


def check(folder, quality):
    first = folder / 'rain.png'
    second = folder / 'rain-1.png'
    # She walks north at 98 pixels a second. At steps 28 and 106 she crosses
    # y = 856 and 728. Between the two northern houses the path is narrower.
    shot = Path('.build/check/game/shot')
    subprocess.run([shot, first, 'land=awake', f'q={quality}', 'wide=960', 'high=540',
                    'x=320', 'y=902', 'clock=0.45', 'rain=1', 'wet=1', 'walk=-90',
                    'steps=28', 'more=1', 'every=78'], check=True)
    passed = True
    for picture, y, left, right in [(first, 856, 240, 720), (second, 728, 290, 450)]:
        north = reflected(picture, left, right, 202, 244)
        south = reflected(picture, left, right, 270, 312)
        print(f'q={quality}, y={y}, sky in puddles north {north:.1%}, south {south:.1%}')
        if min(north, south) < 0.03:
            passed = False
    return passed


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir='.build') as folder:
        results = [check(Path(folder), quality) for quality in (2, 3)]
        if not all(results):
            sys.exit('A strip of the village lost its puddles.')
