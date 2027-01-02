"""Tjark, the shepherd. About forty-five, the tallest and strongest at the camp. Out with the sheep he wears a cloak of heavy brown wool, closed and down to his shins, with its hood on his back, so that from far
away he is one tall dark shape. Only the hand with the crook comes out of it. He always holds something: since his barn has burned down he cannot stand about with empty hands.

He is built with his arms a little away from him (`neutral`), and his bones (tjark_bones.py) do the rest. The reference is the shepherd of Jean-Francois Millet, for how such a cloak hangs."""
import math

import numpy as np

import head
from body import HIS, Person, beyond, head_on, put, settle
from cut import Cut
from faces import FACES, FLUSH
from hair import cap, surface
from her import Old, worn
from jelle import creased, hand
from sculpt import ball, both, chain, limb, mirrored, side, thicker, within, without
from ways import between, smooth, unit, vec

MATTERS = {
    'skin': (176, 116, 84), 'fold': (132, 80, 60), 'lip': (152, 90, 74), 'lip line': (92, 48, 42), 'teeth': (228, 216, 192), 'mouth': (80, 30, 32), 'tongue in mouth': (190, 94, 84), 'white': (238, 232, 220), 'iris': (92, 78, 54), 'iris dark': (50, 42, 32), 'iris light': (138, 120, 84),
    'pupil': (22, 20, 22), 'glint': (255, 255, 250, 0, 1), 'spark': (255, 190, 90, 0, 1), 'line': (42, 32, 30), 'brow': (62, 50, 44), 'hair': (66, 53, 46), 'hair grey': (126, 114, 104), 'beard': (96, 76, 62),
    # Wool as it comes from a brown sheep, linen for his neck, and everything else as old as his boots
    'cloak': (84, 70, 60), 'cloak edge': (102, 86, 72), 'cloak inside': (64, 54, 48), 'hood': (80, 66, 57), 'cloth': (184, 166, 134), 'sleeve': (112, 84, 70), 'trousers': (72, 66, 62), 'boots': (70, 52, 42), 'welt': (122, 96, 70), 'sole': (50, 43, 41), 'lace': (146, 130, 104),
    'crook': (142, 108, 74), 'crook worn': (170, 134, 94), 'horn': (98, 84, 70)}

BUILD = dict(HIS, hips=12.6, neck=21.0, head=6.5, leg=(5.7, 5.3), arm=(5.7, 5.3), shoulder=3.45, ribs=(2.35, 1.60, 2.1), waist=(1.75, 1.35, 1.6), pelvis=(1.95, 1.5, 1.5), joint=1.5, thigh=(1.3, 1.0), calf=1.05, ankle=.80, upper=(.88, .72), fore=(.90, .56),
             hand=1.46, deltoid=1.10, girdle=(.95, .85), slope=(.66, .66, .56, .44), neck_thick=.135, foot=(5.6, 1.28))

NEUTRAL = dict(hips=(0, 0, 0), below=(0, 0, 0), above=(0, 0, 0), head=(0, -4, 0), neck=(0, -.55, .15), feet=((2.0, 0, 0), (-2.0, 0, 0)), toes=((.3, -1, 0), (-.3, -1, 0)), knees=((.12, -1, 0), (-.12, -1, 0)),
               left=hand((2.6, -1.1, 10.3), (-.1, -.15, -1), (.25, 1, -.1), (-.4, -.9, 0)), right=hand((-4.9, -4.6, 15.2), (.1, -1, .1), (-.55, .6, -.8), (0, 0, 1)), fingers={1: .35, -1: 1.0})
# Upright, and his weight on one leg: he can stand like this for half a day. The crook stands beside his foot
STANDS = dict(NEUTRAL, hips=(.45, 0, -.10), below=(0, 0, -3), above=(0, 2, 3), head=(6, -5, 0), feet=((2.0, .4, 0), (-2.3, -.9, 0)), toes=((.3, -1, 0), (-.45, -1, 0)),
              right=hand((-4.6, -4.7, 15.1), (.1, -1, .1), (-.55, .6, -.8), (0, 0, 1)), left=hand((2.6, -1.0, 10.2), (-.1, -.15, -1), (.25, 1, -.1), (-.4, -.9, 0)))
SEAT = 4.2
# He sits with his back straight and his long legs before him. The crook leans in his arm, and his cloak lies over his knees
SITS = dict(NEUTRAL, hips=(0, .3, SEAT + 1.55 - 12.6), below=(0, 7, 0), above=(0, 10, 0), head=(0, -16, 0), feet=((2.5, -7.0, 0), (-2.6, -5.6, 0)), toes=((.28, -1, 0), (-.42, -1, 0)), knees=((.16, -.5, 1), (-.20, -.5, 1)),
            right=hand((-4.1, -5.2, 10.3), (.1, -1, .1), (-.55, .6, -.8), (0, 0, 1)), left=hand((2.7, -.9, 4.3), (-.1, -.15, -1), (.25, 1, -.1), (-.4, -.9, 0)))
POSES = dict(neutral=NEUTRAL, stand=STANDS, sit=SITS)

# ---- His head ----

# Long and lean, with a jaw that one sees below the beard
head.OUTLINE['tjark'] = np.array([
    (0.00, .104, -.250, -.110, .06, 2.2), (0.05, .176, -.306, -.096, .08, 2.2), (0.10, .226, -.318, -.078, .10, 2.2), (0.15, .262, -.322, -.056, .12, 2.15), (0.20, .286, -.324, -.038, .13, 2.15),
    (0.26, .304, -.326, -.022, .15, 2.2), (0.32, .318, -.328, -.008, .18, 2.3), (0.38, .326, -.327, .004, .24, 2.35), (0.45, .324, -.320, .020, .30, 2.30), (0.52, .318, -.310, .040, .32, 2.20), (0.60, .292, -.272, .060, .32, 2.05), (0.70, .200, -.166, .070, .22, 2.0)])
FACES['tjark'] = dict(head.HIM, outline='tjark', fine=.10, planes=True, turn_out=7, front=1.0, veil=.50,
                      eye=(.150, -.212, .436), eye_scale=.90, iris=.72, pupil=.46, slant=-.02, open_up=.46, open_down=.26, flat=.5, lid=.024, lashes=.0,
                      cheek_up=.0, bone=.012, jaw=.012, full=.0, chin_out=.01, round=.8, lips=.55, line=.40, mouth_wide=.118, mouth_up=-.022, smile=-.004, smirk=.0, bend=2.2, nose_high=1.0, flush=FLUSH, ears=(1, -1), ear=1.0,
                      brows=((.050, .576, .024), (.118, .600, .034), (.206, .590, .030), (.286, .546, .012)))
FELT = dict(rest={}, shut=dict(shut=1.0, brow_add=((-.004,) * 4,) * 2), glad=dict(shut=.45, meet=.06, slant=.02, brow_add=((.010, .018, .014, .002),) * 2, smile=.050, mouth_wide=.140, mouth_up=-.010, lips=.5, laughs=.7))


class Tjark(Old):
    """A straight long nose, and hollow cheeks. He has been out in the wind for thirty years."""

    def nose_plane(self, face):
        up = .012 * self.s.get('laughs', 0.0)
        face = both(.050, face, mirrored(ball((.200, -.250, .330 + up), (.086, .060, .044))))
        face = without(.060, face, mirrored(ball((.262, -.292, .222), (.052, .050, .080))))
        face = both(.030, face, mirrored(chain(between([(.084, -.322, .520), (.180, -.304, .524), (.276, -.236, .492)], 8), np.linspace(.020, .024, 8), .006)))
        ridge = chain(between([(0, -.312, .500), (0, -.344, .440), (0, -.374, .384), (0, -.392, .326), (0, -.384, .296)], 12), np.interp(np.linspace(0, 1, 12), (0, .35, .6, .85, 1), (.024, .030, .032, .038, .040)), .010)
        nose = both(.026, ridge, mirrored(ball((.048, -.344, .298), (.034, .038, .028))), limb((0, -.330, .288), (0, -.376, .290), .018, .024))
        return both(.028, face, nose)

    def lived(self):
        lines = [[(s * x * (1 - .036 * i), z - much * i, r) for x, z, much, r in ((.282, .458, .028, .001), (.300, .464, .036, .0042), (.316, .476, .046, .001))] for i in range(2) for s in (1, -1)]
        lines += [[(s * .084, .318, .001), (s * .124, .270, .0050), (s * .150, .214, .001)] for s in (1, -1)]
        return self.marks([between(line, 10) for line in lines], 'fold', .002)


def his_hair():
    """Short and thick, cut by Okka, grey over his ears. His beard is no longer than a finger is wide. It follows his jaw and leaves his mouth free."""
    low, high = (-.80, -.70, -.30), (.80, .90, 1.25)
    grown = cap(((0, .800), (18, .800), (38, .735), (54, .610), (66, .470), (78, .360), (92, .290), (110, .190), (180, .07)), .050)
    lock = lambda p: .016 * np.sin(9 * np.arctan2(p[:, 0] + .05, p[:, 1] + .1) + 5 * p[:, 2]) + .007 * np.sin(23 * np.arctan2(p[:, 0], p[:, 1] + .1) + 9 * p[:, 2])
    front = mirrored(chain(between([(.02, -.290, .880), (.13, -.270, .870), (.24, -.190, .800)], 8), np.linspace(.070, .045, 8), .03))
    hair = lambda p: both(.05, grown, front)(p) + lock(p)
    jaw = mirrored(chain(between([(.322, -.030, .470), (.318, -.075, .340), (.288, -.125, .205), (.232, -.200, .095), (.130, -.278, .030), (.000, -.315, .020)], 18), np.interp(np.linspace(0, 1, 18), (0, .2, .5, .8, 1), (.016, .028, .042, .050, .056)), .03))
    chin = both(.04, ball((0, -.290, .010), (.120, .072, .070)), ball((0, -.338, .085), (.034, .024, .020)))
    lip = mirrored(chain(between([(.006, -.350, .252), (.066, -.350, .244), (.118, -.326, .206), (.146, -.300, .140), (.140, -.292, .080)], 12), np.interp(np.linspace(0, 1, 12), (0, .3, .7, 1), (.012, .022, .017, .016)), .012))
    grain = lambda p: .007 * np.sin(36 * p[:, 0] + 5 * np.sin(8 * p[:, 2])) * np.sin(13 * p[:, 2] + 9 * p[:, 0])
    beard = lambda p: both(.03, jaw, chin, lip)(p) + grain(p)

    def of(p):  # the temples
        temple = (np.abs(p[:, 0]) > .28) & (p[:, 2] < .62) & (p[:, 2] > .38)
        return np.where(temple, 'hair grey', 'hair')
    from okka import painted
    return [painted(hair, low, high, .013, of), painted(beard, low, high, .011, lambda p: np.full(len(p), 'beard'))]


def his_head(cut, w, p):
    size = w.b['head']
    face = Tjark(**dict(FACES['tjark'], **dict(FELT[p.get('feel', 'rest')], **p.get('face', {})), neck_form=w.neck_in_head()))
    head_on(cut, w, face, [('hair', job) for job in his_hair()], face.lived())
    cut.face = w.head_at, w.head_ways, size
    cut.flush = 'head', 'skin', w.head_at, w.head_ways, size, face.s.get('flush', ())
    cut.shade = ('head', 'chest'), w.head_at, w.head_ways, size
    cut.ears = 'head', w.head_at, w.head_ways, size, face.s['ears'], face.s['ear'], face.s['fine']


def __getattr__(name):
    if name == 'Skeleton':
        from tjark_bones import Skeleton
        return Skeleton
    raise AttributeError(name)


# ---- His clothes ----

def person(p):
    return Person(p, BUILD)


ROWS, COLUMNS = 44, 88
OPEN = math.radians(-37)  # where its edges meet, from his front round to the hand with the crook


def cloak_as(w, rows=ROWS, columns=COLUMNS, hem=3.7):
    """Half a circle of felted wool. It lies on his shoulders and hangs from whatever stands out furthest above: that alone makes the folds, and the room round his arm. One edge lies over the other."""
    place, hips = (lambda x, y, z: w.wear(vec(x, y, z))), w.places[0]
    turn = np.linspace(OPEN + .10, OPEN + 2 * math.pi + .16, columns)
    t = np.linspace(0, 1, rows)
    neck, yoke = place(0, .15, 21.35), place(0, .15, 19.6)
    # Down his middle: from his neck over his shoulders, then straight to the hem
    z = np.interp(t, (0, .10, .22, 1), (neck[2] + .25, neck[2] - .55, yoke[2] + .1, hem))
    axis = np.stack([np.interp(z, (hips[2], yoke[2], neck[2]), (hips[0], yoke[0], neck[0])), np.interp(z, (hips[2], yoke[2], neck[2]), (hips[1] + .1, yoke[1], neck[1]))], 1)
    wide = np.interp(t, (0, .10, .22, .45, 1), (1.75, 2.55, w.b['shoulder'] + .40, w.b['shoulder'] + .60, w.b['shoulder'] + 2.30))
    deep = np.interp(t, (0, .10, .22, .45, 1), (1.75, 1.95, 2.15, 2.85, 4.45))
    way = np.stack([np.sin(turn), -np.cos(turn)], 1)
    far = 1 / np.sqrt((way[None, :, 0] / wide[:, None]) ** 2 + (way[None, :, 1] / deep[:, None]) ** 2)
    limbs = []
    for s in (1, -1):
        a = w.arms[s]
        limbs += [(a['shoulder'], a['elbow'], 1.0), (a['elbow'], a['elbow'] + (a['wrist'] - a['elbow']) * (.55 if s < 0 else 1), .95)]
        limbs += [(w.legs[s]['hip'], w.legs[s]['knee'], 1.9), (w.legs[s]['knee'], w.legs[s]['ankle'], 2.0)]
    steps = np.linspace(0, 9.5, 96)
    for a, b, r in limbs:  # how far out along each way something stands in the cloth
        q = np.stack([np.broadcast_to((axis[:, None, None, 0] + steps[None, None] * way[None, :, None, 0]), (rows, columns, 96)), np.broadcast_to((axis[:, None, None, 1] + steps[None, None] * way[None, :, None, 1]), (rows, columns, 96)),
                      np.broadcast_to(z[:, None, None], (rows, columns, 96))], 3)
        along = np.clip((q - a) @ (b - a) / ((b - a) @ (b - a)), 0, 1)
        inside = np.linalg.norm(q - a - along[..., None] * (b - a), axis=3) < r + .42
        far = np.maximum(far, (steps * inside).max(axis=2))
    for i in range(1, rows):  # what is pushed out hangs from there, and falls in again only slowly
        far[i] = np.maximum(far[i], far[i - 1] - (z[i - 1] - z[i]) * .17)
    for _ in range(3):
        far[:, 1:-1] = .25 * far[:, :-2] + .5 * far[:, 1:-1] + .25 * far[:, 2:]
        far[1:-1] = .25 * far[:-2] + .5 * far[1:-1] + .25 * far[2:]
    # Folds begin below his shoulders and get deeper to the hem. No two are alike
    fold = np.sin(9 * turn + 1.3 * np.sin(2 * turn + .4)) + .45 * np.sin(5 * turn + 2.0)
    far = far + (.46 * smooth(.16, 1, t) * (1 + .25 * np.sin(3 * t + 1)))[:, None] * fold[None] * (1 - .30 * np.cos(turn[None]).clip(0, 1) ** 2)
    far[:, -9:] += .34 * smooth(0, 1, np.linspace(0, 1, 9))  # the edge that lies over the other
    return np.stack([axis[:, None, 0] + far * way[None, :, 0], axis[:, None, 1] + far * way[None, :, 1], z[:, None] - 1.25 * np.cos(turn)[None].clip(0, 1) * (1 - smooth(0, .25, t))[:, None] + .18 * np.sin(2 * turn + .7)[None] * t[:, None]], 2)


LEANS = vec(.02, .03, 1)  # how the crook stands beside him


def crook(hand_at, up, size=29.5):
    """Hazel, as long as he is tall, with a hook that gets a sheep by its leg. Worn pale where he holds it."""
    up = unit(up)
    x = unit(np.cross(up, vec(0, 1, 0)))
    y = np.cross(up, x)
    foot = hand_at - up * (hand_at[2] / up[2])
    at = lambda a, b, c: foot + x * a + y * b + up * c
    stem = between([at(0, 0, 0), at(.10, .05, size * .3), at(-.08, 0, size * .62), at(0, 0, size - 2.6)], 24)
    bow = between([at(0, 0, size - 2.6), at(0, .10, size - 1.0), at(0, -.55, size + .25), at(0, -1.75, size + .15), at(0, -2.35, size - .95), at(0, -2.05, size - 2.1), at(0, -2.45, size - 2.75)], 22)
    shape = both(.05, chain(stem, np.interp(np.linspace(0, 1, 24), (0, .1, 1), (.36, .32, .27)), .03), chain(bow, np.linspace(.27, .20, 22), .03))
    return shape, np.vstack([stem, bow]), foot, up


def build(pose='neutral', **more):
    p, cut = dict(POSES[pose], **more), Cut(MATTERS)
    w = person(p)
    his_head(cut, w, p)
    spine, place, two = np.array(w.places), (lambda x, y, z: w.wear(vec(x, y, z))), (1, -1)
    arms = {s: w.arm(s) for s in two}
    cloth = cloak_as(w)
    cut.begin('cloak')
    cut.cloth(worn(cloth, .35, 11), .30, lambda row, column: 'cloak edge' if row > ROWS - 3 or column > COLUMNS - 4 else 'cloak', 'cloak inside')
    # The hood: thrown back, it lies between his shoulders as a fold with a hollow in it
    deep = w.ways(19.6)
    bag = both(.60, ball(place(0, 2.45, 20.25), (2.05, 1.10, 1.05), deep), chain([place(0, 2.75, 19.9), place(.05, 3.05, 18.9), place(.10, 3.0, 17.9), place(.14, 2.85, 17.1)], [1.25, 1.05, .72, .36], .35))
    rim = chain(between([place(-1.95, -.75, 21.15), place(-2.35, 1.0, 21.25), place(-1.55, 2.7, 21.15), place(.05, 3.25, 20.85), place(1.6, 2.7, 21.15), place(2.35, 1.0, 21.25), place(1.95, -.75, 21.15)], 30), np.interp(np.linspace(0, 1, 30), (0, .25, .75, 1), (.34, .62, .62, .34)), .06)
    hood = without(.25, both(.30, bag, rim), ball(place(0, 1.45, 21.55), (1.55, 1.35, 1.10), deep))
    put(cut, 'hood', hood, [place(0, 1, 21), place(0, 3, 20), place(0, 3, 18)], 4.0, 'hood', .12)
    # A cloth round his neck, and its knot
    neck = w.neck_shape()
    level = lambda q: (q - place(0, -.2, 20.95)) @ w.ways(20.0) @ unit(vec(0, -.42, 1))
    roll = lambda q: np.hypot(np.maximum(neck(q) - .34, -.6), level(q) + .05) - .56 + .07 * np.sin(5 * np.arctan2((q - place(0, 0, 21))[:, 0], (q - place(0, 0, 21))[:, 1]) + 3 * level(q))
    knot = place(.42, -1.95, 20.25)
    ends = [chain(between([knot, knot + vec(x * .6, -.50, -.55), knot + vec(x, -.62, -long)], 9), np.linspace(.24, wide, 9), .03) for x, long, wide in ((.30, 2.2, .46), (-.42, 1.3, .36))]
    put(cut, 'neckerchief', both(.08, roll, ball(knot, (.48, .40, .42)), *ends), [place(0, 0, 21), knot], 3.0, 'cloth', .10)
    put(cut, 'chest', within(.02, w.bare(), side(w.on_head(0, .1, -.02), w.head_ways @ vec(0, 0, 1)), lambda q: -1.1 - (q - place(0, -.2, 21.25)) @ w.ways(20.0) @ vec(0, -.50, 1), ball(place(0, -.1, 21.0), (1.45, 1.55, 3.0), w.ways(20.0))), spine[-9:], 3.0, 'skin', .12)
    put(cut, 'body', thicker(both(.6, w.trunk(), w.lump((0, .10, 14.2), np.array(BUILD['pelvis']) * 1.1)), .15), spine, 3.2, 'trousers', .2)
    for s in two:
        a = w.arms[s]
        along = unit(a['wrist'] - a['elbow'])
        put(cut, f'arm{s}', arms[s][1], [a['elbow'], a['wrist'], a['at']], 3.0, 'skin', .10)
        end = a['wrist'] - along * .55
        put(cut, f'sleeve{s}', within(.06, both(.25, limb(a['shoulder'], a['elbow'], .92, .84), limb(a['elbow'], end + along, .86, .80)), side(end, along)), [a['shoulder'], a['elbow'], a['wrist']], 2.2, 'sleeve', .12)
        l = w.legs[s]  # what is above his knees nobody sees
        end = l['knee'] + (l['ankle'] - l['knee']) * .84
        shin = unit(l['ankle'] - l['knee'])
        put(cut, f'leg{s}', within(.05, limb(l['knee'] + shin * 1.5, end + shin, 1.05, 1.24), side(end, shin)), [l['knee'], l['ankle']], 2.4, 'trousers', .14)
        shape, sole, _ = w.shoe(s, .30)
        around = [l['ankle'], l['foot'], l['foot'] + l['way'] * BUILD['foot'][0] * .7, l['foot'] - l['way'] * 1.6]
        for part, form, of, more_ in (('boot', shape, 'boots', 1.9), ('sole', sole, 'sole', 1.7), ('welt', w.welt(s), 'welt', 1.7), ('lace', w.laces(s), 'lace', 1.4)):
            put(cut, f'{part}{s}', form, around[:3] if part == 'lace' else around, more_, of, .07 if part == 'lace' else .10)
    shape, line, *_ = crook(w.arms[-1]['at'], LEANS)
    put(cut, 'crook', shape, line, 1.2, 'crook', .10)
    settle(cut)
    return cut
