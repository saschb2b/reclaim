"""The woman who raised Taper. She lit the lamps of a village on the heath for forty years, and carried the flame from one to the next in the lee of a heavy wrap. So one side of her is always wrapped and
the other one free, and whoever walks with her walks out of the wind. Sixty-six, broad, still, amused. She stands as Taper stands: Taper has it from her.

In clay so far. The wrap lies on her left, over the arm that holds the lantern. The hat is a thing of its own (`hatted`), for the owner has not said yet whether she wears it."""
import math

import numpy as np

import head
import looks
from body import HERS, Person, beyond, head_on, put, settle
from cut import Cut
from faces import FACES, FEELINGS, FLUSH
from hair import cap, lock, on, surface
from head import Head
from sculpt import ball, block, both, chain, limb, mirrored, moved, side, thicker, within, without
from sewing import folded
from ways import angles, between, finer, frame, smooth, turn, unit, vec

MATTERS = {
    'skin': (190, 132, 96), 'lip': (176, 96, 80), 'lip line': (104, 48, 44), 'teeth': (246, 236, 216), 'mouth': (92, 30, 34), 'tongue in mouth': (206, 100, 88), 'white': (248, 242, 230), 'iris': (112, 134, 128), 'iris dark': (58, 74, 78), 'iris light': (168, 190, 176),
    'pupil': (22, 18, 20), 'glint': (255, 255, 250, 0, 1), 'spark': (255, 190, 90, 0, 1), 'line': (44, 32, 32), 'brow': (214, 208, 198), 'hair': (222, 216, 206), 'hair2': (206, 198, 188), 'wax': (236, 200, 130),
    'wrap': (120, 116, 122), 'wrap inside': (160, 150, 140), 'hem': (100, 96, 102), 'dress': (150, 146, 142), 'skirt': (134, 130, 128), 'sash': (112, 106, 104), 'boots': (92, 86, 84), 'sole': (60, 56, 56), 'iron': (84, 84, 90, .5), 'glass': (255, 196, 96, 0, 1), 'strap': (96, 88, 84)}

# Broad and settled: a trunk without much of a waist, large hands, the head a little smaller than Taper's and further ahead
BUILD = dict(HERS, hips=9.0, neck=15.0, head=6.9, leg=(3.90, 3.72), arm=(3.55, 3.30), shoulder=2.80, ribs=(2.05, 1.52, 1.80), waist=(1.95, 1.58, 1.55), pelvis=(2.25, 1.62, 1.50), hip=(1.34, 1.46, 1.50), seat=1.22, bust=.98, joint=1.45,
             thigh=(1.40, 1.00), calf=1.02, ankle=.68, neck_thick=.112, hand=1.30, upper=(.80, .66), fore=(.80, .54), deltoid=.98, girdle=(.80, .70), slope=(.56, .56, .48, .38), foot=(4.3, 1.22))

# Taper's own stance, the same leg and the same tilt, but calmer: she needs less of it
STANDS = dict(hips=(.70, -.25, -.18), below=(-5, -5, 6), above=(5, 13, -5), head=(-7, -33, 6), neck=(0, -1.05, .10), feet=((1.75, .45, 0), (-2.25, -.95, 0)), toes=((.34, -1, 0), (-.62, -1, 0)), knees=((.20, -1, 0), (-.45, -1, 0)),
              left=((4.7, -4.4, 10.0), (.70, -.68, .10), (-.15, -.75, -.10), (1, .45, .28)), right=((-5.2, -.9, 8.0), (.1, -1, -.1), (.02, -.1, -1), (-.6, 1, 0)), swivel={1: 0}, loose=dict(right=.9), fingers={1: .95, -1: .38}, blow=1.0)
POSES = {
    'stand': STANDS,
    'neutral': dict(hips=(0, 0, 0), below=(0, 0, 0), above=(0, 0, 0), head=(0, -6, 0), neck=(0, -.95, .18), feet=((1.95, 0, 0), (-1.95, 0, 0)), toes=((.16, -1, 0), (-.16, -1, 0)), knees=((.12, -1, 0), (-.12, -1, 0)),
                    left=((7.4, -.2, 9.4), (0, -1, -.05), (.72, -.05, -.69), (.2, 1, .1)), right=((-7.4, -.2, 9.4), (0, -1, -.05), (-.72, -.05, -.69), (-.2, 1, .1)), fingers={1: .35, -1: .35}, blow=0.0)}


# ---- Her head ----

head.OUTLINE['old'] = np.array([
    (0.00, .066, -.236, -.118, .06, 2.1), (0.05, .116, -.292, -.106, .08, 2.1), (0.10, .172, -.302, -.086, .10, 2.1), (0.15, .218, -.312, -.062, .11, 2.05), (0.20, .252, -.318, -.042, .12, 2.05),
    (0.26, .280, -.322, -.024, .14, 2.10), (0.32, .304, -.327, -.010, .18, 2.25), (0.38, .324, -.327, .004, .24, 2.40), (0.45, .333, -.320, .020, .30, 2.30), (0.52, .330, -.306, .040, .32, 2.20), (0.60, .300, -.264, .060, .32, 2.05), (0.70, .200, -.162, .070, .22, 2.0)])

FACES['her'] = dict(head.HER, outline='old', fine=.35, planes=True, turn_out=8, front=1.0, veil=.70,
                    eye=(.163, -.207, .432), eye_scale=1.02, iris=.68, pupil=.44, slant=-.05, open_up=.47, open_down=.31, flat=.62, lid=.021, lashes=.55,
                    cheek_up=.012, bone=.004, jaw=.006, full=.012, chin_out=-.012, round=1.0, lips=.62, line=.24, mouth_wide=.112, smile=.022, smirk=.010, bend=2.8, nose_high=1.0, flush=FLUSH, ears=(1, -1), ear=1.16,
                    brows=((.052, .566, .017), (.122, .598, .026), (.212, .592, .021), (.292, .548, .007)))
FELT = dict(FEELINGS, rest={}, glad=dict(shut=.86, meet=.36, slant=-.08, brow_add=((.020, .026, .016, .000),) * 2, smile=.050, smirk=.008, bend=2.2, mouth_wide=.150, mouth_up=.018, lips=.50, gape=(.012, .078, 2.6, .40), laughs=1.0))


class Old(Head):
    """A face that has stood in the wind: a long nose with a bend, folds that come from laughing, heavy lids."""

    def nose_plane(self, face):
        laughs = self.s.get('laughs', 0.0)
        up = .014 * laughs
        face = both(.055, face, mirrored(ball((.196, -.262, .322 + up), (.074 + .010 * laughs, .046 + .010 * laughs, .052))))  # her cheeks are still round where the wind reddens them
        face = without(.034, face, mirrored(chain(between([(.062, -.372, .292), (.112, -.362, .226 + up), (.146 + .02 * laughs, -.318, .150)], 9), np.linspace(.004, .010 + .004 * laughs, 9), .004)))
        face = without(.022, face, mirrored(chain(between([(.090, -.340, .352), (.160, -.330, .330), (.236, -.290, .346)], 7), np.full(7, .004), .004)))  # below the eyes
        for z, y in ((.476, -.186), (.440, -.200), (.404, -.198)):  # where one squints into the wind
            face = without(.014, face, mirrored(limb((.296, y - .03, z * .75 + .11), (.338, y + .075, z), .005, .003)))
        ridge = chain(between([(0, -.300, .492), (0, -.338, .425), (0, -.368, .372), (0, -.402, .290), (0, -.408, .268)], 12), np.interp(np.linspace(0, 1, 12), (0, .35, .55, .85, 1), (.018, .025, .029, .029, .034)), .010)
        nose = both(.026, ridge, mirrored(ball((.037, -.362, .256), (.027, .036, .023))), limb((0, -.335, .244), (0, -.402, .252), .017, .020))
        return both(.030, face, nose)

    def inside_mouth(self, n=14, deep=8):
        """Between her two front teeth is a gap."""
        places, triangles, normals, names = super().inside_mouth(28, 10)
        middle = places[triangles].mean(axis=1)
        return places, triangles, normals, np.where((names == 'teeth') & (np.abs(middle[:, 0] - .004) < .0075), 'mouth', names)


def hair(blow=0.0):
    """White, combed back and wound into a knot, through which she sticks the taper for the next lamp. The wind has pulled some of it out, on the side away from it."""
    low, high = (-.75, -.60, -.30), (.75, 1.05, 1.30)
    close = cap(((0, .80), (25, .775), (48, .70), (66, .585), (82, .47), (100, .40), (130, .32), (180, .26)), .030)
    combed = [lock([on(a, 40, .012), on(a + (180 - abs(a)) * np.sign(a) * .35, 34, .030), on(a + (180 - abs(a)) * np.sign(a) * .75, 14, .036), vec(np.sign(a) * .04, .50, .56)], (.07, .10, .09, .05), .30, 14) for a in (-80, -45, 45, 80)]
    crown = lock([on(0, 58, .008), on(0, 88, .030), on(180, 50, .036), vec(0, .50, .60)], (.14, .19, .17, .07), .24, 14)
    knot = both(.030, ball((0, .575, .585), (.135, .105, .125)), *[ball(vec(0, .600, .585) + vec(math.cos(a) * .085, 0, math.sin(a) * .080), (.070, .085, .070)) for a in np.linspace(0, 2 * math.pi, 5)[:-1] + .5])
    loose = [lock([on(-66, 34, .035), on(-78, 14, .066), vec(-.45, -.05, .42)], (.014, .017, .003), .7, 12), lock([on(-104, 10, .04), on(-114, -8, .062), vec(-.47, .24, .22)], (.014, .017, .003), .7, 12), lock([on(16, 60, .030), on(-6, 44, .060), on(-22, 32, .064)], (.012, .014, .003), .7, 12)]
    stick = limb((.26, .56, .40), (-.30, .62, .88), .026, .026)
    return [surface(both(.050, close, crown, *combed), low, high, .012, 'hair'), surface(knot, low, high, .012, 'hair2'), surface(both(.004, *loose), low, high, .011, 'hair'), surface(stick, low, high, .012, 'wax')]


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
    """A square of felt as heavy as a door. It lies over the shoulder in the wind and breaks over the arm with the lantern: from there it hangs, behind her to her calves, and its far corner is in the wind."""
    t, a, blow = (lambda *q: w.wear(vec(*q))), w.arms[1], p['blow']
    elbow, wrist, shoulder = a['elbow'], a['wrist'], a['shoulder']
    out, ahead, up = vec(1, 0, 0), vec(0, -1, 0), vec(0, 0, 1)
    mid = (elbow + wrist) / 2
    lines = [  # from her breast round the shoulder to the back: each from its upper edge over the arm to the hem
        [t(-1.05, -1.95, 19.75), t(.35, -2.55, 18.5), wrist + vec(-1.3, -.2, 1.0), wrist + vec(-.7, -1.0, -.4), wrist + vec(-.4, -.8, -2.9), wrist + vec(-.2, -.5, -5.0)],
        [t(.95, -1.75, 20.5), t(2.3, -2.2, 18.9), wrist + vec(.2, -.1, 1.1), wrist + vec(.5, -.9, -.5), wrist + vec(.7, -.7, -3.6), wrist + vec(.9, -.4, -6.2)],
        [t(2.15, -1.05, 21.15), shoulder + vec(.7, -1.0, -.4), mid + vec(.1, -.3, 1.15), mid + vec(1.1, -.6, -.4), mid + vec(1.3, -.6, -3.9), mid + vec(1.6, -.5, -6.9)],
        [t(2.6, .25, 21.35), shoulder + vec(1.15, .25, .15), elbow + vec(.35, -.2, .95), elbow + vec(1.05, .1, -.6), elbow + vec(.9, .2, -4.4), vec(elbow[0] + 1.3, elbow[1] + .2, 2.9)],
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
    # A strap from there under the free arm holds it
    line = [grid[1, 2], t(-1.5, -1.75, 19.0), t(-2.2, -1.1, 18.2), t(-2.45, .1, 18.0), t(-2.2, 1.7, 18.4), grid[3, -3]]
    put(cut, 'strap', chain(between(line, 40), np.full(40, .30), .05, .5, [unit(v - w.wear(vec(0, 0, 18))) for v in between(line, 39)]), line, 1.2, 'strap', .10)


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


def lantern(cut, w):
    """What the wrap is for. Four small panes, a hood of iron, a ring in her fist."""
    a = w.arms[1]
    ring = vec(*a['at'])
    top = ring - vec(0, 0, 1.05)
    around = np.linspace(0, 2 * math.pi, 16)
    put(cut, 'lantern', both(.02, chain(np.array([ring + vec(math.cos(k) * .35, -math.cos(k) * .45, math.sin(k) * .85 - .35) for k in around]), np.full(16, .13), .02)), [ring], 2.2, 'iron', .08)
    lathe = lambda rings, matter: cut.lathe([[top + vec(math.cos(k) * r, math.sin(k) * r, -z) for k in np.linspace(0, 2 * math.pi, 13)[:-1]] for r, z in rings], matter)
    cut.begin('lantern')
    lathe([(.30, -.10), (.45, .05), (1.25, .75), (1.30, .95), (1.05, 1.0)], 'iron')
    lathe([(1.0, 1.0), (1.02, 2.0), (.92, 3.05)], 'glass')
    lathe([(.95, 3.0), (1.2, 3.1), (1.2, 3.45), (.6, 3.5)], 'iron')
    for k in range(4):
        d = vec(math.cos(k * math.pi / 2 + .5), math.sin(k * math.pi / 2 + .5), 0) * 1.06
        cut.bone(top + d - vec(0, 0, .9), top + d * .95 - vec(0, 0, 3.15), ((0, .12, .12), (1, .12, .12)), (1, 0, 0), 'iron')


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
    head_on(cut, w, face, [('hair', job) for job in hair()], [])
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
    lantern(cut, w)
    settle(cut)
    return cut
