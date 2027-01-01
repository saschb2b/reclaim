"""How Taper moves at six: with all of herself, and never for long the same. Every movement is a function that gives her pose for each moment from 0 to 1, as in her_moves.py.

Her legs are half as long as Taper's and go as fast, so she is in the air between two steps. When she creeps she does what a child takes for quiet: a hop on the tips of her toes, the knee high, the arms held
out, and then she holds still and listens whether it was quiet (docs/research/creeping.md)."""
import math

import numpy as np

from her_moves import lids, more, through, wave
from moves import mix, soft
from young import STANDS, arm

TAU = 2 * math.pi
HAT = 25, .03, 0  # the large one: it comes down to her shoulders


def up_to(t, start, end):
    return soft(float(np.clip((t - start) / (end - start), 0, 1)))


def alive(p, t, much=1.0):
    """She breathes, and stands on one leg and then on the other one: nobody stands still at six."""
    sways, breath = wave(t, 1) * much, wave(t, 2, .1) * much
    p = more(p, hips=(.20 * sways, 0, .04 * breath), below=(3 * sways, 0, -2.5 * sways), above=(-5 * sways, -1.2 * breath, 2.5 * sways), head=(3 * sways, 1.5 * breath, -5 * sways))
    away = lambda hand, x: (tuple(np.add(hand[0], (x, 0, .06 * breath))), *hand[1:])
    return dict(p, left=away(p['left'], .2 * sways), right=away(p['right'], .2 * sways), swing=(.03 * breath, .04 * sways), gust=t)


def stands(t):
    return dict(alive(STANDS, t), shows=dict(shut=lids(t, .22, .61)))


def foot(t, side, ahead, on, lift, knee, tip=0.0, apart=.95, sways=0.0):
    """Where it is at this moment of the round. `ahead`: how far she gets in one round, `on`: how long a foot is on the ground, `lift`: how high it is carried, `tip`: how much she goes on her toes, `sways`: how her body
    lags behind and catches up, see `body`."""
    half = ahead * on / 2
    if t < on:
        y, z, toes = -half + ahead * t, 0, -.25 - .55 * max((t / on - .55) / .45, 0) ** 1.5
        toes = toes * (1 - tip) - tip * (.75 + .25 * abs(2 * t / on - 1))
        z = tip * .55
    else:
        k = (t - on) / (1 - on)
        high = math.sin(math.pi * k ** .8)
        y, z = half - 2 * half * soft(min(k * 1.12, 1)), tip * .55 + lift * high
        toes = -.9 * (1 - k) ** 2 - .25 * k - tip * .45
    return (side * apart, y, z), (side * .18, -1, toes), (side * (.10 + .2 * knee * (t > on)), -1, knee * math.sin(math.pi * max(t - on, 0) / (1 - on)))


def both_feet(t, **how):
    left, right = foot(t % 1, 1, **how), foot((t + .5) % 1, -1, **how)
    return dict(feet=(left[0], right[0]), toes=(left[1], right[1]), knees=(left[2], right[2]))


def creeps(t, ahead=20.0, **more_):
    """One hop from the tips of these toes to the tips of those. Her body comes down softly, waits above the foot, and goes."""
    on = .27
    beat = math.cos(TAU * 2 * (t - on / 2))  # 1 in the middle of each hold, -1 in the middle of each hop
    side = math.cos(TAU * (t - on / 2))  # 1: on her left leg
    lags = .9 * math.sin(TAU * 2 * (t - on / 2))  # she falls back a little while she holds still, and is thrown ahead by the hop
    p = dict(STANDS, hips=(.45 * side, .75 + lags, .42 - .75 * max(beat, 0) ** .8), below=(5 * side, -13 + 4 * beat, 3 * side), above=(-7 * side, -14 + 5 * beat, -9 * side), head=(6 * side, -14 - 4 * beat, 5 * side),
             **both_feet(t, ahead=ahead, on=on, lift=1.7, knee=.5, tip=1.0, sways=0), blow=.15, gust=t)
    # Both paws ahead of her, and the elbows out: in the yard one sees her from the side, and arms that go straight out to the sides hide behind her there
    hand = lambda s: arm(s, 2.7 - .15 * beat, -3.5 - .6 * s * side, 9.9 + .7 * s * side - .35 * beat, (1, 0, .2), (.05, -.55, -.85))
    return dict(p, left=hand(1), right=hand(-1), loose=dict(right=0, left=0), fingers={1: .02, -1: .02}, shrug={1: (9, 0), -1: (9, 0)}, swing=(.05 - .06 * beat, .02), shows=dict(shut=0.0), **more_)


def goes(t, ahead, on, lift, lean, drives, bounce, low):
    """A walk that is already half a run, and the run."""
    beat, side = math.cos(TAU * 2 * (t - on / 2)), math.cos(TAU * (t - on / 2))
    swing = math.sin(TAU * (t - on / 2))  # which leg is behind
    p = dict(STANDS, hips=(.25 * side, .15, low + bounce * .5 * (1 - beat)), below=(-9 * swing, 2 + lean * .5, 3 * side), above=(11 * swing, lean, -3 * side), head=(-5 * swing, -lean * .95 - 8 + 3 * beat, 3 * side),
             **both_feet(t, ahead=ahead, on=on, lift=lift, knee=.5, apart=.80), blow=.55, gust=t)

    def hand(s):
        much = s * swing * drives
        return arm(s, 2.9 - .5 * abs(much) / max(drives, .01), .3 + 2.3 * much, 6.9 + 1.5 * max(-much, 0) + .8 * max(much, 0), (-.1, -.3 - much, 1.0), (.0, -1 - .2 * much, .2 - .5 * much))
    return dict(p, left=hand(1), right=hand(-1), loose=dict(right=.2, left=.2), fingers={1: .6, -1: .6}, swing=(.10 - .16 * beat, .10))


def walks(t):
    return goes(t, 28.8, .165, 1.3, 5, .8, .75, -.30)


def runs(t):
    return goes(t, 40.0, .12, 1.8, 17, 1.25, 1.15, -.35)


def looks_back(t):
    """She runs home and wants to see whether she is being watched: over her right shoulder, for from the gate the bench is to her right."""
    p = runs(t)
    return dict(p, above=tuple(np.add(p['above'], (-26, -4, 0))), head=(p['head'][0] - 52, p['head'][1] + 10, p['head'][2] - 4))


# As near as she can get: on the tips of her toes, all of her in one arm
REACHES = dict(STANDS, hips=(-.10, -.9, .15), below=(6, 10, 2), above=(20, 30, -4), head=(-10, -50, 6), feet=((1.0, 1.0, .5), (-.95, -1.5, .1)), toes=((.2, -1, -.9), (-.2, -1, -.2)), right=arm(-1, .9, -5.3, 6.6, (.9, -.2, 0), (.1, -1, -.25)),
               left=arm(1, 3.7, 1.0, 8.2, (.3, -1, .3), (.3, .3, -1)), loose=dict(right=0, left=0), fingers={1: .05, -1: .04}, shrug={1: (8, 0), -1: (4, 10)})
NEARLY = dict(REACHES, hips=(-.05, -.2, .25), above=(10, 8, -2), head=(-4, -34, 2), right=arm(-1, 1.9, -3.6, 9.4, (.9, -.2, .2), (.1, -1, .4)))
CHEERS = dict(STANDS, hips=(0, .2, .1), below=(0, -6, 0), above=(0, -14, 0), head=(0, -10, 0), feet=((1.2, 0, 0), (-1.2, .1, 0)), left=arm(1, 3.5, -1.2, 15.6, (-.2, -1, .2), (.25, -.1, 1)), right=arm(-1, 3.5, -1.2, 15.2, (-.2, -1, .2), (.25, -.1, 1)),
              loose=dict(right=0, left=0), fingers={1: .05, -1: .05})


def touches(t):
    """A breath, the hand down on the knee, it stays there, and then she cannot hold it any longer."""
    p = through(((0, STANDS), (.16, NEARLY), (.26, REACHES), (.56, REACHES), (.70, CHEERS), (1, CHEERS)), t)
    hops = max(0, math.sin(TAU * 2 * (t - .64) / .36 - .3)) * (t > .64) * 1.5
    p = more(p, hips=(0, 0, hops))
    if hops:
        p['feet'] = tuple((x, y, z + hops * .95) for x, y, z in p['feet'])
        p['toes'] = tuple((x, y, z - .7 * min(hops, 1)) for x, y, z in p['toes'])
    return dict(p, shows=dict(glad=up_to(t, .30, .38)), swing=(.10 * hops, 0), gust=t)


def cheers(t):
    hops = max(0, math.sin(TAU * 2 * t)) * 1.6
    p = more(CHEERS, hips=(0, 0, hops - .15), head=(6 * wave(t), 0, 6 * wave(t)))
    return dict(p, feet=tuple((x, y, z + hops * .95) for x, y, z in p['feet']), toes=tuple((x, y, -.7 * min(hops, 1)) for x, y, z in p['toes']), swing=(.12 * hops, 0), shows=dict(glad=1.0), gust=t)


def hidden(p, much=1.0):
    """Below the large hat she sees nothing but her own boots, so her hands look for her."""
    return dict(p, hat=HAT, head=(p['head'][0], -4, p['head'][2] * .5), neck=(0, -.35, -1.5 * much), swing=(-.42, 0))


def hat_stands(t):
    """I can't see you. Both hands feel what is there, one after the other, and the hat turns with her head."""
    p, looks = alive(STANDS, t, .8), 24 * wave(t)
    p = dict(p, head=(looks, 0, 4 * wave(t, 1, .2)), above=(.4 * looks, 2, 0),
             left=arm(1, 2.6 + .5 * wave(t, 2), -4.4 - .5 * wave(t, 2, .2), 8.0 + .5 * wave(t, 2, .1), (.95, -.1, 0), (-.1, -1, .25)), right=arm(-1, 2.6 + .5 * wave(t, 2, .5), -4.2 - .6 * wave(t, 2, .7), 7.6 + .5 * wave(t, 2, .6), (.95, -.1, 0), (-.1, -1, .25)),
             loose=dict(right=0, left=0), fingers={1: .05, -1: .05})
    return hidden(p)


def hat_walks(t):
    p = goes(t, 20.0, .30, 1.1, -3, .2, .25, -.25)
    beat = wave(t, 2)
    p = dict(p, left=arm(1, 2.7, -4.4, 8.0 + .3 * beat, (.95, -.1, 0), (-.1, -1, .25)), right=arm(-1, 2.7, -4.5, 7.7 - .3 * beat, (.95, -.1, 0), (-.1, -1, .25)), fingers={1: .05, -1: .05}, loose=dict(right=0, left=0))
    return hidden(p)


MOVES = dict(stands=dict(pose=stands, seconds=3.6, loop=True), creeps=dict(pose=creeps, seconds=.67, loop=True, ahead=20.0 / .67), walks=dict(pose=walks, seconds=.30, loop=True, ahead=28.8 / .30), runs=dict(pose=runs, seconds=.30, loop=True, ahead=40.0 / .30),
             looks_back=dict(pose=looks_back, seconds=.30, loop=True, ahead=40.0 / .30), touches=dict(pose=touches, seconds=2.0), cheers=dict(pose=cheers, seconds=.9, loop=True),
             hat_stands=dict(pose=hat_stands, seconds=3.0, loop=True), hat_walks=dict(pose=hat_walks, seconds=.5, loop=True, ahead=20.0 / .5))
