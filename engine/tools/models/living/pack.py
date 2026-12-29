"""A rough body for the pack: python pack.py FOLDER [--sheet]
It goes into FOLDER/hill as the pack's. RECLAIM_FILES=FOLDER/hill shot … then shows it in the game. With --sheet FOLDER/hill.png has all that it does, seen by the game's camera.

A piece of the ground that is hollow. Turf is stretched between two rings: its torn rim, which stays on the ground and goes, and a lip, which opens, narrows, leans and closes.
The dark between them is the only strong contrast on it, and it points at whatever it has noticed. Everything else is meadow, up to the lip."""
import pathlib
import shutil
import sys

import numpy as np
from PIL import Image

import clay
import look
from hollow import Body, smooth, with_grass
from rig import Rig, pictures, quaternion, turn, unit, vec, write, AHEAD, LEFT, UP

MODELS = pathlib.Path(__file__).parents[4] / 'game/models'
# As hollow.py has the first eight, for its roots and clods. Then what lies ever deeper, and turf in the light
PEAT, WET, DRY, INSIDE, SOD, EDGE, ROOT, BARK, DEEP, DEEPER, TURF, OLD_ROOT = range(12)
COLOURS = [(80, 58, 45), (60, 43, 36), (100, 74, 55), (17, 12, 13), (88, 84, 40), (92, 70, 43), (130, 101, 74), (104, 79, 58), (44, 31, 28), (29, 21, 21), (100, 94, 44), (76, 57, 45)]
wave = lambda t, k=1, late=0.: np.sin(2 * np.pi * (k * t - late))


class Large(Body):
    """A body whose skin bends. Its pieces hang on more than one bone."""

    def __init__(self, seed):
        super().__init__(seed)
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

    def grow(self, bone, at, way, high):
        self.tufts.append((self.r.bones.index(bone), vec(*at), unit(vec(*way)), self.dice.uniform(1.8, 3.4), self.dice.uniform(*high), int(self.dice.integers(3, 6)), self.dice.uniform()))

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
    count = 40
    a = np.arange(count) * 2 * np.pi / count
    folds = .3 * np.sin(9 * a + 1) + .25 * np.sin(13 * a)
    rows = np.array((0, .1, .22, .36, .5, .64, .78, .9, 1))
    grid = np.broadcast_to(a, (len(rows), count))
    places = turf(rows[:, None], grid, **BIND)
    away = frames(rows[:, None], grid, BIND)[..., 2]
    ragged = b.dice.uniform(-.7, .5, count)
    shell = places + away * (folds * np.sin(np.pi * rows)[:, None])[..., None]
    shell[0] += np.column_stack([np.sin(a), -.3 + 0 * a, np.cos(a)]) * (.6 + ragged)[:, None]
    shell[-1] += (places[-1] - places[-2]) * (ragged * .22)[:, None]
    fields = np.where(b.dice.uniform(size=(len(rows) - 1, count // 4)).repeat(4, axis=1) > .62, TURF, SOD)
    fields[0] = np.where(b.dice.uniform(size=count // 2).repeat(2) > .5, PEAT, DRY)
    b.sheet(shell, fields, follows(rows[:, None], grid))
    # Its inside, from the lip down to its floor: darker with every step.
    inner = np.array((1, .93, .8, .62, .42, .2, .04))
    thick = np.array((0, 1.1, 1.6, 1.8, 1.8, 1.6, 1.4))
    grid = np.broadcast_to(a, (len(inner), count))
    wall = turf(inner[:, None], grid, **BIND) - frames(inner[:, None], grid, BIND)[..., 2] * thick[:, None, None]
    wall[0] = shell[-1]
    much = follows(inner[:, None], grid)
    ground = np.stack([np.column_stack([np.sin(a), .4 / max(r, .01) * r + 0 * a, np.cos(a)]) * vec(r, 1, r) for r in (5, .05)])
    lone = np.zeros((2, count, len(names)))
    lone[..., names.index('floor')] = 1
    b.sheet(np.vstack([wall, ground]), np.stack([np.full(count, c) for c in (WET, DEEP, DEEPER, INSIDE, INSIDE, INSIDE, INSIDE, INSIDE)]), np.vstack([much, lone]))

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
        vein([(.12, w + turns, 2), (.45, w + turns * .5, 2.3), (.66, w, 2.3), (.8, w - turns * .3, 2.1)], np.array((.9, 1, .8, .3)) * big, (DEEPER, DEEP, OLD_ROOT))
    # A hem of roots, no two of them alike. Ahead they are short, and behind it drags the long ones along, so they are no legs.
    for i in range(52):
        w = i * 2.39996 + b.dice.uniform(-.3, .3)
        behind = .5 - .5 * np.cos(w)
        long, big = b.dice.uniform(1.4, 2.8) + 5.5 * behind ** 3 * b.dice.uniform() ** 2, b.dice.choice((.3, .42, .7), p=(.5, .35, .15))
        bow = b.dice.uniform(-.8, .8)
        k = int(round(w / (2 * np.pi) * AROUND)) % AROUND
        p = turf(0, w, **BIND)
        out, side = vec(np.sin(w), 0, np.cos(w)), vec(np.cos(w), 0, -np.sin(w))
        line = [p - out * 1.6 + UP * .8, p + (out * .5 + side * bow * .15) * long + UP * .3, p + (out + side * bow * .7) * long + UP * .05]
        for (q, r), one, two, colour in zip(zip(line, line[1:]), (1.1, .8), (.8, .3), (WET, BARK)):
            b.root(f't0_{k}', q - b.r.at[f't0_{k}'], r - b.r.at[f't0_{k}'], one * big, two * big, colour, 4)
    # The meadow grows on it, as dense as around it, right up to the lip and over it, and hangs over its roots.
    for i in range(230):
        u, w = .02 + .95 * ((i + .5) * .754877 % 1), 2 * np.pi * ((i + .5) * .569840 % 1)
        w += .5 * np.sin(w)  # Its back is stretched most.
        near = np.argmin(np.abs(HIGH - u))
        k = int(round(w / (2 * np.pi) * AROUND)) % AROUND
        p, out = turf(u, w, **BIND), frames(u, w, BIND)[..., 2]
        b.grow(f't{near}_{k}', p - out * .3, out * .8 + UP * (1.1 if u < .3 else .6), (5, 8) if u < .15 else ((2.4, 4) if np.cos(w) > .3 else (4.4, 7.4)) if u > .8 else (6.4, 11.5))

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
    # It lies in the ground. Its lip lies on its front, and grass hangs over it.
    ASLEEP = state(wide=12.4, front=11, back=12, at=(0, -3.4, 0), mouth=(0, -1.6, 9), opens=(7, .9), looks=4., high=5.2, out=2., neck=3.)
    FULL = state(ASLEEP, at=(0, -1.4, 0), mouth=(0, .4, 9.6), opens=(7.4, 1.5), looks=8., high=7.4, out=3.4)
    # Awake and calm: a gap, as a door that is not shut
    REST = state(wide=11.6, front=10.4, back=11.6, mouth=(0, 4.8, 8), opens=(7, 3.6), looks=34., high=8.8, out=4.6, neck=4.)
    STAND = state(REST, mouth=(0, 5.8, 7.6), opens=(7, 3.8), looks=34., high=9.)
    HUNT = state(mouth=(0, 9.6, 4.6), opens=(7.6, 6.6), looks=36., high=7.4)
    # It has smelled her: long and low, and its lip is a slit close above the ground.
    SMELLS = state(wide=9.6, front=14, back=12.4, mouth=(0, 4.6, 15.6), opens=(5.6, 4.3), looks=46., high=6.4, out=3.6, neck=5., feels=(16, 0, 0, 0))
    # It has seen her: all of it is one opening.
    SEEN = state(wide=11, front=8.4, back=10, mouth=(0, 11.4, 4.4), opens=(11.2, 10), looks=30., high=5, out=6, neck=4.)
    # It has heard her: it stands across, its lip is an ear on its side, and the roots on that side are up.
    HEARS = state(wide=15.4, front=7, back=8, mouth=(-6, 9, 3.4), opens=(4.6, 7.4), looks=26., leans=-16., high=6.6, out=4., feels=(34, 0, 8, 8))

    def breathes(t):
        """Three breaths, and after the second one it lies down another way, as a sleeper does."""
        part = t * 3
        s = smooth(np.interp(part % 1, (0, .34, .72, 1), (0, 1, 0, 0)))
        now = mixed(ASLEEP, FULL, s)
        turns = smooth(np.interp(t, (.60, .67, .92, 1), (0, 1, 1, 0)))
        jolt = np.sin(np.pi * np.clip((t - .58) / .12, 0, 1))
        now['mouth'] = now['mouth'] + vec(2.2 * turns, 1.2 * jolt, 0)
        now['turns'], now['leans'], now['high'] = now['turns'] + 8 * turns, now['leans'] + 6 * turns, now['high'] + 1.6 * jolt
        return now
    b.move('sleeps', 13.8, soft(breathes, .01), 69, True)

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
    LIFT = state(ASLEEP, at=(0, -2.4, 0), mouth=(0, 2.4, 8.4), opens=(7, 3.2), looks=20., high=6.4)
    b.move('lifts', 3.2, lambda t: say({**mixed(ASLEEP, LIFT, smooth(t / .16)), 'turns': 24 * wave(t, 1.2, .1) * smooth(t / .16)}), 32)

    def listens(t):
        """Air goes in and out: the lip is drawn narrow, and it feels its way from side to side."""
        draws = .5 + .5 * wave(t, 3)
        s = {**SMELLS, 'mouth': np.array(SMELLS['mouth']) + vec(3.2 * wave(t), .4 * draws, .8 * draws), 'turns': 14 * wave(t), 'opens': np.array(SMELLS['opens']) * (1 - .22 * draws, 1 + .2 * draws)}
        return say({**s, 'high': SMELLS['high'] + 1.2 * draws})
    b.move('listens', 2.4, listens, 36, True)
    b.move('watches', 3, lambda t: say(swell(SEEN, .3, t)), 12, True)
    b.move('hears', 3, lambda t: say(swell(HEARS, .12, t)), 8, True)
    # It has lost her: as wide as for one whom it sees, and it turns to one side and to the other.
    LOST = state(SEEN, opens=(9, 8), looks=36.)
    looks = lambda way: {**LOST, 'turns': 44 * way, 'leans': -8 * way, 'mouth': (3.4 * way, 11, 3.4)}
    b.move('seeks', 3.75, lambda t: say(through(t, (0, HUNT), (.14, LOST), (.36, LOST), (.46, looks(1)), (.64, looks(1)), (.76, looks(-1)), (.9, looks(-1)), (1, STAND))), 60)
    CROUCH = state(wide=12.6, front=8, back=10, mouth=(0, 8.6, -2.6), opens=(8.4, 6.4), looks=58., high=4.4, out=8.)
    # It breaks over her like a wave, and its lip comes down ahead of her.
    HIGHEST = state(wide=10, front=10, back=8, at=(0, 1.4, 3), mouth=(0, 14.6, 11), opens=(11.4, 9), looks=8., high=9., out=1., neck=5.)
    DOWN = state(wide=11, front=8, back=9, at=(0, 0, 3), mouth=(0, 3.6, 14), opens=(11.4, 6.4), looks=-52., high=8.4, out=3., neck=3.)
    b.move('crouches', .42, lambda t: say(through(t, (0, HUNT), (.75, CROUCH), (1, CROUCH))), 10)
    b.move('leaps', .26, lambda t: say(through(t, (0, CROUCH), (.55, HIGHEST), (1, DOWN))), 12)
    b.move('pants', .7, lambda t: say(through(t, (0, DOWN), (.2, {**DOWN, 'mouth': (0, 2.8, 14), 'high': 7.}), (.5, {**REST, 'high': 10.4}), (1, HUNT))), 16)
    b.move('keeps_away', 3, lambda t: say(swell(state(REST, wide=12.6, front=8, back=13, mouth=(0, 2.8 + .3 * wave(t, 5), 5), looks=10., high=7.), .8, t)), 24, True)

    def gets_up(t, lying=ASLEEP):
        """The lip first, so that one sees at once that it is dark below. Then the ground around it lets go."""
        rises = {**LIFT, 'at': (0, -.6, 0), 'mouth': (0, 6, 7), 'opens': (7.4, 4.6), 'looks': 26., 'high': 8.4}
        return through(t, (0, lying), (.24, LIFT if lying is ASLEEP else {**lying, 'opens': (9, 7), 'mouth': (0, 4.4, 3)}), (.56, rises), (.76, {**STAND, 'high': 11.}), (1, REST))
    b.move('gets_up', 1.5, soft(gets_up, .04, False), 45)
    # It falls open and lies there as what it is: a hollow in the land.
    FALLEN = state(wide=13.6, front=12.6, back=13.4, mouth=(0, 3.1, 0), opens=(10.4, 9.4), looks=84., turns=12., leans=3., high=2.6, out=1.4, neck=1.6)
    b.move('falls', 1.1, soft(lambda t: through(t, (0, HUNT), (.2, {**HUNT, 'mouth': (0, 11, 2), 'high': 8.4}), (.62, {**FALLEN, 'mouth': (0, 3.9, 0), 'opens': (9.6, 8.6), 'out': 3.}), (.74, {**FALLEN, 'mouth': (0, 2.7, 0)}), (1, FALLEN)), .05, False), 40)
    b.move('lies', 4, lambda t: say(FALLEN), 1, True)
    b.move('gathers', 2.6, soft(lambda t: gets_up(t, FALLEN), .04, False), 52)
    return b


ALL = dict(hill=hill)
STATES = [('sleeps', 0), ('sleeps', .34), ('lifts', .3), ('rests', 0), ('walks', .3), ('listens', .2), ('watches', 0), ('hears', 0), ('stalks', .2), ('runs', .1), ('runs', .5), ('crouches', 1), ('leaps', .5), ('leaps', 1), ('lies', 0)]


def made(name, folder):
    b = ALL[name]()
    body = b.whole()
    b.r.body = lambda **_: body
    files = folder / name / 'models'
    shutil.copytree(MODELS, files, dirs_exist_ok=True)
    write(b.r, files / 'living/wolf.glb', 'wolf')
    with_grass(files / 'living/wolf.glb', b.tufts)
    colour, shape = pictures(COLOURS)
    clay.png(files / 'living/wolf-colour.png', colour)
    clay.png(files / 'living/wolf-shape.png', shape)
    find = {m['name']: m['poses'] for m in b.r.moves}

    def seen(what, part, way, black):
        places, normal = look.bent_to(b.r, body, find[what][round(part * (len(find[what]) - 1))])
        places[:, 1] = np.maximum(places[:, 1], 0)  # The ground hides the rest.
        return look.picture(places, body[1], normal, body[4], way, 4, (56, 56), .68, black=black, palette=np.array(COLOURS, float))
    if '--sheet' not in sys.argv:
        return
    rows = [np.hstack([seen(*one, way, black) for one in STATES]) for way, black in ((20, False), (110, False), (200, False), (290, False), (110, True))]
    Image.fromarray(np.vstack(rows)).save(folder / f'{name}.png')


if __name__ == '__main__':
    to = pathlib.Path(sys.argv[1])
    to.mkdir(parents=True, exist_ok=True)
    for one in ALL:
        made(one, to)
