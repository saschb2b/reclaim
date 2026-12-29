"""How clear the words stand that the game has drawn: python tools/pages/contrast.py FOLDER

`reclaim --talk` leaves some pictures twice, without words (bare-yard-0030.png) and with them (yard-0030.png). Whatever is much lighter in the second is a letter. This says for
each such picture the contrast of the letters to the lightest part right around them. 4.5 is the least for words (docs/research/pages.md).
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter


def light(picture):
    c = np.asarray(picture, np.float32) / 255
    c = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
    return c @ np.array([0.2126, 0.7152, 0.0722], np.float32)


def contrast(bare, drawn):
    """The letters are nearly white. Around them counts what lies up to a hundredth of the height away, but not their soft rim."""
    before, after = light(bare), light(drawn)
    letters = (after > 0.72) & (after > before + 0.08)
    for row in letters:  # The thin line down to the head is white, too, and nobody has to read it.
        across = np.flatnonzero(row)
        if len(across) and across[-1] - across[0] < bare.height // 100:
            row[:] = False
    if letters.sum() < 40:
        return None
    mask = Image.fromarray((letters * 255).astype(np.uint8))
    near, wide = max(3, bare.height // 360 * 2 + 1), max(5, bare.height // 100 // 2 * 2 + 1)
    rim = np.asarray(mask.filter(ImageFilter.MaxFilter(near))) > 0
    around = (np.asarray(mask.filter(ImageFilter.MaxFilter(wide))) > 0) & ~rim
    return (np.median(after[letters]) + 0.05) / (np.percentile(after[around], 95) + 0.05), int(letters.sum())


def main(folder):
    least = []
    for path in sorted(folder.glob('bare-*.png')):
        found = contrast(Image.open(path).convert('RGB'), Image.open(folder / path.name[5:]).convert('RGB'))
        if found:
            least.append((found[0], path.name[5:]))
            print(f'{path.name[5:]:18} {found[0]:.1f}')
    print(f'The least is {min(least)[0]:.1f} in {min(least)[1]}, of {len(least)} pictures with words.')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
