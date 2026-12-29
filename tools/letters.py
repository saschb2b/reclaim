"""Pack Nunito and the glass heart for Reclaim. Run offline with Pillow. The build takes the finished sheets.
The distance field and pair measurements follow Beyond's engine/tools/letters.py.
"""
from pathlib import Path
from multiprocessing import Pool
import math
import struct
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parents[1] / 'game' / 'interface'
SIGNS = ''.join(chr(i) for i in [*range(32, 127), *range(160, 384)]) + 'ẞȘșȚț‘’“”„…–—€'
SIZE, FINER, SPREAD = 56, 4, 7
SIDE, ROW = 96, 20


def font():
    opened = ImageFont.truetype(str(HERE / 'Nunito.ttf'), SIZE * FINER)
    opened.set_variation_by_axes([740])
    return opened


def distances(inside, width, height):
    """The square of the distance from every pixel to the next one that is inside, after Felzenszwalb and Huttenlocher."""
    far = 1e12
    field = [[0.0 if inside[y * width + x] else far for y in range(height)] for x in range(width)]
    field = [envelope(column) for column in field]
    return [envelope([field[x][y] for x in range(width)]) for y in range(height)]


def envelope(values):
    """The lower envelope of the parabolas that stand on the values."""
    count, place, starts, last = len(values), [0], [-math.inf], 0
    for q in range(1, count):
        while True:
            p = place[last]
            cross = (values[q] + q * q - values[p] - p * p) / (2 * q - 2 * p)
            if cross > starts[last]:
                break
            place.pop()
            starts.pop()
            last -= 1
        place.append(q)
        starts.append(cross)
        last += 1
    starts.append(math.inf)
    result, k = [], 0
    for q in range(count):
        while starts[k + 1] < q:
            k += 1
        result.append((q - place[k]) ** 2 + values[place[k]])
    return result


def cell(sign):
    side = SIDE * FINER
    large = Image.new('L', (side, side))
    ImageDraw.Draw(large).text((12 * FINER, 66 * FINER), sign, font=font(), fill=255, anchor='ls')
    values = large.tobytes()
    out = distances([v >= 128 for v in values], side, side)
    into = distances([v < 128 for v in values], side, side)
    large.putdata([max(0, min(255, round(255 * (0.5 + d / FINER / (2 * SPREAD)))))
                   for d in (math.sqrt(into[y][x]) - 0.5 if values[y * side + x] >= 128 else 0.5 - math.sqrt(out[y][x])
                             for y in range(side) for x in range(side))])
    return large.resize((SIDE, SIDE), Image.Resampling.BOX)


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


def make():
    sheet = Image.new('L', (ROW * SIDE, -(-len(SIGNS) // ROW) * SIDE))
    with Pool(6) as pool:
        for i, glyph in enumerate(pool.imap(cell, SIGNS)):
            sheet.paste(glyph, (i % ROW * SIDE, i // ROW * SIDE))
    sheet.convert('RGB').save(HERE / 'round.png')
    opened = font()
    def width(text):
        return round(opened.getlength(text, features=['-liga']) * 64 / FINER)
    advance = {c: width(c) for c in SIGNS}
    with (HERE / 'metrics.bin').open('wb') as out:
        for c in SIGNS:
            out.write(struct.pack('<HHh', 0, ord(c), advance[c]))
        for a in SIGNS:
            for b in SIGNS:
                move = width(a + b) - advance[a] - advance[b]
                if abs(move) >= 8:
                    out.write(struct.pack('<HHh', ord(a), ord(b), move))
    heart()


if __name__ == '__main__':
    make()
