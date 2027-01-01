"""Gran on her bench and Taper at six, in clay, before either of them is built. python bench_clay.py OUT.png gran|taper|both [large]
What the game needs from the two of them is in docs/research/creeping.md. Nothing here goes into the game."""
import math
import sys
from multiprocessing import Pool

import cv2
import numpy as np

import her
import her_moves
import sculpt
from cut import Cut
from her import STANDS
from her_outlines import BACK, Rough, body, hat_on, line_up, stack
from her_show import clay, joined
from body import HERS, Person
from sculpt import ball, both, chain, limb, side, within
from ways import between, unit, vec

OUT, IN = 40, 8  # how far her right boot turns out, and her left one
TOES = (.14, -1, 0), (-.84, -1, 0)

STANDS = dict(STANDS, tucked=.46)
SITS = dict(STANDS, sits=1, hips=(0, .9, -3.75), below=(0, -8, 0), above=(2, 30, -3), head=(-2, -12, 5), neck=(0, -1.35, -.4), feet=((1.9, -5.3, 0), (-2.4, -4.6, 0)), toes=TOES, knees=((.10, -1, .5), (-.30, -1, .5)),
            left=((2.6, -4.6, 8.6), (.75, -.6, .05), (-.15, -.75, -.10), (.95, .45, .05)), right=((-1.9, -4.4, 8.3), (.7, -.7, 0), (-.1, -.35, -1), (-.8, .8, 0)), loose=dict(right=0), fingers={1: 1.0, -1: .30}, blow=.55)
# From behind one sees a hat and a back. So the hat does it: it goes to the side of the sound and one edge of it goes up
HEARS = dict(SITS, above=(-10, 26, 7), head=(-34, -20, 20))
TREE = dict(STANDS, below=(0, -6, 0), above=(0, 16, 0), head=(0, -34, 0), blow=.6)
POSES = {
    'asleep': SITS,
    'hears': HEARS,
    # The hat is up on one finger, and she watches Taper run: her face is where the gate is
    'finger': dict(SITS, below=(-10, -8, 0), above=(-52, 14, 4), head=(-62, -36, 4), right=((-6.0, .2, 19.6), (.2, -.2, 1), (.3, -.9, .2), (-.8, .3, -.6)), fingers={1: 1.0, -1: .7}),
    # On her left leg: the foot that turns out is up, and it sticks out below the hem
    'tree left': dict(TREE, hips=(1.5, 0, .05), below=(0, -6, 6), above=(0, 14, -12), feet=((1.75, 0, 0), (-5.6, -1.0, 4.3)), toes=((.14, -1, 0), (-1, -.30, .10)), knees=((.05, -1, 0), (-.8, -1, .3)),
                      right=((-7.4, -1.6, 18.2), (-.62, -.2, .75), (0, -.6, .4), (-.5, .4, -1)), left=((4.9, -4.2, 11.4), *STANDS['left'][1:]), fingers={1: 1.0, -1: 1.0}, loose=dict(right=0), stick=1),
    # On her right leg: the wrap hangs on the side that has nothing to stand on, so she tips, and the branch hangs
    'tree right': dict(TREE, hips=(-1.6, 0, 0), below=(0, -8, -8), above=(0, 30, 16), head=(10, -46, -8), feet=((3.8, -5.6, 4.0), (-1.7, 0, 0)), toes=((.35, -1, .45), (-.84, -1, 0)), knees=((.4, -1, .4), (-.35, -1, 0)),
                       right=((-7.6, -2.6, 12.0), (-.90, -.25, -.30), (0, -.6, .4), (-.5, .4, -1)), left=((5.6, -4.0, 12.6), *STANDS['left'][1:]), fingers={1: 1.0, -1: 1.0}, loose=dict(right=0), stick=1),
    # Her foot, standing and in a step
    'stands': dict(STANDS, toes=TOES, feet=((1.75, .2, 0), (-2.1, -1.3, 0))),
    'steps': dict(her_moves.walks(.52), toes=TOES, tucked=.46),
}


def bench():
    r = Rough()
    r.lump(both(.05, sculpt.block((0, 1.2, 4.0), (10, 2.6, .5), edge=.2), sculpt.block((-7.6, 1.2, 1.8), (.7, 2.2, 1.8), edge=.2), sculpt.block((7.6, 1.2, 1.8), (.7, 2.2, 1.8), edge=.2)), [(-10, -1.4, 0), (10, 3.8, 4.5)], .8, .25)
    return r.mesh()


def gran(name):
    p = POSES[name]
    if name == 'finger':  # The finger is where the brim is, in the middle over her face
        at = her.person(p).on_head(-.10, -.92, .86)
        p = dict(p, right=(tuple(at + vec(0, 0, -.9)), *p['right'][1:]))
    her.POSES['now'] = p
    cut, w = her.build('now', feel='shut' if name in ('asleep', 'hears') else 'rest'), her.person(p)
    others = []
    if 'sits' in p:
        others.append(bench())
        low = name != 'finger'
        others.append(hat_on(w, ('hat',), 46 if low else 4, -.10 if low else .06))
    if 'stick' in p:
        a, r = w.arms[-1], Rough()
        g = unit(a['grip']) * (1 if a['grip'][0] < 0 else -1)
        r.lump(limb(a['at'] - g * 1.6, a['at'] + g * 9.5, .34, .24), [a['at'] - g * 1.6, a['at'] + g * 9.5], 1, .2)
        others.append(r.mesh())
    return joined(cut, others)


# Six years old: her head has nearly grown up and the rest has not. A small grown-up is what others have complained about
SIX = dict(HERS, hips=5.5, neck=9.3, head=6.5, joint=.95, leg=(2.05, 1.95), arm=(2.05, 1.85), shoulder=1.70, thigh=(.92, .70), calf=.70, ankle=.52, upper=(.52, .44), fore=(.50, .38), hand=.92, deltoid=.56,
           pelvis=(1.35, 1.12, 1.05), hip=(.80, .95, 1.0), seat=.75, waist=(1.20, 1.02, .95), ribs=(1.28, 1.02, 1.20), bust=0.0, girdle=(.46, .42), slope=(.34, .34, .28, .24), neck_thick=.080, foot=(2.9, .92))
PLAIN = dict(hips=(0, 0, 0), below=(0, 0, 0), above=(0, 0, 0), head=(0, -20, 0), neck=(0, -.35, .1), loose={}, fingers={1: .1, -1: .1})
arm = lambda s, x, y, z, grip=(0, -1, 0), out=(0, .2, 1): ((s * x, y, z), grip, (s * out[0], out[1], out[2]), (s, .6, -.3))


def pair(p, left, right):
    return dict(p, left=left, right=right)


# Three ways to creep, each with a foot in the air and with that foot down. She learns nothing from anybody: she does what a child of six takes for quiet
CREEPS = {
    # Low, bent over, both hands ahead: as in every old cartoon
    'low up': pair(dict(PLAIN, hips=(.3, .5, -.9), below=(0, 26, 0), above=(0, 46, 0), head=(0, -74, 0), feet=((.8, .3, .5), (-1.1, -2.0, 2.3)), toes=((.1, -1, -.7), (-.1, -1, -.5)), knees=((.2, -1, 0), (-.3, -1, .4))), arm(1, 1.9, -5.0, 7.2, (0, -.3, 1), (0, 1, 0)), arm(-1, 2.2, -4.4, 8.4, (0, -.3, 1), (0, 1, 0))),
    'low down': pair(dict(PLAIN, hips=(0, .2, -1.2), below=(0, 26, 0), above=(6, 46, 0), head=(-4, -74, 0), feet=((.9, 2.4, .7), (-1.0, -2.3, .1)), toes=((.1, -1, -.9), (-.1, -1, -.2)), knees=((.2, -1, 0), (-.3, -1, .2))), arm(1, 2.0, -4.8, 7.8, (0, -.3, 1), (0, 1, 0)), arm(-1, 2.1, -4.6, 7.2, (0, -.3, 1), (0, 1, 0))),
    # Leaning back, the knee high, the toes first: she reaches out for the next place with her foot
    'high up': pair(dict(PLAIN, hips=(.5, 1.0, .1), below=(0, -12, 4), above=(0, -16, -6), head=(0, -18, 4), feet=((.6, .7, .5), (-1.3, -3.4, 3.4)), toes=((.1, -1, -.6), (-.1, -1, -.3)), knees=((.1, -1, 0), (-.3, -1, .8))), arm(1, 4.6, 1.0, 9.6, (.3, -1, .3), (0, .2, -1)), arm(-1, 4.8, .4, 8.4, (.3, -1, .3), (0, .2, -1))),
    'high down': pair(dict(PLAIN, hips=(0, .7, -.5), below=(0, -8, 0), above=(8, -10, 0), head=(-8, -20, 0), feet=((.9, 2.2, .6), (-1.0, -2.8, .2)), toes=((.1, -1, -.8), (-.1, -1, -.7)), knees=((.1, -1, 0), (-.2, -1, .2))), arm(1, 4.4, .2, 7.6, (.3, -1, .3), (0, .2, -1)), arm(-1, 4.6, 1.4, 9.2, (.3, -1, .3), (0, .2, -1))),
    # Straight as a post on the tips of her toes, shoulders at her ears, arms stiff and away from her: who touches nothing makes no noise
    'stiff up': pair(dict(PLAIN, hips=(.6, 0, .75), below=(0, 0, 6), above=(0, 6, -14), head=(0, -36, 10), shrug={1: (16, 0), -1: (16, 0)}, feet=((.75, 0, 1.0), (-1.4, -1.4, 2.9)), toes=((.2, -1, -1.3), (-.3, -1, -.9)), knees=((.1, -1, 0), (-.5, -1, .5))), arm(1, 4.3, .9, 5.6, (.5, -1, .1), (.2, .1, -1)), arm(-1, 4.7, .6, 7.6, (.5, -1, .1), (.2, .1, -1))),
    'stiff down': pair(dict(PLAIN, hips=(0, 0, .55), below=(0, 0, 0), above=(-6, 6, 8), head=(6, -36, -8), shrug={1: (16, 0), -1: (16, 0)}, feet=((.9, 1.2, 1.0), (-.9, -1.4, .9)), toes=((.2, -1, -1.3), (-.2, -1, -1.2)), knees=((.1, -1, 0), (-.1, -1, 0))), arm(1, 4.6, .6, 7.4, (.5, -1, .1), (.2, .1, -1)), arm(-1, 4.3, .9, 5.8, (.5, -1, .1), (.2, .1, -1)))}


def child(name):
    p, r = CREEPS[name], Rough()
    w = Person(p, SIX)
    body(r, w, .16, (.38, .37), .05)
    # A smock that somebody has cut off at the hem, wide enough for two more years
    t, hip, low = (lambda *q: w.wear(vec(*q))), w.places[0], w.ways(14.0)
    rings = [[t(math.sin(a) * x, .1 - math.cos(a) * y, z) for a in np.linspace(0, 2 * math.pi, 17)[:-1]] for x, y, z in ((1.50, 1.45, 20.6), (2.05, 2.05, 18.8), (2.10, 2.00, 16.4))]
    rings += [[hip + low @ vec(math.sin(a) * x, -math.cos(a) * y, z) for a in np.linspace(0, 2 * math.pi, 17)[:-1]] for x, y, z in ((2.15, 1.95, .2), (2.75, 2.55, -2.0))]
    r.cloth(rings, .3, True)
    # Her own hair, already: the long lock over one eye, and the plait bound like a wick, but it is a finger long and sticks out
    h, size = w.on_head, w.b['head']
    lock_ = lambda line, thick: chain(between([h(*q) for q in line], 12), np.interp(np.linspace(0, 1, 12), np.linspace(0, 1, len(thick)), thick) * size, .04)
    cap = within(.05, ball(h(0, .07, .60), vec(.47, .49, .43) * size, w.head_ways), side(h(0, -.24, .56), w.head_ways @ unit(vec(0, -1, -.75))))
    front = [lock_(((.04, -.06, .97), (-.18, -.25, .86), (-.35, -.33, .60), (-.36, -.30, .26)), (.03, .07, .10, .02)), lock_(((.04, -.06, .97), (.22, -.20, .85), (.39, -.14, .62), (.43, -.04, .36)), (.03, .06, .08, .02))]
    nape = [lock_(((x, .34, .50), (x * 1.25, .44, .28), (x * 1.5, .46, .10)), (.14, .12, .02)) for x in (-.30, 0, .30)]
    r.lump(both(.05, cap, *front, *nape), [h(0, 0, .55), h(0, 0, .1)], 4.2, .16)
    r.lump(both(.06, lock_(((0, .46, .62), (.04, .66, .66), (.10, .86, .62)), (.13, .12, .10)), lock_(((.10, .84, .62), (.13, .98, .64), (.20, 1.12, .74)), (.05, .13, .02))), [h(0, .6, .6), h(.2, 1.1, .7)], 1.6, .12)
    return r


def scene(_):
    """Both of them as one sees them in the yard: Gran from behind, asleep and then with an ear for Taper, and Taper on her way"""
    rows = []
    for name, creeps, far in (('asleep', 'high up', 19), ('hears', 'high down', 14)):
        cut = gran(name)
        places, triangles = child(creeps).mesh()
        joined(cut, [(places + vec(-3, far, 0), triangles)])
        rows += [clay(cut, a, 11) for a in (180, 130)] + [clay(cut, a, 5, over=4) for a in (180, 130)]
    return stack(line_up(rows[:4], 16), line_up(rows[4:], 16))


def shown(job):
    who, name, large = job
    if not large:
        sculpt.ROUGH = 1.9
    cut = gran(name) if who == 'gran' else child(name).cut
    near = [clay(cut, a, 12) for a in (0, 180, 90, -90)]
    small = [clay(cut, a, 5, over=4) for a in (0, 180, 90, -90)]
    return line_up(near + small, 14)


def main(out, *words):
    """`words`: names of poses, or gran, or taper"""
    jobs = [('gran', name, 'large' in words) for name in POSES if name in words or 'gran' in words] + [('taper', name, 'large' in words) for name in CREEPS if name in words or 'taper' in words]
    with Pool(2) as pool:
        p = scene(0) if 'scene' in words else stack(*pool.map(shown, jobs, 1))
    cv2.imwrite(out, np.round(np.clip(p[..., ::-1], 0, 1) * 255).astype(np.uint8))
    print(p.shape)


if __name__ == '__main__':
    main(*sys.argv[1:])
