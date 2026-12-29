"""Two rough bodies for the pack: python pack.py FOLDER [sod,hill]
Each goes into FOLDER/NAME as the pack's. RECLAIM_FILES=FOLDER/NAME shot … then shows it in the game. FOLDER/NAME.png has all that it does, seen by the game's camera.

Each is one large form, and one sees its back, because the eye is above it. So its back says where it looks: the grass side is calm, and what is below comes to light only for whoever it has noticed.
Below it is not black but deep: peat at the edge, roots, and darker with every step inwards, as under a tree that a storm has thrown over."""
import pathlib
import shutil
import sys

import numpy as np
from PIL import Image

import clay
import look
from hollow import Body, arm, blend, smooth, with_grass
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

    def branch(self, bone, points, thick, colours=(ROOT, BARK), sides=6):
        """A root that bends, along points, inside one bone."""
        for i in range(len(points) - 1):
            self.root(bone, vec(*points[i]) - self.r.at[bone], vec(*points[i + 1]) - self.r.at[bone], thick[i], thick[i + 1], colours[min(i, len(colours) - 1)], sides)

    def tube(self, points, thick, colours, follows, sides=6):
        """A root along points that bends with the skin below which it runs."""
        for i, colour in enumerate(colours):
            p, q = vec(*points[i]), vec(*points[i + 1])
            f = unit(np.cross(q - p, UP if abs(unit(q - p) @ UP) < .8 else AHEAD))
            g = np.cross(unit(q - p), f)
            ring = [[p + (q - p) * s + (f * np.cos(w) + g * np.sin(w)) * (thick[i] * (1 - s) + thick[i + 1] * s) for w in np.arange(sides) * 2 * np.pi / sides] for s in (0, .5, 1)]
            self.sheet(np.array(ring), np.full((2, sides), colour), follows(np.array(ring)))

    def limb(self, name, first, second, thick, feet):
        """A root that carries: crooked, thinner downwards, and it parts where it goes into the ground. `feet`: where to and how far."""
        bow = thick[0] * .5
        self.branch(name + '0', [self.r.at[name + '0'] + q for q in ((0, .6, 0), (bow, -first * .45, -bow), (0, -first, 0))], (thick[0], (thick[0] + thick[1]) / 2, thick[1]), (BARK, BARK), 8)
        self.branch(name + '1', [self.r.at[name + '1'] + q for q in ((0, .5, 0), (-bow * .8, -second * .5, bow * .5), (0, -second + 2.2, 0))], (thick[1], (thick[1] + thick[2]) / 2, thick[2]), (BARK, ROOT), 8)
        for w, far in feet:
            w = np.radians(w)
            self.root(name + '1', (0, -second + 3.2, 0), (np.sin(w) * far * .8, -second - .6, np.cos(w) * far * .8), thick[2] * .75, .35)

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
    """A hand on its way: how far ahead it is, and how high. It is on the ground until `stance`."""
    t %= 1
    if t < stance:
        return long * stance * (.5 - t / stance), 0.
    s = (t - stance) / (1 - stance)
    return long * stance * (-.5 + smooth(s)), high * np.sin(np.pi * s) ** .8


# --- The sod: one torn piece of turf, and it bends ---------------------------------------------------------------------------

LINKS, LINK = 7, 5.6                     # of its middle, from the tail to the lip
SIDES = {'a': 1.2, 'b': 3.2, 'c': 5.2}   # where along its middle its sides hang on it
HINGE = 4.6


def sod():
    b = Large(11)
    z_of = lambda i: (i - 3) * LINK
    for i in range(LINKS):
        b.bone(f's{i}', (0, 0, z_of(i)))
    for s, x in (('l', HINGE), ('r', -HINGE)):
        for name, i in SIDES.items():
            b.bone(s + name, (x, 0, z_of(i)))
    limbs = {}
    for s, x in (('l', 1), ('r', -1)):
        for name, at, first, second in (('arm', (x * 5, -3.2, z_of(3.7)), 5.6, 5.8), ('leg', (x * 4, -2.6, z_of(1.6)), 3.6, 4)):
            for k, y in enumerate((0, -first)):
                b.bone(f'{name}_{s}{k}', vec(*at) + (0, y, 0))
            limbs[f'{name}_{s}'] = vec(*at), first, second
    names = b.r.bones

    def follows(p):
        """How much of each bone a place follows."""
        i = np.clip(p[..., 2] / LINK + 3, 0, LINKS - 1)
        low = np.minimum(i.astype(int), LINKS - 2)
        part = smooth(i - low)
        side = smooth((np.abs(p[..., 0]) - 2.4) / 6)
        out = np.zeros((*p.shape[:-1], len(names)))
        for k in range(LINKS):
            out[..., names.index(f's{k}')] = (np.where(low == k, 1 - part, 0) + np.where(low + 1 == k, part, 0)) * (1 - side)
        stations = np.array(list(SIDES.values()))
        for s, there in (('l', p[..., 0] > 0), ('r', p[..., 0] <= 0)):
            for k, name in enumerate(SIDES):
                near = np.interp(i, stations, np.eye(3)[k])
                out[..., names.index(s + name)] = side * near * there
        return out

    # Its edge, once around, as it was torn out: a broad lip ahead, corners, a notch, and a strip that hangs on behind.
    torn = np.array([(0, 18.4), (5.4, 15.6), (11.6, 14.8), (15.2, 8), (11.6, 3.4), (13.6, -2.6), (9.4, -9.6), (4.6, -11.4), (5.4, -17.4), (1.6, -23), (-2.4, -17.6), (-3.4, -12.6), (-10, -10.4), (-13.4, -4), (-15.6, 1.6), (-14.2, 9.4), (-9.6, 11.4), (-8.2, 16.8), (-3.8, 16)], float)
    along = np.append(0, np.cumsum(np.linalg.norm(np.roll(torn, -1, axis=0) - torn, axis=1)))
    count = 48
    at_ = np.arange(count) / count * along[-1]
    edge = np.column_stack([np.interp(at_, along, np.append(torn[:, 0], torn[0, 0])), np.zeros(count), np.interp(at_, along, np.append(torn[:, 1], torn[0, 1]))])
    edge = edge * .7 + (np.roll(edge, 1, axis=0) + np.roll(edge, -1, axis=0)) * .15
    a = np.arctan2(edge[:, 0], edge[:, 2])
    order = np.argsort(a)
    reach = lambda w: np.interp(w, a[order], np.hypot(edge[order, 0], edge[order, 2]), period=2 * np.pi)
    ring = lambda r, y, more=0.: np.column_stack([edge[:, 0] * r, np.broadcast_to(y, count) + more, edge[:, 2] * r])
    bumps = lambda r: .5 * np.sin(2 * a + 1.3) * r + .35 * np.sin(4 * a + 5 * r)
    top = np.stack([ring(r, 1.5 + 2.2 * (1 - r * r), bumps(r)) for r in (1, .86, .66, .42, .2, .02)])
    fields = np.where(b.dice.uniform(size=(5, count // 4)).repeat(4, axis=1) > .6, TURF, SOD)
    fields[0] = SOD
    b.sheet(top, fields, follows(top))
    thick = 2.9 + b.dice.uniform(-.7, .9, count)
    side = np.stack([ring(.90, -thick), ring(1.0, -.5 * thick, .2), ring(1, 1.5, bumps(1))])
    b.sheet(side, np.vstack([np.where(b.dice.uniform(size=count) > .5, PEAT, DRY), np.full(count, EDGE)]), follows(side))
    # Below: an edge of peat, and then ever deeper. What is deepest lies between its arms.
    middle = lambda r: np.array((0, 0, 3.4 * (1 - r)))
    rings = [(.90, -thick), (.78, -2.6), (.62, -1.5), (.46, -.6), (.28, .3), (.02, .7)]
    under = np.stack([ring(r, y) + middle(r) for r, y in rings])[::-1]
    b.sheet(under, np.stack([np.full(count, c) for c in (INSIDE, INSIDE, DEEPER, DEEP, WET)]), follows(under))
    # Roots below it, from its middle to the edge. Three hang out beyond that.
    for angle, far, thick_, bends in ((.15, .92, 1.5, .5), (.8, .86, 1.2, -.4), (1.5, 1.16, 1.1, .5), (2.6, .8, .9, -.4), (3.25, 1.14, 1., .1), (4.2, .84, .9, .4), (4.95, .9, 1.4, -.5), (5.7, 1.12, 1.1, .4)):
        points = []
        for r in (.12, .4, .7, far):
            w = angle + bends * (r - .2)
            points.append((np.sin(w) * reach(w) * r, np.interp(r, (0, .4, .7, .92, 1.2), (.4, -1.2, -2.7, -3.6, -4.4)), np.cos(w) * reach(w) * r + 3.4 * max(0, 1 - r)))
        b.tube(points, np.array((1.1, .9, .7, .22)) * thick_, (DEEP, OLD_ROOT, BARK), follows)
    # It goes on roots. No two of them are alike, and one carries most of it.
    b.limb('arm_l', *limbs['arm_l'][1:], (3, 2.3, 1.7), ((130, 2.8), (250, 3)))
    b.limb('arm_r', *limbs['arm_r'][1:], (1.8, 1.4, 1), ((110, 2.4), (220, 2)))
    b.limb('leg_l', *limbs['leg_l'][1:], (1.5, 1.2, .9), ((60, 2.6), (200, 2.4)))
    b.limb('leg_r', *limbs['leg_r'][1:], (2, 1.5, 1.1), ((-20, 2.8), (160, 3)))
    # What grows on it. It is densest at its middle, and nothing grows at the torn edge.
    for i in range(66):
        w, r = i * 2.39996, np.sqrt((i + .5) / 66) * .97
        k = reach(w)
        p = vec(np.sin(w) * k * r, 1.4 + 2.2 * (1 - r * r), np.cos(w) * k * r)
        b.grow(names[int(np.argmax(follows(p[None])[0]))], p, (np.sin(w) * r * .3, 1, np.cos(w) * r * .3), (6.4, 11.5))

    def lies(up=(0,) * LINKS, side=(0,) * LINKS, droop=(20, 20, 20), at=(0, 0, 0), roll=0., arm_l=(11, 0, 6), arm_r=(-11, 0, 6), leg_l=(6.4, 0, -8), leg_r=(-6.4, 0, -8), twist=0., over=0.):
        """`up` and `side`: how far each part of its middle points up and to its left. `droop`: how far its sides hang, behind, in the middle and ahead. `at`: its fourth part. `twist`: its lip leans over."""
        up, side = np.array(up, float), np.array(side, float)
        lean = roll + twist * np.linspace(0, 1, LINKS) ** 2
        turned = [turn(UP, side[i]) @ turn(LEFT, -up[i]) @ turn(AHEAD, lean[i]) for i in range(LINKS)]
        middle = [np.zeros(3)]
        for i in range(1, LINKS):
            middle.append(middle[-1] + unit(turned[i - 1] @ AHEAD + turned[i] @ AHEAD) * LINK)
        middle = np.array(middle) - middle[3] + vec(*at)
        out = {f's{i}': (middle[i], turned[i]) for i in range(LINKS)}

        def on(i):
            k = min(int(i), LINKS - 2)
            p, m = blend((middle[k], turned[k]), (middle[k + 1], turned[k + 1]), i - k)
            return p, m
        for s, x in (('l', 1), ('r', -1)):
            for k, (name, i) in enumerate(SIDES.items()):
                p, m = on(i)
                out[s + name] = p + m @ vec(x * HINGE, 0, 0), m @ turn(AHEAD, -x * droop[k])
        for name, hand in (('arm_l', arm_l), ('arm_r', arm_r), ('leg_l', leg_l), ('leg_r', leg_r)):
            at_, first, second = limbs[name]
            p, m = on(at_[2] / LINK + 3)
            x = np.sign(at_[0])
            start = p + m @ vec(at_[0], at_[1], 0)
            elbow, _, one, two = arm(start, vec(*hand), first, second, vec(x * .35, .3, -1))
            out[name + '0'], out[name + '1'] = (start, one), (elbow, two)
        return out
    state = lambda **more: {**DEFAULT, **more}
    DEFAULT = dict(up=(0,) * 7, side=(0,) * 7, droop=(20, 20, 20), at=(0, 0, 0), roll=0., arm_l=(11, 0, 6), arm_r=(-11, 0, 6), leg_l=(6.4, 0, -8), leg_r=(-6.4, 0, -8), twist=0., over=0.)
    hid = dict(arm_l=(8, -6, 14), arm_r=(-8, -6, 13), leg_l=(5, -5, -10), leg_r=(-5, -5, -10))
    ASLEEP = state(up=(10, 9, 5, 0, -5, -10, -14), droop=(16, 14, 18), at=(0, 1.2, 0), side=(8, 4, 0, 0, 0, -3, -6), **hid)
    # A hill that lies on its lip
    REST = state(up=(2, 18, 30, 12, -14, -32, -42), droop=(26, 34, 38), at=(0, 8.4, 0), arm_l=(9, 0, 3), arm_r=(-8, 0, 5), leg_l=(6, 0, -9), leg_r=(-5.4, 0, -8))
    WALK = {**REST, 'up': (0, 12, 24, 12, -6, -18, -22), 'at': (0, 9.6, 0)}
    HUNT = state(up=(-6, 0, 16, 56, 84, 98, 108), droop=(24, 16, 8), at=(0, 7.6, -1), arm_l=(6.4, 0, 3), arm_r=(-6.4, 0, 5), leg_l=(5, 0, -8), leg_r=(-5, 0, -8))
    TALL = state(up=(-6, 14, 72, 94, 92, 100, 112), droop=(20, 10, 4), at=(0, 12.8, -5), arm_l=(6, 0, -1), arm_r=(-6, 0, 1), leg_l=(5, 0, -8), leg_r=(-5, 0, -8))
    # Narrow as an arrow, and it points at her
    SEEN = state(up=(0, 6, 16, 18, 20, 44, 84), droop=(34, 44, 34), at=(0, 9.6, 4), arm_l=(7, 0, 6), arm_r=(-7, 0, 7), leg_l=(5, 0, -6), leg_r=(-5, 0, -6))
    # Its lip on the ground, and its back up
    HEARD = state(up=(40, 44, 34, 0, -38, -54, -20), droop=(24, 30, 10), at=(0, 14.5, -1), arm_l=(9, 0, 4), arm_r=(-9, 0, 5), leg_l=(6, 0, -8), leg_r=(-6, 0, -8))

    def breathes(t):
        """In, out, and then nothing for a while. Its lip opens a hand wide, and it is dark below it."""
        s = np.interp(t, (0, .34, .72, 1), (0, 1, 0, 0))
        s = smooth(s)
        return mixed(ASLEEP, {**ASLEEP, 'up': (12, 14, 10, 4, 0, -2, -2), 'at': (0, 3.6, 0), 'droop': (18, 20, 14)}, s)
    say = lambda s: lies(**s)
    b.move('sleeps', 4.6, lambda t: say(breathes(t)), 23, True)
    swell = lambda base, much, t: {**base, 'at': np.array(base['at']) + (0, much * wave(t), 0), 'droop': np.array(base['droop']) + 2 * wave(t, 1, .2)}
    b.move('rests', 4.6, lambda t: say(swell(REST, .7, t)), 12, True)
    b.move('stands', 4.6, lambda t: say(swell(WALK, .6, t)), 12, True)
    b.move('drinks', 2.4, lambda t: say(swell({**REST, 'up': (6, 20, 24, 2, -24, -36, -20)}, .4, t)), 10, True)

    def goes(base, long, high, bends, heave):
        """A wave runs through it from the lip to the tail, and with each step it leans over the arm that stands."""
        def at(t):
            now = {k: np.array(v, float) for k, v in base.items()}
            i = np.arange(LINKS)
            now['up'] = now['up'] + bends * np.sin(2 * np.pi * (2 * t + i * .15)) * np.linspace(.6, 1, LINKS)
            now['side'] = now['side'] + 11 * np.sin(2 * np.pi * (t + i * .11))
            now['roll'] = -6 * wave(t, 1, -.05)
            now['at'] = now['at'] + (1.5 * wave(t, 1, -.05), heave * np.sin(4 * np.pi * (t - .04)), 0)
            for name, late in (('arm_l', 0), ('arm_r', .5), ('leg_l', .62), ('leg_r', .12)):
                z, y = step(t + late, long, .6, high if name[0] == 'a' else high * .6)
                now[name] = now[name] + (0, y, z - 1)
            return say(now)
        return at

    def runs(base, long):
        """Both arms reach, it folds up behind them and is stretched out again."""
        def at(t):
            now = {k: np.array(v, float) for k, v in base.items()}
            folds = .5 - .5 * np.cos(2 * np.pi * (t - .02))   # 1: it is as short as it gets
            now['up'] = now['up'] + folds * np.array((26, 30, 14, -8, -14, -4, 6)) - (1 - folds) * np.array((0, 0, 4, 10, 10, 6, 4))
            now['at'] = now['at'] + (0, 3.6 * folds - 1, 2 * wave(t, 1, .1))
            now['droop'] = now['droop'] + 8 * wave(t, 1, .3)
            for name, late in (('arm_l', 0), ('arm_r', .07), ('leg_l', .5), ('leg_r', .56)):
                z, y = step(t + late, long, .36, 5 if name[0] == 'a' else 3)
                now[name] = now[name] + (0, y, z)
            return say(now)
        return at
    b.move('walks', 1, goes(WALK, 28, 3.6, 6, .8), 24, True, 28)
    b.move('stalks', 1, goes(HUNT, 28, 3, 5, .7), 24, True, 28)
    b.move('runs', .5, runs(HUNT, 56), 20, True, 56)
    b.move('flees', .4, runs(WALK, 50), 20, True, 50)
    b.move('waits', 2.6, lambda t: say(swell(HUNT, .7, t)), 12, True)
    # Its lip lifts out of the grass, and turns
    LIFT = {**ASLEEP, 'up': (8, 8, 8, 14, 26, 34, 30), 'at': (0, 2.4, 0), 'droop': (16, 16, 26)}
    b.move('lifts', 3.2, lambda t: say({**mixed(ASLEEP, LIFT, smooth(t / .16)), 'side': np.array((8, 4, 0, 0, 3, 7, 12)) * smooth(t / .16) * wave(t, 1.2, .1) + np.array(ASLEEP['side']) * (1 - smooth(t / .16))}), 24)

    def listens(t):
        draws = max(0, wave(t, 3)) ** .6
        return say({**TALL, 'side': np.array((0, 0, 0, 2, 5, 8, 12)) * wave(t), 'at': (0, 12 + 1.2 * draws, -5), 'droop': np.array(TALL['droop']) - (0, 6 * draws, 14 * draws)})
    b.move('listens', 2.4, listens, 36, True)
    b.move('watches', 3, lambda t: say(swell(SEEN, .25, t)), 12, True)
    b.move('hears', 3, lambda t: say({**swell(HEARD, .3, 2 * t), 'side': np.array((0, 0, 0, 0, 3, 6, 9)) * wave(t)}), 16, True)
    LOST = {**TALL, 'up': (-6, 16, 74, 92, 90, 92, 104), 'at': (0, 14, -5)}
    looks = lambda way, tilt: {**LOST, 'side': np.array((0, 0, 0, 6, 18, 30, 40)) * way, 'twist': tilt}
    b.move('seeks', 3.75, lambda t: say(through(t, (0, HUNT), (.14, LOST), (.36, LOST), (.46, looks(1, 14)), (.64, looks(1, 14)), (.76, looks(-1, -14)), (.9, looks(-1, -14)), (1, WALK))), 60)
    CROUCH = state(up=(4, 34, 58, 30, 34, 84, 124), droop=(26, 20, 10), at=(0, 7, -8), arm_l=(7, 0, -2), arm_r=(-7, 0, -1), leg_l=(7, 0, -9), leg_r=(-7, 0, -9))
    # It throws itself over her as one throws a blanket.
    FLY = state(up=(24, 20, 12, 4, 0, 6, 16), droop=(-8, -14, -10), at=(0, 15, 1), arm_l=(13, 9, 16), arm_r=(-13, 9, 16), leg_l=(7, 6, -14), leg_r=(-7, 6, -14))
    DOWN = state(up=(8, 6, 0, -8, -10, -10, -14), droop=(8, 8, 8), at=(0, 2.6, 1), arm_l=(16, 0, 9), arm_r=(-16, 0, 9), leg_l=(8, 0, -9), leg_r=(-8, 0, -9))
    b.move('crouches', .42, lambda t: say(through(t, (0, HUNT), (.7, CROUCH), (1, {**CROUCH, 'at': (0, 6.2, -9.4)}))), 10)
    b.move('leaps', .26, lambda t: say(through(t, (0, {**CROUCH, 'at': (0, 6.2, -9.4)}), (.5, FLY), (1, DOWN))), 10)
    b.move('pants', .7, lambda t: say(through(t, (0, DOWN), (.2, {**DOWN, 'at': (0, 1.4, 1)}), (.5, {**DOWN, 'at': (0, 3.2, 0)}), (1, HUNT))), 14)
    b.move('keeps_away', 3, lambda t: say({**swell(HUNT, .5, t), 'up': np.array((0, 16, 34, 34, 10, -30, -70)) + 3 * wave(t, 5), 'at': (0, 8.4, -5), 'droop': (28, 40, 60)}), 20, True)

    def gets_up(t, lying=ASLEEP):
        s = through(t, (0, lying), (.24, {**LIFT, 'arm_l': (15, 5, 10), 'arm_r': (-10, -3, 10)}), (.42, {**LIFT, 'arm_l': (14, 0, 9), 'arm_r': (-12, 3, 9)}), (.68, {**REST, 'up': (0, 6, 22, 30, 22, 2, -20), 'at': (1.6, 9.6, -1)}), (1, REST))
        return say(s)
    b.move('gets_up', 1.5, gets_up, 40)
    # Whatever held it up lets go: it is a piece of turf again and lies in the ground as it fell, in folds.
    FALLEN = state(up=(4, -16, 14, 10, -20, 14, -8), droop=(-6, 16, 10), at=(0, .4, 0), side=(-22, -14, -4, 4, 12, 20, 26), arm_l=(19, -.6, 8), arm_r=(-17, -.8, -2), leg_l=(10, -.6, -12), leg_r=(-10, -1, -9), twist=16)
    b.move('falls', 1.1, lambda t: say(through(t, (0, HUNT), (.16, {**HUNT, 'at': (0, 8.6, -1)}), (.52, {**FALLEN, 'at': (0, 1.4, 0), 'droop': (-10, -4, -8)}), (.66, {**FALLEN, 'at': (0, 1.8, 0)}), (1, FALLEN))), 40)
    b.move('lies', 4, lambda t: say(FALLEN), 1, True)
    b.move('gathers', 2.6, lambda t: gets_up(t, FALLEN), 52)
    return b


# --- The hill: it is hollow, and as long as it is calm nobody sees that -------------------------------------------------------

def hill():
    b = Large(23)
    MID = vec(0, 7, 0)
    b.bone('hill', MID)
    b.bone('crown', (0, 12.5, -3))
    RIMS = {'front': (0, 1.5, 8), 'back': (0, 1.5, -8), 'left': (8, 1.5, 0), 'right': (-8, 1.5, 0)}
    for name, at in RIMS.items():
        b.bone(name, at)
    UPPER_, LOWER_, SEAT = 7.4, 7.2, dict(l=11.4, r=-10.4)
    for s, x in (('l', 1), ('r', -1)):
        for k, y in enumerate((0, -UPPER_)):
            b.bone(f'{s}{k}', MID + (SEAT[s], y, 1))
    names = b.r.bones

    def follows(p):
        out = np.zeros((*p.shape[:-1], len(names)))
        high = np.clip(p[..., 1], 0, 18)
        crown, rim = smooth((high - 8) / 7), smooth((7 - high) / 7) * .85
        a = np.arctan2(p[..., 0], p[..., 2])
        out[..., names.index('crown')] = crown
        for name, way in (('front', 0), ('left', np.pi / 2), ('back', np.pi), ('right', -np.pi / 2)):
            near = np.abs((a - way + np.pi) % (2 * np.pi) - np.pi)
            out[..., names.index(name)] = rim * np.clip(1 - near / (np.pi / 2), 0, 1)
        out[..., names.index('hill')] = 1 - crown - rim
        return out
    count = 28
    a = np.arange(count) * 2 * np.pi / count
    # Broad and torn ahead, and its crown lies far behind its middle, so that one sees from above which way it stands.
    lumps = 1 + .09 * np.sin(2 * a + .6) + .07 * np.sin(3 * a + 2.4) + .035 * np.sin(7 * a) + b.dice.uniform(-.03, .03, count)
    ring = lambda r, y, back=0., more=0.: np.column_stack([np.sin(a) * r * lumps * 1.04, np.broadcast_to(y, count) + more, np.cos(a) * r * lumps - back])
    lip = 1.2 * np.cos(a) + 1.5 * np.sin(3 * a + .5) + np.interp(np.arange(count), (0, 3, 4, 9, 10, 17, 18, 24, 25, 28), (.8, .8, -1.2, -.6, 1.2, .8, -1, -.5, .8, .8))     # how far down its edge reaches
    outer = [(10.6, 0, 0, -lip), (11.8, 2.4, .1, -.6 * lip), (11.7, 7.6, 1, 0), (9.8, 11.6, 2, 0), (6.8, 14.6, 3, 0), (3.4, 16.4, 3.7, 0), (.1, 17, 4, 0)]
    shell = np.stack([ring(*one) for one in outer])
    fields = np.full((6, count), SOD)
    fields[0] = np.where(b.dice.uniform(size=count // 2).repeat(2) > .5, PEAT, DRY)
    fields[1] = np.where(np.sin(3 * a + 1) + np.sin(7 * a) > .9, EDGE, SOD)
    fields[2:][b.dice.uniform(size=(4, count // 4)).repeat(4, axis=1) > .62] = TURF
    b.sheet(shell, fields, follows(shell))
    inner = [(10.6, 0, 0, -lip), (8.8, .6, 0, -.7 * lip), (8.6, 3.6, .1, 0), (7.4, 7.4, .8, 0), (5.4, 10.6, 1.8, 0), (2.8, 12.8, 2.6, 0), (.1, 13.6, 3, 0)]
    depth = np.stack([ring(*one) for one in inner])[::-1]
    b.sheet(depth, np.stack([np.full(count, c) for c in (INSIDE, INSIDE, DEEPER, DEEP, WET, DRY)]), follows(depth))
    # Roots run out of its depth along the wall and end in it. Two have been torn off and hang out, as thin as threads at their ends.
    for angle, turns, thick, long in ((.5, .9, 1.2, 0), (1.5, -.7, .9, 0), (2.3, .8, 1, 7), (3.5, -.9, .8, 0), (4.3, .7, 1.3, 0), (5.3, -.8, 1., 9.5)):
        points = [vec(np.sin(angle + turns * s) * r, y, np.cos(angle + turns * s) * r - k) for s, r, y, k in ((1, 3.4, 11.6, 2.2), (.72, 6.6, 8, 1), (.4, 8, 4.4, .2), (0, 8.5, .9, 0))]
        b.tube(points, np.array((.9, 1.1, .9, .5)) * thick, (DEEPER, DEEP, OLD_ROOT), follows)
        if long:
            end = points[-1]
            out = vec(np.sin(angle - .9), 0, np.cos(angle - .9))
            b.tube([end, end + out * long * .22 - UP * long * .3, end + out * long * .2 - UP * long * .8], np.array((.7, .5, .18)) * thick, (BARK, ROOT), follows)
    # It stands on two roots. One is as thick as a trunk, and the other one only helps.
    b.limb('l', UPPER_, LOWER_, (3.1, 2.7, 2.2), ((20, 5.6), (100, 4), (175, 4.4), (285, 4.6)))
    b.limb('r', UPPER_, LOWER_, (2, 1.6, 1.2), ((-40, 4.6), (90, 3), (190, 3.6)))
    for i in range(76):
        w, r = i * 2.39996, np.sqrt((i + .5) / 76)
        y = np.interp(r, (0, .3, .6, .85, 1), (17, 16, 13.2, 8, 3.2))
        rad, back = np.interp(y, (0, 2.4, 7.6, 11.6, 14.6, 16.4, 17), (10.6, 11.8, 11.7, 9.8, 6.8, 3.4, .1)), np.interp(y, (0, 7.6, 11.6, 14.6, 17), (0, 1, 2, 3, 4))
        p = vec(np.sin(w) * rad, y - .2, np.cos(w) * rad - back)
        b.grow(names[int(np.argmax(follows(p[None])[0]))], p, (np.sin(w) * r * .8, 1.05, np.cos(w) * r * .8), (6.4, 11.5))

    DEFAULT = dict(at=(0, 7, 0), tip=0., yaw=0., roll=0., flat=1., opens=(0, 0, 0, 0), sinks=0., l=(13, 1.4, 4), r=(-13, 1.4, 4), crown=0.)
    state = lambda **more: {**DEFAULT, **more}

    def stands(at, tip, yaw, roll, flat, opens, sinks, l, r, crown):
        """`tip`: 0, and its opening lies on the ground, 90 and it looks ahead. `flat`: how high it is of itself. `opens`: how far its edge is bent outwards, ahead, behind, left and right. `sinks`: how far its crown falls in."""
        m = turn(UP, float(yaw)) @ turn(AHEAD, float(roll)) @ turn(LEFT, -float(tip))
        at = vec(*at)
        seat = lambda p: at + m @ ((vec(*p) - MID) * (1, flat, 1))
        out = {'hill': (at, m), 'crown': (seat(b.r.at['crown']) - m @ UP * float(sinks), m @ turn(LEFT, float(crown)))}
        for (name, p), much, axis, sign in zip(RIMS.items(), opens, (LEFT, LEFT, AHEAD, AHEAD), (-1, 1, 1, -1)):
            out[name] = seat(p), m @ turn(axis, sign * float(much))
        for s, x, hand in (('l', 1, l), ('r', -1, r)):
            shoulder = at + turn(UP, float(yaw)) @ turn(AHEAD, float(roll)) @ vec(SEAT[s], 0, 1)
            elbow, _, one, two = arm(shoulder, vec(*hand), UPPER_, LOWER_, vec(x, -.2, -.5))
            out[s + '0'], out[s + '1'] = (shoulder, one), (elbow, two)
        return out
    say = lambda s: stands(**s)
    HAND = 0.
    ASLEEP = state(at=(0, -5.4, 0), l=(9, -9, 7), r=(-9, -9, 7), tip=4)
    REST = state(at=(0, 6.6, -1), tip=2, l=(12, HAND, 3), r=(-12.4, HAND, 5))
    STAND = {**REST, 'at': (0, 8, -1), 'tip': 10}
    HUNT = state(at=(0, 11.4, -2), tip=124, l=(12.4, HAND, 5), r=(-12.8, HAND, 7), opens=(8, 0, 6, 6))
    # It holds its opening up into the wind, and the wind goes over it as over a bottle.
    TALL = state(at=(0, 14, -4), tip=140, l=(11, HAND, 3), r=(-11, HAND, 2), opens=(4, 4, 4, 4))
    SEEN = state(at=(0, 11, 7), tip=108, l=(11, HAND, 1), r=(-11, HAND, 0), opens=(-4, -4, -16, -16))
    HEARD = state(at=(0, 9.6, 1), tip=-34, l=(14, HAND, 8), r=(-14, HAND, 8))

    def breathes(t):
        s = smooth(np.interp(t, (0, .34, .72, 1), (0, 1, 0, 0)))
        return mixed(ASLEEP, {**ASLEEP, 'at': (0, -1.8, 0), 'tip': 10}, s)
    b.move('sleeps', 4.6, lambda t: say(breathes(t)), 23, True)
    swell = lambda base, much, t: {**base, 'flat': 1 + .05 * wave(t) * much, 'at': np.array(base['at']) + (0, .4 * much * wave(t), 0)}
    b.move('rests', 4.6, lambda t: say(swell(REST, 1, t)), 12, True)
    b.move('stands', 4.6, lambda t: say(swell(STAND, 1, t)), 12, True)
    b.move('drinks', 2.4, lambda t: say(swell({**REST, 'at': (0, 6, 1), 'tip': -14}, 1, t)), 10, True)

    def swings(base, long, high, tips, stance=.56):
        """On crutches: both arms are put down, it swings through between them, sits down, and they reach out again."""
        def at(t):
            now = {k: np.array(v, float) for k, v in base.items()}
            l, up_l = step(t, long, stance, high)
            r, up_r = step(t - .05, long, stance, high)
            now['l'], now['r'] = now['l'] + (0, up_l, l), now['r'] + (0, up_r, r)
            hangs = np.sin(np.pi * np.clip(t / stance, 0, 1))        # it is off the ground
            sits = np.sin(np.pi * np.clip((t - stance) / (1 - stance), 0, 1))
            now['at'] = now['at'] + (0, 3.2 * hangs - 1.2 * sits, .19 * long * np.sin(2 * np.pi * (t - .28)))
            now['tip'] = now['tip'] + tips * np.sin(2 * np.pi * (t - .16))
            now['flat'] = 1 + .05 * hangs - .09 * sits
            now['yaw'], now['roll'] = 4 * wave(t, 1, .1), 3 * wave(t, 1, .3)
            return say(now)
        return at
    b.move('walks', 1, swings(STAND, 28, 4, 9), 24, True, 28)
    b.move('stalks', 1, swings({**HUNT, 'tip': 112, 'at': (0, 10.4, -2)}, 28, 3.4, 7), 24, True, 28)
    b.move('runs', .5, swings(HUNT, 56, 6, 13, .42), 20, True, 56)
    b.move('flees', .4, swings({**STAND, 'tip': 24}, 50, 6, 12, .42), 20, True, 50)
    b.move('waits', 2.6, lambda t: say(swell(HUNT, 1.2, t)), 12, True)
    LIFT = {**ASLEEP, 'at': (0, -1.4, -1.6), 'tip': 36}
    b.move('lifts', 3.2, lambda t: say({**mixed(ASLEEP, LIFT, smooth(t / .16)), 'yaw': 16 * wave(t, 1.2, .1) * smooth(t / .16)}), 24)

    def listens(t):
        blows = .5 + .5 * wave(t, 2)
        return say({**TALL, 'at': (0, 13.4 + 1 * blows, -4), 'tip': 136 + 7 * blows, 'yaw': 10 * wave(t), 'opens': np.array((6, 6, 6, 6)) * blows})
    b.move('listens', 2.4, listens, 36, True)
    b.move('watches', 3, lambda t: say(swell(SEEN, .4, t)), 12, True)
    b.move('hears', 3, lambda t: say({**swell(HEARD, .4, t), 'yaw': 6 * wave(t)}), 16, True)
    LOST = {**TALL, 'at': (0, 15, -4), 'tip': 122}
    looks = lambda way: {**LOST, 'yaw': 38 * way, 'roll': -8 * way}
    b.move('seeks', 3.75, lambda t: say(through(t, (0, HUNT), (.14, LOST), (.36, LOST), (.46, looks(1)), (.64, looks(1)), (.76, looks(-1)), (.9, looks(-1)), (1, STAND))), 60)
    CROUCH = state(at=(0, 8, -9), tip=134, flat=.8, l=(12, HAND, 0), r=(-12, HAND, 1))
    # It claps itself over her like a bell.
    FLY = state(at=(0, 19, 1), tip=84, flat=1.1, opens=(16, 10, 12, 12), l=(15, 12, 12), r=(-15, 12, 12))
    DOWN = state(at=(0, 5.6, 2), tip=0, flat=.8, opens=(10, 10, 10, 10), l=(16, HAND, 6), r=(-16, HAND, 6))
    b.move('crouches', .42, lambda t: say(through(t, (0, HUNT), (.7, CROUCH), (1, {**CROUCH, 'at': (0, 7.4, -10)}))), 10)
    b.move('leaps', .26, lambda t: say(through(t, (0, {**CROUCH, 'at': (0, 7.4, -10)}), (.5, FLY), (1, DOWN))), 10)
    b.move('pants', .7, lambda t: say(through(t, (0, DOWN), (.16, {**DOWN, 'flat': .7}), (.5, {**DOWN, 'flat': 1.}), (1, HUNT))), 14)
    b.move('keeps_away', 3, lambda t: say({**swell(REST, 1, t), 'at': (0, 8, -5), 'tip': -16 + 2 * wave(t, 5), 'l': (9, 9, 12), 'r': (-13, HAND, 2)}), 20, True)

    def gets_up(t, lying=ASLEEP):
        return say(through(t, (0, lying), (.22, {**LIFT, 'l': (15, 6, 9), 'r': (-10, -5, 8)}), (.40, {**LIFT, 'l': (15, HAND, 9), 'r': (-14, 4, 8)}), (.66, {**STAND, 'at': (0, 11.4, -1), 'tip': 22}), (.84, {**REST, 'flat': .9}), (1, REST)))
    b.move('gets_up', 1.5, gets_up, 40)
    # Its crown falls in and its edge bends outwards: a hole in the ground with a torn edge.
    FALLEN = state(at=(0, 2.9, 0), tip=5, yaw=14, roll=4, flat=.5, opens=(46, 34, 40, 30), sinks=5.4, crown=12, l=(18, -1.4, 3), r=(-16, -1.2, 8))
    b.move('falls', 1.1, lambda t: say(through(t, (0, HUNT), (.18, {**HUNT, 'at': (0, 12.4, -2)}), (.50, {**FALLEN, 'at': (0, 5, 0), 'sinks': 1, 'flat': .8, 'opens': (20, 20, 20, 20)}), (.72, FALLEN), (.82, {**FALLEN, 'at': (0, 3.5, 0)}), (1, FALLEN))), 40)
    b.move('lies', 4, lambda t: say(FALLEN), 1, True)
    b.move('gathers', 2.6, lambda t: gets_up(t, FALLEN), 52)
    return b


ALL = dict(sod=sod, hill=hill)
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
    rows = [np.hstack([seen(*one, way, black) for one in STATES]) for way, black in ((20, False), (110, False), (200, False), (20, True), (110, True))]
    Image.fromarray(np.vstack(rows)).save(folder / f'{name}.png')


if __name__ == '__main__':
    to = pathlib.Path(sys.argv[1])
    to.mkdir(parents=True, exist_ok=True)
    for one in sys.argv[2].split(',') if len(sys.argv) > 2 else ALL:
        made(one, to)
