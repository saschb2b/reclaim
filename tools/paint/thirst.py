"""python tools/paint/thirst.py OUT.png [moments]: how the gate that the thorn tree has grown shut opens, in five moments from the game's camera, and below that its roots from the ground and the tree from far away.

The wall is laid out of single blocks first, and then the roots look for their way down through its joints, as they do on a wall without mortar. They let go one after the other.
The six who sleep round it hear them crack and come. It is one idea, and no word below the pictures says how it ends. The wind blows to the right. Taper is 22 high.
"""
import concurrent.futures as cf
import sys

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter

import hand
from brush import Paper, letters, rgb
from gate import BED, FOAM, OLD, OLD2, bed, fall, pool, stone
from houses import NIGHT, TONE, WATER
from people import taper
from shape import Bodies, Seen
from trees import grow
from what_grows import BLADE, DEAD, LIVE, SILVER, STRAW, blades, blooms, clump, fray, v3

SOAKED = ((0x9A6A4C, 0x67432F, 0x2E1D1C), (0x87593F, 0x583828, 0x281A1B))
DRY = (DEAD, (0xD6CAB8, 0xA29588, 0x5C5257), (0xB9A898, 0x857870, 0x4A4149))
LEAF = ((0xCFE07A, 0x9CBB4E, 0x5C7F41),)
COURSE = (0, 9.5, 18, 26, 33)
TOP, TREE = 33, -5


def blocks(g):
    """Two wings of large stones, highest beside the gate: (x from, x to, z from, z to, how far it has been pushed out, how it is tipped)"""
    out = []
    for s in (-1, 1):
        for k, (z0, z1) in enumerate(zip(COURSE[:-1], COURSE[1:])):
            x, end = 12., (50, 47, 42, 33)[k]
            while x < end-3: w = min(g.uniform(9, 16), end-x); w = end-x if end-x-w < 5 else w; out.append((*sorted((s*x, s*(x+w))), z0, z1, max(g.normal(.2, 1.1), -1.), g.normal()*1.6*(k+1)/4)); x += w
    return out


def lay(b, B, g, m):
    for i, (x0, x1, z0, z1, push, tip) in enumerate(B):
        e = .35; w = m*.25*push; h = z1-z0; c = v3((x0+x1)/2+tip*.2, 0, z0); b.put(*c, roll=tip*(1+.25*m)); X = (x1-x0)/2-e; f, r = -6.-push*.9-w, 6.; t = lambda x, y, z: v3(x*(1-.03*z/h), y, z); name = f'q{i % 7}'; col = (OLD, OLD2, (0xDAD3C6, 0xA59C94, 0x5D5663))[i*5 % 3]
        F = [t(-X, f, .3), t(X, f, .3), t(X, f, h-.3), t(-X, f, h-.3)]; K = [t(-X, r, .3), t(X, r, .3), t(X, r, h-.3), t(-X, r, h-.3)]
        b.sheet(([F[3], F[2]], [F[0], F[1]]), col, col, flow=(1, 0, .1), group=name+'f'); b.sheet(([K[3], K[2]], [F[3], F[2]]), col, col, flow=(1, 0, 0), group=name+'t'); b.sheet(([F[3], K[3]], [F[0], K[0]]), col, col, flow=(0, 1, 0), group=name+'l'); b.sheet(([F[2], K[2]], [F[1], K[1]]), col, col, flow=(0, 1, 0), group=name+'r')
        for _ in range(3): b.dab(t(g.uniform(-.8, .8)*X, f-.4, g.uniform(.15, .9)*h), g.uniform(.7, 1.6), (0xC9A24A, 0xD8C27A, 0xDAD5CA)[int(g.integers(3))], v3(0, -1, 0), .5)
        b.back()
    for s in (-1, 1): b.sheet(([v3(s*13, -5., 31), v3(s*38, -5., 22)], [v3(s*13, -5., 0), v3(s*44, -5., 0)]), NIGHT, NIGHT, flow=(1, 0, 0), group='joint')      # what one sees between them


def paths(B, g):
    """Where the roots go. Each comes over the edge, runs along a joint, falls down the next one, and goes into the ground. Some thick ones go straight over the stones"""
    out = []; joints = [sorted({round(x, 1) for b in B if b[2] == z for x in b[:2]}) for z in COURSE[:-1]]
    def down(x, goal, r, k=3, thick=False, first=None):
        P = [(TREE+(x-TREE)*.18, -1.5, TOP+5.2, r*1.1), (TREE+(x-TREE)*.6, -5., TOP+2.1, r), (x, -7.4-r*.4, TOP-.6, r)] if first is None else [first]
        for j in range(k, -1, -1):
            top, low = COURSE[j+1], COURSE[j]; want = x+(goal-x)*(.5 if j else 1.); inner = abs(want) < 11.5; J = joints[j]; n = want+g.normal()*1.2 if thick or inner or not J else min(J, key=lambda q: abs(q-want)); q = r*(.6+.4*j/4); y = -7.-q*.75
            if not thick and abs(n-x) > 2: P.append((x+(n-x)*.35, y, top-.2, q)); P.append((x+(n-x)*.85, y, top-.6, q))
            P.append((n+g.normal()*.3, y-.2, (top+low)/2, q)); P.append((n+g.normal()*.4, y, low+.6, q*.95))
            if j and not thick and g.random() < .6: down(n, n+g.normal()*13, max(q*.5, .32), j-1, False, (n, y, low+1.5, q*.55))                    # a thinner one leaves it
            x = n
        a = g.normal()*4+(x-TREE)*.16; q = P[-1][3]; P[-1] = (*P[-1][:2], 1.2, q); l = g.uniform(.8, 1.5)*(1.25 if thick else 1); P += [(x+a*.3, -11, .7, q*.85), (x+a*.9, -11-7*l, .5, q*.65), (x+a*1.3+g.normal()*2, -11-14*l, .2, q*.42), (x+a*2+g.normal()*3, -11-20*l, -.4, q*.2)]; out.append(np.array(P))
        for s in (-1, 1) if thick else (): out.append(np.array([(x+a*.3, -11, .6, q*.5), (x+a*.6+s*3, -15, .5, q*.42), (x+a*.8+s*8, -15-5*l, .3, q*.3), (x+a+s*13, -15-9*l, -.4, q*.14)]))
    for x, goal, r in ((-19, -31, 2.5), (-13, -14, 2.9), (-6, -4, 1.9), (3, 6, 2.1), (9, 14, 2.8), (17, 27, 2.3)): down(x, goal, r, thick=True)
    for x, goal in ((-26, -42), (-22, -36), (-16, -22), (-10, -19), (-8, 1), (-3, -9), (0, 9), (5, -2), (7, 13), (13, 20), (16, 33), (22, 38), (25, 43), (1, 12)): down(x, goal, g.uniform(.75, 1.25))
    return out


def gates(P):
    """The ones that hold the slab, in the order in which they let go"""
    return sorted((i for i, p in enumerate(P) if abs(p[-4, 0]) < 19), key=lambda i: P[i][-4, 0])


def loose(p, side, much, g):
    """It has sprung off the wall, and its end curls up"""
    if p[0, 2] < TOP-1: return None                                                      # what only lay on the ground has slipped away with it
    x0, r = p[2, 0], p[:, 3].max(); n = 9; t = np.linspace(0, 1, n); a = np.radians(-80+t**1.4*(150+g.uniform(0, 80))*much); l = g.uniform(3.2, 4.6); X = x0+side*np.cumsum(np.maximum(np.cos(a), -.6)*l*.75+.8)*much; Z = TOP-1+np.cumsum(np.sin(a)*l); Y = -8.5-np.sin(t*np.pi*.8)*7*much
    return np.vstack([p[:2], np.c_[X, Y, np.maximum(Z, 1.), r*(1-.8*t)]])


def tree(b, x, y, z, g, size, m=0, flower=0):
    """One trunk that the west wind has bent, and every bough goes the way the wind goes. Read it from its outline first"""
    b.put(x, y, z, size=size); tips = []; bark = DEAD if m < 2 else (0xB79E8C, 0x826A60, 0x483B42); b.tube([(-.5, 0, -2), (-2.6, 0, 7), (-1.5, 0, 16), (5, 0, 23.5), (13, 0, 27)], (3.7, 2.7, 2.2, 1.6, .9), bark, n=18, flow=(0, 0, 1)); b.tube([(1.6, -2., 0), (-.8, -2.1, 8), (.2, -1.7, 16), (6, -1.2, 23.4)], (1.2, 1., .8, .4), LIVE, n=12, flow=(0, 0, 1))
    for p, l, yy, up in (((-.6, 0, 18), 13, -.3, .02), ((2, 0, 21), 18, .4, .10), ((5, 0, 23.5), 19, -.3, .12), ((9, 0, 25.6), 18, .3, .16), ((13, 0, 27), 15, 0, .12)): grow(b, p, (1, yy, up), l, 1.05, g, bark, bow=.8, rise=-.05, forks=4, depth=2, spread=.5, flat=.35, tips=tips, min_r=.12, crook=.22)
    fray(b, tips, g, 5, 6, SILVER, (1, 0, .02), .26, .32); q = [t[0] for t in tips]
    if m == 4 and not flower:
        for p in q[::2]: b.ball(p+[.8, 0, .4], (1.25, .8, .6), LEAF[0], group='leaf'); b.dab(p+[1.6, -.4, .9], .9, 0xD6E88A, None, .4)
    if flower:
        for j in range(0, len(q), 2): clump(b, q[j], 3.6, g, 4, .4, stream=1.2)
        blooms(b, [p+[1, 0, 1.6] for p in q], g, 200, 3, (0xFFFBF0, 0xF8E8E0, 0xFFFFFF), 1.35)
    b.back()


SHAPE = ((20, 12, 17), (24, 13, 15), (17, 13, 19), (22, 14, 16), (19, 12, 16), (21, 13, 18))
TURF = (0xD3B56C, 0xA0854E, 0x5C4B40)


def sleeper(b, x, y, i, g, yaw=0, up=0., drink=False):
    """up 0: a hill among others. 1: it has torn itself out. No legs: a torn rim that goes in waves, and where others have a face it is hollow"""
    l, w, h = SHAPE[i]; hump = (-.15, .2, 0, .3, -.3, .1)[i]*l; b.put(x, y, up*(3 if not drink else 1)-1.5*(1-up), yaw=yaw, roll=13 if drink else -4*up); name = f'turf{i}'
    b.ball((hump, 0, h*.42), (min(l*.72, l*.86-hump), w, h*.62), TURF, flow=(1, 0, .4), group=name); b.ball((-l*.42, 0, h*.26), (l*.62, w*.86, h*.42), TURF, flow=(1, 0, .4), group=name); b.ball((l*.34, 0, h*.36), (l*.5, w*.9, h*.52), TURF, flow=(1, 0, .4), group=name)
    if up:
        A = np.linspace(-np.pi, np.pi, 25); b.tube([(np.cos(a)*(l+.6), np.sin(a)*(w+.8), 2.4+1.5*np.sin(4*a+i*1.7)) for a in A], (1.05,), (0xE9CFA0, 0xB08E6C, 0x5D4A48), n=44, group='rim')
        c = v3(l*.86, 0, h*.42); o = .62 if drink else 1.; b.ball(c-[l*.08, 0, 0], (l*.22, w*.6*o, h*.36*o), (0x2B2129, 0x1D161D, 0x130F15), group='hollow'); b.tube([c+[l*.02-l*.1*abs(np.cos(a)), np.cos(a)*w*.64*o, np.sin(a)*h*.40*o] for a in np.linspace(-.4, np.pi+.4, 13)], (.9,), (0xEFD9AE, 0xBD9C78, 0x5D4A48), n=20, group='lip')
        for _ in range(9): a = g.uniform(2.2, 4.1); q = v3(np.cos(a)*(l+1), np.sin(a)*w, 2.4); b.hair([q, q+[-4-g.random()*4, 0, -1.6], q+[-8-g.random()*8, g.normal()*2, -2]], .5, 0x6A4C3C)
    for _ in range(150):
        u, t = g.uniform(-1, .75), g.uniform(-1, 1); z = h*(.99-.5*abs(u-hump/l)**1.8)*np.sqrt(max(1-t*t*.85, .05)); q = v3(u*l*.95, t*w*.95, z); s = g.uniform(3.5, 7.5); d = b.at[-1][0].T@v3(1, 0, 0); b.hair([q, q+d*s*.15+[0, 0, s*.5], q+d*s*.7+[0, 0, s*.7]], .5, STRAW[int(g.integers(4))] if g.random() < .75 else 0x8F7A46)
    b.back()


BEDS = ((-88, 8), (-70, -46), (-52, 44), (82, 26), (74, -52), (46, 52))                                                     # where they sleep
COME = ((-44, -26, -4), (-46, -62, 18), (-64, 8, -20), (80, -6, 200), (72, -52, 165), (2, -92, 62))                      # they come at her
DRINK = ((-31, -54, 3), (-23, -81, 10), (-33, -27, -2), (37, -43, 182), (43, -69, 178), (54, -94, 172))
STAND = ((40, -52, 192), (22, -17, 232), (30, -30, 200), (18, -40, 300), (27, -15, 255))


def scene(b, m, g, alone=False):
    B = blocks(np.random.default_rng(41)); P = paths(B, np.random.default_rng(7)); hold = gates(P); wet = m >= 3; n = lambda s: np.random.default_rng(900+s)
    pool(b, [(-30, 6), (30, 6), (34, 36), (-26, 40)], 9 if m >= 3 else 2, m >= 3, n(1)); lay(b, B, n(2), m); C = [(0, -2), (1, -24), (5, -44), (12, -66), (24, -96)]
    bed(b, C, (22, 19, 18, 19, 22), m == 4, n(3), drift=False)
    if m == 3: b.tube([(0, -7, 1), (1, -20, .8), (3, -32, .7), (5, -41, .4)], (5, 4, 3, 1.5), WATER, flow=(0, -1, 0), group='first')
    b.put(0, 0, 0, roll=(0, 0, .6, 1.4, -2.4)[m]); h = 6.4                                                                 # the lintel sags, the tree sits on it
    F = [v3(-23, -h, 26), v3(23, -h, 26), v3(22, -h, 33), v3(-22, -h, 33)]; K = [p+[0, 12.4, 0] for p in F]
    b.sheet(([F[3], F[2]], [F[0], F[1]]), OLD2, OLD2, flow=(1, 0, 0), group='lf'); b.sheet(([K[3], K[2]], [F[3], F[2]]), OLD2, OLD2, flow=(1, 0, 0), group='lt'); [b.sheet(([F[i], K[i]], [F[j], K[j]]), OLD2, OLD2, flow=(0, 1, 0), group='ls') for i, j in ((3, 0), (2, 1))]
    b.back(); b.sheet(([v3(-12, -1, 27), v3(12, -1, 27)], [v3(-12, -1, 0), v3(12, -1, 0)]), NIGHT, NIGHT, group='dark')
    tip = (0, 0, .4, 1.6, 0)[m]                                                                                            # the slab, in two halves
    for s in (-1, 1):
        if m < 4 or s > 0:
            a, lean = (s*.4*tip, -2.4*tip) if m < 4 else (8, -5); L = [v3(s*(.3+tip*.5)+(4 if m == 4 else 0), -4.6, 0), v3(s*11.6, -4.8+(2 if m == 4 else 0), 0)]; U = [p+v3(a, lean, 25.6) for p in L]; b.sheet((U, L), OLD, OLD, flow=(.12, 0, 1), group=f'slab{s}')
        elif s < 0: b.ball((-15, -17, .8), (9, 7, 2), OLD, rot=(24, 0, 6), flow=(1, .3, 0), group='slab-1'); b.ball((-6, -13, 1.2), (5, 4, 2.4), OLD, rot=(-20, 0, -8), group='slab-1')
    if m == 3: fall(b, (-1.6, -5), (1.8, -5), 17, .5, n(4), 7)
    if m == 4: fall(b, (-11, -4), (4, -4), 14, .6, n(4), 8)
    for i, (x, y, r) in enumerate(((-37, -14, 5), (-47, -11, 4), (44, -13, 5), (36, -18, 3.4), (-29, -21, 2.8))): b.ball((x, y, r*.4), (r*1.25, r, r*.8), (OLD, OLD2)[i % 2], rot=(i*37, 0, 14), group=f'fell{i % 2}')      # the wall under them has given way
    free = {0: 0, 1: 0, 2: 0, 3: int(len(hold)*.55), 4: len(hold)}[m]; e = n(5)
    for i, p in enumerate(P):
        side = -1 if p[-4, 0] < 0 else 1; go = i in hold and hold.index(i) < free; q = loose(p, side, 1. if m == 4 else .5+.5*(1-hold.index(i)/max(free, 1)), e) if go else p
        if q is None: continue
        near = abs(p[-4, 0]-14) < 13; col = DRY[i % 3] if m < 2 else SOAKED[i % 2]
        b.tube(q[:, :3], q[:, 3], col, n=max(int(len(q)*3.2), 16), group=f'root{i % 3}')
        if m == 1 and near:                                                                                               # the pale ash lies on them
            for t in np.linspace(.35, .98, 26): k = t*(len(q)-1); j = int(k); a = q[j]*(1-k+j)+q[min(j+1, len(q)-1)]*(k-j); b.dab(a[:3]+[e.normal()*.4, -a[3]*.6, a[3]*.7], e.uniform(.8, 1.9), (0xFBF7EE, 0xEDE6DA)[int(e.integers(2))], None, .3)
        if m == 2 and q[0, 3] > 1.6:                                                                                      # and one hears them: splinters fly
            for t in (.45, .62, .8):
                a = q[int(t*(len(q)-1)), :3]
                for u in e.uniform(0, 2*np.pi, 5): d = v3(np.cos(u), -.5, np.sin(u)); b.pen([a+d*2.6-[0, 1, 0], a+d*(4.6+e.random()*2.4)-[0, 1, 0]], .6, 0xFFF3D8)
        if m == 4 and go:
            a = q[-1, :3]; blades(b, a, e, 4, 4, BLADE, (.6, .6), .5, .5); b.ball(a+[0, 0, 1], (1.7, 1.1, .8), LEAF[0], group='leaf'); b.dab(a+[1, 0, 1.8], 1.2, 0xD6E88A, None, .4)
    tree(b, TREE, 0, TOP+1.5, n(6), 1.28, m)
    if m == 4: [blades(b, (*q, 0), e, 9, 4.5, BLADE, (3, 1.6), .6, .5) for q in ((-13, -24), (13, -30), (-7, -52), (17, -50), (0, -74))]
    if alone: return
    if m < 3: [sleeper(b, x, y, i, n(20+i), yaw=(12, -20, 8, -10, 22, 5)[i], up=0 if m < 2 or i not in (1, 3) else .8) for i, (x, y) in enumerate(BEDS)]
    else:
        for i, (x, y, yaw) in enumerate(COME if m == 3 else DRINK): sleeper(b, x, y, i, n(20+i), yaw, 1., m == 4)
        for i, (x, y) in enumerate(BEDS): b.ball((x, y, -.2), (SHAPE[i][0]*.95, SHAPE[i][1]*.95, .5), (0x9A7A58, 0x7A5E49, 0x544039), flow=(1, .1, 0), group='torn')                  # an empty place, torn and dark
        for (x0, y0), (x1, y1, a) in zip(BEDS, COME if m == 3 else DRINK):                                                       # and one sees which way they ran
            for u in (-7, -2, 4, 8): f = e.uniform(.0, .2); q = v3(x0, y0+u, .4); d = v3(x1, y1+u, .4)-q; b.pen([q+d*f, q+d*(f+.25)+[0, e.normal(), 0], q+d*(f+.55)], .8, 0x8A6A4E)
            if m == 4: c = v3(x1+22*np.cos(np.radians(a)), y1+22*np.sin(np.radians(a)), .7); [b.pen([c+[np.cos(t)*r, np.sin(t)*r*.8, 0] for t in np.linspace(0, 6, 12)], .55, FOAM[0]) for r in (6, 9.5)]
    x, y, looks = STAND[m]; H = v3(12.5, -12.5, 17) if m == 1 else None; taper(b, x, y, looks=looks, arm=None if H is None else tuple(H))
    if m == 1:
        for _ in range(46): t = e.random(); b.dab(H+[e.normal()*(.4+t)+t*2.2, e.normal()*.4+t*3, -1.2-t*13], e.uniform(.7, 1.5), 0xFBF7EE, None, .8)
        blobs = [H+[e.normal()*3+1, e.normal()*1.4+2, -15.6] for _ in range(30)]; [b.dab(q, e.uniform(1, 2.2), 0xF1EADF, None, .3) for q in blobs]


W, H, K, UP = 1500, 1260, 7.6, 1.5


def moment(m):
    if isinstance(m, tuple): return afar(m)
    b = Bodies(); b.deep = 2.4; wet = m == 4
    if m == 'side': scene(b, 0, None, True); taper(b, 36, -30, looks=215); w, h, k, at, pitch = 1700, 900, 12.4, (.5, .83), 12
    else: scene(b, m, None); w, h, k, at, pitch = W, H, K, (.5, .47), 56
    p = Paper(w, h, TONE, 70+(9 if m == 'side' else m)); v = Seen(b, (w, h), k, at, pitch, far=150 if m == 'side' else 82, near=130, light=(-.5, -.5, .72)); s = hand.shorn(v, hand.grass(v, p.rng, 420, tall=6, near=110, far=80, wide=110, where=lambda x, y: .9 if np.sin(x*.06+y*.08) > 0 else .15))
    hand.gouache(p, v, stalks=s, sky=0xB9C6C4 if m == 'side' else None); r = np.clip(p.im/p.bare, 0, 1.16); yy, xx = np.mgrid[0:h, 0:w]; q = np.clip(np.minimum.reduce([xx, yy, w-1-xx, h-1-yy])/50, 0, 1); r = 1+(r-1)*(q*q*(3-2*q))[..., None]; f = 1 if m == 'side' else UP
    return np.asarray(Image.fromarray((r*200).clip(0, 255).astype(np.uint8)).resize((int(w/f), int(h/f)), Image.LANCZOS)).astype(np.float32)/200


def afar(m):
    """The wall and the tree against the sky, in one tone. ('far', what it is like, how many points for one unit)"""
    _, bloom, k = m; b = Bodies(); g = np.random.default_rng(906); B = blocks(np.random.default_rng(41)); lay(b, B, np.random.default_rng(2), 0); b.ball((0, 0, 0), (60, 6, 32), OLD); stone(b, 66, 4, g, 26); tree(b, TREE, 0, TOP+1.5, g, 1.28, 4 if bloom else 0, bloom)
    for x, y, w, h in ((-120, 30, 34, 17), (-84, 20, 24, 13), (104, 30, 36, 18), (150, 30, 26, 14)): b.ball((x, y, 0), (w, 14, h), OLD)
    w, h = int(400*k), int(130*k); v = Seen(b, (w, h), k, (.46, .88), 3, far=400, near=0); im = np.ones((h, w, 3), np.float32); ink = rgb(0x4E4652)/rgb(TONE); f = gaussian_filter((v.what > 0).astype(np.float32), .5); f[int(h*.88):] = 0; from_ = Image.new('L', (w*3, h*3)); d = ImageDraw.Draw(from_)
    for q, wd, _ in b.hairs: d.line([tuple(np.array(v.on(a)[:2])*3) for a in q], fill=255, width=max(int(wd*k*2.6), 2))
    f = np.maximum(f, np.asarray(from_.resize((w, h), Image.LANCZOS)).astype(np.float32)/255); im = im*(1-f[..., None])+ink*f[..., None]; im[int(h*.88):int(h*.88)+max(int(k), 1)] = ink
    if bloom:
        for i, s in enumerate(b.stuff):
            if s[1] == 'leaf': q = (v.what == i+1)[..., None]; im = np.where(q, rgb(0x8E9C62)/rgb(TONE), im)
        o = Image.fromarray((im.clip(0, 1.2)*200).astype(np.uint8)); d = ImageDraw.Draw(o)
        for p, wd, *_ in b.dabs[-200:]: x, y = v.on(p)[:2]; r = wd*k*.75; d.ellipse((x-r, y-r, x+r, y+r), fill=(212, 214, 218))
        im = np.asarray(o).astype(np.float32)/200
    return im


SAY = ('dry, and shut', 'the ash', 'it cracks', 'they let go', 'water')


if __name__ == '__main__':
    pick = [int(a)-1 for a in sys.argv[2:]] or list(range(5)); all_ = len(pick) == 5; todo = pick+(['side', ('far', 0, 2.1), ('far', 1, 2.1), ('far', 0, .62), ('far', 1, .62)] if all_ else [])
    with cf.ProcessPoolExecutor(2) as ex: R = list(ex.map(moment, todo))
    w, h = R[0].shape[1], R[0].shape[0]; page = Paper(60+len(pick)*(w+10), 200+h+90+(1010 if all_ else 0), TONE, 9); words = [(60, 74, 'Grown shut', 78, True), (62, 142, 'The gate at the spring, from above as the game sees it, and below that its roots from the ground.', 36, False)]
    def put(r, x, y): page.im[y:y+r.shape[0], x:x+r.shape[1]] *= r
    for i, m in enumerate(pick): x = 40+i*(w+10); put(R[i], x, 185); words += [(x+30, 185+h+30, str(m+1), 84, True), (x+92, 185+h+36, SAY[m], 48, True)]
    if all_:
        y = 185+h+100; put(R[5], 40, y); X = 1900
        for j, (a, c) in enumerate(((R[6], R[8]), (R[7], R[9]))): x = X+j*1180; put(a, x, y+230); put(c, x+250, y+620); words.append((x+20, y+190, ('the same tree from far away', 'and in flower')[j], 48, True))
    im = Image.fromarray((np.clip(page.im, 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im)
    for x, y, t, s, head in words: d.text((x, y), t, font=letters(s, head), fill=(46, 38, 32), anchor='lm')
    im.save(sys.argv[1]); print(im.size)
