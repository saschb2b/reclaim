"""Tussock, the long one of the three small ones: a badger cub out of the ground of the heath, with dry grass on its back. python tussock.py FOLDER
FOLDER gets tussock.glb with its pictures. Dry it is a lump, and that is tussock-dry from lumps.py.

It learns from a badger cub (docs/research/choosing-a-companion.md): a wedge, thin at the nose and highest at the rump, with its head carried lower than its back and a spine that bends to both sides.
Made to its measure, then shrunk by SMALL."""
import pathlib
import sys

import numpy as np

import clay
from chick import blinks, bump, on_run, soft
from clay import step, wave
from lumps import SMALL, on, surface_way, tones
from rig import LEFT, RUN, STEPS, UP, Rig, ball, bent, limb, pictures, skin, together, unit, vec, write

INKS = dict(eye=(16, 13, 14), glint=(214, 220, 214), nose=(40, 33, 31), claw=(74, 66, 58))
# From wet earth over its own brown to straw, and at the end the pale line on its head
COLOURS = ((0, (40, 32, 27)), (.16, (66, 53, 42)), (.30, (98, 81, 61)), (.42, (110, 89, 55)), (.58, (141, 118, 72)), (.74, (162, 142, 97)), (.88, (182, 168, 134)), (1, (206, 196, 172)))
UNDER = 24
SIDES = (('l', 1), ('r', -1))
SPINE = (vec(0, 2.37, -3.0), vec(0, 2.51, -1.5), vec(0, 2.31, .1), vec(0, 2.16, 1.30))
THICK = (1.40, 1.62, 1.42, 1.14)
HEAD, SNOUT = vec(0, 2.58, 2.80), vec(0, 1.94, 4.40)          # a cub's: large, broad, and with a short blunt snout
EYE = .46
COAT = ('top', 'l', 'r')


class Tussock(Rig):
    def __init__(self, seed=7):
        super().__init__('tussock')
        self.names, self.picture, self.dice, self.hard, self.made = list(INKS), (len(INKS) + UNDER, True), np.random.default_rng(seed), [], None

    def shade(self, place):
        """The ink of its skin at this place of the run"""
        return len(self.names) + np.round(np.clip(place, 0, 1) * (UNDER - 1)).astype(int)

    def stone(self, bone, shape, ink, at, reach, fine, seen=None):
        """`seen`: nobody sees what of it looks away from there."""
        at = np.array(at, float)
        self.hard.append((bone, shape, self.names.index(ink), at - reach, at + reach, fine, seen))

    def whole(self, k=.35):
        return together([shape for _, shape, _ in self.lumps], k)

    def line_at(self, p):
        """How much of the pale line is here, from 0 to 1. It begins behind its nose, goes over its crown and ends at its neck."""
        wide = np.interp(p[:, 2], (.6, 1.4, 2.6, 3.6, 4.4), (.10, .38, .54, .36, .20))
        return soft(wide + .10, wide - .10, np.abs(p[:, 0])) * soft(.5, 1.1, p[:, 2]) * (p[:, 1] > np.interp(p[:, 2], (1, 3, 4.4), (2.3, 2.6, 2.0)))

    def skin_ink(self, p, n, bone):
        on_leg = np.isin(bone, [i for i, name in enumerate(self.bones) if name.split('_')[0] in ('arm', 'fore', 'hand', 'thigh', 'shin', 'foot')])
        tone = .16 + .06 * soft(2.4, 3.2, p[:, 2]) + .035 * tones(p, 4) + .04 * n[:, 1] - .07 * on_leg + .30 * soft(0, -.8, n[:, 1]) * ~on_leg + .16 * np.isin(bone, [self.bones.index(name) for name in ('root', 'waist', 'chest')]) * soft(.2, .8, n[:, 1]) * soft(1.6, .9, p[:, 2])
        return self.shade(tone + (.90 - tone) * self.line_at(p))

    def body(self):
        if self.made:
            return self.made
        shape = self.whole()
        places, quads, normal = skin(shape, (-4, -.3, -6.5), (4, 6, 6), .34)
        apart = np.stack([one(places) for _, one, _ in self.lumps], axis=1)
        share, much = np.exp(-(apart - apart.min(axis=1, keepdims=True)) / .38), np.zeros((len(places), len(self.bones)))
        for i, (bone, _, _) in enumerate(self.lumps):
            much[:, bone] = np.maximum(much[:, bone], share[:, i])
        much = self.three(much)
        parts = [(places, quads, normal, much, self.skin_ink(places, normal, much.argmax(axis=1)))]
        parts += [self.fur(places, quads, normal, much), *self.grass(), *self.stones(shape)]
        out, count = [[], [], [], [], []], 0
        for p, q, n, m, c in parts:
            for to, what in zip(out, (p * SMALL, q + count, n, m, c)):
                to.append(what)
            count += len(p)
        self.made = tuple(np.concatenate(o) for o in out)
        return self.made

    @staticmethod
    def three(much, most=3):
        """No corner follows more than three bones."""
        much = much.copy()
        np.put_along_axis(much, np.argsort(-much, axis=1)[:, most:], 0, axis=1)
        much[much < .05 * much.max(axis=1, keepdims=True)] = 0
        return much / much.sum(axis=1, keepdims=True)

    def stones(self, whole):
        for bone, shape, ink, low, high, fine, seen in self.hard:
            p, q, n = skin(shape, low, high, fine)
            hidden = whole(p) < -.14 if not bone.startswith('lid') else np.zeros(len(p), bool)
            if seen is not None:
                hidden |= n @ seen < -.1
            q = q[~hidden[q].all(axis=1)]
            used, q = np.unique(q, return_inverse=True)
            yield p[used], q.reshape(-1, 4), n[used], np.eye(len(self.bones))[np.full(len(used), self.bones.index(bone))], np.full(len(used), ink)

    def fur(self, places, quads, normal, much):
        """Short hair on its head, neck and legs, two from each root. Where its line is they are pale, so the line has no hard edge."""
        dice = self.dice
        a, b, c, d = (places[quads[:, k]] for k in range(4))
        size = (np.linalg.norm(np.cross(b - a, c - a), axis=1) + np.linalg.norm(np.cross(c - a, d - a), axis=1)) / 2
        middle = (a + b + c + d) / 4
        bone = much[quads[:, 0]].argmax(axis=1)
        is_head = np.isin(bone, [self.bones.index(name) for name in ('head', 'ear_l', 'ear_r')])
        is_ear = np.isin(bone, [self.bones.index('ear_l'), self.bones.index('ear_r')])
        wants = size * np.where(is_head, 30, np.where(middle[:, 2] > .4, 14, 7)) * np.where(normal[quads].mean(axis=1)[:, 1] < -.6, 0, 1) * (middle[:, 1] > .45)
        count = np.diff(np.floor(np.cumsum(wants) + dice.random()), prepend=0).astype(int)
        which = np.repeat(np.arange(len(quads)), count)
        s_, t_ = dice.random((2, len(which), 1))
        at = (1 - s_) * (1 - t_) * a[which] + s_ * (1 - t_) * b[which] + s_ * t_ * c[which] + (1 - s_) * t_ * d[which]
        up, hangs, on_head = normal[quads[which, 0]], much[quads[which, 0]], is_head[which]
        stays = (np.min([np.linalg.norm(at - self.eye_at(d), axis=1) for _, d in SIDES], axis=0) > EYE + .06) & (np.linalg.norm(at - SNOUT, axis=1) > .55)
        at, up, hangs, on_head = (v[stays] for v in (at, up, hangs, on_head))
        n = len(at)
        way = np.where(on_head[:, None], vec(0, -.05, -1), vec(0, -.9, -.5)) + np.column_stack([at[:, 0] * .25, np.zeros(n), np.zeros(n)]) + dice.normal(0, .22, (n, 3))
        way -= up * (way * up).sum(axis=1, keepdims=True)
        way /= np.maximum(np.linalg.norm(way, axis=1, keepdims=True), 1e-6)
        aside = np.cross(up, way)
        long = np.where(on_head, np.interp(at[:, 2], (1.8, 3.6, 4.4), (.52, .32, .18)), .42) * (.7 + .6 * dice.random(n))
        long = np.where(is_ear[which][stays], .11, long)
        wide, rows = .055 + .03 * dice.random(n), []
        for side in (-1, 1):
            far = long * (.7 + .6 * dice.random(n))
            rows += [at - way * (.1 * far)[:, None] - up * .03 + aside * (side * wide)[:, None], at + way * far[:, None] + up * (far * .24 * (.3 + dice.random(n)))[:, None] + aside * (side * .2 * far)[:, None]]
        pale = np.clip(self.line_at(at) + dice.normal(0, .05, n), 0, 1)
        # Its cheeks are paler than its neck, and around an eye it is palest, or nobody sees at night where it looks. Its ears have a pale edge.
        by_eye = np.min([np.linalg.norm(at - self.eye_at(d), axis=1) for _, d in SIDES], axis=0)
        face = on_head * soft(2.2, 3.0, at[:, 2])
        tip = .20 + .06 * face + .05 * face * soft(1.05, .55, by_eye) + .55 * is_ear[which][stays] * soft(.62, .82, at[:, 1] - self.at['ear_l'][1]) + .05 * tones(at, 4) + dice.normal(0, .035, n)
        root = tip * .55
        root, tip = root + (.82 - root) * pale, tip + (.97 - tip) * pale
        lit = up + .35 * UP
        lit /= np.linalg.norm(lit, axis=1, keepdims=True)
        corner = np.stack(rows, axis=1).reshape(-1, 3)
        colour = RUN + np.round(np.clip(np.stack([root, tip, root, tip], axis=1), 0, 1) * (STEPS - 1)).astype(int).reshape(-1)
        return corner, np.arange(4 * n).reshape(n, 4), np.repeat(lit, 4, axis=0), self.three(np.repeat(hangs, 4, axis=0), 2), colour

    def grass(self):
        """Dry grass grows in tufts from both sides of its spine, hangs down almost to its paws, and hides half of its legs. The outer end of each blade hangs on a bone of its own side, and with these its coat stands up."""
        dice = self.dice
        trunk = together([limb(a, b, t, u) for a, b, t, u in zip(SPINE, SPINE[1:], THICK, THICK[1:])], .6)

        def on_back(part, around):
            where = np.linspace(0, 1, len(SPINE))
            along = np.column_stack([np.interp(part, where, [q[k] for q in SPINE]) for k in range(3)])
            radius = np.interp(part, where, THICK)
            along[:, 2] += np.minimum(part, 0) * 6          # over its rump
            return on(trunk, along + np.column_stack([np.sin(around) * radius, np.cos(around) * radius, np.zeros(len(part))]), -.03)
        tufts, each = 156, 7
        part = ((np.arange(tufts) * .618034) % 1) ** 1.12 * 1.14 - .14
        around = np.sign(dice.random(tufts) - .5) * np.where(dice.random(tufts) < .45, dice.uniform(.02, .45, tufts), dice.uniform(.3, 1.55, tufts))
        way = np.column_stack([np.sign(around) * (1.1 - .3 * np.abs(around)), -.25 - .7 * np.abs(around), np.full(tufts, -.55)]) + dice.normal(0, .20, (tufts, 3))
        tone, size = dice.normal(0, .07, tufts), .8 + .4 * dice.random(tufts)
        part, around, way, tone, size = (np.repeat(v, each, axis=0) for v in (part, around, way, tone, size))
        n = tufts * each
        part, around = np.minimum(part + dice.normal(0, .022, n), 1), around + dice.normal(0, .07, n)
        long = size * (1.35 + .75 * dice.random(n)) * np.interp(np.abs(around), (0, .8, 1.5), (1.15, 1, .8)) * np.interp(part, (0, .75, 1), (1, .95, .7))
        yield self.blades(trunk, on_back(part, around), way + dice.normal(0, .13, (n, 3)), long, .075 + .045 * dice.random(n), .10 + .20 * dice.random(n) ** 2, .30 + .5 * tone, .66 + tone + .18 * dice.random(n), .55 * np.abs(around), np.clip(around, -1.5, 1.5), part > .52)
        # A few blades always stand, as on a tussock in a field
        n = 11
        part, around = dice.uniform(.05, .85, n), dice.normal(0, .18, n)
        yield self.blades(trunk, on_back(part, around), np.column_stack([dice.normal(0, .5, n), np.full(n, .2), np.full(n, -.9)]), 1.3 + .7 * dice.random(n), np.full(n, .06), 1.3 + .8 * dice.random(n), np.full(n, .38), np.full(n, .86), .9 + .4 * dice.random(n), around, part > .52, 4)
        # Its tail is a tuft that stands up.
        n, root = 90, self.at['tail']
        stalk = limb(root, root + (0, .75, -.95), .42, .26)
        at = on(stalk, root + vec(0, .5, -.65) * (.3 + 1.0 * dice.random((n, 1))) + dice.normal(0, .3, (n, 3)), -.02)
        p, q, l, m, c = self.blades(stalk, at, np.column_stack([dice.normal(0, .35, n), np.full(n, 1.), np.full(n, -.9)]), 1.0 + .9 * dice.random(n), np.full(n, .07), .15 + .35 * dice.random(n), np.full(n, .34), .6 + .3 * dice.random(n), np.zeros(n), np.zeros(n), np.zeros(n, bool))
        yield p, q, l, np.eye(len(self.bones))[np.full(len(p), self.bones.index('tail'))], c

    def blades(self, shape, at, way, long, wide, lifts, root, tip, falls, around, ahead, pieces=3):
        n, rows, p, aside = len(at), [], at.copy(), None
        for k in range(pieces + 1):
            part = k / pieces
            up = surface_way(shape, p)
            flat = way - up * (way * up).sum(axis=1, keepdims=True)
            flat /= np.maximum(np.linalg.norm(flat, axis=1, keepdims=True), 1e-6)
            aside = np.cross(up, flat) if aside is None else aside
            light = up if k == 0 else light
            middle = p + up * (lifts * part ** 1.5)[:, None] - UP * (falls * part ** 2)[:, None]
            w = (wide * (1 - .85 * part))[:, None]
            rows += [middle - aside * w, middle + aside * w]
            step_ = flat - UP * (.5 * part * np.abs(np.sin(around)))[:, None]
            p = p + step_ * (long / pieces)[:, None]
            inside = shape(p) < .04
            p[inside] = on(shape, p[inside], .04)
        lit = light + .45 * UP + self.dice.normal(0, .07, (n, 3))
        lit /= np.linalg.norm(lit, axis=1, keepdims=True)
        corner, count = np.stack(rows, axis=1).reshape(-1, 3), 2 * (pieces + 1)
        quads = np.vstack([np.arange(n)[:, None] * count + (2 * k, 2 * k + 1, 2 * k + 3, 2 * k + 2) for k in range(pieces)])
        tone = np.stack([root + (tip - root) * (k // 2 / pieces) ** .8 for k in range(count)], axis=1)
        # How much it follows its root, and how much the two bones of the coat above and beside it
        index = self.bones.index
        apart = np.stack([shape_(at) for _, shape_, _ in self.lumps], axis=1)
        mine = np.zeros((n, len(self.bones)))
        for i, (bone, _, _) in enumerate(self.lumps):
            mine[:, bone] = np.maximum(mine[:, bone], np.exp(-(apart[:, i] - apart.min(axis=1)) / .38))
        loose, high = np.zeros((n, len(self.bones))), np.cos(around) ** 2
        for where, which in ((~ahead, 'rear'), (ahead, 'fore')):
            loose[where, index(f'coat_{which}_top')] = high[where]
            for s, d in SIDES:
                here = where & (around * d > 0)
                loose[here, index(f'coat_{which}_{s}')] = 1 - high[here]
        weights = np.stack([self.three(self.three(mine, 3 if k < 2 else 2 if k < 4 else 1) * (1 - f) + loose * f) for k in range(count) for f in [.92 * (k // 2 / pieces) ** 1.2]], axis=1).reshape(-1, len(self.bones))
        return corner, quads, np.repeat(lit, count, axis=0), weights, RUN + np.round(np.clip(tone, 0, 1) * (STEPS - 1)).astype(int).reshape(-1)

    def eye_at(self, d):
        return HEAD + vec(.72 * d, .16, 1.06)

    def palette(self):
        return np.array(list(INKS.values()) + on_run(COLOURS, np.linspace(0, 1, UNDER)) + on_run(COLOURS, np.linspace(0, 1, STEPS)), float)

    def seen_ink(self):
        ink = self.body()[4]
        return np.where(ink < RUN, ink, ink - RUN + len(INKS) + UNDER)

    def put(self, folder, name='tussock'):
        for what, picture in zip(('colour', 'shape'), pictures(list(INKS.values()) + on_run(COLOURS, np.linspace(0, 1, UNDER)), COLOURS)):
            clay.png(folder / f'{name}-{what}.png', picture)
        write(self, folder / f'{name}.glb', name)

    def shrink(self):
        self.body()
        self.at = {name: at * SMALL for name, at in self.at.items()}
        for m in self.moves:
            m['poses'] = [(q, t * SMALL, s_, joint * SMALL, world) for q, t, s_, joint, world in m['poses']]
            m['ahead'] *= SMALL


# --- Its body --------------------------------------------------------------------------------------------------------------

FORE = {s: (vec(.92 * d, 1.80, 1.15), vec(1.12 * d, 1.05, .80), vec(1.08 * d, .42, 1.15), vec(1.08 * d, .10, 1.45)) for s, d in SIDES}
HIND = {s: (vec(.90 * d, 1.90, -2.35), vec(1.22 * d, 1.13, -1.75), vec(1.18 * d, .42, -2.55), vec(1.18 * d, .10, -2.20)) for s, d in SIDES}


def made():
    r = Tussock()
    r.bone('root', None, (0, 2.25, -2.4))
    r.bone('waist', 'root', (0, 2.45, -1.1))
    r.bone('chest', 'waist', (0, 2.3, .2))
    r.bone('head', 'chest', (0, 2.2, 1.65))
    r.bone('tail', 'root', (0, 2.70, -4.05))
    for s, d in SIDES:
        r.bone('ear_' + s, 'head', HEAD + (1.16 * d, .66, -.28))
        r.bone('lid_' + s, 'head', r.eye_at(d))
    for s, d in SIDES:
        for names, parent, places, bends in ((('arm_', 'fore_', 'hand_'), 'chest', FORE[s], -1), (('thigh_', 'shin_', 'foot_'), 'root', HIND[s], 1)):
            for name, last, at in zip(names, (parent, names[0] + s, names[1] + s), places):
                r.bone(name + s, last, at)
            r.leg(names[0] + s, *(name + s for name in names), places[3], bends)
    for which, parent in (('rear', 'root'), ('fore', 'chest')):
        for side in COAT:
            r.bone(f'coat_{which}_{side}', parent, r.at[parent])

    r.lump('root', limb(SPINE[0], SPINE[1], THICK[0], THICK[1]))
    r.lump('waist', limb(SPINE[1], SPINE[2], THICK[1], THICK[2]))
    r.lump('chest', limb(SPINE[2], SPINE[3], THICK[2], THICK[3]))
    r.lump('head', together([limb(SPINE[3] + (0, 0, .3), HEAD, 1.05, 1.15), ball(HEAD + (0, .06, .05), (1.48, 1.22, 1.30)), ball(HEAD + (0, -.34, .62), (1.20, .80, .92)), limb(HEAD + (0, -.26, .7), SNOUT, .78, .46)], .35))
    r.lump('tail', limb(r.at['tail'] + (0, -.1, .3), r.at['tail'] + (0, .75, -.95), .44, .24))
    for s, d in SIDES:
        r.lump('ear_' + s, ball(r.at['ear_' + s] + (.26 * d, .26, .05), (.60, .62, .26)))
        for names, (a, b, c, tip), thick in ((('arm_', 'fore_', 'hand_'), FORE[s], (.62, .50, .40)), (('thigh_', 'shin_', 'foot_'), HIND[s], (.82, .56, .40))):
            r.lump(names[0] + s, limb(a, b, thick[0], thick[1]))
            r.lump(names[1] + s, limb(b, c, thick[1], thick[2]))
            r.lump(names[2] + s, limb(c, tip + (0, .20, .18), thick[2], .36, flat=.8, over=(0, 1, 0)))
            for k in (-1, 0, 1):
                start = tip + (k * .24, .20, .38 - .05 * abs(k))
                r.stone(names[2] + s, limb(start, start + (.03 * k, -.12, .20), .11, .07), 'claw', start, .7, .10)
        eye, out = r.eye_at(d), unit(vec(.80 * d, .28, .55))
        r.stone('head', ball(eye, EYE), 'eye', eye, EYE + .15, .13)
        light = eye + unit(out + vec(.30, .50, 0)) * (EYE - .03)
        r.stone('head', ball(light, .075), 'glint', light, .2, .055, out)
    r.stone('head', ball(SNOUT + (0, .14, .34), (.33, .25, .22)), 'nose', SNOUT + (0, .14, .3), .6, .10)
    for s, d in SIDES:                          # a mouth that one sees only from near
        mouth = [SNOUT + (.03 * d, -.22, .40), SNOUT + (.34 * d, -.30, .05), SNOUT + (.72 * d, -.26, -.45)]
        r.stone('head', together([limb(a, b, .045) for a, b in zip(mouth, mouth[1:])], .02), 'nose', mouth[1], .7, .08)
    lids(r)
    moves(r)
    r.shrink()
    return r


def lids(r):
    """Shut, one sees a dark line with a bow."""
    for s, d in SIDES:
        eye, way = r.eye_at(d), unit(vec(.80 * d, .28, .55))
        aside = unit(np.cross(UP, way))
        above = np.cross(way, aside)
        line = [eye + (EYE + .10) * unit(way + aside * k - above * (.30 - .5 * k * k)) for k in (-.9, -.45, 0, .45, .9)]
        r.hard.append(('lid_' + s, ball(eye, EYE + .07), int(r.shade(.15)), eye - EYE - .2, eye + EYE + .2, .2, way))
        r.stone('lid_' + s, together([limb(a, b, .07) for a, b in zip(line, line[1:])], .03), 'eye', line[2], .7, .09, way)


# --- How it holds itself ---------------------------------------------------------------------------------------------------

def pose(r, at=(0, 0, 0), root=(0, 0, 0), waist=(0, 0, 0), chest=(0, 0, 0), head=(0, 0, 0), tail=(0, 0), ears=0, shut=0, coat=.0, blown=(0, 0, 0), flat=0, fore=((0, 0, 0),) * 2, hind=((0, 0, 0),) * 2, **arms):
    """`root`, `waist`, `chest`, `head`: down, to the left, and over to the left, in degrees. `coat`: how far its grass stands up, from 0 to 1. `fore`, `hind`: for each leg how far it is ahead, up, and how far its heel is up. None: it hangs.
    `blown`: so far the loose ends of its grass go to the left, up and ahead. `flat`: how far it lies on the ground, where its grass spreads out to both sides and does not go into the ground."""
    rest = dict(r.at)
    for s, d in SIDES:
        r.at['lid_' + s] = r.at['lid_' + s] - unit(vec(.80 * d, .28, .55)) * .62 * (1 - shut)
    for which in ('rear', 'fore'):
        # Outwards, and ahead again, for it lies backwards
        for side, way in (('top', vec(0, 2.70, 1.60)), ('l', vec(2.60, 1.90, 1.45)), ('r', vec(-2.60, 1.90, 1.45))):
            name = f'coat_{which}_{side}'
            r.at[name] = r.at[name] + way * coat + vec(*blown) + flat * (1 - coat) * vec({'top': 0, 'l': .75, 'r': -.75}[side], {'top': 0}.get(side, 1.15), 0)
    spec = {}
    for s, one, other in zip('lr', fore, hind):
        for name, legs, how in (('arm_' + s, FORE, one), ('thigh_' + s, HIND, other)):
            if how is not None:
                ahead, up, lifts, *more = how
                tip = legs[s][3]
                spec[name] = (tip + vec(more[0] if more else 0, up, ahead), lifts)
    made_ = r.pose(at, feet=spec, root=bent(*root), waist=bent(*waist), chest=bent(*chest), head=bent(*head), tail=bent(-tail[0], tail[1]), ear_l=bent(0, 0, ears), ear_r=bent(0, 0, -ears), **arms)
    r.at = rest
    return made_


def moves(r):
    def stands(u):
        """It breathes, sniffs to both sides with its nose low, and its ears go."""
        air, side = .5 - .5 * np.cos(4 * np.pi * u), bump(.10, .18, .36, .46, u) - bump(.58, .66, .82, .90, u)
        return pose(r, (0, .05 * air, 0), chest=(0, 7 * side, 0), head=(-6 - 6 * abs(side), 26 * side, 6 * side), tail=(4 * air, 10 * wave(3 * u)), ears=6 * bump(.48, .5, .52, .55, u), shut=blinks(u, .07, .5, .93), coat=.04 * air)
    r.move('stands', 4.2, (stands, 64), loop=True)

    def gazes(u):
        """Straight up on its hind legs, nose in the air, and its paws hang before its chest."""
        air, tilt = .5 - .5 * np.cos(4 * np.pi * u), 12 * soft(.05, .2, u) - 12 * soft(.55, .7, u)
        hangs = {f'arm_{s}': bent(88 + 3 * air, 0, 8 * d) for s, d in SIDES} | {f'fore_{s}': bent(-66, 0, 0) for s, _ in SIDES} | {f'hand_{s}': bent(34, 0, 0) for s, _ in SIDES}
        return pose(r, (0, .22 + .05 * air, 1.6), root=(-80, 0, 0), waist=(-4, 0, 0), chest=(4, 0, 0), head=(50 - 2 * air, 0, tilt), tail=(-64, 8 * wave(4 * u)), fore=(None, None), hind=((2.05, 0, 0, .1), (2.05, 0, 0, -.1)), shut=blinks(u, .32, .85), coat=.05, **hangs)
    r.move('gazes', 2.6, (gazes, 40), loop=True)

    def afraid(u):
        """Like a balloon: every blade stands up, its back is round, its head low, and it trembles."""
        shakes = wave(9 * u)
        return pose(r, (.03 * shakes, .12, -.2), root=(6, 0, 0), waist=(6, 0, 0), chest=(4, 0, 0), head=(-14, 0, 1.5 * shakes), tail=(34, 4 * shakes), ears=-22, coat=1 + .05 * shakes, fore=((.25, 0, 0, .1), (.25, 0, 0, -.1)), hind=((.2, 0, 0), (.2, 0, 0)))
    for name in ('stares', 'braces'):        # before something that it is afraid of, and in the wind
        r.move(name, .6, (afraid, 20), loop=True)

    LYING = dict(at=(0, -1.02, 0), root=(2, 6, 0), waist=(3, -8, 0), chest=(2, 8, 4), head=(-4, -10, 4), tail=(-55, 20), fore=((1.35, 0, 0), (1.55, 0, 0)), hind=((-.1, 0, 0, .7), (-1.1, 0, 0, -.7)), flat=1)
    r.move('lies', 1, (lambda u: pose(r, shut=1, **LYING), 1), loop=True)

    def between(a, b, k):
        """From one way of holding itself to another one"""
        return {name: tuple(between_(p, q, k) for p, q in zip(a[name], b[name])) if isinstance(a[name], tuple) else a[name] + (b[name] - a[name]) * k for name in a}

    def between_(p, q, k):
        if not isinstance(p, tuple):
            return p + (q - p) * k
        p, q = (tuple(x) + (0,) * (4 - len(x)) for x in (p, q))
        return tuple(x + (y - x) * k for x, y in zip(p, q))
    STANDING = dict(at=(0, 0, 0), root=(0, 0, 0), waist=(0, 0, 0), chest=(0, 0, 0), head=(-8, 0, 0), tail=(0, 0), fore=((0, 0, 0),) * 2, hind=((0, 0, 0),) * 2, flat=0)

    def add(how, **more):
        for name, extra in more.items():
            how[name] = tuple(x + y for x, y in zip(how[name], extra)) if isinstance(extra, tuple) else how[name] + extra
        return how

    def wakes(u):
        """Its nose is awake before the rest. It pulls in the air, twice and then once for long. The earth cracks along its back, its eyes open, it shakes the rest off from its head to its tail, and stands."""
        sniffs = bump(.03, .045, .055, .07, u) + bump(.085, .10, .11, .125, u) + bump(.15, .19, .24, .29, u)
        lifts, looks, gets_up = soft(.15, .29, u), soft(.42, .47, u), soft(.78, .90, u)
        arches, shakes = bump(.27, .33, .38, .46, u), bump(.60, .65, .73, .79, u)
        how = between(LYING, STANDING, gets_up)
        rolls = [wave(17 * u, -.09 * k) * bump(.60 + .012 * k, .65 + .012 * k, .73 + .012 * k, .79 + .012 * k, u) for k in range(5)]   # It begins at its head.
        add(how, at=(0, .30 * arches + .55 * shakes * (1 - gets_up), 0), root=(3 * arches, 0, 11 * rolls[3]), waist=(7 * arches, 0, 4 * rolls[2]), chest=(5 * arches - 10 * lifts * (1 - gets_up), 0, 9 * rolls[1]),
            head=(-13 * sniffs * (1 - gets_up) - 7 * looks * (1 - gets_up), (9 * wave(6 * u) * lifts * (1 - looks)) + 10 * lifts * (1 - gets_up), 16 * rolls[0] + 8 * looks * (1 - gets_up)), tail=(30 * gets_up * bump(.80, .86, .92, .99, u), 22 * rolls[4]))
        return pose(r, shut=max(1 - soft(.385, .43, u), bump(.515, .525, .53, .545, u), .8 * shakes), ears=-18 * (1 - lifts) + 10 * bump(.44, .46, .50, .54, u), coat=.45 * shakes + .16 * arches, blown=(.5 * rolls[1], 0, 0), **how)
    r.move('wakes', 4.8, (wakes, 184))

    def sees_her(u):
        """It gets up on its hind legs, and all its grass stands up, too: it wants to look large. Then the two look at each other, and the grass lies down little by little."""
        t = 5.6 * u
        k, air = soft(.10, .55, t), .5 - .5 * np.cos(2 * np.pi * t / 1.4)
        coat, tilt = soft(.35, .70, t) * (1 - soft(2.3, 4.7, t)), 13 * soft(3.3, 3.5, t) - 20 * soft(4.75, 4.95, t)
        shakes = wave(9 * t) * coat * .6
        under = soft(.10, .36, t), soft(.26, .55, t)          # Its hind feet come under it, one after the other.
        hangs = {f'arm_{s}': bent(88 - 18 * coat, 0, (8 + 14 * coat) * d) for s, d in SIDES} | {f'fore_{s}': bent(-66 + 22 * coat, 0, 0) for s, _ in SIDES} | {f'hand_{s}': bent(34, 0, 0) for s, _ in SIDES}
        if k < 1:          # its front feet leave the ground
            hangs = {name: bent(*np.array({'arm': (88, 0, 0), 'for': (-66, 0, 0), 'han': (34, 0, 0)}[name[:3]]) * k) for name in hangs}
        return pose(r, (.03 * shakes, .22 * k + .05 * air * k, 1.6 * k), root=(-80 * k, 0, 0), waist=(-4 * k, 0, 0), chest=(4 * k, 0, 0), head=(-8 + 58 * k - 2 * air + 4 * coat, 0, tilt + 1.5 * shakes), tail=(-64 * k, 8 * wave(4 * u)), ears=-20 * coat + 6 * bump(3.3, 3.4, 3.6, 3.8, t),
                    fore=(None, None), hind=((2.05 * under[0], .5 * under[0] * (1 - under[0]) * 4, 0, .1 * k), (2.05 * under[1], .5 * under[1] * (1 - under[1]) * 4, 0, -.1 * k)), shut=blinks(u, .55, .72, .95), coat=max(coat, .05), **hangs)
    r.move('sees_her', 5.6, (sees_her, 168))

    def bounds(u, stance, long, high, ahead):
        """Front feet and hind feet, each pair almost together. Its back bends and stretches with them."""
        fore = [step(u + k, stance, long, high) for k in (.50, .60)]
        hind = [step(u + k, stance, long, high * .8) for k in (0, .08)]
        return [(z + .2, y, lifts) for z, y, lifts in fore], [(z - .1, y, lifts) for z, y, lifts in hind], wave(u, -.10)

    def walks(u):
        fore, hind, rocks = bounds(u, .18, 3.3, .9, 18)
        return pose(r, (0, .30 + .30 * abs(rocks), 0), root=(7 * rocks, 4 * wave(u), 3 * wave(u)), waist=(5 * rocks, -5 * wave(u), 0), chest=(-7 * rocks, 5 * wave(u), 0), head=(-8 - 6 * rocks, -5 * wave(u), -4 * wave(u)), tail=(12 + 10 * rocks, 9 * wave(u)), ears=4 * wave(2 * u),
                    blown=(0, .25 + .30 * wave(u, .2), -.20), coat=.06 + .05 * wave(u, .1), fore=fore, hind=hind)
    r.move('walks', .36, (walks, 20), loop=True, ahead=18)

    def runs(u):
        """Flat out, with its tail straight behind it and its grass laid back."""
        fore, hind, rocks = bounds(u, .15, 3.7, 1.1, 24)
        return pose(r, (0, .25 + .45 * abs(rocks), 0), root=(13 * rocks, 0, 2 * wave(u)), waist=(11 * rocks, 0, 0), chest=(-12 * rocks, 0, 0), head=(-4 - 9 * rocks, 0, -2 * wave(u)), tail=(-38 + 12 * rocks, 5 * wave(u)), ears=-24, blown=(0, .30 + .30 * wave(u, .25), -.75), fore=fore, hind=hind)
    r.move('runs', .28, (runs, 18), loop=True, ahead=24)

    def halts(u):
        """All four feet stand, and the rest of it still comes."""
        k, swings = np.exp(-4.5 * u), np.cos(3 * np.pi * u)
        return pose(r, (0, -.30 * bump(0, .06, .14, .45, u), .35 * k * swings), root=(-5 * k * swings, 0, 0), chest=(7 * k * swings, 0, 0), head=(-8 + 9 * k * swings, 0, 0), tail=(26 * k, 0), blown=(0, .2 * k, .9 * k * swings), fore=((.5 * k, 0, 0), (.3 * k, 0, 0)), hind=((.3 * k, 0, 0), (0, 0, 0)), shut=blinks(u, .6))
    r.move('halts', .9, (halts, 40))

    def waits(u):
        """It has run ahead, and looks back over its shoulder whether she comes."""
        t = 2.4 * u
        k, over = soft(.06, .22, t) - soft(2.1, 2.3, t), 9 * soft(.9, 1.05, t) - 9 * soft(2.05, 2.2, t)
        return pose(r, (0, .04 * np.sin(5 * t), 0), root=(0, 10 * k, 0), waist=(0, 24 * k, 0), chest=(-4 * k, 32 * k, 0), head=(-8 - 9 * k, 52 * k, over), tail=(10 * k, 12 * k * wave(2 * t)), ears=5 * k, fore=((-.2 * k, .5 * bump(.06, .12, .18, .24, t), 0, .5 * k), (.3 * k, 0, 0, .4 * k)), shut=blinks(u, .55))
    r.move('waits', 2.4, (waits, 80))

    def cowers(u):
        """Between her boots, and one sees only grass."""
        shakes = wave(9 * u)
        return pose(r, (.04 * shakes, -.80, -.3), root=(4, 12, 0), waist=(5, 16, 0), chest=(4, 20, 0), head=(14, 24, 2 * shakes), tail=(-20, 40), ears=-30, shut=.45, coat=.85 + .05 * shakes, flat=1, fore=((.3, 0, 0, .2), (.3, 0, 0, -.2)), hind=((.7, 0, 0, .3), (.7, 0, 0, -.3)))
    r.move('hides', .6, (cowers, 20), loop=True)

    # At the fire it lies across her boots, with its nose to the dark. What it hears makes its grass stand up, and nothing else of it moves but its head.
    GUARDING = dict(LYING, head=(-10, 0, 0), chest=(-2, 2, 0), root=(2, 0, 0), waist=(3, -4, 0))

    def guards(u):
        air = .5 - .5 * np.cos(4 * np.pi * u)
        return pose(r, shut=max(.35, blinks(u, .2, .7)), ears=5 * bump(.44, .46, .48, .52, u), blown=(0, .10 * air, 0), **add(dict(GUARDING), at=(0, .06 * air, 0), head=(3 * air, 0, 0), tail=(0, 5 * wave(u))))
    r.move('guards', 4.4, (guards, 64), loop=True)

    def hears(u):
        air, aside = .5 - .5 * np.cos(4 * np.pi * u), 9 * bump(.20, .24, .55, .59, u) - 8 * bump(.62, .66, .92, .96, u)
        return pose(r, ears=8, coat=.80 + .05 * wave(8 * u), **add(dict(GUARDING), at=(0, .30 + .03 * air, 0), chest=(-9, 0, 0), head=(-6, aside, .8 * aside), tail=(50, -14)))
    r.move('hears', 2.2, (hears, 50), loop=True)

    def sleeps(u):
        """Round like a ring, with its nose under its tail"""
        air = .5 - .5 * np.cos(2 * np.pi * u)
        return pose(r, (0, -.98 + .10 * air, 0), root=(2, -16, 0), waist=(3, -24, 0), chest=(3, -30, 0), head=(8, -44, -6), tail=(-50, 46), shut=1, ears=-10, flat=1, blown=(0, .12 * air, 0), fore=((.1, 0, 0, -.9), (.2, 0, 0, -.5)), hind=((.5, 0, 0, -.3), (.5, 0, 0, -.2)))
    r.move('sleeps', 3.6, (sleeps, 24), loop=True)


if __name__ == '__main__':
    folder = pathlib.Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    one = made()
    one.put(folder)
