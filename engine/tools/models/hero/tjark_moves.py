"""How Tjark stands, sits and walks. He is quiet, and his crook does a part of the work: it stands while he goes past it, and then he sets it down again further on."""
import numpy as np

from her_moves import alive, lids, more, wave
from tjark import NEUTRAL, SITS, STANDS, hand


def stands(t):
    """He leans a little on the crook and looks over the land, slowly from one side to the other."""
    p = more(alive(STANDS, t, .7), head=(9 * wave(t, 1, .15), 1.2 * wave(t, 1, .4), 0))
    return dict(p, right=STANDS['right'], shows=dict(shut=lids(t, .18, .57)))


def sits(t):
    p = more(alive(SITS, t, .6), head=(5 * wave(t, 1, .1), 2 * wave(t, 1, .35), 0))
    return dict(p, right=SITS['right'], shows=dict(shut=lids(t, .26, .31, .74)))


STEP, FAST = 4.7, .97


def foot(t, side):
    on = .62
    if t < on:
        y, z, tips = -STEP + 2 * STEP * t / on, 0, .24 * max(1 - t / .10, 0) - .46 * max((t - .48) / .14, 0)
    else:
        k = (t - on) / (1 - on)
        soft = k * k * (3 - 2 * k)
        y, z, tips = STEP - 2 * STEP * soft, 1.0 * np.sin(np.pi * k), -.46 * (1 - k) ** 2 + .24 * k * k
    return (side * 1.5, y * FAST, z), (side * .22, -1, tips)


def walks(t):
    """Long even steps. The crook goes with his left foot: it stands where he has set it down, and his hand goes past it."""
    left, right = foot(t % 1, 1), foot((t + .5) % 1, -1)
    beat, over = wave(t, 2, .02), wave(t, 1, .05)
    y = left[0][1] / (STEP * FAST)  # -1 in front, 1 behind: the foot of the crook is with that of his left leg
    lift = left[0][2]
    at = (-4.9, -4.3 + .9 * y, 14.9 + .16 * beat + .55 * lift)
    down = -5.0 + 3.6 * y  # where the crook stands
    leans = (.02, (at[1] - down) / at[2], 1)
    p = dict(NEUTRAL, hips=(.34 * over, -.15, -.42 + .20 * beat), below=(4 * wave(t, 1, .25), 3, -2 * over), above=(-4 * wave(t, 1, .25), 2, 2 * over), head=(0, -8, 0), feet=(left[0], right[0]), toes=(left[1], right[1]))
    return dict(p, right=hand(at, (.1, -1, .1 + leans[1] * .5), (-.55, .6, -.8), (0, leans[1], 1)), leans=leans)


MOVES = dict(stands=dict(pose=stands, seconds=7.0, loop=True), sits=dict(pose=sits, seconds=7.6, loop=True), walks=dict(pose=walks, seconds=1.16, loop=True, ahead=2 * STEP * FAST / .62 / 1.16))
