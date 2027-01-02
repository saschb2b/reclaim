"""The chick that goes with Taper: clay from the ground of the heath, the last water of the land in a dent on its head, and a shoot beside it. python chick.py [SHEET.png]
game/models/living/small.glb, small-colour.png and small-shape.png, and with a name a sheet of its states from the game's camera.

Made to its measure, then shrunk by SMALL. Dry it lies under a crust of earth in three pieces, and that is all one sees of it. Each movement is made with a full dent:
how much water there is, how far the shoot hangs and whether the crust is there comes from the rules, and game/look/figures.cpp puts it on top."""
import pathlib
import sys

import numpy as np

import clay
from clay import step, wave
from rig import LEFT, UP, Rig, ball, bent, frame, limb, pictures, skin, together, turn, unit, vec, write

INK = dict(straw=(252, 198, 108), face=(255, 234, 178), wing=(228, 164, 86), inside=(196, 132, 74), beak=(238, 112, 40), foot=(238, 124, 52), water=(56, 206, 228), glint=(250, 248, 240),
           shoot=(96, 204, 58), leaf=(140, 226, 84), blush=(240, 130, 96), eye=(26, 22, 24), earth=(140, 104, 74), dust=(160, 122, 86))
I = {name: i for i, name in enumerate(INK)}
SMALL = .8
LEAN = 13                                      # The dent leans ahead, and is level when it looks up by that much.
HEAD, ROUND = vec(0, 5.5, .35), vec(2.85, 2.5, 2.65)
DENT = turn(LEFT, LEAN)
ARM, FORE, HAND = 1.5, 1.6, 2.1
LOOKS = -19                                    # It looks up at her, whatever it does.
PIECES = 3                                     # of its crust
SIDES = (('l', 1), ('r', -1))


def soft(a, b, u):
    t = np.clip((u - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def bump(a, b, c, d, u):
    return soft(a, b, u) - soft(c, d, u)


def blinks(u, *when):
    return max(bump(a - .018, a, a + .012, a + .04, u) for a in when)


def in_dent(x, y, z):
    return HEAD + DENT @ (vec(x, y, z) - HEAD)


def from_dent(p):
    return (p - HEAD) @ DENT + HEAD


class Chick(Rig):
    """A soft skin around its lumps. What is hard (the head, eyes, beak, feet) has a skin of its own, so that its edge is clean."""

    def __init__(self):
        super().__init__('small')
        self.hard, self.made = [], None

    def stone(self, bone, shape, ink, at, reach, fine):
        at = np.array(at, float)
        self.hard.append((self.bones.index(bone), shape, I[ink] if isinstance(ink, str) else ink, at - reach, at + reach, fine))

    def body(self, soft_=.35):
        if self.made:
            return self.made
        places, quads, normal = skin(together([shape for _, shape, _ in self.lumps], .7), (-5, -.5, -6), (5, 10, 6), .42)
        far = np.stack([shape(places) for _, shape, _ in self.lumps], axis=1)
        share, much = np.exp(-(far - far.min(axis=1, keepdims=True)) / soft_), np.zeros((len(places), len(self.bones)))
        for i, (bone, _, _) in enumerate(self.lumps):
            much[:, bone] = np.maximum(much[:, bone], share[:, i])
        much[much < .04] = 0
        out = [[places], [quads], [normal], [much / much.sum(axis=1, keepdims=True)], [np.array([ink for _, _, ink in self.lumps])[far.argmin(axis=1)]]]
        count = len(places)
        for bone, shape, ink, low, high, fine in self.hard:
            p, q, n = skin(shape, low, high, fine)
            for to, what in zip(out, (p, q + count, n, np.eye(len(self.bones))[np.full(len(p), bone)], ink(p) if callable(ink) else np.full(len(p), ink))):
                to.append(what)
            count += len(p)
        places, *rest = (np.concatenate(o) for o in out)
        self.made = (places * SMALL, *rest)
        return self.made

    def shrink(self):
        """All of it, when it is finished."""
        self.body()
        self.at = {name: at * SMALL for name, at in self.at.items()}
        for m in self.moves:
            m['poses'] = [(q, t * SMALL, s, joint * SMALL, world) for q, t, s, joint, world in m['poses']]
            m['ahead'] *= SMALL


# --- Its body --------------------------------------------------------------------------------------------------------------

def head_shape(p):
    """A ball, and a dent pressed into it with a thumb: no rim, a soft edge, and not quite round."""
    q = from_dent(p)
    around = np.arctan2(q[:, 2] - HEAD[2], q[:, 0])
    out, dent = ball(HEAD, ROUND)(p), limb((0, 6.7, HEAD[2]), (0, 8.6, HEAD[2]), 1.35, 2.15)(q) - .13 * np.cos(3 * around + .6) - .1 * np.cos(2 * around - .4)
    edge = np.maximum(.8 - np.abs(out + dent), 0)
    return np.maximum(out, -dent) + edge * edge * .3125


def head_ink(p):
    q = from_dent(p)
    around = np.arctan2(q[:, 2] - HEAD[2], q[:, 0])
    in_it = (np.hypot(q[:, 0], q[:, 2] - HEAD[2]) < 1.72 + .1 * np.cos(3 * around + .6)) & (q[:, 1] > 5.3)
    in_face = (np.hypot(p[:, 0] / 2.2, (p[:, 1] - 4.9) / 1.35) < 1) & (p[:, 2] > 1.2)
    return np.where(in_it, I['inside'], np.where(in_face, I['face'], I['straw']))


def crust(k):
    """One of the pieces of earth over it. Together they are a mound with a hollow on top, which is its dent, and one sees cracks between them."""
    a, b = (2 * np.pi * (k + i) / PIECES + .5 for i in (0, 1))
    first, last = vec(np.sin(a), 0, np.cos(a)), vec(np.sin(b), 0, np.cos(b))

    def far(p):
        bumps = .16 * np.sin(1.7 * p[:, 0] + 2.1 * p[:, 2] + k) * np.sin(1.9 * p[:, 1] + 1.3 * p[:, 2])
        crack = .10 + .12 * np.sin(2.3 * p[:, 1] + 1.1 * k)
        mound = ball((0, 1.1, 0), (4.75, 4.5, 4.75))(p) + bumps
        shell = np.maximum(mound, -(mound + .8))
        side = np.maximum(-(p @ np.cross(UP, first)), p @ np.cross(UP, last)) + crack
        return np.maximum(np.maximum(shell, side), np.maximum(-ball((0, 6.2, .1), (2.0, 1.8, 1.95))(p), .1 - p[:, 1]))
    return far


def made():
    r = Chick()
    r.bone('root', None, (0, 2.7, -.2))
    r.bone('head', 'root', (0, 3.9, .2))
    r.bone('tail', 'root', (0, 3.2, -2.0))
    r.bone('water', 'head', in_dent(0, 7.3, 0))
    base = in_dent(1.25, 7.25, -1.45)
    top = base + (0, 1.5, 0)
    r.bone('shoot', 'head', base)
    r.bone('leaves', 'shoot', top)
    r.bone('drop', 'root', (0, 2.7, 0))
    for s, d in SIDES:
        x = 1.75
        for name, parent, long in (('arm_', 'root', ARM), ('fore_', 'arm_' + s, FORE), ('hand_', 'fore_' + s, HAND)):
            r.bone(name + s, parent, (x * d, 3.55, .25))
            x += long
    for s, d in SIDES:
        r.bone('thigh_' + s, 'root', (1.15 * d, 1.7, 0))
        r.bone('shin_' + s, 'thigh_' + s, (1.15 * d, 1.1, .35))
        r.bone('foot_' + s, 'shin_' + s, (1.15 * d, .55, 0))
        r.leg('leg_' + s, 'thigh_' + s, 'shin_' + s, 'foot_' + s, (1.15 * d, .1, 0), -1)
    eyes = {s: unit(vec(.60 * d, -.17, .78)) for s, d in SIDES}
    for s, way in eyes.items():
        r.bone('lid_' + s, 'head', HEAD + way * ROUND * .95)
    for k in range(PIECES):
        r.bone(f'crust_{k}', 'root', (0, .2, 0))

    # A drop of clay with a pinched tail
    r.lump('root', ball((0, 2.75, -.35), (2.05, 1.55, 2.15)), I['straw'])
    r.lump('root', ball((0, 2.7, .55), (1.55, 1.25, 1.4)), I['face'])
    r.lump('tail', limb((0, 3.1, -1.9), (0, 4.5, -3.35), 1.0, .32), I['straw'])
    for s, d in SIDES:
        r.lump('thigh_' + s, limb((1.15 * d, 1.7, 0), (1.15 * d, 1.0, .1), .75, .55), I['straw'])
        toes = [limb((1.2 * d, .45, .5), (1.2 * d + a, .38, 2.0 - .25 * abs(a)), .5, .4) for a in (-.75, 0, .75)]
        r.stone('foot_' + s, together([ball((1.2 * d, .5, .35), (.85, .5, 1.1)), *toes], .25), 'foot', (1.2 * d, .5, .7), 2.2, .3)

    r.stone('head', head_shape, head_ink, HEAD, 3.9, .32)
    r.stone('head', together([limb((0, 4.55, 2.6), (0, 4.45, 3.5), .5, .2, flat=1.3)], .2), 'beak', (0, 4.5, 3.0), 1.2, .2)
    for d in (1, -1):
        at = HEAD + unit(vec(.80 * d, -.42, .5)) * (2.8, 2.3, 2.6) * .97
        r.stone('head', ball(at, (.42, .3, .42)), 'blush', at, .7, .17)
    for s, way in eyes.items():
        at = HEAD + way * ROUND * .95
        r.stone('head', ball(at, .78), 'eye', at, 1.1, .2)
        glint = at + unit(vec(.16 * np.sign(way[0]), .62, .60)) * .78 * .88
        r.stone('head', ball(glint, .234), 'glint', glint, .4, .12)
        r.stone('lid_' + s, ball(at, .95), 'straw', at, 1.2, .22)
        aside = unit(np.cross(UP, way))
        line = [at + .95 * unit(way + a * aside + b * np.cross(way, aside)) for a, b in ((-.7, .5), (0, .22), (.7, .5))]
        r.stone('lid_' + s, together([limb(line[0], line[1], .15), limb(line[1], line[2], .15)], .05), 'eye', at, 1.3, .17)
    r.stone('water', lambda p: ball(HEAD + (0, 1.8, 0), (1.72, .2, 1.72))(from_dent(p)), 'water', in_dent(0, 7.3, 0), (2.3, 1.0, 2.3), .24)
    at = in_dent(-.6, 7.43, 1.0)
    r.stone('water', ball(at, (.5, .09, .2)), 'glint', at, (.9, .4, .5), .12)
    r.stone('drop', ball((0, 2.7, 0), (.42, .5, .42)), 'water', (0, 2.7, 0), .8, .2)
    r.stone('shoot', limb(base - (0, .3, 0), base + (0, 1.7, 0), .24, .15), 'shoot', base + (0, .8, 0), (.6, 1.6, .6), .17)
    for d, long, ink in ((1, 1.0, 'leaf'), (-1, .8, 'shoot')):
        r.stone('leaves', limb(top + (.1 * d, 0, 0), top + (1.35 * d * long, .75 * long, 0), .22, .55 * long, flat=.3, over=(0, 1, 0)), ink, top, 2.2, .2)
    # Wings: arms of clay that fold like those of a bird
    for s, d in SIDES:
        a, b, c = (r.at[name + s] for name in ('arm_', 'fore_', 'hand_'))
        end = c + (HAND * d, 0, 0)
        r.stone('arm_' + s, limb(a, b, .5, .55), 'straw', (a + b) / 2, 1.6, .28)
        r.stone('fore_' + s, limb(b, c, .55, .62), 'straw', (b + c) / 2, 1.7, .28)
        r.stone('hand_' + s, together([limb(c, c + ((HAND - .5) * d, 0, z * .42), .55, .46, flat=.55, over=(0, 1, 0)) for z in (-1.1, 0, 1.1)], .25), 'wing', (c + end) / 2, (2.1, 1.0, 1.7), .28)
    for k in range(PIECES):
        r.stone(f'crust_{k}', crust(k), lambda p: np.where(np.sin(2.9 * p[:, 0] + 1.3 * p[:, 1]) * np.sin(2.3 * p[:, 2] - p[:, 1]) > .35, I['dust'], I['earth']), (0, 2.7, 0), (5.4, 3.6, 5.4), .78)
    moves(r)
    r.shrink()
    return r


# --- How it holds itself ---------------------------------------------------------------------------------------------------

# Which way each part of a wing goes, and which way its upper side looks
FOLDED = ((.45, -.45, -.8), (.25, -.35, .9), (.12, -.55, -.85)), ((1, .2, 0), (1, .2, 0), (1, .25, 0))
COVERS = ((.62, .80, .15), (-.28, 1, .12), (-.99, .16, .10)), ((.7, -.7, 0), (1, -.1, 0), (.42, 1, 0))
SPREAD = ((.9, .1, -.1), (.95, .1, -.1), (.95, .0, -.25)), ((0, 1, 0),) * 3


def wings_of(whole, kinds):
    """For each wing how far it covers the dent, how far it spreads, and how high that is in degrees."""
    out = {}
    for (s, d), (covers, spreads, up) in zip(SIDES, kinds):
        last, rise = whole, bent(0, 0, up)
        for i, name in enumerate(('arm_', 'fore_', 'hand_')):
            along, over = (unit((vec(*FOLDED[k][i]) * max(0, 1 - covers - spreads) + vec(*COVERS[k][i]) * covers + rise @ vec(*SPREAD[k][i]) * spreads) * (d, 1, 1)) for k in (0, 1))
            want = whole @ frame(along, over) @ frame(vec(d, 0, 0), UP).T
            out[name + s] = last.T @ want
            last = want
    return out


def pose(r, high=0, ahead=0, pitch=0, tilt=0, around=0, head=(0, 0, 0), rise=0, out=0, wings=(0, 0, 0), shoot=(0, 0), tail=(0, 0), slosh=(0, 0), feet=((0, 0, 0),) * 2, drop=None, shut=0, flows=9, breaks=0, sinks=0):
    """`wings`: one for both or one for each (wings_of). `shut`: how far its eyes are. `flows`: so many degrees at most the water stays level while its head leans.
    `breaks`, `sinks`: how far the crust has come off it, and how far it is in the ground again."""
    rest = dict(r.at)
    wings = wings if isinstance(wings[0], tuple) else (wings, wings)
    for name in ('head', 'water', 'shoot', 'leaves', 'lid_l', 'lid_r'):
        r.at[name] = r.at[name] + (0, rise, out)
    for (s, d), (covers, _, _) in zip(SIDES, wings):
        r.at['lid_' + s] = r.at['lid_' + s] - unit(vec(.60 * d, -.17, .78)) * 1.9 * (1 - shut)
        for name in ('arm_', 'fore_', 'hand_'):
            r.at[name + s] = r.at[name + s] + vec(.6 * d, 1.3 + rise, .1) * covers
    if drop is not None:
        r.at['drop'] = vec(*drop)
    root, neck = bent(pitch, around, tilt), bent(*head)
    normal, up = DENT @ UP, (root @ neck).T @ UP
    axis = np.cross(normal, up)
    size = np.linalg.norm(axis)
    level = turn(axis / size, min(.6 * np.degrees(np.arcsin(min(size, 1))), flows)) if size > 1e-4 else np.eye(3)
    pieces = {}
    for k in range(PIECES):
        way = 2 * np.pi * (k + .5) / PIECES + .5
        falls = vec(np.sin(way), 0, np.cos(way))
        r.at[f'crust_{k}'] = r.at[f'crust_{k}'] + falls * 2.6 * breaks - (0, high + 4.5 * sinks, 0)
        pieces[f'crust_{k}'] = root.T @ turn(np.cross(UP, falls), 62 * breaks)
    spec = {f'leg_{s}': ((1.15 * d, .1 + y, z), lifts) for (s, d), (z, y, lifts) in zip(SIDES, feet)}
    made_ = r.pose((0, high, ahead), feet=spec, root=root, head=neck, water=level @ bent(slosh[0], 0, slosh[1]), tail=bent(-tail[0], tail[1]), shoot=bent(shoot[0], 0, shoot[1]),
                   leaves=bent(shoot[0] * .7, 0, shoot[1] * .7), **wings_of(root, wings), **pieces)
    r.at = rest
    return made_


# --- What it does ----------------------------------------------------------------------------------------------------------

LIES = dict(high=-1.15, head=(-13, 0, 0), rise=-1.55, tail=(-38, 0), feet=((.3, 0, 0),) * 2, shut=1)


def moves(r):
    def stands(u):
        """It breathes twice, moves its weight, and looks round."""
        side, other, air, leg = bump(.08, .13, .30, .36, u), bump(.60, .66, .82, .88, u), .5 - .5 * np.cos(4 * np.pi * u), bump(.44, .47, .50, .53, u)
        return pose(r, high=-.18 + .34 * air, tilt=5 * side - 5 * other, head=(LOOKS + 5 * air, 32 * side - 26 * other, 11 * side - 12 * other), rise=.16 * air, slosh=(3 * wave(3 * u), 4 * wave(2 * u)),
                    wings=(0, .07 + .07 * air + .25 * leg * abs(wave(14 * u)), -22 + 14 * air), shoot=(7 * wave(2 * u, .1), 9 * wave(u) + 8 * side), tail=(8 * air, 20 * leg * wave(16 * u)),
                    feet=((0, 0, 0), (0, .8 * leg, 10 * leg)), shut=blinks(u, .07, .40, .58, .93))
    r.move('stands', 4.2, (stands, 64), loop=True)

    def hops(u):
        """Both feet, one a little before the other, and its wings help."""
        feet = [step(u + k, .24, 4.4, 2.0) for k in (0, .12)]
        up = max(0, wave(u, -.26))
        return pose(r, high=1.8 * up - .35 * (1 - up), pitch=9 - 9 * wave(u, .1), tilt=3 * wave(u), head=(LOOKS - 4 + 5 * wave(u, .2), 0, -5 * wave(u)), rise=-.15 + .3 * up, wings=(0, .34 + .14 * up, 30 * wave(u, -.1)),
                    slosh=(6 * wave(u, .2), 5 * wave(u)), shoot=(-24 + 22 * wave(u, .35), 6 * wave(u)), tail=(16 * wave(u, .3), 0), feet=feet)
    r.move('walks', .36, (hops, 20), loop=True, ahead=19)

    def runs(u):
        """One foot after the other, and both wings over its water."""
        feet = [step(u + k, .32, 5.0, 1.6) for k in (0, .5)]
        return pose(r, high=.4 * abs(wave(u)) - .25, pitch=15, tilt=8 * wave(u), around=-7 * wave(u), head=(LOOKS - 8, 5 * wave(u), -5 * wave(u)), out=.2, wings=(1, 0, 0), slosh=(5 * wave(2 * u), 6 * wave(u)),
                    shoot=(-44 + 12 * wave(2 * u), 0), tail=(8 * wave(2 * u), 12 * wave(u)), feet=feet)
    r.move('runs', .26, (runs, 16), loop=True, ahead=16)

    def halts(u):
        """Its feet stand, and the water does not yet."""
        k, fall = np.exp(-4.2 * u), np.clip((u - .05) / .42, 0, 1)
        drop = (.5 + .6 * fall, 7.9 + 4 * fall - 11.6 * fall * fall, 2.2 + 3.6 * fall) if .04 < u < .47 else None
        return pose(r, high=-.5 * bump(0, .06, .12, .4, u), pitch=20 * k * np.cos(3.2 * np.pi * u), head=(LOOKS + 12 * k * np.cos(3.2 * np.pi * u - .9), 0, 5 * k * wave(2 * u)), wings=(0, .55 * k + .06, 20 * k),
                    slosh=(13 * k * np.cos(6 * np.pi * u), 9 * k * wave(3 * u)), shoot=(44 * k * np.cos(4.4 * np.pi * u), 8 * k * wave(2 * u)), tail=(24 * k, 0), feet=((.5 * k, 0, 0), (-.3 * k, 0, 0)), drop=drop, shut=blinks(u, .55))
    r.move('halts', 1.1, (halts, 50))

    def covers(u):
        return pose(r, high=-.8 + .05 * wave(3 * u), pitch=5, tilt=1.5 * wave(3 * u), head=(LOOKS + 4, 0, 2 * wave(4 * u)), rise=-.3, wings=(1, 0, 0), slosh=(4 * wave(4 * u), 4 * wave(3 * u)),
                    shoot=(6 * wave(3 * u), -44 + 14 * wave(2 * u)), tail=(-12, 8 * wave(4 * u)), feet=((.4, 0, 0),) * 2)
    for name in ('braces', 'hides'):           # in the wind, and behind her
        r.move(name, .6, (covers, 20), loop=True)

    def gazes(u):
        """Up at her, first with its head to one side and then to the other."""
        air, tilt = .5 - .5 * np.cos(4 * np.pi * u), 15 * soft(.05, .2, u) - 15 * soft(.55, .7, u)
        return pose(r, high=-.05 + .3 * air, pitch=-5, head=(LOOKS - 11, 0, tilt), rise=.1 + .15 * air, wings=(0, .1 + .12 * air, -20 + 12 * air), slosh=(3 * wave(2 * u), 3 * wave(u)),
                    shoot=(6 * wave(2 * u), 9 * wave(u, .1)), tail=(8, 16 * wave(7 * u)), shut=blinks(u, .32, .40, .85))
    r.move('gazes', 2.6, (gazes, 40), loop=True)
    r.move('stares', .6, (lambda u: gazes(.2 * u), 12))

    def shows(u):
        """It sits down before what it has found, and one wing points there."""
        return pose(r, high=-1.15 + .08 * wave(u), head=(LOOKS + 24, 20, 10), rise=-.7, wings=((0, 0, 0), (.9, 0, 0)), shoot=(0, 8 * wave(u)), feet=((.9, 0, 0),) * 2)
    r.move('shows', 3, (shows, 16), loop=True)

    def gives(u):
        """It leans over, two drops run out of the dent, and it shakes itself."""
        over, shakes = soft(.06, .24, u) - soft(.66, .80, u), bump(.82, .86, .92, .99, u)
        drop = None
        for begins in (.26, .46):
            fall = (u - begins) / .15
            if 0 <= fall <= 1:
                drop = (.2, 6.5 - 3.6 * fall * fall, 4.3 + .9 * fall)
        return pose(r, high=.25 * over, ahead=.4 * over, pitch=24 * over, head=(LOOKS + 50 * over, 0, 16 * shakes * wave(9 * u)), out=.5 * over, wings=(0, .1 + .35 * over + .3 * shakes, -14 + 20 * over), slosh=(4 * wave(3 * u), 0), flows=9 + 13 * over,
                    shoot=(30 * over, 18 * shakes * wave(9 * u, .2)), tail=(26 * over, 24 * shakes * wave(9 * u)), feet=((.3 * over, 0, 0), (-.3 * over, 0, 0)), drop=drop, shut=max(bump(.28, .33, .56, .62, u), blinks(u, .9)))
    r.move('gives', 2.8, (gives, 84))

    def sleeps(u):
        """With water in its dent, so its head stays level even now."""
        air = .5 - .5 * np.cos(2 * np.pi * u)
        return pose(r, high=-1.25 + .18 * air, head=(-13, 0, 7), rise=-.95 + .22 * air, wings=(0, .05 * air, -25), slosh=(1.5 * wave(u), 0), shoot=(20, 26 + 5 * air), tail=(-8 + 6 * air, 0), feet=((.9, 0, 0),) * 2, shut=1)
    r.move('sleeps', 3.6, (sleeps, 24), loop=True)

    # Dry, it is a piece of the heath. This one does not breathe.
    r.move('lies', 1, (lambda u: pose(r, **LIES), 1), loop=True)

    def wakes(u):
        """The sip runs in. One crack, and the earth falls off it. It opens its eyes, looks at her, and gets up."""
        breaks, sinks = .10 * soft(.20, .24, u) + .90 * soft(.34, .46, u) ** 2, soft(.50, .68, u)
        k = soft(.34, .44, u)                  # out of the earth
        gets_up, shakes = soft(.70, .84, u), bump(.44, .48, .54, .60, u)
        mixed = {name: a + (b - a) * k for name, a, b in (('high', LIES['high'], -1.0), ('rise', LIES['rise'], -.5))}
        return pose(r, high=mixed['high'] + gets_up * (.82 + .5 * bump(.74, .80, .84, .94, u)), rise=mixed['rise'] + .5 * gets_up, tilt=7 * shakes * wave(12 * u) + 1.5 * bump(.18, .21, .26, .32, u) * wave(20 * u),
                    head=(-13 + (LOOKS - 11 + 13) * soft(.60, .72, u), 0, 14 * shakes * wave(12 * u, .2) + 13 * bump(.86, .92, .98, 1, u)), wings=(0, .5 * shakes + .3 * bump(.72, .78, .84, .94, u), 10 + 20 * wave(12 * u) * shakes),
                    slosh=(9 * bump(.08, .12, .2, .3, u) * wave(10 * u), 8 * shakes * wave(9 * u)), shoot=(14 * shakes * wave(9 * u), 10 * shakes * wave(7 * u)), tail=(-38 + 46 * k, 20 * shakes * wave(14 * u)),
                    feet=((.3 + .6 * k - .9 * k * gets_up, 0, 0),) * 2, shut=1 - soft(.58, .64, u) + bump(.66, .675, .685, .70, u), breaks=breaks, sinks=sinks)
    r.move('wakes', 3.4, (wakes, 110))


if __name__ == '__main__':
    chick = made()
    for name_, picture in zip(('colour', 'shape'), pictures(list(INK.values()))):
        clay.png(clay.TO / f'small-{name_}.png', picture)
    write(chick, clay.TO / 'small.glb', 'small')
    if len(sys.argv) > 1:
        from PIL import Image

        import look
        corners, quads_, normal_, much_, ink_ = chick.body()

        def seen(move, part, turned):
            poses = next(m['poses'] for m in chick.moves if m['name'] == move)
            places_, way_ = look.bent_to(chick, chick.body(), poses[round(part * (len(poses) - 1))])
            gone = ({'water', 'glint'} if move == 'lies' else set()) | ({'earth', 'dust'} if move not in ('lies', 'wakes') or part > .68 else set())  # as figures.cpp has it
            stays = ~np.isin(ink_[quads_[:, 0]], [I[name] for name in gone])
            return look.picture(places_, quads_[stays], way_, ink_, turned, 15, (15, 14), .66, palette=np.array(list(INK.values()), float))
        rows = [[('lies', 0, 20), ('lies', 0, 140), ('wakes', .3, 20), ('wakes', .42, 20), ('wakes', .5, 20), ('wakes', .7, 20), ('wakes', 1, 20)], [('stands', 0, t) for t in (0, 45, 90, 180)] + [('stands', .2, 20), ('gazes', .3, 30), ('sleeps', .5, 20)],
                [('walks', .1, 45), ('walks', .5, 45), ('runs', .2, 45), ('braces', .2, 30), ('halts', .2, 45), ('shows', .2, 20), ('stares', 1, 60)], [('gives', part, 60) for part in (0, .2, .3, .38, .5, .6, .88)]]
        Image.fromarray(np.vstack([np.hstack([seen(*one) for one in row]) for row in rows])).save(pathlib.Path(sys.argv[1]))
