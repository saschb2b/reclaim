"""Jelle, the miller whose wheel has not turned for fifty years. Sixty-two. He has carried sacks since he was a boy: broad and heavy, his weight on his heels and his belly before him, and his back is as
straight as it was. His forearms are larger than anybody's. His hands have nothing to do any more, so he puts his thumbs behind his belt.

He is built with his arms a little away from him (`neutral`), and his bones (jelle_bones.py) do the rest. Nothing hangs on him."""
import math

import numpy as np

import body
import head
from body import HIS, Person, beyond, head_on, put, settle
from cut import Cut
from faces import FACES, FLUSH
from hair import cap, surface
from her import Old
from okka import painted
from sculpt import ball, both, chain, limb, mirrored, side, thicker, within, without
from ways import between, smooth, unit, vec

MATTERS = {
    'skin': (192, 130, 98), 'fold': (148, 92, 70), 'lip': (168, 100, 84), 'lip line': (100, 52, 46), 'teeth': (232, 222, 198), 'mouth': (88, 32, 34), 'tongue in mouth': (200, 100, 88), 'white': (244, 238, 226), 'iris': (88, 104, 108), 'iris dark': (48, 58, 64), 'iris light': (134, 150, 150),
    'pupil': (22, 20, 22), 'glint': (255, 255, 250, 0, 1), 'spark': (255, 190, 90, 0, 1), 'line': (48, 36, 34), 'brow': (196, 190, 180), 'hair': (204, 198, 188),
    # Canvas that was blue once, until the flour had got into it for good, linen, and trousers of the same cloth as the sacks. His cap is dark wool below the flour
    'cap': (104, 98, 90), 'cap dusty': (136, 130, 120), 'cap flour': (172, 166, 153), 'peak': (92, 86, 80), 'jacket': (122, 124, 122), 'collar': (112, 114, 113), 'cuff': (150, 149, 142), 'shirt': (190, 176, 148), 'shirt hem': (168, 152, 126), 'button': (82, 72, 62),
    'trousers': (98, 84, 72), 'belt': (72, 50, 38), 'buckle': (136, 122, 98), 'boots': (78, 56, 44), 'welt': (128, 100, 72), 'sole': (54, 46, 44), 'lace': (150, 134, 108)}

BUILD = dict(HIS, hips=9.1, neck=15.4, head=6.7, leg=(3.95, 3.8), arm=(4.5, 4.1), shoulder=3.75, ribs=(2.95, 2.05, 2.0), waist=(2.75, 2.25, 1.75), pelvis=(2.45, 1.85, 1.55), hip=(1.3, 1.45, 1.5), seat=1.2, joint=1.62, thigh=(1.60, 1.25),
             calf=1.20, ankle=.86, upper=(1.05, .88), fore=(1.14, .68), hand=1.55, deltoid=1.30, girdle=(1.25, 1.10), slope=(.92, .92, .82, .68), neck_thick=.168, foot=(5.5, 1.36))


def hand(at, out, pole, grip):
    return at, grip, out, pole


NEUTRAL = dict(hips=(0, 0, 0), below=(0, 0, 0), above=(0, 0, 0), head=(0, -4, 0), neck=(0, -.45, .05), feet=((2.3, 0, 0), (-2.3, 0, 0)), toes=((.34, -1, 0), (-.34, -1, 0)), knees=((.16, -1, 0), (-.16, -1, 0)),
               left=((9.6, -.2, 8.2), (0, -1, -.05), (.76, -.05, -.64), (.2, 1, .1)), right=((-9.6, -.2, 8.2), (0, -1, -.05), (-.76, -.05, -.64), (-.2, 1, .1)), fingers={1: .35, -1: .35})
# Heavy and upright: his heels carry him, his belly goes first, and both thumbs are behind his belt
STANDS = dict(NEUTRAL, hips=(-.25, -.45, -.10), below=(0, -7, 1.5), above=(0, -5, -1.5), head=(0, -6, 0), feet=((2.7, -.7, 0), (-2.5, .2, 0)), toes=((.52, -1, 0), (-.40, -1, 0)), knees=((.25, -1, 0), (-.2, -1, 0)),
              left=hand((3.25, -2.75, 10.1), (-.40, -.20, -.90), (.12, 1, .15), (-.55, .62, .45)), right=hand((-3.45, -2.55, 9.95), (.40, -.20, -.90), (-.12, 1, .15), (.55, .62, .45)), fingers={1: .42, -1: .42})
SEAT = 4.2
# He sits as he stands, straight and wide, a hand on each knee
SITS = dict(NEUTRAL, hips=(0, .3, SEAT + 1.75 - 9.1), below=(0, -2, 0), above=(0, 3, 0), head=(0, -12, 0), feet=((3.5, -5.6, 0), (-3.3, -5.0, 0)), toes=((.45, -1, 0), (-.50, -1, 0)), knees=((.42, -.5, 1), (-.42, -.5, 1)),
            left=hand((3.1, -4.5, 7.0), (-.12, -.85, -.40), (1, .5, .1), (-.75, .15, .30)), right=hand((-2.9, -4.1, 7.05), (.12, -.85, -.40), (-1, .5, .1), (.75, .15, .30)), fingers={1: .30, -1: .35})
POSES = dict(neutral=NEUTRAL, stand=STANDS, sit=SITS)

# ---- His head ----

# Wide at the jaw, with a full neck below it
head.OUTLINE['jelle'] = np.array([
    (0.00, .140, -.250, -.110, .06, 2.3), (0.05, .212, -.306, -.096, .08, 2.3), (0.10, .268, -.318, -.078, .10, 2.25), (0.15, .304, -.324, -.056, .12, 2.15), (0.20, .322, -.328, -.038, .13, 2.10),
    (0.26, .336, -.330, -.022, .15, 2.15), (0.32, .344, -.331, -.008, .18, 2.25), (0.38, .346, -.329, .004, .24, 2.35), (0.45, .342, -.322, .020, .30, 2.30), (0.52, .334, -.310, .040, .32, 2.20), (0.60, .302, -.268, .060, .32, 2.05), (0.70, .200, -.162, .070, .22, 2.0)])
FACES['jelle'] = dict(head.HIM, outline='jelle', fine=.10, planes=True, turn_out=7, front=1.0, veil=.60,
                      eye=(.164, -.208, .436), eye_scale=.90, iris=.72, pupil=.46, slant=-.10, open_up=.42, open_down=.24, flat=.55, lid=.028, lashes=.0,
                      cheek_up=-.004, bone=.0, jaw=.020, full=.016, chin_out=.0, round=1.0, lips=.40, line=.30, mouth_wide=.120, mouth_up=-.030, smile=.010, smirk=.0, bend=2.4, nose_high=1.0, flush=FLUSH, ears=(1, -1), ear=1.15,
                      brows=((.060, .590, .026), (.128, .606, .036), (.216, .586, .034), (.300, .536, .016)))
FELT = dict(rest={}, shut=dict(shut=1.0, brow_add=((-.004,) * 4,) * 2), glad=dict(shut=.55, meet=.10, slant=-.06, brow_add=((.012, .020, .016, .002),) * 2, smile=.046, mouth_wide=.140, mouth_up=-.016, lips=.36, laughs=.8))


class Jelle(Old):
    """A heavy nose, bags below his eyes, and cheeks that the years have pulled down."""

    def nose_plane(self, face):
        up = .014 * self.s.get('laughs', 0.0)
        face = both(.060, face, mirrored(ball((.206, -.256, .296 + up), (.096, .064, .064))))
        face = both(.050, face, mirrored(ball((.232, -.196, .150), (.066, .066, .066))))
        face = without(.022, face, mirrored(chain(between([(.090, -.340, .352), (.164, -.330, .322), (.240, -.288, .340)], 7), np.full(7, .010), .004)))
        face = both(.030, face, mirrored(chain(between([(.100, -.322, .528), (.196, -.300, .524), (.290, -.230, .490)], 8), np.linspace(.016, .024, 8), .006)))
        ridge = chain(between([(0, -.308, .492), (0, -.334, .436), (0, -.362, .386), (0, -.384, .330), (0, -.386, .304)], 12), np.interp(np.linspace(0, 1, 12), (0, .35, .6, .85, 1), (.026, .032, .038, .050, .058)), .010)
        nose = both(.030, ridge, mirrored(ball((.064, -.340, .300), (.042, .042, .033))), limb((0, -.330, .288), (0, -.374, .292), .022, .028))
        return both(.030, face, nose)

    def lived(self):
        lines = [[(s * x * (1 - .036 * i), z - much * i, r) for x, z, much, r in ((.288, .458, .028, .001), (.308, .464, .036, .0046), (.324, .476, .046, .0040), (.334, .490, .056, .001))] for i in range(2) for s in (1, -1)]
        lines += [[(s * .096, .330, .001), (s * .158, .300, .0050), (s * .232, .318, .001)] for s in (1, -1)]
        return self.marks([between(line, 10) for line in lines], 'fold', .002)


def whiskers():
    """A moustache that hides his mouth, and what is left of his hair, from one ear round to the other."""
    low, high = (-.75, -.60, -.10), (.75, .80, 1.00)
    grown = within(.02, cap(((0, .95), (48, .80), (66, .56), (78, .42), (92, .30), (110, .17), (180, .07)), .040), lambda p: p[:, 2] - .70)
    tufts = mirrored(both(.03, ball((.345, -.050, .40), (.045, .075, .11)), ball((.340, .100, .22), (.060, .11, .10))))
    grain = lambda p: .010 * np.sin(17 * np.arctan2(p[:, 0], .1 - p[:, 1]) + 6 * p[:, 2])
    behind = lambda p: both(.05, grown, tufts)(p) + grain(p)
    lip = mirrored(chain(between([(.000, -.366, .262), (.062, -.384, .250), (.132, -.352, .205), (.190, -.304, .140)], 10), np.interp(np.linspace(0, 1, 10), (0, .3, .7, 1), (.036, .052, .050, .014)), .02))
    return [painted(within(.01, behind), low, high, .013, lambda p: np.full(len(p), 'hair')), surface(lambda p: lip(p) + .007 * np.sin(70 * p[:, 0] + 20 * p[:, 2]), low, high, .010, 'hair')]


def flat_cap():
    """A flat cap of heavy wool, old and slack: a narrow band, and on it a crown that is wider than his head, lies over to the front onto its peak and hangs over his left ear. Eight pieces meet under a
    button. From above its seams and its loose edge are what tells it from a bald head."""
    low, high = (-.95, -1.0, .30), (1.0, 1.05, 1.45)
    tilt = lambda p: p[:, 2] - .16 * (p[:, 1] - .1)  # the plane in which it sits: higher in front
    ways = np.stack([unit(vec(1, 0, -.13)), unit(vec(0, 1, .25)), unit(vec(.13, -.25, 1))], axis=1)
    middle = vec(.045, .085, .935)
    band = ball((0, .085, .760), (.392, .440, .250))

    def crown(p):  # a cushion with a flat top and a loose edge: as wide as it gets a third from below
        q = (p - middle) @ ways
        turn = np.arctan2(q[:, 1], q[:, 0])
        loose = 1 + .035 * np.sin(2 * turn + .7) + .018 * np.sin(5 * turn + 2.1)
        out = np.hypot(q[:, 0] / .480, q[:, 1] / .515) / loose
        high_ = np.where(q[:, 2] > 0, .135, .105)
        full = ((out ** 2.6 + (np.abs(q[:, 2]) / high_) ** 2.0) ** (1 / 2.3) - 1) * .115
        seam = np.abs(np.sin(4 * turn + .39)) / 4 * np.hypot(q[:, 0], q[:, 1])  # how far it is to the next seam
        open_ = smooth(.03, .16, np.hypot(q[:, 0], q[:, 1])) * (q[:, 2] > -.02)
        pulled = .65 + .35 * np.sin(1.7 * turn + .8)  # no seam is drawn as tight as the next
        sunk = .020 * np.exp(-((q[:, 0] + .10) ** 2 + (q[:, 1] - .06) ** 2) / .030)  # where he takes hold of it
        return full + open_ * pulled * .013 * np.exp(-(seam / .018) ** 2) - .003 * open_ * np.exp(-((seam - .075) / .05) ** 2) + sunk
    button = middle + ways @ vec(0, 0, .128)
    whole = both(.03, within(.03, band, lambda p: .690 - tilt(p)), crown)
    whole = both(.008, whole, ball(button, (.040, .040, .026), ways))

    def brim(p):  # a stiff crescent, bowed down at both sides
        x, y = p[:, 0], p[:, 1]
        far = np.hypot(x / .400, (y + .16) / .435) - 1
        high_ = .790 - .55 * x * x + .07 * (y + .40)
        return np.maximum(np.maximum(far * .40, np.abs(p[:, 2] - high_) - .024), y + .16)

    def wool(p):  # flour lies where it falls: on top, in patches, and not on the edge that hangs
        q = (p - middle) @ ways
        lies = q[:, 2] / .13 + .35 * np.sin(7 * q[:, 0] + 1.3) * np.sin(6 * q[:, 1] + .4) - .55 * np.hypot(q[:, 0] - .05, q[:, 1] + .05) / .5
        return np.where(lies > .62, 'cap flour', np.where(lies > .36, 'cap dusty', 'cap'))
    return [painted(whole, low, high, .012, wool), surface(brim, (-.5, -.80, .45), (.5, 0, .95), .010, 'peak')]


def his_head(cut, w, p):
    size = w.b['head']
    face = Jelle(**dict(FACES['jelle'], **dict(FELT[p.get('feel', 'rest')], **p.get('face', {})), neck_form=w.neck_in_head()))
    head_on(cut, w, face, [('hair', job) for job in whiskers()] + [(part, job) for part, job in zip(('cap', 'peak'), flat_cap())], face.lived())
    cut.face = w.head_at, w.head_ways, size
    cut.flush = 'head', 'skin', w.head_at, w.head_ways, size, face.s.get('flush', ())
    cut.shade = ('head', 'chest'), w.head_at, w.head_ways, size
    cut.ears = 'head', w.head_at, w.head_ways, size, face.s['ears'], face.s['ear'], face.s['fine']


def __getattr__(name):
    """His skeleton, for whoever packs him (her_pack.py). Only when asked for, because jelle_bones.py needs this file first."""
    if name == 'Skeleton':
        from jelle_bones import Skeleton
        return Skeleton
    raise AttributeError(name)


# ---- His clothes ----

def person(p):
    return Person(p, BUILD)


def creased(shape, lines, k=.16):
    """Folds that are there as forms, because no line draws them: each is (places, how wide, how deep). Cloth stands up beside where it goes in."""
    def far(p):
        d = shape(p)
        close = np.abs(d) < .8
        q, off = p[close], np.zeros(int(close.sum()))
        for points, wide, deep in lines:
            points = between([vec(*one) for one in points], 7)
            best, along = np.full(len(q), 1e9), np.zeros(len(q))
            for i in range(len(points) - 1):
                a, way = points[i], points[i + 1] - points[i]
                t = np.clip((q - a) @ way / max(way @ way, 1e-9), 0, 1)
                off_line = np.linalg.norm(q - a - t[:, None] * way, axis=1)
                nearer = off_line < best
                best[nearer], along[nearer] = off_line[nearer], (i + t[nearer]) / (len(points) - 1)
            ends = np.sin(np.pi * np.clip(along * .84 + .08, 0, 1))
            off += deep * ends * (np.exp(-(best / wide) ** 2) - .55 * np.exp(-((best - 1.9 * wide) / (.9 * wide)) ** 2))
        d[close] += off
        return d
    return far


def build(pose='neutral', **more):
    p, cut = dict(POSES[pose], **more), Cut(MATTERS)
    w = person(p)
    his_head(cut, w, p)
    spine, place, two = np.array(w.places), (lambda x, y, z: w.wear(vec(x, y, z))), (1, -1)
    arms, trunk = {s: w.arm(s) for s in two}, w.trunk()
    along = {s: unit(w.arms[s]['elbow'] - w.arms[s]['shoulder']) for s in two}
    lower = {s: unit(w.arms[s]['wrist'] - w.arms[s]['elbow']) for s in two}
    seat = both(.6, w.lump((0, .10, 14.2), np.array(BUILD['pelvis']) * 1.04), *w.pairs((BUILD['joint'], .1, 13.2), BUILD['hip']))
    belly = ball(place(0, -1.05, 15.7), (2.35, 1.95, 2.0), w.ways(15.7))
    whole = both(.9, trunk, belly)
    neck = lambda q: ((q - place(0, -.2, 21.25)) @ w.ways(20.0)) @ vec(0, -.50, 1)
    low = place(0, 0, 14.0)
    above = lambda wide: both(.1, limb(place(0, .30, 20.3), w.on_head(0, .10, .25), wide, wide * 1.25), limb(place(0, -.9, 20.7), place(0, -2.2, 19.4), wide * .75, wide * .30))
    outside = lambda wide: (lambda q, shape=above(wide): -shape(q))
    # A linen shirt over his belly, drawn in by the belt and full above it
    shirt = within(.06, thicker(whole, .14), outside(1.45), lambda q: (low - q) @ w.ways(14.0)[:, 2] + .15, lambda q: ((q - place(0, .9, 17)) @ w.ways(17))[:, 1], lambda q: np.abs(((q - place(0, 0, 17)) @ w.ways(17))[:, 0]) - 2.9)
    shirt = creased(shirt, [([place(x, -3.2, 14.9), place(x * 1.15, -3.25, 15.9), place(x * .95, -2.9, 17.1)], .19, .17) for x in (-1.75, -1.0, -.25, .55, 1.35, 2.0)])
    put(cut, 'shirt', shirt, spine[4:], 3.8, 'shirt', .12)
    put(cut, 'placket', within(.03, thicker(whole, .21), outside(1.48), lambda q: np.abs(((q - place(0, 0, 17)) @ w.ways(17))[:, 0] - .05) - .24, lambda q: ((q - place(0, -.5, 17)) @ w.ways(17))[:, 1], lambda q: (low - q) @ w.ways(14.0)[:, 2] - .8), spine[6:], 3.8, 'shirt hem', .11)
    # His jacket of canvas: straight down from his shoulders, open, because it has not met before his belly for years
    shoulders = ball(place(0, .15, 19.85), (BUILD['shoulder'] + .25, 1.75, 1.25), w.ways(19.85))
    skirts = ball(place(0, .30, 14.3), (3.05, 2.45, 3.1), w.ways(14.0))
    slab = both(.9, both(.7, trunk, shoulders), ball(place(0, .1, 16.6), (2.95, 2.25, 2.6), w.ways(16.6)), skirts)
    sleeves = []
    for s in two:
        a = w.arms[s]
        end = a['elbow'] + lower[s] * 1.15
        sleeves.append(within(.06, both(.35, thicker(both(.3, arms[s][0], limb(a['shoulder'], a['elbow'], 1.16, 1.06)), .16), limb(a['elbow'], end + lower[s], 1.30, 1.18)), side(end, lower[s])))
    edge = lambda q: np.interp(q[:, 2], (w.places[0][2] - 2.5, place(0, 0, 14.6)[2], place(0, 0, 17.5)[2], place(0, 0, 20.2)[2]), (2.55, 2.45, 1.95, .95))
    opened = lambda q: np.minimum(edge(q) - np.abs(((q - place(0, 0, 17)) @ w.ways(17))[:, 0]), -((q - place(0, -.35, 17)) @ w.ways(17))[:, 1])
    hem = lambda q: (w.places[0] - q) @ w.frames[0][:, 2] - 1.75 + .10 * np.sin(1.7 * q[:, 0] + 1)
    coat = both(.45, thicker(slab, .30), *sleeves)
    lines = []
    for s in two:
        a, e, sh = w.arms[s], w.arms[s]['elbow'], w.arms[s]['shoulder']
        inner = unit(np.cross(along[s], lower[s]))
        bend = unit(lower[s] - along[s])
        lines += [([e + bend * .9 + inner * x - along[s] * t, e + bend * 1.25 - along[s] * (t * .6), e + bend * .9 - inner * x - along[s] * (t + .2)], .19, .26) for x, t in ((1.1, .15), (1.1, .95), (1.0, -.65))]
        lines += [([place(s * 2.75, -1.5, 18.9), place(s * 2.35, -2.2, 17.6), place(s * 2.35, -2.4, 15.6)], .27, .30), ([place(s * 2.9, 1.6, 19.0), place(s * 2.0, 2.3, 17.6), place(s * 1.5, 2.6, 15.0)], .30, .34), ([place(s * 3.05, .4, 17.8), place(s * 3.05, .7, 15.8), place(s * 3.1, .8, 13.6)], .30, .30),
                  ([place(s * .8, 2.4, 16.4), place(s * .9, 2.75, 14.6), place(s * 1.0, 2.8, 12.8)], .28, .28)]
    lines += [([place(0, 2.1, 20.0), place(.05, 2.5, 17), place(0, 2.8, 12.6)], .09, .10)]  # the seam down his back
    cloth = creased(coat, lines)
    put(cut, 'jacket', within(.07, cloth, outside(1.72), opened, hem), np.vstack([spine, [w.arms[s][k] for s in two for k in ('shoulder', 'elbow', 'wrist')]]), 4.0, 'jacket', .12)
    fall = place(0, .30, 20.3)
    band_ = lambda q: np.maximum(above(2.05)(q), -above(1.66)(q))
    put(cut, 'collar', within(.10, both(.25, lambda q: np.maximum(band_(q), np.abs((q - fall) @ w.ways(20.0) @ vec(0, -.30, 1) - .42) - .62), lambda q: np.maximum(thicker(slab, .50)(q), np.maximum(above(2.55)(q), -above(1.9)(q)))), lambda q: .58 + .28 * (20.9 - 20.0) - np.abs(((q - place(0, 0, 20)) @ w.ways(20))[:, 0]) - 2 * np.maximum(((q - place(0, -.8, 20)) @ w.ways(20))[:, 1], 0)), spine[-10:], 3.6, 'collar', .11)
    put(cut, 'chest', within(.02, w.bare(), side(w.on_head(0, .1, -.02), w.head_ways @ vec(0, 0, 1)), lambda q: -1.3 - neck(q)), spine[-10:], 3.2, 'skin', .12)
    for s in two:
        a = w.arms[s]
        put(cut, f'arm{s}', arms[s][1], [a['elbow'], a['wrist'], a['at']], 3.2, 'skin', .10)
        end = a['elbow'] + lower[s] * 1.05
        put(cut, f'roll{s}', both(.06, *[within(.10, limb(end - lower[s] * .9, end + lower[s] * .6, 1.46 - .08 * i, 1.40 - .08 * i), side(end + lower[s] * (z + .46), lower[s]), side(end + lower[s] * z, -lower[s])) for i, z in enumerate((-.50, -.04))]), [end], 2.6, 'cuff', .11)
    belt = lambda q: (q - place(0, 0, 14.45)) @ w.ways(14.45)
    put(cut, 'belt', lambda q: np.maximum(thicker(both(.6, whole, seat), .24)(q), np.abs(belt(q)[:, 2] + .10 * belt(q)[:, 1]) - .36), spine[:10], 3.8, 'belt', .11)
    put(cut, 'buckle', lambda q: np.maximum(np.maximum(thicker(both(.6, whole, seat), .33)(q), np.abs(belt(q)[:, 2] + .10 * belt(q)[:, 1]) - .44), np.maximum(np.abs(belt(q)[:, 0]) - .46, belt(q)[:, 1])), spine[:10], 3.8, 'buckle', .10)
    legs(cut, w, seat)
    settle(cut)
    return cut


def legs(cut, w, seat):
    """Wide trousers of heavy cloth: they stand on his boots and have more length than he needs, so they lie in folds there."""
    two, spine = (1, -1), np.array(w.places)
    parts, lines = [thicker(seat, .16)], []
    for s in two:
        l, t = w.legs[s], BUILD['thigh']
        h, k, a = l['hip'], l['knee'], l['ankle']
        end = k + (a - k) * .86
        shin, ahead = unit(a - k), unit(l['pole'] - unit(a - h) * (l['pole'] @ unit(a - h)))
        beside = np.cross(shin, ahead)
        parts.append(within(.05, both(.5, limb(h, k, t[0] * 1.10, 1.50), limb(k, end + shin, 1.48, 1.52)), side(end, shin)))
        around = lambda at, r, x, y: at + beside * x * r + ahead * y * r
        for z, turn_, deep in ((.80, .3, .15), (.66, -.5, .15), (.50, .4, .12)):
            at = k + (a - k) * z
            lines.append(([around(at + shin * .25, 1.5, math.cos(turn_ - .9), math.sin(turn_ + .9)), around(at, 1.5, math.cos(turn_ + .9), math.sin(turn_ + 1.5)), around(at - shin * .30, 1.5, math.cos(turn_ + 2.4), math.sin(turn_ + 1.0))], .19, 1.7 * deep))
        lines.append(([around(k - shin * 1.2, 1.5, .45, .9), around(k, 1.5, .1, 1), around(k + shin * 1.4, 1.5, -.35, .95)], .22, .22))
        lines.append(([h + ahead * 1.5 - beside * s * .9, (h + k) / 2 + ahead * 1.6 - beside * s * .1, k + ahead * 1.5 + beside * s * .5], .24, .20))
    cloth = creased(both(.35, *parts), lines)
    put(cut, 'trousers', within(.06, cloth, lambda q: (q - w.wear(vec(0, 0, 14.6))) @ w.ways(14.6)[:, 2]), np.vstack([spine[:5], [w.legs[s][k] for s in two for k in ('hip', 'knee', 'ankle')]]), 2.9, 'trousers', .13)
    for s in two:
        shape, sole, _ = w.shoe(s, .30)
        l = w.legs[s]
        around = [l['ankle'], l['foot'], l['foot'] + l['way'] * BUILD['foot'][0] * .7, l['foot'] - l['way'] * 1.6]
        put(cut, f'boot{s}', shape, around, 1.9, 'boots', .10)
        put(cut, f'sole{s}', sole, around[1:], 1.7, 'sole', .10)
        put(cut, f'welt{s}', w.welt(s), around[1:], 1.7, 'welt', .09)
        put(cut, f'lace{s}', w.laces(s), around[:3], 1.4, 'lace', .07)
