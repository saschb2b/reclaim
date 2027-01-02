"""The evening at the table: Gran takes beans out of their pods, and Taper, who is six, drinks as slowly as anybody can. Why her hands stop as they do is in docs/research/hands.md.

Both sit 26 apart. The table begins 4 before each of them, and its top is at 12.6. Heights of stools: 8.2. What they hold is not in here: the game puts it into their hands (HELD)."""
import math

import numpy as np

import young
from her import STANDS
from her_moves import SITS, lids, more, moved, through, wave
from moves import mix, soft

APART, TOP = 26.0, 12.6
# In Gran's frame: to her left, behind her, up. Where the things stand before a hand takes them (rooms): the handle of the pot, the cup of Taper, and the heap of pods
HANDLE, CUP, HEAP = (1.0, -9.5, 15.8), (-2.2, -19.5, TOP), (-6.5, -6.7, 14.2)
POD = np.array((1.5, -6.7, 16.0)), np.array((-2.4, -10.0, 15.7))  # from her left hand to its tip
STOPS_AT = .44  # of the pod: two beans are still in it


def over(t, start, end):
    return soft(float(np.clip((t - start) / (end - start), 0, 1)))


# ---- Gran ----
def thumb(k, low=0.0):
    """Her left hand holds the pod, and the thumb of the right one is so far along it."""
    at = POD[0] + (POD[1] - POD[0]) * k + np.array((-.75, .55, .10 - low))
    return dict(left=((1.9, -5.7, 15.6 - low), (-.7, -.7, 0), (-.5, -.75, .1), (.95, .45, .05)), right=(tuple(float(v) for v in at), (.6, .7, .1), (.35, -.8, -.45), (-.8, .8, .2)))


AT_WORK = dict(SITS, hips=(0, .3, -.75), below=(0, -4, 0), above=(-3, 32, 0), head=(-4, -20, 2), neck=(0, -1.5, -.3), feet=((1.9, -3.6, 0), (-2.4, -3.0, 0)), fingers={1: .8, -1: .55}, hat=None, blow=.05, **thumb(.05))
DONE = dict(AT_WORK, **thumb(.95))
TOSSES = dict(AT_WORK, above=(-10, 33, -2), head=(-12, -22, 2), right=((-6.0, -8.6, 15.6), (.3, .9, .1), (-.5, -.8, -.2), (-.8, .8, .2)), fingers={1: .8, -1: .1})
TAKES = dict(AT_WORK, above=(-13, 35, -3), head=(-16, -18, 2), right=(HEAP, (.4, .8, .1), (-.2, -.7, -.7), (-.8, .8, .2)), fingers={1: .6, -1: .6})
BRINGS = dict(AT_WORK, right=((-2.6, -8.2, 16.6), (.6, .7, .1), (.35, -.8, -.45), (-.8, .8, .2)))


def shells(t):
    """One pod is one beat: the thumb runs along it, the empty one flies to the others, and the next is there already. She could do it in the dark."""
    p = through(((0, AT_WORK), (.34, DONE), (.44, TOSSES), (.62, TAKES), (.68, TAKES), (.84, BRINGS), (1, AT_WORK)), t)
    p = more(p, hips=(.04 * wave(t), 0, 0), head=(0, .8 * wave(t, 1, .1), 0))
    return dict(p, gust=t, shows=dict(shut=lids(t, .5)))


STILL = dict(AT_WORK, **thumb(STOPS_AT))
LOOKS = dict(STILL, above=(-3, 26, 0), head=(-16, -54, 0), **thumb(STOPS_AT, .9))  # past Taper, into the fire
LAYS = dict(AT_WORK, above=(-3, 36, 0), head=(-4, -18, 0), left=((1.5, -6.6, 14.9), (-.7, -.7, 0), (-.5, -.75, -.2), (.95, .45, .05)), right=((-2.0, -7.6, 15.2), (.6, .7, .1), (.35, -.8, -.45), (-.8, .8, .2)), fingers={1: .5, -1: .4})
REACHES = dict(LAYS, hips=(-.1, -.5, -.7), below=(-3, 6, 0), above=(-14, 48, 0), head=(6, -34, 0), left=((1.9, -5.8, 14.8), (-.7, -.7, 0), (-.5, -.75, .1), (.95, .45, .05)), right=(HANDLE, (0, -.2, 1), (.2, -.9, -.2), (-.7, .6, .3)), fingers={1: .6, -1: .85})
UP = dict(STANDS, hips=(-.2, -1.0, -.9), below=(-4, 26, 0), above=(-14, 48, 0), head=(0, -44, 0), feet=((1.9, -1.6, 0), (-2.4, -1.2, 0)), toes=SITS['toes'], left=((2.4, -5.0, 13.8), (.9, -.3, .1), (-.2, -.9, -.3), (.95, .45, .05)), right=((-1.2, -11.4, 18.0), (0, -.2, 1), (.2, -.9, -.2), (-.7, .6, .3)),
          fingers={1: .6, -1: .9}, loose=dict(right=0), hat=None, blow=.05, tucked=.46, snug=0.0, swivel={})
POURS = dict(UP, hips=(-.2, -1.2, -.9), below=(-4, 32, 0), above=(-16, 52, 0), right=((-2.3, -11.8, 16.8), (0, .45, .9), (.2, -.8, .4), (-.7, .6, .3)))  # the pot goes with this hand, so it tips as the hand does
STOPS = 5.5
MOMENTS = ((0, STILL), (.7, STILL), (1.15, LOOKS), (2.7, LOOKS), (3.1, LAYS), (3.55, REACHES), (4.1, UP), (4.45, POURS), (5.2, POURS), (STOPS, UP))


def stops(t):
    """And what happened then? Her hands stop at once. Her head comes up only after that. Then the pod stays as it is, and she does something else."""
    s = t * STOPS
    p = through([(at / STOPS, pose) for at, pose in MOMENTS], t)
    breath = math.sin(math.pi * over(s, 1.2, 2.6))
    p = more(p, hips=(0, 0, .05 * breath), above=(0, -1.6 * breath, 0))
    return dict(p, gust=t, shows=dict(shut=lids(t, 2.3 / STOPS, lasts=.02)))


def sets_down(t):
    """The pot stands again, and she sits."""
    return dict(through(((0, UP), (.35, REACHES), (.48, REACHES), (.75, LAYS), (1, AT_WORK)), t), gust=t)


def amused(t):
    """Taper does the snoring. She tries not to laugh, and her shoulders give her away."""
    shakes = max(0, math.sin(2 * math.pi * 5 * t)) * (.4 + .6 * max(0, math.sin(2 * math.pi * t)))
    return dict(more(dict(LOOKS, head=(-8, -46, 4)), hips=(0, 0, .09 * shakes), above=(0, 2.4 * shakes, 0), head=(0, -2 * shakes, 0)), gust=t, shows=dict(glad=1.0))


# ---- Taper at six, across from her: her own frame looks back at Gran ----
arm = young.arm
hers = lambda x, y, z: (-x, -(y + APART), z)  # a place in Gran's frame
KNEELS = dict(young.STANDS, hips=(0, .3, 4.3), below=(0, 10, 0), above=(0, 14, 0), head=(6, -30, 0), feet=((.9, 2.6, 9.0), (-.9, 2.6, 9.0)), toes=((.1, .4, -.6), (-.1, .4, -.6)), knees=((.2, -1, -.3), (-.2, -1, -.3)), fingers={1: .5, -1: .5}, loose=dict(right=0, left=0))


def cup(x, y, z, leans=0.0):
    """Both hands round it."""
    return dict(left=arm(1, x + .95, y, z, (0, -leans, 1), (-.3, -1, 0)), right=arm(-1, .95 - x, y, z, (0, -leans, 1), (-.3, -1, 0)))


STANDS_THERE = hers(CUP[0], CUP[1], TOP + 1.5)
WAITS = dict(KNEELS, hips=(.3, -.3, 4.3), below=(-2, 16, 0), above=(-4, 18, 0), **cup(STANDS_THERE[0] - .2, STANDS_THERE[1] + .9, STANDS_THERE[2]))
SIPS = dict(KNEELS, hips=(0, -.1, 4.3), below=(0, 2, 0), above=(0, -4, 0), head=(6, -34, 3), **cup(0, -2.1, 15.9, .3))
ASKS = dict(WAITS, hips=(.2, -.7, 4.5), below=(0, 22, 0), above=(0, 20, 0), head=(4, -46, 8))
SNORES = dict(KNEELS, hips=(0, .4, 4.2), below=(0, -4, 0), above=(8, -12, 4), head=(30, -50, 10), left=arm(1, 1.9, -3.4, 13.0, (.8, -.3, .2), (0, -1, -.1)), right=arm(-1, 2.4, -.2, 11.6, (0, -1, -.1), (.2, 0, -1)))


def at_table(t):
    """Nobody kneels still on a stool at six."""
    return dict(more(WAITS, hips=(.15 * wave(t), 0, .05 * wave(t, 2)), head=(5 * wave(t, 1, .2), 1.5 * wave(t, 2), 4 * wave(t))), gust=t, shows=dict(shut=lids(t, .3, .8)))


def sips(t):
    """As little as one can drink and still say that one has."""
    p = through(((0, WAITS), (.30, SIPS), (.62, SIPS), (1, WAITS)), t)
    return dict(more(p, head=(0, -4 * math.sin(math.pi * over(t, .30, .62)), 0)), gust=t, shows=dict(shut=.5 * math.sin(math.pi * over(t, .25, .70))))


def asks(t):
    """All of her comes nearer, and then she waits for it."""
    return dict(more(ASKS, hips=(0, 0, .06 * wave(t, 2)), head=(0, .8 * wave(t, 2), 2 * wave(t))), gust=t, shows=dict(shut=lids(t, .6)))


def snores(t):
    """In for a long time, out with all she has."""
    breath = over(t, 0, .45) - over(t, .50, .95)
    return dict(more(SNORES, hips=(0, 0, .12 * breath), above=(0, -7 * breath, 0), head=(0, -6 * breath, 2 * wave(t))), gust=t, shows=dict(glad=1.0))


AT_TABLE = dict(
    her=dict(shells=dict(pose=shells, seconds=2.4, loop=True), stops=dict(pose=stops, seconds=STOPS), sets_down=dict(pose=sets_down, seconds=1.8), amused=dict(pose=amused, seconds=2.0, loop=True)),
    young=dict(at_table=dict(pose=at_table, seconds=4.0, loop=True), sips=dict(pose=sips, seconds=1.9), asks=dict(pose=asks, seconds=3.0, loop=True), snores=dict(pose=snores, seconds=2.2, loop=True)))
