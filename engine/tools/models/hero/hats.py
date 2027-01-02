"""The hat, which is a thing of its own: first it is Gran's, and one day Taper's. Waxed canvas with a wide brim, as taper.py has it, and with the same piece burnt out of it: it has always been like
that, and nobody explains it. Only what Taper works with is not on it yet: no wick is wound round it and nothing is stuck into it. Its band is a strip of the cloth that her sash is made of.

It is as large on a child as on a grown-up. So it comes down to the shoulders of a girl of six."""
import math

import numpy as np

import taper
from cut import Cut
from sculpt import painted, skin
from ways import smooth, turn, vec

MATTERS = {name: taper.MATTERS[name] for name in ('hat', 'pan', 'seam', 'under', 'under2', 'binding', 'char', 'scorch', 'ember')} | {'ribbon': (178, 82, 50), 'ribbon2': (140, 60, 40)}
LARGE = 7.2 / 7.7  # as it is on Taper
TURNED = 180.0  # Gran has the burnt side at the back, and the whole one over her eyes. Taper turns it round one day, because she has to see
FRONT = vec(0, -.45, .80)  # on a head that is 1 high: here the brim lies over the brow, and around this place the hat is pulled down or pushed up
MIDDLE = vec(0, .07, .60)


def on_head(w, level, up, back=0):
    """Place and directions of a hat that somebody wears, `level` degrees from how Taper has hers, and so much of a head higher and further back. It lies so that `FRONT` of a head as large as Taper's is this place."""
    size = w.b['head']
    return w.head_at + w.head_ways @ ((FRONT + (0, back, up)) * size), w.head_ways @ turn((1, 0, 0), level)


def hat(cut, at, ways, head=7.2, size=None):
    """`at`, `ways`: as `on_head` has them, on a head of this `size`."""
    size = size or head
    seat = taper.angles(0, -25, -7)  # how it sits on Taper (taper.hat_at)
    middle = at + ways @ ((MIDDLE - FRONT) * size - MIDDLE * head + vec(0, .066, .580) * head)
    ways = ways @ seat @ turn((0, 0, 1), TURNED)

    def sheet(q):
        x, y, z = q.T
        high, burnt, sparks, inner = taper.brim(x, y)
        flat = np.abs(z - high) - .19 - .07 * smooth(.5, .15, np.abs(inner - .22))
        out = np.maximum(np.maximum(-burnt, -sparks), np.maximum(-inner, 3.0 - np.hypot(x, y)))
        h = np.maximum(.16 - np.abs(flat - out), 0) / .16
        return np.maximum(flat, out) + h * h * .04

    def colours(q, way):
        x, y, _ = q.T
        _, burnt, sparks, inner = taper.brim(x, y)
        n, m = taper.uneven(x, y), taper.uneven(x + 7, y - 3, 1.9)
        above = way[:, 2] > .25
        name = np.where(above, 'hat', 'under').astype('<U10')
        name[(np.abs((np.degrees(np.arctan2(x, -y)) - 38) % 60 - 30) * np.hypot(x, y) < 2.2) & above] = 'seam'
        name[(np.abs((np.hypot(x, y) - .6) % 1.05 - .5) < .085) & ~above] = 'under2'
        name[inner < .46] = 'binding'
        name[(burnt < 1.25 + .42 * n + .22 * m) & above | (sparks < .34 + .08 * m) & above] = 'scorch'
        name[(burnt < .72 + .30 * n + .20 * m) | (sparks < .17)] = 'char'
        name[(burnt < .11 + .05 * m) & (n + .5 * m > -1.02)] = 'ember'
        return name

    def crown(q):
        x, y, z = q.T
        r = np.hypot(x, y)
        high = taper.HIGH
        flare = smooth(high - .48, high, z)
        wide = taper.drum(z) * (1 + (taper.OVAL - 1) * y ** 2 / np.maximum(r ** 2, .001))
        waist = wide - .30 * smooth(2.34, high - .48, z)
        ribbon = .16 * smooth(.12, .22, z) * smooth(1.72, 1.62, z)
        wall = r - (waist + (3.31 - waist) * flare) - ribbon
        top = z - high - .82 * smooth(taper.CREASE, 3.15, r)
        h = np.maximum(.25 - np.abs(wall - top), 0)
        return taper.hollow(q, np.maximum(np.maximum(wall, top) + h * h, .2 - z))

    def of_crown(q, way):
        x, y, z = q.T
        name = np.full(len(q), 'hat', '<U10')
        name[(np.abs(np.hypot(x, y) - taper.CREASE) < .17) & (z > 3.25)] = 'pan'
        name[(z > 2.67) & (z < taper.HIGH - .11)] = 'seam'
        name[z < 1.68] = 'ribbon'
        name[(z < .42) | (z > 1.48) & (z < 1.68)] = 'ribbon2'
        return taper.lined(name, q, way)

    def made(shape, low, high, each, names, levels):
        def job():
            places, triangles, normals = skin(shape, low, high, each)
            places, triangles, normals, matter = painted(places, triangles, normals, names, levels)
            return [(middle + places * LARGE @ ways.T, triangles, normals @ ways.T, matter)]
        return job
    cut.begin('brim')
    cut.later.append((cut.part, made(sheet, (-8.8, -9.0, -1.9), (8.8, 9.0, 2.0), .085, colours, 3)))
    cut.begin('crown')
    cut.later.append((cut.part, made(crown, (-4.1, -4.2, .1), (4.1, 4.2, 4.9), .08, of_crown, 2)))


def alone(w, level=16, up=.03):
    """It, as a figure of its own, where this one wears it in the pose that her bones are made of."""
    from body import settle
    cut = Cut(MATTERS)
    hat(cut, *on_head(w, level, up), size=w.b['head'])
    settle(cut)
    return cut


class Lying:
    """Nobody's head: the hat lies on the ground, its brim level."""
    head_at, head_ways, b = np.zeros(3), np.eye(3), {'head': 7.2}


class Skeleton:
    """As her_bones.Skeleton, for a thing that does not bend: one bone carries all of it, and two stand at its rim, so that pack.fewer sees it turn. A pose: `at`, and `turned` to the left, up in front and
    to its right."""
    names, parents, grown = ['root', 'hat', 'rim', 'side'], [-1, 0, 1, 1], ('hat',)
    at_rest = np.array(((0, 0, 0), (0, 0, 0), (0, -8.0, 0), (8.0, 0, 0)))

    def __init__(self, of=None):
        pass

    def pose(self, p):
        ways, at = taper.angles(*p['turned']), vec(*p['at'])
        return np.array([np.eye(3), ways, ways, ways]), np.array([np.zeros(3), *(at + ways @ q for q in self.at_rest[1:])]), [1.0]

    def local(self, turns, places):
        r, t = turns.copy(), places.copy()
        for i, parent in enumerate(self.parents):
            if parent >= 0:
                r[i], t[i] = turns[parent].T @ turns[i], turns[parent].T @ (places[i] - places[parent])
        return r, t

    def weights(self, light):
        return np.tile([0.0, 1.0, 0.0, 0.0], (len(light.places), 1))


POSES = {'lies': {}}


def build(pose='lies'):
    from body import settle
    cut = Cut(MATTERS)
    hat(cut, FRONT * 7.2, turn((1, 0, 0), 25))
    for job in list(cut.later):
        cut.later[cut.later.index(job)] = job[0], lambda made=job[1]: [(places - (0, 0, 7.2 * .62), *rest) for places, *rest in made()]
    settle(cut)
    return cut


GROUP = dict(name='hat', of='hat', parts=['brim', 'crown'], how='skin', fine=.06, faces=1000, small=300, sharp=1.25, out=.35)
