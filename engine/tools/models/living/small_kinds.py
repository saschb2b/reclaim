"""The bodies of the film of the small ones (game/small_one.cpp), as rough as they are: the one in the lee, and the few. python small_kinds.py FOLDER
FOLDER is a copy of game/ for RECLAIM_FILES. Nothing here goes into the game. It is where their bodies begin."""
import pathlib
import sys

import numpy as np
from PIL import Image

from rig import TILE, TILES, Rig, ball, limb, pictures, vec, write

DRY, WET, STONE, BREAK, FIND, SAND, PEBBLE, GLINT, FOOT = range(9)
COLOURS = {DRY: (158, 126, 80), WET: (92, 60, 40), STONE: (112, 82, 66), BREAK: (232, 204, 168), FIND: (70, 122, 128), SAND: (158, 126, 80), PEBBLE: (34, 30, 38), GLINT: (255, 255, 255), FOOT: (122, 97, 63)}  # What lies flat gets more light, so its foot is darker to look the same.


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


def rippled(shape, high=.13):
    """The wind has drawn waves across it, as across any sand."""
    def far(p):
        return shape(p) - high * np.sin(2.5 * p[:, 1] + 1.3 * np.sin(.8 * p[:, 0] + .5) + .9 * np.sin(1.1 * p[:, 2]))
    return far


def heap_foot():
    """Half of the ring in which its sand runs out. The film puts one before it and one behind it. It has no line, so nobody sees where the heap ends and the land begins."""
    r, dice = Rig('heap_foot'), np.random.default_rng(4)
    r.bone('root', None, (0, 0, 0))
    for i, a in enumerate(np.radians(np.linspace(-8, 188, 9))):
        out, thick = 3.3 + dice.uniform(-.2, .4), dice.uniform(1.4, 1.8)
        r.lump('root', ball((np.cos(a) * out, .1, np.sin(a) * out), (thick * 1.2, thick * .55, thick)), FOOT)
        out, thick, a = 4.9 + dice.uniform(-.2, 1), dice.uniform(.4, .8), a + dice.uniform(-.15, .15)
        r.lump('root', ball((np.cos(a) * out, 0, np.sin(a) * out), (thick * 1.3, thick * .5, thick)), FOOT)
    return r


def heap():
    """The same law in a small body that one likes at once: a heap of the sand that lies in every drift, not as high as her knee. Its eyes are two wet pebbles. They lie apart from it here, because they slide over it to wherever it looks."""
    r = Rig('heap')
    r.bone('root', None, (0, 0, 0))
    lumps = (('foot', (0, 2.1, 0), 3.7), ('top', (0, 5.4, 0), 3.3), ('tail0', (0, 1.9, -4), 2.2), ('tail1', (0, 1.5, -8), 1.3), ('tail2', (0, 1.1, -12), .3))
    for name, at, _ in lumps:
        r.bone(name, 'root', at)
    for one, two in ((0, 1), (0, 2), (2, 3), (3, 4)):
        (a, p, t), (b, q, u) = lumps[one], lumps[two]
        middle = (vec(*p) + vec(*q)) / 2
        r.lump(a, limb(p, middle, t, (t + u) / 2), SAND)
        r.lump(b, limb(middle, q, (t + u) / 2, u), SAND)
    for name, side in (('left', 1), ('right', -1)):
        r.bone(f'hand_{name}', 'root', (5.4 * side, 3.4, 0))
        r.lump('top', limb((2.2 * side, 4.2, 0), (3.9 * side, 3.8, 0), 1.2, 1.1), SAND)
        r.lump(f'hand_{name}', limb((3.9 * side, 3.8, 0), (5.4 * side, 3.4, 0), 1.1, 1.05), SAND)
    for name, side in (('left', 1), ('right', -1)):
        at = (5 * side, 20, 0)
        r.bone(f'eye_{name}', 'root', at)
        r.lump(f'eye_{name}', ball(at, (1.1, 1.5, .7)), PEBBLE)
        r.lump(f'eye_{name}', ball((at[0] + .3, at[1] + .6, .55), (.5, .5, .35)), GLINT)
    r.lump('top', limb((0, 5.4, 0), (0, 8, 0), 3.3, 2.3), SAND)
    for name, side in (('left', 1), ('right', -1)):  # a closed eye is a bow: upwards it is glad, downwards it sleeps
        at = (5 * side, 28, 0)
        r.bone(f'bow_{name}', 'root', at)
        bow = [(at[0] + .95 * np.cos(a), at[1] - .5 + 1.05 * np.sin(a), 0) for a in np.linspace(.15, np.pi - .15, 6)]
        for one, two in zip(bow, bow[1:]):
            r.lump(f'bow_{name}', limb(one, two, .3), PEBBLE)
    r.bone('crest', 'root', (0, 11, 0))
    r.lump('crest', limb((0, 8.4, 0), (0, 11.6, 0), 2.1, .35), SAND)
    for i in range(3):  # what slides down on it when it turns quickly
        r.bone(f'slide{i}', 'root', (0, 36 + 5 * i, 0))
        r.lump(f'slide{i}', ball((0, 36 + 5 * i, 0), (2, 1.3, 1.6)), SAND)
    r.lumps = [(bone, rippled(lump) if ink == SAND else lump, ink) for bone, lump, ink in r.lumps]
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
    r.lump('root', ball((0, .5, 0), .5), FOOT)
    return r


if __name__ == '__main__':
    folder = pathlib.Path(sys.argv[1]) / 'models/living'
    folder.mkdir(parents=True, exist_ok=True)
    stone = ball((0, 4.4, 0), (7.6, 5.4, 6.6))
    kinds = [lee(), heap(), heap_foot(), find(), grain(), pebble()] + [Piece(f'few{i}', i, SEEDS, stone) for i in range(len(SEEDS))]
    for rig in kinds:
        while len(rig.bones) < 3:  # rig.py gives each corner three of them
            rig.bone(f'more{len(rig.bones)}', 'root', (0, 0, 0))
        write(rig, folder / f'{rig.name}.glb', 'small', **({'each': .6} if rig.name == 'lee' else {'each': .35, 'k': .6} if rig.name == 'heap' else {'each': .45}) if not isinstance(rig, Piece) else {})
    colour, shape = pictures(COLOURS.values())
    dice, side = np.random.default_rng(9), TILE
    for ink in (SAND, DRY, FOOT):  # grains
        tile = colour[ink // TILES * side:(ink // TILES + 1) * side, ink % TILES * side:(ink % TILES + 1) * side]
        much = 1 + dice.normal(0, .07, (side, side)) - .24 * (dice.uniform(size=(side, side)) < .07) + .14 * (dice.uniform(size=(side, side)) < .05)
        tile[..., :3] = np.clip(tile[..., :3] * much[..., None], 0, 255)
    for part, one in (('colour', colour), ('shape', shape)):
        for rig in kinds:
            Image.fromarray(one).save(folder / f'{rig.name}-{part}.png')
