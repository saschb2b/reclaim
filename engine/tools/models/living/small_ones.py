"""First scribbles of who could go with Taper: rough lumps in black from the game's camera, beside her. python small_ones.py OUT_FOLDER [NAME,NAME...]
Nothing here goes into the game. x is to the right of the picture, y up, z towards us, 1 is a pixel of the land. The wind comes from the left."""
import pathlib
import sys

import numpy as np
from PIL import Image, ImageDraw

from rig import LEFT, UP, ball, limb, skin, together, turn

sys.path.insert(0, str(pathlib.Path(__file__).parents[1] / 'hero'))
from finished import OURS, Finished  # noqa: E402

BACK, INK, GREY, STEEP, WIDE, HIGH, FEET = (219, 214, 204), (13, 11, 15), (150, 140, 128), 56, 62, 40, 27
TAPER = Finished('taper')


def lump(*lumps, k=1.0, each=.4):
    """Lumps that run into each other, as triangles. Each is (its shape, where it is, how far it reaches)."""
    low = np.min([np.array(at) - far for _, at, far in lumps], axis=0) - 1
    high = np.max([np.array(at) + far for _, at, far in lumps], axis=0) + 1
    places, quads, _ = skin(together([shape for shape, _, _ in lumps], k), low, high, each)
    return places, np.vstack([quads[:, :3], quads[:, [0, 2, 3]]])


def b(x, y, z, rx, ry=None, rz=None):
    r = (rx, ry or rx, rz or rx)
    return ball((x, y, z), r), (x, y, z), max(r)


def l(a, c, first, last=None):
    middle = (np.array(a, float) + c) / 2
    return limb(a, c, first, last), middle, np.linalg.norm(np.array(c, float) - a) / 2 + max(first, last or first)


def blades(at, tips, thick=.8):
    return [l(at, tip, thick, .16) for tip in tips]


def taper(turned=75, movement='walk', part=.15, x=0, z=0):
    places, triangles = TAPER.at(movement, part)
    return places @ OURS @ turn(UP, turned).T + (x, 0, z), triangles


# --- The sod: a piece of the heath that has got up, with what grows on it ---------------------------------------------------------

def sod(at, long=5.2, wide=3.9, high=2.3, tuft=((4.4, 11, 0), (2.6, 12.6, -.8), (6, 9.4, .8), (.8, 11.4, .9)), root=(-.6, 3.6, 0), nose=0., feet=True):
    x, _, z = at
    parts = [b(x, 1.4 + high, z, long, high, wide), b(x + long * .55, 1.3 + high + nose, z + .3, long * .5, high * .9, wide * .72)]
    if feet:
        parts += [l((x + i * long * .55, 2, z + j * wide * .55), (x + i * long * .62, .7, z + j * wide * .7), 1.1, .95) for i in (-1, 1) for j in (-1, 1)]
    return lump(*parts, *blades(np.add((x, 0, z), root), [np.add((x, 0, z), t) for t in tuft]), k=.9)


def the_sod():
    flat = ((9.6, 1.6, .6), (8.8, 1.4, 2), (8.8, 1.5, -1))
    return [('goes along', [taper(30), sod((-13, 0, 3))], []),
            ('look at that', [taper(12, 'stand', 0, -9), sod((8, 0, 4), tuft=((12.4, 5, .8), (11.8, 6.4, -.2), (11.4, 4, 2)), root=(1, 4, 0), nose=-1)], [lump(b(22.5, 1, 5, 1.3))]),
            ('afraid', [taper(-12, 'stand', 0, -4), sod((6, 0, 2), 5.6, 4.6, 1.1, flat, (0, 2, 0), 0, False)], []),
            ('later: every land has left something', [taper(30, 'walk', .15, -2), sod((-15, 0, 3), 5.8, 4.4, 2.6, ((4.4, 12, 0), (2.2, 14, -.8), (6.4, 10, .8), (-4.4, 12, .6), (-6.8, 9.6, -.6), (-1.4, 16, 0)), (-.6, 4.4, 0))], [])]


# --- The half done one: mud that got up too early. Its front is somebody, its back is still the ground ------------------------------

def half(at, arms, head=(0, 8.6, .8), chest=(0, 5, 0), tail=((-3, 1.6, -.4), (-6.4, .9, -.8)), size=2.7):
    x, _, z = at
    to = lambda p: tuple(np.add((x, 0, z), p))
    return lump(b(*to(head), size, size * .92, size), b(*to(chest), 2.5, 2.8, 2.3), *[l(to(np.add(chest, (0, 1, s * 1.6))), to(p), 1.0, 1.35) for s, p in zip((-1, 1), arms)],
                l(to(chest), to(tail[0]), 2.2, 1.4), (ball(to(tail[1]), (4.6, 1.2, 3.8)), to(tail[1]), 4.6), k=1.3)


def the_half():
    legs = lambda x, z: lump(b(x, 10, z, 3), b(x, 6.4, z, 2.4, 2.7, 2.1), l((x, 5, z - 1.2), (x - 2, .9, z - 1.4), 1.1, 1.3), l((x, 5, z + 1.2), (x + 2.1, .9, z + 1.4), 1.1, 1.3), l((x, 7.4, z - 1.8), (x - 2.4, 4.4, z - 2.6), .9, 1.1), l((x, 7.4, z + 1.8), (x + 2.2, 4.2, z + 2.6), .9, 1.1), k=.9)
    return [('goes along', [taper(30), half((-12, 0, 3), ((4.6, .9, -2.6), (3.2, .9, 3.4)), (1.4, 8.6, .4))], []),
            ('look at that', [taper(12, 'stand', 0, -9), half((8, 0, 4), ((1.2, .9, -3), (9.4, 5, .8)), (3, 8, .2))], [lump(b(22.5, 1, 5, 1.3))]),
            ('afraid', [taper(-12, 'stand', 0, -4), half((5.4, 0, 1), ((-3.4, 3.6, -1.6), (-3.4, 2.4, 1.6)), (-1, 5, .6), (0, 3, 0), ((3, 1.2, 0), (6, .8, 0)))], []),
            ('later: it has got itself legs', [taper(30, 'walk', .15, -2), legs(-15, 3)], [])]


# --- The one in the lee: sand. The wind would carry it off, so it lives where she stands between ------------------------------------

def drift(at, high=10.5, lean=0., trail=((4, .9, .4), (9, .5, 1.2), (14, .3, 1.4)), thick=2.7, base=3.2, side=0.):
    x, _, z = at
    to = lambda p: tuple(np.add((x, 0, z), p))
    path = [(0, 1.6, 0), *trail]
    return lump(b(*to((0, 1.5, 0)), base, 1.6, base * .9), l(to((0, 1.8, 0)), to((lean * .6, high * .6, side * .5)), 2.9, thick * .85), l(to((lean * .6, high * .6, side * .5)), to((lean, high - 1.2, side)), thick * .85, thick * .62),
                *[l(to(p), to(q), r, s) for p, q, r, s in zip(path, path[1:], (1.7, 1.2, .8), (1.2, .8, .25))], k=1.6)


def the_lee():
    return [('goes along, where she is between it and the wind', [taper(20, 'walk', .15, -6), drift((3, 0, 1), lean=.6)], []),
            ('look at that', [taper(12, 'stand', 0, -9), drift((3, 0, 4), 9.4, 6.4, side=.6, trail=((3, .9, 1.6), (6, .5, 3), (9, .3, 3.6)))], [lump(b(22.5, 1, 5, 1.3))]),
            ('afraid', [taper(-12, 'stand', 0, -4), drift((3.4, 0, .6), 3.6, 0, ((2, .8, .2), (4, .6, .3), (6, .4, .3)), 2.4, 4.2)], []),
            ('later: it stands in the wind for her', [taper(-12, 'stand', 0, 4), drift((-7, 0, 2), 13, -2.4, ((3, 1.6, 2.4), (8, 1.4, 4.6), (15, .8, 4.6)), 3.4, 4)], [])]


# --- The few: five clods that are one ---------------------------------------------------------------------------------------------

def few(*places):
    return [lump(b(x, r * .9, z, r, r * .92, r)) if y == 0 else lump(b(x, y, z, r, r * .92, r)) for x, y, z, r in places]


def the_few():
    return [('goes along', [taper(30), *few((-9, 0, 2, 2.3), (-13.4, 0, 4.6, 1.9), (-16.4, 0, .8, 1.7), (-20.4, 0, 4, 1.5), (-24, 0, 1.6, 1.2))], []),
            ('look at that', [taper(12, 'stand', 0, -9), *few((3, 0, 4, 1.2), (6, 0, 4, 1.5), (9.4, 0, 4.2, 1.7), (13, 0, 4.4, 1.9), (17, 0, 4.7, 2.3))], [lump(b(24, 1, 5, 1.3))]),
            ('afraid', [taper(-12, 'stand', 0, -4), *few((3, 0, .4, 2.3), (1.4, 0, 4, 1.9), (5.6, 0, 3, 1.7), (4, 4.4, 1.4, 1.5), (-1.6, 0, 5, 1.2))], []),
            ('later: they are a wall', [taper(-12, 'stand', 0, 4), *few((-7, 0, -3, 2.3), (-8.4, 0, 1.6, 2.2), (-7, 0, 6, 2.1), (-7.6, 4.9, -.6, 1.9), (-7.7, 4.8, 3.6, 1.8))], [])]


# --- The worn one: once it was a hill, and the wind has left this much ----------------------------------------------------------------

def worn(at, fists, head=(3.6, 5.2, .6), hump=(-1, 5.4, 0), size=(4.4, 4.0, 3.8), hind=((-3.4, .8, -1.8), (-3.6, .8, 2))):
    x, _, z = at
    to = lambda p: tuple(np.add((x, 0, z), p))
    return lump(b(*to(hump), *size), b(*to(head), 2.3, 2, 2.2), *[l(to((1.6, 5.4, s * 2.4)), to(p), 1.4, 1.9) for s, p in zip((-1, 1), fists)], *[l(to((-2.4, 3.4, s * 1.6)), to(p), 1.3, 1.1) for s, p in zip((-1, 1), hind)], k=.8)


def the_worn():
    return [('goes along', [taper(30), worn((-13, 0, 3), ((2.6, 1.4, -3.2), (5.2, 1.4, 3.4)))], []),
            ('look at that', [taper(12, 'stand', 0, -9), worn((7, 0, 4), ((3, 1.4, -3), (10, 1.6, 1.2)), (6, 4.4, .6), (0, 5, 0))], [lump(b(22.5, 1, 5, 1.3))]),
            ('afraid: it is a hill again', [taper(-12, 'stand', 0, -4), worn((8, 0, 3), ((1.4, 1, -2.4), (1.6, 1, 2.6)), (2.4, 2.2, .4), (0, 2.6, 0), (5.2, 2.9, 4.4), ((-2, 1, -1.8), (-2, 1, 2)))], []),
            ('later: as large as the rain has made it', [taper(30, 'walk', .15, 0), worn((-15, 0, 3), ((3.4, 1.8, -4.6), (6.8, 1.8, 4.8)), (5, 8, .8), (-1.4, 8.4, 0), (6.2, 6, 5.4), ((-4.8, 1, -2.8), (-5, 1, 3)))], [])]


WHO = dict(sod=the_sod, half=the_half, lee=the_lee, few=the_few, worn=the_worn)


def picture(black, grey, large, over=4):
    view, size = turn(LEFT, STEEP), large * over
    out = Image.new('RGB', (int(WIDE * size), int(HIGH * size)), BACK)
    draw = ImageDraw.Draw(out)
    for meshes, ink in ((grey, GREY), (black, INK)):
        for places, triangles in meshes:
            p = places @ view.T
            flat = np.column_stack([(p[:, 0] + WIDE / 2) * size, (FEET - p[:, 1]) * size])[triangles]
            for corners in flat[np.ptp(flat, axis=1).max(axis=1) > .01]:
                draw.polygon([tuple(c) for c in corners], ink, ink)
    return out.resize((int(WIDE * large), int(HIGH * large)), Image.BOX)


def written(cell, text, high=18):
    out = Image.new('RGB', (cell.width, cell.height + high), BACK)
    out.paste(cell, (0, high))
    ImageDraw.Draw(out).text((8, 3), text, (70, 64, 58))
    return out


def grid(rows):
    out = Image.new('RGB', (max(sum(c.width for c in row) for row in rows), sum(row[0].height for row in rows)), BACK)
    y = 0
    for row in rows:
        x = 0
        for cell in row:
            out.paste(cell, (x, y))
            x += cell.width
        y += row[0].height
    return out


if __name__ == '__main__':
    folder, names = pathlib.Path(sys.argv[1]), sys.argv[2].split(',') if len(sys.argv) > 2 else list(WHO)
    folder.mkdir(parents=True, exist_ok=True)
    scenes = {name: WHO[name]() for name in names}
    for large, file in ((5, 'small-ones-true-size.png'), (2.5, 'small-ones-640x480.png')):
        grid([[written(picture(black, grey, large), f'{name}: {told}' if large > 3 else name) for told, black, grey in scenes[name]] for name in names]).save(folder / file)
    for name in names:
        cells = [written(picture(black, grey, 15, 2), f'{name}: {told}', 24) for told, black, grey in scenes[name]]
        grid([cells[:2], cells[2:]]).save(folder / f'small-one-{name}.png')
