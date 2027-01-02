"""Okka, the oldest at the camp. She has cooked, carried water and hoed beans all her life, and it has made her wide and straight and not bent. Gran is the bent one. Seventy-six, angry with a friend for
fifty years, and kind. She folds in her hips when she bends, like a table, and never in her back.

She is built with her arms a little away from her (`neutral`), and her bones (okka_bones.py) do the rest: fists on her hips, at the pot, on the log. Nothing hangs on her. The spoon is in her hand while
she cooks."""
import math

import numpy as np

import body
import head
import looks
from body import HERS, Person, beyond, head_on, settle
from cut import Cut
from faces import FACES, FLUSH
from hair import cap, lock, surface
from her import Old, thin, worn
from sculpt import ball, both, chain, limb, mirrored, side, skin, thicker, within, without
from ways import between, smooth, unit, vec

MATTERS = {
    'skin': (196, 134, 102), 'fold': (150, 92, 70), 'lip': (176, 98, 84), 'lip line': (104, 48, 44), 'teeth': (240, 230, 208), 'mouth': (92, 30, 34), 'tongue in mouth': (206, 100, 88), 'white': (246, 240, 228), 'iris': (104, 74, 50), 'iris dark': (58, 40, 32), 'iris light': (156, 112, 72),
    'pupil': (22, 18, 20), 'glint': (255, 255, 250, 0, 1), 'spark': (255, 190, 90, 0, 1), 'line': (44, 32, 32), 'brow': (150, 142, 134), 'hair': (164, 156, 148), 'hair2': (142, 134, 127),
    # Wool as the brown sheep has it, a skirt dyed with heather until it was neither green nor grey, linen that has been washed a thousand times, and one red thing that she has had since she was young, and that is brown by now where the sun gets to it
    'jacket': (92, 68, 60), 'jacket hem': (70, 50, 46), 'shirt': (186, 170, 142), 'skirt': (92, 106, 92), 'skirt hem': (66, 78, 70), 'apron': (172, 154, 126), 'apron worn': (154, 135, 108), 'apron hem': (126, 108, 86), 'patch': (112, 122, 118),
    'scarf': (116, 52, 46), 'scarf worn': (125, 61, 52), 'scarf dark': (88, 40, 38), 'stocking': (126, 104, 88), 'boots': (78, 54, 42), 'sole': (48, 40, 40), 'welt': (122, 94, 68), 'lace': (146, 128, 102), 'wood': (188, 142, 94)}

# Wide at the shoulders and narrow enough at the waist that one sees the ground between her and her elbows. The head is smaller than Taper's, or nobody would see how wide she is
BUILD = dict(HERS, hips=9.0, neck=15.1, head=6.6, leg=(3.85, 3.75), arm=(4.80, 4.45), shoulder=3.55, ribs=(2.40, 1.62, 1.80), waist=(1.62, 1.36, 1.50), pelvis=(2.10, 1.60, 1.45), hip=(1.35, 1.45, 1.50), seat=1.15, bust=1.12, joint=1.55,
             thigh=(1.42, 1.02), calf=1.05, ankle=.70, neck_thick=.135, hand=1.27, upper=(.74, .58), fore=(.72, .46), deltoid=1.00, girdle=(.92, .82), slope=(.68, .66, .56, .44), foot=(5.1, 1.18))

NEUTRAL = dict(hips=(0, 0, 0), below=(0, 0, 0), above=(0, 0, 0), head=(0, -4, 0), neck=(0, -.55, .15), feet=((2.1, 0, 0), (-2.1, 0, 0)), toes=((.24, -1, 0), (-.24, -1, 0)), knees=((.12, -1, 0), (-.12, -1, 0)),
               left=((9.4, -.2, 7.2), (0, -1, -.05), (.72, -.05, -.69), (.2, 1, .1)), right=((-9.4, -.2, 7.2), (0, -1, -.05), (-.72, -.05, -.69), (-.2, 1, .1)), fingers={1: .35, -1: .35})
POSES = dict(neutral=NEUTRAL, stand=NEUTRAL)


# ---- Her head ----

# Broad and short, with a jaw that has said no for fifty years
head.OUTLINE['okka'] = np.array([
    (0.00, .104, -.246, -.118, .06, 2.3), (0.05, .172, -.300, -.104, .08, 2.3), (0.10, .228, -.310, -.084, .10, 2.25), (0.15, .264, -.316, -.060, .12, 2.15), (0.20, .284, -.322, -.040, .13, 2.10),
    (0.26, .304, -.326, -.022, .15, 2.15), (0.32, .322, -.329, -.008, .18, 2.25), (0.38, .334, -.328, .004, .24, 2.35), (0.45, .338, -.320, .020, .30, 2.30), (0.52, .332, -.306, .040, .32, 2.20), (0.60, .300, -.264, .060, .32, 2.05), (0.70, .200, -.162, .070, .22, 2.0)])
FACES['okka'] = dict(head.HER, outline='okka', fine=.10, planes=True, turn_out=7, front=1.0, veil=.60,
                     eye=(.160, -.207, .436), eye_scale=.98, iris=.72, pupil=.46, slant=-.06, open_up=.44, open_down=.24, flat=.55, lid=.026, lashes=.35,
                     cheek_up=-.004, bone=.010, jaw=.020, full=.010, chin_out=.012, round=1.0, lips=.46, line=.36, mouth_wide=.128, mouth_up=-.022, smile=.016, smirk=.0, bend=2.4, nose_high=1.0, flush=FLUSH, ears=(), ear=1.05,
                     brows=((.056, .604, .017), (.124, .612, .027), (.214, .592, .025), (.296, .548, .011)))
FELT = dict(rest={}, shut=dict(shut=1.0, brow_add=((-.004,) * 4,) * 2), glad=dict(shut=.55, meet=.10, slant=-.06, brow_add=((.012, .020, .016, .002),) * 2, smile=.046, mouth_wide=.150, mouth_up=-.012, lips=.42, laughs=.8))


class Okka(Old):
    """Flat cheeks, a short broad nose, two lines between her brows that Gran does not have."""

    def nose_plane(self, face):
        laughs = self.s.get('laughs', 0.0)
        up = .014 * laughs
        face = both(.060, face, mirrored(ball((.204, -.252, .300 + up), (.090, .058, .060))))
        face = both(.050, face, mirrored(ball((.216, -.196, .150), (.058, .060, .060))))  # what hangs at her jaw now
        face = without(.030, face, mirrored(chain(between([(.072, -.366, .290), (.126, -.346, .225 + up), (.160 + .02 * laughs, -.300, .130)], 9), np.linspace(.005, .016, 9), .004)))
        face = without(.022, face, mirrored(chain(between([(.090, -.338, .350), (.160, -.328, .322), (.236, -.286, .340)], 7), np.full(7, .008), .004)))
        face = both(.030, face, mirrored(chain(between([(.110, -.320, .520), (.196, -.298, .516), (.284, -.228, .486)], 8), np.linspace(.012, .020, 8), .006)))
        ridge = chain(between([(0, -.304, .486), (0, -.322, .430), (0, -.340, .384), (0, -.358, .330), (0, -.360, .308)], 12), np.interp(np.linspace(0, 1, 12), (0, .35, .6, .85, 1), (.022, .027, .032, .040, .046)), .010)
        nose = both(.028, ridge, mirrored(ball((.054, -.328, .298), (.034, .036, .027))), limb((0, -.322, .288), (0, -.352, .294), .018, .022))
        return both(.030, face, nose)

    def lived(self):
        laughs = self.s.get('laughs', 0.0)
        up = .014 * laughs
        lines = [[(s * .078, .300, .001), (s * .118, .250 + up, .0062), (s * .154, .190 + up, .0068), (s * .168, .134, .001)] for s in (1, -1)]
        lines += [[(s * .018, .556, .001), (s * .024, .596, .0052), (s * .020, .636, .001)] for s in (1, -1)]  # fifty years of being angry with somebody
        lines += [[(s * x * (1 - .036 * i), z - much * i, r) for x, z, much, r in ((.282, .458, .028, .001), (.302, .464, .036, .0046), (.318, .476, .046, .0040), (.328, .490, .056, .001))] for i in range(2) for s in (1, -1)]
        lines += [[(s * .092, .334, .001), (s * .152, .306 + up, .0042), (s * .224, .320 + up, .001)] for s in (1, -1)]
        lines += [[(-.170, .672, .001), (-.06, .682, .0048), (.06, .682, .0048), (.170, .672, .001)]]
        return self.marks([between(line, 10) for line in lines], 'fold', .002)


# The edge of the cloth: on her crown, behind her temples, over her ears, and low in her neck. What one sees of her from above is hair first, and then cloth
EDGE = ((0, .935), (18, .920), (36, .870), (52, .775), (66, .640), (78, .480), (90, .330), (106, .200), (180, .110))
KNOT = vec(0, .47, .17)


# The creases that run out of the knot: at which angle (0 goes over the middle of her head), how far, and how deep
CREASES = ((-2.25, .62, .8), (-1.75, .95, 1), (-1.38, .55, .7), (-1.02, 1.05, 1), (-.70, .60, .8), (-.36, .92, .9), (-.13, .48, .7), (.20, 1.08, 1), (.47, .56, .8), (.80, .90, 1), (1.17, .58, .7), (1.50, 1.02, 1), (1.98, .70, .9))


def folds(p):
    """How deep the creases are there, from 0 to -1, and a little above 0 where the cloth stands up between them."""
    q = p - KNOT
    far = np.linalg.norm(q, axis=1)
    a = np.arctan2(q[:, 0], q[:, 2] - .55 * q[:, 1]) + .07 * np.sin(6 * far)
    out = np.full(len(p), .22)
    for at, reach, deep in CREASES:
        wide = .060 + .030 * deep
        out -= 1.22 * deep * np.exp(-((a - at - .10 * at * (far - .4)) / wide) ** 2) * smooth(1.18 * reach, .62 * reach, far)
    return np.maximum(out, -1) * smooth(.05, .17, far)


def woven(places):
    """One colour, paler here and there where it has worn, and dark in the creases. A light rim, dots or a white collar below it make a doll of her, or a garden gnome."""
    x, y, z = places.T
    worn = np.sin(9 * x + 5 * z + 1) + np.sin(13 * y - 7 * x) + np.sin(17 * z + 6 * y + 2)
    f = folds(places)
    return np.where(f < -.62, 'scarf dark', np.where((worn > 1.55) & (f > 0), 'scarf worn', 'scarf'))


def painted(shape, low, high, each, matter):
    """A surface whose matter depends on the place."""
    def made():
        places, triangles, normals = skin(shape, low, high, each)
        return [(places, triangles, normals, matter(places[triangles].mean(axis=1)))]
    return made


def combed(p):
    """Strands from her parting back and down to the knot."""
    return np.sin(np.arctan2(p[:, 2] - .36, np.abs(p[:, 0]) + .16) * 15 + 5 * p[:, 1])


def hair(blow=0.0):
    """Grey hair with a parting, combed back over her ears, and a cloth over the back of her head that is knotted in her neck."""
    low, high = (-.75, -.60, -.45), (.75, 1.20, 1.30)
    strip = cap(((0, .690), (16, .684), (34, .640), (48, .560), (58, .460), (68, .330), (80, .250), (100, .240), (180, .24)), .036)
    plain = cap(EDGE, .026)
    skull = within(.04, mirrored(ball((.150, .250, .640), (.232, .235, .290))), lambda p: .745 - p[:, 2] - .8 * p[:, 1])  # widest behind her ears, as everybody's
    close = lambda p: both(.10, plain, skull)(p) - .046 * folds(p)

    def front(p):  # only what one sees: farther up it would come through the cloth
        a = np.abs(np.degrees(np.arctan2(p[:, 0], -(p[:, 1] - .078))))
        return np.maximum(p[:, 2] - np.interp(a, *np.array(EDGE).T) - .012, .12 * (a - 125) / 57)
    grey = within(.01, lambda p: strip(p) - .009 * combed(p) + .030 * np.exp(-(p[:, 0] / .016) ** 2), front)
    loose = [lock([(s * .300, -.200, .640), (s * .352, -.215, .500), (s * .350, -.190, .370), (s * (.322 + .02 * (s > 0)), -.215, .250)], [.026, .034, .024, .004], thin=.5) for s in (1, -1)]  # never all of it stays below a cloth
    wound = within(.05, ball((0, .36, .26), (.205, .150, .170)), lambda p: .08 - p[:, 2])  # the small knot of hair that is under it
    under = both(.09, both(.05, close, mirrored(ball((.322, .050, .400), (.056, .100, .135)))), lambda p: wound(p) - .030 * folds(p))  # and her ears
    hem = chain(between([on_edge(a, .036) for a in np.linspace(-150, 150, 31)], 64), np.full(64, .019), .004)
    return [painted(both(.012, grey, *loose), low, high, .011, lambda p: np.where(combed(p) < -.55, 'hair2', 'hair')), painted(under, low, high, .011, woven), surface(hem, low, high, .012, 'scarf dark')]


def on_edge(a, lift):
    """A place on the edge of the cloth, `a` degrees from her forehead."""
    z = np.interp(abs(a), *np.array(EDGE).T) + .012
    from hair import MIDDLE, SKULL
    size = SKULL + lift
    flat = math.sqrt(max(1 - ((z - MIDDLE[2]) / size[2]) ** 2, .05))
    r = math.radians(a)
    way = vec(math.sin(r), -math.cos(r))
    far = flat / math.hypot(way[0] / size[0], way[1] / size[1])
    return vec(MIDDLE[0] + way[0] * far, MIDDLE[1] + way[1] * far, z)


looks.HAIR['okka'] = hair


def her_head(cut, w, p):
    size = w.b['head']
    face = Okka(**dict(FACES['okka'], **dict(FELT[p.get('feel', 'rest')], **p.get('face', {})), neck_form=w.neck_in_head()))
    head_on(cut, w, face, [('hair', hair()[0]), *[('scarf', job) for job in hair()[1:]]], face.lived())
    cut.face = w.head_at, w.head_ways, size
    cut.flush = 'head', 'skin', w.head_at, w.head_ways, size, face.s.get('flush', ())
    cut.shade = ('head', 'chest'), w.head_at, w.head_ways, size
    cut.ears = 'head', w.head_at, w.head_ways, size, face.s['ears'], face.s['ear'], face.s['fine']


def __getattr__(name):
    """Her skeleton, for whoever packs her (her_pack.py). Only when asked for, because okka_bones.py needs this file first."""
    if name == 'Skeleton':
        from okka_bones import Skeleton
        return Skeleton
    raise AttributeError(name)


def head_and_hat(cut, w, p, pose):
    """As head_show.py and face_show.py ask for it."""
    her_head(cut, w, p)


def hangs_down(w, side):
    """Where one end of her cloth hangs when she stands: from the knot down to between her shoulders."""
    return [w.on_head(side * x, y, z) for x, y, z in ((.05, .53, .15), (.12, .605, -.02), (.155, .600, -.24), (.20 + .03 * side, .565, -.47 - .05 * side))]


# ---- Her clothes ----

APRON = (.135, .80)  # so much of the way round it goes to each side, and so far down


def skirt_as(w):
    """Many yards of wool, gathered at her waist, as it hangs when she stands: from her waist to her ankles. Rows go down, columns round her, beginning in front."""
    rows, columns = 44, 96
    a, r = np.linspace(0, 2 * math.pi, columns, endpoint=False), np.linspace(0, 1, rows)
    hip = w.places[0]
    top, low = hip[2] + 2.05, 2.15
    wide = np.interp(r, (0, .14, .34, .70, 1), (1.95, 2.42, 2.95, 3.75, 4.35))
    deep = np.interp(r, (0, .14, .34, .70, 1), (1.62, 2.10, 2.52, 3.08, 3.50))
    for _ in range(4):
        wide, deep = (np.convolve(np.pad(q, 1, mode='edge'), (.25, .5, .25), 'valid') for q in (wide, deep))
    fold = a[None] * 11 + 1.2 * np.sin(2 * a + .8)[None] + .5 * r[:, None]
    wave = 1 - 2 * np.abs(np.sin(fold / 2 + .3 * np.sin(fold))) ** .8
    much = (.10 + .30 * smooth(.1, 1, r))[:, None] * (1 - .55 * np.exp(-(((a + math.pi) % (2 * math.pi) - math.pi) / .9) ** 2))[None]
    grid = np.stack([hip[0] + np.sin(a)[None] * (wide[:, None] + wave * much), hip[1] + .06 - np.cos(a)[None] * (deep[:, None] + wave * much), np.broadcast_to((top + (low - top) * r)[:, None], (rows, columns))], axis=2)
    return worn(grid, .35, 5)


def apron_as(w):
    """Before the skirt and a little off it, with a soft fold on both sides. Its rows and columns lie on those of the skirt, so it goes where that goes. Places, and where each is on the skirt (down, round)."""
    cloth = skirt_as(w)
    rows, columns = 34, 56
    down, round_ = np.linspace(.01, 1, rows) * APRON[1], np.linspace(-APRON[0], APRON[0], columns)
    narrow = np.interp(down, (0, .25, .8), (.80, 1.0, 1.10))
    x = np.linspace(0, 1, columns)
    uneven = .018 * np.sin(9 * x + 1) + .012 * np.sin(23 * x)  # a hem that somebody has sewn on again twice
    r, c = down[:, None] * (1 + uneven[None] * smooth(.5, 1, np.linspace(0, 1, rows))[:, None]), narrow[:, None] * round_[None]
    smoothed_ = sum(np.roll(cloth, i, axis=1) for i in range(-6, 7)) / 13
    i, j = r * (cloth.shape[0] - 1), (c % 1) * cloth.shape[1]
    i0, j0 = np.minimum(i.astype(int), cloth.shape[0] - 2), j.astype(int) % cloth.shape[1]
    s, t = (i - i0)[..., None], (j - j0)[..., None]
    at = lambda a, b: smoothed_[a, b % cloth.shape[1]]
    grid = (at(i0, j0) * (1 - t) + at(i0, j0 + 1) * t) * (1 - s) + (at(i0 + 1, j0) * (1 - t) + at(i0 + 1, j0 + 1) * t) * s
    a = 2 * math.pi * c
    out = np.stack([np.sin(a), -np.cos(a), np.zeros_like(a)], axis=2)
    # Gathered at the band into many small folds, and most of them have grown together farther down
    small, large = np.sin(2 * math.pi * 7.5 * x + .8), np.sin(2 * math.pi * 3.2 * x + .9 * np.sin(5 * x) + 2.2)
    large = np.sign(large) * np.abs(large) ** .75
    fold = .09 * small[None] * smooth(.45, .05, r) + large[None] * (.06 + .30 * smooth(.05, .75, r))
    return grid + out * (.72 + fold)[..., None], r, c % 1


def linen(row, column):
    """A hem, and one mended place."""
    if 15 <= row <= 21 and 34 <= column <= 43:
        return 'patch'
    worn = math.sin(column * .31 + row * .11) + math.sin(column * .13 - row * .27 + 2) + .09 * (row - 20)  # where she wipes her hands
    return 'apron hem' if row > 31 or row < 1 else 'apron worn' if worn > .75 else 'apron'


def person(p):
    return Person(p, BUILD)


def put(cut, part, shape, points, more, matter, each=.15):
    body.put(cut, part, shape, points, more, matter, each)


def build(pose='neutral', **more):
    p, cut = dict(POSES[pose], **more), Cut(MATTERS)
    w = person(p)
    her_head(cut, w, p)
    spine, place, two = np.array(w.places), (lambda x, y, z: w.wear(vec(x, y, z))), (1, -1)
    arms, trunk = {s: w.arm(s) for s in two}, w.trunk()
    # A knitted jacket, closed over her breast, as tight at the waist as it was when she was fifty
    shoulders = ball(place(0, .10, 19.7), (3.30, 1.55, 1.25), w.ways(19.7))
    slab = both(.9, trunk, shoulders, ball(place(0, -.35, 16.2), (1.72, 1.56, 1.25), w.ways(16.2)))
    neck = lambda q: ((q - place(0, -.2, 21.15)) @ w.ways(20.0)) @ vec(0, -.50, 1)
    along = {s: unit(w.arms[s]['elbow'] - w.arms[s]['shoulder']) for s in two}
    sleeves = [beyond(thicker(both(.30, arms[s][0], limb(w.arms[s]['shoulder'], w.arms[s]['elbow'], .76, .62)), .10), w.arms[s]['elbow'] - along[s] * .35, -along[s]) for s in two]
    waist = place(0, 0, 15.3)
    plain = within(.06, both(.35, beyond(thicker(slab, .22), waist, w.ways(15.3) @ vec(0, 0, 1)), *sleeves), neck)
    ribs = lambda q: .035 * np.sin(q[:, 2] * 2 * math.pi / .62)
    put(cut, 'jacket', lambda q: plain(q) + ribs(q), np.vstack([spine[8:], [w.arms[s][k] for s in two for k in ('shoulder', 'elbow')]]), 3.0, 'jacket', .13)
    put(cut, 'collar', within(.08, thicker(both(.3, slab, w.neck_shape()), .44), lambda q: neck(q) - .22, lambda q: -.30 - neck(q), ball(place(0, -.25, 20.9), (2.15, 1.95, 1.9), w.ways(20.0))), spine[-10:], 3.2, 'jacket hem', .12)
    put(cut, 'chest', within(.02, w.bare(), side(w.on_head(0, .1, -.02), w.head_ways @ vec(0, 0, 1)), lambda q: -.8 - neck(q)), spine[-10:], 3.0, 'skin', .12)
    for s in two:  # rolled up over her elbows, in winter as well
        a = w.arms[s]
        put(cut, f'arm{s}', arms[s][1], [a['elbow'], a['wrist'], a['at']], 2.8, 'skin', .10)
        end = a['elbow'] - along[s] * .18
        put(cut, f'roll{s}', both(.05, *[within(.10, limb(end - along[s] * .8, end + along[s] * .3, .92, .86), side(end - along[s] * z, along[s]), side(end - along[s] * (z + .50), -along[s])) for z in (-.08, .44)]), [end], 2.2, 'shirt', .10)
    girth = lambda q: (q - place(0, 0, 15.35)) @ w.ways(15.35)
    put(cut, 'band', lambda q: np.maximum(thicker(slab, .42)(q), np.abs(girth(q)[:, 2]) - .42), spine[4:16], 3.0, 'apron hem', .13)
    bow = [vec(*q) for q in ((0, 2.45, 15.3), (.9, 2.85, 15.8), (1.5, 2.8, 15.2), (.8, 2.75, 14.9), (0, 2.5, 15.25))]
    loops = [chain(between([place(s * q[0], q[1], q[2]) for q in bow], 20), np.interp(np.linspace(0, 1, 20), (0, .4, .6, 1), (.16, .30, .30, .16)), .04) for s in two]
    ends = [chain(between([place(0, 2.45, 15.3), place(s * .45, 2.95, 14.2), place(s * .62, 3.25, 12.9)], 10), np.linspace(.16, .26, 10), .04) for s in two]
    put(cut, 'bow', both(.05, *loops, *ends), [place(0, 2.6, 15), place(0, 3.1, 13)], 2.4, 'apron hem', .09)
    cloth = skirt_as(w)
    r = np.linspace(0, 1, cloth.shape[0])[:, None]
    cut.begin('skirt')
    cut.cloth(cloth, thin(r, np.linspace(0, 1, cloth.shape[1])[None], .30, .16, True), lambda row, column: 'skirt hem' if row > 39 else 'skirt', 'skirt hem', closed=True)
    front, *_ = apron_as(w)
    cut.begin('apron')
    cut.cloth(front, .16, linen, 'apron hem')
    for s in two:
        shape, sole, _ = w.shoe(s, .22)
        l = w.legs[s]
        around = [l['ankle'], l['knee'], l['foot'], l['foot'] + l['way'] * w.b['foot'][0] * .75]
        put(cut, f'boot{s}', shape, around, 2.0, 'boots', .13)
        put(cut, f'sole{s}', sole, around[2:], 2.0, 'sole', .13)
        put(cut, f'welt{s}', w.welt(s), around[2:], 2.0, 'welt', .10)
        put(cut, f'lace{s}', w.laces(s), [around[0], around[2], around[3]], 1.4, 'lace', .07)
        put(cut, f'leg{s}', limb(l['hip'], l['ankle'], 1.25, .92), [l['hip'], l['knee'], l['ankle']], 1.6, 'stocking', .2)
    # The knot of her cloth, and both its ends, long enough for the wind
    h, out = w.on_head, w.head_ways @ vec(0, 1, .2)
    put(cut, 'knot', both(.10, ball(h(0, .525, .165), vec(.075, .060, .070) * w.b['head']), ball(h(.05, .50, .20), vec(.060, .050, .050) * w.b['head'])), [h(0, .52, .2)], 1.6, 'scarf dark', .09)
    for s in two:
        line = between(hangs_down(w, s), 16)
        t = np.linspace(0, 1, 16)
        crease = lambda q: .05 * np.cos((q - line[6]) @ w.head_ways[:, 0] * 7)
        cloth_ = chain(line, np.interp(t, (0, .25, .7, .93, 1), (.26, .44, .66, .58, .20)), .05, .24, [out] * 15)
        put(cut, f'end{s}', lambda q, cloth_=cloth_, crease=crease: cloth_(q) + crease(q), list(line[::3]) + [line[-1]], 1.3, 'scarf', .08)
    # The spoon goes through her right hand, where it lies in `neutral`. It ends at the soup: the land is drawn below people, so no pot would hide the rest of it
    a = w.arms[-1]
    g = a['grip']
    put(cut, 'spoon', both(.15, limb(a['at'] - g * 2.7, a['at'] + g * 4.6, .32, .24), ball(a['at'] + g * 4.7, (.34, .34, .34))), [a['at'] - g * 3, a['at'] + g * 5], 1.2, 'wood', .12)
    settle(cut)
    return cut
