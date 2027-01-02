"""What people hold in their hands: the basket for the beans, a pot of tea, a cup, a pod, a log and a stick. A figure is drawn on a page of its own, so whatever lies between its hands has to be drawn there with it
(Living::holds in engine/view/living.h). What stands around and is held by nobody belongs to the rooms, and has the same measures.

Each is one part with one bone. That bone lies where a hand has it: of the basket the middle of its rim, of the pot its handle, of the cup its middle, of the pod the end in her left hand, and of the log its
middle. The stick lies as her left fist has it at rest, so it only has to turn with that hand. At rest they stand in a row, each as if somebody who looks to -y held it."""
import math

import numpy as np

from cut import Cut
from sculpt import ball, both, limb, painted, skin
from ways import smooth, vec

MATTERS = {'willow': (150, 108, 62), 'willow2': (122, 86, 50), 'willow3': (182, 142, 84), 'inside': (70, 48, 32), 'rim': (146, 104, 60), 'mended': (214, 190, 132),
           'clay': (128, 84, 58), 'clay2': (150, 102, 70), 'mouth': (54, 34, 26), 'straw': (196, 160, 92), 'tea': (96, 54, 26),
           'pod': (118, 156, 62), 'pod2': (166, 196, 104), 'bean': (236, 224, 190), 'bark': (104, 76, 54), 'bark2': (80, 58, 44), 'wood': (206, 164, 108), 'wood2': (170, 126, 78)}
PLACES = {'basket': vec(0, 0, 0), 'pot': vec(18, 0, 0), 'cup': vec(32, 0, 0), 'pod': vec(42, 0, 0), 'full pod': vec(47, 0, 0), 'log': vec(54, 0, 0), 'stick': vec(64, 0, 0)}


def uneven(a, b):
    return np.sin(3.1 * a + 1.3 * np.sin(2.3 * b)) * np.sin(2.7 * b + 1.1 * np.sin(1.9 * a))


# ---- The basket: 8.4 by 6.0 at its rim, 6 by 4.3 at its foot, 4.0 high ----
WIDE, DEEP, HIGH, ROWS, RIBS = 4.2, 3.0, 4.0, 7, 15


def round_it(q):
    """How far around it a place is, how far up from its foot, and how far outside of its wall."""
    x, y, z = q.T
    up = z + HIGH
    much = .715 + .285 * np.clip(up / HIGH, 0, 1.05) ** .8
    return np.arctan2(y, x), up, (np.hypot(x / (WIDE * much), y / (DEEP * much)) - 1) * (DEEP * much + .6 * np.abs(x / WIDE))


def woven(around, up):
    """Each row goes over one rib and below the next, and the row above it the other way round."""
    row = np.clip(np.floor(up / HIGH * ROWS), 0, ROWS - 1)
    return row, np.cos(around * RIBS + math.pi * row)


def mended(around, up):
    """Somebody has wound fresh willow round its rim once, where her left hand often lies."""
    return (around > .95) & (around < 1.75) & (up > HIGH - .95)


def basket(q):
    around, up, out = round_it(q)
    row, over = woven(around, up)
    within = (up / HIGH * ROWS) % 1 - .5
    bulge = .10 * np.sqrt(np.clip(1 - (within / .5) ** 2, 0, 1)) + .07 * over
    wall = np.abs(out + .18) - .17 - bulge
    wall = np.maximum(wall, np.maximum(-up, up - HIGH + .2))
    floor = np.maximum(out, np.abs(up - .25) - .22)
    winding = .05 * np.cos(around * 46 + 4 * up)
    rim = np.hypot(out + .16, up - HIGH + .30) - .40 - winding - .10 * mended(around, up)
    return np.minimum(np.minimum(wall, floor), rim) * .8


def of_basket(q, way):
    around, up, out = round_it(q)
    row, over = woven(around, up)
    tone = (row + np.floor(around * RIBS / math.pi / 2 + row / 2)) % 3
    name = np.choose(tone.astype(int), ['willow', 'willow2', 'willow3']).astype('<U10')
    name[(out < -.20) & (up < HIGH - .75)] = 'inside'
    name[up > HIGH - .68] = 'rim'
    name[(up > HIGH - .68) & (np.cos(around * 46 + 4 * up) < -.35)] = 'willow2'
    name[mended(around, up) & (out > -.66)] = 'mended'
    name[mended(around, up) & (np.cos(around * 84) < -.55)] = 'rim'
    return name


# ---- The pot: 3.4 wide from its middle, 5 high to its lid. Its handle stands towards whoever pours, and its spout away from them ----
GRIP = 5.1 - .30, 2.7  # from its middle, and up from its foot


def pot(q):
    p = q + (0, -GRIP[0], GRIP[1])  # from the middle of its foot
    x, y, z = p.T
    r = np.hypot(x, y)
    belly = np.maximum((np.sqrt((r / 3.4) ** 2 + ((z - 2.1) / 2.5) ** 2) - 1) * 2.5, .0 - z)
    lid = np.maximum((np.sqrt((r / 1.9) ** 2 + ((z - 4.15) / .55) ** 2) - 1) * .55, 4.1 - z)
    groove = .07 * np.exp(-((r - 1.95) / .10) ** 2) * (z > 3.5)
    body = both(.12, lambda _: belly + groove, lambda _: lid, ball((0, 0, 5.0), (.48, .48, .40)))(p)
    spout = limb((0, -2.7, 2.2), (0, -5.0, 4.1), .80, .46)(p)
    spout = np.maximum(spout, -limb((0, -4.5, 3.7), (0, -5.5, 4.6), .25, .30)(p))
    handle = both(.10, *[limb(a, b, .40, .40) for a, b in zip(((0, 2.4, 4.0), (0, 4.2, 4.1), (0, 4.95, 3.2), (0, 4.75, 2.0)), ((0, 4.2, 4.1), (0, 4.95, 3.2), (0, 4.75, 2.0), (0, 2.9, 1.35)))])(p)
    return both(.25, lambda _: body, lambda _: spout, lambda _: handle - .06 * (np.cos(z * 13) > 0) * ((y > 4.1) & (z > 1.9) & (z < 4.0)))(p)


def of_pot(q, way):
    x, y, z = (q + (0, -GRIP[0], GRIP[1])).T
    name = np.where((np.hypot(x, y) < 1.95) & (z > 4.1) | (np.abs(z - 2.9 - .15 * np.sin(x * 2)) < .22) & (y < 3.3), 'clay2', 'clay').astype('<U10')
    name[(y > 4.1) & (z > 1.9) & (z < 4.4)] = 'straw'
    name[(y < -4.75) & (way[:, 2] > .1) & (np.hypot(x, z - 4.15) < .3)] = 'mouth'
    return name


# ---- The cup: 2.35 at its rim, 1.15 at its foot, 3.1 high ----
def cup(q):
    x, y, z = (q + (0, 0, 1.5)).T
    r = np.hypot(x, y)
    wide = 1.15 + 1.2 * np.clip(z / 3.1, 0, 1) ** .6
    outer = np.maximum(r - wide, np.maximum(-z, z - 3.1)) * .85
    return np.maximum(outer, -np.maximum(r - wide + .28, 2.35 - z))


def of_cup(q, way):
    x, y, z = (q + (0, 0, 1.5)).T
    inner = (np.hypot(x, y) < 1.15 + 1.2 * np.clip(z / 3.1, 0, 1) ** .6 - .2) & (z > 1)
    return np.where(inner & (z < 2.45), 'tea', np.where(z > 2.8, 'clay2', 'clay')).astype('<U10')


# ---- The pod: open along its upper side, and two beans are still in it ----
LONG = 5.1


def pod(q, is_open=True):
    x, y, z = q.T
    k = np.clip(-y / LONG, 0, 1)
    thick = .46 * np.sin(math.pi * np.clip(k * .92 + .04, 0, 1)) ** .5 + .05 * np.cos(k * 8 * math.pi)
    bent = .25 * np.sin(math.pi * k)
    far = np.sqrt((x / 1.15) ** 2 + (z + bent) ** 2 + np.maximum(np.maximum(y, -y - LONG), 0) ** 2) - thick
    if not is_open:
        return far * .8
    slit = np.maximum(np.maximum(np.abs(x) - .24, -(z + bent)), np.abs(k - .24) - .22)
    shell = np.maximum(far, -np.maximum(far + .13, slit))
    beans = np.minimum.reduce([ball((0, -LONG * at, -.25 * math.sin(math.pi * at) + .10), (.27, .36, .27))(q) for at in (.56, .72)])
    return np.minimum(shell, np.maximum(beans, far - .22)) * .8


def of_pod(q, way):
    x, y, z = q.T
    k = -y / LONG
    inner = (np.abs(x) < .26) & (z + .25 * np.sin(math.pi * np.clip(k, 0, 1)) > -.3) & (np.abs(k - .24) < .24)
    name = np.where(inner, 'pod2', 'pod').astype('<U10')
    for at in (.56, .72):
        name[(np.hypot(x / .27, (y + LONG * at) / .36) < 1.0) & (way[:, 2] > .15)] = 'bean'
    return name


def full(q):
    return pod(q, False)


def of_full(q, way):
    return np.where((np.abs(q[:, 0]) < .07) & (way[:, 2] > 0), 'pod2', 'pod').astype('<U10')  # its seam


# ---- The log ----
def log(q):
    x, y, z = q.T
    around = np.arctan2(z, y)
    r = np.hypot(y * 1.06, z)
    bark = 1.02 + .05 * np.cos(around * 9 + x) + .05 * uneven(x * .8, around * 2)
    stump = ball((1.3, -.7, .75), (.42, .42, .42))(q)
    return np.minimum(np.maximum(r - bark, np.abs(x + .12 * z) - 3.6), stump) * .8


def of_log(q, way):
    x, y, z = q.T
    r = np.hypot(y, z)
    end = np.abs(way[:, 0]) > .7
    name = np.where(np.cos(np.arctan2(z, y) * 9 + x) < -.35, 'bark2', 'bark').astype('<U10')
    name[end & (r < .86)] = 'wood'
    name[end & (r < .86) & (np.cos(r * 20) < -.4)] = 'wood2'
    name[(np.hypot(x - 1.3, r - 1.4) < .3)] = 'wood'
    return name


# ---- Her stick: a branch of cedar that the river has worn, 12.8 long. Her hand lies so far below its thick end that one sees the knob over her fist ----
GRIP_AT_REST = vec(0, -.9988, -.0499)  # of the neutral pose (her.POSES): the way to the end that is up


def branch():
    along = (-10.4, -7.6, -4.6, -1.4, .9, 2.0, 2.5)
    aside, down = (0, .22, -.10, .02, 0, .12, .22), (0, -.12, .16, 0, 0, .05, .0)
    return [GRIP_AT_REST * a + vec(x, 0, z) for a, x, z in zip(along, aside, down)], (.25, .29, .30, .33, .35, .50, .40)


def stick(q):
    places, thick = branch()
    wood = both(.10, *[limb(a, b, r, t) for a, b, r, t in zip(places, places[1:], thick, thick[1:])], ball(places[1] + vec(.22, 0, .1), (.24, .30, .24)), ball(places[3] + vec(-.24, 0, -.1), (.22, .34, .22)))
    return wood(q) * .8


def of_stick(q, way):
    along = q @ GRIP_AT_REST
    name = np.where(np.cos(np.arctan2(q[:, 2], q[:, 0]) * 3 + along * .9) < -.55, 'wood2', 'wood').astype('<U10')
    name[along > 1.5] = 'wood2'
    name[along < -9.5] = 'bark2'  # from wet earth
    return name


THINGS = {'basket': (basket, of_basket, (-5, -3.9, -4.3), (5, 3.9, .4), .07), 'pot': (pot, of_pot, (-3.7, -.9, -3.0), (3.7, 10.8, 3.0), .08), 'cup': (cup, of_cup, (-2.7, -2.7, -1.8), (2.7, 2.7, 1.9), .05),
          'pod': (pod, of_pod, (-.9, -5.7, -1.0), (.9, .7, .8), .03), 'full pod': (full, of_full, (-.9, -5.7, -1.0), (.9, .7, .8), .03), 'log': (log, of_log, (-4, -1.6, -1.5), (4, 1.5, 1.7), .05), 'stick': (stick, of_stick, (-1.1, -3.3, -1.1), (1.1, 10.9, 1.3), .05)}


def one(name):
    shape, names, low, high, each = THINGS[name]
    places, triangles, normals, matter = painted(*skin(shape, low, high, each), names, 2)
    return [(places + PLACES[name], triangles, normals, matter)]


class Skeleton:
    """A bone for each, and nothing bends."""
    names, parents, grown = ['root', *PLACES], [-1] + [0] * len(PLACES), ('root',)
    at_rest = np.array([(0, 0, 0), *PLACES.values()], float)

    def __init__(self, of=None):
        pass

    def pose(self, p):
        return np.tile(np.eye(3), (len(self.names), 1, 1)), self.at_rest.copy(), [1.0]

    def local(self, turns, places):
        return turns, places

    def weights(self, light):
        of = np.full(len(light.places), 0)
        of[light.triangles.reshape(-1)] = np.repeat([self.names.index(light.names[g]) for g in light.group], 3)
        return np.eye(len(self.names))[of]


POSES = {'lies': {}}


def build(pose='lies'):
    from body import settle
    cut = Cut(MATTERS)
    for name in THINGS:
        cut.begin(name)
        cut.later.append((cut.part, lambda name=name: one(name)))
    settle(cut)
    return cut
