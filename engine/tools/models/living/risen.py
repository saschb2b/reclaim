"""What got up out of the ground of the heath and hunts by scent: six answers in rough form. python risen.py OUT_FOLDER [NAME,NAME...]
OUT_FOLDER/NAME/ is a folder of models for the game (`RECLAIM_FILES`) in which this one lies in the place of the pack, and OUT_FOLDER/NAME-black/ the same in black. OUT_FOLDER/NAME.png has all states from three sides, without grass.
Nothing here goes into the game. It is where their bodies begin."""
import multiprocessing
import pathlib
import shutil
import sys

import numpy as np
from PIL import Image

import clay
import look
from rig import Rig, ball, frame, limb, pictures, quaternion, turn, unit, vec, write, LEFT, UP, AHEAD

STATES = ('sleeps', 'rises', 'rests', 'notices', 'knows', 'gathers', 'beaten')
# Under which names the game asks for them, as in game/look/figures.cpp.
CALLED = dict(sleeps=('sleeps',), rises=('pants',), rests=('rests', 'drinks', 'stands', 'walks'), notices=('lifts', 'listens'), knows=('keeps_away', 'stalks', 'runs'), gathers=('crouches', 'leaps'), beaten=('flees',))
PEAT, GRASS, SOD, WOOD, HOLLOW, SAND, CREST, PLATE, BELOW, HEATHER, BLOOM, ROOT = range(12)
COLOURS = {PEAT: (66, 48, 40), GRASS: (158, 144, 62), SOD: (104, 94, 46), WOOD: (146, 140, 134), HOLLOW: (12, 9, 10), SAND: (176, 138, 82), CREST: (204, 168, 110), PLATE: (134, 104, 78), BELOW: (74, 54, 44), HEATHER: (84, 62, 56), BLOOM: (146, 92, 102), ROOT: (108, 84, 64)}


def slab(at, out, half):
    """A flat piece with corners. `at`: its middle, `out`: its corners around in x and y, `half` as thick."""
    out = np.array(out, float)
    nxt = np.roll(out, -1, axis=0)
    edge = nxt - out
    normal = np.column_stack([edge[:, 1], -edge[:, 0]]) / np.linalg.norm(edge, axis=1)[:, None]
    normal *= np.sign(((out - out.mean(axis=0)) * normal).sum(axis=1))[:, None]
    at = vec(*at)

    def far(p):
        q = p - at
        aside, through = (q[:, :2] @ normal.T - (out * normal).sum(axis=1)).max(axis=1), np.abs(q[:, 2]) - half
        return np.minimum(np.maximum(aside, through), 0) + np.hypot(np.maximum(aside, 0), np.maximum(through, 0))
    return far


class Risen:
    """Strands with a bone from each of their places to the next one, and rigid parts. A state says where all of those places are, so nothing has to have legs, or to stay in one piece."""

    def __init__(self, seed=1, k=1.2, each=.7):
        self.r, self.k, self.each, self.dice = Rig('wolf'), k, each, np.random.default_rng(seed)
        self.r.bone('root', None, (0, 0, 0))
        self.strands, self.rigid, self.blades, self.states, self.inks = {}, {}, [], {}, []

    def strand(self, name, points, thick, colour, flat=1, over=(1, 0, 0), lumps=True):
        points = np.array(points, float)
        self.strands[name] = points
        thick = np.interp(np.linspace(0, 1, len(points)), np.linspace(0, 1, len(thick)), thick)
        for i in range(len(points) - 1):
            self.r.bone(f'{name}{i}', 'root', points[i])
            if lumps:
                self.r.lump(f'{name}{i}', limb(points[i], points[i + 1], thick[i], thick[i + 1], flat, over), colour)

    def part(self, name, at, *lumps):
        self.rigid[name] = vec(*at)
        self.r.bone(name, 'root', at)
        for lump, colour in lumps:
            self.r.lump(name, lump, colour)

    def grass(self, bone, at, way, long, wide=.5, colour=GRASS):
        self.blades.append((self.r.bones.index(bone), vec(*at), vec(*way), long, wide, colour))

    def state(self, name, **places):
        """For each strand its places, for each rigid part (its place, how it is turned)."""
        r = self.r
        joint, world = np.array(list(r.at.values())), np.array([np.eye(3)] * len(r.bones))
        for one, points in places.items():
            if one in self.rigid:
                i = r.bones.index(one)
                joint[i], world[i] = points
                continue
            rest, points = self.strands[one], np.array(points, float)
            for j in range(len(rest) - 1):
                i = r.bones.index(f'{one}{j}')
                a, b = unit(rest[j + 1] - rest[j]), unit(points[j + 1] - points[j])
                side = LEFT if abs(a @ LEFT) < .8 and abs(b @ LEFT) < .97 else UP if abs(a @ UP) < .8 and abs(b @ UP) < .97 else AHEAD
                joint[i], world[i] = points[j], frame(b, side) @ frame(a, side).T
        pose = np.array([quaternion(m) for m in world]), joint.copy(), 1, joint, world
        for called in CALLED[name]:
            r.move(called, .42 if called == 'crouches' else 1, [pose] * 2, loop=called != 'crouches')
        self.states[name] = pose

    def body(self):
        places, quads, normal, much, colour = self.r.body(k=self.k, each=self.each, soft=.6)
        for shape, one in self.inks:  # what lies inside of something is dark
            colour = np.where(shape(places) < 0, one, colour)
        more = [[], [], [], [], []]
        count = len(places)
        for bone, at, way, long, wide, one in self.blades:
            side = unit(np.cross(way, self.dice.normal(size=3))) * wide
            tip = unit(way) * long
            five = np.array([at - side, at + side, at + side * .8 + tip * .55, at - side * .8 + tip * .55, at + tip + (0, -.06 * long, 0)])
            more[0].append(five)
            more[1].append(np.array([(0, 1, 2, 3), (3, 2, 4, 4), (3, 2, 1, 0), (4, 4, 2, 3)]) + count)
            facing = np.tile(unit(vec(0, 1, .3)), (5, 1))
            facing[:2] = unit(vec(0, .1, 1))
            more[2].append(facing)
            more[3].append(np.tile(np.eye(len(self.r.bones))[bone], (5, 1)))
            more[4].append(np.full(5, one))
            count += 5
        return [np.concatenate([a, *b]) for a, b in zip((places, quads, normal, much, colour), more)]


def mirrored(points):
    return [(-x, y, z) for x, y, z in points]


# --- Six of them -----------------------------------------------------------------------------------------------------------

def turf():
    """A piece of the ground itself. It lies in its own hole, and one edge of it lifts like a lid. All of its dark side is a nose."""
    b = Risen(3)
    line = lambda *yz: [(0, y, z) for y, z in yz]
    rest = line((10, -13), (10, -7.8), (10, -2.6), (10, 2.6), (10, 7.8), (10, 13))
    wide = (3.0, 3.7, 4.2, 3.9, 4.4)
    for i in range(5):  # Two halves beside each other, so that its edge is torn and not cut.
        if i == 0:
            b.strand('back', rest, (2, 2.2, 2.3, 2.2, 1.9), PEAT, lumps=False)
        a, c = vec(*rest[i]), vec(*rest[i + 1])
        aside = vec((.9, -.8, .5, -.6, .7)[i], 0, 0)
        b.r.lump(f'back{i}', limb(a + aside, c + aside, 2.1, 2.1, wide[i]), PEAT)
        b.r.lump(f'back{i}', limb(a + aside + (0, 1.5, 0), c + aside + (0, 1.5, 0), 1.6, 1.6, wide[i] * 1.32), SOD)
        half = 2.1 * wide[i]
        for _ in range(24):
            x, t = b.dice.uniform(-half, half), b.dice.uniform()
            b.grass(f'back{i}', a + aside + (c - a) * t + (x, 2.6, 0), (b.dice.normal(0, .16), 1, -.3 + b.dice.normal(0, .16)), b.dice.uniform(3.4, 7.8), .95)
        for _ in range(4):  # what hangs out of it below
            x, t = b.dice.uniform(-6, 6), b.dice.uniform()
            at = a + (c - a) * t + (x, -1.6, 0)
            b.r.lump(f'back{i}', limb(at, at + (b.dice.normal(0, 1), -b.dice.uniform(2.4, 4.8), b.dice.normal(0, 1)), .7, .3), ROOT)
    for side, x in (('l', 1), ('r', -1)):
        b.strand('fore_' + side, [(6 * x, 9, 8), (8.6 * x, 5, 9.4), (8.4 * x, .6, 10)], (1.7, 1, .5), ROOT)
        b.strand('hind_' + side, [(6 * x, 9, -8), (8.6 * x, 5, -9.4), (8.4 * x, .6, -10)], (1.7, 1, .5), ROOT)
    def put(name, back, fore, hind, left=None):
        legs = {}
        for key, three in (('fore', fore), ('hind', hind)):
            legs[key + '_l'], legs[key + '_r'] = three, mirrored(left or three if key == 'fore' else three)
        b.state(name, back=line(*back), **legs)
    inside = lambda z, way: [(3, .6, z), (5, .6, z + way * 2), (7, .6, z + way * 3)]
    put('sleeps', ((.2, -13), (.2, -7.8), (.5, -2.6), (.5, 2.6), (.2, 7.8), (.2, 13)), inside(6, 1), inside(-6, -1))
    put('rises', ((.4, -12), (.4, -7), (1.2, -2), (4.4, 2.2), (9.4, 4.6), (15, 5.6)), [(6, 9, 4), (9, 6, 8), (8.6, .6, 9)], inside(-6, -1))
    put('rests', ((10, -13), (12.4, -8), (11.4, -2.6), (10.6, 2.6), (11.8, 7.8), (8.6, 12)), [(6, 10, 8), (10, 7, 10), (9.6, .6, 11.4)], [(6, 10, -8), (10, 7, -10), (9.6, .6, -11.4)])
    put('notices', ((6, -11), (7.4, -6), (9.6, -1), (14, 1.6), (19.4, 1.4), (24.4, -.6)), [(6, 10, 1), (10.6, 8, 5), (10, .6, 7)], [(6, 5.4, -8), (10, 5, -10), (10, .6, -12)])
    # It stands on its last edge, all of it dark, and its roots come round from both sides.
    put('knows', ((1.6, 5), (7, 3), (12.6, .4), (18, -2.6), (23, -6), (27.4, -9.6)), [(7, 16, 0), (14, 15, 6), (11, 9, 13)], [(6, 4, 4), (12, 4, 6), (13, .6, 11)], [(7, 16, 0), (15, 13, 4), (14, 5, 11)])
    put('gathers', ((1.4, 9), (3.4, 4), (7, -.4), (12, -4), (17, -7.4), (20.4, -12)), [(7, 11, -3), (15, 17, -3), (17, 20, 5)], [(6, 3, 5), (13, 5, 3), (14, .6, 9)])
    b.state('beaten', back=[(5, .6, 12), (2.6, 1.6, 7.6), (-1.6, .4, 4), (-2, 2.6, -1), (2, .4, -4.6), (4, 1.4, -9.4)], fore_l=[(8, 1, 7), (14, .8, 8), (19, .6, 12)], fore_r=[(-3, 1, 7), (-9, .8, 11), (-12, .6, 16)], hind_l=[(8, 1, -7), (13, .8, -10), (18, .6, -9)], hind_r=[(-3, 1, -6), (-9, .8, -8), (-14, .6, -13)])
    return b


def horn():
    """Dead wood of the trees that the wind has killed, bleached like them: three roots that walk, and a hollow stem that it turns into the wind like a horn."""
    b = Risen(5, .7, .6)
    a, c = vec(0, 16, -3), vec(0, 16, 20)
    way = unit(c - a)

    def stem(p):
        q = p - a
        t = q @ way
        around = np.arctan2(q[:, 0], q[:, 1])
        away = np.linalg.norm(q - t[:, None] * way + UP * (.5 * np.sin(t * .35))[:, None], axis=1)
        outside = away - np.interp(t, (0, 9, 16, 23), (3.6, 3, 3.8, 6.4)) - .28 * np.sin(5 * around + t * .22)
        inside = np.interp(t, (9, 11, 16, 23), (0, 1.8, 2.8, 5.5)) - away
        return np.maximum(np.maximum(outside, inside), np.maximum(-t - 1, t - 21.6 - 1.5 * np.sin(2 * around + 1) - .9 * np.sin(5 * around))) * .85
    b.part('stem', a, (stem, WOOD), (ball(a + way * 13, 2.7), HOLLOW), (ball(a, (3.4, 3.2, 3.6)), WOOD), (limb(a + way * 8 + (1, 1, 0), a + way * 5 + (5, 5.4, 0), 1, .3), WOOD), (limb(a + way * 5 + (-1, 1, 0), a + way * 2.6 + (-4, 7, 0), 1.1, .3), WOOD),
           (limb(a, a + (4, -2, -5), 1.6, .3), WOOD), (limb(a, a + (-4, -1, -4), 1.5, .3), WOOD))
    b.inks.append((lambda p: np.maximum(np.linalg.norm((p - a) - ((p - a) @ way)[:, None] * way, axis=1) - np.interp((p - a) @ way, (9, 11, 16, 23), (0, 2, 3, 5.6)), (p - a) @ way - 20), HOLLOW))
    legs = dict(a=((11, 7), 1.), b=((-10, 5), .82), c=((1.6, -11), .5))
    for name, ((x, z), big) in legs.items():
        w = unit(vec(x, 0, z))
        rest = [w * 2.2 + (0, 16, -3), w * 6 + (0, 18, -3), w * 9.4 + (0, 9.4, -3), w * 12 + (0, .6, -3)]
        b.strand(name, rest, (2.2 * big, 1.8 * big, 1.3 * big, .7), WOOD, 1.25)
        side = np.cross(UP, w)
        if big > .6:
            b.r.lump(name + '1', limb(rest[1], vec(*rest[1]) + w * 3.4 + (0, 3, 0), 1, .3), WOOD)
        for s, far in ((1, 3.6), (-1, 4.6)):  # its foot is what a root is at its end
            b.r.lump(name + '2', limb(vec(*rest[2]) * .45 + vec(*rest[3]) * .55, vec(*rest[3]) + side * s * far + w * 1.4, .9, .3), WOOD)
    def put(name, middle, turned, knee, foot, turns=0.):
        """`knee`: how high and how far out the roots bend, `foot`: how far out they end."""
        middle, out = vec(*middle), {}
        for one, ((x, z), big) in legs.items():
            w = turn(UP, turns) @ unit(vec(x, 0, z))
            flat = middle * (1, 0, 1)
            high = knee[0] * big
            out[one] = [middle + w * 2, flat + w * knee[1] + (0, high, 0), flat + w * (knee[1] * .4 + foot * .6) + (0, max(high * .5, 1), 0), flat + w * foot + (0, .6, 0)]
        b.state(name, stem=(middle, turned), **out)
    put('sleeps', (0, 2.4, -8), turn(UP, 8) @ turn(AHEAD, 30), (1.8, 7), 16)
    put('rises', (0, 7, -7), turn(LEFT, 14), (12, 6), 12)
    put('rests', (0, 13, -9), turn(LEFT, 6), (14, 6), 12)
    put('notices', (0, 17, -2), turn(LEFT, -82), (19, 4.4), 8)
    put('knows', (0, 13, -9), turn(LEFT, -34), (23, 8), 16)
    put('gathers', (0, 6.4, -7), turn(LEFT, -36), (17, 8), 11)
    def stick(at, way, long=15):
        at, w = vec(*at), unit(vec(way[0], 0, way[1]))
        return [at, at + w * long * .3 + (0, 1.4, 0), at + w * long * .66 + (0, .8, 0), at + w * long]
    b.state('beaten', stem=(vec(-9, 2.4, -6), turn(UP, 62) @ turn(AHEAD, 60)), a=stick((9, 1, 9), (1, -.5)), b=stick((-10, 1, 6), (-.2, 1)), c=stick((2, 1, -13), (1, .2)))
    return b


def drift():
    """One of the long drifts of sand. It has no legs, it blows along the ground. When it hunts its two horns go around whoever it hunts, and its crest stands up like a wave."""
    b = Risen(7)
    count, across, steps = 13, 60, 12
    xs = np.linspace(-1, 1, count)

    def places(wide, ahead, high, lean, tight=1., back=8., front=4.):
        """For each column its foot behind, its crest and its foot in front."""
        c = np.cos(xs * np.pi / 2) ** tight
        z, h = ahead * xs * xs - ahead * .4, high[1] + (high[0] - high[1]) * c
        body = .03 + .97 * np.maximum(np.cos(xs * np.pi / 2), 0) ** .7
        behind, crest, before = (np.column_stack([xs * wide * k, y, z + d]) for k, y, d in ((1, 0 * xs, -back * body), (.96, h, lean * c), (.94, 0 * xs, front * body)))
        return behind, crest, before
    rest = places(15, 3, (10, .8), 1)
    for i in range(count):
        for name, row in zip(('behind', 'crest', 'before'), rest):
            b.part(f'{name}{i}', row[i])

    def body():
        points, normals, much, colours, quads = [], [], [], [], []
        names = b.r.bones
        for face in (0, 1):  # up its long side in the wind, and down the steep one
            first = len(points)
            for i in range(across + 1):
                u = i / across * (count - 1)
                k = min(int(u), count - 2)
                f = u - k
                f = f * f * (3 - 2 * f) * .5 + f * .5
                for j in range(steps + 1):
                    v = j / steps
                    up = v ** 1.5 if face == 0 else (1 - v) ** 1.15
                    share = np.zeros(len(names))
                    for n, w in ((k, 1 - f), (k + 1, f)):
                        share[names.index(f'crest{n}')] += w * up
                        share[names.index(('before' if face else 'behind') + str(n))] += w * (1 - up)
                    at = share[1:] @ np.array([b.rigid[n] for n in names[1:]])
                    ripple = .22 * np.sin(j * 2.1 + .4 * np.sin(i * .5)) if face == 0 and 0 < j < steps else 0
                    points.append(at + (0, ripple, 0))
                    much.append(share)
                    colours.append(CREST if face == 0 and j >= steps - 1 else SAND)
            for i in range(across):
                for j in range(steps):
                    a = first + i * (steps + 1) + j
                    quads.append((a, a + 1, a + steps + 2, a + steps + 1))
                    quads.append((a + steps + 1, a + steps + 2, a + 1, a))
        points, quads = np.array(points), np.array(quads)
        normals = np.zeros_like(points)
        for one in quads[::2]:
            n = np.cross(points[one[2]] - points[one[0]], points[one[3]] - points[one[1]])
            normals[one] += n if n[1] > 0 else -n
        return points, quads, normals / np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-9), np.array(much), np.array(colours)
    b.body = body

    def put(name, *how, **more):
        behind, crest, before = places(*how, **more)
        slope = np.degrees(np.arctan2(crest[:, 2] - (behind[:, 2] + before[:, 2]) / 2, np.maximum(crest[:, 1], 1)))
        out = {}
        for i in range(count):
            for kind, row in (('behind', behind), ('crest', crest), ('before', before)):
                out[f'{kind}{i}'] = row[i], turn(LEFT, float(np.clip(slope[i], -50, 50)) if kind == 'crest' else 0)
        b.state(name, **out)
    put('sleeps', 19, -8, (2.6, .3), 1, back=11, front=6)
    put('rises', 17, -3, (9, .3), 1, 2.6, back=10, front=5)
    put('rests', 16, 5, (13, .5), 1, 1.2)
    put('notices', 9, 2, (32, 3), -4, 1.5, back=8, front=6)
    put('knows', 17, 26, (19, 1), 4, 1.1, back=9, front=1)
    put('gathers', 13, 12, (17, 3), 15, .8, back=5, front=0)
    put('beaten', 24, 3, (.9, .2), 1, .6, back=15, front=13)
    return b


def shards():
    """The dry floor of the lake, broken into plates. Flat it is a piece of cracked ground. When it wants to know what comes, all plates stand up and face the wind."""
    b = Risen(11, .3, .6)
    count = 9
    sizes = (5.2, 6, 6.8, 7.4, 8.2, 7.2, 6.6, 5.8, 5)
    at = [(0, 9, -24 + 6 * i) for i in range(count)]
    for i, (p, s) in enumerate(zip(at, sizes)):
        turns = (np.arange(5) + b.dice.uniform(-.25, .25, 5)) * np.pi * 2 / 5
        out = [(np.sin(t) * s * .86 * b.dice.uniform(.85, 1.15), np.cos(t) * s * 1.1 * b.dice.uniform(.9, 1.15)) for t in turns]
        low = min(y for _, y in out)
        out = [(x, y - low) for x, y in out]
        b.part(f'p{i}', p, (slab(vec(*p) - (0, 0, .5), out, .55), PLATE), (slab(vec(*p) + (0, 0, .5), [(x * .94, y * .97 + .2) for x, y in out], .5), BELOW))
    def put(name, each):
        """For each plate: its lower edge, how far it leans ahead, then over to its left, then turned to the left."""
        b.state(name, **{f'p{i}': (vec(*p), turn(UP, left) @ turn(AHEAD, over) @ turn(LEFT, lean)) for i, (p, lean, over, left) in enumerate(each)})
    middle = (count - 1) / 2
    flat = (((-10, .8, -15), 90, 0, 14), ((1, .8, -16), 90, 0, -8), ((11, .8, -13), 90, 0, 30), ((-12, .8, -5), 90, 0, 8), ((0, .8, -5), 90, 0, -4), ((12, .8, -1), 90, 0, 14), ((-9, .8, 7), 90, 0, -14), ((3, .8, 9), 90, 0, 8), ((13, .8, 11), 90, 0, 50))
    put('sleeps', flat)
    put('rises', [(((p[0] * .8, .5, p[2] * .7 + 3) if i in (3, 4, 5, 7) else p), (40, 14, 44, 0, 4)[(3, 4, 5, 7).index(i)] if i in (3, 4, 5, 7) else lean, 0 if i not in (3, 5) else (12 if i == 3 else -12) * -1, left) for i, (p, lean, _, left) in enumerate(flat)])
    # a bud: all of them lean on each other
    put('rests', [((8.6 * np.sin(a), .4, 8.6 * np.cos(a)), -34 - 8 * (i % 2), 0, np.degrees(a)) for i, a in enumerate(2 * np.pi * (np.arange(count) + .3) / count)])
    # a fan as high as somebody, and its face to the wind
    put('notices', [((4 * np.sin(np.radians(a)), 11 + 4 * np.cos(np.radians(a)), 1 - .9 * (i % 2) - 2 * np.cos(np.radians(a))), -34, -a, 0) for i, a in enumerate(np.linspace(-124, 124, count))])
    # a wedge: two rows that meet at the front, all points ahead
    put('knows', [((3.6 * (-1) ** i * (i > 0), .6 + 1.5 * i, 13 - 3.1 * i), -30 + 2 * i, 0, 12 * (-1) ** i * (i > 0)) for i in range(count)])
    put('gathers', [((2.6 * (i - middle), 1 + 3 * (1 - abs(i - middle) / middle), -2 - 2.6 * abs(i - middle)), -58, 0, -9 * (i - middle)) for i in range(count)])
    put('beaten', [((-20, .8, -14), 90, 0, 40), ((-4, .8, -22), 84, 0, -30), ((13, .8, -17), 97, 0, 70), ((-19, .8, 3), 90, 0, -50), ((2, .8, -7), 78, 0, 100), ((21, .8, 1), 90, 0, 150), ((-7, .8, 12), 98, 0, 200), ((9, .8, 9), 86, 0, 20), ((2, .8, 21), 92, 0, 80)])
    return b


def hoop():
    """Heather, roots and dry grass that the wind has rolled around for so long that they hold each other. Asleep it lies flat. It gets up on its edge, lets the wind blow through it, and then it rolls."""
    b = Risen(13, .6, .55)
    count = 13
    around = np.linspace(.5, 2 * np.pi + .24, count + 1)
    circle = lambda r, up=1., wide=1.: [(np.sin(t) * r * wide, r * up + np.cos(t) * r * up, 0) for t in around]
    rest = np.array(circle(12)) + (0, 2, 0)
    b.strand('ring', rest, (1,), HEATHER, lumps=False)
    middle = vec(0, 14, 0)
    for k, (thick, ink) in enumerate(((1.35, HEATHER), (1.05, ROOT), (1.15, HEATHER), (.8, ROOT))):  # They wind around each other.
        def at(i, k=k):
            out, a = unit(rest[i] - middle), i * 1.25 + k * np.pi / 2
            fat = 1.9 * np.sin(np.pi * (i + 1.2) / (count + 2.4)) ** .6
            return rest[i] + out * np.cos(a) * fat + AHEAD * np.sin(a) * fat
        for i in range(count):
            b.r.lump(f'ring{i}', limb(at(i), at(i + 1), thick * (1 if i else .4), thick * (1 if i < count - 1 else .3)), ink)
    for i in range(count):
        a, c = rest[i], rest[i + 1]
        out, on = unit((a + c) / 2 - middle), unit(c - a)
        for j in range(2):
            p = a + (c - a) * b.dice.uniform()
            b.r.lump(f'ring{i}', limb(p + out, p + out * b.dice.uniform(3.6, 5.4) - on * b.dice.uniform(3, 6) + (0, 0, b.dice.normal(0, 1.6)), .7, .25), HEATHER)
        for j in range(16):
            turned = b.dice.uniform(-2.2, 2.2)
            away = out * np.cos(turned) + AHEAD * np.sin(turned)
            b.grass(f'ring{i}', a + (c - a) * b.dice.uniform() + away * 2, away * .75 - on * 1.2 + b.dice.normal(0, .25, 3), b.dice.uniform(3.4, 7), .65, BLOOM if b.dice.uniform() < .35 else GRASS)
    def put(name, points, turned=np.eye(3), at=(0, 0, 0)):
        b.state(name, ring=np.array(points) @ np.asarray(turned).T + at)
    put('sleeps', circle(12), turn(LEFT, 90), (0, 1.2, -12))
    put('rises', circle(12), turn(LEFT, 48), (0, 2, -9))
    put('rests', circle(12, .62, 1.2), turn(LEFT, -20), (0, 2, 3))
    put('notices', circle(13, 1.2, .95), turn(LEFT, -4), (0, 2, 0))
    put('knows', circle(12.6), turn(AHEAD, 16) @ turn(UP, 72), (0, 2, 0))
    put('gathers', circle(12, .46, 1.5), turn(AHEAD, 10) @ turn(UP, 72), (0, 2, -4))
    t = np.linspace(0, 1, count + 1)
    b.state('beaten', ring=[(-19 + 38 * u, .8, 8 * np.sin(u * 8)) for u in t])
    return b


def hollow():
    """Wet black peat with the heath on its back. It goes on one heavy arm and one root, and what is behind them never quite comes out of the ground. Where others have a face it has a hollow into which the wind goes."""
    b = Risen(17, 2.2, .7)
    mouth = vec(0, 13.4, 10.4)

    def head(p):
        return np.maximum(ball((0, 13.4, 4.6), (7.6, 7, 7))(p), -ball(mouth, (5.6, 4.9, 6.6))(p))
    b.strand('trunk', [(0, 3, -21), (0, 5.6, -14), (0, 9, -7.4), (0, 12.4, -1), (0, 13.4, 3)], (.7, 2.4, 4.6, 6.2, 5.6), PEAT, 1.12)
    b.part('head', (0, 13.4, 3), (head, PEAT), (ball((0, 13.2, 2.6), (4.8, 4, 1.8)), HOLLOW))
    b.inks.append((ball(mouth - (0, 0, .5), (5.55, 4.85, 6.5)), HOLLOW))
    b.strand('arm_l', [(6, 13, 1), (11, 9, 2), (10.8, 2, 5.4)], (3.8, 3.2, 3.6), PEAT)
    b.r.lump('arm_l1', ball((10.8, 2, 6.8), (3.8, 2, 3.8)), PEAT)
    b.strand('arm_r', [(-6, 13, 1), (-11, 11, 2), (-10.8, .8, 5.4)], (2.4, 1.5, .8), ROOT)
    for s in (1, -1):
        b.r.lump('arm_r1', limb((-10.8, 3, 4.6), (-10.8 + 2.8 * s, .7, 7.6), .8, .3), ROOT)
    def fur(bone, a, c, wide, high, many):
        a, c = vec(*a), vec(*c)
        for _ in range(many):
            u, t = b.dice.uniform(-1, 1), b.dice.uniform()
            at = a + (c - a) * t + (u * wide, high * np.sqrt(1 - .8 * u * u) - .6, 0)
            b.grass(bone, at, (u * .5 + b.dice.normal(0, .15), .9, -.9 + b.dice.normal(0, .2)), b.dice.uniform(4.5, 9), 1)
        b.r.lump(bone, limb(a + (0, high * .45, 0), c + (0, high * .45, 0), high * .62, high * .62, 1.25), SOD)
    fur('trunk1', (0, 5.6, -14), (0, 9, -7.4), 3.2, 3.6, 18)
    fur('trunk2', (0, 9, -7.4), (0, 12.4, -1), 4.4, 5.4, 28)
    fur('trunk3', (0, 12.4, -1), (0, 13.4, 2), 4.8, 6.2, 24)
    def put(name, trunk, tilt, arm, other=None, left=0):
        trunk = np.array([(0, *p) if len(p) == 2 else p for p in trunk], float)
        b.state(name, trunk=trunk, head=(trunk[-1], turn(UP, left) @ turn(LEFT, tilt)), arm_l=arm, arm_r=mirrored(other or arm))
    put('sleeps', ((.4, -15), (1.4, -11), (2.4, -6), (3, -1), (2.4, 2)), 70, [(5, 2, 0), (8, 1.4, 4), (4, 1.2, 9)], [(5, 2, 0), (9, .8, 3), (9, .5, 10)])
    put('rises', ((.4, -19), (1.4, -13), (3.6, -7), (8.4, -2), (10.4, 1.4)), 26, [(6, 9, 0), (12.4, 8, 1), (11.4, 2, 6)], [(5, 8, 0), (10, 3, 3), (10, .6, 10)])
    put('rests', ((.4, -19), (2.4, -13), (6, -8), (10, -3), (11, 1)), 4, [(6, 10, 0), (11.4, 7, 1), (11, 2, 5)], [(5, 10, 0), (11, 11, 1), (10.4, .6, 5)])
    put('notices', ((.4, -13), (4, -10), (11, -7.6), (19, -6), (24, -3.6)), -52, [(6, 20, -4), (11, 12, -2), (10.4, 2, 3)], [(5, 20, -4), (10, 17, -3), (9.6, .6, 2)])
    put('knows', ((.4, -22), (5, -16), (11, -10), (14, -4), (13.6, 1)), -24, [(7, 13, 2), (15, 12, 6), (16, 2, 13)], [(6, 13, 0), (14, 15, -1), (15, .6, 1)])
    put('gathers', ((.4, -13), (5, -13.6), (9.4, -11), (8.4, -6), (6.4, -2)), -30, [(6, 7, -4), (13, 16, -8), (13, 2, 0)], [(5, 7, -4), (12, 17, -8), (13, .6, -1)])
    b.state('beaten', trunk=[(0, .2, -22), (1, .4, -15), (0, .8, -8), (0, 1, -1), (1, .8, 4)], head=(vec(3, 1.4, 11), turn(UP, 40) @ turn(LEFT, 90)), arm_l=[(12, 1, -2), (17, 1.2, -5), (22, 1, -6)], arm_r=[(-11, .8, 4), (-16, .8, 8), (-17, .6, 16)])
    return b


ALL = dict(turf=turf, horn=horn, drift=drift, shards=shards, hoop=hoop, hollow=hollow)
MODELS = pathlib.Path(__file__).parents[4] / 'game/models'


def made(name, folder):
    b = ALL[name]()
    body = b.body()
    b.r.body = lambda **_: body
    rows, tones = [], [COLOURS[i] for i in range(len(COLOURS))]
    for black in (False, True):
        for way in (20, 110, 200) if black else (20,):
            row = []
            for state in STATES:
                places, normal = look.bent_to(b.r, body, b.states[state])
                row.append(look.picture(places, body[1], normal, body[4], way, 5, (64, 56), .7, black=black, palette=np.array(tones, float)))
            rows.append(np.hstack(row))
    Image.fromarray(np.vstack(rows)).save(folder / f'{name}.png')
    for to, inks in ((name, tones), (name + '-black', [(6, 5, 7)] * len(tones))):
        files = folder / to / 'models'
        shutil.copytree(MODELS, files, dirs_exist_ok=True)
        colour, shape = pictures(inks)
        clay.png(files / 'living/wolf-colour.png', colour)
        clay.png(files / 'living/wolf-shape.png', shape)
        write(b.r, files / 'living/wolf.glb', 'wolf')


if __name__ == '__main__':
    to = pathlib.Path(sys.argv[1])
    to.mkdir(parents=True, exist_ok=True)
    names = sys.argv[2].split(',') if len(sys.argv) > 2 else list(ALL)
    with multiprocessing.get_context('spawn').Pool(min(3, len(names))) as pool:
        pool.starmap(made, [(name, to) for name in names])
