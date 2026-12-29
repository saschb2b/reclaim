"""The bodies of the film of the small ones (game/small_one.cpp), as rough as they are: the one in the lee, and the few. python small_kinds.py FOLDER
FOLDER is a copy of game/ for RECLAIM_FILES. Nothing here goes into the game. It is where their bodies begin."""
import pathlib
import sys

import numpy as np
from PIL import Image

from rig import Rig, ball, limb, pictures, vec, write

DRY, WET, STONE, BREAK, FIND = range(5)
COLOURS = {DRY: (222, 188, 128), WET: (74, 50, 38), STONE: (112, 82, 66), BREAK: (232, 204, 168), FIND: (70, 122, 128)}


def lee():
    """A drift of sand: a foot, a top, and a tail that the wind draws out of it. What is wet of it is dark, and that is the side with which it looks. Each lump has a bone of its own under one root, and the film puts them where it likes."""
    r = Rig('lee')
    r.bone('root', None, (0, 0, 0))
    chain = (('foot', (0, 3, 0), 4.4), ('waist', (0, 6, 0), 3.9), ('top', (0, 9, 0), 3.2), ('tail0', (0, 2.6, -5), 3.1), ('tail1', (0, 1.9, -9), 2.3), ('tail2', (0, 1.3, -13), 1.5), ('tail3', (0, .8, -17), .7))
    for name, at, thick in chain:
        r.bone(name, 'root', at)
        r.lump(name, ball(at, thick), DRY)
    for (a, p, t), (b, q, u) in ((chain[0], chain[1]), (chain[1], chain[2]), (chain[0], chain[3]), (chain[3], chain[4]), (chain[4], chain[5]), (chain[5], chain[6])):
        middle = (vec(*p) + vec(*q)) / 2
        r.lump(a, limb(p, middle, t, (t + u) / 2), DRY)
        r.lump(b, limb(middle, q, (t + u) / 2, u), DRY)
    r.bone('wet', 'root', (0, 24, 0))  # far from the others, so that it stays a piece of its own that wanders through them
    r.lump('wet', ball((0, 24, 0), 3.1), WET)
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


def grain():
    r = Rig('grain')
    r.bone('root', None, (0, 0, 0))
    r.lump('root', ball((0, .8, 0), .8), DRY)
    return r


if __name__ == '__main__':
    folder = pathlib.Path(sys.argv[1]) / 'models/living'
    folder.mkdir(parents=True, exist_ok=True)
    stone = ball((0, 4.4, 0), (7.6, 5.4, 6.6))
    kinds = [lee(), find(), grain()] + [Piece(f'few{i}', i, SEEDS, stone) for i in range(len(SEEDS))]
    for rig in kinds:
        while len(rig.bones) < 3:  # rig.py gives each corner three of them
            rig.bone(f'more{len(rig.bones)}', 'root', (0, 0, 0))
        write(rig, folder / f'{rig.name}.glb', 'small', **({'each': .45} if rig.name != 'lee' else {'each': .6}) if not isinstance(rig, Piece) else {})
    for part, one in zip(('colour', 'shape'), pictures(COLOURS.values())):
        for rig in kinds:
            Image.fromarray(one).save(folder / f'{rig.name}-{part}.png')
