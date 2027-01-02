"""Who Okka could be, the oldest at the camp: three in rough masses, in black from the game's camera, beside Gran and Taper. python okka_outlines.py OUT_FOLDER [door,post,bell]
Each cooks, sits at the fire, and has walked past Taper to look along the path. Nothing here goes into the game: it is where her body begins. Gran is bent, lopsided and bareheaded, so all three are
upright, even, and have a cloth round their heads or their own plait. What she has in her hands belongs to cooking."""
import math
import multiprocessing
import pathlib
import sys

import cv2
import numpy as np

import sculpt
from body import HERS, Person
from finished import Finished
from her_outlines import BACK, GREY, PLAIN, Rough, body, hand, line_up, locks, put, seen, stack, taper, written
from sculpt import ball, both, chain, limb, side, within
from ways import between, unit, vec

SEAT = 4.6  # how high the log at the fire is


def skirt(r, w, wide=1.0, low=.72, flare=.55, hem=None):
    """Cloth over both legs in any pose: round her thighs, across her lap, and down to `low` of her shins. `hem`: how wide and how deep it is there when she stands, then it is one bell from her waist down."""
    l, m = w.legs[1], w.legs[-1]
    if hem:
        hip, low_ways = w.places[0], w.ways(13.5)
        foot = (l['ankle'] + m['ankle']) / 2
        at = lambda z, k: np.append((hip + (foot - hip) * k)[:2], z)
        top = hip + low_ways @ vec(0, 0, 2.6)
        pelvis = w.b['pelvis']
        return r.rings((top, pelvis[0] * .95, pelvis[1] * 1.05), (hip + vec(0, 0, .4), pelvis[0] * 1.22, pelvis[1] * 1.28), (at(hip[2] * .62, .40), hem[0] * .90, hem[1] * .90), (at(2.1, .9), *hem), thick=.5)
    parts, points = [], []
    for a, b, much in ((l, l, 1.0), (m, m, 1.0), (l, m, .95)):
        mid = lambda k: (a[k] + b[k]) / 2
        end = mid('knee') + (mid('ankle') - mid('knee')) * low
        parts += [limb(mid('hip'), mid('knee'), 1.75 * wide * much, 1.55 * wide * much), limb(mid('knee'), end, 1.55 * wide * much, (1.55 + flare) * wide * much)]
        points += [mid('hip'), mid('knee'), end]
    r.lump(both(.9, *parts), points, 3.4, .25)


def trunk(r, w, wide, deep, belly=0.0):
    """Her jacket: a slab from one shoulder to the other one and down to her hips."""
    shoulders, chest, hips = (w.wear(vec(0, .1, 19.3)), w.ways(19.3)), (w.wear(vec(0, 0, 17.4)), w.ways(17.4)), (w.places[0] + w.ways(13.5) @ vec(0, 0, 1.0), w.ways(13.5))
    parts = [ball(shoulders[0], (wide, deep * .9, 1.7), shoulders[1]), ball(chest[0], (wide * .88, deep, 2.6), chest[1]), ball(hips[0] + hips[1] @ vec(0, -belly, 0), (wide * .74, deep + belly * .5, 2.5), hips[1])]
    r.lump(both(1.3, *parts), [shoulders[0], chest[0], hips[0]], wide + 1.5, .25)


def sleeves(r, w, thick=1.0):
    """Rolled up above her elbows, always."""
    for a in w.arms.values():
        u, e = a['shoulder'], a['elbow']
        r.lump(both(.2, limb(u, u + (e - u) * .80, 1.05 * thick, .98 * thick), limb(u + (e - u) * .74, u + (e - u) * .96, 1.20 * thick)), [u, e], 2, .2)


def forearms(r, w, thick=1.0):
    for a in w.arms.values():
        belly = a['elbow'] + (a['wrist'] - a['elbow']) * .34
        r.lump(both(.3, limb(a['elbow'], belly, .74 * thick, .90 * thick), limb(belly, a['wrist'], .90 * thick, .58 * thick)), [a['elbow'], a['wrist']], 2, .2)


def cloth_behind(r, w):
    """A square of linen over her hair, knotted in her neck. Its two ends and its corner hang on her back: that is what one sees of her when she turns away."""
    size, ways, h = w.b['head'], w.head_ways, w.on_head
    r.lump(both(.3, ball(h(0, .08, .60), vec(.455, .49, .435) * size, ways), ball(h(0, .44, .30), vec(.16, .13, .12) * size, ways)), [h(0, 0, .5)], 4.6, .2)
    locks(r, w, (((.05, .46, .28), (.20, .60, .20), (.34, .66, .02)), (.08, .10, .05)), (((-.05, .46, .28), (-.16, .62, .16), (-.26, .70, -.06)), (.08, .10, .05)))


def cloth_over(r, w, wide):
    """A large woollen cloth over her head and down to her elbows, crossed in front: no neck, one line from the top of her head to her arms."""
    size, ways, h = w.b['head'], w.head_ways, w.on_head
    r.lump(both(.3, ball(h(0, .10, .58), vec(.47, .48, .45) * size, ways), ball(h(0, .36, .22), vec(.30, .22, .30) * size, ways)), [h(0, 0, .5)], 4.8, .2)
    t = lambda x, y, z: w.wear(vec(x, y, z))
    r.rings((h(0, .16, .62), .47 * size, .40 * size), (h(0, .20, .15), .56 * size, .46 * size), (t(0, .3, 18.6), wide * 1.02, wide * .84), (t(0, .2, 15.6), wide * 1.22, wide * .98), (t(0, .1, 13.6), wide * 1.28, wide * 1.04), thick=.5)
    locks(r, w, (((0, .42, .10), (0, .62, -.35), (0, .66, -.95)), (.30, .26, .03)))


def crown(r, w):
    """Her own grey plait, wound once round her head."""
    a = np.linspace(0, 2 * math.pi, 19)
    line = [w.on_head(.27 * math.sin(t), .10 - .27 * math.cos(t), .98 + .05 * math.cos(t)) for t in a]
    r.lump(both(.1, *[ball(p, .13 * w.b['head']) for p in between(line, 40)]), line, 1.6, .18)
    locks(r, w, (((0, .05, .9), (0, .36, .7), (0, .42, .35)), (.2, .2, .1)))


def apron(r, w, full=0.0):
    """It hangs from her waist. `full`: gathered up in one hand, with beans in it."""
    if full:
        hip, a = w.places[0], w.arms[1]['at']
        low = hip + w.ways(13) @ vec(.5, -2.9, .4)
        r.lump(both(1.0, ball(low + vec(0, -.4, -.2), vec(2.7, 1.9, 1.7) * full), limb(low + vec(1.0, 0, .6), vec(*a), 1.2, .45)), [low, a], 3.4, .25)


def spoon(r, w, s, to):
    at = vec(*w.arms[s]['at'])
    way = unit(vec(*to) - at)
    r.lump(both(.15, limb(at - way * 2.2, vec(*to), .27, .24), ball(to, (.85, .85, .6))), [at, to], 3, .18)


# ---- Three answers: wide, long, round ----

HANGS = lambda s, x, z, y=-.3: hand((s * x, y, z), (s * .05, -.15, -1), (s * .5, .9, 0), (0, -1, 0))


def door(act):
    """The door: as wide as the door that she stands in. Everything hangs on her shoulders, and she has both feet on the ground. Her fists are on her hips when she waits for somebody."""
    b = dict(HERS, hips=9.3, neck=15.5, head=6.6, leg=(4.0, 3.9), arm=(3.7, 3.4), shoulder=4.35, ribs=(3.1, 1.9, 2.0), waist=(2.8, 1.9, 1.55), pelvis=(2.9, 1.95, 1.5), hip=(1.5, 1.6, 1.5), seat=1.25, bust=1.0, joint=1.9, neck_thick=.15, hand=1.55,
             upper=(1.1, .95), fore=(1.05, .68), deltoid=1.3, girdle=(1.1, 1.0), slope=(.80, .78, .66, .50))
    pot = hem = None
    if act == 'cooks':  # the other fist stays on her hip
        p = dict(hips=(0, .8, -.1), below=(0, 10, 0), above=(6, 16, 0), head=(-6, -14, 0), feet=((3.0, .4, 0), (-3.0, -.3, 0)), toes=((.45, -1, 0), (-.45, -1, 0)), fingers={1: 1.0, -1: 1.0},
                 left=hand((4.5, -.6, 8.9), (-.9, -.5, -.1), (1, .25, -.10), (0, .3, 1)), right=hand((-4.2, -6.6, 12.6), (.2, -1, -.1), (-1, .3, -.4), (.2, .1, 1)))
        pot, hem = (-1.6, -11.0, 9.0), (4.3, 3.3)
    elif act == 'sits':  # knees apart, forearms on them, the spoon still in her hand
        p = dict(hips=(0, 1.2, SEAT + 1.7 - 9.3), below=(0, 14, 0), above=(0, 24, 0), head=(0, -24, 0), feet=((4.3, -4.0, 0), (-4.3, -4.0, 0)), toes=((.5, -1, 0), (-.5, -1, 0)), knees=((.7, -.6, 1), (-.7, -.6, 1)), fingers={1: 1.0, -1: 1.0},
                 left=hand((4.0, -4.9, 8.2), (-.5, -.8, -.4), (1, .2, .0), (-1, .3, .3)), right=hand((-4.0, -4.9, 8.2), (.5, -.8, -.4), (-1, .2, .0), (1, .3, .3)))
    else:
        p = dict(hips=(0, 0, 0), below=(0, 0, 0), above=(0, 0, 0), head=(0, -8, 0), feet=((3.2, -.7, 0), (-3.0, .6, 0)), toes=((.45, -1, 0), (-.5, -1, 0)), fingers={1: 1.0, -1: 1.0},
                 left=hand((4.5, -.5, 8.5), (-.9, -.5, -.1), (1, .25, -.10), (0, .3, 1)), right=hand((-4.5, -.5, 8.5), (.9, -.5, -.1), (-1, .25, -.10), (0, .3, 1)))
        hem = (4.5, 3.4)
    w, r = Person(dict(PLAIN, **p), b), Rough()
    body(r, w, .8, (.37, .35), .09)
    trunk(r, w, 4.5, 2.1)
    skirt(r, w, 1.2, .74, .15, hem)
    sleeves(r, w, 1.35)
    forearms(r, w, 1.35)
    cloth_behind(r, w)
    if pot:
        spoon(r, w, -1, pot)
    return r, w


def post(act):
    """The post: long, straight and dry. She does not get round when she bends, she folds in her hips, like a table."""
    b = dict(HERS, hips=11.5, neck=18.6, head=6.4, leg=(5.05, 4.9), arm=(4.5, 4.3), shoulder=2.9, ribs=(1.8, 1.25, 1.9), waist=(1.5, 1.15, 1.5), pelvis=(1.85, 1.35, 1.5), hip=(1.05, 1.15, 1.45), seat=.85, bust=.6, joint=1.3, neck_thick=.11, hand=1.35,
             upper=(.74, .64), fore=(.78, .52), girdle=(.7, .6))
    pot = hem = None
    if act == 'cooks':  # one hand on her knee, back flat
        p = dict(hips=(0, 3.4, -.3), below=(0, 66, 0), above=(0, 76, 0), head=(0, -30, 0), feet=((2.0, .8, 0), (-2.0, .6, 0)), toes=((.3, -1, 0), (-.3, -1, 0)), fingers={1: .6, -1: 1.0},
                 left=hand((2.2, -1.0, 7.6), (-.1, -.7, -.7), (1, .2, .2), (1, 0, .2)), right=hand((-2.4, -8.6, 11.2), (.2, -1, -.2), (-1, .5, .3), (.2, .1, 1)))
        pot, hem = (-.8, -12.5, 7.4), (2.5, 2.4)
    elif act == 'sits':  # straight, one leg stretched out to the fire, both hands round the other knee
        p = dict(hips=(0, 1.4, SEAT + 1.3 - 11.5), below=(0, -6, 0), above=(0, 0, 0), head=(0, -6, 0), feet=((2.0, -9.4, 0), (-2.0, -3.4, 0)), toes=((.3, -1, .45), (-.3, -1, 0)), knees=((.2, -.3, 1), (-.15, -.5, 1)), fingers={1: .7, -1: .7},
                 left=hand((-.6, -5.9, 9.6), (-1, -.3, -.2), (1, .3, -.6), (0, -.4, 1)), right=hand((-3.2, -5.6, 9.8), (1, -.3, -.2), (-1, .3, -.6), (0, -.4, 1)))
    else:  # her arms hang, and she has come to her full height
        p = dict(hips=(-.3, -.1, .1), below=(0, -4, 1), above=(3, -4, -1), head=(4, -2, 0), feet=((1.3, -1.3, 0), (-1.3, 1.2, .3)), toes=((.15, -1, 0), (-.25, -1, -.2)), fingers={1: .35, -1: .5}, left=HANGS(1, 3.8, 9.9), right=HANGS(-1, 3.8, 9.9))
        hem = (2.7, 2.5)
    w, r = Person(dict(PLAIN, **p), b), Rough()
    body(r, w, .55, (.32, .37), .12)
    trunk(r, w, 2.9, 1.6)
    skirt(r, w, .88, .84, .0, hem)
    sleeves(r, w, .92)
    forearms(r, w, .95)
    crown(r, w)
    if pot:
        spoon(r, w, -1, pot)
    return r, w


def bell(act):
    """The bell: one line from the top of her head to the ground, round and heavy, and there is always something in her apron. When she sees the hat she lets go of it, and the beans fall out."""
    b = dict(HERS, hips=7.6, neck=12.9, head=6.9, leg=(3.2, 3.05), arm=(3.3, 3.0), shoulder=2.9, ribs=(2.4, 1.9, 1.8), waist=(2.7, 2.2, 1.6), pelvis=(3.0, 2.3, 1.6), hip=(1.8, 1.9, 1.55), seat=1.6, bust=1.35, joint=1.8, neck_thick=.13, hand=1.4,
             upper=(.95, .80), fore=(.95, .60), deltoid=1.0, girdle=(.8, .7), thigh=(1.6, 1.1), calf=1.1)
    pot, full, hem = None, 0, None
    if act == 'cooks':  # apron in one hand, she leans back against what is in it
        p = dict(hips=(.4, .2, 0), below=(0, -2, 2), above=(-6, 0, -3), head=(-10, -2, -6), feet=((2.6, -.2, 0), (-2.7, .1, 0)), toes=((.5, -1, 0), (-.5, -1, 0)), fingers={1: 1.0, -1: 1.0},
                 left=hand((3.6, -4.6, 9.4), (-.5, -.8, .1), (1, .5, -.1), (.1, .1, 1)), right=hand((-3.4, -6.4, 11.6), (.3, -1, -.1), (-1, .2, -.5), (.2, .1, 1)))
        pot, full, hem = (-1.4, -11, 8.4), 1.1, (6.0, 5.2)
    elif act == 'sits':  # both hands in her lap, which is full
        p = dict(hips=(0, 1.3, SEAT + 1.9 - 7.6), below=(0, 8, 0), above=(0, 20, 0), head=(8, -2, 6), feet=((2.4, -3.8, 0), (-2.4, -4.0, 0)), toes=((.2, -1, 0), (-.2, -1, 0)), knees=((.5, -.7, 1), (-.5, -.7, 1)), fingers={1: .6, -1: .6},
                 left=hand((1.8, -4.9, 8.3), (-.7, -.6, -.2), (1, .1, -.3), (.1, -.1, 1)), right=hand((-1.8, -5.1, 8.6), (.7, -.6, -.2), (-1, .1, -.3), (-.1, -.1, 1)))
        full = 1.0
    else:  # the apron is empty, and her arms hang
        p = dict(hips=(.2, -.2, 0), below=(0, 2, -2), above=(3, 4, 2), head=(-3, -8, 0), feet=((2.2, -1.6, 0), (-2.1, 1.2, 0)), toes=((.25, -1, 0), (-.35, -1, 0)), fingers={1: .6, -1: .5}, left=HANGS(1, 5.3, 7.9), right=HANGS(-1, 5.3, 7.9))
        hem = (6.0, 5.0)
    w, r = Person(dict(PLAIN, **p), b), Rough()
    body(r, w, .5, (.38, .34), .07)
    skirt(r, w, 1.36, .78, .35, hem)
    sleeves(r, w, 1.10)
    forearms(r, w, 1.15)
    cloth_over(r, w, 4.5)
    if full:
        apron(r, w, full)
    if pot:
        spoon(r, w, -1, pot)
    return r, w


def at_night(mesh):
    """She sits at the fire, and Gran stands on its other side. The ground has its light, and both are dark before it."""
    black, grey = scene('sits', mesh)
    picture, foot, left = seen([*black, put(gran(), -33, 0)], grey)
    stones = np.argwhere(np.abs(picture - GREY).max(axis=2) < .01)
    y, x = np.median(stones, axis=0)
    down, across = np.ogrid[:picture.shape[0], :picture.shape[1]]
    glow = np.exp(-np.hypot((down - y) * 1.2, across - x) / 75)[..., None]
    ground = vec(.07, .08, .13) + glow * vec(.85, .42, .16)
    return np.where(picture.mean(axis=2, keepdims=True) < .3, picture * .6, ground * np.where(np.abs(picture - GREY).max(axis=2, keepdims=True) < .1, .7, 1)), foot, left


WOMEN = dict(door=door, post=post, bell=bell)
ACTS = ('cooks', 'sits', 'looks')
GRAN = Finished('../living/her')


def gran(movement='stands', part=0.0):
    return GRAN.at(movement, part, list(GRAN.parts))


def one_of(name, movement='stands'):
    """Somebody of the camp, still in plain clay."""
    it = Finished(f'../living/{name}')
    return it.at(movement, 0, list(it.parts))


def hearth():
    """The pot on its hook between two forked sticks, and the stones below. As wide as the one in the camp."""
    r = Rough()
    stones = [ball((math.sin(a) * 5.4, math.cos(a) * 5.4, 1.1), (1.9, 1.7, 1.5)) for a in np.linspace(0, 2 * math.pi, 9)[:-1]]
    pot = (0, 0, 6.8)
    r.lump(both(.1, *stones, within(.15, ball(pot, (3.5, 3.5, 3.0)), side((0, 0, 8.6), (0, 0, 1))), limb((-7.5, 0, 0), (-7.5, 0, 14), .4), limb((7.5, 0, 0), (7.5, 0, 14), .4), limb((-8.5, 0, 14), (8.5, 0, 14), .4), limb((0, 0, 8), (0, 0, 14), .2)),
           [(-9, -7, 0), (9, 7, 15)], 1.5, .3)
    return r.mesh()


def log():
    r = Rough()
    r.lump(limb((-5, 2.0, SEAT - 2.3), (5, 2.0, SEAT - 2.3), 2.3), [(-5, 2, 0), (5, 2, 5)], 3, .3)
    return r.mesh()


def scene(act, mesh):
    """As the camera has it at the camp: the fire is beside her, and the path goes away from us."""
    beside = lambda m, more=0: put(m, turned=-90 + more)  # she has the fire at her right, in the picture at the left
    if act == 'cooks':
        return [put(mesh, 1.5, 3.5, -58)], [put(hearth(), -11.0, .5)]
    if act == 'sits':
        return [beside(mesh, 36)], [beside(log(), 36), put(hearth(), -17.0, -1.0)]
    return [put(mesh, turned=176), put(taper(hat=True), -17, -6, 20)], []


def shown(name):
    sculpt.ROUGH = 1.25
    made = {act: WOMEN[name](act)[0].mesh() for act in ACTS}
    large = [written(line_up([seen(*scene(act, made[act]), fine=15, over=2) for act in ACTS], 46), f'{name}, three times as large as in the game: cooks, sits at the fire, looks along the path', 34, .7)]
    true = [seen(*scene(act, made[act])) for act in ACTS]
    alone = [seen([put(made['looks'], turned=a)]) for a in (0, 90, 180)]
    tiny = [seen(*scene(act, made[act]), fine=2.4) for act in ACTS]
    print(name, round(float(made['looks'][0][:, 2].max()), 1), 'high', flush=True)
    return large, true, alone, tiny, at_night(made['sits'])


def main(folder, names):
    sculpt.ROUGH, folder = 1.25, pathlib.Path(folder)
    save = lambda name, p: cv2.imwrite(str(folder / name), np.round(np.clip(p[..., ::-1], 0, 1) * 255).astype(np.uint8), [cv2.IMWRITE_JPEG_QUALITY, 92])
    with multiprocessing.get_context('spawn').Pool(len(names)) as pool:
        found = dict(zip(names, pool.map(shown, names, chunksize=1)))
    for name in names:
        save(f'okka-{name}.jpg', found[name][0][0])
    others = [seen([gran('stands')]), seen([gran('stands'), put(taper(hat=True), 17, 0)]), *[seen([one_of(n)]) for n in ('tjark', 'jelle', 'fenna')]]
    rows = [written(line_up([*others, *[found[n][2][0] for n in names]], 22, 60), 'True size. Gran, Gran beside Taper, Tjark, Jelle, Fenna, and then Okka: ' + ', '.join(names))]
    for i, act in enumerate(('cooks', 'sits at the fire', 'has walked past Taper and looks along the path')):
        rows.append(written(line_up([found[n][1][i] for n in names], 40), f'True size, {act}: ' + ', '.join(names)))
    rows.append(written(line_up([found[n][4] for n in names], 16), 'At night. Gran at the left of the fire, and Okka at the right: ' + ', '.join(names)))
    rows.append(written(line_up([seen([gran()], fine=2.4)] + [t for n in names for t in found[n][3]], 26), 'Half as large, as in a small window. Gran first'))
    save('okka-all.jpg', stack(*rows))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2].split(',') if len(sys.argv) > 2 else list(WOMEN))
