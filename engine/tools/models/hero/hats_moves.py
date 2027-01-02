"""What the wind does with a hat. The game says where it is and how high (hats.Skeleton has the words of a pose)."""
import math

TAU = 2 * math.pi


def flies(t):
    """It turns like a plate and wobbles, and its light edge goes up first."""
    return dict(at=(0, 0, .5), turned=(360 * t, 18 * math.sin(TAU * t) + 10, 16 * math.cos(TAU * t)))


def lies(t):
    """Its brim is not level, so it rocks when the wind comes below it."""
    return dict(at=(0, 0, .8), turned=(0, 3 * math.sin(TAU * t), 2 * math.sin(TAU * t + 1)))


MOVES = dict(flies=dict(pose=flies, seconds=.8, loop=True), lies=dict(pose=lies, seconds=2.6, loop=True))
