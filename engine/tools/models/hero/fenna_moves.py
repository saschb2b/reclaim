"""How Fenna moves at nine: quick, and with nothing that flaps. Every movement is a function that gives her pose for each moment from 0 to 1, as in her_moves.py."""
import math

import numpy as np

import young_moves
from fenna import STANDS, arm
from her_moves import lids, more, wave

TAU = 2 * math.pi


def alive(p, t, much=1.0):
    """She breathes, and she looks: her head stays where it is while the rest of her goes from one foot to the other."""
    sways, breath = wave(t, 1) * much, wave(t, 2, .1) * much
    p = more(p, hips=(.18 * sways, 0, .04 * breath), below=(4 * sways, 0, -2.0 * sways), above=(-3 * sways, -1.2 * breath, 2.5 * sways), head=(-3 * sways, 1.2 * breath, -2 * sways))
    return dict(p, swing=(.05 * breath, .05 * sways), gust=t)


def stands(t):
    """A pebble goes up out of her right hand now and then, and she does not look at it."""
    p = alive(STANDS, t)
    up = max(math.sin(TAU * 2 * t), 0) ** 3
    at, *rest = p['right']
    return dict(p, right=((at[0], at[1], at[2] + .35 * up), *rest), fingers={1: .35, -1: .85 - .5 * up}, shows=dict(shut=lids(t, .28, .70)))


def like_young(move, t, **more_):
    """The steps of Taper at six on longer legs."""
    p = move(t)
    return dict(p, neck=STANDS['neck'], swing=tuple(1.6 * q for q in p['swing']), **more_)


def walks(t):
    return like_young(lambda u: young_moves.goes(u, 27.0, .20, 1.2, 4, .7, .55, -.25), t)


def runs(t):
    return like_young(lambda u: young_moves.goes(u, 42.0, .13, 2.0, 15, 1.3, 1.0, -.35), t)


SITS = dict(STANDS, hips=(0, 1.9, -6.0), below=(0, 12, 0), above=(4, 16, -2), head=(-4, -24, 4), feet=((1.25, -3.9, 0), (-1.35, -3.5, 0)), toes=((.25, -1, 0), (-.30, -1, 0)), knees=((.35, -.5, 1), (-.45, -.5, 1)),
            left=arm(1, .55, -4.7, 4.4, (-1, 0, 0), (-.5, -.5, -.5)), right=arm(-1, -.35, -4.4, 5.0, (1, 0, 0), (-.5, -.5, -.5)), loose=dict(right=0, left=0), fingers={1: .6, -1: .6}, blow=.1)


def sits(t):
    """On the ground, her arms round her knees."""
    p = more(SITS, above=(1.5 * wave(t, 1), -1.2 * wave(t, 2, .1), 0), head=(3 * wave(t, 1, .2), 1.5 * wave(t, 2), 2 * wave(t, 1)))
    return dict(p, swing=(.04 * wave(t, 2), .03), gust=t, shows=dict(shut=lids(t, .2, .66)))


MOVES = dict(stands=dict(pose=stands, seconds=4.2, loop=True), walks=dict(pose=walks, seconds=.56, loop=True, ahead=27.0 / .56), runs=dict(pose=runs, seconds=.46, loop=True, ahead=42.0 / .46), sits=dict(pose=sits, seconds=5.0, loop=True))
