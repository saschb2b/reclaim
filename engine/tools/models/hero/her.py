"""The woman who raised Taper. She has lived in the wind of the heath, and all her life she has stood on that side of whoever was with her. So one side of her is always wrapped and heavy and the other one
is free, and whoever walks with her walks out of the wind. Sixty-six, broad, still, amused. She stands as Taper stands: Taper has it from her.

The wrap lies on her left, and the fist below it holds it off. She carries nothing. The hat is a thing of its own, and nothing is stuck into it as long as it is hers."""
import math

import numpy as np

import head
import looks
import body
from body import HERS, Person, beyond, head_on, settle
from cut import Cut
from faces import FACES, FEELINGS, FLUSH
from hair import cap, lock, on, surface
from head import Head
from sculpt import ball, block, both, chain, limb, mirrored, moved, side, thicker, within, without
from sewing import folded
from ways import angles, between, finer, frame, smooth, turn, unit, vec

MATTERS = {
    'skin': (190, 132, 96), 'fold': (146, 92, 68), 'lip': (176, 96, 80), 'lip line': (104, 48, 44), 'teeth': (246, 236, 216), 'mouth': (92, 30, 34), 'tongue in mouth': (206, 100, 88), 'white': (248, 242, 230), 'iris': (112, 134, 128), 'iris dark': (58, 74, 78), 'iris light': (168, 190, 176),
    'pupil': (22, 18, 20), 'glint': (255, 255, 250, 0, 1), 'spark': (255, 190, 90, 0, 1), 'line': (44, 32, 32), 'brow': (214, 208, 198), 'hair': (222, 216, 206), 'hair2': (206, 198, 188),
    # Felt as grey as rain over the heath, with a lining that was once as red as embers. The linen is what is left of white. The patch at her elbow is of the cloth that Taper's coat was cut from
    'wrap': (86, 98, 126), 'wrap inside': (186, 78, 44), 'hem': (62, 70, 94), 'band': (178, 82, 50), 'band2': (222, 196, 142), 'patch': (56, 134, 104), 'patch thread': (226, 208, 164),
    'dress': (222, 206, 176), 'skirt': (112, 66, 62), 'skirt hem': (78, 48, 50), 'skirt band': (148, 96, 76), 'sash': (206, 148, 72), 'boots': (84, 56, 42), 'sole': (50, 42, 40)}


def felt(row, column):
    """What lies where on her wrap: two woven bands above the hem, and a patch where her elbow has worn it."""
    if row in (38, 39):
        return 'band'
    if row == 41:
        return 'band2'
    down, across = row - 21, column - 32
    if 0 <= down <= 8 and 0 <= across <= 11:
        return 'patch thread' if (down in (0, 8) and across % 2 == 0) or (across in (0, 11) and down % 2 == 0) else 'patch'
    return 'hem' if row > 43 else 'wrap'


def linen(row, column):
    return 'skirt band' if row == 37 else 'skirt hem' if row > 39 else 'skirt'

LESS = 1.0  # so much coarser is all but her head, for rounds on her face


def put(cut, part, shape, points, more, matter, each=.15):
    body.put(cut, part, shape, points, more, matter, each * LESS)


# Broad and settled: a trunk without much of a waist, large hands, the head a little smaller than Taper's and further ahead
BUILD = dict(HERS, hips=9.8, neck=16.1, head=6.9, leg=(4.30, 4.10), arm=(3.75, 3.45), shoulder=2.80, ribs=(2.05, 1.52, 1.80), waist=(1.95, 1.58, 1.55), pelvis=(2.25, 1.62, 1.50), hip=(1.34, 1.46, 1.50), seat=1.22, bust=.98, joint=1.45,
             thigh=(1.40, 1.00), calf=1.02, ankle=.68, neck_thick=.128, hand=1.30, upper=(.80, .66), fore=(.80, .54), deltoid=.98, girdle=(.80, .70), slope=(.56, .56, .48, .38), foot=(4.3, 1.22))

# Taper's own stance, the same leg and the same tilt, but calmer: she needs less of it
STANDS = dict(hips=(.70, -.60, -.18), below=(-5, -15, 6), above=(5, 27, -5), head=(-7, -50, 6), neck=(0, -1.45, -.45), feet=((1.75, .45, 0), (-2.25, -.95, 0)), toes=((.14, -1, 0), (-.84, -1, 0)), knees=((.20, -1, 0), (-.45, -1, 0)),
              left=((4.7, -4.4, 10.8), (.70, -.68, .10), (-.15, -.75, -.10), (.95, .45, .05)), right=((-5.2, -.9, 8.7), (.1, -1, -.1), (.02, -.1, -1), (-.6, 1, 0)), swivel={1: 0}, loose=dict(right=.9), fingers={1: 1.0, -1: .38}, blow=1.0, opens=0.0)
POSES = {
    # Somebody is cold and has not said so. The arm goes up, and she looks at them and not at the wind
    'opens': dict(STANDS, hips=(-.30, .1, -.2), below=(3, -13, -3), above=(4, 22, 5), head=(30, -42, -7), neck=(0, -1.40, -.40), feet=((2.5, -.3, 0), (-1.9, .3, 0)), toes=((.6, -1, 0), (-.35, -1, 0)), knees=((.3, -1, 0), (-.2, -1, 0)),
                  left=((9.4, -1.8, 19.2), (0, -.2, 1), (.9, -.2, .3), (.2, .8, -.5)), opens=1.0),
    'stand': STANDS,
    'neutral': dict(hips=(0, 0, 0), below=(0, 0, 0), above=(0, 0, 0), head=(0, -6, 0), neck=(0, -.95, .18), feet=((1.95, 0, 0), (-1.95, 0, 0)), toes=((.16, -1, 0), (-.16, -1, 0)), knees=((.12, -1, 0), (-.12, -1, 0)),
                    left=((7.4, -.2, 9.4), (0, -1, -.05), (.72, -.05, -.69), (.2, 1, .1)), right=((-7.4, -.2, 9.4), (0, -1, -.05), (-.72, -.05, -.69), (-.2, 1, .1)), fingers={1: .35, -1: .35}, blow=0.0)}


# ---- Her head ----

head.OUTLINE['old'] = np.array([
    (0.00, .074, -.236, -.118, .06, 2.1), (0.05, .132, -.292, -.106, .08, 2.15), (0.10, .190, -.302, -.086, .10, 2.15), (0.15, .230, -.312, -.062, .11, 2.05), (0.20, .252, -.318, -.042, .12, 2.05),
    (0.26, .280, -.322, -.024, .14, 2.10), (0.32, .304, -.327, -.010, .18, 2.25), (0.38, .324, -.327, .004, .24, 2.40), (0.45, .333, -.320, .020, .30, 2.30), (0.52, .330, -.306, .040, .32, 2.20), (0.60, .300, -.264, .060, .32, 2.05), (0.70, .200, -.162, .070, .22, 2.0)])

FACES['her'] = dict(head.HER, outline='old', fine=.35, planes=True, turn_out=7, front=1.0, veil=.70,
                    eye=(.163, -.207, .430), eye_scale=1.02, iris=.72, pupil=.46, slant=-.05, open_up=.46, open_down=.23, flat=.50, lid=.024, lashes=.50,
                    cheek_up=.016, bone=.006, jaw=.016, full=-.004, chin_out=-.006, round=1.0, lips=.50, line=.34, mouth_wide=.134, mouth_up=-.028, smile=.040, smirk=.012, bend=2.6, nose_high=1.0, flush=FLUSH, ears=(1, -1), ear=1.12,
                    brows=((.054, .588, .015), (.124, .608, .026), (.214, .592, .023), (.298, .546, .008)))
FELT = dict(FEELINGS, rest={}, shut=dict(shut=1.0, brow_add=((-.006,) * 4,) * 2), glad=dict(shut=1.0, meet=.40, slant=-.10, brow_add=((.018, .026, .018, .002),) * 2, smile=.052, smirk=.008, bend=2.2, mouth_wide=.158, mouth_up=-.012, lips=.42, gape=(.012, .072, 2.6, .42), laughs=1.0))


class Old(Head):
    """A face that has stood in the wind: a long nose with a bend, folds that come from laughing, heavy lids."""

    def nose_plane(self, face):
        laughs = self.s.get('laughs', 0.0)
        up = .016 * laughs
        face = both(.055, face, mirrored(ball((.192, -.258, .312 + up), (.084 + .010 * laughs, .056 + .012 * laughs, .056))))  # her cheeks are still round where the wind reddens them
        face = without(.080, face, mirrored(ball((.310, -.225, .200), (.040, .060, .050))))  # and a little hollow below
        face = without(.030, face, mirrored(chain(between([(.060, -.372, .285), (.112, -.352, .225 + up), (.150 + .02 * laughs, -.306, .140)], 9), np.linspace(.005, .014 + .004 * laughs, 9), .004)))
        face = without(.022, face, mirrored(chain(between([(.090, -.338, .350), (.160, -.328, .326), (.236, -.286, .344)], 7), np.full(7, .006 - .004 * laughs), .004)))  # below the eyes
        face = both(.030, face, mirrored(chain(between([(.120, -.318, .520), (.200, -.296, .514), (.286, -.226, .482)], 8), np.linspace(.010, .018, 8), .006)))  # the lid hangs over its outer corner
        ridge = chain(between([(0, -.300, .492), (0, -.330, .432), (0, -.347, .390), (0, -.350, .334), (0, -.350, .314)], 12), np.interp(np.linspace(0, 1, 12), (0, .35, .55, .85, 1), (.018, .025, .030, .029, .036)), .010)
        nose = both(.026, ridge, mirrored(ball((.040, -.328, .298), (.028, .032, .022))), limb((0, -.318, .290), (0, -.346, .298), .016, .019))
        return both(.030, face, nose)

    def lived(self):
        """What a life in the wind has drawn on her: laughing lines, and more of them on the side that she has not turned to it."""
        laughs = self.s.get('laughs', 0.0)
        up, wide = .016 * laughs, .022 * laughs
        fold = lambda s, much: [(s * .068, .296, .001), (s * .106, .252 + up, .0050 * much), (s * (.142 + wide), .196 + up, .0060 * much), (s * (.158 + wide), .146, .001)]
        lines = [fold(1, .75), fold(-1, 1.1)]
        lines += [[(-x * (1 - .036 * i), z - much * i, r) for x, z, much, r in ((.278, .455, .026, .001), (.300, .463, .034, .0050), (.316, .478, .044, .0042), (.326, .496, .056, .001))] for i in range(3)]  # behind her eye
        lines += [[(-.168 - .012 * i, .300 - .040 * i + up, .001), (-.212 - .010 * i, .286 - .040 * i + up, .0045), (-.262 - .004 * i, .300 - .042 * i + up, .0045), (-.300 + .008 * i, .336 - .046 * i + up, .001)] for i in range(3)]  # round her cheek
        lines += [[(s * .092, .338, .001), (s * .150, .312 + up, .0038), (s * .222, .326 + up, .001)] for s in (1, -1)]
        lines += [[(-.160, .688, .001), (-.05, .700, .0048), (.06, .692, .0045), (.130, .700, .001)], [(-.110, .738, .001), (.01, .744, .004), (.110, .736, .001)]]
        return self.marks([between(line, 10) for line in lines], 'fold', .002)

    def inside_mouth(self, n=14, deep=8):
        """Between her two front teeth is a gap."""
        places, triangles, normals, names = super().inside_mouth(28, 10)
        middle = places[triangles].mean(axis=1).reshape(2, -1, 3).mean(axis=0)[np.tile(np.arange(len(triangles) // 2), 2)]  # of the two halves of each square, so that its edge is straight
        return places, triangles, normals, np.where((names == 'teeth') & (np.abs(middle[:, 0] - .004) < .0075), 'mouth', names)


def hair(blow=0.0):
    """White, combed back and wound into a knot. The wind has pulled some of it out, on the side away from it, and all of it is drawn to the knot."""
    low, high = (-.75, -.60, -.30), (.75, 1.05, 1.30)
    close = cap(((0, .800), (14, .806), (34, .765), (54, .67), (70, .52), (82, .42), (100, .39), (130, .30), (180, .24)), .024)
    sides = mirrored(ball((.268, .100, .660), (.155, .280, .235), turn((0, 0, 1), -14)))  # soft and full at the temples, so that the head is broad and not high
    close = both(.05, close, within(.03, sides, lambda p: .40 + .34 * np.clip(-p[:, 1] / .22, 0, 1) - p[:, 2]))
    def combed(p):  # the comb has gone from her forehead to the knot
        a, back = np.arctan2(p[:, 0], p[:, 2] - .42), smooth(-.36, -.16, p[:, 1])
        return close(p) + (.012 * np.exp(-(np.sin(a * 6 + .25 * np.sin(a * 3 + 1)) / .30) ** 2) - .003) * back
    knot = both(.024, ball((0, .505, .375), (.125, .100, .110)), *[ball(vec(0, .530, .375) + vec(math.cos(a) * .082, 0, math.sin(a) * .076), (.066, .085, .066)) for a in np.linspace(0, 2 * math.pi, 5)[:-1] + .5])
    loose = [lock([on(-70, 6, .014), on(-84, -8, .045), vec(-.440, .02, .40), vec(-.505, .09, .325), vec(-.590, .15, .315)], (.036, .044, .036, .022, .003), .36, 14, point=.004)]
    return [surface(combed, low, high, .010, 'hair'), surface(knot, low, high, .012, 'hair2'), surface(both(.012, *loose), low, high, .009, 'hair')]


looks.HAIR['her'] = hair


# ---- Her clothes ----

def wavy(grid, count, deep, lead=.0, start=.25, seed=0.0):
    """Folds in a sheet: they begin at `start` of its height and get deeper to the hem. Sharp on one side, soft on the other, and no two alike."""
    rows, columns = grid.shape[:2]
    r, c = np.linspace(0, 1, rows)[:, None], np.linspace(0, 1, columns)[None]
    normal = np.cross(np.gradient(grid, axis=0), np.gradient(grid, axis=1))
    normal /= np.maximum(np.linalg.norm(normal, axis=2, keepdims=True), 1e-9)
    a = 2 * math.pi * (count * (c + .035 * np.sin(5 * c + seed)) + lead * r) + seed
    wave = (1 - 2 * np.abs(np.sin(a / 2 + .3 * np.sin(a))) ** .8) * (.75 + .25 * np.sin(3.1 * c * count + seed))
    return grid + normal * (wave * deep * smooth(start, 1.0, r))[..., None]


def drawn(grid, lines, deep, wide):
    """Folds where a sheet is pulled from one place to another. `lines`: from where to where on it, down and across, from 0 to 1. Each has a sharp side and a soft one, and it ends in nothing."""
    normal = np.cross(np.gradient(grid, axis=0), np.gradient(grid, axis=1))
    normal /= np.maximum(np.linalg.norm(normal, axis=2, keepdims=True), 1e-9)
    size = vec(np.linalg.norm(np.diff(grid, axis=0), axis=2).sum(axis=0).mean(), np.linalg.norm(np.diff(grid, axis=1), axis=2).sum(axis=1).mean())
    at = np.stack(np.meshgrid(*[np.linspace(0, 1, n) for n in grid.shape[:2]], indexing='ij'), axis=2) * size
    high = 0
    for one, two in lines:
        one, way = np.array(one) * size, (np.array(two) - one) * size
        t = (at - one) @ way / (way @ way)
        beside = (at - one) @ vec(-way[1], way[0]) / np.linalg.norm(way) + .35 * np.sin(4 * t)
        high = high + np.exp(-(beside / np.where(beside < 0, .7 * wide, wide)) ** 2) * smooth(-.04, .22, t) * smooth(1.04, .72, t)
    return grid + normal * (high * deep)[..., None]


def worn(grid, deep, seed):
    """A hem that has seen forty autumns: walked off in long bows, and torn in here and there where it once caught."""
    rows, columns = grid.shape[:2]
    r, c = np.linspace(0, 1, rows)[:, None], np.linspace(0, 1, columns)
    chance = np.random.default_rng(seed)
    off = .30 * np.interp(c, np.linspace(0, 1, 14), chance.random(14))
    for at, wide, much in zip((np.arange(6) + chance.uniform(.2, .8, 6)) / 6, chance.uniform(.010, .026, 6), chance.uniform(.45, 1, 6)):
        off = np.maximum(off, much * np.clip(1 - np.abs(c - at) / wide, 0, 1))
    up = grid[-6][None] - grid[-1][None]
    return grid + up / np.maximum(np.linalg.norm(up, axis=2, keepdims=True), 1e-9) * (off * deep * smooth(.86, 1, r))[..., None]


def thin(r, c, much, least, closed=False):
    """How thick a sheet is: thick where it lies, thin where it ends."""
    end = np.maximum(smooth(.80, 1, r), 0 * c if closed else np.maximum(1 - smooth(0, .06, c), smooth(.94, 1, c)))
    return (least + (much - least) * (1 - end))[..., None]


def wrap_as(w, p):
    """A square of felt as heavy as a door. It lies over the shoulder in the wind, and her arm below holds it off: from there it hangs, behind her to her calves, and what nothing holds is blown past her free
    side. `snug`, 0 to 1: how close it lies at the back of her neck. `opens`, 0 to 1: she lifts it with her arm, and there is room for somebody under it. `gust`: where the waves in it are, once round in 1."""
    t, a, blow, opens = (lambda *q: w.wear(vec(*q))), w.arms[1], p['blow'], float(p.get('opens', 0))
    elbow, wrist, shoulder = a['elbow'], a['wrist'], a['shoulder']
    mid, held, hips = (elbow + wrist) / 2, vec(*a['at']) + vec(0, -.35, 0), w.places[0]
    if p.get('frees'):  # her hand is out of it and has something else to hold: it hangs over her forearm
        held = held + (elbow + (wrist - elbow) * .30 + vec(.1, 0, .5) - held) * p['frees']
    heel = 2.0 * max(max(l['foot'][1] + 1.6 * l['up'][1] for l in w.legs.values()) - 1.4, 0)

    def low(x, y, z):  # behind her legs: it goes with her hips, and it gets no longer when she kneels
        much = min(z / 9.6, 1)
        return vec(x + (hips[0] - .70) * much, y + (hips[1] + .60) * much + heel * (1 - much), z * min(hips[2] / 9.62, 1.02))
    back = [  # from the middle of her back to the free side
        [t(.35, 2.55, 21.4), t(.8, 3.95, 19.9), t(1.0, 3.60, 17.4), low(1.9, 2.95, 9.4), low(1.8, 2.75, 5.9), low(1.6, 3.5, 2.0)],
        [t(-1.35, 2.35, 20.7), t(-1.5, 3.65, 19.5), t(-1.5, 3.35, 17.3), low(-1.3, 2.90, 9.4), low(-2.0 - .5 * blow, 2.9 - .2 * blow, 5.6), low(-2.2 - 1.8 * blow, 3.7 - 1.7 * blow, 2.4 - 1.5 * blow)],
        [t(-2.15, 1.35, 19.3), t(-2.3, 2.25, 18.6), t(-2.3, 2.3, 17.1), low(-2.7 - .3 * blow, 2.1, 10.2), low(-3.1 - .6 * blow, 2.7 - .3 * blow, 7.0 - .3 * blow), low(-3.0 - 5.2 * blow, 3.6 - 1.9 * blow, 3.4 - .1 * blow)]]
    kneels = smooth(8.6, 6.4, hips[2])
    if kneels > 0:  # then it falls from her seat over her heels, and what is left of it lies on the ground
        for column, x, much in zip(back, (1.7, -1.5, -3.2), (1, .9, .55)):
            for i, (y, z) in enumerate(((2.9, 6.2), (4.9, 3.3), (7.7, .7)), 3):
                column[i] = column[i] + (vec(hips[0] + x * (1 + .16 * (i - 3)), hips[1] + 1.2 * (much - 1) + y * much, z) - column[i]) * kneels
    over = (elbow + shoulder) / 2
    sheets = [[
            [held + vec(2.1, -.5, .0), held + vec(2.4, -.6, -1.8), held + vec(2.7, -.3, -5.0), held + vec(3.0, .3, -8.6), held + vec(3.4, .9, -12.0), held + vec(3.9, 1.5, -15.2)],
            [held + vec(.1, .3, .75), held + vec(.3, .9, -1.4), held + vec(.5, 1.5, -5.0), held + vec(.8, 2.1, -9.0), held + vec(1.1, 2.7, -12.7), held + vec(1.4, 3.2, -16.2)],
            [elbow + vec(0, .1, 1.25), elbow + vec(.1, 1.4, -.8), vec(elbow[0], 2.5, 13.4), vec(elbow[0] + .1, 3.1, 9.6), vec(elbow[0] + .2, 3.7, 5.9), vec(elbow[0] + .3, 4.3, 2.1)],
            [over + vec(.1, .2, 1.40), over + vec(.2, 1.6, -.7), vec(over[0] + .2, 2.8, 13.7), vec(over[0] + .2, 2.9, 9.6), vec(over[0] + .2, 3.5, 5.9), vec(over[0] + .3, 4.2, 2.0)],
            [shoulder + vec(.2, .2, 1.45), shoulder + vec(.3, 1.8, -.6), vec(shoulder[0] + .3, 2.9, 14.0), vec(shoulder[0] + .3, 2.7, 9.6), vec(shoulder[0] + .3, 3.2, 5.9), vec(shoulder[0] + .3, 4.0, 2.0)]],
        [  # from her breast round the shoulder: each from its upper edge over the arm to the hem
            [t(-1.05, -1.95, 19.75), t(.35, -2.55, 18.5), held + vec(-.9, .5, 1.5), held + vec(0, -.1, .35), held + vec(-.35, -.25, -2.3), held + vec(.75, .25, -4.7)],
            [t(.95, -1.75, 20.5), t(2.3, -2.3, 19.0), held + vec(.3, .6, 1.45), held + vec(1.0, -.1, .1), held + vec(1.0, -.2, -3.4), held + vec(1.5, .3, -6.7)],
            [t(2.15, -1.05, 21.15), shoulder + vec(.8, -1.2, -.2), mid + vec(.1, -.3, 1.15), mid + vec(1.1, -.6, -.4), mid + vec(1.3, -.6, -3.9), mid + vec(1.6, -.5, -6.9)],
            [t(2.5, .25, 21.25), shoulder + vec(1.25, .25, -.10), elbow + vec(.35, -.2, .95), elbow + vec(1.05, .1, -.6), elbow + vec(.9, .2, -4.4), vec(elbow[0] + 1.3, elbow[1] + .2, 2.9)],
            [t(1.8, 1.75, 21.1), shoulder + vec(.35, 2.35, -.6), elbow + vec(-.7, 2.3, .3), elbow + vec(-.5, 2.7, -1.8), elbow + vec(-.4, 2.6, -4.8), vec(elbow[0] - .3, elbow[1] + 3.3, 2.3)]]]
    sheet = np.array([*(np.array(sheets[0]) * opens + np.array(sheets[1]) * (1 - opens)), *np.array(back)])
    if p.get('snug'):  # Her head has gone out of it, and its upper edge goes after her neck: nobody looks into it from above.
        neck = t(0, .35, 20.0) * .45 + w.head_at * .55
        for row, much in ((0, .62), (1, .22)):
            sheet[-4:, row] += (neck - sheet[-4:, row]) * much * p['snug']
    grid = finer(sheet.transpose(1, 0, 2), 46, 96)
    grid = drawn(grid, (((.13, .55), (.52, .98)), ((.20, .50), (.72, .80)), ((.08, .70), (.30, .99))), .55, 1.3)  # from the shoulder that carries it to her free side
    grid = wavy(grid, 5.5, .80, lead=.12, start=.40, seed=.8)
    r, c = np.linspace(0, 1, grid.shape[0])[:, None], np.linspace(0, 1, grid.shape[1])[None]
    grid[..., 2] += smooth(.6, 1, r) * .45 * np.sin(2 * math.pi * 5.5 * c + 2.2)  # so its hem is no straight line, not even in black
    free = smooth(.70, 1, c) * smooth(.42, 1, r) * blow  # what nothing holds flutters
    gust = 2 * math.pi * p.get('gust', 0)
    grid = grid + free[..., None] * (np.sin(17 * c + 4 * r - 1.2 - gust)[..., None] * vec(.2, .85, .8))
    if 'gust' in p:  # and all that hangs moves a little, one part after the other
        grid = grid + (smooth(.35, 1, r) * (np.sin(9 * c - gust) - np.sin(9 * c)))[..., None] * vec(.10, .26, .04) * (.35 + blow)
    grid = worn(grid, .85, 3)
    grid[..., 2] = np.maximum(grid[..., 2], .5)
    return grid


def wrap(cut, w, p):
    grid, t, a, opens = wrap_as(w, p), (lambda *q: w.wear(vec(*q))), w.arms[1], p.get('opens')
    r, c = np.linspace(0, 1, grid.shape[0])[:, None], np.linspace(0, 1, grid.shape[1])[None]
    cut.begin('wrap')
    cut.cloth(grid, thin(r, c, .40, .14), felt, 'wrap inside', 'hem')
    # Its upper edge is turned over once, low, so that her neck and her face are free
    top = between(grid[1] + (0, 0, .05), 60)
    put(cut, 'wrap edge', chain(top, np.interp(np.linspace(0, 1, 60), (0, .3, .6, 1), (.34, .46, .44, .30)), .05), top, 1.2, 'wrap', .12)
    # What she holds of it is gathered in her fist
    g = a['grip']
    put(cut, 'wrap fist', chain(between([a['at'] - g * 1.5 - vec(0, 0, .3), a['at'] - g * .6, a['at'] + g * .7, a['at'] + g * 1.7 - vec(0, 0, .3)], 14), np.interp(np.linspace(0, 1, 14), (0, .3, .7, 1), (.30, .46, .50, .34)), .1), [a['at'] - g, a['at'] + g], 2.0, 'wrap', .08)
    # One corner of it, twisted, goes under her free arm and holds all of it
    line = ([t(2.3, -.7, 21.1), t(1.2, -1.9, 20.0)] if opens else [grid[1, 2]]) + [t(-1.5, -1.75, 19.0), t(-2.2, -1.1, 18.2), t(-2.45, .1, 18.0), t(-2.2, 1.7, 18.4), grid[3, -3]]
    put(cut, 'wrap knot', chain(between(line, 40), np.interp(np.linspace(0, 1, 40), (0, .5, 1), (.34, .30, .42)), .05, .7, [unit(v - w.wear(vec(0, 0, 18))) for v in between(line, 39)]), line, 1.2, 'wrap', .10)


def skirt_as(w, p):
    """It hangs over her legs, so that one sees on which of them she stands: straight down from the hip on that side, and over the knee on the other one, where it is tight. Between them it falls in."""
    hip, blow, columns = w.places[0], p['blow'], 96
    a = np.linspace(0, 2 * math.pi, columns, endpoint=False)
    ways = np.column_stack([np.sin(a), -np.cos(a)])
    apart = lambda q, one, two: np.linalg.norm(q - one - np.clip(((q - one) @ (two - one)) / max((two - one) @ (two - one), 1e-6), 0, 1)[..., None] * (two - one), axis=-1)
    knees = {s: w.legs[s]['knee'] for s in (1, -1)}
    free = max((1, -1), key=lambda s: -knees[s][1] + abs(knees[s][0] - hip[0]) * .3)  # the leg that does not carry her
    rows, lowest = [], p.get('hem', 2.2) - 1.7 * smooth(8.6, 6.4, hip[2])  # on the ground when she kneels
    heights = np.linspace(hip[2] - .4, lowest, 26)
    for z in heights:
        far = smooth(hip[2] - .4, lowest, z)
        middle, there = np.zeros(2), []
        for s in (1, -1):
            l = w.legs[s]
            if z > l['knee'][2]:
                t = (l['hip'][2] - z) / (l['hip'][2] - l['knee'][2])
                one = two = (l['hip'] + (l['knee'] - l['hip']) * np.clip(t, 0, 1))[:2]
                r = 1.72 - .30 * t
            else:
                t = np.clip((l['knee'][2] - z) / (l['knee'][2] - l['ankle'][2]), 0, 1)
                one, two = l['knee'][:2] + (0, .25 * t), (l['knee'] + (l['ankle'] - l['knee']) * t)[:2]
                r = 1.42 + .28 * t
            if s == free:  # that knee stands out
                one = one + (0, -.45 * smooth(hip[2], l['knee'][2], z))
            there.append((one, two, r))
            middle += (one + two) / 4
        out = np.linspace(6.5, .3, 160)
        q = middle + ways[:, None] * out[None, :, None]
        d, e = (apart(q, one, two) - r for one, two, r in there)
        k = 1.5 + 1.2 * far
        h = np.maximum(k - np.abs(d - e), 0) / k
        (one, two, r), (three, four, o) = there
        d = np.minimum(np.minimum(d, e) - h * h * k / 4, apart(q, (one + two) / 2, (three + four) / 2) - min(r, o) * .90)  # cloth goes from one leg to the other
        at = out[np.argmax(d < 0, axis=1)]
        at = sum(np.roll(at, i) for i in range(-2, 3)) / 5
        rows.append(np.column_stack([middle + ways * at[:, None] - np.array((.55 * blow * far ** 2, 0)), np.full(columns, z)]))
    low, t = w.ways(14.2), (lambda *q: w.wear(vec(*q)))
    top = [np.array([m + low @ vec(x * i, y * j, 0) for i, j in ways]) for m, x, y in ((t(0, .06, 16.0), 1.98, 1.66), (t(0, .10, 15.1), 2.28, 1.92))]
    grid = finer(np.array(top + rows[1:]), 44, columns)
    # Folds: none where the knee holds it tight, deep between her legs and behind her, and all of them come from the hip that carries her
    r = np.linspace(0, 1, 44)[:, None]
    knee = math.atan2(knees[free][0] - grid[20, :, 0].mean(), -(knees[free][1] - grid[20, :, 1].mean()))
    off = np.abs((a - knee + math.pi) % (2 * math.pi) - math.pi)
    tight = 1 - .85 * np.exp(-(off / .55) ** 2)
    f = a * 9 - free * 1.6 * smooth(.1, .8, r) + 1.3 * np.sin(2 * a + 1)
    wave = 1 - 2 * np.abs(np.sin(f / 2)) ** .75
    normal = np.column_stack([ways, np.zeros(columns)])
    grid = grid + normal * (wave * tight * (.10 + .34 * smooth(.2, 1, r)) * smooth(.04, .2, r))[..., None]
    if 'gust' in p:
        gust = 2 * math.pi * p['gust']
        grid = grid + normal * (smooth(.4, 1, r) * tight * .10 * (np.sin(3 * a - gust) - np.sin(3 * a)))[..., None]
    grid = worn(grid, .60, 8)
    if p.get('tucked'):  # On her free side the hem is up in her sash, so that one sees that boot
        k = p['tucked'] * smooth(-.35, .75, -ways[:, 0] - .25 * ways[:, 1])
        top = grid[8, :, 2]
        grid[8:, :, 2] = top - (top - grid[8:, :, 2]) * (1 - k)
    return grid


def skirt(cut, w, p):
    grid = skirt_as(w, p)
    r = np.linspace(0, 1, grid.shape[0])[:, None]
    cut.begin('skirt')
    cut.cloth(grid, thin(r, np.linspace(0, 1, grid.shape[1])[None], .26, .12, True), linen, 'skirt hem', closed=True)


def boots(cut, w):
    for s in (1, -1):
        shape, sole, _ = w.boot(s, .42)
        l = w.legs[s]
        around = [l['ankle'], l['knee'], l['foot'], l['foot'] + l['way'] * w.b['foot'][0] * .75]
        put(cut, f'boot{s}', shape, around, 1.9, 'boots', .13)
        put(cut, f'sole{s}', sole, around[2:], 1.9, 'sole', .13)
        put(cut, f'leg{s}', limb(l['knee'] * .3 + l['ankle'] * .7, l['ankle'], .78, .78), [l['knee'], l['ankle']], 1.4, 'skirt', .16)


def her_head(cut, w, p):
    size = w.b['head']
    face = Old(**dict(FACES['her'], **dict(FELT[p.get('feel', 'rest')], **p.get('face', {})), neck_form=w.neck_in_head()))
    head_on(cut, w, face, [('hair', job) for job in hair()], face.lived())
    cut.face = w.head_at, w.head_ways, size
    cut.flush = 'head', 'skin', w.head_at, w.head_ways, size, face.s.get('flush', ())
    cut.shade = ('head', 'chest'), w.head_at, w.head_ways, size
    cut.ears = 'head', w.head_at, w.head_ways, size, face.s['ears'], face.s['ear'], face.s['fine']


def head_and_hat(cut, w, p, pose):
    """As head_show.py and face_show.py ask for it."""
    her_head(cut, w, p)


def person(p):
    return Person(p, BUILD)


def build(pose='stand', **more):
    p, cut = dict(POSES[pose], **more), Cut(MATTERS)
    w = person(p)
    her_head(cut, w, p)
    spine, place, two = np.array(w.places), (lambda x, y, z: w.wear(vec(x, y, z))), (1, -1)
    arms, trunk = {s: w.arm(s) for s in two}, w.trunk()
    back = both(.9, trunk, ball(place(0, 1.45, 19.5), (1.95, 1.35, 1.70), w.ways(19.5)), ball(place(0, -1.15, 15.7), (1.60, 1.20, 1.25)))  # what a lifetime leaves: a round upper back, a belly
    bare = both(.32, w.bare(), *[a[0] for a in arms.values()])
    put(cut, 'chest', within(.02, bare, side(w.on_head(0, .1, -.02), w.head_ways @ vec(0, 0, 1)), side(place(0, 0, 18.6), -w.ways(18.6)[:, 2])), spine[-12:], 3.9, 'skin', .12)
    waist = place(0, 0, 15.6), w.ways(15.6) @ vec(0, 0, 1)
    neck = lambda q: ((q - place(0, 0, 20.15)) @ w.ways(20.0)) @ vec(0, -.42, 1)
    sleeves = [beyond(thicker(both(.30, arms[s][0], limb(w.arms[s]['shoulder'], w.arms[s]['elbow'], .8, .72)), .20 if s < 0 else -.30), w.arms[s]['shoulder'] + (w.arms[s]['elbow'] - w.arms[s]['shoulder']) * 1.02, -unit(w.arms[s]['elbow'] - w.arms[s]['shoulder'])) for s in two]
    plain = within(.06, both(.35, beyond(thicker(back, .20), *waist), *sleeves), neck)
    creases = [(place(x, y, z), w.ways(z) @ unit(vec(*n)), much) for (x, y, z), n, much in (((-1.0, -2.0, 17.4), (.35, 0, 1), 1.5), ((-.6, -2.2, 16.7), (.25, 0, 1), 1.6), ((-1.7, -1.4, 18.5), (.75, 0, 1), 1.1), ((-1.9, 1.2, 17.3), (-.3, 0, 1), 1.4))]
    for s, way in ((-1, .5), (-1, .72)):  # and where her arm bends
        u, e = w.arms[s]['shoulder'], w.arms[s]['elbow']
        creases.append((u + (e - u) * way, unit(unit(e - u) + vec(0, .5 - way, .35)), 1.0))

    def dress(q):
        """Worn linen breaks, always in the same places."""
        return plain(q) + sum(.15 * np.exp(-(((q - p) @ n) / .11) ** 2 - (np.linalg.norm(q - p, axis=1) / much) ** 2) for p, n, much in creases)
    ends = [w.arms[s][k] for s in two for k in ('shoulder', 'elbow')]
    put(cut, 'dress', dress, np.vstack([spine[8:], ends]), 2.8, 'dress', .13)
    for s in two:  # rolled up to the elbow, always: sleeves burn
        a = w.arms[s]
        lower = arms[s][1]
        if s < 0:  # the sinews of an old hand, from the knuckles to the wrist
            over = lambda x, z: a['at'] + a['ways'] @ vec(x, .62, z) * a['big']
            lower = without(.05, lower, *[chain(between([over(.10, z), over(-.45, z * .85), over(-.85, z * .7) + a['ways'] @ vec(0, .25, 0)], 7), np.linspace(.06, .02, 7), .02) for z in (-.32, .0, .32)])
        put(cut, f'arm{s}', lower, [a['elbow'], a['wrist'], a['at']], 2.3, 'skin', .10)
        along = unit(a['elbow'] - a['shoulder'])
        put(cut, f'roll{s}', both(.05, *[within(.10, limb(a['elbow'] - along * .55, a['elbow'] + along * .1, *((1.16, 1.10) if s < 0 else (.80, .77))), side(a['elbow'] - along * z, along), side(a['elbow'] - along * (z + .42), -along)) for z in (-.05, .38)]), [a['elbow']], 2.0, 'dress', .10)
    girth = lambda q: (q - place(0, 0, 15.9)) @ w.ways(15.9)
    put(cut, 'sash', lambda q: np.maximum(back(q) - .40, np.abs(girth(q)[:, 2]) - .62), spine[4:16], 2.9, 'sash', .13)
    skirt(cut, w, p)
    boots(cut, w)
    wrap(cut, w, p)
    settle(cut)
    return cut
