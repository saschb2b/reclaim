"""The woman who raised Taper. She has lived in the wind of the heath, and all her life she has stood on that side of whoever was with her. So one side of her is always wrapped and heavy and the other one
is free, and whoever walks with her walks out of the wind. Sixty-six, broad, still, amused. She stands as Taper stands: Taper has it from her.

In clay so far. The wrap lies on her left, and the fist below it holds it off. She carries nothing. The hat is a thing of its own, and nothing is stuck into it as long as it is hers."""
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
    'wrap': (120, 116, 122), 'wrap inside': (160, 150, 140), 'hem': (100, 96, 102), 'dress': (150, 146, 142), 'skirt': (134, 130, 128), 'sash': (112, 106, 104), 'boots': (92, 86, 84), 'sole': (60, 56, 56)}

LESS = 1.0  # so much coarser is all but her head, for rounds on her face


def put(cut, part, shape, points, more, matter, each=.15):
    body.put(cut, part, shape, points, more, matter, each * LESS)


# Broad and settled: a trunk without much of a waist, large hands, the head a little smaller than Taper's and further ahead
BUILD = dict(HERS, hips=9.8, neck=16.1, head=6.9, leg=(4.30, 4.10), arm=(3.75, 3.45), shoulder=2.80, ribs=(2.05, 1.52, 1.80), waist=(1.95, 1.58, 1.55), pelvis=(2.25, 1.62, 1.50), hip=(1.34, 1.46, 1.50), seat=1.22, bust=.98, joint=1.45,
             thigh=(1.40, 1.00), calf=1.02, ankle=.68, neck_thick=.112, hand=1.30, upper=(.80, .66), fore=(.80, .54), deltoid=.98, girdle=(.80, .70), slope=(.56, .56, .48, .38), foot=(4.3, 1.22))

# Taper's own stance, the same leg and the same tilt, but calmer: she needs less of it
STANDS = dict(hips=(.70, -.25, -.18), below=(-5, -5, 6), above=(5, 13, -5), head=(-7, -38, 6), neck=(0, -1.05, .10), feet=((1.75, .45, 0), (-2.25, -.95, 0)), toes=((.34, -1, 0), (-.62, -1, 0)), knees=((.20, -1, 0), (-.45, -1, 0)),
              left=((4.7, -4.4, 10.8), (.70, -.68, .10), (-.15, -.75, -.10), (1, .45, .28)), right=((-5.2, -.9, 8.7), (.1, -1, -.1), (.02, -.1, -1), (-.6, 1, 0)), swivel={1: 0}, loose=dict(right=.9), fingers={1: .95, -1: .38}, blow=1.0)
POSES = {
    'stand': STANDS,
    'neutral': dict(hips=(0, 0, 0), below=(0, 0, 0), above=(0, 0, 0), head=(0, -6, 0), neck=(0, -.95, .18), feet=((1.95, 0, 0), (-1.95, 0, 0)), toes=((.16, -1, 0), (-.16, -1, 0)), knees=((.12, -1, 0), (-.12, -1, 0)),
                    left=((7.4, -.2, 9.4), (0, -1, -.05), (.72, -.05, -.69), (.2, 1, .1)), right=((-7.4, -.2, 9.4), (0, -1, -.05), (-.72, -.05, -.69), (-.2, 1, .1)), fingers={1: .35, -1: .35}, blow=0.0)}


# ---- Her head ----

head.OUTLINE['old'] = np.array([
    (0.00, .066, -.236, -.118, .06, 2.1), (0.05, .116, -.292, -.106, .08, 2.1), (0.10, .172, -.302, -.086, .10, 2.1), (0.15, .218, -.312, -.062, .11, 2.05), (0.20, .252, -.318, -.042, .12, 2.05),
    (0.26, .280, -.322, -.024, .14, 2.10), (0.32, .304, -.327, -.010, .18, 2.25), (0.38, .324, -.327, .004, .24, 2.40), (0.45, .333, -.320, .020, .30, 2.30), (0.52, .330, -.306, .040, .32, 2.20), (0.60, .300, -.264, .060, .32, 2.05), (0.70, .200, -.162, .070, .22, 2.0)])

FACES['her'] = dict(head.HER, outline='old', fine=.35, planes=True, turn_out=7, front=1.0, veil=.70,
                    eye=(.163, -.207, .430), eye_scale=1.02, iris=.72, pupil=.46, slant=-.13, open_up=.44, open_down=.29, flat=.50, lid=.024, lashes=.50,
                    cheek_up=.016, bone=.006, jaw=.016, full=-.004, chin_out=-.006, round=1.15, lips=.46, line=.34, mouth_wide=.128, mouth_up=-.010, smile=.030, smirk=.010, bend=2.6, nose_high=1.0, flush=FLUSH, ears=(1, -1), ear=1.12,
                    brows=((.050, .588, .017), (.120, .612, .029), (.212, .590, .025), (.300, .530, .009)))
FELT = dict(FEELINGS, rest={}, glad=dict(shut=1.0, meet=.40, slant=-.10, brow_add=((.018, .026, .018, .002),) * 2, smile=.052, smirk=.008, bend=2.2, mouth_wide=.152, mouth_up=.004, lips=.42, gape=(.012, .078, 2.6, .40), laughs=1.0))


class Old(Head):
    """A face that has stood in the wind: a long nose with a bend, folds that come from laughing, heavy lids."""

    def nose_plane(self, face):
        laughs = self.s.get('laughs', 0.0)
        up = .016 * laughs
        face = both(.055, face, mirrored(ball((.192, -.258, .312 + up), (.076 + .010 * laughs, .050 + .012 * laughs, .050))))  # her cheeks are still round where the wind reddens them
        face = without(.060, face, mirrored(ball((.292, -.215, .205), (.050, .070, .060))))  # and hollow below
        face = both(.050, face, mirrored(ball((.158, -.205, .098), (.062, .058, .046))))  # the jaw has become soft
        face = without(.030, face, mirrored(chain(between([(.060, -.372, .285), (.112, -.352, .225 + up), (.150 + .02 * laughs, -.306, .140)], 9), np.linspace(.005, .014 + .004 * laughs, 9), .004)))
        face = without(.022, face, mirrored(chain(between([(.090, -.338, .350), (.160, -.328, .326), (.236, -.286, .344)], 7), np.full(7, .006), .004)))  # below the eyes
        face = both(.030, face, mirrored(chain(between([(.120, -.318, .520), (.200, -.296, .512), (.286, -.226, .468)], 8), np.linspace(.012, .024, 8), .006)))  # the lid hangs over its outer corner
        ridge = chain(between([(0, -.300, .492), (0, -.334, .425), (0, -.358, .378), (0, -.372, .310), (0, -.374, .290)], 12), np.interp(np.linspace(0, 1, 12), (0, .35, .55, .85, 1), (.018, .025, .030, .029, .036)), .010)
        nose = both(.026, ridge, mirrored(ball((.041, -.342, .276), (.029, .034, .023))), limb((0, -.330, .268), (0, -.370, .274), .017, .020))
        return both(.030, face, nose)

    def lived(self):
        """What the wind and laughing have drawn on it."""
        up, wide = .016 * self.s.get('laughs', 0.0), .022 * self.s.get('laughs', 0.0)
        half = [[(.066, .280, .001), (.104, .246 + up, .0055), (.142 + wide, .196 + up, .0060), (.158 + wide, .146, .001)], [(.092, .338, .001), (.150, .312 + up, .0042), (.222, .326 + up, .001)],
                [(.284, .446, .001), (.312, .470, .004), (.324, .490, .001)], [(.292, .424, .001), (.322, .428, .0045), (.330, .432, .001)], [(.286, .402, .001), (.314, .388, .004), (.324, .376, .001)]]
        lines = [[(s * x, z, r) for x, z, r in line] for line in half for s in (1, -1)]
        return self.marks(lines + [[(-.150, .690, .001), (-.05, .700, .0045), (.06, .692, .0045), (.140, .700, .001)], [(-.100, .738, .001), (.01, .744, .004), (.110, .736, .001)]], 'fold', .002)

    def inside_mouth(self, n=14, deep=8):
        """Between her two front teeth is a gap."""
        places, triangles, normals, names = super().inside_mouth(28, 10)
        middle = places[triangles].mean(axis=1)
        return places, triangles, normals, np.where((names == 'teeth') & (np.abs(middle[:, 0] - .004) < .0075), 'mouth', names)


def hair(blow=0.0):
    """White, combed back and wound into a knot. The wind has pulled some of it out, on the side away from it."""
    low, high = (-.75, -.60, -.30), (.75, 1.05, 1.30)
    close = cap(((0, .800), (14, .806), (34, .765), (54, .67), (70, .52), (82, .42), (100, .39), (130, .30), (180, .24)), .024)
    strands = []
    for a, lift in ((-96, .026), (-70, .030), (-44, .030), (-20, .028), (8, .029), (32, .030), (58, .030), (84, .026)):  # combed back, and one sees the comb
        s = np.sign(a)
        strands.append(lock([on(a, 44 - .10 * abs(a), .010), on(a + (180 * s - a) * .22, 54 - .16 * abs(a), lift), on(a + (180 * s - a) * .62, 40 - .16 * abs(a), lift + .004), vec(s * .03, .500, .57)], (.018, .058, .060, .034), .34, 14))
    knot = both(.024, ball((0, .575, .575), (.120, .100, .115)), *[ball(vec(0, .600, .575) + vec(math.cos(a) * .082, 0, math.sin(a) * .076), (.066, .085, .066)) for a in np.linspace(0, 2 * math.pi, 5)[:-1] + .5])
    loose = [lock([on(-78, 16, .024), on(-90, 0, .050), vec(-.430, .020, .30), vec(-.480, .050, .22)], (.020, .020, .014, .002), .5, 12), lock([on(-52, 34, .022), on(-66, 20, .050), vec(-.44, -.13, .56), vec(-.52, -.10, .52)], (.018, .018, .012, .002), .5, 12),
             lock([vec(-.06, .52, .47), vec(-.12, .52, .34), vec(-.22, .50, .27)], (.026, .020, .002), .5, 12)]
    return [surface(close, low, high, .012, 'hair'), surface(both(.004, *strands[::2]), low, high, .011, 'hair'), surface(both(.004, *strands[1::2]), low, high, .011, 'hair2'), surface(knot, low, high, .012, 'hair2'), surface(both(.004, *loose), low, high, .010, 'hair')]


looks.HAIR['her'] = hair


# ---- Her clothes ----

def wavy(grid, count, deep, lead=.0, start=.25, seed=0.0):
    """Folds in a sheet: they begin at `start` of its height and get deeper to the hem. Sharp on one side, soft on the other, and no two alike."""
    rows, columns = grid.shape[:2]
    r, c = np.linspace(0, 1, rows)[:, None], np.linspace(0, 1, columns)[None]
    normal = np.cross(np.gradient(grid, axis=0), np.gradient(grid, axis=1))
    normal /= np.maximum(np.linalg.norm(normal, axis=2, keepdims=True), 1e-9)
    a = 2 * math.pi * (count * (c + .035 * np.sin(5 * c + seed)) + lead * r) + seed
    wave = np.sin(a + .45 * np.sin(a)) * (.75 + .25 * np.sin(3.1 * c * count + seed))
    return grid + normal * (wave * deep * smooth(start, 1.0, r))[..., None]


def wrap(cut, w, p):
    """A square of felt as heavy as a door. It lies over the shoulder in the wind, and her arm below holds it off: from there it hangs, behind her to her calves, and its far corner is in the wind."""
    t, a, blow = (lambda *q: w.wear(vec(*q))), w.arms[1], p['blow']
    elbow, wrist, shoulder = a['elbow'], a['wrist'], a['shoulder']
    mid, held = (elbow + wrist) / 2, vec(*a['at']) + vec(0, -.35, 0)
    lines = [  # from her breast round the shoulder to the back: each from its upper edge over the arm to the hem
        [t(-1.05, -1.95, 19.75), t(.35, -2.55, 18.5), held + vec(-.9, .5, 1.5), held + vec(0, -.1, .35), held + vec(.3, .1, -2.6), held + vec(.1, .5, -5.4)],
        [t(.95, -1.75, 20.5), t(2.3, -2.2, 18.9), held + vec(.3, .6, 1.45), held + vec(1.0, -.1, .1), held + vec(1.2, .2, -3.4), held + vec(1.3, .6, -6.6)],
        [t(2.15, -1.05, 21.15), shoulder + vec(.7, -1.0, -.4), mid + vec(.1, -.3, 1.15), mid + vec(1.1, -.6, -.4), mid + vec(1.3, -.6, -3.9), mid + vec(1.6, -.5, -6.9)],
        [t(2.5, .25, 21.25), shoulder + vec(1.05, .25, -.15), elbow + vec(.35, -.2, .95), elbow + vec(1.05, .1, -.6), elbow + vec(.9, .2, -4.4), vec(elbow[0] + 1.3, elbow[1] + .2, 2.9)],
        [t(1.8, 1.75, 21.1), shoulder + vec(.35, 1.75, -.9), elbow + vec(-.7, 2.3, .3), elbow + vec(-.5, 2.7, -1.8), elbow + vec(-.4, 3.1, -4.8), vec(elbow[0] - .3, elbow[1] + 3.8, 2.3)],
        [t(.35, 2.35, 21.1), t(.9, 3.0, 19.3), t(1.1, 3.0, 17.0), vec(1.9, 3.3, 9.0), vec(1.7, 4.1, 5.6), vec(1.5, 4.8, 2.2)],
        [t(-1.35, 2.05, 20.4), t(-1.5, 2.75, 18.8), t(-1.5, 2.75, 17.0), vec(-1.2, 3.2, 9.2), vec(-1.8 - .9 * blow, 4.1, 5.9), vec(-2.0 - 1.8 * blow, 4.9, 2.6 + .3 * blow)],
        [t(-2.15, 1.35, 19.3), t(-2.3, 2.05, 18.4), t(-2.2, 2.2, 17.1), vec(-2.4, 2.9, 9.8), vec(-3.1 - 1.7 * blow, 3.8, 6.6 + .7 * blow), vec(-3.0 - 4.2 * blow, 4.9 + .5 * blow, 3.2 + 1.7 * blow)]]
    grid = finer(np.array(lines).transpose(1, 0, 2), 46, 84)
    grid = wavy(grid, 7, .50, lead=.12, start=.42, seed=.8)
    r, c = np.linspace(0, 1, grid.shape[0])[:, None], np.linspace(0, 1, grid.shape[1])[None]
    free = smooth(.72, 1, c) * smooth(.45, 1, r) * blow  # what nothing holds flutters
    grid = grid + free[..., None] * (np.sin(9 * c + 6 * r - 1.2)[..., None] * vec(.1, .55, .85))
    grid[..., 2] = np.maximum(grid[..., 2], .5)
    cut.begin('wrap')
    cut.cloth(grid, .42, 'wrap', 'wrap inside', 'hem')
    # Its upper edge is turned over once, low, so that her neck and her face are free
    top = between(grid[1] + (0, 0, .05), 60)
    put(cut, 'wrap edge', chain(top, np.interp(np.linspace(0, 1, 60), (0, .3, .6, 1), (.34, .46, .44, .30)), .05), top, 1.2, 'wrap', .12)
    # One corner of it, twisted, goes under her free arm and holds all of it
    line = [grid[1, 2], t(-1.5, -1.75, 19.0), t(-2.2, -1.1, 18.2), t(-2.45, .1, 18.0), t(-2.2, 1.7, 18.4), grid[3, -3]]
    put(cut, 'wrap edge', chain(between(line, 40), np.interp(np.linspace(0, 1, 40), (0, .5, 1), (.34, .30, .42)), .05, .7, [unit(v - w.wear(vec(0, 0, 18))) for v in between(line, 39)]), line, 1.2, 'wrap', .10)


def skirt(cut, w, p):
    """Heavy too, and the wind has it: tight on one side, and on the other it stands off."""
    hip, low = w.places[0], w.ways(14.2)
    blow = p['blow']
    t, columns = (lambda *q: w.wear(vec(*q))), np.radians(np.linspace(0, 360, 25)[:-1])
    middle = lambda z, x=0.0, y=0.0: vec(hip[0] * .75 + x, hip[1] + y, z)
    rings = [(t(0, .06, 16.0), 1.98, 1.62), (t(0, .10, 14.9), 2.35, 1.95), (hip + vec(0, .1, -.9), 2.75, 2.30), (middle(5.0, -.25 * blow, .15), 3.0, 2.7), (middle(2.3, -.85 * blow, .35), 3.45, 3.15)]
    grid = np.array([[m + (low if i < 2 else np.eye(3)) @ vec(math.sin(a) * x, -math.cos(a) * y, 0) for a in columns] for i, (m, x, y) in enumerate(rings)])
    grid = finer(np.concatenate([grid, grid[:, :1]], axis=1), 30, 97)
    grid = wavy(grid, 9, .26, start=.30, seed=2.0)
    cut.begin('skirt')
    cut.cloth(grid[:, :-1], .24, 'skirt', closed=True)


def boots(cut, w):
    for s in (1, -1):
        shape, sole, _ = w.boot(s, .62)
        l = w.legs[s]
        around = [l['ankle'], l['knee'], l['foot'], l['foot'] + l['way'] * w.b['foot'][0] * .75]
        put(cut, f'boot{s}', shape, around, 1.9, 'boots', .13)
        put(cut, f'sole{s}', sole, around[2:], 1.9, 'sole', .13)
        put(cut, f'leg{s}', w.leg(s), [l['hip'], l['knee'], l['ankle']], 1.8, 'skirt', .16)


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
    back = both(.9, trunk, ball(place(0, .95, 19.6), (1.75, .95, 1.25)), ball(place(0, -.95, 15.9), (1.5, 1.05, 1.15)))  # what a lifetime leaves: a round upper back, a belly
    bare = both(.32, w.bare(), *[a[0] for a in arms.values()])
    put(cut, 'chest', within(.02, bare, side(w.on_head(0, .1, -.02), w.head_ways @ vec(0, 0, 1)), side(place(0, 0, 18.6), -w.ways(18.6)[:, 2])), spine[-12:], 2.6, 'skin', .12)
    waist = place(0, 0, 15.6), w.ways(15.6) @ vec(0, 0, 1)
    neck = lambda q: ((q - place(0, 0, 20.15)) @ w.ways(20.0)) @ vec(0, -.42, 1)
    sleeves = [beyond(thicker(both(.30, arms[s][0], limb(w.arms[s]['shoulder'], w.arms[s]['elbow'], .8, .72)), .20), w.arms[s]['shoulder'] + (w.arms[s]['elbow'] - w.arms[s]['shoulder']) * 1.02, -unit(w.arms[s]['elbow'] - w.arms[s]['shoulder'])) for s in two]
    dress = within(.06, both(.35, beyond(thicker(back, .20), *waist), *sleeves), neck)
    ends = [w.arms[s][k] for s in two for k in ('shoulder', 'elbow')]
    put(cut, 'dress', dress, np.vstack([spine[8:], ends]), 2.8, 'dress', .13)
    for s in two:  # rolled up to the elbow, always: sleeves burn
        a = w.arms[s]
        put(cut, f'arm{s}', arms[s][1], [a['elbow'], a['wrist'], a['at']], 2.3, 'skin', .10)
        along = unit(a['elbow'] - a['shoulder'])
        put(cut, f'roll{s}', both(.05, *[within(.10, limb(a['elbow'] - along * .55, a['elbow'] + along * .1, 1.16, 1.10), side(a['elbow'] - along * z, along), side(a['elbow'] - along * (z + .42), -along)) for z in (-.05, .38)]), [a['elbow']], 2.0, 'dress', .10)
    girth = lambda q: (q - place(0, 0, 15.9)) @ w.ways(15.9)
    put(cut, 'sash', lambda q: np.maximum(back(q) - .40, np.abs(girth(q)[:, 2]) - .62), spine[4:16], 2.9, 'sash', .13)
    skirt(cut, w, p)
    boots(cut, w)
    wrap(cut, w, p)
    settle(cut)
    return cut
