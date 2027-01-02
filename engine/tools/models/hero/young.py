"""Taper at six. Her head has nearly grown up and the rest of her has not: a small grown-up is what people complain about in other games (docs/research/creeping.md). One sees her from high above, where a child
is a ball of hair. So a parting runs over her head, and two plaits stick out beside it: they say where she looks.

She has the colours that she keeps: black hair, green cloth with an orange edge, violet trousers. What the flame will leave on her face and in her hair is not there yet. But there is jam."""
import math

import numpy as np

import head
import her
from body import HERS, Person, beyond, head_on, put, settle
from cut import Cut
from faces import FACES, FEELINGS, FLUSH
from hair import cap, lock, on, plait, surface
from head import Head
from sculpt import ball, both, chain, limb, side, thicker, within, without
from taper import MATTERS as HERS_LATER
from ways import between, smooth, unit, vec

FINGERS = (-1, 1)  # both of her hands open and close
SHORT = True  # her smock ends above her knees
MATTERS = {**{name: HERS_LATER[name] for name in ('skin', 'shade', 'shade2', 'blush', 'lip', 'lip line', 'teeth', 'mouth', 'tongue in mouth', 'white', 'iris', 'iris dark', 'iris light', 'pupil', 'glint', 'spark', 'brow', 'line', 'hair', 'hair2', 'hair3', 'hair light', 'lining', 'boots', 'sole')},
           'lip': (204, 122, 88), 'jam': (142, 20, 70), 'jam2': (226, 60, 78), 'smock': (54, 150, 112), 'smock2': (34, 112, 90), 'patch': (232, 190, 96), 'patch thread': (120, 74, 40), 'trousers': (92, 70, 124), 'ribbon': (250, 112, 24)}

BUILD = dict(HERS, hips=5.5, neck=9.3, head=6.5, joint=.95, leg=(2.05, 1.95), arm=(2.05, 1.85), shoulder=1.70, thigh=(.92, .70), calf=.70, ankle=.52, upper=(.52, .44), fore=(.50, .38), hand=.92, deltoid=.56,
             pelvis=(1.35, 1.12, 1.05), hip=(.80, .95, 1.0), seat=.75, waist=(1.20, 1.02, .95), ribs=(1.28, 1.02, 1.20), bust=0.0, girdle=(.46, .42), slope=(.34, .34, .28, .24), neck_thick=.080, foot=(2.9, .92))
SMALL = BUILD['hips'] / her.BUILD['hips']


def arm(s, x, y, z, grip=(0, -1, 0), out=(0, .2, -1)):
    """A hand: where it is, what it would hold, where its fingers point."""
    return (s * x, y, z), grip, (s * out[0], out[1], out[2]), (s, .6, -.3)


STANDS = dict(hips=(.25, 0, -.06), below=(4, -4, -4), above=(-4, -6, 5), head=(0, -12, -4), neck=(0, -.35, .1), feet=((1.05, -.2, 0), (-1.25, .1, 0)), toes=((.25, -1, 0), (-.35, -1, 0)), knees=((.15, -1, 0), (-.2, -1, 0)),
              left=arm(1, 3.1, -.3, 5.6, (0, -1, -.1), (.25, .0, -1)), right=arm(-1, 3.1, -.5, 5.6, (0, -1, -.1), (.25, .0, -1)), loose=dict(right=.6, left=.6), fingers={1: .35, -1: .35}, shrug={1: (0, 0), -1: (0, 0)}, blow=.25, hem=7.0, swing=(0, 0))
POSES = {'stand': STANDS}


# ---- Her head ----

FACES['young'] = dict(FACES['taper'], eye=(.156, -.207, .410), eye_scale=1.20, turn_out=14, iris=.74, pupil=.50, open_up=.62, open_down=.46, lashes=1.0, slant=0.0,
                      lips=.60, mouth_wide=.100, smile=.034, smirk=.016, nose_high=.60, ears=(1, -1), ear=1.05, brows=((.070, .600, .009), (.134, .616, .015), (.210, .600, .012), (.276, .556, .004)))
FELT = dict(FEELINGS, rest={}, shut=dict(shut=1.0, brow_add=((-.006,) * 4,) * 2), glad=dict(FEELINGS['glad'], mouth_wide=.155, smile=.060, mouth_up=.006, gape=(.010, .100, 2.6, .30)))

# It is at one corner of her mouth, and goes out from there, where the back of a hand has been. Large, or nobody would see it in the game: there her face is twenty pixels wide. Not on her lips, or they
# look painted, and she looks older
JAM = (((-.168, -.32, .135), (.080, .16, .060), (158, 20, 78), 1, 'here'), ((.045, -.34, .066), (.045, .14, .028), (158, 20, 78), 1, 'here'))


def jam(face):
    return face.marks([[(-.128, .150, .006), (-.158, .166, .027), (-.192, .184, .024), (-.226, .206, .005)], [(-.150, .118, .004), (-.176, .128, .015), (-.204, .142, .004)], [(.038, .088, .005), (.056, .090, .014), (.074, .096, .004)]], 'jam', .004)


PLAIT = dict(root=(.345, .140, .560), knot=(.560, .205, .540), end=(.760, .245, .470), tip=(.880, .250, .560))


def hair():
    """Parted from her brow to her neck by somebody who was in a hurry, and plaited by the same one: the left plait stands higher than the right one."""
    low, high = (-1.0, -.60, -.30), (1.0, .80, 1.14)
    close = cap(((0, .825), (16, .800), (34, .725), (52, .62), (68, .50), (84, .42), (104, .36), (135, .22), (180, .15)), .046)

    def parted(q):
        x = q[:, 0] + .018 * np.sin(5 * q[:, 1] + 1)
        across = np.abs(x)
        # Rows of the comb run from the parting to where each plait begins
        a = np.arctan2(q[:, 2] - .55, q[:, 1] - .12)
        rows = .008 * np.exp(-(np.sin(a * 8) / .32) ** 2) * smooth(.06, .16, across)
        k = .030
        line = .036 - across
        h = np.maximum(k - np.abs(close(q) + rows - line), 0) / k
        return np.maximum(close(q) + rows, line) + h * h * k / 4
    out = [('hair', surface(parted, low, high, .011, 'hair'))]
    for s in (1, -1):
        up = .055 if s > 0 else -.02
        at = lambda name: vec(s * PLAIT[name][0], PLAIT[name][1], PLAIT[name][2] + up * (name != 'root'))
        part = f'plait{s}'
        out.append((part, surface(plait([at('root') - vec(s * .06, 0, 0), at('root'), at('knot'), at('end')], (.118, .124, .116, .100), 6, vec(0, -.3, 1)), low, high, .010, 'hair2')))
        way = unit(at('end') - at('knot'))
        out.append((part, surface(limb(at('end') - way * .030, at('end') + way * .034, .088, .088), low, high, .010, 'ribbon')))
        out.append((part, surface(both(.01, lock([at('end'), (at('end') + at('tip')) / 2 + vec(0, 0, -.02), at('tip')], (.062, .092, .006), .8, 10), lock([at('end'), at('tip') + vec(-s * .05, .04, -.09)], (.05, .05, .004), .8, 8)), low, high, .010, 'hair')))
    # Two that were too short for a plait
    loose = [lock([on(8, 62, .030), on(20, 42, .075), on(34, 27, .070), on(42, 16, .085)], (.030, .046, .034, .004), .55, 14), lock([on(-7, 62, .030), on(-17, 46, .075), on(-24, 33, .068), on(-22, 25, .080)], (.026, .038, .026, .004), .55, 14)]
    return out + [('hair', surface(l, low, high, .010, 'hair2')) for l in loose]


def plaits(w, p):
    """The bones of both plaits: where they begin and where the ribbon is. `swing`: how far they go up and to the back, in units of a head."""
    out = {}
    up, back = p.get('swing', (0, 0))  # Below the large hat there is no room beside her head, so they hang
    for s, e in ((-1, '_r'), (1, '_l')):
        high = .055 if s > 0 else -.02
        root = w.on_head(s * PLAIT['root'][0], *PLAIT['root'][1:])
        middle = vec(s * (PLAIT['knot'][0] - .07), PLAIT['knot'][1] + back * .5, PLAIT['knot'][2] + high + up * .6)
        end = vec(s * (PLAIT['end'][0] - .03 * abs(up)), PLAIT['end'][1] + back, PLAIT['end'][2] + high + up * 1.3)
        beside = unit(w.on_head(*middle) - root)
        along = unit(w.on_head(*end) - w.on_head(*middle))
        frame = lambda way: np.column_stack([way, unit(np.cross(w.head_ways[:, 2], way)), np.cross(way, unit(np.cross(w.head_ways[:, 2], way)))])
        out['plait' + e] = root, frame(beside)
        out['tail' + e] = w.on_head(*middle), frame(along)
    return out


def her_head(cut, w, p):
    size = w.b['head']
    face = Head(**dict(FACES['young'], **dict(FELT[p.get('feel', 'rest')], **p.get('face', {})), neck_form=w.neck_in_head()))
    head_on(cut, w, face, hair(), jam(face))
    cut.face = w.head_at, w.head_ways, size
    cut.flush = 'head', 'skin', w.head_at, w.head_ways, size, (*FLUSH[:2], *JAM)
    cut.shade = ('head', 'chest'), w.head_at, w.head_ways, size
    cut.ears = 'head', w.head_at, w.head_ways, size, face.s['ears'], face.s['ear'], face.s['fine']


def head_and_hat(cut, w, p, pose):
    """As head_show.py and face_show.py ask for it."""
    her_head(cut, w, p)


# ---- Her clothes ----

def person(p):
    return Person(p, BUILD)


class Larger:
    """She, as large as Gran, for the one who sews the skirts (her.skirt_as)."""

    def __init__(self, w):
        self.w, self.places = w, [q / SMALL for q in w.places]
        self.legs = {s: {name: q / SMALL for name, q in l.items() if name in ('hip', 'knee', 'ankle')} for s, l in w.legs.items()}

    def wear(self, q):
        return self.w.wear(np.asarray(q) * (SMALL * 1.04, SMALL * 1.04, 1)) / SMALL

    def ways(self, high):
        return self.w.ways(high)


def skirt_as(w, p):
    """The lower half of a smock that was cut off at the hem, wide enough for two more years."""
    grid = her.skirt_as(Larger(w), dict(p, tucked=0)) * SMALL
    r = np.linspace(0, 1, len(grid))[:, None, None]
    middle = grid.mean(axis=1, keepdims=True)
    return grid + (grid - middle) * (1, 1, 0) * (.12 + .28 * np.sin(math.pi * np.minimum(r * 1.1, .5)) + .14 * r)


def linen(row, column):
    """An orange hem, and a patch that is the brightest thing on her."""
    down, across = row - 16, column - 30
    if 0 <= down <= 13 and 0 <= across <= 11:
        return 'patch thread' if (down in (0, 13) and across % 2 == 0) or (across in (0, 11) and down % 2 == 0) else 'patch'
    return 'lining' if row > 38 else 'smock2' if row == 36 else 'smock'


def skirt(cut, w, p):
    grid = skirt_as(w, p)
    r = np.linspace(0, 1, grid.shape[0])[:, None]
    cut.begin('skirt')
    cut.cloth(grid, her.thin(r, np.linspace(0, 1, grid.shape[1])[None], .24, .16, True), linen, 'smock2', 'lining', closed=True)


def boots(cut, w):
    for s in (1, -1):
        shape, sole, top = w.boot(s, .50)
        l = w.legs[s]
        around = [l['ankle'], l['knee'], l['foot'], l['foot'] + l['way'] * w.b['foot'][0] * .75]
        put(cut, f'boot{s}', shape, around, 1.5, 'boots', .09)
        put(cut, f'sole{s}', sole, around[2:], 1.5, 'sole', .09)
        put(cut, f'leg{s}', both(.2, limb(l['hip'], l['knee'], .95, .80), limb(l['knee'], l['ankle'], .80, .66)), [l['hip'], l['knee'], l['ankle']], 1.1, 'trousers', .12)


def straight(w):
    """A child's trunk goes straight down: round shoulders, a belly, and no form of a grown-up (body.Person.trunk has those)."""
    t = lambda x, y, z: w.wear(vec(x, y, z))
    sh = w.b['shoulder']
    return both(.7, limb(t(0, .05, 14.2), t(0, .12, 18.4), 1.42, 1.36), ball(t(0, -.22, 16.0), (1.50, 1.42, 1.10), w.ways(16.0)), limb(t(-sh * .62, .14, 19.5), t(sh * .62, .14, 19.5), .74, .74))


def build(pose='stand', **more):
    p, cut = dict(POSES[pose], **more), Cut(MATTERS)
    w = person(p)
    her_head(cut, w, p)
    spine, place, two = np.array(w.places), (lambda x, y, z: w.wear(vec(x, y, z))), (1, -1)
    arms, trunk = {s: w.arm(s) for s in two}, straight(w)
    bare = both(.20, trunk, w.neck_shape(), *[a[0] for a in arms.values()])
    put(cut, 'chest', within(.02, bare, side(w.on_head(0, .1, -.02), w.head_ways @ vec(0, 0, 1)), side(place(0, 0, 18.6), -w.ways(18.6)[:, 2])), spine[-12:], 2.4, 'skin', .09)
    # The smock is wide at the arms, and its neck is bound in orange
    waist = place(0, 0, 15.2), w.ways(15.2) @ vec(0, 0, 1)
    middle = place(0, 0, 20.9)
    neck = lambda q: ((q - middle) @ w.ways(20.0)) @ vec(0, -.62, 1)
    sleeves = []
    for s in two:
        a = w.arms[s]
        way = unit(a['elbow'] - a['shoulder'])
        sleeves.append(beyond(limb(a['shoulder'], a['elbow'] + way * .1, .78, .92), a['shoulder'] + (a['elbow'] - a['shoulder']) * .92, -way))
    whole = both(.28, beyond(thicker(trunk, .26), *waist), *sleeves)
    ends = np.vstack([spine[6:], [w.arms[s][k] for s in two for k in ('shoulder', 'elbow')]])
    put(cut, 'dress', within(.05, whole, neck), ends, 2.0, 'smock', .09)
    put(cut, 'collar', lambda q: np.maximum(thicker(whole, .07)(q), np.abs(neck(q) + .02) - .17), ends[-12:], 2.0, 'lining', .08)
    for s in two:
        a = w.arms[s]
        put(cut, f'arm{s}', arms[s][1], [a['elbow'], a['wrist'], a['at']], 1.6, 'skin', .07)
        way = unit(a['elbow'] - a['shoulder'])
        end = a['shoulder'] + (a['elbow'] - a['shoulder']) * .88
        put(cut, f'roll{s}', within(.06, limb(a['shoulder'], a['elbow'] + way * .1, .88, 1.02), side(end - way * .18, -way), side(end + way * .18, way)), [a['elbow']], 1.5, 'lining', .08)
    skirt(cut, w, p)
    boots(cut, w)
    settle(cut)
    return cut
