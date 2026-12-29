"""Everybody who lives on the heath as plain clay, until somebody has made their body: python clay.py [NAME ...]
game/models/living/NAME.glb for each of them, and clay-colour.png and clay-shape.png, which all of them share. True size, a posture for each thing that the rules have them do, no detail and no face.

What the movements are called and when each of them is shown stands in game/look/figures.cpp. A finished body takes the place of its clay by having the same name."""
import pathlib
import struct
import sys
import zlib

import numpy as np

from rig import Rig, ball, bent, limb, pictures, write

TO = pathlib.Path(__file__).parents[4] / 'game/models/living'
SMOKE, PALE, WOOL, FACE, DOG, MUD, WET, OLD, MOSS, SKIN, CLOAK, STRAW, WOOD, HAIR = range(14)
COLOURS = {SMOKE: (124, 118, 116), PALE: (172, 163, 150), WOOL: (206, 196, 174), FACE: (82, 72, 66), DOG: (166, 122, 80), MUD: (116, 88, 72), WET: (164, 128, 108), OLD: (104, 100, 80), MOSS: (112, 126, 70),
           SKIN: (190, 142, 112), CLOAK: (140, 112, 96), STRAW: (176, 150, 104), WOOD: (110, 84, 62), HAIR: (188, 182, 172)}


def wave(u, at=0):
    return np.sin(2 * np.pi * (u + at))


def step(u, share, far, high):
    """A foot in its walk: on the ground for `share` of the time while the body goes over it, then up and ahead. How far ahead, how high, and how far its heel is up."""
    u %= 1
    if u < share:
        return far * (.5 - u / share), 0, 34 * max(0, u / share - .7) / .3
    v = (u - share) / (1 - share)
    return far * (-.5 + v * v * (3 - 2 * v)), high * np.sin(np.pi * v), 34 * (1 - v) + 10 * np.sin(np.pi * v)


# --- On four legs ----------------------------------------------------------------------------------------------------------

class Four:
    """A wolf, a dog, a sheep. All lengths are those of the wolf, and `s` makes them larger or smaller."""

    def __init__(self, name, s=1, coat=SMOKE, below=PALE, legs=None, nose=1., wool=0, ears=1.):
        r = self.rig = Rig(name)
        self.s, self.r = s, r
        legs = coat if legs is None else legs

        def at(*p):
            return tuple(s * v for v in p)
        r.bone('root', None, at(0, 12, -7))
        r.bone('loin', 'root', at(0, 12.6, -2))
        r.bone('chest', 'loin', at(0, 12.6, 3))
        r.bone('neck', 'chest', at(0, 14, 7.5))
        r.bone('head', 'neck', at(0, 17.6, 11.5))
        r.bone('jaw', 'head', at(0, 16.6, 12.5))
        r.bone('tail', 'root', at(0, 13, -10.5))
        r.bone('brush', 'tail', at(0, 11, -15))
        for side, x in (('l', 1), ('r', -1)):
            r.bone('ear_' + side, 'head', at(1.9 * x, 19.6, 11))
        for side, x in (('l', 1), ('r', -1)):
            r.bone('thigh_' + side, 'root', at(2.6 * x, 11, -7.5))
            r.bone('shin_' + side, 'thigh_' + side, at(3 * x, 6.8, -5.4))
            r.bone('paw_' + side, 'shin_' + side, at(3 * x, 3.6, -9.6))
            r.bone('arm_' + side, 'chest', at(2.7 * x, 11, 5))
            r.bone('fore_' + side, 'arm_' + side, at(3 * x, 7.2, 3.2))
            r.bone('hand_' + side, 'fore_' + side, at(3 * x, 2.6, 5))
            r.leg('hind_' + side, 'thigh_' + side, 'shin_' + side, 'paw_' + side, at(3 * x, .7, -7.4), 1)
            r.leg('front_' + side, 'arm_' + side, 'fore_' + side, 'hand_' + side, at(3 * x, .7, 6.4), -1)
        thick = s * (1 + .15 * wool)
        r.lump('root', ball(at(0, 11.8, -7), (3.7 * thick, 4.2 * thick, 4.8 * s)), coat)
        r.lump('loin', limb(at(0, 12, -5), at(0, 12, 2), 3.7 * thick, 4.4 * thick), coat)
        r.lump('chest', ball(at(0, 11.7, 3.6), (4.5 * thick, 5.4 * thick, 5.4 * s)), coat)
        r.lump('neck', limb(at(0, 13.6, 5.5), at(0, 17, 10.6), 4.1 * s, 3 * s), coat)
        if wool:
            r.lump('loin', ball(at(0, 12.6, -1.5), (6.6 * s, 6.4 * s, 9.6 * s)), WOOL)
            r.lump('head', ball(at(0, 20, 10.6), (2.4 * s, 1.9 * s, 2.4 * s)), WOOL)
        r.lump('head', ball(at(0, 17.8, 11.6), (2.9 * s, 2.7 * s, 3 * s)), legs if wool else coat)
        r.lump('head', limb(at(0, 17.2, 12.5), at(0, 16.2, 12.5 + 7 * nose), 2.3 * s, 1.5 * s), legs if wool else below)
        r.lump('jaw', limb(at(0, 15.6, 12.8), at(0, 14.9, 12.5 + 5.6 * nose), 1.2 * s, .8 * s), legs if wool else below)
        r.lump('tail', limb(at(0, 13, -10), at(0, 11, -15), 1.2 * s, 1.9 * s), coat)
        r.lump('brush', limb(at(0, 11, -15), at(0, 9.6, -19 if not wool else -16), 1.9 * s, .7 * s), coat if wool else below)
        for side, x in (('l', 1), ('r', -1)):
            tip = (3.2 * x, 19.6 + 4.2 * ears, 10.4) if not wool else (6 * x, 18, 10)
            r.lump('ear_' + side, limb(at(1.9 * x, 19.2, 11), at(*tip), 1.3 * s, .35 * s), legs if wool else coat)
            r.lump('thigh_' + side, limb(at(2.6 * x, 11, -7.5), at(3 * x, 6.8, -5.4), 2.9 * s, 1.7 * s), coat)
            r.lump('shin_' + side, limb(at(3 * x, 6.8, -5.4), at(3 * x, 3.6, -9.6), 1.6 * s, 1 * s), legs)
            r.lump('paw_' + side, limb(at(3 * x, 3.6, -9.6), at(3 * x, 1.1, -8.4), 1 * s, 1.05 * s), legs)
            r.lump('paw_' + side, ball(at(3 * x, 1, -7.4), (1.5 * s, 1 * s, 1.9 * s)), legs if wool else below)
            r.lump('arm_' + side, limb(at(2.7 * x, 11, 5), at(3 * x, 7.2, 3.2), 2.5 * s, 1.5 * s), coat)
            r.lump('fore_' + side, limb(at(3 * x, 7.2, 3.2), at(3 * x, 2.6, 5), 1.4 * s, 1 * s), legs)
            r.lump('hand_' + side, ball(at(3 * x, 1.1, 6), (1.5 * s, 1.1 * s, 2 * s)), legs if wool else below)

    def pose(self, high=0, ahead=0, aside=0, pitch=0, around=0, loin=(0, 0), chest=(0, 0), neck=(0, 0), head=(0, 0, 0), jaw=0, tail=(0, 0), brush=(0, 0), ears=(0, 0), hind=None, front=None):
        """Feet: for the left and the right one (x, y, z, how far the heel is up), in the lengths of the wolf. `ears`: back, and out to the side."""
        s, feet = self.s, {}
        for name, two, usual in (('hind', hind, (3, .7, -7.4, 0)), ('front', front, (3, .7, 6.4, 0))):
            for side, x, one in (('l', 1, (two or (usual, usual))[0]), ('r', -1, (two or (usual, usual))[1])):
                x_, y, z, lifts, *more = one
                feet[f'{name}_{side}'] = ((s * x_ * x if not more else s * x_, s * y, s * z), lifts)
        return self.r.pose((s * aside, s * high, s * ahead), feet=feet, root=bent(pitch, around), loin=bent(*loin), chest=bent(*chest), neck=bent(*neck), head=bent(*head), jaw=bent(jaw), tail=bent(-tail[0], -tail[1]),
                           brush=bent(-brush[0], -brush[1]), ear_l=bent(-ears[0], 0, -ears[1]), ear_r=bent(-ears[0], 0, ears[1]))

    def goes(self, name, far, each, share=.62, high=2.6, offs=(0, .5, .25, .75), seconds=1., bobs=.5, bends=0., **how):
        """Walks and runs: `far` is how far it gets in a round, and `offs` when each foot begins, the hind ones first."""
        def act(u):
            two = [[(3, .7 + y, middle + z, lifts) for z, y, lifts in (step(u + offs[i + k], share, far * share, high) for k in (0, 1))] for i, middle in ((0, -7.4), (2, 6.4))]
            more = {k: (v(u) if callable(v) else v) for k, v in how.items()}
            back = bends * wave(u, .1)
            more['loin'], more['chest'] = (back, 0), (-back, 0)
            more['high'] = more.get('high', 0) + bobs * wave(2 * u if bends == 0 else u, .1)
            return self.pose(hind=two[0], front=two[1], **more)
        self.r.move(name, seconds, (act, each), loop=True, ahead=far * self.s)


LIES = dict(hind=((4.6, .8, -3.6, 0), (4.6, .8, -3.6, 0)), front=((3.4, .8, 12, 0), (3.4, .8, 12, 0)))
# Lying on its side with all feet under it, the back outside, and the nose under the tail.
CURLED = dict(aside=-5.5, ahead=3, around=-34, loin=(4, 46), chest=(4, 52), hind=((3.4, .8, 1.5, 0, 1), (.6, .8, -1, 0, 1)), front=((3, .8, 3.4, 0, 1), (1.4, .8, 5, 0, 1)))


def sleeps(four, seconds, neck=(30, 58), head=(10, 38, 20), ears=(20, 25)):
    def act(u):
        breath = .5 + .5 * wave(u)
        return four.pose(high=-7.6 + .5 * breath, neck=(neck[0] - 2 * breath, neck[1]), head=head, tail=(18, 58), brush=(2, 66), ears=ears, **CURLED)
    four.r.move('sleeps', seconds, (act, 16), loop=True)


def wolf():
    f = Four('wolf')
    sleeps(f, 4.4)
    lies = dict(high=-7.4, **LIES)
    # By day they doze with the chin on their feet, and as soon as one of them has noticed something its head stands up straight.
    f.r.move('rests', 5, (lambda u: f.pose(neck=(30 + 2 * wave(u), 8), head=(-26, 6, 8), tail=(20, 50), brush=(0, 30), ears=(30, 20 + 8 * max(0, wave(3 * u)) ** 6), **lies), 20), loop=True)
    f.r.move('lifts', 2.2, (lambda u: f.pose(chest=(-14, 0), neck=(-34, 5 * wave(u)), head=(36, 12 * wave(u), 0), tail=(20, 50), brush=(0, 30), ears=(-8, -4), **lies), 14), loop=True)
    f.r.move('stands', 3.6, (lambda u: f.pose(high=.15 * wave(u), neck=(4, 6 * wave(u)), head=(4, 6 * wave(u, .1), 0), tail=(-24, 6 * wave(u)), brush=(-10, 0)), 16), loop=True)
    f.r.move('listens', 2.2, (lambda u: f.pose(high=.4, neck=(-26, 4 * wave(u)), head=(28, 10 * wave(u), 0), tail=(6, 0), brush=(8, 0), ears=(-10, -4)), 14), loop=True)
    f.goes('walks', 24, 16, neck=lambda u: (16 + 3 * wave(2 * u), 0), head=(-4, 0, 0), tail=lambda u: (-20, 8 * wave(u)))
    f.goes('stalks', 24, 16, high=-1.6, neck=(38, 0), head=(-26, 0, 0), tail=(-6, 0), brush=(6, 0), ears=(16, 8))
    f.goes('runs', 50, 16, share=.34, high=-.6, bobs=1.2, bends=16., offs=(0, .1, .5, .6), neck=lambda u: (26 + 8 * wave(u, .4), 0), head=(-14, 0, 0), tail=(12, 0), brush=(8, 0), ears=(34, 10))
    f.goes('flees', 46, 16, share=.34, high=-1.8, bobs=1.2, bends=18., offs=(0, .1, .5, .6), neck=(34, 0), head=(-14, 0, 0), tail=(-52, 0), brush=(-40, 0), ears=(70, 16))
    # Its chest goes down to the ground and its rump stays up with the tail over it, which nobody does who rests. Then it gets as long as it can.
    f.r.move('crouches', .42, (lambda u: f.pose(high=-1.2 * min(1, u * 2.2), ahead=-3.4 * min(1, u * 1.6), pitch=25 * min(1, u * 2.4), chest=(4, 0), neck=(4, 0), head=(-30, 0, 0), jaw=16 * u, tail=(-74 * min(1, u * 2.4), 0),
                                                brush=(-16, 0), ears=(66, 10), front=((4.2, .7, 9, 0),) * 2, hind=((3.8, .7, -8, 10 * u),) * 2), 8))

    def leap(u):
        out, high = np.sin(np.pi * min(1, .25 + u)), 5 * np.sin(np.pi * u)
        return f.pose(high=high, pitch=-16 + 34 * u, neck=(12, 0), head=(-8, 0, 0), jaw=34, tail=(14, 0), brush=(6, 0), ears=(60, 10), front=((3.2, 7 + high - 7 * u, 13 + 3 * out, 60),) * 2, hind=((3, 2.6 + high, -13 - 4 * out + 6 * u, 60),) * 2)
    f.r.move('leaps', .26, (leap, 8))
    f.r.move('pants', .7, (lambda u: f.pose(high=-1.4 + .5 * wave(3 * u), neck=(26 + 3 * wave(3 * u), 0), head=(-6, 0, 0), jaw=24 + 8 * wave(3 * u), tail=(-30, 0), brush=(-10, 0), ears=(36, 30), front=((4.4, .7, 7.6, 0),) * 2,
                                             hind=((4, .7, -8, 0),) * 2), 18), loop=True)
    f.r.move('keeps_away', 1.8, (lambda u: f.pose(high=-2, ahead=-1.5, neck=(20, 24 * wave(u)), head=(-16, 14 * wave(u), 0), tail=(-52, 0), brush=(-40, 0), ears=(56, 14), front=((3.4, .7, 8, 0), (3.4, .7, 6, 0))), 14), loop=True)
    f.r.move('drinks', 1.2, (lambda u: f.pose(high=-2.2, pitch=14, neck=(62, 0), head=(-10 + 3 * wave(2 * u), 0, 0), jaw=8 + 6 * wave(2 * u), tail=(-20, 0), ears=(10, 10), front=((4.6, .7, 8.6, 0),) * 2), 12), loop=True)
    return f.r


def dog():
    f = Four('dog', .66, DOG, PALE, nose=.62, ears=.4)
    sleeps(f, 3.6, neck=(30, 40), head=(-6, 20, 6))
    f.r.move('lifts', 1.2, (lambda u: f.pose(high=-7.4, chest=(-14, 0), neck=(-30, 0), head=(6 + 4 * wave(3 * u), 8 * wave(u), 0), tail=(10, 30 * wave(2 * u)), brush=(0, 20 * wave(2 * u)), **LIES), 16), loop=True)
    f.r.move('stands', .8, (lambda u: f.pose(neck=(-10, 0), head=(6, 0, 6 * wave(u)), tail=(40, 34 * wave(2 * u)), brush=(20, 20 * wave(2 * u, .1))), 14), loop=True)
    f.goes('walks', 24, 16, neck=(4, 0), tail=lambda u: (34, 26 * wave(2 * u)), brush=(16, 0))
    f.goes('runs', 44, 16, share=.36, bobs=1.2, bends=14., offs=(0, .1, .5, .6), neck=(10, 0), tail=(30, 0), brush=(10, 0), ears=(30, 10))
    return f.r


def sheep():
    f = Four('sheep', .74, WOOL, FACE, FACE, nose=.55, wool=1)
    f.r.move('stands', 5, (lambda u: f.pose(neck=(10 + 4 * wave(u), 0), head=(8, 0, 0), jaw=5 + 5 * wave(6 * u), tail=(-60, 0)), 40), loop=True)
    f.r.move('grazes', 4, (lambda u: f.pose(neck=(84, 8 * wave(u)), head=(-24 + 4 * wave(4 * u), 0, 0), jaw=5 + 5 * wave(6 * u), tail=(-60, 0)), 32), loop=True)
    f.goes('walks', 20, 16, high=0, neck=lambda u: (16 + 5 * wave(2 * u), 0), tail=(-60, 0))
    return f.r


# --- What sleeps in the mud -------------------------------------------------------------------------------------------------

class Mud:
    """Mouth and tail, and four short hands to dig with. No eyes. The old one is the same, a hundred years later."""

    def __init__(self, name, s=1, skin_=MUD, below=WET, old=False):
        r = self.r = Rig(name)
        self.s = s

        def at(*p):
            return tuple(s * v for v in p)
        r.bone('root', None, at(0, 4.4, -1))
        r.bone('head', 'root', at(0, 5, 3.4))
        r.bone('jaw', 'head', at(0, 3.4, 4))
        r.bone('tail', 'root', at(0, 4, -6))
        r.bone('fin', 'tail', at(0, 3.6, -11))
        for side, x in (('l', 1), ('r', -1)):
            r.bone('arm_' + side, 'root', at(4.4 * x, 3.6, 2))
            r.bone('leg_' + side, 'root', at(4 * x, 3.4, -5))
        wide = 1.25 if old else 1
        r.lump('root', ball(at(0, 4.6 + old, -1), (5.4 * s * wide, (4.4 + 1.6 * old) * s, 7.4 * s)), skin_)
        r.lump('head', ball(at(0, 5.2, 6), (5.6 * s * wide, 3 * s, 5.2 * s)), skin_)
        r.lump('jaw', ball(at(0, 3, 6), (5.2 * s * wide, 1.7 * s, 5 * s)), below)
        r.lump('tail', limb(at(0, 4, -5), at(0, 3.6, -11), 3.4 * s, 2 * s), skin_)
        r.lump('fin', limb(at(0, 3.6, -11), at(0, 3.8, -17 if not old else -14), 2 * s, .5 * s, flat=.6), below)
        for side, x in (('l', 1), ('r', -1)):
            r.lump('arm_' + side, limb(at(4 * x, 3.8, 2), at(8 * x, 1.2, 4.4), 1.6 * s, 1.5 * s), skin_)
            r.lump('leg_' + side, limb(at(3.6 * x, 3.4, -5), at(7.4 * x, 1.1, -6.4), 1.8 * s, 1.4 * s), skin_)
            r.lump('head', limb(at(4.8 * x * wide, 6.4, 3.4), at(7.6 * x * wide, 8.4, 1.6), .9 * s, .35 * s), below)  # what feels each ring on the water
        if old:
            for x, z, big in ((-2.6, -1, 2.4), (2, 1.6, 1.9), (.6, -4, 2.1), (3.6, -2.6, 1.4), (-1.2, 6, 1.2)):
                r.lump('root' if z < 5 else 'head', ball(at(x, 10 if z < 5 else 7.8, z), (big * s, big * .7 * s, big * s)), MOSS)

    def pose(self, high=0, ahead=0, pitch=0, around=0, tilt=0, head=(0, 0), jaw=0, tail=(0, 0), fin=(0, 0), arms=(0, 0), legs=(0, 0)):
        turns = {f'{one}_{side}': bent(0, x * two[0], 0) @ bent(0, 0, x * two[1]) for one, two in (('arm', arms), ('leg', legs)) for side, x in (('l', 1), ('r', -1))}
        return self.r.pose((0, self.s * high, self.s * ahead), root=bent(pitch, around, tilt), head=bent(*head), jaw=bent(jaw), tail=bent(-tail[0], -tail[1]), fin=bent(-fin[0], -fin[1]), **turns)


def mud():
    m = Mud('mud')
    m.r.move('swims', 1.1, (lambda u: m.pose(high=1, around=5 * wave(u), tail=(0, 26 * wave(u, .2)), fin=(0, 34 * wave(u, .4)), arms=(-60, 0), legs=(-60, 0)), 14), loop=True)
    # The whole head comes up out of the water, with the mouth open, and stands there.
    m.r.move('rises', .55, (lambda u: m.pose(high=2.5 + 5 * min(1, 1.8 * u), pitch=-64 * min(1, 1.6 * u), head=(16, 0), jaw=44 * min(1, max(0, 2.4 * u - .5)), tail=(-30, 0), arms=(-20, 20)), 8))
    m.r.move('leaps', .36, (lambda u: m.pose(pitch=-34 + 68 * u, head=(-10, 0), jaw=40 * (1 - u), tail=(14 - 30 * u, 20 * wave(u)), fin=(10, 24 * wave(u)), arms=(-46, 26), legs=(-60, 10)), 8))
    m.r.move('stuck', .62, (lambda u: m.pose(high=.6 * abs(wave(u)), tilt=24 * wave(u), around=14 * wave(u, .2), head=(-6, 22 * wave(u, .3)), jaw=16 + 12 * wave(2 * u), tail=(16, 34 * wave(u)), fin=(18, 34 * wave(u, .2)), arms=(0, 30 * wave(2 * u))), 16), loop=True)
    m.r.move('crawls', 1, (lambda u: m.pose(around=12 * wave(u), head=(4, -16 * wave(u)), tail=(0, -26 * wave(u, .1)), fin=(0, -26 * wave(u, .3)), arms=(26 * wave(u), 8), legs=(-26 * wave(u), 8)), 14), loop=True, ahead=14)
    m.r.move('digs', 1.2, (lambda u: m.pose(high=-9 * max(0, u - .2) / .8 - .4 * abs(wave(4 * u)), pitch=26 * min(1, 3 * u), around=10 * wave(4 * u), tail=(-10, 24 * wave(4 * u)), arms=(40 * wave(4 * u), 0), legs=(-40 * wave(4 * u), 0)), 24))
    return m.r


def old():
    m = Mud('old', 3.5, OLD, MUD, old=True)
    m.r.move('swims', 2.4, (lambda u: m.pose(high=.3 * wave(u), tail=(0, 12 * wave(u, .2)), arms=(-40, 0), legs=(-40, 0)), 14), loop=True)
    m.r.move('jumps', .6, (lambda u: m.pose(pitch=-26 + 46 * u, head=(-8, 0), jaw=8, tail=(10 - 20 * u, 0), arms=(-30, 30 - 20 * u), legs=(-64 + 40 * u, 20)), 10))
    m.r.move('lies', 2.6, (lambda u: m.pose(high=-.5 + .25 * wave(u), head=(6, 0), jaw=3 + 3 * wave(u), arms=(24, -6), legs=(10, -4)), 14), loop=True)
    m.r.move('gapes', 1, (lambda u: m.pose(high=.6 * min(1, 3 * u), pitch=-10 * min(1, 3 * u), head=(-26 * min(1, 3 * u) + (30 * (u - .85) / .15 if u > .85 else 0), 0), jaw=52 * min(1, 3 * u) - (40 * (u - .85) / .15 if u > .85 else 0), arms=(20, 0)), 20))
    m.r.move('tired', 3, (lambda u: m.pose(high=-1.1 + .3 * wave(u), tilt=5, head=(10, 12), jaw=10 + 5 * wave(u), arms=(34, -8), legs=(20, -8)), 14), loop=True)
    return m.r


# --- On two ----------------------------------------------------------------------------------------------------------------

class Two:
    def __init__(self, name, s=1, head=1., wide=1., hand=1., skirt=0., coat=CLOAK, hair=HAIR, bun=False, staff=False):
        r = self.r = Rig(name)
        self.s, self.wide = s, wide

        def at(*p):
            return tuple(s * v for v in p)
        self.at = at
        r.bone('root', None, at(0, 8, 0))
        r.bone('chest', 'root', at(0, 10, 0))
        r.bone('head', 'chest', at(0, 14.2, .2))
        for side, x in (('l', 1), ('r', -1)):
            r.bone('arm_' + side, 'chest', at(3 * wide * x, 13, 0))
            r.bone('fore_' + side, 'arm_' + side, at(4 * wide * x, 10, -.5))
            r.bone('hand_' + side, 'fore_' + side, at(4.3 * wide * x, 7.2, .5))
            r.bone('thigh_' + side, 'root', at(1.6 * x, 7.6, 0))
            r.bone('shin_' + side, 'thigh_' + side, at(1.8 * x, 4.4, .4))
            r.bone('foot_' + side, 'shin_' + side, at(1.9 * x, 1.4, -.2))
            r.leg('foot_' + side, 'thigh_' + side, 'shin_' + side, 'foot_' + side, at(1.9 * x, 0, 0), 1)
            r.leg('hand_' + side, 'arm_' + side, 'fore_' + side, 'hand_' + side, at(4.4 * wide * x, 6.2, .9), -1)
        r.lump('root', ball(at(0, 8, 0), (2.7 * wide * s, 2.2 * s, 2 * s)), coat)
        r.lump('root', limb(at(0, 9.4, 0), at(0, 9.2 - 4.4 * max(skirt, .35), 0), 2 * wide * s, (2.6 + 1.2 * skirt) * wide * s, flat=1), coat)
        r.lump('chest', limb(at(0, 9.6, 0), at(0, 12.4, 0), 2.2 * wide * s, 2.8 * wide * s), coat)
        r.lump('chest', limb(at(0, 13, 0), at(0, 14.6, .2), 1.3 * s, 1.2 * s), SKIN)
        big = s * head
        up = s * 14.2 + 3.1 * big
        r.lump('head', ball((0, up, .4 * s), (3.1 * big, 3.5 * big, 3.2 * big)), SKIN)
        r.lump('head', ball((0, up + .9 * big, -.5 * s), (3.4 * big, 3.2 * big, 3.3 * big)), hair)
        if bun:
            r.lump('head', ball((0, up + 1.6 * big, -3.9 * big), 1.7 * big), hair)
        for side, x in (('l', 1), ('r', -1)):
            r.lump('arm_' + side, limb(at(2.9 * wide * x, 13, 0), at(4 * wide * x, 10, -.5), 1.2 * s, 1 * s), coat)
            r.lump('fore_' + side, limb(at(4 * wide * x, 10, -.5), at(4.3 * wide * x, 7.4, .4), 1 * s, .9 * s), coat)
            r.lump('hand_' + side, ball(at(4.4 * wide * x, 6.4, .8), 1.15 * hand * s), SKIN)
            r.lump('thigh_' + side, limb(at(1.6 * x, 7.6, 0), at(1.8 * x, 4.4, .4), 1.6 * s, 1.2 * s), WOOD)
            r.lump('shin_' + side, limb(at(1.8 * x, 4.4, .4), at(1.9 * x, 1.4, -.2), 1.2 * s, 1.05 * s), WOOD)
            r.lump('foot_' + side, ball(at(1.9 * x, .95, .8), (1.35 * s, .95 * s, 2.3 * s)), WOOD)
        if staff:
            r.lump('hand_l', limb(at(4.6 * wide, -.4, 1.2), at(4.6 * wide, 19, 1.2), .5 * s), WOOD)
            r.lump('hand_l', limb(at(4.6 * wide, 19, 1.2), at(4.6 * wide - 2.2, 20.4, 1.2), .5 * s), WOOD)

    def pose(self, high=0, ahead=0, aside=0, pitch=0, around=0, tilt=0, chest=(0, 0, 0), head=(0, 0, 0), feet=None, hands=None):
        """Feet: (x, y, z, heel up). Hands: (x, y, z, turned up, way of the elbow to the side)."""
        spec = {}
        for name, two, usual in (('foot', feet, (1.9, 0, 0, 0)), ('hand', hands, (4.6 * self.wide, 6.6, 1.2, 0, .4))):
            for side, x, one in (('l', 1, (two or (usual, usual))[0]), ('r', -1, (two or (usual, usual))[1])):
                if one is None:
                    continue
                x_, y, z, lifts, *out = one
                spec[f'{name}_{side}'] = (self.at(x_ * x, y, z), -lifts if name == 'hand' else lifts, 0, (out[0] * x if out else 0))
        return self.r.pose(self.at(aside, high, ahead), feet=spec, root=bent(pitch, around, tilt), chest=bent(*chest), head=bent(*head))

    def walks(self, far=17, name='walks', bends=6, swings=2.6, seconds=.7, hop=0., **how):
        def act(u):
            feet = []
            hands = []
            for k in (0, .5):
                z, y, lifts = step(u + k, .56 if not hop else .4, far * (.56 if not hop else .4), 2 + hop)
                feet.append((1.7, y, z, lifts))
                hands.append((4.5 * self.wide, 6.9 + .5 * abs(wave(u + k)), .8 + swings * wave(u + k, .55), 14, .4))
            return self.pose(high=-.45 + .35 * wave(2 * u, .1) + hop * .5 * abs(wave(u)), pitch=bends, chest=(0, 6 * wave(u, .2), 0), head=(-bends, -4 * wave(u, .2), 0), feet=feet, hands=how.get('hands') or hands)
        self.r.move(name, seconds, (act, 16), loop=True, ahead=far * self.s)

    def sits(self, high=-4.2, bends=8, looks=14, hands=((2.6, 5.4, 5, 40, .8),) * 2, feet=((2.4, 0, 6, 0),) * 2, head=2):
        self.r.move('sits', 6, (lambda u: self.pose(high=high + .1 * wave(2 * u), ahead=-1, pitch=bends, chest=(bends, 0, 0), head=(head - bends, looks * wave(u), 0), feet=feet, hands=hands), 24), loop=True)

    def stands(self, seconds=4., **how):
        def act(u):
            more = {k: (v(u) if callable(v) else v) for k, v in how.items()}
            return self.pose(**{'high': .12 * wave(u), 'head': (4, 10 * wave(u), 0), **more})
        self.r.move('stands', seconds, (act, 16), loop=True)


def her():
    t = Two('her', 1, skirt=1, bun=True)
    # Upright, the hands behind her back, and the chin points to what she means.
    t.stands(5, hands=((1, 8.4, -2.6, 0, .9),) * 2, head=lambda u: (-6, 16 * wave(u), 0))
    t.walks(13, hands=((1, 8.4, -2.6, 0, .9),) * 2, bends=2)
    return t.r


def okka():
    t = Two('okka', .92, skirt=1, coat=STRAW, bun=True, wide=1.12)
    t.sits(-4.6, 16, 18)
    t.stands(5, pitch=16, chest=(14, 0, 0), head=(-22, 0, 0), high=-.5)
    t.walks(10, bends=20, swings=1.2)
    return t.r


def fenna():
    t = Two('fenna', .7, head=1.24, skirt=.7, coat=DOG, hair=WOOD, bun=True)
    t.stands(1.2, high=lambda u: .5 * abs(wave(u)), aside=lambda u: .5 * wave(u), tilt=lambda u: 5 * wave(u), hands=((5.4, 7.6, 0, 0, .6),) * 2)
    t.walks(20, hop=1.6, bends=8, swings=4)
    return t.r


def tjark():
    t = Two('tjark', 1.08, coat=STRAW, hair=WOOD, staff=True)
    # He leans on his staff as if there were always wind.
    t.stands(5, tilt=-9, aside=1.6, hands=((5.4, 9.6, 3.4, 0, .6), (3.4, 9, 2.4, 0, .8)), feet=((1.4, 0, .6, 0), (3, 0, -.6, 0)), chest=(8, 0, -4), head=lambda u: (2, 10 * wave(u), 6))
    t.walks(18, bends=9, hands=((5.4, 9, 4, 0, .6), (4.5, 7, 0, 0, .4)))
    return t.r


def jelle():
    t = Two('jelle', 1.06, wide=1.2, hand=1.7, coat=CLOAK)
    t.sits(-4, 12, 8, hands=((3, 3.6, 6.4, 20, .8),) * 2, head=16)
    t.stands(4.5, hands=((5.6, 6.4, 1, 0, .5),) * 2, pitch=4)
    t.walks(16, bends=8)
    return t.r


CAST = (wolf, dog, sheep, mud, old, her, okka, fenna, tjark, jelle)


def png(path, picture):
    def part(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    rows = b''.join(b'\0' + row.tobytes() for row in picture)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', picture.shape[1], picture.shape[0], 8, 6, 0, 0, 0)) + part(b'IDAT', zlib.compress(rows, 9)) + part(b'IEND', b''))


if __name__ == '__main__':
    TO.mkdir(parents=True, exist_ok=True)
    for name, picture in zip(('colour', 'shape'), pictures([COLOURS[i] for i in range(len(COLOURS))])):
        png(TO / f'clay-{name}.png', picture)
    for one in CAST:
        if len(sys.argv) < 2 or one.__name__ in sys.argv[1:]:
            large = one is old
            write(one(), TO / f'{one.__name__}.glb', 'clay', k=3.5 if large else 1.2, each=2.4 if large else .8, soft=2.4 if large else .7)
