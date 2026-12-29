"""Pack the letters, the signs of the map, the controller and the glass heart for Reclaim: python tools/letters.py [round head text signs pad heart]

Run offline with Pillow and NumPy. The build takes the finished sheets. The distance field and pair measurements follow Beyond's engine/tools/letters.py.
"""
import math
import struct
import sys
from multiprocessing import Pool
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from pages.pad import HIGH as PAD_HIGH, WIDE as PAD_WIDE, pictures as pad_pictures
from pages.signs import FINER as SIGN_FINER, SIGNS as MAP_SIGNS, sign as map_sign

HERE = Path(__file__).resolve().parents[1] / 'game' / 'interface'
# What the letters are for: the font, its weight, its size, and how much wider than usual the letters stand. At the right size an H is 40 high.
# To give the pages other letters, change `head` or `text` here and run this.
FACES = {
    'round': ('Nunito.ttf', 740, 56, 0),                # the play screen
    'head': ('Grenze.ttf', 480, 66, 1.2),               # the pages: words that one chooses, and names on the map
    'text': ('FiraSansCondensed.ttf', 400, 58, 0.8),    # the pages: sentences, and what a button does
}
SIGNS = ''.join(chr(i) for i in [*range(32, 127), *range(160, 384)]) + 'ẞȘșȚț‘’“”„…–—€'
FINER, SPREAD = 4, 7
SIDE, ROW = 96, 20


def font(face):
    file, weight, size, _ = FACES[face]
    opened = ImageFont.truetype(str(HERE / file), size * FINER)
    try:
        opened.set_variation_by_axes([weight])
    except OSError:  # It has only one weight.
        pass
    return opened


def distances(inside, most):
    """The square of the distance from every pixel to the next one that is inside, as far as `most`."""
    field = np.where(inside, 0.0, 1e12)
    for axis in (0, 1):
        wide = np.pad(field, [(most, most) if i == axis else (0, 0) for i in (0, 1)], constant_values=1e12)
        size = field.shape[axis]
        field = np.min([np.take(wide, np.arange(size) + most + d, axis) + d * d for d in range(-most, most + 1)], 0)
    return field


def cell(large, finer):
    """How far each pixel is from the edge of what is white. 0.5 lies on the edge."""
    inside, most = np.asarray(large) >= 128, (SPREAD + 1) * finer
    far = np.where(inside, np.sqrt(distances(~inside, most)) - 0.5, 0.5 - np.sqrt(distances(inside, most)))
    out = Image.fromarray(np.clip(np.round(255 * (0.5 + far / finer / (2 * SPREAD))), 0, 255).astype(np.uint8))
    return out.resize((large.width // finer, large.height // finer), Image.Resampling.BOX)


def letter(what):
    face, sign = what
    large = Image.new('L', (SIDE * FINER, SIDE * FINER))
    ImageDraw.Draw(large).text((12 * FINER, 66 * FINER), sign, font=font(face), fill=255, anchor='ls')
    return cell(large, FINER)


def one_sign(i):
    return cell(map_sign(MAP_SIGNS[i], SIDE - 24, 12), SIGN_FINER)


def heart():
    # A pair of lobes and their common tangents. The shader takes distance, light and depth from the three channels.
    image = Image.new('RGB', (48, 48))
    for j in range(48):
        for i in range(48):
            x, y = (i - 23.5) / 18, (j - 23.5) / 18
            a = abs(x)
            d = 0.53 - math.hypot(a - 0.47, y + 0.33)
            if a < 0.47 and y > -0.575 + 0.52 * a:
                d = math.hypot(a, y + 0.575)
            if y > a - 0.8:
                d = min(d, (0.89 - a - y) * 0.707) if a < 0.47 else (0.89 - a - y) * 0.707
            shine = 0.36 - 0.2 * x - 0.26 * y + 0.72 * math.exp(-((x + 0.47) / 0.2)**2 - ((y + 0.51) / 0.11)**2)
            image.putpixel((i, j), tuple(round(255 * v) for v in (0.5 + d * 1.8, shine, 0.5 - y / 2)))
    image.save(HERE / 'heart.png')


def letters(face, pool):
    sheet = Image.new('L', (ROW * SIDE, -(-len(SIGNS) // ROW) * SIDE))
    for i, glyph in enumerate(pool.imap(letter, [(face, sign) for sign in SIGNS])):
        sheet.paste(glyph, (i % ROW * SIDE, i // ROW * SIDE))
    sheet.convert('RGB').save(HERE / f'{face}.png')
    opened, more = font(face), FACES[face][3]
    def width(text):
        return round(opened.getlength(text, features=['-liga']) * 64 / FINER)
    advance = {c: width(c) for c in SIGNS}
    with (HERE / f'{face}.bin').open('wb') as out:
        for c in SIGNS:
            out.write(struct.pack('<HHh', 0, ord(c), advance[c] + round(more * 64)))
        for a in SIGNS:
            for b in SIGNS:
                move = width(a + b) - advance[a] - advance[b]
                if abs(move) >= 8:
                    out.write(struct.pack('<HHh', ord(a), ord(b), move))


def make(what):
    with Pool(6) as pool:
        for face in FACES:
            if face in what:
                letters(face, pool)
        if 'signs' in what:
            sheet = Image.new('L', (len(MAP_SIGNS) * SIDE, SIDE))
            for i, glyph in enumerate(pool.imap(one_sign, range(len(MAP_SIGNS)))):
                sheet.paste(glyph, (i * SIDE, 0))
            sheet.convert('RGB').save(HERE / 'signs.png')
    if 'pad' in what:
        sheet = Image.new('L', (PAD_WIDE, 3 * PAD_HIGH))
        for i, large in enumerate(pad_pictures(FINER)):
            sheet.paste(cell(large, FINER), (0, i * PAD_HIGH))
        sheet.convert('RGB').save(HERE / 'pad.png')
    if 'heart' in what:
        heart()


if __name__ == '__main__':
    make(sys.argv[1:] or [*FACES, 'signs', 'pad', 'heart'])
