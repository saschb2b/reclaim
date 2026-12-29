"""The bodies of the film of the small ones (game/small_one.cpp), as rough as they are: the one in the lee, and the few. python small_kinds.py FOLDER
FOLDER is a copy of game/ for RECLAIM_FILES. Nothing here goes into the game. It is where their bodies begin."""
import pathlib
import sys

import numpy as np
from PIL import Image

from rig import Rig, ball, limb, pictures, vec, write

DRY, WET, STONE, BREAK, FIND, PALE, PEBBLE, GLINT = range(8)
COLOURS = {DRY: (222, 188, 128), WET: (92, 60, 40), STONE: (112, 82, 66), BREAK: (232, 204, 168), FIND: (70, 122, 128), PALE: (246, 230, 190), PEBBLE: (34, 30, 38), GLINT: (255, 255, 255)}


def lee():
    """A drift of sand: a foot, a crest that ends in a point, and a tail that the wind draws out of it. The point is wet and dark, as that of a brush, and it goes to whatever this one looks at. Each lump has a bone of its own under one root, and the film puts them where it likes."""
    r = Rig('lee')
    r.bone('root', None, (0, 0, 0))
    up = (('foot', (0, 3, 0), 4.9), ('waist', (0, 6.4, 0), 3.7), ('top', (0, 9.4, 0), 2.5))
    back = (('tail0', (0, 2.4, -5), 3.5), ('tail1', (0, 1.8, -9), 2.5), ('tail2', (0, 1.2, -13), 1.5), ('tail3', (0, .6, -17), .5))
    tip = ('tip', (0, 12.6, 0), .55)
    for name, at, _ in (*up, *back, tip):
        r.bone(name, 'root', at)
    for (a, p, t), (b, q, u) in ((up[0], up[1]), (up[1], up[2]), (up[0], back[0]), *zip(back, back[1:]), (up[2], tip)):
        middle, ink = (vec(*p) + vec(*q)) / 2, WET if b == 'tip' else DRY
        r.lump(a, limb(p, middle, t, (t + u) / 2), ink)
        r.lump(b, limb(middle, q, (t + u) / 2, u), ink)
    return r


def heap():
    """The same law in a small body that one likes at once: a heap of pale sand from the bottom of the lake, not as high as her knee. Its eyes are two wet pebbles. They lie apart from it here, because they slide over it to wherever it looks."""
    r = Rig('heap')
    r.bone('root', None, (0, 0, 0))
    lumps = (('foot', (0, 2.1, 0), 3.7), ('top', (0, 5.4, 0), 3.3), ('tail0', (0, 1.9, -4), 2.2), ('tail1', (0, 1.5, -8), 1.3), ('tail2', (0, 1.1, -12), .3))
    for name, at, _ in lumps:
        r.bone(name, 'root', at)
    for one, two in ((0, 1), (0, 2), (2, 3), (3, 4)):
        (a, p, t), (b, q, u) = lumps[one], lumps[two]
        middle = (vec(*p) + vec(*q)) / 2
        r.lump(a, limb(p, middle, t, (t + u) / 2), PALE)
        r.lump(b, limb(middle, q, (t + u) / 2, u), PALE)
    for name, side in (('left', 1), ('right', -1)):
        r.bone(f'hand_{name}', 'root', (5.4 * side, 3.4, 0))
        r.lump('top', limb((2.2 * side, 4.2, 0), (3.9 * side, 3.8, 0), 1.2, 1.1), PALE)
        r.lump(f'hand_{name}', limb((3.9 * side, 3.8, 0), (5.4 * side, 3.4, 0), 1.1, 1.05), PALE)
    for name, side in (('left', 1), ('right', -1)):
        at = (5 * side, 20, 0)
        r.bone(f'eye_{name}', 'root', at)
        r.lump(f'eye_{name}', ball(at, (1.1, 1.5, .7)), PEBBLE)
        r.lump(f'eye_{name}', ball((at[0] + .3, at[1] + .6, .55), (.5, .5, .35)), GLINT)
    r.lump('foot', ball((0, .7, 0), (5.3, 1.2, 4.9)), PALE)  # Sand runs out below.
    r.lump('top', limb((0, 5.4, 0), (0, 8, 0), 3.3, 2.3), PALE)
    for name, side in (('left', 1), ('right', -1)):  # a closed eye is a bow: upwards it is glad, downwards it sleeps
        at = (5 * side, 28, 0)
        r.bone(f'bow_{name}', 'root', at)
        bow = [(at[0] + .95 * np.cos(a), at[1] - .5 + 1.05 * np.sin(a), 0) for a in np.linspace(.15, np.pi - .15, 6)]
        for one, two in zip(bow, bow[1:]):
            r.lump(f'bow_{name}', limb(one, two, .3), PEBBLE)
    r.bone('crest', 'root', (0, 11, 0))
    r.lump('crest', limb((0, 8.4, 0), (0, 11.6, 0), 2.1, .35), PALE)
    return r


class Piece(Rig):
    """What is left of a stone on one side of all the planes between this seed and the others."""

    def __init__(self, name, which, seeds, stone):
        super().__init__(name)
        self.seed = seeds[which]
        self.cuts = [((self.seed + other) / 2, (other - self.seed) / np.linalg.norm(other - self.seed)) for i, other in enumerate(seeds) if i != which]
        self.stone = stone
        self.bone('root', None, (0, 0, 0))
        self.bone('piece', 'root', self.seed)
        self.lump('piece', self.far, STONE)

    def broken(self, p):
        return np.max([(p - at) @ way + .12 for at, way in self.cuts], axis=0)

    def far(self, p):
        a, b = self.stone(p), self.broken(p)
        h = np.maximum(.7 - np.abs(a - b), 0) / .7
        return np.maximum(a, b) + h * h * .7 / 4

    def body(self, **how):
        places, quads, normal, much, _ = super().body(k=.1, each=.4)
        return places, quads, normal, much, np.where(self.broken(places) > self.stone(places), BREAK, STONE)


SEEDS = np.array([(-3.6, 4.4, 2.6), (3.4, 5.2, 2.4), (.4, 4.4, -3.6), (-4.2, 3.6, -2.2), (4.6, 3, -1.8)], float)


def find():
    """The handle and the neck of a jug that sticks out of the sand."""
    r = Rig('find')
    r.bone('root', None, (0, 0, 0))
    r.lump('root', limb((-1.5, -1, 0), (.8, 4.6, 0), 3.2, 1.9), FIND)
    round_ = [(2 + 3.4 * np.sin(a), 2.6 + 2.8 * np.cos(a), 0) for a in np.linspace(-.3, 2.6, 7)]
    for a, b in zip(round_, round_[1:]):
        r.lump('root', limb(a, b, .85), FIND)
    return r


def pebble():
    r = Rig('pebble')
    r.bone('root', None, (0, 0, 0))
    r.lump('root', ball((0, .9, 0), (1.5, 1.15, 1.25)), STONE)
    return r


def grain():
    r = Rig('grain')
    r.bone('root', None, (0, 0, 0))
    r.lump('root', ball((0, .5, 0), .5), DRY)
    return r


if __name__ == '__main__':
    folder = pathlib.Path(sys.argv[1]) / 'models/living'
    folder.mkdir(parents=True, exist_ok=True)
    stone = ball((0, 4.4, 0), (7.6, 5.4, 6.6))
    kinds = [lee(), heap(), find(), grain(), pebble()] + [Piece(f'few{i}', i, SEEDS, stone) for i in range(len(SEEDS))]
    for rig in kinds:
        while len(rig.bones) < 3:  # rig.py gives each corner three of them
            rig.bone(f'more{len(rig.bones)}', 'root', (0, 0, 0))
        write(rig, folder / f'{rig.name}.glb', 'small', **({'each': .6} if rig.name == 'lee' else {'each': .35, 'k': .6} if rig.name == 'heap' else {'each': .45}) if not isinstance(rig, Piece) else {})
    for part, one in zip(('colour', 'shape'), pictures(COLOURS.values())):
        for rig in kinds:
            Image.fromarray(one).save(folder / f'{rig.name}-{part}.png')
