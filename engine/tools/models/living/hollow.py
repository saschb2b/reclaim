"""One of those that got up out of the heath: python hollow.py [LOOK_FOLDER]
Writes its body into game/models/living as the pack's, and the ring of torn earth that stays where it lay. LOOK_FOLDER gets a sheet of all that it does, seen by the game's camera.

It is a piece of the ground that is hollow. Turf is stretched between two rings: its torn rim, which stays on the ground and goes, and a lip, which opens, narrows, leans and closes.
The dark between them is the only strong contrast on it, and it points at whatever it has noticed: the grass side means calm, the dark side means you. Dry pale earth runs around both rings, so that one sees where it ends and, at night, where its hollow is.
On it stand tufts. They are not in the body: the engine draws them as a part of the meadow (view/living.h)."""
import itertools
import json
import pathlib
import struct
import sys

import numpy as np
from PIL import Image

import clay
import look
from rig import Rig, frame, pictures, quaternion, turn, unit, vec, write, AHEAD, LEFT, UP

MODELS = pathlib.Path(__file__).parents[4] / 'game/models/living'
# Three tones of earth, what is inside, turf, the ground of the heath, roots, then what lies ever deeper, turf in the light, an old root, dry torn earth, no light at all, and dust
PEAT, WET, DRY, INSIDE, SOD, EARTH, ROOT, BARK, DEEP, DEEPER, TURF, OLD_ROOT, PALE, PALER, VOID, DUST = range(16)
COLOURS = [(80, 58, 45), (60, 43, 36), (100, 74, 55), (17, 12, 13), (84, 72, 42), (66, 56, 43), (130, 101, 74), (104, 79, 58), (44, 31, 28), (29, 21, 21), (93, 79, 45), (76, 57, 45), (172, 164, 140), (190, 182, 156), (5, 4, 5), (134, 124, 101)]


# --- Hard pieces -----------------------------------------------------------------------------------------------------------------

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


def smooth(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


wave = lambda t, k=1, late=0.: np.sin(2 * np.pi * (k * t - late))


class Large(Body):
    """A body whose skin bends. Its pieces hang on more than one bone."""

    def __init__(self, seed, name='wolf'):
        super().__init__(seed)
        self.r.name = name
        self.moves = []

    def sheet(self, places, colours, much, closed=True):
        """`places`: (rows, columns, 3), whose rows go from the first edge to the last one. `colours`: one for each field."""
        rows, columns = places.shape[:2]
        flat = places.reshape(-1, 3)
        number = np.arange(rows * columns).reshape(rows, columns)
        after = np.roll(number, -1, axis=1) if closed else number[:, 1:]
        here = number if closed else number[:, :-1]
        quads = np.stack([here[:-1], after[:-1], after[1:], here[1:]], axis=-1).reshape(-1, 4)
        ways = np.zeros_like(flat)
        cross = np.cross(flat[quads[:, 2]] - flat[quads[:, 0]], flat[quads[:, 3]] - flat[quads[:, 1]])
        for k in range(4):
            np.add.at(ways, quads[:, k], cross)
        ways /= np.maximum(np.linalg.norm(ways, axis=1, keepdims=True), 1e-9)
        self.pieces.append((much.reshape(len(flat), -1), flat, quads, ways, np.asarray(colours).reshape(-1)))

    def whole(self):
        kept = self.pieces
        self.pieces = [(0, *piece[1:]) for piece in kept]
        places, quads, ways, _, colour = super().whole()
        much = np.vstack([np.tile(np.eye(len(self.r.bones))[one], (len(p), 1)) if np.ndim(one) == 0 else one for one, p, *_ in kept])
        # Corners that super() has added stand where the ones they come from stand.
        known = {tuple(p): i for i, p in enumerate(np.vstack([p for _, p, *_ in kept]).round(5))}
        more = [much[known[tuple(p)]] for p in places[len(much):].round(5)]
        return places, quads, ways, np.vstack([much, *more]) if more else much, colour

    def grow(self, bone, at, way, high, other=None, part=0.):
        """It hangs on `bone`, and to this part on the other one."""
        self.tufts.append((self.r.bones.index(bone), self.r.bones.index(other or bone), part, vec(*at), unit(vec(*way)), self.dice.uniform(1.8, 3.4), self.dice.uniform(*high), int(self.dice.integers(3, 6)), self.dice.uniform()))

    def tube(self, points, thick, colours, follows, sides=6):
        """A root along points that bends with the skin below which it runs."""
        for i, colour in enumerate(colours):
            p, q = vec(*points[i]), vec(*points[i + 1])
            f = unit(np.cross(q - p, UP if abs(unit(q - p) @ UP) < .8 else AHEAD))
            g = np.cross(unit(q - p), f)
            ring = [[p + (q - p) * s + (f * np.cos(w) + g * np.sin(w)) * (thick[i] * (1 - s) + thick[i + 1] * s) for w in np.arange(sides) * 2 * np.pi / sides] for s in (0, .5, 1)]
            self.sheet(np.array(ring), np.full((2, sides), colour), follows(np.array(ring)))

    def move(self, name, seconds, act, steps, loop=False, ahead=0):
        rest, count = np.array(list(self.r.at.values())), len(self.r.bones)

        def pose(places):
            joint, world = rest.copy(), np.array([np.eye(3)] * count)
            for one, (p, m) in places.items():
                i = self.r.bones.index(one)
                joint[i], world[i] = p, m
            return np.array([quaternion(m) for m in world]), joint.copy(), 1, joint, world
        self.r.move(name, seconds, [pose(act(i / steps)) for i in range(steps + 1)], loop, ahead)


def mixed(a, b, s):
    """Between two states, number by number."""
    return {k: np.array(a[k], float) * (1 - s) + np.array(b[k], float) * s for k in a}


def through(t, *all_):
    """From one state to the next. Each: (when, state)."""
    for (before, a), (when, b) in zip(all_, all_[1:]):
        if t <= when:
            return mixed(a, b, smooth((t - before) / max(when - before, 1e-6)))
    return mixed(all_[-1][1], all_[-1][1], 0)


def step(t, long, stance, high):
    """A part of the rim on its way: how far ahead it is, and how high. It is on the ground until `stance`."""
    t = np.asarray(t) % 1
    s = np.clip((t - stance) / (1 - stance), 0, 1)
    return long * stance * np.where(t < stance, .5 - t / stance, -.5 + smooth(s)), high * np.sin(np.pi * s) ** .8


# --- The hill: it is hollow, and as long as it is calm nobody sees that -------------------------------------------------------

AROUND, UPWARDS = 10, 4      # bones around it, and from its rim to its lip
WAYS = np.arange(AROUND) * 2 * np.pi / AROUND      # 0 is ahead, then to its left
# `wide`, `front`, `back`: how far its rim lies from its middle. `at`: where that is. `goes`: how far each part of the rim is ahead of its place and above it. `feels`: how far its rim is lifted ahead, behind, left and right.
RIM = dict(wide=11.4, front=9.6, back=11.4, at=(0, 0, 0), goes=np.zeros((AROUND, 2)), feels=(0, 0, 0, 0))
# `mouth`: the middle of its lip. `opens`: how wide and how high. `looks`: 0 is ahead, 90 is up. `turns`: to its left. `leans`: over to its side. `high`, `out`: how far the turf bulges upwards and outwards. `neck`: how straight it runs into the lip.
LIP = dict(mouth=(0, 9.4, 3), opens=(7, 7), looks=38., turns=0., leans=0., high=7., out=5., neck=5.)
torn = lambda a: 1 + .10 * np.sin(2 * a + .6) + .07 * np.sin(3 * a + 2.4) + .05 * np.sin(5 * a + 1)
frayed = lambda a: 1 + .07 * np.sin(2 * a + 2) + .06 * np.sin(3 * a + .4) + .05 * np.sin(5 * a + 3.4)


def turf(u, a, wide, front, back, at, goes, feels, mouth, opens, looks, turns, leans, high, out, neck):
    """Where the turf is. `u`: 0 at its rim and 1 at its lip. `a`: the way."""
    u, a = np.broadcast_arrays(np.asarray(u, float), np.asarray(a, float))
    ahead = np.cos(a)
    far = smooth(ahead * .5 + .5)
    away = np.stack([np.sin(a), 0 * a, ahead], axis=-1)
    k = (a / (2 * np.pi) * AROUND) % AROUND
    low = k.astype(int)
    part = smooth(k - low)[..., None]
    goes = np.asarray(goes, float)
    gone = goes[low] * (1 - part) + goes[(low + 1) % AROUND] * part
    rim = np.stack([np.sin(a) * wide, 0 * a, ahead * (front * far + back * (1 - far))], axis=-1) * torn(a)[..., None] + vec(*at)
    rim = rim + gone[..., :1] * AHEAD + gone[..., 1:] * UP
    e = np.radians(float(looks))
    m = turn(UP, float(turns))
    n, top = m @ vec(0, np.sin(e), np.cos(e)), m @ vec(0, np.cos(e), -np.sin(e))
    lean = turn(n, float(leans))
    top, side = lean @ top, lean @ m @ LEFT
    lip = vec(*mouth) + ((np.sin(a) * opens[0] * frayed(a))[..., None] * side - (ahead * opens[1] * frayed(a))[..., None] * top)
    long = np.clip(np.linalg.norm(lip - rim, axis=-1) / 14, .12, 1.5)[..., None]
    first, last = (away * out + UP * high) * 4 * long, n * neck * 4 * long
    s = u[..., None]
    return (2 * s ** 3 - 3 * s ** 2 + 1) * rim + (s ** 3 - 2 * s ** 2 + s) * first + (3 * s ** 2 - 2 * s ** 3) * lip + (s ** 3 - s ** 2) * last


def frames(u, a, state):
    """How the turf lies there: around it, from its rim to its lip, and outwards."""
    d = .02
    along = turf(u, a + d, **state) - turf(u, a - d, **state)
    up = turf(np.minimum(u + d, 1), a, **state) - turf(np.maximum(u - d, 0), a, **state)
    along, up = along / np.linalg.norm(along, axis=-1, keepdims=True), up / np.linalg.norm(up, axis=-1, keepdims=True)
    out = np.cross(along, up)
    out /= np.maximum(np.linalg.norm(out, axis=-1, keepdims=True), 1e-9)
    return np.stack([along, np.cross(along, out), out], axis=-1)


MOUND = 4.5   # so high the ground lies around it
# It lies in the ground, and its turf reaches over all of its place. Its lip is shut and tucked into the earth along its front.
ASLEEP = {**RIM, **LIP, **dict(wide=13.7, front=16.8, back=11.9, at=(0, MOUND - 4.4, 0), mouth=(0, MOUND - 4.6, 12), opens=(3.1, .4), looks=-97., high=8.2, out=1.2, neck=3.3)}


def hill():
    b = Large(23)
    BIND = {**RIM, **LIP}
    HIGH = np.arange(UPWARDS) / (UPWARDS - 1)
    for i, u in enumerate(HIGH):
        for k, a in enumerate(WAYS):
            b.bone(f't{i}_{k}', turf(u, a, **BIND))
    b.bone('floor', (0, 0, 0))
    names = b.r.bones
    first = names.index('t0_0')
    lies = frames(HIGH[1:, None], WAYS[None], BIND)

    def follows(u, a):
        """Three bones carry each place: the corners of the triangle in which it lies."""
        u, a = np.broadcast_arrays(np.asarray(u, float), np.asarray(a, float))
        x, y = np.clip(u, 0, 1) * (UPWARDS - 1), (a / (2 * np.pi) * AROUND) % AROUND
        i, k = np.minimum(x.astype(int), UPWARDS - 2), y.astype(int) % AROUND
        fu, fa = x - i, y - y.astype(int)
        near = fu + fa < 1
        much = np.zeros((*u.shape, len(names)))
        for di, dk, w in ((0, 0, np.where(near, 1 - fu - fa, 0)), (1, 1, np.where(near, 0, fu + fa - 1)), (1, 0, np.where(near, fu, 1 - fa)), (0, 1, np.where(near, fa, 1 - fu))):
            np.put_along_axis(much, (first + (i + di) * AROUND + (k + dk) % AROUND)[..., None], w[..., None], axis=-1)
        return much
    count = 48
    a = np.arange(count) * 2 * np.pi / count
    folds = .3 * np.sin(9 * a + 1) + .25 * np.sin(13 * a)
    rough = lambda many, least, most: np.interp(np.arange(count) * many / count, np.arange(many + 1), np.append(d := b.dice.uniform(least, most, many), d[0]))
    out_ = np.column_stack([np.sin(a), 0 * a, np.cos(a)])
    # Dry, torn earth all the way round. Where that ends it ends, and one sees where to strike and where it will come down.
    rows = np.array((0, .07, .2, .34, .48, .62, .76, .885, .945, 1))
    grid = np.broadcast_to(a, (len(rows), count))
    places = turf(rows[:, None], grid, **BIND)
    away = frames(rows[:, None], grid, BIND)[..., 2]
    shell = places + away * (folds * np.sin(np.pi * rows)[:, None])[..., None]
    wide = 3.2 + rough(16, -1.5, 1.4) + b.dice.uniform(-1.2, .8, count)
    skirt = np.stack([places[0] + out_ * wide[:, None] + UP * .05, places[0] + out_ * (wide * .82)[:, None] + UP * (.9 + rough(24, -.4, .6))[:, None], places[0] + out_ * (wide * .3)[:, None] + UP * 1.5])
    shell[0] = places[0] + UP * 1.7
    # And round its mouth: a thick, uneven edge that catches the moon.
    lump = rough(16, .2, 1.1)
    shell[-1] += (places[-1] - places[-2]) * (rough(24, -.55, .5) + b.dice.uniform(-.2, .2, count))[:, None]
    shell[-2] += away[-2] * lump[:, None]
    shell[-3] += away[-3] * (lump * .4)[:, None]
    fields = np.where(b.dice.uniform(size=(len(rows) + 2, count // 4)).repeat(4, axis=1) > .62, TURF, SOD)

    def pale(cracks=.14):
        """Lumps of two or three fields, and here and there a crack between them."""
        ends = np.cumsum(b.dice.integers(2, 5, count))
        lumps = b.dice.choice((PALE, PALER, DUST), count, p=(.5, .22, .28))[np.searchsorted(ends, np.arange(count), side='right')]
        lumps[ends[(ends < count) & (b.dice.uniform(size=count) < cracks * 2)]] = DRY
        return lumps
    fields[0], fields[1], fields[2] = np.where(b.dice.uniform(size=count) > .4, DUST, PEAT), pale(), pale()
    fields[-1], fields[-2] = pale(), pale()
    fields[3] = np.where(rough(12, 0, 1) > .55, DUST, fields[3])
    b.sheet(np.vstack([skirt, shell]), fields, np.vstack([follows(np.zeros((3, 1)), grid[:3]), follows(rows[:, None], grid)]))
    # Its inside, from the lip down to its floor. Above and behind there is no light at all, and a little of it falls on the lower side.
    inner = np.array((1, .94, .82, .64, .42, .2, .04))
    thick = np.array((0, 1.0, 1.6, 1.8, 1.8, 1.6, 1.4))
    grid = np.broadcast_to(a, (len(inner), count))
    wall = turf(inner[:, None], grid, **BIND) - frames(inner[:, None], grid, BIND)[..., 2] * thick[:, None, None]
    wall[0] = shell[-1]
    much = follows(inner[:, None], grid)
    ground = np.stack([np.column_stack([np.sin(a), .4 / max(r, .01) * r + 0 * a, np.cos(a)]) * vec(r, 1, r) for r in (5, .05)])
    lone = np.zeros((2, count, len(names)))
    lone[..., names.index('floor')] = 1
    lower, high = np.cos(a) > .35, np.cos(a) < -.2
    lit = lambda low, side, top: np.where(lower, low, np.where(high, top, side))
    b.sheet(np.vstack([wall, ground]), np.stack([lit(DUST, DRY, PEAT), lit(PEAT, WET, DEEPER), lit(WET, DEEPER, VOID), lit(WET, VOID, VOID), lit(DEEP, VOID, VOID), lit(DEEP, DEEPER, VOID), lit(DEEPER, DEEPER, VOID), lit(DEEPER, VOID, VOID)]), np.vstack([much, lone]))

    def vein(points, thick_, colours):
        """A root that runs in the wall. `points`: how high, which way, and how deep in."""
        u, w, deep = np.array(points, float).T
        line = turf(u, w, **BIND) - frames(u, w, BIND)[..., 2] * deep[:, None]
        for i, colour in enumerate(colours):
            p, q = line[i], line[i + 1]
            f = unit(np.cross(q - p, UP + .1 * AHEAD))
            g = np.cross(unit(q - p), f)
            ring = np.array([[p + (q - p) * s + (f * np.cos(v) + g * np.sin(v)) * (thick_[i] * (1 - s) + thick_[i + 1] * s) for v in np.arange(6) * np.pi / 3] for s in (0, 1)])
            hold = np.stack([np.tile(follows(u[j], w[j]), (6, 1)) for j in (i, i + 1)])
            b.sheet(ring, np.full((1, 6), colour), hold)
    for w, turns, big in ((2.2, .5, 1.1), (3.2, -.5, .8), (4.1, .6, 1.2), (1.2, -.4, .7), (5.2, .3, .7)):
        vein([(.12, w + turns, 2), (.45, w + turns * .5, 2.3), (.66, w, 2.3), (.8, w - turns * .3, 2.1)], np.array((.9, 1, .8, .3)) * big, (VOID, DEEPER, DEEP))
    # A few hang into it from its upper edge, each another way.
    for w, long, big, bow in ((2.35, 3.4, .3, .5), (2.8, 5.8, .42, -.4), (3.05, 2.2, .24, .3), (3.75, 4.6, .34, .6), (4.3, 2.8, .26, -.5)):
        k = int(round(w / (2 * np.pi) * AROUND)) % AROUND
        p, m = turf(1, w, **BIND), frames(np.array(1.), np.array(w), BIND)
        falls, side, deep = unit(vec(*BIND['mouth']) - p), m[:, 0], -m[:, 2]
        line = [p + deep * .6, p + (falls * .45 + side * bow * .1) * long + deep * .8, p + (falls * .8 + side * bow * .4) * long + deep * 1.2, p + (falls + side * bow * .25) * long + deep * .9]
        for (q, r), one, two, colour in zip(zip(line, line[1:]), (1, .8, .5), (.8, .5, .25), (BARK, BARK, WET)):
            b.root(f't3_{k}', q - b.r.at[f't3_{k}'], r - b.r.at[f't3_{k}'], one * big, two * big, colour, 4)

    def strand(w, long, big, bow, wavy=0.):
        k = int(round(w / (2 * np.pi) * AROUND)) % AROUND
        p, out, side = turf(0, w, **BIND), vec(np.sin(w), 0, np.cos(w)), vec(np.cos(w), 0, -np.sin(w))
        p = p + out * 1.6
        steps = 6 if long > 6 else 2
        line = [p - out * .8 + UP * .5] + [p + (out * s + side * (bow * s * s + wavy * np.sin(4 * s))) * long + UP * (.35 * (1 - s) + .05) for s in np.arange(1, steps + 1) / steps]
        for i in range(steps):
            b.root(f't0_{k}', line[i] - b.r.at[f't0_{k}'], line[i + 1] - b.r.at[f't0_{k}'], big * (1.1 - .8 * i / steps), big * (1.1 - .8 * (i + 1) / steps), WET if i == 0 else BARK, 4)
            if long > 6 and i in (2, 4):  # It forks, as a root does.
                on = line[i + 1]
                b.root(f't0_{k}', on - b.r.at[f't0_{k}'], on + (out * .22 + side * (.2 if i == 2 else -.16)) * long - b.r.at[f't0_{k}'], big * .5, big * .2, BARK, 4)
    # What it was torn out with: here a bunch, there a single one, and long places without any, so that they are no toes.
    for w, many, long in ((.55, 3, 2.6), (1.5, 1, 4.2), (2.15, 4, 3.4), (4.05, 2, 5.), (4.75, 3, 2.2), (5.75, 1, 3.)):
        for _ in range(many):
            strand(w + b.dice.uniform(-.2, .2), long * b.dice.uniform(.5, 1.2), b.dice.uniform(.26, .55), b.dice.uniform(-.9, .9))
    # Three long ones trail behind it. They say where it is heading.
    for w, long, big, bow, wavy in ((2.7, 6.5, .34, .5, .16), (3.05, 13.5, .5, .35, .2), (3.75, 9, .4, -.5, -.2)):
        strand(w, long, big, bow, wavy)
    # The meadow grows on it, as dense as around it, right up to the lip and over it, and hangs over its roots.
    for i in range(270):
        u, w = .13 + .77 * ((i + .5) * .754877 % 1), 2 * np.pi * ((i + .5) * .569840 % 1)
        w += .5 * np.sin(w)  # Its back is stretched most.
        if u > .70 and np.cos(w) > .1:
            continue  # There its bare edge is seen.
        low = int(u * (UPWARDS - 1))
        k = int(round(w / (2 * np.pi) * AROUND)) % AROUND
        p, out = turf(u, w, **BIND), frames(u, w, BIND)[..., 2]
        # Before its mouth it is short, or one would not see in.
        high_ = (2.2, 4) if u > .5 and np.cos(w) > .2 else (5, 8) if u < .2 else (3.4, 5.6) if u > .7 else (6.4, 11.5)
        b.grow(f't{low}_{k}', p - out * .3, out * .8 + UP * (1.1 if u < .3 else .6), high_, f't{low + 1}_{k}', u * (UPWARDS - 1) - low)
    # And where it comes out of its mound when it sleeps, so that no seam shows there.
    for w in (np.arange(72) + .5) * 2 * np.pi / 72:
        up = np.linspace(0, .7, 71)
        u = up[np.argmax(turf(up, w, **ASLEEP)[:, 1] > MOUND + .1)]
        low = int(u * (UPWARDS - 1))
        k = int(round(w / (2 * np.pi) * AROUND)) % AROUND
        if u > .02:
            b.grow(f't{low}_{k}', turf(u, w, **BIND) + frames(u, w, BIND)[..., 2] * .8, frames(u, w, BIND)[..., 2] * .5 + UP, (3.6, 6) if np.cos(w) > .2 else (5, 8), f't{low + 1}_{k}', u * (UPWARDS - 1) - low)

    def stands(**s):
        out = {'floor': (vec(*s['at']) + AHEAD * (float(s['front']) - float(s['back'])) * .3 + UP * .1, np.diag((1., 1., 1.)))}
        now = turf(HIGH[:, None], WAYS[None], **s)
        turned = frames(HIGH[1:, None], WAYS[None], s) @ np.swapaxes(lies, -1, -2)
        feels = np.array(s['feels'], float)
        for k, w in enumerate(WAYS):
            c, d = np.cos(w), np.sin(w)
            lift = feels[0] * max(c, 0) ** 2 + feels[1] * max(-c, 0) ** 2 + feels[2] * max(d, 0) ** 2 + feels[3] * max(-d, 0) ** 2
            out[f't0_{k}'] = now[0, k], turn(vec(c, 0, -d), -lift - 5 * float(s['goes'][k][1]))
            for i in range(1, UPWARDS):
                out[f't{i}_{k}'] = now[i, k], turned[i - 1, k]
        return out
    say = lambda s: stands(**s)
    state = lambda base=BIND, **more: {**base, **more}

    def soft(act, late=.05, loop=True):
        """The turf follows its rim a little later."""
        def at(t):
            now, was = act(t), act((t - late) % 1 if loop else t - late * np.sin(np.pi * t))
            return say({**now, **{k: was[k] for k in LIP}})
        return at
    FULL = state(ASLEEP, high=9.5, out=1.7)
    # Awake and calm: a gap, as a door that is not shut
    REST = state(wide=11.6, front=10.4, back=11.6, mouth=(0, 4.8, 8), opens=(7, 3.6), looks=34., high=8.8, out=4.6, neck=4.)
    STAND = state(REST, mouth=(0, 5.8, 7.6), opens=(7, 3.8), looks=34., high=9.)
    HUNT = state(mouth=(0, 9.6, 4.6), opens=(7.6, 6.6), looks=36., high=7.4)
    # It has smelled her: long and low, and its lip is a slit close above the ground.
    SMELLS = state(wide=9.4, front=15.4, back=13.4, mouth=(0, 3.9, 18.4), opens=(5.2, 3.7), looks=44., high=4.8, out=3.4, neck=5., feels=(8, 0, 0, 0))
    # It has seen her: all of it is one opening.
    SEEN = state(wide=11, front=8.4, back=10, mouth=(0, 11.4, 4.4), opens=(11.2, 10), looks=30., high=5, out=6, neck=4.)
    # It has heard her: it stands across, its lip is an ear on its side, and the roots on that side are up.
    HEARS = state(wide=15.4, front=7, back=8, mouth=(-6, 9, 3.4), opens=(4.6, 7.4), looks=26., leans=-16., high=6.6, out=4., feels=(34, 0, 8, 8))

    # In, out, and then a while nothing. Its lip stays shut: only who stands close and looks for a while sees that it breathes.
    b.move('sleeps', 6.4, lambda t: say(mixed(ASLEEP, FULL, smooth(np.interp(t, (0, .36, .78, 1), (0, 1, 0, 0))))), 32, True)

    def snores(t):
        """One of them does. It draws in all the air there is, holds it, and lets it go through a lip that flaps."""
        full = smooth(np.interp(t, (0, .05, .36, .42, .78, 1), (0, .0, 1, 1, 0, 0)))
        shakes, flaps = np.interp(t, (.1, .3, .37), (0, 1, 0)), np.interp(t, (.42, .45, .66, .78), (0, 1, .7, 0))
        now = mixed(ASLEEP, state(ASLEEP, at=(0, MOUND - 3.6, 0), high=13., out=2.4), full)
        now['high'] = now['high'] + .5 * shakes * wave(t, 40)
        # Its lip lifts by a hand's width and falls again.
        up = flaps * (.5 + .5 * wave(t, 34))
        now['mouth'], now['opens'], now['looks'] = now['mouth'] + vec(0, 4 * up, .8 * up), now['opens'] + np.array((2.4, .5)) * up, now['looks'] + 45 * up
        return say(now)
    b.move('snores', 6.4, snores, 192, True)

    def swell(base, much, t):
        return {**base, 'high': base['high'] + .8 * much * wave(t), 'mouth': np.array(base['mouth'], float) + (0, .35 * much * wave(t), 0), 'opens': np.array(base['opens'], float) * (1 + .05 * much * wave(t, 1, .1))}
    b.move('rests', 4.6, lambda t: say(swell(REST, 1, t)), 16, True)
    b.move('stands', 4.6, lambda t: say(swell(STAND, 1, t)), 16, True)
    b.move('drinks', 2.4, lambda t: say(swell(state(REST, front=12, mouth=(0, 1.6, 13), opens=(6, 1.6), looks=-10.), 1, t)), 12, True)

    def goes(base, long, steps, stance, high, heave, sway):
        """Its rim goes in waves from behind to the front, one side and then the other, and the turf follows."""
        def at(t):
            now = {k: np.array(v, float) for k, v in base.items()}
            late = .5 * (np.sin(WAYS) > .05) + .22 * np.cos(WAYS) + .05 * np.sin(3 * WAYS)
            z, y = step(steps * t - late, long / steps, stance, high)
            now['goes'] = np.column_stack([z, y])
            now['mouth'] = now['mouth'] + vec(sway * wave(t, steps, .1), heave * wave(t, 2 * steps, .1), heave * wave(t, 2 * steps, .3))
            now['leans'] = now['leans'] + 3 * sway * wave(t, steps, .15)
            now['high'] = now['high'] + heave * wave(t, 2 * steps, .2)
            now['opens'] = now['opens'] * (1 + .04 * wave(t, 2 * steps, .2))
            return now
        return soft(at, .06 / steps)

    def runs(base, long, much=1.):
        """It draws itself together and throws itself ahead, long and then short, as a wave does."""
        def at(t):
            now = {k: np.array(v, float) for k, v in base.items()}
            late = .20 * np.cos(WAYS) + .04 * np.sin(3 * WAYS)
            z, y = step(t - late, long, .28, 4.4 * much)
            now['goes'] = np.column_stack([z, y])
            now['mouth'] = now['mouth'] + vec(0, 1.8 * wave(t, 1, .12), 4.6 * wave(t, 1, .02)) * much
            now['looks'] = now['looks'] + 9 * wave(t, 1, .2)
            now['high'] = now['high'] + 1.6 * wave(t, 1, .35)
            now['opens'] = now['opens'] * (1 + .07 * wave(t, 1, .1))
            return now
        return soft(at, .05)
    b.move('walks', 1, goes(STAND, 28, 2, .56, 2.2, .35, .7), 32, True, 28)
    b.move('stalks', 1, goes(state(HUNT, mouth=(0, 7.6, 7), opens=(7.4, 5.2), looks=32.), 28, 2, .56, 2, .3, .5), 32, True, 28)
    b.move('runs', .5, runs(HUNT, 56), 24, True, 56)
    b.move('flees', .4, runs(state(STAND, mouth=(0, 4.4, 9)), 50), 20, True, 50)
    b.move('waits', 2.6, lambda t: say(swell(HUNT, 1.2, t)), 12, True)
    LIFTED = .24   # of getting up. figures.cpp goes on from there after `lifts`
    LIFT = state(ASLEEP, wide=12.6, front=11.4, back=12, at=(0, MOUND - 3.4, 0), mouth=(0, MOUND + 2.2, 8.4), opens=(7, 3.2), looks=20., high=6.4, out=2., neck=3.)
    HEAVES = state(ASLEEP, at=(0, MOUND - 3, 0), high=9.6)   # The ground cracks around it, before one sees what is there.
    b.move('lifts', 3.2, lambda t: say({**through(t, (0, ASLEEP), (.045, HEAVES), (.12, LIFT)), 'turns': 24 * wave(t, 1.2, .1) * smooth((t - .045) / .075)}), 64)

    def listens(t):
        """Its tip goes slowly over the ground, to one side and to the other, into the wind. Then it has her, and nothing of it moves any more."""
        way = float(np.interp(t * 6, (0, .5, 1.12, 1.6, 5.7, 6), (0, 1, -1, 0, 0, 0)))
        way = np.sign(way) * smooth(abs(way))
        draws = (.5 + .5 * wave(t, 18)) * np.interp(t * 6, (0, 1.4, 1.7), (1, 1, 0))
        s = {**SMELLS, 'mouth': np.array(SMELLS['mouth'], float) + vec(11 * way, .5 * draws, -1.6 * abs(way)), 'turns': 32 * way, 'opens': np.array(SMELLS['opens']) * (1 - .1 * draws, 1 + .12 * draws)}
        return say({**s, 'high': SMELLS['high'] + .8 * draws})
    b.move('listens', 6, listens, 72, True)
    b.move('watches', 3, lambda t: say(swell(SEEN, .3, t)), 12, True)
    b.move('hears', 3, lambda t: say(swell(HEARS, .12, t)), 8, True)
    # It has lost her: as wide as for one whom it sees, and it turns to one side and to the other.
    LOST = state(SEEN, opens=(9, 8), looks=36.)
    looks = lambda way: {**LOST, 'turns': 44 * way, 'leans': -8 * way, 'mouth': (3.4 * way, 11, 3.4)}
    b.move('seeks', 3.75, lambda t: say(through(t, (0, HUNT), (.14, LOST), (.36, LOST), (.46, looks(1)), (.64, looks(1)), (.76, looks(-1)), (.9, looks(-1)), (1, STAND))), 60)
    CROUCH = state(wide=12.6, front=8, back=10, mouth=(0, 8.6, -2.6), opens=(8.4, 6.4), looks=58., high=4.4, out=8.)
    # It breaks over her like a wave, and its lip comes down ahead of her.
    HIGHEST = state(wide=10, front=10, back=8, at=(0, 1.4, 3), mouth=(0, 14.6, 11), opens=(11.4, 9), looks=8., high=9., out=1., neck=5.)
    DOWN = state(wide=12.4, front=7, back=11, at=(0, 0, 1), mouth=(0, 1.6, 9.6), opens=(11, 4), looks=-40., high=4.2, out=4., neck=2.)
    b.move('crouches', .42, lambda t: say(through(t, (0, HUNT), (.75, CROUCH), (1, CROUCH))), 10)
    b.move('leaps', .26, lambda t: say(through(t, (0, CROUCH), (.55, HIGHEST), (1, DOWN))), 12)
    # Spent it lies flat, so that she is not behind it.
    FLAT = state(wide=13, front=9.6, back=12, mouth=(0, 3, 6.6), opens=(8, 2.8), looks=20., high=4.6, out=4.6, neck=3.)
    b.move('pants', .7, lambda t: say(through(t, (0, DOWN), (.25, FLAT), (.4, {**FLAT, 'high': 5.8}), (.55, FLAT), (1, HUNT))), 20)
    # Its mouth is at her and its back low behind that, so that one sees who is bitten. It snaps shut and lets go.
    BITE = state(wide=12, front=9, back=13, mouth=(0, 5.6, 12.4), opens=(9.6, 7), looks=14., high=4.8, out=6., neck=2.4)
    SHUT = state(BITE, mouth=(0, 3.6, 14), opens=(9.8, 1.8), looks=-6., high=6.4)
    b.move('bites', .75, lambda t: say(through(t, (0, BITE), (.14, SHUT), (.34, SHUT), (.6, FLAT), (1, HUNT))), 24)
    b.move('keeps_away', 3, lambda t: say(swell(state(REST, wide=12.6, front=8, back=13, mouth=(0, 2.8 + .3 * wave(t, 5), 5), looks=10., high=7.), .8, t)), 24, True)

    def gets_up(t, lying=ASLEEP):
        """The lip first, so that one sees at once that it is dark below. Then the ground around it lets go."""
        rises = {**LIFT, 'at': (0, 0, 0), 'mouth': (0, 7.4, 7), 'opens': (7.4, 4.6), 'looks': 26., 'high': 8.4}
        return through(t, (0, lying), (LIFTED, LIFT if lying is ASLEEP else {**lying, 'opens': (9, 7), 'mouth': (0, 4.4, 3)}), (.56, rises), (.76, {**STAND, 'high': 11.}), (1, REST))
    b.move('gets_up', 1.5, soft(gets_up, .04, False), 45)
    # It is no hollow any more: its roof has come down into it. A low patch of broken turf is left, with a slit where its lip was, and of its torn rim only single pieces look out of the ground.
    FALLEN = state(wide=14.8, front=14.4, back=14.8, at=(0, -1.9, 0), goes=np.array(((0, .3), (0, -.6), (0, 1.5), (0, .2), (0, -.4), (0, -1), (0, 1.2), (0, .1), (0, -.8), (0, .9))),
                   mouth=(1.5, .2, -1.5), opens=(6, 1.4), looks=90., turns=25., high=4.6, out=.5, neck=-2.)
    b.move('falls', 1.1, soft(lambda t: through(t, (0, HUNT), (.2, {**HUNT, 'mouth': (0, 11, 2), 'high': 8.4}), (.62, {**FALLEN, 'mouth': (1, 1.6, -1), 'opens': (7, 3), 'out': 2.}), (.74, {**FALLEN, 'mouth': (1.5, -.4, -1.5)}), (1, FALLEN)), .05, False), 40)
    b.move('lies', 4, lambda t: say(FALLEN), 1, True)
    b.move('gathers', 2.6, soft(lambda t: gets_up(t, FALLEN), .04, False), 52)
    return b


def bed():
    """The ground around it. As long as it sleeps that is a mound with a flat top, in which it lies. So it is a hill.
    When it wakes a crack runs round it, from its lip to both sides. The mound sinks, and then
    its place stays torn: a ring of bare earth, dark and damp inside, and the ends of the roots that did not come with it."""
    b = Large(41, 'bed')
    count, BANK, CRACK, TORN = 48, 0, 1, 2
    a = np.arange(count) * 2 * np.pi / count
    away = lambda w: np.stack([np.sin(w), 0 * w, np.cos(w)], axis=-1)
    # How far the sleeper comes out of the ground on each side of its middle
    skin = turf(*np.meshgrid(np.linspace(0, 1, 160), np.linspace(0, 2 * np.pi, 360), indexing='ij'), **ASLEEP).reshape(-1, 3)
    skin = skin[skin[:, 1] > MOUND]
    sides, reach = np.arctan2(skin[:, 0], skin[:, 2]), np.hypot(skin[:, 0], skin[:, 2])
    edge = np.array([reach[np.abs(np.remainder(sides - w + np.pi, 2 * np.pi) - np.pi) < .1].max() for w in np.arange(72) * 2 * np.pi / 72])
    rim = lambda w: np.interp(w, np.arange(73) * 2 * np.pi / 72, np.append(edge, edge[0]))
    # Three rings as the hill has four, so that they follow a slope and its own outline as its rim does (figures.cpp).
    # What grows beside the crack has bones of its own.
    for name in 'bank', 'crack', 'torn', 'grass':
        for k, w in enumerate(WAYS):
            b.bone(f'{name}{k}', away(w) * rim(w) + UP * (0 if name == 'torn' else MOUND))
    first = b.r.bones.index('bank0')

    def on(ring, w):
        k = np.asarray(w) / (2 * np.pi) * AROUND % AROUND
        low, much = k.astype(int), np.zeros((*np.shape(w), len(b.r.bones)))
        np.put_along_axis(much, (first + ring * AROUND + low % AROUND)[..., None], (1 - k + low)[..., None], axis=-1)
        np.put_along_axis(much, (first + ring * AROUND + (low + 1) % AROUND)[..., None], (k - low)[..., None], axis=-1)
        return much
    ends = np.cumsum(b.dice.integers(2, 6, count))
    lumps = lambda tones: b.dice.choice(tones, count)[np.searchsorted(ends, np.arange(count), side='right')]
    uneven = lambda rows, much: b.dice.uniform(-1, 1, (rows, count)) * np.array(much)[:, None]
    ring = lambda far, high, fields, which: b.sheet(away(a)[None] * far[..., None] + UP * np.maximum(high, 0)[..., None], np.stack(fields), np.broadcast_to(on(which, a), (len(far), count, len(b.r.bones))))
    # A mound with a flat top, on which the meadow grows as on the sleeper. Its outer edge is bare earth.
    foot = lambda w: np.hypot(25 * np.sin(w), 22 * np.cos(w)) * (1 + .06 * np.sin(2 * w + 1.4) + .05 * np.sin(5 * w) + .025 * np.sin(11 * w + 2))
    slope = lambda s: MOUND * np.sin(np.pi / 2 * np.clip(s, 0, 1)) ** 1.3
    parts = np.array((0, .12, .3, .5, .75, 1))
    outer = rim(a) + (foot(a) - rim(a)) * (1 - parts[:, None]) + uneven(6, (.6, .5, .4, .4, .3, .2))
    grass = lambda: np.where(b.dice.uniform(size=count // 4).repeat(4) > .62, TURF, SOD)
    ring(np.vstack([outer, rim(a) - 2.5, rim(a) * .3]), np.vstack([np.broadcast_to(slope(parts)[:, None], (6, count)) + uneven(6, (0, .1, .2, .2, .2, .1)), 0 * a + MOUND - .3, 0 * a + MOUND - 1.2]),
         [lumps((EARTH, EARTH, PEAT)), *[grass() for _ in range(4)], lumps((EARTH, PEAT)), lumps((WET, PEAT))], BANK)
    # The crack is a black seam with teeth, here wide and there narrow.
    along, wide = rim(a) + 1.5 + uneven(1, (.6,))[0], 1.1 + .9 * b.dice.uniform(0, 1, count)
    ring(np.stack([along + wide, along, along - wide]), MOUND - 1 + np.stack([0 * a, 0 * a + 2, 0 * a]), [np.full(count, VOID)] * 2, CRACK)
    ring(np.array((14.6, 13.6, 12.2, 10.6, 8, 4.4, .05))[:, None] * (rim(a) / 12)[None] + uneven(7, (1.1, .7, .6, .6, .5, .3, 0)), np.array((0, .8, 1.1, .3, .15, .1, .1))[:, None] * (1 + .5 * uneven(7, [1] * 7)),
         [lumps((DUST, PALE, DRY)), lumps((PALE, PALE, PALER, DUST)), lumps((DUST, DRY)), lumps((DRY, PEAT)), lumps((PEAT, PEAT, WET)), lumps((WET, PEAT))], TORN)
    for i in range(300):
        s, w = .02 + .98 * ((i + .5) * .754877 % 1), 2 * np.pi * ((i + .5) * .569840 % 1)
        out = rim(w) + (foot(w) - rim(w)) * (1 - s)
        b.grow(f'{"grass" if s > .45 else "bank"}{int(round(w / (2 * np.pi) * AROUND)) % AROUND}', away(w) * out + UP * (slope(s) - .3), away(w) * .5 + UP, (3, 5) if s < .15 or s > .75 and np.cos(w) > .3 else (4, 7) if s < .45 and np.cos(w) > 0 else (6, 11))
    # Its lip lies below the top of the mound, and there the grass goes on.
    for i in range(44):
        s, w = 1 - .62 * ((i + .5) * .754877 % 1), 1.3 * (2 * ((i + .5) * .569840 % 1) - 1)
        b.grow(f'grass{int(round(w / (2 * np.pi) * AROUND)) % AROUND}', away(w) * rim(w % (2 * np.pi)) * s + UP * (MOUND - .6), away(w) * .4 + UP, (3, 5))
    bone = lambda w: f'torn{int(round(w / (2 * np.pi) * AROUND)) % AROUND}'

    def root(w, points, thick):
        for p, q, one, two in zip(points, points[1:], thick, thick[1:]):
            b.root(bone(w), p - b.r.at[bone(w)], q - b.r.at[bone(w)], one, two, BARK, 4)
    for w, r, long, big in ((.4, 9, 5, .5), (1.3, 10, 3.4, .35), (2.3, 8, 6, .55), (3.4, 10.5, 4, .4), (4.3, 9, 5.4, .45), (5.4, 10, 3, .35)):
        way, side = vec(np.sin(w), 0, np.cos(w)), vec(np.cos(w), 0, -np.sin(w))
        root(w, (way * r + UP * .4, way * (r - long * .5) + side * long * .3 + UP * .5, way * (r - long) + side * long * .1 + UP * .3), (big, big * .8, big * .3))
    for i in range(16):  # crumbs around it
        w, r = i * 2.4 % (2 * np.pi), b.dice.uniform(12.6, 16.5)
        size = b.dice.uniform(.45, 1.1)
        b.put(bone(w), [*np.eye(3), *-np.eye(3), unit(vec(1, 1, 1)), unit(vec(-1, 1, -1))], np.array((1, .7, .9, 1, .5, .9, 1, 1)) * size, [DRY if i % 3 else ROOT] * 8, vec(np.sin(w) * r, .3, np.cos(w) * r) - b.r.at[bone(w)], turn(UP, 50 * i), size * .3)

    def opens(t):
        """`t`: 1 is after 1.2 seconds. The crack is all the way round after a quarter of that."""
        out = {}
        for k, w in enumerate(WAYS):
            late = .16 * (1 - abs(np.pi - w) / np.pi)  # From its lip, which is ahead, it takes so long to come round to its back.
            crack, torn = smooth((t - late) / .09), smooth((t - .3 - late) / .5)
            # The mound is pushed apart, and what opens between it and the sleeper is black.
            # And the grass beside that falls over to the outside, or one would not see it.
            falls = turn(np.cross(UP, away(w)), 72 * crack)
            for name, up, apart, how in ('bank', -.5 * crack - 2.7 * torn, 2.4 * crack, np.eye(3)), ('crack', -2 * (1 - crack) - MOUND * torn, 0, np.eye(3)), ('torn', -2.2 * (1 - torn), 0, np.eye(3)), ('grass', -.5 * crack - 2.7 * torn, 2.8 * crack, falls):
                out[f'{name}{k}'] = b.r.at[f'{name}{k}'] + UP * up + away(w) * apart, how
        return out
    b.move('opens', 1.2, opens, 24)
    return b


def with_grass(path, tufts):
    """Adds what grows on it to the file: for each tuft its bone, its place, which way is up there, half its width, its height, how many blades, its number, and the other bone and how much it follows that one."""
    data = path.read_bytes()
    long = struct.unpack_from('<I', data, 12)[0]
    doc, rest = json.loads(data[20:20 + long]), data[20 + long:]
    doc['extras'] = dict(grass=[[bone, *[round(float(v), 3) for v in (*at, *way, wide, high)], count, round(float(number), 3), other, round(float(part), 3)] for bone, other, part, at, way, wide, high, count, number in tufts])
    text = json.dumps(doc, separators=(',', ':')).encode()
    text += b' ' * (-len(text) % 4)
    path.write_bytes(struct.pack('<4sII', b'glTF', 2, 20 + len(text) + len(rest)) + struct.pack('<I4s', len(text), b'JSON') + text + rest)


STATES = [('sleeps', 0), ('sleeps', .34), ('lifts', .3), ('rests', 0), ('walks', .3), ('listens', .2), ('watches', 0), ('hears', 0), ('stalks', .2), ('runs', .1), ('runs', .5), ('crouches', 1), ('leaps', .5), ('leaps', 1), ('lies', 0)]


def sheet(b, body, path):
    """All of its states from four sides, and once in black. Without what grows on it."""
    find = {m['name']: m['poses'] for m in b.r.moves}

    def seen(what, part, way, black):
        places, normal = look.bent_to(b.r, body, find[what][round(part * (len(find[what]) - 1))])
        places[:, 1] = np.maximum(places[:, 1], 0)  # The ground hides the rest.
        return look.picture(places, body[1], normal, body[4], way, 4, (56, 56), .68, black=black, palette=np.array(COLOURS, float))
    Image.fromarray(np.vstack([np.hstack([seen(*one, way, black) for one in STATES]) for way, black in ((20, False), (110, False), (200, False), (290, False), (110, True))])).save(path)


if __name__ == '__main__':
    for name, b in (('wolf', hill()), ('bed', bed())):
        body = b.whole()
        b.r.body = lambda **_: body
        write(b.r, MODELS / f'{name}.glb', name)
        if b.tufts:
            with_grass(MODELS / f'{name}.glb', b.tufts)
        for one, picture in zip(('colour', 'shape'), pictures(COLOURS)):
            clay.png(MODELS / f'{name}-{one}.png', picture)
        if name == 'wolf' and len(sys.argv) > 1:
            folder = pathlib.Path(sys.argv[1])
            folder.mkdir(parents=True, exist_ok=True)
            sheet(b, body, folder / 'hill.png')
