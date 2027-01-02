"""Last sip, the flat one of the three small ones: a beaver kit out of wet clay, with a bowl in its lap and the last water of the lake in it. python sip.py FOLDER
FOLDER gets sip.glb with its pictures. Dry it is a lump, and that is sip-dry from lumps.py.

It learns from a beaver kit (docs/research/choosing-a-companion.md): a pear that sits, a broad blunt head without a neck, small ears far back, two hands that hold something before its chest all the time, and a flat tail on the ground behind it."""
import pathlib
import sys

import numpy as np

from awake import SIDES, Awake
from chick import blinks, bump, soft
from clay import wave
from lumps import cut, scales, tones
from rig import UP, ball, bent, limb, skin, together, unit, vec

INKS = dict(eye=(16, 13, 14), glint=(214, 220, 214), nose=(38, 31, 29), claw=(66, 56, 49), tooth=(150, 112, 62), water=(44, 60, 70), shallow=(70, 76, 70))
# Clay: dark where it is wet, and pale where it begins to dry
COLOURS = ((0, (20, 14, 11)), (.25, (46, 31, 22)), (.5, (80, 56, 38)), (.75, (122, 92, 64)), (1, (166, 138, 104)))
HEAD = vec(0, 4.95, -.15)
EYE = .42
BOWL, WIDE = vec(0, 2.55, 1.50), (1.62, 1.62, 1.42)        # the ball that is missing in it
RIM, LEVEL = 2.22, 1.98
TAIL = vec(0, .95, -1.9)


def hollow(p):
    """What is missing in its bowl. Above the rim is its belly."""
    return np.maximum(ball(BOWL, WIDE)(p), p[:, 1] - RIM - .12)


class Sip(Awake):
    def __init__(self, seed=9):
        super().__init__('sip', INKS, COLOURS, seed, 80)

    def eye_at(self, d):
        return HEAD + vec(1.20 * d, .26, 1.00)

    def is_of(self, bone, *names):
        return np.isin(bone, [i for i, name in enumerate(self.bones) if name.split('_')[0] in names])

    def skin_ink(self, p, n, bone):
        in_bowl = soft(.25, .05, hollow(p)) * soft(RIM + .12, RIM - .12, p[:, 1]) * soft(-.2, .2, ((BOWL - p) * n).sum(axis=1))
        # It dries first where it is highest and where the wind gets to it, in patches with an edge. Below and around its bowl it stays wet.
        high = .30 * n[:, 1] + .55 * tones(p, 21, (1.0, 1.9)) + .12 * tones(p, 22, (3, 5)) - .9 * soft(1.6, .4, p[:, 1]) - .8 * self.is_of(bone, 'bowl', 'fore')
        dry = soft(-.05, .75, high) * ~self.is_of(bone, 'tail', 'flap')
        tone = .40 + .05 * tones(p, 6) + .10 * n[:, 1] - .12 * soft(1.2, .1, p[:, 1]) + .13 * dry
        face = self.is_of(bone, 'head') * soft(.3, 1.2, p[:, 2] - HEAD[2])
        by_eye = np.min([np.linalg.norm(p - self.eye_at(d), axis=1) for _, d in SIDES], axis=0)
        tone = tone + .06 * face + .16 * soft(1.45, .85, np.linalg.norm((p - HEAD - (0, -.35, 1.75)) / (1.25, 1, 1), axis=1)) * self.is_of(bone, 'head') + .10 * soft(.95, .55, by_eye) - .30 * self.is_of(bone, 'tail', 'flap') - .10 * self.is_of(bone, 'ear') * soft(-.2, .5, n[:, 2])
        rim = soft(.42, .15, np.abs(p[:, 1] - RIM)) * soft(.1, .6, n[:, 1]) * self.is_of(bone, 'bowl')
        return self.shade(tone + .16 * rim * (1 - in_bowl) + (.10 - tone) * in_bowl)

    def limb_ink(self, p, n):
        """Its hands and feet are wet."""
        return self.shade(.38 + .14 * n[:, 1] + .04 * tones(p, 9))

    def body(self):
        if self.made:
            return self.made
        full = self.whole()
        shape = cut(full, hollow, .16)
        places, quads, normal = skin(shape, (-4.8, -.3, -8), (4.8, 8, 4.4), .25)
        much = self.three(self.nearest(places))
        return self.put_together((places, quads, normal, much, self.skin_ink(places, normal, much.argmax(axis=1))), self.scales(), *self.stones(shape))

    def scales(self):
        tail = together([shape for bone, shape, _ in self.lumps if self.bones[bone] in ('tail', 'flap')], .3)
        rows = np.arange(-2.9, -7.6, -.36)
        at = np.array([(x + (.24 if k % 2 else 0), 2, z) for k, z in enumerate(rows) for x in np.arange(-1.92, 1.93, .48)])
        corner, quads, lit, colour, at = scales(tail, at, self.dice)
        return corner, quads, lit, self.three(np.repeat(self.nearest(at), 4, axis=0)), colour


# --- Its body --------------------------------------------------------------------------------------------------------------

ARM = {s: (vec(1.45 * d, 3.30, .05), vec(2.65 * d, 3.05, .10), vec(3.15 * d, 3.16, 1.30), vec(3.15 * d, 3.16, 1.80)) for s, d in SIDES}
LEG = {s: (vec(1.35 * d, 1.55, -.55), vec(2.45 * d, 1.45, .75), vec(2.05 * d, .55, 1.95), vec(2.15 * d, .10, 2.90)) for s, d in SIDES}


def made():
    r = Sip()
    r.bone('root', None, (0, 1.4, -.7))
    r.bone('bowl', 'root', (0, 1.5, 1.2))
    r.bone('water', 'bowl', (BOWL[0], LEVEL, BOWL[2]))
    r.bone('chest', 'root', (0, 2.6, -.75))
    r.bone('head', 'chest', (0, 3.9, -.60))
    r.bone('tail', 'root', TAIL)
    r.bone('flap', 'tail', (0, .45, -4.0))
    for s, d in SIDES:
        r.bone('ear_' + s, 'head', HEAD + (1.62 * d, .72, -.50))
        r.bone('lid_' + s, 'head', r.eye_at(d))
    for s, d in SIDES:
        for names, parent, places, bends in ((('arm_', 'fore_', 'hand_'), 'chest', ARM[s], -1), (('thigh_', 'shin_', 'foot_'), 'root', LEG[s], 1)):
            for name, last, at in zip(names, (parent, names[0] + s, names[1] + s), places):
                r.bone(name + s, last, at)
            r.leg(names[0] + s, *(name + s for name in names), places[3], bends)
        r.bone('grip_' + s, 'hand_' + s, ARM[s][3] + (0, 0, .25))

    r.lump('root', ball((0, 1.60, -.70), (2.30, 1.58, 1.95)))
    r.lump('chest', ball((0, 3.0, -.65), (1.85, 1.45, 1.55)))
    r.lump('head', together([ball(HEAD, (1.98, 1.50, 1.58)), ball(HEAD + (0, -.26, 1.25), (1.22, .82, 1.05)), *[ball(HEAD + (.98 * d, -.48, .55), (.86, .78, .90)) for _, d in SIDES]], .40))
    edge = [vec(1.78 * np.sin(w), RIM - .16 + .05 * np.sin(3 * w + 1), 1.50 + 1.56 * np.cos(w)) for w in np.linspace(0, 2 * np.pi, 15)]
    r.lump('bowl', together([ball((0, 1.35, 1.45), (2.02, 1.28, 1.80)), *[limb(a, b, .30) for a, b in zip(edge, edge[1:])]], .30))
    r.lump('tail', limb(TAIL + (0, 0, .4), (0, .50, -3.3), .72, .50, flat=1.15))
    r.lump('tail', ball((0, .36, -4.0), (1.35, .30, 1.25)))
    r.lump('flap', ball((0, .32, -5.25), (1.98, .28, 2.40)))
    for s, d in SIDES:
        r.lump('ear_' + s, ball(r.at['ear_' + s] + (.10 * d, .16, 0), (.40, .40, .25)))
        a, b, c, tip = ARM[s]
        r.lump('arm_' + s, limb(a, b, .68, .56))
        r.lump('fore_' + s, limb(b, c, .54, .36))
        palm = ball(tip + (0, 0, 0), (.44, .26, .46))
        r.stone('hand_' + s, together([limb(c - (0, 0, .5), tip, .40, .30), palm], .2), r.limb_ink, tip, 1.5, .17)
        fingers = []
        for k in (-1.5, -.5, .5, 1.5):
            a_ = tip + (.20 * k, .0, .30)
            b_ = a_ + (.06 * k, .03, .40 - .04 * abs(k))
            fingers += [limb(a_, b_, .145, .13), limb(b_, b_ + (.02 * k, -.16, .28), .13, .085)]
        r.stone('grip_' + s, together(fingers, .07), r.limb_ink, tip + (0, 0, .5), (.8, .6, .9), .125)
        a, b, c, tip = LEG[s]
        r.lump('thigh_' + s, limb(a, b, 1.12, .88))
        r.lump('shin_' + s, limb(b, c, .80, .50))
        toes = [limb(c + (x * .55, -.10, .3), c + (x * 1.02, -.30, 1.50 - .16 * x * x), .30, .19) for x in (-.84, -.3, .3, .84)]
        r.stone('foot_' + s, together([ball(c + (0, -.12, .2), (.56, .44, .62)), ball(c + (0, -.32, .95), (.88, .17, .66)), *toes], .16), r.limb_ink, c + (0, 0, .8), (1.5, .9, 1.5), .19)
        eye, out = r.eye_at(d), unit(vec(.62 * d, .22, .75))
        r.stone('head', ball(eye, EYE), 'eye', eye, EYE + .15, .125)
        light = eye + unit(out + vec(.25, .50, 0)) * (EYE - .03)
        r.stone('head', ball(light, .075), 'glint', light, .2, .055, out)
    nose = HEAD + (0, .14, 2.18)
    r.stone('head', together([ball(nose, (.56, .30, .26)), limb(nose + (0, -.1, .06), nose + (0, -.42, .08), .10, .05)], .1), 'nose', nose, .8, .10)
    for s, d in SIDES:                          # Its mouth, and two teeth behind its lip that one only sees when it lifts its head
        mouth = [HEAD + (0, -.46, 2.20), HEAD + (.48 * d, -.70, 2.02), HEAD + (1.02 * d, -.66, 1.58)]
        r.stone('head', together([limb(a, b, .075) for a, b in zip(mouth, mouth[1:])], .02), 'nose', mouth[1], .8, .08)
        tooth = HEAD + (.14 * d, -.91, 1.86)
        r.stone('head', ball(tooth, (.125, .26, .09)), 'tooth', tooth, .4, .07)
    r.stone('water', ball((BOWL[0], LEVEL - .10, BOWL[2]), (1.52, .14, 1.32)), lambda p, n: np.where(np.hypot((p[:, 0] - BOWL[0]) / 1.5, (p[:, 2] - BOWL[2]) / 1.3) > .80, r.names.index('shallow'), r.names.index('water')), (BOWL[0], LEVEL, BOWL[2]), (1.8, .3, 1.6), .24, UP)
    for k, (x, z, long) in enumerate(((-.5, 1.0, .5), (.35, 1.9, .34))):
        r.stone('water', limb((x, LEVEL + .07, z), (x + long, LEVEL + .07, z + .06), .035), 'glint', (x + long / 2, LEVEL, z), .6, .07, UP)
    lids(r)
    moves(r)
    r.shrink()
    return r


def lids(r):
    """Shut, one sees a dark line with a bow."""
    for s, d in SIDES:
        eye, way = r.eye_at(d), LOOKS[s]
        aside = unit(np.cross(UP, way))
        above = np.cross(way, aside)
        line = [eye + (EYE + .09) * unit(way + aside * k - above * (.30 - .5 * k * k)) for k in (-.9, -.45, 0, .45, .9)]
        r.hard.append(('lid_' + s, ball(eye, EYE + .06), int(r.shade(.56)), eye - EYE - .2, eye + EYE + .2, .2, way))
        r.stone('lid_' + s, together([limb(a, b, .06) for a, b in zip(line, line[1:])], .03), 'eye', line[2], .7, .09, way)


LOOKS = {s: unit(vec(.62 * d, .22, .75)) for s, d in SIDES}


# --- How it holds itself ---------------------------------------------------------------------------------------------------

OVER = (1.16, 2.40, 1.55)                         # where its hands lie over its water
AT_RIM = (1.55, 2.42, 1.9)


def pose(r, at=(0, 0, 0), root=(0, 0, 0), chest=(0, 0, 0), head=(0, 0, 0), tail=(0, 22, 14), flap=(0, 14), ears=0, shut=0, bowl=(0, 0, 0), hands=(OVER, OVER), turns=(-68, -68), grip=(18, 18), feet=((0, 0, 0),) * 2, palms=(0, 0), **more):
    """`root`, `chest`, `head`: down, to the left, and over to the left, in degrees. `bowl`: how far it leans, and else it is level, whatever the rest does. `tail`: up, to the left and over, and `flap`: its flat end, up and to the left.
    `hands`: where they are, from the middle of the body outwards, up and ahead, and they stay there over its bowl. `turns`: how far they point inwards, `grip`: how far the fingers are shut, `palms`: how far a hand points down.
    `feet`: for each how far it is ahead, up, how far its heel is up, out, and turned out."""
    rest = dict(r.at)
    for s, _ in SIDES:
        r.at['lid_' + s] = r.at['lid_' + s] - LOOKS[s] * .60 * (1 - shut)
    of_root = bent(*root)
    turns_ = dict(root=of_root, bowl=of_root.T @ bent(*bowl), chest=bent(*chest), head=bent(*head), tail=of_root.T @ bent(-tail[0], tail[1], tail[2]), flap=bent(-flap[0], flap[1]), ear_l=bent(0, 0, ears), ear_r=bent(0, 0, -ears), **more)
    spec = {}
    for (s, d), (ahead, up, lifts, *out) in zip(SIDES, feet):
        out, aside = (out + [0, 0])[:2]
        spec['thigh_' + s] = (LEG[s][3] + vec(out * d, up, ahead), lifts, aside * d, .9 * d)
    first = r.pose(at, feet=spec, **turns_)
    k = r.bones.index('bowl')
    for (s, d), hand, aside, closes, palm in zip(SIDES, hands, turns, grip, palms):
        place = vec(hand[0] * d, hand[1], hand[2])
        spec['arm_' + s] = (first[3][k] + first[4][k] @ (place - r.at['bowl']), palm, aside * d, 1.4 * d)
        turns_['grip_' + s] = bent(closes)
    made_ = r.pose(at, feet=spec, **turns_)
    r.at = rest
    return made_


def moves(r):
    def stands(u):
        air = .5 - .5 * np.cos(4 * np.pi * u)
        return pose(r, (0, .04 * air, 0), chest=(2 - 2 * air, 0, 0), head=(-8, 0, 0), ears=5 * bump(.48, .5, .52, .55, u), shut=blinks(u, .2, .7))
    r.move('stands', 4.2, (stands, 64), loop=True)

    def gazes(u):
        """Up on its hind legs, leaning on its tail, it looks up at her."""
        air = .5 - .5 * np.cos(4 * np.pi * u)
        return pose(r, (0, 1.72 + .04 * air, .75), root=(-12, 0, 0), chest=(-4, 0, 0), head=(-22, 0, 8), tail=(-26, 16, 10), flap=(26, 14), shut=blinks(u, .4), feet=((-.95, 0, 0, -.55), (-.95, 0, 0, -.55)))
    r.move('gazes', 3, (gazes, 40), loop=True)

    def afraid(u):
        """It makes itself low over its water, both arms around it, and its eyes stay open."""
        shakes = wave(9 * u)
        return pose(r, (.03 * shakes, -.20, -.1), root=(4, 0, 0), chest=(17, 0, 0), head=(-15, 0, 1.2 * shakes), ears=-25, tail=(0, 34, 14), flap=(0, 30), hands=((.42, 2.44, 2.20), (.52, 2.52, 1.75)), turns=(-82, -70), grip=(8, 8))
    for name in ('stares', 'braces'):
        r.move(name, .6, (afraid, 20), loop=True)

    r.move('lies', 1, (lambda u: pose(r, (0, -.45, 0), root=(0, 0, 0), chest=(38, 0, 0), head=(0, 8, 14), ears=-10, shut=1), 1), loop=True)


if __name__ == '__main__':
    folder = pathlib.Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    made().put(folder)
