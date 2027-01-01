"""python tools/paint/gate.py OUT.png [numbers]: eight ways in which the old gate at the spring could be shut, and how each of them opens.

It stands where the ashes go: a stone, a thorn tree, and the water comes out below. It is older than every house, and nobody who lives there knows how it works. Each is painted three times:
from the ground with its outline from far away above it, from the game's camera with Taper, and from there again after the water. The wind blows to the right. Taper is 22 high.
"""
import concurrent.futures as cf
import sys

import numpy as np

from houses import NIGHT, PATHWAY, ROPE, TONE, WATER, WOOD, paint, row, way
from shape import Bodies
from trees import grow
from what_grows import BLADE, DEAD, LIVE, SAND, SILVER, STRAW, blades, blooms, clump, fray, roots, twigs, v3

OLD = (0xD0CBC0, 0x99948F, 0x55505F)             # large stones, colder and darker than the walls of the houses
OLD2 = (0xBDB8B0, 0x858088, 0x4A4657)
RUST = (0xC9A24A, 0xB98A3E, 0xD8C27A, 0x8E9A72)  # what grows on a stone in two hundred years
BOARD = ((0xB3A490, 0x84766C, 0x4A424A), (0x9E9080, 0x72665F, 0x3F3841), (0xC2B29A, 0x928374, 0x524850))      # wood that is as grey as the stone
BED = (0xB08E62, 0x8E6E50, 0x5B4742)
FOAM = (0xF4F4EA, 0xD6EAE8, 0xB4D8DC)


def slab(b, p, size, lean=(0, 0), yaw=0., taper=.86, col=OLD, g=None, name='s', lichen=14, flow=(0, 0, 1)):
    """One large stone with flat sides. p: the middle of its foot. size: wide, deep, high. lean: how far its top has gone. No two corners are at the same height"""
    g = g or np.random.default_rng(3); w, d, h = np.array(size, float)/2*(1, 1, 2); a = np.radians(yaw); X, Y = v3(np.cos(a), np.sin(a), 0), v3(-np.sin(a), np.cos(a), 0); p = v3(*p); C = ((-1, -1), (1, -1), (1, 1), (-1, 1))
    lo = [p+X*x*w+Y*y*d for x, y in C]; hi = [p+X*(x*w*taper+lean[0])+Y*(y*d*taper+lean[1])+[0, 0, h*(1+g.uniform(-.05, .05))] for x, y in C]
    for i in range(4): j = (i+1) % 4; b.sheet(([hi[i], hi[j]], [lo[i], lo[j]]), col, col, flow=flow, group=f'{name}{i}')
    b.sheet(([hi[3], hi[2]], [hi[0], hi[1]]), col, col, flow=tuple(X), group=f'{name}top')
    for _ in range(lichen): u, t = g.uniform(-.85, .85), g.uniform(.25, .97); q = (lo[0]+lo[1])/2*(1-t)+(hi[0]+hi[1])/2*t+X*u*w*(1-(1-taper)*t)-Y*.4; b.dab(q, g.uniform(.7, 1.7), RUST[int(g.integers(4))] if g.random() < .6 else (0xDAD5CA, 0x767080)[int(g.integers(2))], -Y, .5)


def board(b, a, c, wide, col, up=(0, 0, 1), group='board'):
    """One plank from a to c"""
    a, c, u = v3(*a), v3(*c), v3(*up)*wide/2; b.sheet(([a+u, c+u], [a-u, c-u]), col, col, flow=tuple(c-a), group=group)


def thorn(b, x, y, wet, g, size=1., flower=True):
    """The tree that everybody can see from far away. Its bark lives on one side only, and it blooms where that leads"""
    b.put(x, y, 0, size=size); tips = []; b.tube([(0, 0, -1), (-1.5, 0, 9), (1.5, 0, 19), (8, 0, 27)], (3.2, 2.4, 1.9, 1.1), DEAD, n=14, flow=(0, 0, 1)); roots(b, (0, 0, 0), 2.4, g, 6, 9, DEAD); b.tube([(1.8, -1.8, 0), (.2, -1.9, 9), (3, -1.4, 19), (9, -.8, 27)], (1.2, 1., .7, .4), LIVE, n=12, flow=(0, 0, 1))
    for z, l, yy, up in ((17, 17, -.5, .15), (20, 19, .5, .25), (25, 17, -.1, .3), (27, 15, .3, .05)): grow(b, (max(z-12, 0)*.42, 0, z), (1, yy, up), l, 1., g, DEAD, bow=.7, rise=-.05, forks=4, depth=2, spread=.55, flat=.3, tips=tips, min_r=.12, crook=.26)
    fray(b, tips, g, 6, 6, SILVER, (1, 0, .02), .26, .35)
    if wet:
        q = [t[0] for t in tips]
        for j in range(0, len(q), 3): clump(b, q[j], 3.4, g, 4, .4, stream=1.2)
        if flower: blooms(b, [p+[1, 0, 1.6] for p in q[::2]], g, 90, 3, (0xFBF6EA, 0xF3E3DC, 0xFFFFFF), 1.2)
    b.back()


def pool(b, points, z, wet, g, dry=BED):
    """What is behind the gate: cracked earth, or water up to the rim"""
    P = [v3(x, y, z) for x, y in points]; m = np.mean(P, 0); n = len(P); col = WATER if wet else dry
    for i in range(n): b.sheet(([P[i], P[(i+1) % n]], [m, m+[.01, 0, 0]]), col, col, flow=(1, .12, 0), group='pool')
    s = np.ptp([p[0] for p in P])*.3, np.ptp([p[1] for p in P])*.3
    for _ in range(9 if wet else 0): q = m+[g.uniform(-1, 1)*s[0], g.uniform(-1, 1)*s[1], .4]; l = g.uniform(3, 8); b.pen([q, q+[l/2, .3, 0], q+[l, 0, 0]], .7, FOAM[int(g.integers(3))])
    if not wet:                                                                                         # one long crack through the mud, and others that leave it
        x = np.linspace(-1.35, 1.35, 9); c = [m+[u*s[0], g.normal()*s[1]*.22, .4] for u in x]; b.pen(c, .8, 0x5B4742)
        for i in range(1, 8): b.pen([c[i], c[i]+[g.normal()*2, (-1)**i*s[1]*.6, 0], c[i]+[g.normal()*4+3, (-1)**i*s[1]*1.25, 0]], .55, 0x6B5348)


def bed(b, points, wide, wet, g, edge=True, z=.35, drift=True):
    """The channel: earth and blown sand, or water. The stones on both sides stay"""
    P = np.array(points, float); d = np.gradient(P, axis=0); d /= np.hypot(*d.T)[:, None]; n = np.c_[-d[:, 1], d[:, 0]]; w = np.broadcast_to(wide, len(P))/2; L, R = [[v3(*(p+s*m*q), z) for p, m, q in zip(P, n, w)] for s in (1, -1)]; col = WATER if wet else BED
    for i in range(len(P)-1): b.sheet((L[i:i+2], R[i:i+2]), col, col, flow=(*d[i], 0), group='bed')
    if edge: [row(b, [q[:2]+s*m*2.2 for q, m in zip(side, n)], g, 2.7, 1, OLD, f'e{s}') for side, s in ((L, 1), (R, -1))]
    for _ in range(int(len(P)*4)):
        i = int(g.integers(len(P)-1)); t, u = g.random(), g.uniform(-.7, .7); q = v3(*(P[i]*(1-t)+P[i+1]*t+n[i]*w[i]*u), z+.4); e = v3(*d[i], 0)*g.uniform(4, 8)
        if wet: b.pen([q, q+e*.5+[.3, 0, 0], q+e], .75, FOAM[int(g.integers(3))])
    if not wet and drift: [b.ball((*(P[i]*(1-t)+P[i+1]*t-n[i]*w[i]*.35), 0), (w[i]*.9, 6, 1.1), SAND, flow=(1, 0, 0), group='drift') for i, t in ((len(P)-2, .3),)]


def fall(b, a, c, top, low, g, out=4.):
    """Water that comes over an edge from a to c"""
    a, c = v3(*a, 0), v3(*c, 0); o = v3(0, -1, 0); T = np.linspace(0, 1, 4); f = [(top, 0), (top-.12*(top-low), out*.5), (low+.4*(top-low), out*.85), (low, out)]
    for (z0, o0), (z1, o1) in zip(f[:-1], f[1:]): b.sheet(([a+o*o0+[0, 0, z0], c+o*o0+[0, 0, z0]], [a+o*o1+[0, 0, z1], c+o*o1+[0, 0, z1]]), WATER, WATER, flow=(0, -.3, -1), group='fall')
    n = max(int(abs(c-a).max()*.9), 4)
    for i in range(n): p = a+(c-a)*g.random(); b.pen([p+o*(k+.5)+[0, 0, z] for z, k in f], g.uniform(.5, 1.1), FOAM[int(g.integers(3))])
    for i in range(int(n*1.3)): b.dab(a+(c-a)*g.random()+o*(out+g.uniform(0, 4))+[0, 0, low+g.uniform(.3, 1.6)], g.uniform(.9, 1.9), FOAM[int(g.integers(2))], None, .4)


def rim(b, points, g, high=3, r=3.): row(b, points, g, r, high, OLD, 'rim')


def stone(b, x, y, g, h=19): slab(b, (x, y, 0), (11, 7, h), (-1.5, 0), 8, .72, OLD2, g, 'gran', 12, (1, 0, .3))


def green(b, places, g, n=26): [blades(b, (*p, 0), g, n, 6, BLADE, (4, 3), .6, .6) for p in places]; blooms(b, [(*p, 2) for p in places], g, 8*len(places), 4, (0xF2C84B, 0xF7F0DE, 0xE9A3C4), 1.2)


# ---- eight gates. Behind each is the spring, and the channel comes towards the eye

def lies_down(b, wet, g):
    thorn(b, 34, 30, wet, g, .95); stone(b, 24, 33, g)
    P = [(-26, 4), (26, 4), (24, 34), (-24, 34)]; pool(b, P, 5 if wet else 2, wet, g); rim(b, [(-15, 3), (-28, 4), (-26, 36), (26, 36), (28, 4), (15, 3)], g); bed(b, [(0, 1), (0, -20), (-3, -33), (-9, -45)], (15, 15, 16, 18), wet, g)
    for s in (-1, 1): slab(b, (s*17, 0, 0), (8, 9, (36, 32)[s > 0]), (s*-.6, 0), 0, .8, OLD, g, f'post{s}', 20)
    if not wet:
        slab(b, (0, 0, 0), (25, 4.5, 29), (0, 1), 0, .95, OLD2, g, 'leaf', 26, (1, 0, .22)); b.ball((-2, -7, 0), (15, 7, 4.4), SAND, flow=(1, 0, 0), group='drift')
    else:
        for x in (-12, 12): b.ball((x, -17, 2), (4, 12, 3), OLD, group='bear')
        slab(b, (0, -17, 4.2), (31, 25, 4), (0, 0), 2, .98, OLD2, g, 'leaf', 0, (1, 0, 0)); fall(b, (-12, 0), (12, 0), 5, .6, g, 3); way(b, [(-60, -22), (-38, -19), (-20, -17)], 4.5); way(b, [(20, -17), (40, -20), (60, -26)], 4.5); green(b, [(-24, -30), (18, -36), (30, -8)], g)


def needles(b, wet, g):
    thorn(b, -36, 34, wet, g, .95); stone(b, -46, 30, g)
    P = [(-30, 4), (30, 4), (15, 38), (-13, 38)]; pool(b, P, 6 if wet else 2, wet, g); rim(b, [(-32, 3), (-15, 40), (17, 40), (32, 3)], g); bed(b, [(0, 0), (1, -20), (5, -33), (12, -45)], (46, 34, 22, 18), wet, g)
    for x in (-31, 31): slab(b, (x, 0, 0), (9, 10, 21), (0, 0), 0, .85, OLD, g, f'post{x}', 14)
    b.limb((-39, -1, 23), (40, -1, 23.6), 2.4, 2., BOARD[0], group='beam'); X = np.linspace(-24.5, 24.5, 15); keep = (0, 1, 2, 5, 9, 10, 14)
    for i, x in enumerate(X):
        h = 34+7*np.sin(i*2.1)+g.uniform(-3, 4); r = g.uniform(1.4, 1.8); k = g.normal()*1.4
        if not wet or i in keep: b.limb((x, 5, 0), (x+k+1, -5-h*.06, h), r, r*.75, BOARD[i % 3], group=f'n{i % 3}')
    if not wet: b.ball((-12, -6, 0), (20, 6, 3), SAND, flow=(1, 0, 0), group='drift')
    else:
        for i in range(8): b.limb((36+g.normal(), -14-i % 4*3.4, 1.6+i//4*2.8), (72+g.normal()*3, -18-i % 4*3.4, 1.6+i//4*2.8), 1.6, 1.2, BOARD[i % 3], group=f'n{i % 3}')      # the others lie on the bank, and one could put them back
        for a, c in ((-14, -9), (-4, 3), (10, 21)): fall(b, (a, 0), (c, 0), 6, .6, g, 5)
        green(b, [(-34, -14), (-26, -30), (30, -40)], g)


def hand(b, wet, g):
    thorn(b, 16, 36, wet, g, 1.); stone(b, 4, 38, g); A = np.radians((-158, -122, -90, -58, -22)); P = [(np.cos(a)*30, 8+np.sin(a)*13) for a in np.linspace(np.pi, 2*np.pi, 9)]; Q = P+[(27, 28), (-27, 28)]; pool(b, Q, 5 if wet else 2, wet, g); rim(b, [(-31, 8), (-29, 30), (29, 30), (31, 8)], g)
    way_ = [(np.cos(a), np.sin(a)*.86) for a in A]; m = [(np.cos(a)*31, 8+np.sin(a)*14) for a in A]
    for i, (c, d) in enumerate(zip(m, way_)): e = (.10, .06, 0, -.06, -.1)[i]; bed(b, [(c[0]+d[0]*t, c[1]+d[1]*t-abs(e)*t*t*.02) for t in (0, 14, 27, 40)], (8, 7.5, 7, 6), wet, g)
    for a0, a1 in zip([np.pi]+[a+2*np.pi for a in A], [a+2*np.pi for a in A]+[2*np.pi]):
        c = (a0+a1)/2; w = abs(a1-a0)*31-9
        if w > 3: slab(b, (np.cos(c)*31, 8+np.sin(c)*14, 0), (w*.92, 7, 9), (0, 0), np.degrees(np.arctan2(np.cos(c)*14, -np.sin(c)*31)), .92, OLD, g, f'k{c:.1f}', 6)
    for i, (c, d) in enumerate(zip(m, way_)):
        if not wet: b.ball((c[0]+d[0]*1.5, c[1]+d[1]*1.5, 4), (4.6, 3.8, 5.4), OLD2, rot=(np.degrees(np.arctan2(d[1], d[0])), 0, 12), group=f'stop{i}')
        else: b.ball((c[0]+d[0]*12+d[1]*8.6, c[1]+d[1]*12-d[0]*8.6, 3), (4.6, 3.8, 4.2), OLD2, group=f'stop{i}'); fall(b, (c[0]-3, c[1]-1), (c[0]+3, c[1]-1), 5, .6, g, 3)
    if wet: green(b, [((m[i][0]+m[i+1][0])/2+(way_[i][0]+way_[i+1][0])*13, (m[i][1]+m[i+1][1])/2+(way_[i][1]+way_[i+1][1])*13) for i in range(4)], g, 40)


def stone_each(b, wet, g):
    thorn(b, -34, 32, wet, g, .95); stone(b, -45, 28, g)
    P = [(-30, 4), (14, 4), (18, 20), (6, 34), (-24, 34)]; pool(b, P, 6 if wet else 2, wet, g); rim(b, [(-24, 3), (-32, 4), (-26, 36), (7, 36), (20, 20), (16, 4), (4, 3)], g); bed(b, [(-10, 0), (-10, -20), (-6, -33), (2, -45)], (15, 15, 16, 18), wet, g)
    for x in (-22, 2): slab(b, (x, 0, 0), (7, 9, 17), (0, 0), 0, .85, OLD, g, f'post{x}', 10)
    for y in (-7, 7): slab(b, (17, y-1, 0), (8, 5, 27), (0, -y*.25), 0, .7, OLD, g, f'fork{y}', 10)
    pivot = v3(17, -1, 24); a = v3(-1, 0, -.21 if not wet else .36); a /= np.linalg.norm(a); head, tail = pivot+a*32, pivot-a*56; b.tube([head, pivot, tail], (3.4, 3., 1.6), BOARD[2], n=12, group='beam'); b.limb((17, -9, 24), (17, 7, 24), 1.5, 1.5, WOOD, group='pin'); h = pivot+a*27; z = 1. if not wet else 21.
    slab(b, (-10, 0, z), (18, 3.6, h[2]-z-2 if not wet else 13), (0, 0), 0, .98, BOARD[0], g, 'leaf', 6)
    for s in (-1, 1): b.limb((h[0]+s*2.5, h[1]-3.6, h[2]), (-10+s*4, -2, z+12), .7, .7, ROPE, group='rope')
    if not wet:                                                                                          # everybody who came here has put a stone on it, for luck
        c = head+[4, 0, 2]
        for k, n in enumerate((13, 11, 9, 6, 3, 1)):
            for i in range(n): q = i/max(n, 1)*2*np.pi+k; r = 1.12*n; b.ball((c[0]-1+np.cos(q)*r*.75, c[1]+np.sin(q)*r*.55, c[2]+k*3.7+1), (3.2*g.uniform(.8, 1.15), 2.8, 2.1), (OLD, OLD2, (0xDDCDB4, 0xAE9C8A, 0x6A5C62))[int(g.integers(3))], rot=(g.uniform(0, 90), 0, g.uniform(-12, 12)), group=f'luck{(i+k) % 4}')
    else:
        for i in range(24): q = i/24*2*np.pi; b.ball((-38+np.cos(q)*15, -26+np.sin(q)*10, 1.6), (3.*g.uniform(.8, 1.2), 2.6, 2.), (OLD, OLD2, (0xDDCDB4, 0xAE9C8A, 0x6A5C62))[int(g.integers(3))], rot=(g.uniform(0, 90), 0, 0), group=f'luck{i % 4}')
        fall(b, (-17, 0), (-3, 0), 6, .6, g, 5); green(b, [(-38, -26), (16, -26), (24, -44)], g)


def wind_door(b, wet, g):
    thorn(b, -34, 34, wet, g, .95); stone(b, -45, 30, g)
    P = [(-26, 4), (26, 4), (30, 22), (0, 38), (-30, 22)]; pool(b, P, 6 if wet else 2, wet, g); rim(b, [(-12, 3), (-28, 4), (-32, 22), (0, 40), (32, 22), (28, 4), (12, 3)], g); bed(b, [(0, 1), (0, -20), (-4, -33), (-12, -45)], (17, 16, 16, 18), wet, g)
    for x in (-15, 15): slab(b, (x, 0, 0), (9, 10, 13), (0, 0), 0, .85, OLD, g, f'post{x}', 10)
    d = v3(1, 0, 0) if not wet else v3(.62, -.8, 0); d /= np.linalg.norm(d); b.limb((0, 0, 0), (0, 0, 60), 2.4, 1.7, BOARD[2], group='mast'); b.ball((0, 0, 61), (2.6, 2.6, 2), OLD2, group='cap')
    for i, z in enumerate(np.arange(2.5, 12, 4.4)): board(b, d*-10.5+[0, 0, z], d*10.5+[0, 0, z], 4.3, BOARD[i % 3], group=f'l{i % 3}')      # below: the leaf that shuts the water off
    for i, z in enumerate(np.arange(21, 55, 5.2)): l = (45, 43, 38, 35, 27, 22, 14)[i]-3*g.random(); board(b, d*-7+[0, 0, z], d*l+[0, 0, z+1.2], 5 if i != 3 else 3.2, BOARD[i % 3], group=f'v{i % 3}')
    n = v3(-d[1], d[0], 0)*-1.1
    for t, h in ((9, 51), (24, 43)): b.limb(d*t+n+[0, 0, 18.5], d*t*.8+n+[0, 0, h], 1.1, 1., WOOD, group='brace')
    b.limb(d*-9+[0, 0, 11], d*2+[0, 0, 26], 1., 1., WOOD, group='brace2')
    if not wet: b.ball((-3, -6, 0), (13, 5, 3.6), SAND, flow=(1, 0, 0), group='drift')
    else: fall(b, (-9, 0), (-2, 0), 6, .6, g, 5); fall(b, (2, 0), (9, 0), 6, .6, g, 5); green(b, [(-26, -20), (20, -32), (28, -12)], g)


def grown(b, wet, g):
    P = [(-24, 5), (24, 5), (28, 34), (-28, 34)]; pool(b, P, 6 if wet else 2, wet, g); rim(b, [(-16, 3), (-26, 4), (-31, 36), (31, 36), (26, 4), (16, 3)], g); bed(b, [(0, 0), (1, -20), (5, -33), (12, -45)], (17, 17, 17, 19), wet, g)
    for s in (-1, 1): slab(b, (s*16, 1, 0), (12, 11, (21, 27)[s > 0]), (s*(1.5 if not wet else 4.5), 0), 0, .86, OLD, g, f'post{s}', 18)
    top = 24 if not wet else 27; slab(b, (0, 1, 22), (52, 12, 6), (0, 0), 0, .96, OLD2, g, 'lintel', 8, (1, 0, 0)); b.put(-4, 1, top+3); thorn(b, 0, 0, wet, g, 1.05); b.back()
    if not wet: slab(b, (0, -1, 0), (22, 4, 21), (0, 1), 0, .98, OLD2, g, 'leaf', 10, (1, 0, .22))
    else:
        for s in (-1, 1): slab(b, (s*8.6, -3, 0), (8, 4, 17-3*s), (s*2.2, -2), s*24, .8, OLD2, g, f'leaf{s}', 4)      # its roots have lifted, and the slab broke in two
        b.sheet(([v3(-6, -.8, 20), v3(6, -.8, 20)], [v3(-6, -.8, 0), v3(6, -.8, 0)]), NIGHT, NIGHT, group='dark'); fall(b, (-5, -1), (5, -1), 7, .6, g, 7)
    for i, (x, e) in enumerate(((-26, -36), (-15, -13), (-7, -3), (1, 2), (8, 12), (17, 24), (27, 38))):
        lift = 0 if not wet or i in (0, 1, 5, 6) else 1; q = [(-4+(x+4)*.12, 0, top+7), (x*.72, -5.5, top+5), (x, -6.8-lift*3, 15), (e*(1.5 if lift else 1), -7.6-lift*7, 0 if not lift else 4)]; b.tube(q, (2.6, 2.1, 1.6, .6), DEAD if i % 2 or not wet else LIVE, n=16, flow=None, group=f'root{i % 2}')
    if wet: green(b, [(-26, -20), (24, -28), (-14, -44)], g)


def stair(b, wet, g):
    thorn(b, 28, 36, wet, g, .95); H = 5.; S = [(0, 40), (1.5, 33), (-1, 27), (1, 20), (0, 14)]        # five steps, the top one is the mouth of the spring
    for i, (x, w) in enumerate(S): y = -30+i*11; slab(b, (x, y+22-i*2, 0), (w*2, 44-i*4, H*(i+1)), (0, 0), 0, .985, (OLD, OLD2)[i % 2], g, f'st{i}', 8, (1, 0, 0))
    z = H*5; pool(b, [(-9, 14), (9, 14), (9, 30), (-9, 30)], z+.9, wet, g, NIGHT); y0 = 30; stone(b, -48, 26, g)
    if not wet:
        slab(b, (0, 22, z+.6), (37, 25, 5.5), (0, 0), 9, .92, (0xE0D8C8, 0xB2AAA0, 0x645C66), g, 'lid', 14, (1, 0, 0)); [b.ball((x, y, zz), (9, 4, 1.8), SAND, flow=(1, 0, 0), group='drift') for x, y, zz in ((-24, -26, 5), (-14, -15, 10), (-15, -4, 15))]
        for x, y, zz in ((30, -24, 5), (18, -13, 10), (-28, -14, 10), (12, 8, 20)): blades(b, (x, y, zz), g, 9, 5, STRAW, (2, 1), .7, .5)
    else:
        slab(b, (31, 14, 0), (30, 5, 25), (-9, 0), 74, .96, (0xE0D8C8, 0xB2AAA0, 0x645C66), g, 'lid', 0)                              # the lid leans beside it
        for i in range(4, -1, -1): x, w = S[i]; y = -30+i*11; k = 7+(4-i)*3.6; b.sheet(([v3(x-k, y+(10 if i < 4 else 0), H*(i+1)+.6), v3(x+k, y+(10 if i < 4 else 0), H*(i+1)+.6)], [v3(x-k-1, y+.5, H*(i+1)+.6), v3(x+k+1, y+.5, H*(i+1)+.6)]), WATER, WATER, flow=(1, 0, 0), group='flat'); fall(b, (x-k-1, y), (x+k+1, y), H*(i+1)+.8, H*i+.7, g, 2.4)
        green(b, [(-34, -33), (34, -40)], g); [blades(b, (x, y, zz), g, 12, 5, BLADE, (3, 1), .6, .5) for x, y, zz in ((30, -24, 5), (22, -13, 10), (-29, -14, 10), (-20, -3, 15), (16, 8, 20))]
    bed(b, [(0, -33), (0, -44), (-3, -51), (-7, -58)], (44, 30, 20, 18), wet, g)


def too_big(b, wet, g):
    thorn(b, 32, 28, wet, g, 1.)
    P = [(-26, 8), (18, 8), (22, 30), (0, 38), (-28, 32)]; pool(b, P, 6 if wet else 2, wet, g); rim(b, [(-20, 5), (-29, 8), (-31, 33), (0, 40), (24, 31), (20, 8), (14, 5)], g); bed(b, [(-3, -5), (-3, -22), (1, -33), (9, -45)], (12, 13, 15, 18), wet, g)
    slab(b, (-3, 1, 0), (33, 14, 62), (-15, 2), 0, .5, OLD, g, 'big', 60, (1, 0, .35)); b.sheet(([v3(-8, -6.2, 11), v3(-3, -6.2, 13), v3(2, -6.2, 11)], [v3(-9, -6.4, 0), v3(-3, -6.4, 0), v3(3, -6.4, 0)]), NIGHT, NIGHT, group='mouth')
    peg = v3(17, -9, 19); b.limb((17, -9, 0), peg, 1.4, 1.2, WOOD, group='peg')
    if not wet: b.limb((-3, -5, 5.6), (-3, -13, 5), 4.3, 3.5, BOARD[2], group='plug'); b.tube([(-3, -12, 6), (6, -13, 5), peg], (.7,), ROPE, n=10, group='rope'); b.ball((-14, -9, 0), (9, 5, 4), SAND, flow=(1, 0, 0), group='drift')
    else:
        b.tube([peg, peg+[1, -1, -6]], (.7,), ROPE, n=4, group='rope'); b.limb(peg+[1, -1, -6], peg+[2, -1, -14], 3.5, 4.3, BOARD[2], group='plug'); F = [(-3, -6, 7), (-3, -12, 6.4), (-3, -18, 3.4), (-3, -22, .8)]; b.tube(F, (4., 4.2, 4.6, 5.), WATER, n=10, flow=(0, -1, -.4), group='jet')
        for _ in range(12): x = g.uniform(-3, 3); b.pen([(p[0]+x, p[1], p[2]+np.sqrt(max(16-x*x, 0))+.4) for p in F], g.uniform(.5, 1.), FOAM[int(g.integers(3))])
        for _ in range(26): b.dab((-3+g.normal()*5, -23+g.normal()*3, 1.2), g.uniform(1, 2.2), FOAM[int(g.integers(2))], None, .4)
        green(b, [(-26, -20), (16, -34), (26, -12)], g)


WHO = [  # what, name, how it is shut, what nobody knows, how it opens, why I would keep it, where Taper stands and looks
    (lies_down, 'It lies down', 'shut: one stone, upright between two', 'nobody knows: why the way ends here', 'open: it lies across the water, and is a bridge', None, (34, -30, -40)),
    (needles, 'One by one', 'shut: fifteen poles lean on a beam', 'nobody knows: that they were never tied', 'open: as far as one likes, the rest lie on the bank', None, (-44, -28, 40)),
    (hand, 'Hand', 'shut: a stone in each of five mouths', 'nobody knows: where the five ways go', 'open: one after the other, each to its own part', None, (48, -46, -30)),
    (stone_each, 'A stone each', 'shut: by the pile. Whoever came put one on it, for luck', 'nobody knows: that their luck holds it down', 'open: take them off again, and the beam tips', 'Nobody meant harm. All of them shut it together', (34, -32, -40)),
    (wind_door, 'It waits for a wind', 'shut: by day from one side, at night from the other', 'nobody knows: that a wind across would open it', 'open: it has turned, and the water holds it', 'Only somebody who can turn the wind can open it', (46, -26, -40)),
    (grown, 'Grown shut', 'shut: the thorn tree stands on it and holds on', 'nobody knows: that there is a gate below the tree', 'open: the tree wakes up and lets go', 'The ashes go to the tree, and the tree does the rest', (38, -34, -40)),
    (stair, 'Up to it', 'shut: a lid on the topmost step', 'nobody knows: who needs such a wide stair', 'open: the stair was never for feet', None, (56, -40, -40)),
    (too_big, 'The small part', 'shut: with a plug, as big as a hat', 'nobody knows: they all pushed at the large stone', 'open: one pull', None, (30, -34, -40)),
]


def far(b, _, g):
    """The six who sleep there, as one sees them from the way"""
    for x, y, w, h in ((-150, 60, 30, 15), (-98, 20, 36, 19), (-60, 90, 24, 13), (74, 80, 28, 15), (112, 20, 38, 20), (164, 60, 27, 14)): b.ball((x, y, 0), (w, 20, h), OLD, group='hill')


def picture(what): i, m = what; return paint(WHO[i][0], WHO[i][-1], m, i, 700, far)


if __name__ == '__main__':
    pick = [int(a)-1 for a in sys.argv[2:]] or list(range(len(WHO))); todo = [(i, m) for i in pick for m in ('side', 'dry', 'wet')]
    with cf.ProcessPoolExecutor(2) as ex: r = dict(zip(todo, ex.map(picture, todo)))
    from sheet import page
    page(sys.argv[1], 'The old gate at the spring', 'From the ground, as the game sees it, and below that after the water. Small above it: how it stands against the sky, from far away.', [(i+1, WHO[i][1:6], [r[i, m] for m in ('side', 'dry', 'wet')]) for i in pick], min(2, len(pick)), TONE, 1340, '')
