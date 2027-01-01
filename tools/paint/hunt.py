"""python tools/paint/hunt.py OUT.png [strips]: how the three pairs hunt at night, one strip for each, because each has its own ground. In chalk, from the game's camera, in true sizes.

The numbers are those of `game/rules/wolves.cpp`: it sees 82 far at night, circles at 82, gets ready within 60 for 0.42 seconds, and leaps 62 far. The old channel is 48 wide and 24 deep.
Orange is what gives them away, blue is the way out, white dashes are where somebody comes from. At night the wind blows to the left. Taper is 22 high.
"""
import concurrent.futures as cf
import sys

import numpy as np
from PIL import Image, ImageDraw

import hand
from brush import Paper, curve, letters
from people import BRIM, LINING, taper
from shape import Bodies, Seen
from thirst import sleeper
from what_grows import v3

NIGHT, SIGN, OUT, PALE, DARK = 0x7A7488, 0xFF9A3C, 0x9BE3E0, 0xF3E9D6, 0x2A2634
ROCK, ROCK2, EARTH, SAND, MUD = (0xD6CFCB, 0x8E8792, 0x3A3546), (0xC4BCBC, 0x77707F, 0x322D3D), (0xA79FA6, 0x6B6476, 0x2D2838), (0xE6DAD0, 0x9A909C, 0x4A4356), (0x5A5468, 0x3C374A, 0x211D2B)
W, H, K = 920, 700, 4.7


def flat(b, P, z, col, group, flow=(1, 0, 0)):
    """A piece of ground at its own height, from a fan of points"""
    P = [v3(x, y, z) for x, y in P]; m = np.mean(P, 0); n = len(P)
    for i in range(n): b.sheet(([P[i], P[(i+1) % n]], [m, m+[.01, 0, 0]]), col, col, flow=flow, group=group)


def side(b, a, c, low, high, col, group):
    b.sheet(([v3(*a, high), v3(*c, high)], [v3(*a, low), v3(*c, low)]), col, col, flow=(0, 0, 1), group=group)


class Marks:
    """What is only drawn: ways, sounds, and what falls"""
    def __init__(s): s.m = []
    def way(s, P, col=PALE, tip=False, w=1.1, gap=True): s.m.append(('way', P, col, tip, w, gap)); return s
    def ring(s, c, r, col=PALE, w=.7, a=(0, 6.2832)): t = np.linspace(*a, 60); s.m.append(('way', [(c[0]+np.cos(q)*r, c[1]+np.sin(q)*r, .3) for q in t], col, False, w, True)); return s
    def sound(s, c, n=3, r=6, col=SIGN):
        for i in range(n): t = np.linspace(-.7, .7, 7)+np.pi/2; s.m.append(('line', [(c[0]+np.cos(q)*(r+i*5), c[1], c[2]+np.sin(q)*(r+i*5)) for q in t], col, 1.3))
        return s
    def grit(s, a, c, low, g, n=34, col=SIGN):
        for _ in range(n): q = v3(*a)+(v3(*c)-v3(*a))*g.random(); z = low+(q[2]-low)*g.random(); s.m.append(('line', [(q[0], q[1], z), (q[0]+g.normal()*.3, q[1], z-g.uniform(1, 2.6))], col, g.uniform(.8, 1.7)))
        return s
    def lines(s, P, col, w): s.m.append(('line', P, col, w)); return s
    def draw(s, p, v):
        k = v.k
        for kind, P, col, *o in s.m:
            q = np.array([v.on(a)[:2] for a in P])
            if kind == 'line': p.chalk(q, o[0]*k, col, load=1.1, tooth=.45); continue
            tip, w, gap = o; c = curve(q, 4.); d = np.r_[0, np.cumsum(np.hypot(*np.diff(c, axis=0).T))]; L, G = (3.2*k, 2.4*k) if gap else (d[-1], 1); t = 0
            while t < d[-1]-L*.4: j = (d >= t) & (d <= t+L); (p.chalk(c[j], w*k, col, load=1.15, tooth=.4, press=(.9, 1, .9)) if j.sum() > 1 else None); t += L+G
            if tip: e = c[-1]; f = e-c[-min(8, len(c))]; f = f/(np.hypot(*f)+1e-9)*4.6*k; [p.chalk([e+f*.25, e-f*.75+np.array([-f[1], f[0]])*u], w*k*1.3, col, load=1.2, tooth=.35) for u in (-.6, .6)]


# ---- the bridge over the old channel. One lies above, the other comes from behind

def channel(b, g):
    for s in (-1, 1):
        for x0, y0, x1, y1 in ((-130, -120, -24, 90),) if s < 0 else ((24, -120, 130, -38), (24, -14, 130, 90), (46, -38, 130, -14)): flat(b, [(x0, y0), (x1, y0), (x1, y1), (x0, y1)], 24, EARTH, 'quiet', (1, .1, 0))
        for i, y in enumerate(np.arange(-114, 88, 11.)):
            if s > 0 and -38 < y < -14: continue
            side(b, (s*24, y), (s*24, y+10.4), 0, 24, (ROCK, ROCK2)[i % 2], f'w{i % 4}{s}'); b.ball((s*26, y+5, 24), (3.6, 5.4, 1.8), (ROCK, ROCK2)[i % 2], rot=(g.uniform(-9, 9), 0, 0), group=f'top{i % 3}{s}')
    for i in range(4): z = 5+i*6; b.sheet(([v3(18+i*7, -14, z), v3(18+i*7, -37, z)], [v3(26+i*7, -14, z), v3(26+i*7, -37, z)]), ROCK, ROCK, flow=(0, 1, 0), group=f'step{i}'); b.sheet(([v3(18+i*7, -37, z), v3(18+i*7, -14, z)], [v3(18+i*7, -37, z-6), v3(18+i*7, -14, z-6)]), ROCK2, ROCK2, flow=(0, 1, 0), group=f'rise{i}')      # where the wall has come down, large stones like steps


def bridge(b):
    for i, y in enumerate((12, 20, 28)): b.sheet(([v3(-31, y+7.4, 29), v3(31, y+7.4, 29)], [v3(-31, y, 29), v3(31, y, 29)]), (ROCK, ROCK2)[i % 2], None, flow=(1, 0, 0), group=f'deck{i}')
    b.sheet(([v3(-31, 12, 29), v3(31, 12, 29)], [v3(-31, 12, 24), v3(31, 12, 24)]), ROCK2, None, flow=(1, 0, 0), group='edge'); b.sheet(([v3(-24, 12.5, 24), v3(24, 12.5, 24)], [v3(-24, 12.5, 0), v3(24, 12.5, 0)]), (0x2A2634, 0x211D2B, 0x16131E), None, flow=(1, 0, 0), group='under')
    for y in (35.4,):
        for x in np.arange(-28, 30, 9.): b.ball((x, y, 30), (4.4, 2, 2.4), ROCK, group='kerb')


def road(m):
    """The old road, worn and pale, on both sides of the bridge"""
    for s in (-1, 1): [m.lines([(s*33, y, 24.4), (s*60, y+2, 24.4), (s*98, y+5, 24.4)], PALE, w) for y, w in ((13, .6), (19, 1.5), (27, 1.6), (34, .6))]


def on_bridge(b, x=0, up=0., yaw=-90, y=23): b.put(0, 0, 29); sleeper(b, x, y, 2, np.random.default_rng(5), yaw, up); b.back()


def b1(b, m, g): channel(b, g); bridge(b); on_bridge(b, 2, 0, 180); taper(b, 2, -62, looks=180, wind=(-1, 0)); m.way([(4, -112, .3), (3, -92, .3), (2, -74, .3)])


def b2(b, m, g): channel(b, g); bridge(b); on_bridge(b, 2, .6, 180); taper(b, 2, -38, looks=180, wind=(-1, 0)); m.grit((-14, 11, 25), (12, 11, 25), 2, g); m.sound((2, 23, 48)); sleeper(b, -3, -98, 0, g, 90, 1.)


def b3(b, m, g): channel(b, g); bridge(b); on_bridge(b, 0, 1., -90, 26); taper(b, 3, -20, looks=20, wind=(-1, 0), arm='hat'); sleeper(b, -1, -72, 0, g, 88, 1.); m.way([(-3, -116, .3), (-2, -98, .3)]); m.sound((-1, -72, 24), 2, 8)


def b4(b, m, g):
    channel(b, g); bridge(b); taper(b, -4, -34, looks=160, wind=(-1, 0)); b.put(0, 0, 11); sleeper(b, 2, 0, 2, np.random.default_rng(5), -96, 1.); b.back(); sleeper(b, -3, -86, 0, g, 88, 1.); m.way([(0, 26, 48), (1, 14, 46), (2, 4, 36)], PALE, True)
    for a in np.linspace(3.5, 5.9, 9): m.lines([(2+np.cos(a)*16, -4+np.sin(a)*16, .5), (2+np.cos(a)*23, -4+np.sin(a)*23, .5)], PALE, 1.)


def b5(b, m, g):
    channel(b, g); bridge(b); sleeper(b, -3, -22, 2, np.random.default_rng(5), 62, 1.); sleeper(b, -2, -74, 0, g, 80, 1.); b.put(0, 0, 29); taper(b, 8, 20, looks=-14, wind=(-1, 0)); b.back(); m.way([(0, -40, .5), (14, -30, 1), (30, -26, 14), (46, -24, 26), (54, -4, 26), (48, 16, 28), (22, 22, 30)], OUT, True, 1.5)


# ---- the sand below the wall. One shows itself upwind, the other waits where it is calm

def sand(b, g, trap=True, still=True):
    X = np.arange(-120, 121, 17.)
    for i, x in enumerate(X[:-1]):
        for k, (z0, z1) in enumerate(((0, 13), (13, 27), (27, 40))): o = (k % 2)*8; side(b, (x+o, 47-k*0.), (x+o+16.2, 47), z0, z1-.5, (ROCK, ROCK2, EARTH)[(i+k) % 3], f'c{(i+2*k) % 5}')
    flat(b, [(-130, 47), (130, 47), (130, 90), (-130, 90)], 40, EARTH, 'heath')
    for x, y, r, h in ((88, 27, 15, 10), (44, 32, 13, 9), (-84, 20, 15, 10), (-36, -58, 15, 8), (74, -62, 15, 8)):      # every heap has its tail on the side to which the wind goes
        for t in np.linspace(0, 1, 9): b.ball((x-r*3*t**1.15, y-2*t, -.6*t), (r*(1-.45*t), r*.8*(1-t)**.8+.8, h*(1-t)**.9+.5), SAND, flow=(1, .15, 0), group='heap')


def ripples(m, g, n=46, off=()):
    for _ in range(n):
        x, y = g.uniform(-95, 95), g.uniform(-88, 38)
        if any(np.hypot(x-a, y-c) < 26 for a, c in off): continue
        m.lines([(x, y-5, .3), (x-2, y, .3), (x+.4, y+5, .3)], PALE, .45)


def wind(m, g, n=9):
    for _ in range(n): x, y, l = g.uniform(-60, 95), g.uniform(-90, 30), g.uniform(16, 34); m.lines([(x, y, 5), (x-l*.5, y+1.4, 6), (x-l, y, 5)], PALE, .4)


def s1(b, m, g): sand(b, g); sleeper(b, -36, 22, 3, g, 0, 0); sleeper(b, 74, -14, 1, g, 180, 1.); taper(b, 14, -40, looks=80, wind=(-1, 0)); ripples(m, g, off=((-36, 22),)); wind(m, g)


def s2(b, m, g): sand(b, g); sleeper(b, -36, 22, 3, g, 0, 0); sleeper(b, 62, -14, 1, g, 180, 1.); taper(b, 4, -22, looks=250, wind=(-1, 0)); ripples(m, g, off=((-36, 22),)); m.lines([(-36+27*np.cos(t), 21+19*np.sin(t), .5) for t in np.linspace(2.3, 4.5, 14)], SIGN, 1.4);


def s3(b, m, g): sand(b, g); sleeper(b, -36, 22, 3, g, 0, 0); sleeper(b, 42, -12, 1, g, 172, 1.); taper(b, -10, 6, looks=285, wind=(-1, 0)); ripples(m, g, 30, off=((-36, 22),)); m.way([(14, -40, .3), (8, -26, .3), (0, -8, .3)]); m.way([(88, -16, .3), (68, -14, .3)]); [m.ring((-10, 8), r, SIGN, .7, (0, 6.28)) for r in (13, 19)]


def s4(b, m, g):
    sand(b, g); b.put(0, 0, 7); sleeper(b, -34, 10, 3, g, -24, 1.); b.back(); sleeper(b, 34, -14, 1, g, 168, 1.); taper(b, 0, -8, looks=300, wind=(-1, 0), arm='hat'); m.way([(-62, 26, .5), (-54, 20, 12)], PALE); m.grit((-56, 14, 20), (-20, 0, 18), 1, g, 40, PALE); m.ring((0, -8), 62, SIGN, .6, (2.3, 3.6))
    for a in np.linspace(1.6, 4.6, 10): m.lines([(-36+np.cos(a)*27, 18+np.sin(a)*18, .5), (-36+np.cos(a)*35, 18+np.sin(a)*24, .5)], PALE, 1.)


def s5(b, m, g): sand(b, g); sleeper(b, -14, 4, 3, g, -64, 1.); sleeper(b, 22, -14, 1, g, 215, 1.); taper(b, -52, -78, looks=300, wind=(-1, 0), blow=1.6); ripples(m, g, 24); wind(m, g, 16); m.way([(0, -10, .4), (-8, -34, .4), (-24, -56, .4), (-44, -72, .4)], OUT, True, 1.5)


# ---- the floor of the lake. Nobody has cover, and they are always on opposite sides

def lake(b, m, g, soft=(-62, -52)):
    flat(b, [(soft[0]+np.cos(t)*(46+5*np.sin(3*t)), soft[1]+np.sin(t)*(34+4*np.sin(2*t+1))) for t in np.linspace(0, 6.2832, 25)[:-1]], .25, MUD, 'mud')
    for _ in range(88):
        x, y, a = g.uniform(-100, 100), g.uniform(-96, 84), g.uniform(0, 6.28)
        for q in (0, 2.1, 4.2): r = g.uniform(5, 9); m.lines([(x, y, .3), (x+np.cos(a+q)*r*.5+g.normal()*.6, y+np.sin(a+q)*r*.5, .3), (x+np.cos(a+q)*r, y+np.sin(a+q)*r, .3)], DARK if np.hypot((x-soft[0])/46, (y-soft[1])/34) > 1 else 0x8C86A0, .42)


def trail(m, P, col=PALE):
    c = np.array(P, float); t = np.linspace(0, len(c)-1, len(c)*5); q = np.c_[np.interp(t, np.arange(len(c)), c[:, 0]), np.interp(t, np.arange(len(c)), c[:, 1])]
    for u in (-6, 6): m.lines([(x, y+u, .3) for x, y in q], col, .8)


def arc(r, a0, a1, n=9, c=(12, 4)): return [(c[0]+np.cos(np.radians(a))*r, c[1]+np.sin(np.radians(a))*r*.9) for a in np.linspace(a0, a1, n)]


def l1(b, m, g): lake(b, m, g); trail(m, [(102, 60), (86, 62), (70, 63)]); sleeper(b, 48, 62, 1, g, 180, 1.); taper(b, 12, -10, looks=165, wind=(-1, 0))


def l2(b, m, g): lake(b, m, g); sleeper(b, 6, 62, 1, g, 180, 0); trail(m, [(102, 60), (70, 63), (30, 62)]); trail(m, [(102, -34), (88, -48), (74, -60), (60, -72), (40, -84), (24, -96)], SIGN); taper(b, 12, -10, looks=180, wind=(-1, 0))


def l3(b, m, g): lake(b, m, g); m.ring((12, 2), 82, PALE, .7); q = arc(82, 128, 128)[0]; sleeper(b, *q, 1, g, 20, 1.); q = arc(80, -52, -52)[0]; sleeper(b, *q, 0, g, 130, 0); taper(b, 12, -2, looks=40, wind=(-1, 0)); P = arc(82, 80, 112, 5); m.way([(*p, .4) for p in P], PALE, True); P = arc(82, -100, -72, 5); m.way([(*p, .4) for p in P], PALE, True)


def l4(b, m, g): lake(b, m, g); b.put(0, 0, 8); sleeper(b, -16, 32, 1, g, -48, 1.); b.back(); q = arc(62, -46, -46)[0]; sleeper(b, *q, 0, g, 130, 0); taper(b, 12, -2, looks=40, wind=(-1, 0)); m.way([(-46, 66, .5), (-36, 54, 14), (-28, 44, 18)], PALE); m.ring((12, -2), 60, SIGN, .7, (1.2, 3.4)); [m.lines([(12+np.sin(np.radians(u))*t, -2-np.cos(np.radians(u))*t*.95, .4) for t in (14, 40, 66)], PALE, .5) for u in (8, 76)]


def l5(b, m, g):
    lake(b, m, g); taper(b, -76, -58, looks=60, wind=(-1, 0))
    for (x, y, yaw), i in (((-14, -38, 200), 1), ((-34, -10, 236), 0)): b.put(0, 0, -5.5 if i else -3); sleeper(b, x, y, i, g, yaw, 1.); b.back(); m.ring((x-8, y-6), 27, 0x8C86A0, .8); m.ring((x-8, y-6), 32, 0x8C86A0, .5)
    m.way([(12, -4, .5), (-4, -20, .5), (-26, -52, .5), (-54, -62, .5)], OUT, True, 1.5)


# ---- the open heath. She has slipped through between them, and they have lost her and each other. A proposal: nobody has chosen this strip

def heath(b, m, g, way=True):
    """Tufts that lean with the wind, and the one track that both of them know"""
    for _ in range(46):
        x, y = g.uniform(-100, 100), g.uniform(-100, 86)
        if abs(y-4-12*np.sin(x*.03)) > 13:
            for _ in range(4): a = g.uniform(-4, 4); m.lines([(x+a, y, .3), (x+a-1.5, y, 3), (x+a-4.5, y, g.uniform(4, 6.5))], (0xA79FA6, 0x4A4356)[int(g.integers(2))], .6)
    if way: trail(m, [(x, 4+12*np.sin(x*.03)) for x in range(-104, 105, 8)], 0xB9AFB8)


def on_way(x): return x, 4+12*np.sin(x*.03)


def r1(b, m, g): heath(b, m, g); sleeper(b, -46, 34, 3, g, -18, 1.); sleeper(b, 52, -34, 1, g, 158, 1.); taper(b, 6, -62, looks=10, wind=(-1, 0), blow=1.6); m.way([(-2, 46, .4), (2, 14, .4), (5, -18, .4), (6, -44, .4)], OUT, True, 1.5)


def r2(b, m, g): heath(b, m, g); sleeper(b, -64, 40, 3, g, 120, 1.); sleeper(b, 62, -46, 1, g, -50, 1.); m.way([(-22, 12, .4), (-34, 22, .4), (-44, 30, .4)], PALE); m.way([(20, -14, .4), (34, -26, .4), (44, -34, .4)], PALE); taper(b, -34, -74, looks=200, wind=(-1, 0))


def r3(b, m, g): heath(b, m, g); x, y = on_way(-58); sleeper(b, x, y, 3, g, 8, 1.); [m.ring((x+22, y), r, SIGN, .9, (-.75, .75)) for r in (16, 26, 36, 46)]; sleeper(b, 66, -42, 1, g, 140, 1.); taper(b, -66, -80, looks=240, wind=(-1, 0)); m.way([(-54, -76, .4), (-70, -84, .4), (-92, -92, .4)], OUT, True, 1.5)


def r4(b, m, g): heath(b, m, g); x, y = on_way(0); sleeper(b, x-10, y+15, 3, g, 4, 0); sleeper(b, x+10, y-17, 1, g, 184, 0); m.way([(-92, 2, .4), (-66, 6, .4), (-46, 14, .4)], PALE, True); m.way([(84, -44, .4), (64, -34, .4), (46, -22, .4)], PALE, True)


def r5(b, m, g): heath(b, m, g); sleeper(b, *on_way(30), 3, g, 17, 1.); sleeper(b, *on_way(-38), 1, g, 14, 1.); m.way([(62, 16, .4), (78, 14, .4), (94, 9, .4)], PALE, True)


STRIPS = (('The bridge', 'one above, one below', ((b1, 'a hill lies on a bridge'), (b2, 'grit falls, and steps behind her'), (b3, 'one drives'), (b4, 'one drops'), (b5, 'out: up the stones, and over them'))),
          ('The sand and the wall', 'one shows itself, one waits', ((s1, 'one stands in the wind'), (s2, 'one heap has no tail'), (s3, 'where it is calm her scent stays'), (s4, 'the heap gets up'), (s5, 'out: where the wind blows'))),
          ('The floor of the lake', 'always on both sides of her', ((l1, 'one, far away'), (l2, 'a hill now, but two tracks'), (l3, 'whoever is looked at lies still'), (l4, 'the other leaps'), (l5, 'out: the soft mud carries only her'))),
          ('They find each other again', 'a proposal', ((r1, 'she slips through between them'), (r2, 'each of them looks alone'), (r3, 'one blows, and the other hears it'), (r4, 'they lie down, side by side'), (r5, 'then on, one behind the other'))))


def frame(what):
    s, i = what; f = STRIPS[s][2][i][0]; g = np.random.default_rng(300+s*10); b = Bodies(); b.deep = 2.4; m = Marks(); f(b, m, g); (road, lambda m: m.lines([(x, 47, 40.5) for x in range(-110, 111, 20)], PALE, 1.1), lambda m: None, lambda m: None)[s](m); p = Paper(W, H, NIGHT, 20+s*5+i); v = Seen(b, (W, H), K, (.5, .5 if s else .56), 56, far=92, near=125, light=(.55, .35, .72), wind=(-1, 0))
    kind = lambda *names: np.isin(v.what, [i+1 for i, q in enumerate(b.stuff) if q[1] in names]); mud = kind('mud')
    if s == 0:                                                                                                             # the old channel lies deep, and it is dark in it
        for q, w in hand.pulls((v.what == 0) & (abs(v.gx) < 24.5), v.way, p.rng, least=2*K, most=9*K, long=8, enough=.9, over=.4): p.chalk(q, w, 0x25212E, load=.62, tooth=.85)
    if mud.any():                                                                                                          # it is still wet, so it is dark, and the sky lies in it
        for q, w in hand.pulls(mud, v.way, p.rng, least=2*K, most=8*K, long=8, enough=.93, over=.3): p.chalk(q, w, 0x25212E, load=.85, tooth=.6)
        for _ in range(9): y, x = np.argwhere(mud)[int(p.rng.integers(mud.sum()))]; l = p.rng.uniform(5, 15)*K; p.chalk([(x-l/2, y), (x+l/2, y+1)], .8*K, 0xA7B4C8, load=.9, tooth=.5, press=(.3, 1, .3))
    v.what[kind('quiet', 'heath', 'mud')] = 0
    if s == 0: v.shadow = v.shadow & (abs(v.gx) < 40)
    hand.chalk(p, v, loud=(LINING, BRIM), white=0xF0E6DA, black=0x25212E); m.draw(p, v)
    r = np.clip(p.im/p.bare, 0, 2.4); yy, xx = np.mgrid[0:H, 0:W]; q = np.clip(np.minimum.reduce([xx, yy, W-1-xx, H-1-yy])/36, 0, 1); return (1+(r-1)*(q*q*(3-2*q))[..., None]).astype(np.float32)


if __name__ == '__main__':
    pick = [int(a)-1 for a in sys.argv[2:]] or [0, 1, 2]; todo = [(s, i) for s in pick for i in range(5)]
    with cf.ProcessPoolExecutor(2) as ex: R = dict(zip(todo, ex.map(frame, todo)))
    row = H+190; page = Paper(60+5*(W+12), 210+len(pick)*row, NIGHT, 9); words = [(60, 74, 'How they hunt', 78, True, PALE), (62, 142, 'At night, in pairs, as the game sees them.', 36, False, PALE)]; X = 1500
    for t, c in (('what gives them away', SIGN), ('the way out', OUT), ('where somebody came from, or goes', PALE)): page.chalk([(X, 142), (X+60, 142)], 9, c, load=1.2, tooth=.3); words.append((X+76, 142, t, 36, False, PALE)); X += 130+int(letters(36).getlength(t))
    for j, s in enumerate(pick):
        y = 200+j*row; words += [(60, y+34, str(s+1), 96, True, PALE), (124, y+40, STRIPS[s][0], 56, True, PALE), (150+int(letters(56, True).getlength(STRIPS[s][0])), y+44, STRIPS[s][1], 36, False, PALE)]
        for i in range(5): x = 40+i*(W+12); page.im[y+78:y+78+H, x:x+W] *= R[s, i]; words.append((x+26, y+78+H+26, STRIPS[s][2][i][1], 38, True, PALE))
    im = Image.fromarray((np.clip(page.im, 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im)
    for x, y, t, z, head, c in words: d.text((x, y), t, font=letters(z, head), fill=((c >> 16) & 255, (c >> 8) & 255, c & 255), anchor='lm')
    im.save(sys.argv[1]); print(im.size)
