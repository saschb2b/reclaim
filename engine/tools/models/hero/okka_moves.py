"""How Okka stands, works and sits. Her back is straight in all of it: what bends is her hips and her knees. Every movement is a function that gives her pose for each moment from 0 to 1."""
import numpy as np

from her_moves import alive, lids, more, moved, wave
from okka import NEUTRAL

SEAT = 4.2  # the logs at the fire (yard.cpp)
HIPS = 9.0


def hand(at, out, pole, grip=(0, -1, .1)):
    return at, grip, out, pole


# Sending somebody away. Her fists lie where most ground shows between her arms and her body, from before and from behind: that is how one knows her when she is small
SCOLDS = dict(NEUTRAL, hips=(.25, 0, -.04), below=(0, -1, -1.5), above=(0, 0, 2), head=(0, -8, 0), feet=((2.5, -.5, 0), (-2.4, .35, 0)), toes=((.40, -1, 0), (-.46, -1, 0)), knees=((.2, -1, 0), (-.2, -1, 0)),
              left=hand((4.5, -.1, 6.95), (-.85, -.17, -.63), (1, -.37, .03), (.1, .25, 1)), right=hand((-4.5, -.1, 6.95), (.85, -.17, -.63), (-1, -.37, .03), (-.1, .25, 1)), fingers={1: .95, -1: .95})
# How she stands all day: her weight on one leg, a hand in her back, where it hurts, and the other one at the edge of her apron. Both elbows out is only for SCOLDS
STANDS = dict(NEUTRAL, hips=(-.55, -.1, -.10), below=(0, 2, 3), above=(0, 8, -4), head=(4, -14, 2), feet=((2.5, -.9, 0), (-1.9, .3, 0)), toes=((.50, -1, 0), (-.28, -1, 0)), knees=((.3, -1, 0), (-.15, -1, 0)),
              left=hand((3.3, 1.2, 7.6), (-.60, .55, -.55), (1, -.90, .10), (.50, .1, -.8)), right=hand((-3.5, -2.5, 6.3), (.35, -.35, -.85), (-.15, 1, -.35), (.5, -.85, .3)), fingers={1: .30, -1: .45})
# And when she has heard it
HANGS = dict(SCOLDS, above=(0, 7, 0), head=(0, -12, 0), left=hand((4.3, -.5, 6.0), (-.04, -.12, -1), (.22, 1, 0), (.1, -1, 0)), right=hand((-4.3, -.5, 6.0), (.04, -.12, -1), (-.22, 1, 0), (-.1, -1, 0)), loose=dict(left=.6, right=.6), fingers={1: .30, -1: .30})
# At the pot, whose middle is 13 before her and 9 high (yard.cpp): she folds in her hips like a table, and her left hand on her thigh carries her back
COOKS = dict(NEUTRAL, hips=(0, 2.6, -.30), below=(0, 44, 0), above=(0, 50, 0), head=(0, -26, 0), neck=(0, -.4, .2), feet=((2.3, .9, 0), (-2.2, -.2, 0)), toes=((.35, -1, 0), (-.35, -1, 0)), knees=((.15, -1, 0), (-.15, -1, 0)),
             left=hand((2.7, -1.9, 6.9), (-.15, -.60, -.80), (1, .55, .2), (-1, 0, .2)), right=hand((-2.2, -9.2, 14.6), (.25, -.9, -.35), (-1, .25, .25), (.05, .50, .86)), fingers={1: .55, -1: 1.0}, spoon=1.0)
# On a log, as on every evening for forty years. What says from above that she sits is the edge at her knees: so her thighs reach out further than her hands, and both her shins stand before the log
SITS = dict(NEUTRAL, hips=(0, .3, SEAT + 1.55 - HIPS), below=(0, 8, 0), above=(0, 15, 0), head=(0, -20, 0), feet=((2.4, -6.2, 0), (-2.4, -5.4, 0)), toes=((.30, -1, 0), (-.35, -1, 0)), knees=((.25, -.5, 1), (-.3, -.5, 1)),
            left=hand((2.0, -4.3, 6.75), (-.20, -.85, -.35), (.75, .9, -.1), (-.25, -.2, 1)), right=hand((-1.9, -3.7, 6.8), (.20, -.85, -.35), (-.75, .9, -.1), (.25, -.2, 1)), fingers={1: .45, -1: .50})


def stands(t):
    return dict(alive(STANDS, t, .8), shows=dict(shut=lids(t, .30, .74)))


def scolds(t):
    return dict(alive(SCOLDS, t, .8), shows=dict(shut=lids(t, .30, .74)))


def hangs(t):
    return dict(alive(HANGS, t, .7), shows=dict(shut=lids(t, .5, lasts=.05)))


def cooks(t):
    """The spoon goes round in the pot, and her whole arm with it."""
    x, y = wave(t, 2), wave(t, 2, .25)
    p = more(COOKS, hips=(.06 * x, 0, 0), above=(1.2 * x, .8 * y, 0))
    return dict(p, gust=t, right=moved(COOKS['right'], .9 * x, .7 * y, .08 * y), shows=dict(shut=lids(t, .62)))


def sits(t):
    return dict(more(alive(SITS, t, .6), head=(7 * wave(t, 1, .15), 0, 0)), shows=dict(shut=lids(t, .22, .70)))


STEP = 3.6


def foot(t, side):
    on = .62
    if t < on:
        y, z, tips = -STEP + 2 * STEP * t / on, 0, .30 * max(1 - t / .10, 0) - .50 * max((t - .48) / .14, 0)
    else:
        k = (t - on) / (1 - on)
        soft = k * k * (3 - 2 * k)
        y, z, tips = STEP - 2 * STEP * soft, .95 * np.sin(np.pi * k), -.50 * (1 - k) ** 2 + .30 * k * k
    return (side * 1.95, y * .96, z), (side * .26, -1, tips)


def walks(t):
    left, right = foot(t % 1, 1), foot((t + .5) % 1, -1)
    beat, over, swing = wave(t, 2, .02), wave(t, 1, .05), -np.cos(2 * np.pi * (t - .04))
    p = dict(NEUTRAL, hips=(.45 * over, 0, -.30 + .16 * beat), below=(6 * wave(t, 1, .25), 2, -3 * over), above=(-6 * wave(t, 1, .25), 7, 3 * over), head=(0, -10, 0), feet=(left[0], right[0]), toes=(left[1], right[1]))
    arm = lambda s, k: hand((s * 5.2, -.5 + 1.9 * k, 7.5 + .25 * abs(k)), (0, -.14 - .35 * k, -1), (s * .45, .9, 0), (s * .1, -1, 0))
    return dict(p, gust=(2 * t) % 1, left=arm(1, -swing), right=arm(-1, swing), fingers={1: .5, -1: .5})


MOVES = dict(stands=dict(pose=stands, seconds=5.2, loop=True), sits=dict(pose=sits, seconds=6.4, loop=True), walks=dict(pose=walks, seconds=.90, loop=True, ahead=2 * STEP * .96 / .62 / .90),
             scolds=dict(pose=scolds, seconds=5.2, loop=True), cooks=dict(pose=cooks, seconds=4.2, loop=True), hangs=dict(pose=hangs, seconds=6.0, loop=True))
