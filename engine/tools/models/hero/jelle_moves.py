"""How Jelle stands, sits and walks. All of it goes slowly, and nothing in it is bent. Every movement is a function that gives his pose for each moment from 0 to 1."""
import numpy as np

from her_moves import alive, lids, more, wave
from jelle import NEUTRAL, SITS, STANDS, hand


def stands(t):
    """His weight goes from one heel to the other, and his belly rises with his breath."""
    return dict(more(alive(STANDS, t, .8), hips=(.10 * wave(t, 1, .1), 0, 0), head=(5 * wave(t, 1, .2), 0, 0)), shows=dict(shut=lids(t, .22, .68)))


def sits(t):
    return dict(more(alive(SITS, t, .7), head=(6 * wave(t, 1, .1), 1.5 * wave(t, 1, .4), 0)), shows=dict(shut=lids(t, .30, .36, .80)))


STEP = 3.5


def foot(t, side):
    on = .64
    if t < on:
        y, z, tips = -STEP + 2 * STEP * t / on, 0, .26 * max(1 - t / .10, 0) - .44 * max((t - .50) / .14, 0)
    else:
        k = (t - on) / (1 - on)
        soft = k * k * (3 - 2 * k)
        y, z, tips = STEP - 2 * STEP * soft, .85 * np.sin(np.pi * k), -.44 * (1 - k) ** 2 + .26 * k * k
    return (side * 2.25, y * .96, z), (side * .36, -1, tips)


def walks(t):
    """Somebody heavy rolls from one leg over to the other, and his arms hang and swing little."""
    left, right = foot(t % 1, 1), foot((t + .5) % 1, -1)
    beat, over, swing = wave(t, 2, .02), wave(t, 1, .05), -np.cos(2 * np.pi * (t - .04))
    p = dict(NEUTRAL, hips=(.62 * over, 0, -.34 + .15 * beat), below=(5 * wave(t, 1, .25), -4, -3.5 * over), above=(-5 * wave(t, 1, .25), -1, 3 * over), head=(0, -8, 0), feet=(left[0], right[0]), toes=(left[1], right[1]))
    arm = lambda s, k: hand((s * 5.15, -.5 + 1.6 * k, 6.6 + .22 * abs(k)), (-s * .05, -.16 - .30 * k, -1), (s * .5, .9, 0), (-s * .25, -1, 0))
    return dict(p, left=arm(1, -swing), right=arm(-1, swing), fingers={1: .45, -1: .45})


MOVES = dict(stands=dict(pose=stands, seconds=6.0, loop=True), sits=dict(pose=sits, seconds=7.2, loop=True), walks=dict(pose=walks, seconds=1.02, loop=True, ahead=2 * STEP * .96 / .64 / 1.02))
