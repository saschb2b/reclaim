"""One of those that got up out of the heath: python hollow.py [LOOK_FOLDER]
Writes its body into game/models/living as the pack's, and into LOOK_FOLDER black and coloured sheets of all that it does.

It is not one skin but clods of peat that roots hold together. Each of them is stiff and has a few large planes, and when it moves they slide in each other. So it can fall apart, and nothing of it is rubber.
Where others have a face it has a ring of clods around a hollow, and over that hangs a sod like a lid. The rule for all of its movements: the grass side means calm, the dark side means you.
On its sods stand tufts. They are not in the body: the engine draws them as a part of the meadow (view/living.h)."""
import itertools
import json
import pathlib
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw

import clay
import look
from rig import Rig, frame, pictures, quaternion, turn, unit, vec, write, AHEAD, LEFT, UP

MODELS = pathlib.Path(__file__).parents[4] / 'game/models/living'
# Three tones of peat, so that its planes differ even in the shade, what is inside, its sod above and at the edge, and roots
PEAT, WET, DRY, INSIDE, SOD, EDGE, ROOT, BARK = range(8)
COLOURS = [(74, 54, 43), (56, 41, 35), (96, 71, 54), (15, 11, 12), (88, 84, 40), (88, 68, 42), (122, 95, 70), (98, 74, 56)]


# --- Clods -----------------------------------------------------------------------------------------------------------------

def solid(normals, far, round_=.6):
    """What lies behind all of these planes, with edges as round as this: places, quads, normals and the planes to which each quad belongs: one, or those that meet at an edge."""
    normals, far = np.array(normals, float), np.array(far, float) - round_
    corners, on = [], []
    for three in itertools.combinations(range(len(normals)), 3):
        m = normals[list(three)]
        if abs(np.linalg.det(m)) < 1e-4:
            continue
        p = np.linalg.solve(m, far[list(three)])
        if (normals @ p <= far + 1e-6).all():
            touches = set(np.flatnonzero(normals @ p > far - 1e-6))
            for q, others in zip(corners, on):
                if np.linalg.norm(p - q) < 1e-5:
                    others |= touches
                    break
            else:
                corners.append(p)
                on.append(touches)
    places, quads, ways, whose = [], [], [], []

    def add(points, facing, plane):
        first = len(places)
        places.extend(points)
        ways.extend(facing)
        for i in range(1, len(points) - 1, 2):
            quads.append((first, first + i, first + i + 1, first + min(i + 2, len(points) - 1)))
            whose.append(plane)
    edges = {}
    for f, n in enumerate(normals):
        ring = [i for i, touches in enumerate(on) if f in touches]
        if len(ring) < 3:
            continue
        middle = np.mean([corners[i] for i in ring], axis=0)
        a = unit(corners[ring[0]] - middle)
        b = np.cross(n, a)
        ring.sort(key=lambda i: np.arctan2((corners[i] - middle) @ b, (corners[i] - middle) @ a))
        add([corners[i] + n * round_ for i in ring], [n] * len(ring), [f])
        for i, j in zip(ring, ring[1:] + ring[:1]):
            edges[i, j] = f
    for (i, j), f in edges.items():
        g = edges.get((j, i))
        if g is not None and f < g:
            n, m = normals[f], normals[g]
            add([corners[j] + n * round_, corners[i] + n * round_, corners[i] + m * round_, corners[j] + m * round_], [n, n, m, m], [f, g])
    for i, touches in enumerate(on):
        faces = [f for f in touches if any(i in e and g == f for e, g in edges.items())]
        if len(faces) >= 3:
            out = unit(normals[faces].sum(axis=0))
            a = unit(normals[faces[0]] - out * (normals[faces[0]] @ out))
            faces.sort(key=lambda f: np.arctan2(normals[f] @ np.cross(out, a), normals[f] @ a))
            add([corners[i] + normals[f] * round_ for f in faces], [normals[f] for f in faces], faces)
    return np.array(places), np.array(quads), np.array(ways), whose


def ways_around(count, dice, much=.35):
    i = np.arange(count) + .5
    y, a = 1 - 2 * i / count, i * np.pi * (3 - 5 ** .5)
    out = np.column_stack([np.sqrt(1 - y * y) * np.cos(a), y, np.sqrt(1 - y * y) * np.sin(a)]) + dice.normal(0, much, (count, 3))
    return out / np.linalg.norm(out, axis=1, keepdims=True)


class Body:
    def __init__(self, seed=4):
        self.r, self.seed, self.pieces, self.tufts = Rig('wolf'), seed, [], []
        self.dice = np.random.default_rng(seed)
        self.r.bone('root', None, (0, 0, 0))

    def bone(self, name, at):
        self.r.bone(name, 'root', at)

    def put(self, bone, planes, far, colours, at=(0, 0, 0), turned=np.eye(3), round_=.6):
        """`colours`: one for each plane. An edge has the darkest one of those that meet there."""
        places, quads, ways, whose = solid(planes, far, round_)
        at = self.r.at[bone] + vec(*at)
        colours = np.array(colours)
        self.pieces.append((self.r.bones.index(bone), places @ turned.T + at, quads, ways @ turned.T, np.array([min((colours[f] for f in planes), key=lambda c: sum(COLOURS[c])) for planes in whose])))

    def clod(self, bone, radii, at=(0, 0, 0), count=7, turned=np.eye(3), flat=None, tones=(PEAT, PEAT, WET, DRY), round_=.7):
        """`flat`: it is cut off above there, where the sod lies on it."""
        self.dice = np.random.default_rng([self.seed, *bone.encode()])  # Each keeps its shape when another one is added.
        # Without the last six a clod with few planes could have a point like a thorn.
        ways = np.vstack([ways_around(count, self.dice), np.eye(3), -np.eye(3)])
        far = np.linalg.norm(ways * np.array(radii, float), axis=1) * np.append(self.dice.uniform(.84, 1.02, count), [1.04] * 6)
        count = len(ways)
        colours = self.dice.choice(tones, count)
        colours[ways[:, 1] > .5] = DRY if DRY in tones else tones[0]
        colours[ways[:, 1] < -.4] = WET if WET in tones else tones[0]
        if flat is not None:
            ways, far, colours = np.vstack([ways, UP]), np.append(far, flat), np.append(colours, PEAT)
        self.put(bone, ways, far, colours, at, turned, round_)

    def sod(self, bone, half, at, turned=np.eye(3), thick=1.1, corners=7, tufts=6, high=(7.4, 12.4)):
        """A mat of turf: grass above, torn edges, and what grows on it. `half`: so far it reaches to its left and ahead."""
        a = (np.arange(corners) + self.dice.uniform(-.28, .28, corners)) * 2 * np.pi / corners
        out = np.column_stack([np.cos(a), self.dice.uniform(-.3, .1, corners), np.sin(a)])
        out /= np.linalg.norm(out, axis=1, keepdims=True)
        far = np.hypot(out[:, 0] * half[0], out[:, 2] * half[1]) * self.dice.uniform(.86, 1.04, corners)
        # Its middle is a little higher than its edge.
        lids = np.array([unit(vec(np.cos(b) * .3, 1, np.sin(b) * .3)) for b in (.4, 2.5, 4.6)])
        self.put(bone, [*out, *lids, -UP], [*far, *[thick] * 3, thick], [EDGE] * corners + [SOD] * 3 + [WET], at, turned, .45)
        for i in range(tufts):
            t, s = i * 2.4 + self.dice.uniform(0, .6), np.sqrt((i + .5) / tufts) * .86
            p = vec(np.cos(t) * s * half[0], thick * .8, np.sin(t) * s * half[1])
            self.tufts.append((self.r.bones.index(bone), self.r.at[bone] + vec(*at) + turned @ p, turned @ unit(vec(np.cos(t) * s * .35, 1, np.sin(t) * s * .35)), self.dice.uniform(1.6, 3.2), self.dice.uniform(*high), int(self.dice.integers(3, 6)), self.dice.uniform()))

    def root(self, bone, a, b, first, last, colour=ROOT, sides=5):
        a, b = vec(*a), vec(*b)
        along, long = unit(b - a), np.linalg.norm(b - a)
        f = frame(along, UP if abs(along @ UP) < .9 else AHEAD)
        lean = (first - last) / long
        ways = [unit(f @ vec(lean, np.cos(t), np.sin(t))) for t in np.arange(sides) * 2 * np.pi / sides + .3]
        k = 1 / np.hypot(1, lean)
        self.put(bone, [*ways, -along, along], [*[first * k] * sides, first * .3, long + last * .3], [colour if i % 2 else BARK for i in range(sides)] + [BARK, BARK], a, round_=min(.45, last * .5))

    def whole(self):
        places, quads, ways, much, colours, count = [], [], [], [], [], 0
        for bone, p, q, n, c in self.pieces:
            places.append(p), quads.append(q + count), ways.append(n), much.append(np.tile(np.eye(len(self.r.bones))[bone], (len(p), 1)))
            colours.append((q, c, count, len(p)))
            count += len(p)
        # Each quad takes the colour of its first corner.
        of = np.zeros(count, int)
        extra = dict(p=[], n=[], m=[], c=[])
        allp, alln, allm = np.vstack(places), np.vstack(ways), np.vstack(much)
        out = np.vstack(quads)
        k, seen = 0, {}
        for q, c, first, _ in colours:
            for row, one in zip(q, c):
                corner = int(row[0]) + first
                if seen.setdefault(corner, one) != one:
                    out[k][0] = count + len(extra['p'])
                    for name, all_ in (('p', allp), ('n', alln), ('m', allm)):
                        extra[name].append(all_[corner])
                    extra['c'].append(one)
                k += 1
        for corner, one in seen.items():
            of[corner] = one
        if extra['p']:
            allp, alln, allm, of = np.vstack([allp, extra['p']]), np.vstack([alln, extra['n']]), np.vstack([allm, extra['m']]), np.append(of, extra['c'])
        return allp, out, alln, allm, of


# --- What it is made of ----------------------------------------------------------------------------------------------------

TRUNK = {'t0': (0, 4, -19), 't1': (0, 6.4, -12.6), 't2': (0, 9.4, -6), 't3': (0, 11.6, 1)}
UPPER, LOWER = 8.6, 8.2   # of the heavy arm, down to the middle of its fist
THIN, SHIN = 8.4, 9.6     # and of the root
SHOULDER = {'l': vec(8.2, 1.8, .6), 'r': vec(-6.8, 2, .6)}  # from the middle of its chest


def build():
    b = Body()
    for name, at in TRUNK.items():
        b.bone(name, at)
    b.bone('neck', (0, 11.4, 4.6))
    b.bone('head', (0, 11, 8))
    b.bone('lid', (0, 16.6, 6.4))
    for s in 'lr':
        shoulder = vec(*TRUNK['t3']) + SHOULDER[s]
        for i, y in enumerate((0, -UPPER, -UPPER - LOWER) if s == 'l' else (0, -THIN)):
            b.bone(f'{s}{i}', shoulder + (0, y, 0))
    for i in range(4):  # what hangs on it loosely
        b.bone(f'c{i}', ((5, 7, -7), (-5.4, 7.4, -9), (-6.4, 9, -1), (5.4, 4.4, -14))[i])

    b.clod('t0', (3.4, 2.4, 5), count=5, flat=1.6)
    b.sod('t0', (3.4, 4.6), (0, 1.8, 0), tufts=4, high=(5, 8.5))
    b.clod('t1', (5, 4, 5.4), flat=2.8)
    b.sod('t1', (5.6, 5.4), (.5, 3.1, 0), turn(AHEAD, -6), tufts=7)
    b.clod('t2', (6, 5.2, 5.4), flat=3.9)
    b.sod('t2', (6.8, 5.6), (-.6, 4.3, 0), turn(AHEAD, 5) @ turn(LEFT, -5), tufts=9)
    b.clod('t3', (7.2, 6.2, 5.6), count=8, flat=4.4)
    b.sod('t3', (7.4, 5.2), (.4, 4.9, -.6), turn(AHEAD, -4), tufts=9)

    b.clod('neck', (4.6, 4.2, 4.6), count=6, tones=(PEAT, WET))
    # The ring around the hollow. No two of its clods reach equally far.
    count = 7
    for i in range(count):
        a = 2 * np.pi * (i + .5) / count + b.dice.uniform(-.1, .1)
        out, on = vec(np.sin(a), np.cos(a), 0), vec(np.cos(a), -np.sin(a), 0)
        ahead = 4.6 + (1.6, -.6, .8, -1.2, 1.2, -.2, .5)[i]
        half = 4
        ways = [out, unit(out + .8 * on), unit(out - .8 * on), unit(on - .12 * out), unit(-on - .12 * out), unit(-out * 1 - .30 * AHEAD), unit(AHEAD + .35 * out * (1 if i % 2 else -.4)), unit(-AHEAD + .5 * out)]
        far = [7.8, 8.1, 8.1, half, half, -4.7, ahead + 1.4, 6.2]
        b.put('head', ways, far, [(PEAT, WET, DRY)[i % 3], DRY, WET, PEAT, WET, INSIDE, INSIDE, PEAT], round_=.4)
    b.put('head', [*[unit(vec(np.sin(a), np.cos(a), -.2)) for a in np.arange(6) * np.pi / 3], AHEAD, -AHEAD], [6.3] * 6 + [-2.4, 6.4], [PEAT] * 6 + [INSIDE, WET], round_=.4)
    b.sod('head', (7, 3.6), (0, 7, -1.6), turn(LEFT, -6), tufts=0)
    for x, z, long in ((-3.4, 4.6, 4.4), (1.2, 5.4, 3), (4, 4.2, 5)):  # roots that hang out of it below
        b.root('head', (x, -5.6, z - 1), (x * 1.15, -5.6 - long, z + .6), .7, .25)
    # The lid hangs on the upper edge of the hollow. At rest it reaches down over it.
    b.clod('lid', (7, 1.6, 6), (0, -.2, 5), count=5, flat=.5, tones=(INSIDE,), round_=.4)
    b.sod('lid', (7.8, 6.2), (0, .8, 5.2), tufts=11, high=(6.4, 10.5))
    for x, long in ((-4, 3.6), (.6, 5), (3.8, 3)):
        b.root('lid', (x, -.2, 9), (x * 1.1, -.8, 9.6 + long), .6, .22)

    b.clod('l0', (4.6, 6.4, 4.8), (0, -3.6, 0), flat=None)
    b.clod('l1', (4, 5.6, 4.2), (0, -3.6, 0), count=6)
    b.clod('l2', (4.9, 3.5, 5.2), (0, -.4, .8), count=6)
    b.sod('l0', (4.4, 4), (.6, 2.2, 0), turn(AHEAD, -24), tufts=4, high=(5, 8))
    b.root('r0', (0, .6, 0), (0, -THIN, 0), 2, 1.25)
    b.root('r0', (0, -3, 0), (-3.4, -6.4, -2.4), .8, .25)
    b.root('r1', (0, .3, 0), (0, -SHIN + .8, 0), 1.35, .8)
    for x, z in ((2.4, 3), (-2.9, 2.4), (.2, -3.2)):
        b.root('r1', (0, -SHIN + 2, 0), (x, -SHIN + .1, z), .85, .3)
    for i, size in enumerate((2.9, 3.1, 2.4, 2.2)):
        b.clod(f'c{i}', (size, size * .8, size * 1.1), count=5, round_=.5)
    return b


# --- How it lies, stands and goes --------------------------------------------------------------------------------------------

BONES = [*TRUNK, 'neck', 'head', 'lid', 'l0', 'l1', 'l2', 'r0', 'r1', 'c0', 'c1', 'c2', 'c3']


def smooth(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


def arm(shoulder, hand, first, second, out):
    """Where its elbow is, and how both parts are turned. They hang down at rest."""
    way = hand - shoulder
    far = np.clip(np.linalg.norm(way), abs(first - second) + .1, first + second - .05)
    way = unit(way)
    hand = shoulder + way * far
    along = (first ** 2 - second ** 2 + far ** 2) / (2 * far)
    pole = unit(out - way * (out @ way))
    elbow = shoulder + way * along + pole * np.sqrt(max(first ** 2 - along ** 2, 0))
    side = lambda a, c: frame(c - a, AHEAD if abs(unit(c - a) @ AHEAD) < .85 else UP) @ frame(-UP, AHEAD).T
    return elbow, hand, side(shoulder, elbow), side(elbow, hand)


def stands(hip=(0, 4, -18), chest=(0, 11.6, 0), pitch=0, yaw=0, roll=0, head=(0, -1.4, 7.6), nod=0, look_=0, tilt=0, lid=0, l=(9.6, 3, 5), r=(-9.4, .4, 5), arch=0, fist=0, loose=0, l_out=(1, .1, -.5), r_out=(-1, .5, -.6)):
    """`nod`: how far its hollow looks down, `look_`: to its left. `lid`: 0 hangs down over the hollow, 1 lies flat on its back. `head` is seen from its chest, hands and hip from the ground."""
    hip, chest = vec(*hip), vec(*chest)
    out, body = {}, turn(UP, yaw) @ turn(AHEAD, roll) @ turn(LEFT, pitch)
    away = chest - hip
    bow = UP * arch
    for i, name in enumerate(TRUNK):
        t = i / 3
        at = hip + away * t + bow * np.sin(np.pi * t)
        along = unit(away + bow * np.pi * np.cos(np.pi * t))
        lean = np.degrees(np.arcsin(np.clip(along[1], -1, 1))) - 20
        side = turn(UP, yaw * t) @ turn(AHEAD, roll * t)
        out[name] = at, side @ turn(LEFT, -lean * (1 - t) + pitch * t)
    out['t3'] = chest, body
    neck = chest + body @ vec(*head)
    face = turn(UP, yaw + look_) @ turn(AHEAD, tilt) @ turn(LEFT, nod)
    out['head'] = neck, face
    out['neck'] = chest * .5 + neck * .5 - UP * .6, blend((chest, body), (neck, face), .5)[1]
    out['lid'] = neck + face @ vec(0, 6.8, 3), face @ turn(LEFT, 78 - 150 * lid)
    left, right = chest + body @ SHOULDER['l'], chest + body @ SHOULDER['r']
    elbow, hand, a, c = arm(left, vec(*l) + (0, .4, 0), UPPER, LOWER, vec(*l_out))
    out['l0'], out['l1'], out['l2'] = (left, a), (elbow, c), (hand, turn(UP, yaw + 12) @ turn(LEFT, fist))
    elbow, hand, a, c = arm(right, vec(*r), THIN, SHIN, vec(*r_out))
    out['r0'], out['r1'] = (right, a), (elbow, c)
    for i, (on, off) in enumerate((('t2', (5, -2.6, -.6)), ('t1', (-5, -.4, 2)), ('t3', (-6.6, -3.4, -3)), ('t1', (4.6, -2.6, -2.4)))):
        p, m = out[on]
        out[f'c{i}'] = p + m @ vec(*off) - UP * loose, m @ turn(LEFT, 20 * loose)
    return out


def heap(flat=1., breath=0.):
    """Asleep it is a hump in the ground. All of its sods are up, everything else is below them."""
    up = .9 * breath
    lies = lambda x, y, z, over=0, ahead=0, way=0: (vec(x, y * flat - 1.6, z), turn(UP, way) @ turn(AHEAD, over) @ turn(LEFT, ahead))
    return dict(t0=lies(-3, -1, -14, 6, -10, 14), t1=lies(3.4, -1.2 + .5 * up, -8.6, -9, -8, -16), t2=lies(-3.4, -1.5 + up, -2.4, 7, -3, 24), t3=lies(1.6, -1.9 + up, 3.4, -3, 5, -8),
                neck=lies(.6, -4, 6), head=lies(-.4, -4.6 + .7 * up, 8.6, 0, 14, 4), lid=lies(-1, 1.1 + .7 * up, 10.6, 0, 22, 6), l0=lies(9.6, -1.6 + .5 * up, 3, -14, 4, 30), l1=lies(8, -4.6, -3), l2=lies(9, -3.4, 8.6, 0, 0, 30),
                r0=lies(-8, 1.4, 2, 78, 0, 10), r1=lies(-13, -.6, 5, 70, 0, 50), c0=lies(8.4, -1.4, -9), c1=lies(-9.4, -1, -5), c2=lies(-7.6, -1.4, 6), c3=lies(4.6, -2, -14))


def ruin():
    """Beaten: the same clods, but each where it fell, and many with their dark side up. They lie close and half in the ground: the meadow stands before all of it or behind it, not between."""
    lies = lambda x, y, z, over=0, ahead=0, way=0: (vec(.7 * x, y - 2.4, .66 * z), turn(UP, way) @ turn(AHEAD, over) @ turn(LEFT, ahead))
    return dict(t0=lies(-6, 1.6, -18, 14, 0, 40), t1=lies(7, 2.6, -12, 152, 0, -30), t2=lies(-6, 3.0, -6, -24, 8, 50), t3=lies(4, 3.4, 1, 38, 10, -20),
                neck=lies(-11, 2.6, 9, 50, 20, 10), head=lies(-4, 3.8, 11, 24, -66, 60), lid=lies(9, 1.2, 15, 172, 0, 100), l0=lies(15, 3.2, 1, -70, 0, 20), l1=lies(18, 2.8, -7, 80, 0, 60), l2=lies(16, 2.4, 9, 0, 40, -50),
                r0=lies(-11, 1.6, 4, 86, 0, -30), r1=lies(-17, 1, -3, 84, 0, 70), c0=lies(12, 1.6, -17, 60), c1=lies(-14, 1.6, -11, 0, 80), c2=lies(-12, 1.4, 14, 50), c3=lies(1, 1.2, -23, 0, 40))


def between(a, b, t, late=None):
    """`late`: for a bone from which part to which one it is on its way."""
    out = {}
    for i, name in enumerate(BONES):
        begins, ends = (late or {}).get(name, (0, 1))
        s = np.clip((t - begins) / (ends - begins), 0, 1)
        out[name] = blend(a[name], b[name], smooth(s))
    return out


def blend(a, b, s):
    p, q = quaternion(a[1]), quaternion(b[1])
    q = q if p @ q >= 0 else -q
    w = p + (q - p) * s
    x, y, z, w = w / np.linalg.norm(w)
    m = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
    return a[0] + (b[0] - a[0]) * s, m


def keys(t, *all_):
    """Numbers for stands(), from one moment to the next. Each: (when, dict). What one does not name stays as it was before."""
    first = dict(all_[0][1])
    now, before = first, all_[0][0]
    for when, more in all_[1:]:
        after = {**now, **more}
        if t <= when:
            s = smooth((t - before) / (when - before))
            return {k: tuple(np.array(now.get(k, DEFAULT[k]), float) * (1 - s) + np.array(v, float) * s) if np.ndim(v) else now.get(k, DEFAULT[k]) * (1 - s) + v * s for k, v in after.items()}
        now, before = after, when
    return now


import inspect
DEFAULT = {k: v.default for k, v in inspect.signature(stands).parameters.items()}

# Calm: it hangs its head, the lid is shut, the grass is up. It leans on the heavy arm.
REST = dict(hip=(0, 3, -13), chest=(1, 9.6, -1), pitch=12, roll=-4, head=(-.6, -3.4, 5.4), nod=42, lid=.42, l=(13, 2.4, 1.6), r=(-8, .2, 4.6), arch=3)
# It gets as tall as it can and turns its hollow to the wind.
TALL = dict(hip=(0, 3.4, -9.6), chest=(0, 21, -4.6), pitch=-34, head=(0, 6.4, 6.4), nod=-46, lid=1.0, l=(9.4, 4.4, 4), r=(-8.6, 3, 4.4), arch=0)
# It knows where somebody is: long and low, both arms far out, and the hollow straight at them.
LOW = dict(hip=(0, 2.6, -23), chest=(0, 8.8, -3), pitch=0, head=(0, 2.4, 11.6), nod=-26, lid=1.3, l=(19, 2.4, 5), r=(-19.4, .2, 5), arch=.6, l_out=(.7, 1, -.5), r_out=(-.8, .55, -.5))


def step(t, long, stance, high, late=0.):
    """A hand on its way: how far ahead it is, and how high."""
    t = (t + late) % 1
    if t < stance:
        return long * stance * (.5 - t / stance), 0
    s = (t - stance) / (1 - stance)
    return long * stance * (-.5 + smooth(s)), high * np.sin(np.pi * s) ** .8


def goes(base, long, stance, high, heave, sway):
    """It puts the heavy arm down, pulls itself over it, and the thin one only catches it."""
    def at(t):
        l, lift = step(t, long, stance, high)
        r, rise = step(t, long, stance, high * 1.3, .5)
        over = np.sin(2 * np.pi * (t + .02))      # +: it stands on the heavy arm
        now = {**DEFAULT, **base}
        x, y, z = now['chest']
        falls = -abs(np.cos(np.pi * (t + .04))) ** 6 + abs(np.sin(np.pi * (t - .02))) * .4
        now['chest'] = x + sway * over, y + heave * (.5 * over + falls), z + 1.2 * np.cos(2 * np.pi * t)
        now['roll'] = now['roll'] - 6 * over
        now['yaw'] = 7 * np.cos(2 * np.pi * t)
        now['hip'] = now['hip'][0] - sway * .8 * over, now['hip'][1] + .8 * max(0, over), now['hip'][2] + 1.5 * np.sin(2 * np.pi * (t - .15))
        now['nod'] = now['nod'] + 6 * np.cos(2 * np.pi * (t - .08))
        now['lid'] = now['lid'] + .07 * np.sin(2 * np.pi * (t - .2))
        now['l'] = now['l'][0], now['l'][1] + lift, now['l'][2] - 1.5 + l
        now['r'] = now['r'][0], now['r'][1] + rise, now['r'][2] - 1.5 + r
        now['fist'] = 40 * (lift / max(high, .1))
        now['loose'] = .35 * max(0, np.sin(2 * np.pi * (t - .1)))
        return stands(**now)
    return at


def runs(base, long):
    """Both arms at once: they land, the body swings through between them, and then all of it is off the ground."""
    def at(t):
        l, lift = step(t, long, .36, 5)
        r, rise = step(t, long, .36, 5.6, .07)
        now = {**DEFAULT, **base}
        air = max(0, np.sin(2 * np.pi * (t - .40) * .5 / .6)) if t > .36 else 0
        load = np.sin(np.pi * np.clip(t / .36, 0, 1))
        x, y, z = now['chest']
        now['chest'] = x, y - 2.2 * load + 4.2 * air, z + 2 * np.sin(2 * np.pi * (t + .1))
        now['pitch'] = now['pitch'] + 11 * np.cos(2 * np.pi * (t + .02))
        now['nod'] = now['nod'] + 5 * np.cos(2 * np.pi * (t - .1))
        now['hip'] = 0, 2.6 + 3.6 * max(0, np.sin(2 * np.pi * (t - .2))), now['hip'][2] + 5 * np.sin(2 * np.pi * (t - .12))
        now['arch'] = 1 + 3 * load
        now['l'], now['r'] = (9.6 + 2 * air, now['l'][1] + lift, 2 + l), (-9.8 - 2 * air, now['r'][1] + rise, 2 + r)
        now['fist'] = 50 * lift / 5
        now['loose'] = .6 * load
        return stands(**now)
    return at


def moves(b):
    r = b.r
    count = len(r.bones)

    def pose(places):
        joint, world = np.array(list(r.at.values())), np.array([np.eye(3)] * count)
        for name, (p, m) in places.items():
            i = r.bones.index(name)
            joint[i], world[i] = p, m
        return np.array([quaternion(m) for m in world]), joint.copy(), 1, joint, world

    def move(name, seconds, act, steps, loop=False, ahead=0):
        r.move(name, seconds, [pose(act(i / steps)) for i in range(steps + 1)], loop, ahead)
    wave = lambda t, k=1, late=0.: np.sin(2 * np.pi * (k * t - late))
    first = heap()
    move('sleeps', 5.6, lambda t: heap(breath=.5 - .5 * np.cos(2 * np.pi * t)), 12, True)
    move('waits', 2.6, lambda t: stands(**{**LOW, 'chest': (0, 8.8 + .5 * wave(t), -3 + .6 * wave(t, 1, .2)), 'nod': LOW['nod'] + 2 * wave(t, 1, .1)}), 10, True)
    move('rests', 4.6, lambda t: stands(**{**REST, 'chest': (1, 9.6 + .5 * wave(t), -1), 'nod': 42 + 2 * wave(t, 1, .15), 'lid': .42 + .03 * wave(t, 1, .2), 'arch': 3 + .5 * wave(t, 1, .1)}), 12, True)
    move('stands', 4.6, lambda t: stands(**{**REST, 'chest': (.6, 11 + .4 * wave(t), -1), 'nod': 20 + 2 * wave(t, 1, .15), 'lid': .42 + .03 * wave(t, 1, .2)}), 12, True)
    move('drinks', 2.4, lambda t: stands(**{**REST, 'chest': (0, 6.6 + .4 * wave(t), 0), 'pitch': 20, 'head': (0, -1.6, 7.6), 'nod': 56 + 3 * wave(t), 'lid': .5, 'l': (13, 2.4, 5), 'r': (-12, .2, 6)}), 10, True)
    CALM = {**REST, 'chest': (.6, 11, -1), 'nod': 24, 'lid': .4, 'l': (12.4, 2.4, 2), 'r': (-9.2, .2, 3)}
    move('walks', 1, goes(CALM, 30, .6, 4, 1.7, 1.5), 20, True, 30)
    move('stalks', 1, goes({**LOW, 'l': (14, 2.4, 3), 'r': (-13.6, .2, 3)}, 28, .62, 3, 1.1, 1.2), 20, True, 28)
    move('runs', .5, runs({**LOW, 'chest': (0, 9.6, -2)}, 56), 20, True, 56)
    move('flees', .4, runs({**LOW, 'chest': (0, 9.6, -2), 'nod': 26, 'lid': .3}, 50), 20, True, 50)

    # First only its lid comes up out of the grass, and below it is something dark.
    def lifts(t):
        s, now = smooth(t / .22), heap(breath=.4)
        p, m = now['head']
        now['head'] = p + UP * 5.4 * s, turn(UP, 16 * wave(t, 1, .1) * s) @ turn(LEFT, -20 * s) @ m
        p, m = now['head']
        now['lid'] = blend(now['lid'], (p + m @ vec(0, 6.8, 2.6), m @ turn(LEFT, -28 - 6 * wave(t, 3))), s)
        now['t3'] = now['t3'][0] + UP * 1.6 * s, now['t3'][1]
        return now
    move('lifts', 3.2, lifts, 24)

    # It tests the wind: up, in, and a little down again. The rules turn all of it to and fro.
    def listens(t):
        draws = max(0, wave(t, 3)) ** .6
        return stands(**{**TALL, 'look_': 9 * wave(t), 'chest': (0, 20 + 1.6 * draws, -4.6), 'nod': -40 - 10 * draws, 'lid': .84 + .22 * draws})
    move('listens', 2.4, listens, 36, True)
    # It has seen somebody: all of it stands still and only the hollow follows, far ahead of it on its neck.
    AIMS = {**REST, 'hip': (0, 3.4, -15), 'chest': (0, 13, -4), 'pitch': -16, 'roll': 0, 'head': (0, 6.4, 13.6), 'nod': -10, 'lid': 1.2, 'l': (10, 2.4, 5), 'r': (-9.6, .2, 4), 'arch': 0}
    move('watches', 3, lambda t: stands(**{**AIMS, 'chest': (0, 13 + .25 * wave(t), -4), 'lid': 1.2 + .02 * wave(t, 6)}), 12, True)
    # It has heard something: it lays its hollow on the ground and listens there, with its back up.
    BOWS = {**REST, 'hip': (0, 14, -13), 'chest': (0, 9.4, -2), 'pitch': 34, 'roll': 0, 'head': (0, -1.6, 9.4), 'nod': 78, 'lid': .62, 'l': (14, 2.4, 6), 'r': (-13.4, .2, 7), 'arch': 5}
    move('hears', 3, lambda t: stands(**{**BOWS, 'look_': 5 * wave(t), 'arch': 5 + .3 * wave(t, 2)}), 12, True)
    # The trail is gone. It gets up even taller, and then nothing of it moves.
    LOST = {**TALL, 'chest': (0, 22.6, -5), 'nod': -58, 'lid': 1.1, 'l': (6.8, 9, 3.6), 'r': (-7, 8, 4.4), 'hip': (0, 3.4, -8)}
    move('seeks', 3.75, lambda t: stands(**keys(t, (0, LOW), (.13, {**LOST, 'chest': (0, 24, -5.4)}), (.18, LOST), (.42, {'look_': 0}), (.50, {'look_': 34, 'tilt': -8}), (.68, {}), (.76, {'look_': -30, 'tilt': 8}), (.92, {}), (1, {**TALL, 'look_': 0, 'tilt': 0, 'lid': .5, 'nod': 0}))), 60)
    # It gathers itself behind its arms, and the hollow stays where it was.
    BACK = {**LOW, 'hip': (0, 3, -19), 'chest': (0, 7.4, -9), 'pitch': -14, 'arch': 3.4, 'nod': -6, 'head': (0, -.6, 8), 'l': (12, 2.4, 1), 'r': (-12.4, .2, 1)}
    move('crouches', .42, lambda t: stands(**keys(t, (0, LOW), (.55, BACK), (1, {**BACK, 'chest': (0, 6.6, -10.6)}))), 10)
    FLY = {**LOW, 'hip': (0, 6, -17), 'chest': (0, 13, 0), 'pitch': -14, 'arch': 0, 'nod': -10, 'lid': 1.3, 'l': (11, 15, 13), 'r': (-12, 14, 12)}
    HIT = {**LOW, 'hip': (0, 5, -18), 'chest': (0, 7, 1), 'pitch': 14, 'nod': 14, 'l': (12, 2.4, 10), 'r': (-13, .2, 8), 'loose': .8}
    move('leaps', .26, lambda t: stands(**keys(t, (0, {**BACK, 'chest': (0, 6.6, -10.6)}), (.5, FLY), (1, HIT))), 10)
    # It fell on its own weight. All clods run into each other, and it has to push itself up again.
    move('pants', .7, lambda t: stands(**keys(t, (0, HIT), (.16, {**HIT, 'chest': (0, 5, 1), 'nod': 30, 'hip': (0, 3, -16), 'lid': .6, 'loose': 1.4}), (.45, {'chest': (0, 5.6, 0)}), (1, {**LOW, 'loose': 0, 'lid': .9}))), 14)
    # Fire: it holds the heavy arm before the hollow.
    move('keeps_away', 3, lambda t: stands(**{**REST, 'hip': (0, 3, -15), 'chest': (-1.6, 11 + .4 * wave(t), -5), 'pitch': -10, 'yaw': -14, 'nod': 16, 'lid': .36 + .04 * wave(t, 5), 'l': (3.6, 11 + .6 * wave(t, 1, .2), 14), 'r': (-12, .2, -1), 'fist': 60, 'l_out': (1, .6, 0)}), 16, True)

    # Up: the heavy arm comes out of the ground first and is put down. On it all the rest pulls itself up, and at last what lay around it follows.
    up = dict(l0=(.0, .5), l1=(.0, .42), l2=(.0, .34), t3=(.16, .72), t2=(.22, .80), neck=(.18, .75), head=(.20, .78), lid=(.24, .80), r0=(.34, .74), r1=(.38, .72), t1=(.32, .88), t0=(.42, .94), c0=(.52, .92), c1=(.48, .9), c2=(.40, .84), c3=(.6, 1))
    def gets_up(t, lying=first):
        s = stands(**keys(t, (0, {**REST, 'chest': (3, 5, 0), 'l': (11, 2.4, 7), 'nod': 50, 'pitch': 14}), (.40, {}), (.66, {'chest': (2, 12.6, -1), 'nod': 30, 'pitch': 0}), (.78, {}), (1, REST)))
        now = between(lying, s, t, up)
        lift = np.sin(np.pi * np.clip(t / .32, 0, 1)) * 6  # the arm on its way down onto the ground
        for name, much in (('l2', 1), ('l1', .8), ('l0', .3)):
            p, m = now[name]
            now[name] = p + UP * lift * much, m
        for name in ('c0', 'c1', 'c2', 'c3', 't0'):  # They are drawn up to it, and stay close to the ground until they have to leave it.
            begins, ends = up[name]
            k = np.clip((t - begins) / (ends - begins), 0, 1)
            p, m = now[name]
            now[name] = p + UP * 1.6 * np.sin(np.pi * k), m
        return now
    move('gets_up', 1.5, gets_up, 40)
    lying = ruin()
    move('gathers', 2.6, lambda t: gets_up(t, lying), 52)

    # Down: whatever held it together lets go. Each clod falls as things fall, those below give way last.
    start = stands(**LOW)
    order = dict(neck=.12, head=.10, lid=.02, l0=.10, l1=.18, l2=.26, r0=.16, r1=.24, t3=.14, t2=.2, t1=.26, t0=.3, c0=.04, c1=0, c2=.06, c3=.1)
    def falls(t):
        out = {}
        for name in BONES:
            a, c = start[name], lying[name]
            begins = order[name]
            k = np.clip((t - begins) / (.42 + .02 * a[0][1]), 0, 1)
            at, m = blend(a, c, k * k * .35 + k * .65)
            hop = np.clip((t - begins - .42 - .02 * a[0][1]) / .16, 0, 1)
            drop = a[0][1] + (c[0][1] - a[0][1]) * k * k + (1.8 if k < 1 else 0) * np.sin(np.pi * k) + 1.1 * np.sin(np.pi * hop) * (1 if name[0] != 't' else .4)
            out[name] = vec(at[0], drop, at[2]), m
        return out
    move('falls', 1.1, falls, 40)
    move('lies', 4, lambda t: lying, 1, True)


def with_grass(path, tufts):
    """Adds what grows on it to the file: for each tuft its bone, its place, which way is up there, half its width, its height, how many blades and its number."""
    data = path.read_bytes()
    long = struct.unpack_from('<I', data, 12)[0]
    doc, rest = json.loads(data[20:20 + long]), data[20 + long:]
    doc['extras'] = dict(grass=[[bone, *[round(float(v), 3) for v in (*at, *way, wide, high)], count, round(float(number), 3)] for bone, at, way, wide, high, count, number in tufts])
    text = json.dumps(doc, separators=(',', ':')).encode()
    text += b' ' * (-len(text) % 4)
    path.write_bytes(struct.pack('<4sII', b'glTF', 2, 20 + len(text) + len(rest)) + struct.pack('<I4s', len(text), b'JSON') + text + rest)


def sheets(b, folder, body):
    """Quick pictures as the game's camera sees it, painted from the back to the front."""
    tones, tufts, rest = np.array(COLOURS, float), b.tufts, np.array(list(b.r.at.values()))
    light = unit(vec(-.4, .75, .55))

    def seen(pose, way, black, large=5, size=(72, 60)):
        places, normal = look.bent_to(b.r, body, pose)
        view = turn(LEFT, look.STEEP) @ turn(UP, way)
        places[:, 1] = np.maximum(places[:, 1], 0)  # The ground hides the rest.
        p, n = places @ view.T, normal @ view.T
        on = lambda q: np.stack([(size[0] / 2 + q[..., 0]) * large, (size[1] * .68 - q[..., 1]) * large], axis=-1)
        faces = p[body[1]]
        facing = np.cross(faces[:, 2] - faces[:, 0], faces[:, 3] - faces[:, 1])[:, 2]
        lit = np.interp(n[body[1]].mean(axis=1) @ light, (-.1, 0, .45, .5), (.55, .74, .78, 1))
        todo = [(z, on(q), tuple((tones[c] * k).astype(int))) for z, q, k, c, f in zip(faces[..., 2].mean(axis=1), faces, lit, body[4][body[1][:, 0]], facing) if abs(f) > 1e-6]
        _, _, _, joint, world = pose
        for bone, at, w, wide, high, count, number in tufts:
            root, w = view @ (world[bone] @ (at - rest[bone]) + joint[bone]), world[bone] @ w
            if w[1] < .15:
                continue
            h = high * min(1, .3 + .8 * w[1]) * np.sin(np.radians(90 - look.STEEP)) * 1.4
            for k in range(count):
                x = (k - (count - 1) / 2) * wide / count * 2
                todo.append((root[2] + 1.5, on(root + np.array([(x - .5, 0, 0), (x + .5, 0, 0), (x * 1.3 + w[0], h * (.7 + .3 * ((k + number) % 1)), 0)])), (170, 154, 74)))
        out = Image.new('RGB', (size[0] * large, size[1] * large), (236, 232, 222))
        d = ImageDraw.Draw(out)
        for _, q, ink in sorted(todo, key=lambda one: one[0]):
            d.polygon([tuple(c) for c in q], (20, 20, 20) if black else ink)
        return np.array(out)
    find = {m['name']: m['poses'] for m in b.r.moves}
    at = lambda name, part: find[name][round(part * (len(find[name]) - 1))]
    states = [('sleeps', 0), ('lifts', .3), ('rests', 0), ('walks', .2), ('listens', .2), ('seeks', .3), ('watches', 0), ('hears', 0), ('stalks', .2), ('runs', .2), ('crouches', 1), ('leaps', .5), ('keeps_away', 0), ('lies', 0)]
    for black in (False, True):
        Image.fromarray(np.vstack([np.hstack([seen(at(*one), way, black) for one in half]) for way in (30, 110) for half in (states[:7], states[7:])])).save(folder / f'states{"-black" if black else ""}.png')
    for name, count in (('gets_up', 10), ('falls', 10), ('walks', 10), ('stalks', 10), ('runs', 10), ('seeks', 10), ('gathers', 10)):
        Image.fromarray(np.vstack([np.hstack([seen(at(name, i / (count - 1)), way, False, 4) for i in range(count)]) for way in (30, 100)])).save(folder / f'{name}.png')


if __name__ == '__main__':
    b = build()
    body = b.whole()
    b.r.body = lambda **_: body
    moves(b)
    write(b.r, MODELS / 'wolf.glb', 'wolf')
    with_grass(MODELS / 'wolf.glb', b.tufts)
    colour, shape = pictures(COLOURS)
    clay.png(MODELS / 'wolf-colour.png', colour)
    clay.png(MODELS / 'wolf-shape.png', shape)
    if len(sys.argv) > 1:
        folder = pathlib.Path(sys.argv[1])
        folder.mkdir(parents=True, exist_ok=True)
        sheets(b, folder, body)
