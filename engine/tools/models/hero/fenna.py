"""Fenna, nine, and the only child at the camp. Six hills walk past her door each night, so she throws stones well and runs better. The wind takes what hangs loose, and whoever runs after it gets bitten:
everything on her that can fly away is tied up. A long cloth goes round her head three times and under its own edge, and her hair comes out on top. Rope holds her father's old jacket, and strips of linen her
sleeves and her trousers. From above she is a blue ring with a tuft of copper in it.

She grows out of everything: long shins, and wrists that the jacket does not reach any more."""
import math

import numpy as np

import young
from body import HERS, beyond, head_on, put, settle
from body import Person
from cut import Cut
from faces import FACES, FEELINGS, FLUSH
from hair import MIDDLE, SKULL, cap, lock, on, surface
from head import Head
from sculpt import ball, both, chain, limb, side, thicker, within, without
from ways import between, smooth, unit, vec

FINGERS = (-1, 1)
MATTERS = {**young.MATTERS,
           'skin': (198, 136, 100), 'blush': (212, 122, 92), 'lip': (196, 108, 84), 'freckle': (164, 98, 68), 'iris': (112, 146, 120), 'iris dark': (58, 84, 76), 'iris light': (170, 196, 150), 'brow': (140, 82, 44),
           'hair': (190, 110, 52), 'hair2': (222, 146, 78), 'hair dark': (142, 78, 42),
           # Indigo is the one dye that gets through a summer. The rest is as it came off the sheep or out of the field
           'cloth': (58, 82, 134), 'cloth2': (84, 110, 156), 'cloth dark': (38, 54, 98), 'jacket': (150, 122, 98), 'jacket dark': (112, 88, 72), 'linen': (222, 204, 172), 'linen dark': (176, 154, 122),
           'trousers': (82, 66, 68), 'rope': (204, 164, 102), 'rope dark': (142, 104, 62), 'pouch': (128, 62, 48), 'pouch dark': (88, 42, 36), 'pebble': (196, 198, 196)}

BUILD = dict(HERS, hips=7.7, neck=12.0, head=6.45, joint=1.0, leg=(3.0, 3.05), arm=(2.60, 2.45), shoulder=1.85, thigh=(.98, .74), calf=.70, ankle=.50, upper=(.56, .46), fore=(.50, .36), hand=.98, deltoid=.58,
             pelvis=(1.35, 1.10, 1.05), hip=(.82, .95, 1.0), seat=.75, waist=(1.22, 1.02, 1.05), ribs=(1.36, 1.04, 1.35), bust=0.0, girdle=(.50, .46), slope=(.36, .36, .30, .25), neck_thick=.088, foot=(2.9, .86))

arm = young.arm
# One foot ahead and her weight on the other one: she is about to go. A stone is in her right hand as often as not
STANDS = dict(hips=(-.35, 0, -.08), below=(-6, 4, 5), above=(6, -4, -5), head=(-4, -8, 6), neck=(0, -.35, .1), feet=((1.35, -.9, 0), (-1.25, .3, 0)), toes=((.45, -1, 0), (-.30, -1, 0)), knees=((.35, -1, 0), (-.15, -1, 0)),
              left=arm(1, 3.1, .5, 7.2, (0, -1, -.1), (.35, .2, -1)), right=arm(-1, 2.6, -1.9, 8.6, (0, -1, .3), (.1, -.8, -.5)), loose=dict(right=.3, left=.6), fingers={1: .35, -1: .85}, shrug={1: (0, 0), -1: (0, 0)}, blow=.2)
POSES = {'stand': STANDS}


# ---- Her head ----

# She looks at things for a long time, and then she says what she thinks. Lids that are a little lower than Taper's, brows that are not of one mind, a long upper lip
FACES['fenna'] = dict(FACES['young'], eye=(.158, -.207, .424), eye_scale=1.06, turn_out=12, iris=.72, pupil=.46, open_up=.54, open_down=.42, lashes=.7, slant=.05, lips=.62, mouth_wide=.112, smile=.012, smirk=.030, nose_high=.66,
                      ears=(), brows=((.060, .590, .012), (.130, .612, .019), (.212, .604, .017), (.280, .566, .005)))
FELT = dict(FEELINGS, rest=dict(brow_add=((.020, .026, .020, .006), (-.010, -.008, -.004, 0))), shut=dict(shut=1.0), glad=dict(FEELINGS['glad'], mouth_wide=.150, smile=.060))
FRECKLES = ((.030, .318), (-.034, .326), (.088, .300), (.126, .318), (.108, .276), (.158, .290), (-.090, .302), (-.128, .318), (-.112, .278), (-.160, .292), (.066, .334), (-.070, .336), (.188, .314), (-.186, .318))


def freckles(face):
    return face.marks([[(x - .007, z, .004), (x, z + .002, .009), (x + .007, z, .004)] for x, z in FRECKLES], 'freckle', .004)


def ring(front, back, lean, lift, thick, flat=.52, turned=0, steps=36):
    """One turn of the cloth round her skull: so high in front and behind, higher on her left by `lean`, standing off by `lift`. It is a flat roll."""
    line = []
    for a in np.linspace(0, 360, steps + 1):
        r = math.radians(a)
        z = (front + back) / 2 + (front - back) / 2 * math.cos(r) + lean * math.sin(r)
        up = np.clip((z - MIDDLE[2]) / SKULL[2], -.95, .95)
        rest = math.sqrt(1 - up * up)
        p = MIDDLE + SKULL * vec(math.sin(r) * rest, -math.cos(r) * rest, up)
        d = unit((p - MIDDLE) / SKULL ** 2)
        line.append(p + d * lift)
    line = np.array(line)
    r = thick * (1 + .10 * np.sin(np.linspace(0, 2 * math.pi, steps + 1) * 3 + turned))
    return chain(line, r, .012, flat, [unit((line[i] + line[i + 1]) / 2 - MIDDLE) for i in range(steps)])


def wound():
    """Her head: hair at the brow, the cloth, and what comes out of it."""
    low, high = (-.72, -.72, .10), (.72, .86, 1.36)
    out = [('hair', surface(cap(((0, .84), (20, .81), (36, .72), (52, .56), (66, .44), (84, .38), (104, .32), (135, .22), (180, .17)), .030), low, high, .011, 'hair'))]
    under = cap(((0, .79), (30, .765), (60, .67), (90, .52), (120, .38), (150, .27), (180, .22)), .052)
    top = side(vec(0, .10, .985), vec(0, 0, -1))
    out.append(('cloth', surface(within(.03, under, side(vec(0, .09, 1.00), vec(0, 0, 1))), low, high, .011, 'cloth dark')))
    turns = ((.800, .27, .040, .046, .078, 'cloth'), (.850, .44, -.060, .058, .080, 'cloth2'), (.890, .62, .070, .050, .078, 'cloth'), (.915, .78, -.040, .034, .070, 'cloth2'))
    for i, (front, back, lean, lift, thick, matter) in enumerate(turns):
        out.append(('cloth', surface(ring(front, back, lean, lift, thick, turned=i * 1.7), low, high, .011, matter)))
    # Behind her left ear the end goes under the last turn and comes out again: a knot, and two short ends that lie close
    knot = on(140, 2, .105)
    out.append(('cloth', surface(both(.03, ball(knot, (.085, .075, .070)), ball(knot + vec(-.05, .03, .05), (.06, .05, .05))), low, high, .010, 'cloth2')))
    out.append(('ends', surface(lock([knot, knot + vec(.030, .050, -.110), knot + vec(.050, .050, -.230)], (.050, .078, .050), .32, 12, out=(0, 0, .4)), low, high, .010, 'cloth')))
    out.append(('ends', surface(lock([knot, knot + vec(-.050, .060, -.085), knot + vec(-.090, .070, -.165)], (.046, .066, .045), .32, 12, out=(0, 0, .4)), low, high, .010, 'cloth2')))
    # Copper, thick and as dry as straw: whatever is too long is pulled through on top and tied once
    top = vec(.03, .16, .985)
    out.append(('tuft', surface(limb(top + vec(0, 0, -.06), top + vec(0, .01, .07), .105, .085), low, high, .010, 'linen')))
    for i, (x, y, z, wide) in enumerate(((-.10, .02, .25, .085), (-.24, .10, .19, .090), (-.30, .24, .08, .085), (-.14, .30, .12, .085), (-.02, .16, .21, .080), (.10, .08, .17, .060), (-.20, -.07, .17, .060))):
        tip = top + vec(x, y, z)
        out.append(('tuft', surface(lock([top + vec(x * .15, y * .15, .03), top + vec(x * .62, y * .62, z * .95), tip + vec(x * .25, y * .25, -.05)], (.050, wide, .006), .62, 12, out=tuple(top)), low, high, .010, 'hair2' if i % 3 == 0 else 'hair')))
    # Over her brow it has come loose, as it does on everybody by noon
    for at, matter in (([on(-2, 34, .050), on(-13, 20, .085), on(-24, 9, .070)], 'hair2'), ([on(-10, 34, .050), on(-24, 20, .075), on(-34, 4, .060)], 'hair'), ([on(56, 26, .050), on(64, 2, .080), on(60, -28, .060)], 'hair'), ([on(-60, 24, .050), on(-68, 2, .080), on(-66, -20, .060)], 'hair')):
        out.append(('hair', surface(lock(at, (.030, .044, .004), .55, 12), low, high, .010, matter)))
    return out


def her_head(cut, w, p):
    size = w.b['head']
    face = Head(**dict(FACES['fenna'], **dict(FELT[p.get('feel', 'rest')], **p.get('face', {})), neck_form=w.neck_in_head()))
    head_on(cut, w, face, wound(), freckles(face))
    cut.face = w.head_at, w.head_ways, size
    cut.flush = 'head', 'skin', w.head_at, w.head_ways, size, FLUSH[:2]
    cut.shade = ('head', 'chest'), w.head_at, w.head_ways, size


def head_and_hat(cut, w, p, pose):
    her_head(cut, w, p)


def plaits(w, p):
    """The bone of her tuft. `swing`: how far its end goes up and to the back."""
    up, back = p.get('swing', (0, 0))
    way = unit(w.head_ways @ vec(.15 * back, back, 1 - abs(up) * .2))
    x = unit(np.cross(way, w.head_ways[:, 1]))
    return {'tuft': (w.on_head(.03, .16, .99), np.column_stack([x, np.cross(way, x), way]))}


def person(p):
    return Person(p, BUILD)


# ---- What she has on ----

def strip(a, b, ra, rb, turns, wide, back):
    """Linen wound round an arm or a leg from `a` down to `b`, each turn half over the one before it."""
    way = unit(b - a)
    x = unit(np.cross(way, back))
    y = np.cross(way, x)
    out = []
    n = 18 * turns
    for i in range(n + 1):
        t, r = i / n, math.radians(i * 20)
        out.append(a + (b - a) * t + (x * math.cos(r) + y * math.sin(r)) * (ra + (rb - ra) * t))
    return np.array(out), way


def build(pose='stand', **more):
    p, cut = dict(POSES[pose], **more), Cut(MATTERS)
    w = person(p)
    her_head(cut, w, p)
    spine, place, two = np.array(w.places), (lambda x, y, z: w.wear(vec(x, y, z))), (1, -1)
    arms, trunk = {s: w.arm(s) for s in two}, young.straight(w)
    bare = both(.20, trunk, w.neck_shape(), *[a[0] for a in arms.values()])
    put(cut, 'chest', within(.02, bare, side(w.on_head(0, .1, -.02), w.head_ways @ vec(0, 0, 1)), side(place(0, 0, 18.6), -w.ways(18.6)[:, 2])), spine[-12:], 2.4, 'skin', .09)
    # The jacket was her father's. It has been cut at the hem and nowhere else, so its shoulders hang over hers. It is laid over in front
    hips, up = place(0, 0, 11.6), w.ways(12.0)[:, 2]
    low = place(0, .05, 9.6)
    wide = []
    for s in two:
        a = w.arms[s]
        wide.append(limb(a['shoulder'], a['elbow'], .92, .84))
        wide.append(limb(a['elbow'], a['elbow'] + (a['wrist'] - a['elbow']) * .62, .84, .76))
    skirt = limb(place(0, .05, 14.0), low - up * 1.2, 1.62, 2.05)
    hem = side(low, -up)
    whole = both(.35, within(.06, both(.35, thicker(trunk, .42), skirt), hem), *wide)
    waist_at = place(0, 0, 14.6)
    middle = place(0, 0, 21.3)
    neck = lambda q: ((q - middle) @ w.ways(20.0)) @ vec(0, -.50, 1)
    inside = thicker(skirt, -.30)
    ends = np.vstack([spine, [w.arms[s][k] for s in two for k in ('shoulder', 'elbow', 'wrist')]])
    put(cut, 'jacket', without(.05, within(.06, whole, neck), lambda q: np.maximum(inside(q), (q - low) @ up - 1.0)), ends, 2.6, 'jacket', .09)
    # Laid over from her right shoulder to her left hip, and bound there, as the lower edges of the sleeves are
    edge = lambda q: ((q - place(0, 0, 16.4)) @ w.ways(16.4)) @ unit(vec(.80, 0, .60))
    ahead = lambda q: ((q - place(0, 0, 16.4)) @ w.ways(16.4))[:, 1] + .5
    put(cut, 'overlap', lambda q: np.max([thicker(whole, .08)(q), np.abs(edge(q)) - .20, ahead(q), neck(q), -((q - waist_at) @ up)], axis=0), ends, 2.6, 'jacket dark', .08)
    put(cut, 'collar', lambda q: np.maximum(thicker(whole, .09)(q), np.abs(neck(q) + .06) - .20), ends[-16:], 2.0, 'jacket dark', .08)
    for s in two:
        a = w.arms[s]
        way = unit(a['wrist'] - a['elbow'])
        end = a['elbow'] + (a['wrist'] - a['elbow']) * .30
        put(cut, f'cuff{s}', lambda q, way=way, end=end: np.maximum(thicker(whole, .10)(q), np.abs((q - end) @ way) - .20), [end], 1.7, 'jacket dark', .08)
    # Her mother has mended it, in the cloth that was there
    back = lambda q, x=-.62, z=16.9: (q - place(x, 0, z)) @ w.ways(z)
    square = lambda q, r: np.max([np.abs(back(q) @ unit(vec(1, 0, .18))) - r, np.abs(back(q) @ unit(vec(-.18, 0, 1))) - r * 1.1, .4 - back(q)[:, 1]], axis=0)
    put(cut, 'patch', lambda q: np.maximum(thicker(whole, .07)(q), square(q, .74)), [place(-.62, 1.2, 16.9)], 2.2, 'cloth2', .07)
    put(cut, 'stitches', lambda q: np.max([thicker(whole, .12)(q), np.abs(square(q, .62)) - .06, np.sin((back(q)[:, 0] + back(q)[:, 2]) * 11) * .1], axis=0), [place(-.62, 1.2, 16.9)], 2.2, 'linen', .05)
    put(cut, 'jacket hem', within(.05, without(.05, thicker(skirt, .10), inside), hem, side(low + up * .42, up)), [low, *[w.legs[s]['hip'] for s in two]], 3.0, 'jacket dark', .09)
    # Three turns of rope, and what she needs hangs on it
    cut.begin('rope')
    waist = place(0, .04, 14.3)
    ways = w.ways(14.3)
    for i in range(3):
        z = (i - 1) * .44
        line = [waist + ways @ vec(math.sin(a) * 1.92, -math.cos(a) * 1.80, z + .10 * math.sin(a + i * 2)) for a in np.linspace(0, 2 * math.pi, 41)]
        cut.tube(line, .235, lambda j: 'rope' if j % 3 else 'rope dark', 8)
    knot = waist + ways @ vec(.55, -1.95, 0)
    for end in ((.25, -.25, -1.15), (-.35, -.20, -.95)):
        cut.tube(between([knot, knot + ways @ (vec(*end) * .5 + vec(0, -.15, 0)), knot + ways @ vec(*end)], 8), (.20), lambda j: 'rope' if j % 3 else 'rope dark', 8)
    put(cut, 'knot', ball(knot, (.42, .34, .46)), [knot], .8, 'rope', .07)
    # Pebbles from the dry river, all of one size. She has tried the others
    bag = waist + ways @ vec(-2.15, -.55, -1.25)
    put(cut, 'pouch', without(.06, both(.25, ball(bag, (.80, .72, .95), ways), limb(bag + ways @ vec(0, 0, .5), bag + ways @ vec(.05, 0, .95), .55, .62)), ball(bag + ways @ vec(.02, 0, 1.15), (.48, .44, .5), ways)), [bag], 1.6, 'pouch', .07)
    put(cut, 'pebbles', both(.02, *[ball(bag + ways @ vec(x, y, .82), (.25, .24, .20), ways) for x, y in ((-.2, -.18), (.24, -.08), (0, .24))]), [bag + ways @ vec(0, 0, .8)], .8, 'pebble', .05)
    # And a cloth round her neck for the days when one does not see the next house: then it goes over her nose
    at = place(0, -.05, 20.9)
    way = w.ways(20.4)
    for i, (r, z, thick, matter) in enumerate(((1.02, -.10, .46, 'cloth'), (.90, .34, .40, 'cloth2'))):
        line = np.array([at + way @ vec(math.sin(a) * r, -math.cos(a) * r * 1.0 + .05, z - .42 * math.cos(a) + .1 * math.sin(a * 2 + i)) for a in np.linspace(0, 2 * math.pi, 25)])
        put(cut, 'scarf', chain(line, np.full(25, thick), .05, .72, [unit((line[j] + line[j + 1]) / 2 - at) for j in range(24)]), line, .9, matter, .08)
    for s in two:
        a = w.arms[s]
        put(cut, f'arm{s}', arms[s][1], [a['elbow'], a['wrist'], a['at']], 1.6, 'skin', .07)
        cut.begin(f'strips{s}')
        way = a['wrist'] - a['elbow']
        line, _ = strip(a['elbow'] + way * .36, a['elbow'] + way * .80, .74, .58, 4, .2, a['back'] if 'back' in a else vec(0, 1, 0))
        cut.tube(line, .20, 'linen', 8)
    boots(cut, w)
    settle(cut)
    return cut


def boots(cut, w):
    for s in (1, -1):
        shape, sole, top = w.boot(s, .06)
        l = w.legs[s]
        around = [l['ankle'], l['foot'], l['foot'] + l['way'] * w.b['foot'][0] * .75]
        put(cut, f'boot{s}', shape, around, 1.7, 'boots', .09)
        put(cut, f'sole{s}', sole, around[1:], 1.6, 'sole', .09)
        shin = l['ankle'] - l['knee']
        # Trousers as wide as they were woven, and below the knee they are tied to her legs
        bag = l['knee'] + shin * .10
        put(cut, f'leg{s}', both(.35, limb(l['hip'], l['knee'], 1.10, 1.02), ball(bag, (1.10, 1.14, .95)), limb(l['knee'], l['ankle'], .78, .62)), [l['hip'], l['knee'], l['ankle']], 1.5, 'trousers', .10)
        cut.begin(f'wound{s}')
        line, _ = strip(l['knee'] + shin * .34, l['knee'] + shin * .97, .86, .72, 7, .2, l['way'])
        cut.tube(line, .215, lambda j: 'linen' if j % 18 > 1 else 'linen dark', 8)
