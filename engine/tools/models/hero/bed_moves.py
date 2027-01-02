"""The end of the evening: Gran pulls up the blanket, her hand stays on Taper's side until the eyes are closed, and then she puts a log on the fire and sits down again. Her hands do nothing more. Why that is
enough is in docs/research/hands.md.

Taper lies in the frame of her bed: from its left end to the right, from its front board to the back, up from the floor. From her chest on she lies lower than her head, in the mattress, so nothing of her comes
through the blanket (BLANKET). Gran has a frame of her own, and BED says where she stands in that of the bed."""
import math

import numpy as np

import young
from her import STANDS
from her_moves import lids, more, through, wave
from moves import soft
from table_moves import AT_WORK, over

arm = young.arm
MIDDLE = 7.6  # of Taper, from the front board


def blanket(y):
    """How high the blanket lies over her (rooms)."""
    return 8.6 + 3.0 * np.exp(-((np.asarray(y) - MIDDLE) / 3.1) ** 2)


def lying(tilt=17.0, neck=9.0, high=8.4):
    """Her head to the left, her face up, and all below her neck goes down by so many degrees."""
    a = math.radians(tilt)
    down = np.array([[math.cos(a), 0, math.sin(a)], [0, 1, 0], [-math.sin(a), 0, math.cos(a)]])
    flat = np.column_stack([(0, 1, 0), (0, 0, -1), (-1, 0, 0)]).astype(float)
    at, pivot = np.array((20.5, MIDDLE, 8.7)), np.array((neck, MIDDLE, 8.7))
    return tuple(map(tuple, (down @ flat).tolist())), tuple((down @ (at - pivot) + (neck, MIDDLE, high)).tolist())


def paw(s, z):
    """It holds the edge of the blanket below her chin."""
    return *arm(s, .75, -2.45, z, (-1, 0, .2), (-.5, -.5, .5))[:3], (s * .15, .9, -.6)


LIES = dict(young.STANDS, hips=(0, .4, 0), below=(0, 2, 0), above=(0, 4, 0), head=(-12, 14, 4), neck=(0, -.3, .1), feet=((.9, .3, 0), (-.9, .3, 0)), toes=((.3, -.8, -.6), (-.3, -.8, -.6)), left=paw(1, 9.3), right=paw(-1, 9.0),
            fingers={1: .8, -1: .8}, loose=dict(right=0, left=0), hem=3.0, blow=0, lies=lying())
TURNS_AWAY = dict(LIES, head=(10, 16, 10))  # only a little: one still sees her face


def breathes(p, t, much=1.0):
    return dict(more(p, hips=(0, -.10 * much * wave(t), 0), above=(0, -1.5 * much * wave(t), 0)), gust=t)


def in_bed(t):
    """She looks at Gran, and she isn't tired at all."""
    return dict(breathes(LIES, t), shows=dict(shut=lids(t, .35, .8)))


def nods(t):
    """Her eyes close, and open once more, because there was something that she wanted to say."""
    p = through(((0, LIES), (.45, LIES), (1, TURNS_AWAY)), t)
    return dict(p, gust=t, shows=dict(shut=max(over(t, .10, .16) - over(t, .34, .42), over(t, .62, .70))))


def sleeps(t):
    return dict(breathes(TURNS_AWAY, t, 1.5), shows=dict(shut=1.0))


# ---- Gran beside the bed ----
BED = np.array((19.5, -4.8, 0.)), 207.0  # where she stands, and how far she is turned


def turned(v):
    a = math.radians(-BED[1])
    x, y, z = v
    return math.cos(a) * x - math.sin(a) * y, math.sin(a) * x + math.cos(a) * y, z


def there(x, y, z):
    """A place of the bed in her own frame."""
    return turned(np.array((x, y, z)) - BED[0])


def flat(x, y, s, points, above=.55):
    """A hand with its palm on the blanket. `points`: where its fingers go, as the bed has it."""
    slope = float(blanket(y + .5) - blanket(y - .5))
    out = np.array((*points, points[1] * slope))
    grip = np.cross(out, np.array((0, -slope, 1.0))) * s  # the palm looks down
    return there(x, y, float(blanket(y)) + above), turned(grip / np.linalg.norm(grip)), turned(out / np.linalg.norm(out)), (s * .9, .6, .1)


def edge(x, y, s):
    """A hand that has the edge of the blanket."""
    return there(x, y, float(blanket(y)) + .5), turned((0, 1, 0)), turned((-.6, .5, -.5)), (s * .9, .6, .1)


BENDS = dict(STANDS, hips=(0, 1.2, -.5), below=(0, 18, 0), above=(2, 46, 0), head=(6, -16, 6), neck=(0, -1.5, -.3), feet=((1.9, .2, 0), (-2.3, -.3, 0)), hat=None, blow=.05, left=edge(14.6, 2.6, 1), right=edge(16.4, 5.0, -1), fingers={1: .9, -1: .9}, loose=dict(right=0))
PULLS = dict(BENDS, above=(6, 44, 2), left=edge(11.2, 2.6, 1), right=edge(13.0, 5.0, -1))
RESTS = dict(BENDS, above=(0, 38, 0), head=(6, -24, 4), left=(there(12.6, .2, 9.6), turned((1, 0, 0)), turned((0, 1, -.1)), (.9, .6, .1)), right=flat(15.4, 5.4, -1, (-.40, .92)), fingers={1: .55, -1: .06})


def tucks(t):
    """Up to her chin, and then a hand on her side."""
    return dict(through(((0, STANDS_STRAIGHT), (.24, BENDS), (.32, BENDS), (.55, PULLS), (.64, PULLS), (.90, RESTS), (1, RESTS)), t), gust=t)


STANDS_STRAIGHT = dict(STANDS, hat=None, blow=.05)


def rests(t):
    """Her hand goes up and down with the one who breathes below it, and is never taken away."""
    return dict(more(RESTS, hips=(0, 0, .04 * wave(t)), above=(0, -.8 * wave(t), 0), head=(0, .6 * wave(t, 1, .1), 0)), gust=t, shows=dict(shut=lids(t, .55)))


# ---- The log ----
# She stands at the corner of the hearth. The wood lies in the west and the fire in the north-east, and the game turns her from one to the other while she carries (TURNS). From behind nobody would see the log
LOG = 2.1  # from its middle to each hand
LOG_LASTS, LOG_TAKEN, LOG_LIES = 5.4, 1.3, 3.5  # seconds: in between it's in her hands
TURNS = 1.7, 2.7


def hold(y, z, aside=0.0, out=(-.1, -.8, -.6)):
    """Both hands at the log, or as far apart without it."""
    return dict(left=((LOG + aside, y, z), (-1, 0, 0), out, (.9, .6, .1)), right=((-LOG - aside, y, z), (-1, 0, 0), (-out[0], *out[1:]), (-.9, .6, .1)))


DOWN = dict(STANDS, hips=(.2, 1.7, -3.0), below=(0, 34, 0), above=(4, 50, 0), head=(0, -30, 2), feet=((1.9, -1.1, 0), (-2.3, 1.0, 0)), toes=((.4, -1, 0), (-.6, -1, 0)), hat=None, blow=.05, loose=dict(right=0), fingers={1: .75, -1: .75}, **hold(-9.0, 3.4))
HOLDS = dict(DOWN, hips=(.1, .7, -.9), below=(0, 12, 0), above=(0, 22, 0), head=(0, -24, 0), **hold(-6.4, 11.4))
STEPS = dict(HOLDS, hips=(-.6, .6, -.7), below=(-3, 11, 0), feet=((2.0, -1.0, 1.1), (-2.1, .8, 0)))
STEPS_ON = dict(HOLDS, hips=(.6, .6, -.7), below=(3, 11, 0), feet=((1.9, -1.0, 0), (-2.1, .2, 1.1)))
PUTS = dict(DOWN, above=(0, 50, 0), head=(0, -36, 0), **hold(-9.4, 4.4))
LETS_GO = dict(PUTS, above=(0, 42, 0), head=(0, -28, 0), **dict(hold(-7.2, 6.4, .7, (-.1, -.9, -.2)), fingers={1: .2, -1: .2}))
WARMS = dict(HOLDS, above=(0, 16, 0), head=(0, -20, 0), **dict(hold(-6.2, 11.2, .6, (-.1, -.8, .5)), fingers={1: .15, -1: .15}))


def log(t):
    """Down with a stiff back, round with the log, down again, and away from the heat. Then she holds her hands to it for a moment."""
    rows = (0, STANDS_STRAIGHT), (1.1, DOWN), (LOG_TAKEN, DOWN), (1.8, HOLDS), (2.0, STEPS), (2.2, HOLDS), (2.4, STEPS_ON), (2.6, HOLDS), (3.3, PUTS), (LOG_LIES, PUTS), (3.8, LETS_GO), (4.4, WARMS), (4.9, WARMS), (LOG_LASTS, STANDS_STRAIGHT)
    return dict(through([(at / LOG_LASTS, pose) for at, pose in rows], t), gust=t)


IN_HER_LAP = dict(AT_WORK, hips=(0, .6, -.75), above=(-2, 22, 0), head=(-10, -34, 0), left=((1.7, -4.4, 12.2), (-.8, -.6, 0), (-.6, -.7, -.3), (.95, .45, .05)), right=((-.7, -4.5, 12.1), (.8, -.6, 0), (.6, -.7, -.3), (-.8, .8, .2)), fingers={1: .45, -1: .4})


def gazes(t):
    """She sits at the table and looks into the fire. The beans lie there as they are."""
    breath = wave(t)
    return dict(more(IN_HER_LAP, hips=(0, 0, .05 * breath), above=(0, -1.2 * breath, 0), head=(1.5 * wave(t, 1, .2), .6 * breath, 0)), gust=t, shows=dict(shut=lids(t, .7)))


AT_BED = dict(
    her=dict(tucks=dict(pose=tucks, seconds=3.4), rests=dict(pose=rests, seconds=4.0, loop=True), log=dict(pose=log, seconds=LOG_LASTS), gazes=dict(pose=gazes, seconds=6.0, loop=True)),
    young=dict(in_bed=dict(pose=in_bed, seconds=5.0, loop=True), nods=dict(pose=nods, seconds=3.0), sleeps=dict(pose=sleeps, seconds=4.0, loop=True)))
