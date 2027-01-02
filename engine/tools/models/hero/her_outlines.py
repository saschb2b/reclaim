"""Who the woman could be who raised Taper: five in rough masses, in black from the game's camera, beside Taper. python her_outlines.py OUT_FOLDER [NAME,NAME…]
Each stands, and does the one thing that only she does. Nothing here goes into the game: it is where her body begins. The lead
chose the lee (her.py). The mast and the snail are not made: both carry a lamplighter's things, and nobody here is defined by a lamp."""
import math
import multiprocessing
import pathlib
import sys

import cv2
import numpy as np

import sculpt
from body import HERS, Person, piece
from cut import Cut, Seen
from finished import Finished
from sculpt import ball, block, both, chain, limb, side, within
from ways import angles, between, finer, turn, unit, vec

BACK, INK, GREY = (.86, .84, .80), (.05, .045, .06), (.60, .57, .53)
PLAIN = dict(hips=(0, 0, 0), below=(0, 0, 0), above=(0, 0, 0), head=(0, -8, 0), toes=((.25, -1, 0), (-.25, -1, 0)), knees=((.15, -1, 0), (-.15, -1, 0)))


class Rough:
    """One of them, or a thing: masses and cloth, all of one matter."""

    def __init__(self):
        self.cut = Cut({'ink': INK})
        self.cut.begin('all')

    def lump(self, shape, points, more=2.0, each=.22):
        self.cut.mesh(*piece(shape, np.array(points, float), more, each, 'ink'))

    def cloth(self, grid, thick=.3, closed=False, rows=22, columns=34):
        grid = np.asarray(grid, float)
        if closed:  # rings: smooth around, without a seam
            grid = finer(np.concatenate([grid, grid[:, :1]], axis=1), rows, columns + 1)[:, :-1]
        else:
            grid = finer(grid, rows, columns)
        self.cut.cloth(grid, thick, 'ink', closed=closed)

    def rings(self, *rings, thick=.3):
        """A skirt or a coat: rings from above to below, each (middle, half as wide, half as deep)."""
        a = np.linspace(0, 2 * math.pi, 17)[:-1]
        self.cloth([[vec(*m) + vec(math.sin(t) * x, -math.cos(t) * y, 0) for t in a] for m, x, y in rings], thick, True)

    def mesh(self):
        corners, triangles, *_ = self.cut.arrays()
        return corners, triangles


def body(r, w, boots=.55, face=(.33, .36), nose=.10, extra=()):
    """Trunk, neck, limbs and a plain head with a nose, as one."""
    legs, arms = [w.leg(s) for s in (1, -1)], [part for s in (1, -1) for part in w.arm(s)]
    feet = [part for s in (1, -1) for part in w.boot(s, boots)[:2]]
    ends = [l[k] for l in w.legs.values() for k in ('hip', 'knee', 'ankle', 'foot')] + [a[k] for a in w.arms.values() for k in ('shoulder', 'elbow', 'wrist', 'at')]
    toes = [l['foot'] + l['way'] * 3 for l in w.legs.values()]
    r.lump(both(.30, w.bare(), *legs, *arms, *feet, *extra), [*w.places, *ends, *toes], max(2.2, 2.4 * w.b['hand']))
    h, size, ways = w.on_head, w.b['head'], w.head_ways
    of = lambda p, q: ball(h(*p), vec(*q) * size, ways)
    head = both(.5, of((0, .06, .60), (.40, .45, .40)), of((0, -.10, .36), (face[0], .32, face[1])), of((0, -.22, .13), (face[0] * .62, .19, .12)), *[of((s * .43, .06, .42), (.06, .09, .13)) for s in (1, -1)])
    r.lump(both(.25, head, limb(h(0, -.40, .44), h(0, -.40 - nose, .27), .035 * size, .06 * size)), [h(0, 0, 0), h(0, 0, 1)], 4.0, .2)


def locks(r, w, *lines, k=.3):
    """Hair as fat tapering locks. Each: places on the head, and how thick it is at them."""
    shapes, points = [], []
    for line, thick in lines:
        path = between([w.on_head(*p) for p in line], 14)
        shapes.append(chain(path, np.interp(np.linspace(0, 1, 14), np.linspace(0, 1, len(thick)), thick) * w.b['head'], .04))
        points += list(path)
    r.lump(both(k, *shapes), points, 2.4, .18)


def hand(at, out, pole, grip=(0, -1, .1)):
    return at, grip, out, pole


# ---- Five answers to one wind ----

def reach(act):
    """The mast: forty years of reaching up have made her long. She carries her ladder like a yoke, and does without it."""
    b = dict(HERS, hips=11.2, neck=18.0, head=6.5, leg=(4.95, 4.80), arm=(4.3, 4.2), shoulder=2.45, ribs=(1.55, 1.08, 1.8), waist=(1.02, .84, 1.4), pelvis=(1.65, 1.2, 1.4), hip=(.95, 1.1, 1.4), seat=.8, bust=.55, thigh=(1.05, .74), calf=.74, joint=1.15, hand=1.2)
    r = Rough()
    if not act:
        tilt = 7
        w = Person(dict(PLAIN, hips=(-.7, 0, 0), below=(0, 0, -5), above=(0, 0, 6), head=(6, -8, -6), feet=((1.9, -1.3, 0), (-1.0, .2, 0)), fingers={1: .3, -1: .3},
                        left=hand((6.6, -.9, 18.2), (.2, -.5, -.85), (.4, .3, -1), (1, 0, .1)), right=hand((-7.0, -.9, 17.0), (-.2, -.5, -.85), (-.4, .3, -1), (-1, 0, .1))), b)
        middle, along, up = w.wear(vec(0, 1.7, 21.3)), turn((0, 1, 0), -tilt) @ vec(1, 0, 0), turn((0, 1, 0), -tilt) @ vec(0, .35, .94)
        for s in (1, -1):
            r.lump(limb(middle - along * 9.5 + up * s * 1.15, middle + along * 9.5 + up * s * 1.15, .30), [middle - along * 9.5, middle + along * 9.5], 2, .2)
        for x in np.linspace(-8.4, 8.4, 6):
            r.lump(limb(middle + along * x - up * 1.15, middle + along * x + up * 1.15, .24), [middle + along * x], 2, .2)
    else:
        w = Person(dict(PLAIN, hips=(-.3, -.6, 1.0), below=(0, 4, 4), above=(0, -6, -8), head=(-6, -34, 0), feet=((2.2, 3.6, 2.6), (-.7, -.6, 1.7)), toes=((.1, -.45, -.9), (0, -.5, -.86)), knees=((.3, -1, 0), (0, -1, 0)), fingers={1: .1, -1: .8},
                        right=hand((-2.0, -4.3, 27.2), (0, -.3, 1), (-1, 0, .2), (0, -1, 0)), left=hand((6.6, 3.2, 14.6), (.9, .4, -.1), (.3, .3, -1), (0, -1, .3))), b)
    body(r, w, .5, (.29, .37), .13)
    locks(r, w, (((0, -.1, .88), (0, .2, .90), (0, .40, .66), (0, .44, .4)), (.13, .17, .16, .06)), (((.05, .40, .62), (.12, .58, .50), (.2, .60, .2), (.16, .56, -.1)), (.13, .12, .10, .03)))
    return r, w


def stones(act):
    """The stone: the wind goes round her. She has pockets, and they are not empty."""
    b = dict(HERS, hips=7.0, neck=12.3, head=7.3, leg=(2.85, 2.75), arm=(2.9, 2.7), shoulder=2.55, ribs=(2.25, 1.75, 1.75), waist=(2.3, 1.95, 1.5), pelvis=(2.7, 2.1, 1.6), hip=(1.7, 1.8, 1.5), seat=1.4, bust=1.15, joint=1.65, thigh=(1.6, 1.1), calf=1.1, neck_thick=.13, hand=1.2, girdle=(.8, .7), deltoid=1.0)
    r = Rough()
    pocket = 1.0
    if not act:
        w = Person(dict(PLAIN, hips=(0, -.2, 0), below=(0, -4, 0), above=(0, -9, 0), head=(16, -16, 0), feet=((2.6, -.2, 0), (-2.6, -.2, 0)), toes=((.6, -1, 0), (-.6, -1, 0)), fingers={1: .7, -1: .7},
                        left=hand((3.9, -1.2, 6.3), (-.15, -.2, -1), (1, .35, 0), (.2, -1, 0)), right=hand((-3.9, -1.2, 6.3), (.15, -.2, -1), (-1, .35, 0), (-.2, -1, 0))), b)
        lean = 0
    else:
        w = Person(dict(PLAIN, hips=(.5, .6, -.5), below=(-16, 10, -3), above=(-30, 26, -12), head=(-14, -20, -8), feet=((2.7, .9, 0), (-2.5, -1.2, 0)), toes=((.5, -1, 0), (-.8, -1, 0)), fingers={1: .7, -1: .9},
                        left=hand((3.4, 3.2, 7.4), (-.4, .1, -.9), (1, .7, 0), (.2, -1, 0)), right=hand((-7.1, -2.2, 7.6), (-.75, -.1, -.6), (-.5, .7, .3), (0, -1, 0))), b)
        lean, pocket = -.5, .9
    hip = w.places[0]
    r.rings((hip + vec(0, 0, 3.0), 2.5, 2.1), (hip + vec(0, 0, 1.0), 3.1, 2.7), (hip + vec(lean, 0, -1.4), 3.6, 3.3), (hip + vec(lean, 0, -4.0), 3.8, 3.5), thick=.4)
    for s in (1, -1):
        at = hip + vec(s * 3.9 + lean, -.9, -2.3)
        r.lump(both(.6, ball(at, vec(1.35, 1.5, 1.6) * pocket), ball(at + vec(s * .3, -.2, -.8), vec(1.3, 1.4, 1.15) * pocket)), [at], 3)
    body(r, w, .4, (.37, .35), .07)
    cloud = [((0, .12, .66), .47), ((.34, .10, .56), .26), ((-.34, .10, .56), .26), ((.30, .30, .40), .27), ((-.30, .30, .40), .27), ((0, .42, .46), .28), ((.18, -.02, .92), .23), ((-.18, -.02, .92), .23)]
    r.lump(both(.25, *[ball(w.on_head(*p), thick * b['head']) for p, thick in cloud]), [w.on_head(0, .1, .6)], 5.5)  # short, thick, round
    return r, w


def lee(act):
    """The lee: broad and tall. One heavy wrap over the shoulder that stands in the wind, always; the other side is bare. Whoever walks with her walks out of the wind."""
    b = dict(HERS, hips=9.4, neck=15.9, head=7.0, leg=(4.05, 3.90), arm=(3.6, 3.4), shoulder=3.05, ribs=(2.25, 1.5, 1.9), waist=(1.75, 1.3, 1.45), pelvis=(2.2, 1.55, 1.45), hip=(1.3, 1.4, 1.5), seat=1.15, bust=.95, joint=1.5, thigh=(1.4, .98), calf=1.02, ankle=.68, neck_thick=.115, hand=1.35, upper=(.80, .64), fore=(.80, .52), deltoid=1.0, girdle=(.8, .7), slope=(.56, .54, .44, .36))
    r = Rough()
    t = None
    if not act:
        w = Person(dict(PLAIN, hips=(-.8, 0, 0), below=(6, 0, -5), above=(-4, -4, 4), head=(-12, -8, -5), feet=((2.4, -1.0, 0), (-1.2, .2, 0)), toes=((.6, -1, 0), (-.25, -1, 0)), fingers={1: .9, -1: .4},
                        left=hand((4.9, -2.6, 12.0), (-.6, -.7, .1), (1, .5, .1), (.1, .1, 1)), right=hand((-4.5, -.5, 8.7), (-.1, -.2, -1), (-1, .8, 0), (0, -1, 0))), b)
        t = lambda *p: w.wear(vec(*p))
        grid = [[t(-1.4, -1.0, 21.6), t(1.6, -1.6, 21.3), t(3.4, -.9, 20.7), t(4.0, .3, 20.6), t(2.9, 1.7, 20.9), t(.4, 2.2, 21.4), t(-1.9, 1.7, 21.2)],
                [t(-1.0, -2.3, 20.0), vec(2.2, -2.9, 13.6), vec(6.6, -2.2, 13.2), vec(8.2, .4, 13.0), vec(5.8, 2.8, 13.4), vec(1.2, 3.1, 13.6), vec(-2.2, 2.5, 13.8)],
                [vec(1.8, -2.5, 11.0), vec(4.0, -3.4, 8.8), vec(7.8, -2.4, 8.4), vec(9.4, .8, 8.2), vec(6.4, 3.6, 8.4), vec(1.8, 3.6, 8.6), vec(-2.3, 2.8, 9.0)],
                [vec(4.4, -2.8, 6.6), vec(5.8, -3.3, 4.6), vec(8.6, -2.2, 3.6), vec(10.2, 1.2, 3.2), vec(7.0, 4.4, 3.2), vec(2.4, 4.2, 3.4), vec(-2.1, 3.1, 4.0)]]
    else:
        w = Person(dict(PLAIN, hips=(-.4, .2, -.4), below=(4, 2, -4), above=(6, 6, 6), head=(-34, 4, -8), feet=((2.9, -.6, 0), (-1.9, .5, 0)), toes=((.7, -1, 0), (-.35, -1, 0)), fingers={1: .95, -1: .3},
                        left=hand((9.6, -1.6, 18.8), (.9, -.2, .3), (.2, .8, -.5), (0, -.2, 1)), right=hand((-4.6, -.5, 8.7), (-.1, -.2, -1), (-1, .8, 0), (0, -1, 0))), b)
        t = lambda *p: w.wear(vec(*p))
        grid = [[vec(13.0, -1.6, 19.4), vec(8.6, -.6, 19.6), t(3.2, .9, 20.9), t(.4, 2.1, 21.4), t(-2.0, 1.6, 21.1)],
                [vec(14.4, -1.0, 14.2), vec(9.0, .6, 14.0), vec(4.8, 2.4, 14.0), vec(1.2, 3.0, 14.0), vec(-2.4, 2.6, 13.8)],
                [vec(15.4, -.2, 8.8), vec(9.8, 1.4, 8.4), vec(5.4, 3.4, 8.4), vec(1.4, 3.8, 8.6), vec(-2.6, 3.0, 9.0)],
                [vec(16.2, .6, 3.4), vec(10.4, 2.2, 2.8), vec(6.0, 4.2, 2.8), vec(1.6, 4.4, 3.2), vec(-2.6, 3.4, 4.0)]]
    r.cloth(grid, .5)
    body(r, w, .75, (.34, .36), .12)
    locks(r, w, (((.04, -.22, .86), (0, .08, .90), (0, .34, .72), (0, .42, .36)), (.05, .12, .15, .12)), (((-.14, -.22, .84), (-.32, -.02, .74), (-.38, .12, .44)), (.06, .11, .10)), (((.16, -.22, .84), (.34, -.02, .74), (.40, .12, .44)), (.06, .11, .10)))
    return r, w


def thorn(act):
    """The thorn tree: small, dry, tough. The wind has set her hair like a tree on the heath, and it stays so when it is calm."""
    b = dict(HERS, hips=8.1, neck=13.0, head=7.3, leg=(3.45, 3.35), arm=(3.0, 2.8), shoulder=2.2, ribs=(1.5, 1.1, 1.5), waist=(1.15, .92, 1.2), pelvis=(1.75, 1.3, 1.35), bust=.6, thigh=(1.12, .78), calf=.84, hand=1.2)
    r = Rough()
    if not act:
        w = Person(dict(PLAIN, hips=(1.2, 0, .1), below=(0, 0, 5), above=(0, -3, -7), head=(8, -8, 6), feet=((1.2, -.1, 0), (-.1, -.2, 4.3)), toes=((.2, -1, 0), (.80, -.1, -.60)), knees=((.05, -1, 0), (-1, -.05, .1)), fingers={1: .8, -1: .8},
                        left=hand((3.6, -.4, 8.9), (-.5, -.5, -.6), (1, .5, .1), (.2, -.8, .5)), right=hand((-1.5, -.6, 9.3), (.5, -.5, -.6), (-1, .5, .1), (-.2, -.8, .5))), b)
    else:
        w = Person(dict(PLAIN, hips=(0, 2.6, -4.9), below=(0, 30, 0), above=(10, 84, 0), head=(66, -4, 0), feet=((2.1, .4, 0), (-2.1, .2, 0)), toes=((.6, -1, 0), (-.6, -1, 0)), knees=((.8, -.8, .9), (-.8, -.8, .9)), fingers={1: .05, -1: .05},
                        left=hand((3.4, -5.4, .9), (.3, -1, -.1), (1, .3, .5), (-1, -.1, 0)), right=hand((-3.6, -5.6, .9), (-.3, -1, -.1), (-1, .3, .5), (1, -.1, 0))), b)
    if not act:
        hip = w.places[0]
        r.rings((hip + vec(-.1, 0, 2.6), 1.6, 1.4), (hip + vec(0, 0, .6), 2.2, 1.8), (hip + vec(-.2, 0, -.9), 2.5, 2.1))
    body(r, w, .5, (.31, .33), .11)
    locks(r, w, (((-.2, .05, .82), (.25, .1, 1.02), (.75, .16, 1.06), (1.35, .2, .98)), (.2, .27, .2, .015)), (((-.1, .15, .9), (.3, .2, 1.18), (.75, .25, 1.34), (1.15, .3, 1.38)), (.16, .22, .15, .015)),
          (((0, .25, .7), (.4, .32, .8), (.85, .32, .72), (1.22, .3, .58)), (.2, .22, .15, .015)), (((-.25, -.15, .8), (.05, -.22, .98), (.5, -.2, 1.02), (.95, -.1, .9)), (.12, .15, .13, .015)), k=.18)
    return r, w


def can(act):
    """The snail: the oil for forty lamps has bent her back, and she still carries the can. She is faster than you."""
    b = dict(HERS, hips=7.4, neck=12.8, head=7.2, leg=(3.05, 2.95), arm=(3.1, 2.9), shoulder=2.4, ribs=(1.7, 1.3, 1.6), waist=(1.35, 1.1, 1.3), bust=.7, thigh=(1.3, .92), calf=1.0, neck_thick=.11, hand=1.3)
    r = Rough()
    if not act:
        w = Person(dict(PLAIN, hips=(0, 1.2, 0), below=(0, 14, 0), above=(8, 50, 0), head=(-20, -46, 10), feet=((1.7, .5, 0), (-1.7, -.5, 0)), knees=((.3, -1, 0), (-.3, -1, 0)), fingers={1: .9, -1: .9},
                        left=hand((2.0, -4.6, 10.0), (-.4, -.2, .9), (1, .2, -.6), (0, -1, .2)), right=hand((-2.0, -4.4, 10.0), (.4, -.2, .9), (-1, .2, -.6), (0, -1, .2))), b)
    else:
        w = Person(dict(PLAIN, hips=(0, .8, -.3), below=(-8, 20, 0), above=(16, 56, 0), head=(40, -44, 10), feet=((1.3, -4.4, .4), (-1.2, 4.8, 2.5)), toes=((.1, -1, .25), (-.1, -.55, -.85)), fingers={1: .1, -1: .8},
                        left=hand((5.8, 3.0, 10.4), (.7, .8, .3), (.6, -.4, -.7), (.6, -.6, .2)), right=hand((-3.4, -5.0, 9.4), (.2, -.8, .6), (-1, .4, -.4), (0, 0, 1))), b)
    chest = w.ways(19.0)
    low, top = w.wear(vec(0, 3.7, 15.2)), w.wear(vec(0, 3.9, 23.4))
    along = unit(top - low)
    tank = both(.3, within(.25, limb(low - along * 3, top + along * 3, 3.0), side(top, along), side(low, -along)), limb(top - along * .2, top + along * 1.3, 1.5, .9))
    spout = both(.2, limb(low + along * 1.4 + chest @ vec(2.6, .6, 0), top + along * 1.6 + chest @ vec(6.0, 1.0, 0), .55, .30), limb(top + along * 1.6 + chest @ vec(6.0, 1.0, 0), top + along * 1.7 + chest @ vec(7.2, .6, 0), .30, .24))
    r.lump(tank, [low, top], 4.4)
    r.lump(spout, [low, top, top + along * 1.6 + chest @ vec(7, 1, 0)], 3, .18)
    hip = w.places[0]
    r.rings((hip + vec(0, -.6, 1.8), 2.0, 1.8), (hip, 2.4, 2.1), (hip + vec(0, .1, -2.8), 2.9, 2.7 if not act else 3.4))
    body(r, w, .5, (.34, .33), .12)
    locks(r, w, (((0, -.1, .9), (0, .2, .9), (0, .42, .6)), (.17, .2, .16)), (((0, .42, .5), (.1, .55, .2), (.12, .58, -.1)), (.13, .1, .03)))
    return r, w


WOMEN = dict(mast=reach, stone=stones, lee=lee, thorn=thorn, snail=can)
TAPER = Finished('taper')
HAT = ['hat', 'tapers', 'wick end']
OWN = [n for n in TAPER.parts if n in ('face', 'ear', 'hair', 'body', 'hand', 'legs', 'boot1', 'boot-1', 'skirt', 'tail1', 'tail-1', 'glove')]


def taper(movement='stand', part=0.0, hat=False):
    """Taper as she was then: without the hat, whose hair above the rim is not there, so a skull takes its place."""
    places, triangles = TAPER.at(movement, part, OWN + ['sheath'] * hat + HAT * hat)
    if not hat:
        bone = TAPER.bones(movement, part)[TAPER.joints.index(next(i for i, n in enumerate(TAPER.nodes) if n['name'] == 'head'))]
        from taper import BUILD, POSES
        rest = Person(POSES['neutral'], BUILD)
        middle = rest.on_head(0, .07, .60)
        to = lambda p: np.array((1, 1, -1)) * (bone[:3, :3] @ vec(p[0], p[2], -p[1]) + bone[:3, 3])
        at = to(middle)
        at = vec(at[0], at[2], at[1])
        r = Rough()
        r.lump(ball(at, (3.25, 3.4, 3.2)), [at], 4)
        more, t = r.mesh()
        places, triangles = np.vstack([places, more]), np.vstack([triangles, t + len(places)])
    return places, triangles


def hat_on(w, parts=('hat', 'tapers'), level=16, up=.03):
    """The same hat on her head, as large as it is. Her head is low and her back is round, so she wears it more level than Taper: its brim goes over her back and not into it."""
    from taper import BUILD, POSES
    rest = Person(POSES['neutral'], BUILD)
    places, triangles = TAPER.at(None, 0, parts)
    q = (places * (-1, 1, 1) - rest.head_at) @ rest.head_ways / rest.b['head']
    q = (q - (0, .07, .60)) * rest.b['head'] / w.b['head'] + (0, .07, .60)
    front = (0, -.45, .80)
    q = (q - front) @ turn((1, 0, 0), level).T + front + (0, 0, up)
    return w.head_at + (q * w.b['head']) @ w.head_ways.T * (1, 1, 1), triangles


def put(mesh, x=0.0, y=0.0, turned=0.0, large=1.0):
    places, triangles = mesh
    return places * large @ turn((0, 0, 1), turned).T + vec(x, y, 0), triangles


def lamp():
    """As it stands in her yard: 43 high."""
    r = Rough()
    r.lump(both(.1, limb((0, 0, 0), (0, 0, 27), 1.4), block((0, 0, 32), (4.8, 4.0, 5)), within(.1, limb((0, 0, 36), (0, 0, 43), 6.4, 1.2), side((0, 0, 37), (0, 0, -1)))), [(0, 0, 0), (0, 0, 43)], 7, .4)
    return r.mesh()


def step():
    """The one at her door: 20 wide."""
    r = Rough()
    r.lump(block((0, 0, 1.3), (10, 5.5, 1.3), edge=.5), [(-10, -5.5, 0), (10, 5.5, 2.6)], .8, .3)
    return r.mesh()


def seen(black, grey=(), fine=5, down=56, over=4):
    """A picture of these figures in black, and of things in grey behind them."""
    out = None
    everything = [*black, *grey]
    cut = Cut({'ink': INK, 'grey': GREY})
    cut.begin('all')
    for i, (places, triangles) in enumerate(everything):
        cut.mesh(places, triangles, np.zeros_like(places) + (0, 0, 1.0), 'ink' if i < len(black) else 'grey')
    s = Seen(cut, 0, down, fine, over, 1.206 if down == 56 else 1.0)
    tone = np.where(s.there[..., None], np.where((s.matter == 0)[..., None], INK, GREY), BACK)
    high, wide = tone.shape[0] // over, tone.shape[1] // over
    out = tone[:high * over, :wide * over].reshape(high, over, wide, over, 3).mean(axis=(1, 3))
    return out, int(round(-s.top / over)), int(round(-s.left / over))  # the picture, and where the ground's middle is in it


def line_up(cells, gap=14, least=0):
    """Side by side with their feet on one line."""
    up, low = max(c[1] for c in cells), max(c[0].shape[0] - c[1] for c in cells)
    out = [np.tile(BACK, (up + low, gap, 1))]
    for picture, foot, _ in cells:
        wide = max(picture.shape[1], least)
        cell = np.tile(BACK, (up + low, wide + gap, 1))
        x = (wide - picture.shape[1]) // 2
        cell[up - foot:up - foot + picture.shape[0], x:x + picture.shape[1]] = picture
        out.append(cell)
    return np.hstack(out)


def written(picture, text, high=26, size=.55):
    head = np.full((high, picture.shape[1], 3), 255, np.uint8)
    cv2.putText(head, text, (10, high - 9), cv2.FONT_HERSHEY_SIMPLEX, size, (60, 60, 60), 1, cv2.LINE_AA)
    return np.vstack([head / 255 * BACK, picture])


def stack(*rows):
    wide = max(r.shape[1] for r in rows)
    return np.vstack([np.hstack([r, np.tile(BACK, (r.shape[0], wide - r.shape[1], 1))]) for r in rows])


def scene(name, mesh):
    """What she does, with whoever and whatever belongs to it."""
    then = taper()
    near = lambda x, y, turned: put(then, x, y, turned)
    return {'mast': lambda: ([put(mesh, turned=-90), near(13, -2, -75)], [put(lamp(), -9.5, 2)]), 'stone': lambda: ([put(mesh), near(-10.5, -1.5, 25)], []), 'lee': lambda: ([put(mesh), near(7.0, -4.2, -5)], []),
            'thorn': lambda: ([put(mesh, turned=-90), near(12, -1, -60)], [put(step(), -13.5, .5)]), 'snail': lambda: ([put(mesh, turned=-70), put(taper('walk', .3), 18, 1, -70)], [])}[name]()


def shown(name):
    """All pictures of one of them."""
    sculpt.ROUGH, beside = 1.25, taper()
    (one, w), (other, _) = WOMEN[name](False), WOMEN[name](True)
    stand, act = one.mesh(), other.mesh()
    black, grey = scene(name, act)
    large = line_up([seen([stand, put(beside, 17, 0)], fine=15, over=2), seen(black, grey, fine=15, over=2)], 40)
    return (f'{name}: {stand[0][:, 2].max():.1f} high, {np.ptp(stand[0][:, 0]):.1f} wide', written(large, f'{name}: three times as large as in the game, beside Taper', 34, .7),
            seen([stand]), seen([put(stand, turned=90)]), seen([put(stand, turned=180)]), seen(black, grey), seen([stand, hat_on(w)]))


def main(folder, names):
    sculpt.ROUGH, folder = 1.25, pathlib.Path(folder)
    save = lambda name, p: cv2.imwrite(str(folder / name), np.round(np.clip(p[..., ::-1], 0, 1) * 255).astype(np.uint8))
    beside, hatted = taper(), taper(hat=True)
    small, acts, hats, sides, backs = [seen([beside])], [seen([hatted])], [seen([hatted])], [seen([put(beside, turned=90)])], [seen([put(beside, turned=180)])]
    with multiprocessing.get_context('spawn').Pool(len(names)) as pool:
        for name, (told, large, *found) in zip(names, pool.map(shown, names, chunksize=1)):
            print(told)
            save(f'her-{name}.png', large)
            for row, picture in zip((small, sides, backs, acts, hats), found):
                row.append(picture)
    label = 'Taper, ' + ', '.join(names)
    save('her-all.png', stack(written(line_up(small, 22, 90), 'True size. ' + label), written(line_up(sides, 22, 90), 'From the side'), written(line_up(backs, 22, 90), 'From behind'), written(line_up(acts, 22, 90), 'What only she does'),
                              written(line_up(hats, 22, 90), 'The hat on each of them')))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2].split(',') if len(sys.argv) > 2 else list(WOMEN))
