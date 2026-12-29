"""python tools/paint/houses.py OUT [numbers]: six houses of the heath, and six things that its people have made between them.

Each is painted three times: from the ground, from the game's camera with Taper, and from there again after the water, when people have changed it. Two pages, OUT-houses.png and
OUT-between.png. The wind blows to the right. Taper is 22 high, a door 24.
"""
import concurrent.futures as cf
import sys

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

import hand
from brush import Paper
from people import taper
from shape import Bodies, Seen
from what_grows import BLADE, DEAD, EARTH, GREEN, LIVE, SAND, STRAW, blades, blooms, clump, twigs, v3

TAU = 2*np.pi
WALL = (0xCDC2B0, 0x9C9088, 0x5D5665)
TURF = (0xC2AE74, 0x988557, 0x5B5149)
LAWN = (0xB4C266, 0x86A04C, 0x4A6747)
WOOD = (0xB59672, 0x82664F, 0x46383F)
NIGHT = (0x3A2F36, 0x2C242C, 0x1E1A22)
PATHWAY = (0xE9D3A2, 0xDABF8C, 0xA48E6C)
WATER = (0x9CCBD0, 0x5C9FAE, 0x33667E)
WOOL = (0xF2E8D4, 0xD5C8B2, 0x8F8488)
ROPE = 0x6B5340


class House:
    """A roof over a line on the ground. path: its middle, wide: half of it, wall and ridge: how high, each from the first end to the last"""
    def __init__(s, b, path, wide, wall, ridge, roof, stone=WALL, p=1.04, name='h', slant=0., n=26):
        t = np.linspace(0, 1, n); q = lambda a: np.interp(t, np.linspace(0, 1, len(a)), a); s.b, s.p, s.n, s.t = b, p, n, t; path = np.array(path, float); s.c = np.c_[q(path[:, 0]), q(path[:, 1])] if len(path) < 6 else np.c_[q(path[:, 0]), q(path[:, 1])]
        d = np.gradient(s.c, axis=0); d /= np.hypot(*d.T)[:, None]; s.side = np.c_[-d[:, 1], d[:, 0]]; s.along = d; s.w, s.h, s.r = q(wide), q(wall), q(ridge); s.slant = slant
        V = np.linspace(-1, 1, 13)
        for i in range(n-1): b.sheet(([s.on(t[i], v) for v in V], [s.on(t[i+1], v) for v in V]), roof, roof, flow=(*(s.along[i]*.3), -.8), group=name+'roof')
        for e in (-1, 1): b.sheet(([s.on(a, e) for a in t], [s.foot(a, e) for a in t]), stone, stone, flow=(1, 0, .05), group=f'{name}wall{e}')
        for a in (0, 1):
            if np.interp(a, t, s.w) > 3: b.sheet(([s.on(a, v) for v in V], [s.on(a, v)*[1, 1, 0] for v in V]), stone, stone, flow=(0, 1, .1), group=f'{name}end{a}')
    def at(s, a): return [np.interp(a, s.t, q) for q in (s.c[:, 0], s.c[:, 1], s.side[:, 0], s.side[:, 1], s.along[:, 0], s.along[:, 1], s.w, s.h, s.r)]
    def on(s, a, v, up=0.):
        x, y, nx, ny, dx, dy, w, h, r = s.at(a); k = s.slant*a**8*v*w; return v3(x+nx*v*w+dx*k, y+ny*v*w+dy*k, h+(r-h)*(1-abs(v)**s.p)+up)
    def foot(s, a, e): q = s.on(a, e*1.); x, y, nx, ny, *_ = s.at(a); return v3(q[0]+nx*e*1.8, q[1]+ny*e*1.8, 0)
    def grass(s, g, n, long, col, lo=0., hi=1., w=.5):
        for _ in range(n): a, v = g.uniform(lo, hi), g.uniform(-1, 1); q = s.on(a, v); l = long*g.uniform(.6, 1.3); s.b.hair([q, q+v3(l*.3, g.normal()*.2*l, .5*l), q+v3(l, g.normal()*.3*l, .55*l)], w*g.uniform(.7, 1.3), col[int(g.integers(len(col)))])
    def rope(s, g, places, stone=WALL, col=ROPE):
        """Over the roof, with a stone at each end"""
        for a in places:
            s.b.tube([s.on(a, v, .5) for v in np.linspace(-1, 1, 11)], (.55,), col, n=16, group='rope')
            for e in (-1, 1): q = s.on(a, e*1.03); x, y, nx, ny, *_ = s.at(a); f = q+v3(nx*e*1.8, ny*e*1.8, -4.5-g.random()); s.b.limb(q, f, .5, .5, col, group='rope'); s.b.ball(f, (2.3, 2.2, 2.8), stone, group='weight')
    def stones(s, g, n, col=(0xDDD3C2, 0x7C7278, 0xB5A999, 0x8D8283)):
        for _ in range(n):
            a, e, z = g.random(), g.choice((-1, 1)), g.uniform(.08, .95); q, f = s.on(a, e), s.foot(a, e); x, y, nx, ny, *_ = s.at(a); s.b.dab(f+(q-f)*z+v3(nx*e, ny*e, 0)*.4, g.uniform(1., 2.1), col[int(g.integers(4))], v3(nx*e, ny*e, .1), .9)
    def smoke(s, a, v=.35): q = s.on(a, v); s.b.limb(q-[0, 0, 1], q+[0, 0, 3.4], 3., 2.6, WALL, group='chimney'); s.b.ball(q+[0, 0, 3.8], (2., 1.9, .8), NIGHT, group='hole'); g = np.random.default_rng(5); [s.b.hair([q+[0, 0, 4], q+[4+i, g.normal(), 8+g.random()*2], q+[12+2*i, g.normal()*2, 9+g.random()*3], q+[20+3*i, g.normal()*3, 10+g.random()*4]], g.uniform(.8, 1.7), (0xF3EBDC, 0xD8D0C8, 0xBDB6B4)[i % 3]) for i in range(6)]; return q      # its smoke lies down in the wind
    def crest(s, g, lo=0., hi=1., col=WALL):
        """Stones along the ridge. No roof here is round: only those who sleep in the land have a round back"""
        for a in np.linspace(lo, hi, int(np.abs(np.diff(s.c, axis=0)).sum()*(hi-lo)/3.6)): s.b.ball(s.on(a, 0, .5), (2.1, 1.6, 1.3), col, rot=(np.degrees(np.arctan2(*s.at(a)[4:6][::-1])), 0, g.uniform(-9, 9)), group='crest')


def door(b, p, along, out, high=24., wide=11., leaf=True, dark=NIGHT):
    """along: which way the wall goes. out: away from the wall"""
    p, a, o = v3(*p), v3(*along, 0), v3(*out, 0); a /= np.linalg.norm(a); o /= np.linalg.norm(o); q = p+o*.7; t = np.linspace(-1, 1, 7); top = high*(1-.12*abs(t)**3)
    b.sheet(([q+a*x*wide/2+[0, 0, z] for x, z in zip(t, top)], [q+a*x*wide/2 for x in t]), dark, dark, flow=(0, 0, 1), group='door')
    for s in (-1, 1): b.limb(q+a*s*wide*.58, q+a*s*wide*.58+[0, 0, high*.93], 1.15, 1.05, WOOD, group=f'post{s}')
    b.limb(q-a*wide*.74+[0, 0, high+.3], q+a*wide*.74+[0, 0, high+.3], 1.5, 1.4, WOOD, group='lintel')
    if leaf: e = q-a*wide*.58; b.sheet(([e+[0, 0, high*.9], e+o*wide*.95-a*2+[0, 0, high*.9]], [e, e+o*wide*.95-a*2]), WOOD, WOOD, flow=(0, 0, 1), group='leaf_')
    b.ball(q+o*6+[0, 0, .4], (5.5, 4.5, 1.), WALL, group='step')


def shut(b, p, along, out, high=16., wide=10.):
    """The other door, on the side where the wind is now: boards, a bar, and a stone that leans on them. At night the wind turns, and so do the two"""
    p, a, o = v3(*p), v3(*along, 0), v3(*out, 0); a /= np.linalg.norm(a); o /= np.linalg.norm(o); q = p+o*.9
    for i in range(4): x = (i-1.5)/4*wide; h = high*(1, .94, .98, .9)[i]; b.sheet(([q+a*(x-wide/9)+[0, 0, h], q+a*(x+wide/9)+[0, 0, h]], [q+a*(x-wide/9), q+a*(x+wide/9)]), ((0xC4A67C, 0x957658, 0x54423F), (0xAE8D68, 0x7D604C, 0x46373C))[i % 2], flow=(0, 0, 1), group=f'board{i % 2}')
    for s in (-1, 1): b.limb(q+a*s*wide*.62, q+a*s*wide*.62+[0, 0, high], 1.2, 1.1, WOOD, group=f'post{s}')
    b.limb(q-a*wide*.75+[0, 0, high+.6], q+a*wide*.75+[0, 0, high+.6], 1.4, 1.3, WOOD, group='lintel'); b.limb(q-a*wide*.6+o*.7+[0, 0, high*.55], q+a*wide*.6+o*.7+[0, 0, high*.6], .9, .9, WOOD, group='bar'); b.ball(q+o*2.6+a*1.5+[0, 0, 3], (3.6, 2.4, 4.2), WALL, group='leans')


def way(b, points, w=5., col=PATHWAY):
    """Where people walk it is worn and pale"""
    for p, q in zip(points[:-1], points[1:]):
        for t in np.linspace(0, 1, 7): b.ball((*(np.array(p, float)*(1-t)+np.array(q, float)*t), -.1), (w*1.5, w, .35), col, flow=(q[0]-p[0], q[1]-p[1], 0), group='way')


def row(b, points, g, r=2.6, high=1, col=WALL, name='dry'):
    """A wall of loose stones along a line"""
    P = np.array(points, float); d = np.r_[0, np.cumsum(np.hypot(*np.diff(P[:, :2], axis=0).T))]; n = max(int(d[-1]/(r*1.5)), 2)
    for k in range(high):
        for i in range(n): t = (i+.5*(k % 2))/n*d[-1]; x, y = np.interp(t, d, P[:, 0]), np.interp(t, d, P[:, 1]); s = r*g.uniform(.8, 1.15)*(1-.07*k); b.ball((x+g.normal()*.25, y+g.normal()*.25, r*.55+k*r*1.05), (s*1.12, s, s*.72), col, rot=(g.uniform(-30, 30), 0, g.uniform(-12, 12)), group=f'{name}{(i+k) % 3}')


def beans(b, p, g, h, wide=2.2, bloom=True):
    """What climbs up whatever stands there"""
    p = v3(*p)
    for z in np.linspace(1.5, h, max(int(h/2.4), 2)): clump(b, p+[g.normal()*.8, g.normal()*.6, z], wide*g.uniform(.8, 1.2), g, 2, .8, stream=.3)
    if bloom: blooms(b, [p+[0, -wide, z] for z in np.linspace(2, h, 6)], g, int(h*.9), 1.4, (0xE8573F, 0xF7E9DA, 0xF08A5A), 1.1)


# ---- houses

def prow(b, wet, g):
    t = np.linspace(0, 1, 14); w = 2.5+20*t**.8; h = 3+9*t; R = 6+28*t**.85
    if not wet: b.ball((-44, 3, -2), (20, 17, 8), SAND, flow=(1, 0, 0), group='drift')                 # sand up to the roof
    H = House(b, [(-46, 0), (36, 0)], w, h, R, TURF if not wet else LAWN, slant=.7); H.stones(g, 80); H.crest(g)
    H.grass(g, 150 if not wet else 340, 5, STRAW if not wet else BLADE); H.smoke(.62); f = H.on(1, -.05)*[1, 1, 0]; along = (H.on(1, 1)-H.on(1, -1))[:2]; out = v3(along[1], -along[0], 0)[:2]; door(b, f, along, out)
    q = (H.foot(.36, -1)*.9+H.on(.36, -1)*.1)*[1, 1, 0]; shut(b, q, H.along[9], -H.side[9], 13, 9)
    row(b, [(50+np.cos(a)*17, 8+np.sin(a)*21) for a in np.linspace(-.35, 1.25, 9)], g, 3., 4); way(b, [(f[0]+5, f[1]-6), (52, -28), (72, -36)])
    if not wet: H.rope(g, (.3, .48, .66, .84))
    else: blooms(b, [H.on(a, v, 1) for a in np.linspace(.2, .95, 9) for v in (-.8, -.4)], g, 110, 2.4, (0xF2C84B, 0xF7F0DE, 0xC98BC0), 1.4); [beans(b, H.foot(a, -1)-[0, 2, 0], g, 12, 3) for a in (.45, .6, .75)]


def steps(b, wet, g):
    z = lambda x: 1.5+11*(x+34)/68; q = lambda x, y, u=0: v3(x, y, z(x)+u); roof = TURF if not wet else LAWN                                                                                          # a flat lid. Its low edge is where the wind comes from
    for x0 in np.linspace(-34, 17, 4): b.sheet(([q(x0, 27), q(x0+17, 27)], [q(x0, -27), q(x0+17, -27)]), roof, roof, flow=(.3, 1, 0), group='roof')
    b.sheet(([q(-34, -27), q(34, -27)], [v3(-34, -29, 0), v3(34, -29, 0)]), WALL, WALL, flow=(1, 0, 0), group='wall'); b.sheet(([q(34, -27), q(34, 27)], [v3(36, -28, 0), v3(36, 28, 0)]), WALL, WALL, flow=(0, 1, 0), group='wall2')
    for p, e, n in ((q(-34, -27), q(34, -27), 17), (q(-34, 27), q(34, 27), 17), (q(-34, -27), q(-34, 27), 14), (q(34, -27), q(34, 27), 14)): [b.ball(p*(1-t)+e*t+[0, 0, .8], (2.7, 2.4, 1.7), WALL, rot=(g.uniform(-30, 30), 0, 0), group=f'rim{i % 2}') for i, t in enumerate(np.linspace(0, 1, n))]
    for _ in range(170 if not wet else 340): p = q(g.uniform(-32, 32), g.uniform(-25, 25)); l = g.uniform(3, 6); b.hair([p, p+[l*.3, 0, l*.5], p+[l, g.normal(), l*.5]], .5, (STRAW if not wet else BLADE)[int(g.integers(4))])
    for i in range(7): x = 37+4.3*i; k = i/6; c = [int(255*(z_*k+d*(1-k))) for z_, d in zip((.86, .76, .58), (.20, .16, .18))]; col = (c[0] << 16)+(c[1] << 8)+c[2]; b.sheet(([v3(x, -7.4-i*.35, .35), v3(x, 7.4+i*.35, .35)], [v3(x+4.3, -7.6-i*.35, .35), v3(x+4.3, 7.6+i*.35, .35)]), col if not (wet and i < 4) else WATER, flow=(0, 1, 0), group=f'step{i}')
    for s in (-1, 1): row(b, [(37, s*9.6), (68, s*11.5)], g, 2.7, 2 if s > 0 else 1)
    b.sheet(([v3(36.4, -7, 9.6), v3(36.4, 7, 9.6)], [v3(37.4, -7, 0), v3(37.4, 7, 0)]), NIGHT, NIGHT, group='mouth'); b.limb((37, -10, 10.4), (37, 10, 10.4), 1.6, 1.6, WOOD, group='lintel'); [b.limb((37, s*8.4, 0), (37, s*8.4, 10), 1.3, 1.3, WOOD, group='post') for s in (-1, 1)]; p = q(-6, 6); b.limb(p, p+[0, 0, 3.4], 3, 2.6, WALL, group='chimney'); b.ball(p+[0, 0, 3.8], (2, 1.9, .8), NIGHT, group='hole'); way(b, [(70, 0), (88, -8)])
    for s in (-1, 1): row(b, [(-37, s*9), (-58, s*9)], g, 2.4)
    for i, x in enumerate(np.linspace(-57, -41, 5)): b.sheet(([v3(x, -7.6, 1.6), v3(x, 7.6, 1.6)], [v3(x+3.6, -7.6, 1.8), v3(x+3.6, 7.6, 1.8)]), ((0xC4A67C, 0x957658, 0x54423F), (0xAE8D68, 0x7D604C, 0x46373C))[i % 2], flow=(0, 1, 0), group=f'board{i % 2}')
    for x, y in ((-52, -4), (-46, 4)): b.ball((x, y, 3), (3, 2.6, 2.2), WALL, group='onboard')
    if not wet: b.ball((-48, 24, -2), (15, 12, 5), SAND, flow=(1, 0, 0), group='drift'); [b.hair([p+[0, 0, 4], p+[5+i, 0, 8], p+[14+2*i, g.normal()*2, 9+g.random()*2], p+[24+2*i, g.normal()*3, 10+g.random()*3]], g.uniform(.8, 1.6), (0xF3EBDC, 0xD8D0C8, 0xBDB6B4)[i % 3]) for i in range(6)]
    else:                                                                                               # the lower room has water, and they live on top of it
        P = [(-24, -16), (6, -16), (-24, 12), (6, 12)]; [b.limb(q(x, y), v3(x, y, 31), 1.1, .9, WOOD, group='pole') for x, y in P]
        for k, (y0, z0, y1, z1) in enumerate(((-19, 29, -2, 35), (-2, 35, 15, 29))): b.sheet(([v3(-28, y1, z1), v3(11, y1, z1)], [v3(-28, y0, z0), v3(11, y0, z0)]), (0xE98A45, 0xC96430, 0x8A4634), flow=(0, 1, 0), group=f'sail{k}'); [b.pen([v3(x, y0, z0+.6), v3(x, (y0+y1)/2, (z0+z1)/2+.6), v3(x, y1, z1+.6)], 1.7, 0xF2E8D4) for x in (-22, -12, -2, 7)]
        [beans(b, (x, -18, z(x)), g, 13, 2.6) for x in (-24, 6)]; blooms(b, [q(x, y, 1) for x in (-28, -8, 14, 28) for y in (-22, 20)]+[q(22, 0, 1)], g, 80, 4, (0xF2C84B, 0xF7F0DE), 1.4)


def hand_in_hand(b, wet, g):
    for i, (x, w, r, l) in enumerate(((-46, 12, 17, 24), (-15, 14.5, 29, 31), (22, 18, 43, 38))):
        t = np.linspace(0, 1, 6); H = House(b, [(x, l), (x, -l)], [w*.3, w*.8, w, w, w, w], [5+i*4]*6, [8+i*4, r*.8, r, r, r, r], (TURF, (0xCBB57E, 0xA6905F, 0x64574C), (0xB9A66E, 0x8D7D52, 0x544B47))[i] if not wet else LAWN, name=f'h{i}', p=1.02, n=16); H.crest(g, .1); H.grass(g, 90 if not wet else 170, 4.5, STRAW if not wet else BLADE); H.smoke(.5, -.3) if i == 2 or wet else None
        for a in (.35, .72) if not wet else (): H.rope(g, (a,))
        hh = (15, 22, 24)[i]; door(b, (x+0, -l, 0), (1, 0), (0, -1), hh, (8, 10, 11)[i], leaf=i == 2)
        for _ in range(26): q = v3(x+g.uniform(-.9, .9)*w, -l-.6, g.uniform(1, 9+i*4)); abs(q[0]-x) > 8 and b.dab(q, g.uniform(1.2, 2.2), (0xDDD3C2, 0x7C7278, 0xB5A999)[int(g.integers(3))], v3(0, -1, 0), .8)
    for x, h, l in ((-31.5, 7, 25), (1.2, 10, 32)): b.sheet(([v3(x-2.8, l, h), v3(x+2.8, l, h)], [v3(x-2.8, -l, h), v3(x+2.8, -l, h)]), (0xD2C9BC, 0xA9A09C, 0x6F6670), flow=(0, 1, 0), group='walltop'); b.sheet(([v3(x-2.8, -l, h), v3(x+2.8, -l, h)], [v3(x-3, -l-1, 0), v3(x+3, -l-1, 0)]), WALL, WALL, flow=(1, 0, 0), group='wallface')
    if not wet: b.ball((-63, 2, -2), (15, 24, 9), SAND, flow=(1, 0, 0), group='drift')
    way(b, [(-45, -33), (-14, -42), (24, -48), (62, -54)])
    if wet:
        for x, y, h in ((-31, -28, 12), (1.5, -35, 17), (43, -38, 25)): beans(b, (x, y, 0), g, h, 3.4)
        for x in (-56, -50, -44): blades(b, (x, -30, 0), g, 12, 7, BLADE, (2, 3), .5, .7)


def sheep(b, wet, g):
    a = np.radians(np.linspace(102, 262, 20)); path = np.c_[np.cos(a)*40, np.sin(a)*38]; k = np.linspace(0, 1, 20); wide = np.interp(k, (0, .08, .3, .55, .66, .8, 1), (3, 12, 17, 18, 13, 15, 15)); ridge = np.interp(k, (0, .1, .3, .52, .66, .8, 1), (8, 17, 23, 24, 19, 32, 33)); wall = np.interp(k, (0, .6, .75, 1), (5, 6, 11, 12))
    H = House(b, path*.88, wide*.9, wall, ridge, TURF if not wet else LAWN, n=34); H.crest(g, .06); H.stones(g, 120); H.grass(g, 230 if not wet else 420, 5, STRAW if not wet else BLADE); H.smoke(.86, .1); f = H.on(1, .0)*[1, 1, 0]; al = (H.on(1, 1)-H.on(1, -1))[:2]; door(b, f, al, (-al[1]*-1, al[0]*-1) if al[1] < 0 else (al[1], -al[0]))
    if not wet: H.rope(g, (.12, .26, .4, .54, .7, .84))
    i = 24; shut(b, H.foot(H.t[i], -1), H.along[i], -H.side[i], 15, 10)
    q = H.on(.42, 1)*[1, 1, 0]; b.ball((q[0]+1.6, q[1], 3), (3.4, 7, 9), NIGHT, group='hatch'); row(b, [(np.cos(t)*34+20, np.sin(t)*30) for t in np.linspace(1.35, -.95, 12)], g, 2.8, 2); way(b, [(6, -44), (34, -50), (60, -48)])
    P = ((-2, 6), (6, -7), (12, 10), (-6, -8), (18, 0)) if not wet else ((8, 2), (62, 12), (70, -8), (52, -16), (76, 20))      # after the water they are outside, and their end is empty
    for x, y in P: b.ball((x, y, 4.6), (5.2, 3.6, 3.7), WOOL, group='wool'); s = 1 if g.random() < .6 else -1; b.ball((x+s*5, y-1.4, 5.4), (1.9, 1.5, 1.7), NIGHT, group='head'); [b.limb((x+i, y+j, 2), (x+i, y+j, 0), .6, .5, NIGHT, group='leg') for i in (-2.6, 2.6) for j in (-1.4, 1.4)]
    if wet: blades(b, (4, 0, 0), g, 120, 6, BLADE, (11, 12), .5, .6); blooms(b, [(x, y, 3) for x in (-4, 6, 16) for y in (-10, 0, 10)], g, 50, 4, (0xF7F0DE, 0xF2C84B), 1.3)


def bowl(b, wet, g):
    A = np.linspace(0, TAU, 41); R = lambda r, z: [v3(np.cos(a)*r, np.sin(a)*r*.96, z) for a in A]; roof = TURF if not wet else LAWN; O, I = 46, 10
    [b.sheet((R(O+7-7*z1/27, z1), R(O+7-7*z0/27, z0)), WALL, WALL, flow=(1, 0, 0), group=f'wall{i % 2}') for i, (z0, z1) in enumerate(((0, 9), (9, 18), (18, 27)))]
    for r0, z0, r1, z1, i in ((O+1.5, 27, 35, 22, 0), (35, 22, 23, 16.5, 1), (23, 16.5, I, 11, 2)): b.sheet((R(r0, z0), R(r1, z1)), (roof, (0xCDB97F, 0xA58F5E, 0x63564C) if not wet else (0xC3CD72, 0x95AB52, 0x54704A), roof)[i], group=f'roof{i}')      # it falls to the middle: whatever comes down runs together there
    b.sheet((R(I, 11), R(.4, 9)), NIGHT if not wet else WATER, group='eye'); row(b, [(np.cos(a)*(I+1), np.sin(a)*(I+1)) for a in A], g, .1)
    for a in A[:-1:2]: p, q = v3(np.cos(a)*(I+.5), np.sin(a)*(I+.5)*.96, 12), v3(np.cos(a)*(O+1), np.sin(a)*(O+1)*.96, 28); b.limb(p, q, .75, .9, WOOD, group='spoke'); b.ball(q+[np.cos(a)*1.5, np.sin(a)*1.5, -.4], (2.6, 2.4, 2.2), WALL, group='cap')
    for a in A[:-1]: b.ball((np.cos(a)*(I+1), np.sin(a)*(I+1)*.96, 11.6), (1.9, 1.7, 1.4), WALL, group='lip')
    for _ in range(260): a, z = g.uniform(np.pi, TAU), g.uniform(1, 25); r = O+7-7*z/27; b.dab((np.cos(a)*(r+.5), np.sin(a)*(r+.5)*.96, z), g.uniform(1.3, 2.4), (0xDDD3C2, 0x7C7278, 0xB5A999)[int(g.integers(3))], v3(np.cos(a), np.sin(a), .2), .8)
    d = np.radians(-38); o = v3(np.cos(d), np.sin(d), 0); e = v3(-o[1], o[0], 0); p = o*(O+7); door(b, p+o*1.5, e[:2], o[:2], 24, 14); row(b, [p-e*14+o*2, p-e*15+o*16, p-e*8+o*27], g, 2.8, 4); way(b, [tuple((p+o*9)[:2]), tuple((p+o*26+e*8)[:2]), tuple((p+o*48+e*20)[:2])], 6)
    if not wet: b.ball((-56, 4, -2), (18, 30, 11), SAND, flow=(1, 0, 0), group='drift')
    else:
        for _ in range(420): a, r = g.uniform(0, TAU), g.uniform(16, O); z = 11+(r-I)*.44; q = v3(np.cos(a)*r, np.sin(a)*r*.96, z); b.hair([q, q+[1.4, 0, 2.2], q+[4.4, g.normal(), 2.6]], .55, BLADE[int(g.integers(4))])
        blooms(b, [v3(np.cos(a)*r, np.sin(a)*r*.96, 12+(r-I)*.44) for a in A[::3] for r in (20, 31, 41)], g, 130, 5, (0xF7F0DE, 0xF2C84B, 0xC98BC0), 1.5); [beans(b, (np.cos(a)*(O+9), np.sin(a)*(O+9)*.96, 0), g, 19, 3.6) for a in np.radians((-125, -105, -82, -66))]


def works(b, wet, g):
    Z = 44; X = (-62, -31, 0, 31, 62)
    for y, side in ((-7.8, 'pier'), (7.8, 'pierback')):
        for x in X: b.sheet(([v3(x-6, y, Z+1), v3(x+6, y, Z+1)], [v3(x-7, y*1.1, 0), v3(x+7, y*1.1, 0)]), WALL, WALL, flow=(0, 0, 1), group=side)
        for x in X[:-1]: t = np.linspace(0, np.pi, 13); c = x+15.5; b.sheet(([v3(c-np.cos(q)*9.6, y, Z+1) for q in t], [v3(c-np.cos(q)*9.6, y, Z-15+11*np.sin(q)) for q in t]), WALL, WALL, flow=(1, 0, 0), group=side)
    for x in X: b.sheet(([v3(x+6, -7.8, Z+1), v3(x+6, 7.8, Z+1)], [v3(x+7, -8.5, 0), v3(x+7, 8.5, 0)]), WALL, WALL, flow=(0, 0, 1), group='pier2')
    for s in (-1, 1): b.sheet(([v3(-72, s*8.2, Z+5), v3(72, s*8.2, Z+5)], [v3(-72, s*8.2, Z), v3(72, s*8.2, Z)]), WALL, WALL, flow=(1, 0, 0), group=f'lip{s}'); b.sheet(([v3(-72, s*8.2, Z+5), v3(72, s*8.2, Z+5)], [v3(-72, s*5, Z+5), v3(72, s*5, Z+5)]), (0xDDD3C2, 0xB3A89B, 0x6B6370), flow=(1, 0, 0), group=f'top{s}')
    b.sheet(([v3(-72, 5, Z+2), v3(72, 5, Z+2)], [v3(-72, -5, Z+2), v3(72, -5, Z+2)]), SAND if not wet else WATER, flow=(1, 0, 0), group='bed')                                                        # the channel over their heads
    c = -15.5; b.sheet(([v3(c-10, -5, Z-3), v3(c+10, -5, Z-3)], [v3(c-10, -6, 0), v3(c+10, -6, 0)]), EARTH, EARTH, flow=(1, 0, 0), group='fill'); c = 15.5; b.sheet(([v3(c-10, -5, Z-3), v3(c+10, -5, Z-3)], [v3(c-10, -6, 0), v3(c+10, -6, 0)]), EARTH, EARTH, flow=(1, 0, 0), group='fill'); [b.sheet(([v3(x-3, -6.2, 32), v3(x+3, -6.2, 32)], [v3(x-3, -6.4, 24), v3(x+3, -6.4, 24)]), (0xF4C26A, 0xE39A45, 0xA6633A), group='window') for x in (-19, -11)]
    H = House(b, [(15.5, -4), (15.5, -34)], [17, 17, 17], [13, 13, 13], [34, 33, 32], TURF if not wet else LAWN, n=12); H.crest(g); H.grass(g, 90 if not wet else 170, 4.5, STRAW if not wet else BLADE); H.stones(g, 40); door(b, (18, -34, 0), (1, 0), (0, -1), 24, 11); way(b, [(18, -42), (44, -54), (74, -60)])
    H.rope(g, (.3, .75)) if not wet else None
    for _ in range(130): x = X[int(g.integers(5))]+g.uniform(-6, 6); b.dab((x, -8.6, g.uniform(1, Z-8)), g.uniform(1.4, 2.6), (0xDDD3C2, 0x7C7278, 0xB5A999)[int(g.integers(3))], v3(0, -1, 0), .9)
    for i in range(9): b.ball((66+g.normal()*7, g.normal()*8-3, 1.5), g.uniform(2.4, 5), WALL, group=f'ruin{i % 3}')
    if wet:
        for y in np.linspace(-4, 4, 9): b.hair([(72, y, Z+2), (77, y, Z-4), (79, y, 20), (79.5, y, 1)], 1.6, (0xBFE0E2, 0x7FB7C2, 0xE9F5F2)[int(g.integers(3))])
        b.ball((82, -4, 0), (15, 13, .7), WATER, group='pool'); [beans(b, (x, -10, 0), g, h, 3.2) for x, h in ((-31, 34), (-62, 22), (-4, 26))]; blooms(b, [(82, -16, 1), (94, -4, 1), (72, -18, 1)], g, 24, 3, (0xF2C84B, 0xF7F0DE), 1.4)


# ---- what stands between them

def scales(b, wet, g):
    for j, y in enumerate((-26, -9, 8, 25)):
        for x in (-34, -12, 10, 32): X = x+(11 if j % 2 else 0); row(b, [(X+np.cos(a)*8.4, y+np.sin(a)*8) for a in np.linspace(1.75, 4.55, 11)], g, 2.2, 3); b.ball((X, y, -.2), (6.2, 6, .7), EARTH, group='pit'); (clump(b, (X-1, y, 3), 3, g, 3, .7, ((0x9A9358, 0x6D6E48, 0x3E4240),), stream=.3) if not wet else (clump(b, (X, y, 6.5), 5.6, g, 7, .75, stream=.6), blooms(b, [(X, y-3, 8), (X+4, y, 7)], g, 8, 2.4, (0xE8573F, 0xF7E9DA), 1.2)))


def well(b, wet, g):
    b.ball((-3, 4, -2), (34, 28, 9), EARTH if not wet else LAWN, group='heap'); b.ball((-3, 0, 1), (17, 14, 7.6), PATHWAY if not wet else GREEN[1], group='heap2'); A = np.linspace(0, TAU, 20); [row(b, [(np.cos(a)*9.4, np.sin(a)*8.4-3) for a in A], g, 0.01)]
    for k in range(3): [b.ball((np.cos(a+k*.15)*9.4, np.sin(a+k*.15)*8.6-3, 8+k*2.6), (2.5, 2.2, 1.6), WALL, group=f'rim{(i+k) % 3}') for i, a in enumerate(A[:-1])]
    b.ball((0, -3, 12.4), (7.6, 6.9, .6), NIGHT if not wet else WATER, group='hole'); f = v3(24, 8, 34)
    for s in (-1, 1): b.limb((24+s*3.4, 8, 0), (24-s*.8, 8, 37), 1.6, 1.2, WOOD, group='fork')
    tip = v3(-1, -3, 62) if not wet else v3(-3, -4, 45); back = f+(f-tip)*.55; b.tube([back, f, (f+tip)/2+[0, 0, 1], tip], (2., 1.7, 1.3, .7), WOOD, n=14, group='beam'); b.tube([f*.4+tip*.6+[0, 0, 1.6], tip+(tip-f)*.22+[0, 0, .6]], (.9, .5), DEAD, n=5, group='longer'); [b.tube([f*(1-t)+tip*t+[0, -1.7, 0], f*(1-t)+tip*t+[0, 1.7, .6]], (.7,), ROPE, n=3, group='bind') for t in (.62, .7, .78)]; tip = tip+(tip-f)*.22      # made longer again and again, as the water went down
    b.ball(back+[0, 0, -4], (4.6, 4.2, 5.4), WALL, group='weight'); b.limb(back, back-[0, 0, 3], .7, .7, ROPE); down = v3(tip[0], tip[1], 13 if not wet else 17); b.limb(tip, down, .42, .42, ROPE, group='rope'); wet and b.limb(down-[0, 0, 4], down, 2.4, 2.9, WOOD, group='pail')
    if not wet:
        for i in range(7): b.tube([(38+np.cos(a)*7, -18+np.sin(a)*5, 1+i*1.05) for a in np.linspace(0, TAU, 14)], (.85,), (0xC9AE80, 0xA08660, 0x5F4F48), n=26, group=f'coil{i % 2}')                                        # so much rope, and still too short
        b.limb((52, -8, 2), (56, -8, 7), 2.6, 3.2, WOOD, group='pail'); way(b, [(4, -20), (26, -36), (56, -44)], 4)
    else: beans(b, (27, 8, 0), g, 30, 3); blooms(b, [(-20, -14, 5), (-8, -18, 4), (14, -16, 4), (-26, 4, 5)], g, 60, 4, (0xF2C84B, 0xF7F0DE), 1.3); b.ball((52, -16, 1.6), (9, 4.6, 2.6), WALL, group='trough'); b.ball((52, -16, 3.9), (7.6, 3.4, .6), WATER, group='troughwater')


def harp(b, wet, g):
    P = [(-46, 18), (-24, -14), (-2, 18), (20, -14), (42, 18)]
    for i, (x, y) in enumerate(P): b.limb((x, y, 0), (x+2, y, 40), 1.5, 1., WOOD, group='pole'); row(b, [(x-3, y-2), (x+3, y-2)], g, 2.4, 2)
    for (x0, y0), (x1, y1) in zip(P[:-1], P[1:]):
        p, q = v3(x0, y0, 0), v3(x1, y1, 0); b.limb(p+[2, 0, 38], q+[2, 0, 38], .9, .9, WOOD, group='top'); b.limb(p+[0, 0, 5.5], q+[0, 0, 4], 1.9, 1.9, WOOD, group='gutter')
        for t in np.linspace(.05, .95, 17):
            a, c = p*(1-t)+q*t+[2, 0, 38], p*(1-t)+q*t+[0, 0, 6]
            b.hair([a, (a+c)/2+[4 if not wet else 1.5, 0, 0], c], .75, (0xF6EEDC, 0xDCCFB8, 0xC6B8A6)[int(g.integers(3))])
            if not wet: [b.dab(a*(1-k)+c*k+[(4*4*k*(1-k)), -.3, 0], .95, 0x7FB4C6, None, .1) for k in g.uniform(.15, .95, 2)]
            elif g.random() < .8: h = g.uniform(14, 34); [b.ball(c*(1-z/32)+a*(z/32)+[1.5, 0, 0], (2.5, 1.7, 1.7), GREEN[int(g.integers(3))], group='leaf') for z in np.arange(1, h, 2.6)]
        if wet: blooms(b, [p*(1-t)+q*t+[2, -2, z] for t in (.2, .5, .8) for z in (12, 22, 30)], g, 26, 3, (0xE8573F, 0xF7E9DA), 1.3)
    for x, y in ((-24, -21), (20, -21)): b.limb((x, y, 0), (x, y, 6), 4.6, 3.6, EARTH, group='jar'); b.ball((x, y, 9), (3.4, 3.2, .7), WATER, group='jarwater')


def rack(b, wet, g):
    for x in (-30, -10, 10, 30):
        for y in (-9, 9): b.limb((x, y, 0), (x+1.5, y, 35), 1.5, 1.2, WOOD, group='pole')
        b.limb((x+1, -25, 25), (x+1, 25, 25), 1.1, 1.1, WOOD, group='arm')
    roof = TURF if not wet else LAWN; z = lambda v: 34+8*(1-abs(v))
    for x0 in range(-37, 38, 25): b.sheet(([v3(x0, 11, 34), v3(x0+25, 11, 34)], [v3(x0, 0, 42), v3(x0+25, 0, 42)]), roof, roof, flow=(.2, -.8, 0), group='roof'); b.sheet(([v3(x0, 0, 42), v3(x0+25, 0, 42)], [v3(x0, -11, 34), v3(x0+25, -11, 34)]), roof, roof, flow=(.2, -.8, 0), group='roof')
    for x in np.arange(-36, 38, 3.8): b.ball((x, 0, 42.4), (2.1, 1.5, 1.2), WALL, group='crest')
    for _ in range(90 if not wet else 190): x, v = g.uniform(-36, 37), g.uniform(-1, 1); q = v3(x, v*11, z(v)); l = g.uniform(3, 5); b.hair([q, q+[l*.3, 0, l*.5], q+[l, g.normal(), l*.5]], .5, (STRAW if not wet else BLADE)[int(g.integers(4))])
    for y in (-24, -17, 17, 24):
        b.limb((-34, y, 25), (36, y, 25), .8, .8, WOOD, group='bar')
        for x in np.arange(-31, 34, 3.6):
            if not wet: twigs(b, (x, y-.8, 25), (.7, 0, -1), g, 8, 10, (0xD8BC70, 0x8F8A56, 0xA8789A, 0xE6D294), .6, .16); b.ball((x, y, 24.6), (1.2, 1.1, 1.3), ROPE, group='tie')      # bundles of heather and grass, and the wind lifts them
            else: q = v3(x, y-.8, 24.6); b.limb(q, q+[3, 0, -7], 1.2, 1.8, (0xE6ECE8, 0xAFC2C8, 0x5E7480), group='fish'); b.limb(q+[3, 0, -7], q+[4, 0, -9.6], .5, 1.6, (0xC3D0D0, 0x8197A0, 0x4F6370), group='tail')
    if not wet: [b.ball((x, y, 1.6+k*2.8), (3.6, 2.2, 1.5), (0x7C5E4C, 0x553F3B, 0x342A30), group=f'peat{(i+k) % 2}') for k in range(3) for i, x in enumerate(np.arange(-24+k*2, 26-k*2, 7)) for y in (-3, 3)]
    way(b, [(44, -18), (60, -30), (76, -36)], 4)


def rope_way(b, wet, g):
    P = [(-58, 14), (-36, 4), (-13, 7), (10, -4), (33, -1), (56, -13)]; way(b, [(x+3, y-9) for x, y in P], 4.6, PATHWAY if not wet else (0xD9C99A, 0xC3AE7C, 0x8B7C60)); tops = []
    for i, (x, y) in enumerate(P): h = 19+g.normal(); q = v3(x+6, y, h); b.tube([(x, y, 0), (x+1, y, h*.5), q, (x+8.6, y, h+3)], (1.6, 1.4, 1.1, .8), WOOD if not wet else LIVE, n=9, group='post'); row(b, [(x-4, y-1.6), (x-1, y-3), (x+3, y-2)], g, 2.5, 2); tops.append(q-[1, 1.2, 2]); b.tube([q+[-2.4, -1, -2.6], q+[.2, -1.7, -2], q+[.4, 1.3, -1.6]], (.9,), ROPE, n=6, group='knot')
    for p, q in zip(tops[:-1], tops[1:]):
        b.tube([p, (p+q)/2+[2.5, 0, -3.8], q], (.8,), (0xC9AE80, 0x9C8160, 0x5A4A44), n=16, group='line')
        for t in (.3, .5, .7) if not wet else (): c = p*(1-t)+q*t+[2, 0, -3.4]; b.sheet(([c, c+[0, 0, -.2]], [c+[7, .5, -.6], c+[7.4, .6, -2.6]]), (0xE07A35, 0xC95F2A, 0x8A3E2C) if t == .5 else WOOL, group=f'rag{t}')      # rags show the wind, and one hears them in a storm
    if wet:                                                                                             # the posts were cut from willow, and they have leaves again
        for q in tops: clump(b, q+[4, 0, 8], 6.4, g, 8, .62, stream=.9); twigs(b, q+[1, 0, 4], (1, 0, .5), g, 8, 10, 0x7C7A48, .5, .5)
        blooms(b, [(x+8, y+7, 1) for x, y in P]+[(x, y-16, 1) for x, y in P], g, 60, 4, (0xF2C84B, 0xF7F0DE), 1.2)


def snail(b, wet, g):
    A = np.linspace(-.35, TAU*1.62, 74); r = 15+4.6*A; pts = [(np.cos(a)*q, np.sin(a)*q*.9) for a, q in zip(A, r)]
    for i in range(0, 73, 9): row(b, pts[i:i+11], g, 3., 5 if i > 25 else 4, name=f'w{i % 2}')
    b.ball((2, 5, 1), (11, 8, 3), (0xE2C987, 0xC9A864, 0x8A6E4C), group='hay'); blades(b, (2, 5, 3), g, 60, 6, STRAW, (5, 4), .3, .6); b.ball((9, -9, 1.3), (5.4, 3, 2.2), WOOD, group='trough'); b.ball((9, -9, 3.1), (4.3, 2.1, .5), NIGHT if not wet else WATER, group='troughin'); b.limb((-7, -3, 0), (-6.5, -3, 13), 1.2, 1., WOOD, group='post'); b.tube([(-6.6, -3.6, 10), (-3, -6, 3), (1, -5, 1.2)], (.45,), ROPE, n=8, group='tether')
    if not wet: b.ball((-58, 0, -2), (15, 30, 9), SAND, flow=(1, 0, 0), group='drift')
    else:
        for i in range(4, 73, 5): x, y = pts[i]; clump(b, (x, y, 15), 4.4, g, 4, .6, stream=.6)
        blades(b, (0, 0, 0), g, 90, 6, BLADE, (9, 7), .5, .6); blooms(b, [(*pts[i], 17) for i in range(6, 73, 6)], g, 70, 3.4, (0xF7F0DE, 0xE9A3C4), 1.3)


WHO = [  # what, name, where the wind goes, what they did when it got dry, what they change when the water is back, why I would keep it, where Taper stands and looks
    (prow, 'Prow', 'wind: a point splits it. At night the wide end needs a wall', 'dry: the turf died, so ropes and stones hold it down', 'wet: the roof is a garden, the ropes are gone', 'An arrow. From above one sees at once where the wind is', (54, -34, -30)),
    (steps, 'Down the steps', 'wind: over a flat lid. The way down on that side lies under boards', 'dry: they dug, always after the damp', 'wet: water in the lower room, so they live on the roof', 'What was a refuge is a well, and the roof becomes a house', (64, -20, -40)),
    (hand_in_hand, 'Hand in hand', 'wind: the smallest goes first, each shelters the next', 'dry: moved together, one fire is enough for all', 'wet: each has its own smoke again', None, (54, -50, -30)),
    (sheep, 'The sheep first', 'wind: hits the end where the sheep are, one door is always shut', 'dry: no wood to burn, the sheep are the stove', 'wet: the sheep are out, their yard is a meadow', None, (44, -44, -30)),
    (bowl, 'The bowl', 'for everybody. Wind: slides over a flat rim', 'dry: the roof falls to the middle, for one drop of rain', 'wet: the middle is full, and shines', 'A house that waits for rain, and one sees it from above', (70, -50, -30)),
    (works, 'Under the channel', 'wind: goes through the open arches', 'dry: no water came, so people moved in', 'wet: it runs over their heads again, and they stay', None, (46, -56, -30)),
    (scales, 'Scales', 'wind: one wall for each plant', 'dry: water only for what is worth a wall', 'wet: the beans are higher than their walls', None, (62, -34, -30)),
    (well, 'Always longer', 'wind: the old earth lies round it like a wall', 'dry: a longer beam, a longer rope, still too short', 'wet: the beam bows again', None, (62, -34, -30)),
    (harp, 'Harp', 'wind: goes through, and leaves its dew on the wool', 'dry: some drops each morning, into two jars', 'wet: beans climb up the threads', 'It turns the wind into water, and one could hear it', (56, -26, -30)),
    (rack, 'Let it in', 'wind: may come in, there are no walls', 'dry: grass, heather and peat for the winter', 'wet: fish', None, (62, -34, -30)),
    (rope_way, 'Hold on', 'wind: here nobody is out of it, so there is a rope', 'dry: on days with sand one sees only the rope', 'wet: the posts were willow, and have leaves', 'The way itself wakes up. One has held on to it all the time', (14, -24, 30)),
    (snail, 'Snail', 'wind: may turn as it likes, it never gets in', 'dry: for the goat, because she is the last that gives milk', 'wet: the wall is a hedge', None, (62, -36, -30)),
]
PAGES = (('Houses that have learned the wind', range(0, 6), 'houses'), ('What people have put between them', range(6, 12), 'between'))
TONE = 0xEADFC6


def against_the_sky(p, f, far, dice, k=1.75, tall=150):
    """One tone, no light: whatever cannot be read here is lost from far away"""
    W = p.im.shape[1]; b = Bodies(); g = np.random.default_rng(dice); f(b, False, g); far(b, None, g); v = Seen(b, (W, tall), k, (.5, .86), 4, far=400, near=0); m = gaussian_filter((v.what > 0).astype(np.float32), .7); y = 26; low = int(tall*.86)
    for q in range(6): x = np.linspace(40+30*(q % 3), W-60-40*(q % 2), 12); p.stroke(np.c_[x, np.full(12, y+18+q*20.)], 13., (0xC9D3CF, 0xD9DCD2)[q % 2], dry=.9, tooth=.5, streak=.06, pick=.2)
    for h in b.hairs:
        q = np.array([v.on(a)[:2] for a in h[0]]); p.stroke(q+[0, y], max(h[1]*k*.5, .9), 0x5E5560, dry=.1, tooth=.05)
    c = hand.rgb(0x5E5560)*(1+.06*(p.rng.random((tall, W, 1))-.5)); m[low:] = 0; p.im[y:y+tall] = p.im[y:y+tall]*(1-m[..., None])+c*m[..., None]
    p.stroke(np.c_[np.linspace(30, W-30, 14), y+low+p.rng.normal(size=14)*.8], 2.6, 0x5E5560, dry=.7, tooth=.4)


def paint(f, T, m, i, dice=500, far=None):
    """f puts it there, T is where Taper stands and looks, m is side, dry or wet. far: whatever else stands against the sky when one is still a long way off, small above the picture from the side"""
    b = Bodies(); b.deep = 2.4; f(b, m == 'wet', np.random.default_rng(dice+i)); big = m == 'side'
    W, H, pitch = (680, 660, 13) if big else (1200, 680, 56); c, n = np.cos(np.radians(pitch)), np.sin(np.radians(pitch)); d = Bodies(); f(d, False, np.random.default_rng(dice+i))
    if not big: taper(b, T[0], T[1], looks=T[2]); taper(d, T[0], T[1], looks=T[2])
    P = np.array([(p[0]+s*r, -(p[1]*n+p[2]*c)+s*min(r, 14)) for p, _, r, k, _ in d.balls for s in (-1, 1) if d.stuff[k-1][1] not in ('way', 'drift')]+[(p[0], -(p[1]*n+p[2]*c)) for o in d.limbs for p in o[:2]]+[(p[0], -(p[1]*n+p[2]*c)) for h in d.hairs for p in h[0]]+[(p[0], -(p[1]*n+p[2]*c)) for o in d.sheets for p in o[:3]])
    lo, hi = P.min(0), P.max(0); k = min((W-90)/(hi[0]-lo[0]), (H-110-(190 if far and big else 0))/(hi[1]-lo[1]), 11); at = (.5-(lo[0]+hi[0])/2*k/W, (.5 if not big else .55 if far is None else .6)-(lo[1]+hi[1])/2*k/H)
    p = Paper(W, H, TONE, 70+i+dice-500); v = Seen(b, (W, H), k, at, pitch, far=150 if not big else 70, near=150, light=(-.5, -.5, .72)); wet = m == 'wet'
    s = hand.shorn(v, hand.grass(v, p.rng, 260, tall=6.5, near=70, far=80, wide=110, where=lambda x, y: .95 if np.sin(x*.06+y*.08+i) > -.05 else .12))
    hand.gouache(p, v, stalks=s, sky=0xB9C6C4 if big else None, blades=(0xB99A4E, 0xD9BE74, 0x8F7A46) if not wet else (0x8FA64C, 0xB4C065, 0x6E8A45), ground=(0xCDB077, 0xB8935A, 0xE0C891) if not wet else (0xA9AE68, 0x8A8F56, 0xC6C184))
    if far and big: against_the_sky(p, f, far, dice+i)
    r = np.clip(p.im/p.bare, 0, 1.16); yy, xx = np.mgrid[0:H, 0:W]; q = np.clip(np.minimum.reduce([xx, yy, W-1-xx, H-1-yy])/40, 0, 1); r = 1+(r-1)*(q*q*(3-2*q))[..., None]
    return r if big else np.asarray(Image.fromarray((r*200).astype(np.uint8)).resize((W//2, H//2), Image.LANCZOS)).astype(np.float32)/200


def picture(what): i, m = what; return paint(WHO[i][0], WHO[i][-1], m, i)


if __name__ == '__main__':
    pick = [int(a)-1 for a in sys.argv[2:]] or list(range(len(WHO))); todo = [(i, m) for i in pick for m in ('side', 'dry', 'wet')]
    with cf.ProcessPoolExecutor(2) as ex: r = dict(zip(todo, ex.map(picture, todo)))
    from sheet import page
    for title, who, end in PAGES:
        cells = [(i+1, WHO[i][1:6], [r[i, m] for m in ('side', 'dry', 'wet')]) for i in who if i in pick]
        if cells: page(f'{sys.argv[1]}-{end}.png', title, 'From the ground, as the game sees it, and below that after the water, when people have changed it. By day the wind comes from the left.', cells, min(3, len(cells)), TONE, 1340, '')
