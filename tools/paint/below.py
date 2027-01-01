"""python tools/paint/below.py OUT.png NAME: the chosen ideas for the deep, painted properly. NAME: land, day, night, pool, stones, shells. A large one takes several goes: call it again until the picture is there. With `small` it is half as large, for a quick look.

All from the game's own eye: 56 degrees down, 460 away, 400 wide. Taper is 22 high. What lies far below is smaller there by itself.
"""
import sys

import numpy as np
from scipy.ndimage import map_coordinates

import deep
from brush import Paper, noise
from deep import EARTH, HEATH, MORNING, NIGHT, STRAW, View, boat, dead, level, tuft
from far import Eye, Land
from hand import mixed
from houses import LAWN, STRAW as STRAWS, TURF, House, door, row
from shape import Bodies

SMALL = 'small' in sys.argv
W, H = (800, 448) if SMALL else (1600, 896)
U = W/400
deep.W, deep.H = W, H
FINE = ((46, 7, .6), (18, 2.6, .5), (7, 1.3, .5)) if SMALL else ((86, 11, .6), (34, 4, .5), (13, 2, .5), (5, 1.3, .5))
deep.SIZES = FINE


def grid(n, cell, seed=1, north=0):
    yy, xx = np.mgrid[0:n, 0:n]*cell-n*cell/2; yy += north; return xx, yy, lambda size, k: noise((n, n), size/cell, np.random.default_rng(seed*100+k))


def lumps(x, pts): return np.interp(x, [p[0] for p in pts], [p[1] for p in pts])


def heath_floor(xx, yy, s, path=None):
    """Dry grass, heather, bare earth, and where people walk it is worn"""
    a, b = s(70, 1)[..., None], s(26, 2)[..., None]; c = np.array((.74, .62, .40))*(.86+.24*b); m = np.clip((a-.52)*7, 0, 1); c = c*(1-m)+np.array((.55, .44, .43))*(.85+.3*b)*m; m = np.clip((s(44, 3)[..., None]-.64)*9, 0, 1); c = c*(1-m)+np.array((.62, .48, .36))*m
    if path is not None: d = np.min([np.hypot(xx-x, (yy-y)) for x, y in path], 0); m = np.clip((8+9*s(20, 4)-d)/6, 0, 1)[..., None]; c = c*(1-m)+np.array((.80, .69, .51))*(.90+.16*b)*m
    return c


def line(P, n=60): P = np.array(P, float); t = np.linspace(0, len(P)-1, n); return np.c_[np.interp(t, np.arange(len(P)), P[:, 0]), np.interp(t, np.arange(len(P)), P[:, 1])]


def drift(high, s, o, cell, much=.72, least=.56, free=()):
    """Haze that lies in bands at one height between the edge and the ground below. free: where one looks through"""
    N = s(90, 31)
    def veil(P, K, e):
        k = (high-e.at[2])/np.minimum(P[..., 2]-e.at[2], -1.); x, y = e.at[0]+(P[..., 0]-e.at[0])*k, e.at[1]+(P[..., 1]-e.at[1])*k; a = map_coordinates(N, [(y*1.5+x*.35-o[1])/cell, (x*.42-o[0])/cell], order=1, mode='reflect'); a = np.clip((a-least)/.13, 0, 1)
        for u, v, r in free: a = a*np.clip((np.hypot(x-u, (y-v)*1.4)-r)/60, 0, 1)
        return np.where((K > 0) & (P[..., 2] < high), a*a*(3-2*a)*much, 0)
    return veil


def small_tree(v, x, y, z, r, c, g):
    """So far below that three dabs are a tree"""
    if not v.free((x, y, z+4)): return
    X, Y, q = v.e.on((x, y, z)); a = max(float(v.haze(x, y, z)), float(v.veil[min(max(int(Y), 0), H-1), min(max(int(X), 0), W-1)])*.9); r *= q; f = lambda c: mixed(c, v.col, a*.85); w = lambda: g.uniform(.8, 1.15); p = v.p
    p.stroke([(X-r*.2, Y+r*.1), (X-r*2.1, Y+r*.5)], r*1.3, mixed(0x8C90A6, 0xFFFFFF, a*.7), multiply=True, dry=.1, tooth=.08, step=1)
    for dx, dy, k, col in ((0, -.5, 1.9, c[2]), (.15, -.95, 1.55, c[1]), (.45, -1.3, .85, c[0])): p.stroke([(X+(dx-.35)*r, Y+dy*r*w()), (X+(dx+.35)*r, Y+dy*r*w())], k*r*w(), f(col), dry=.1, tooth=.1, step=1, pick=0)


def land(p):
    """A whole land below. She stands on the tip of the headland, and behind her lies Gran's yard"""
    n, cell, up = 1300, 1.7, 700; xx, yy, s = grid(n, cell, 3, up); o = (-n*cell/2, -n*cell/2+up); g = np.random.default_rng(7)
    lip = lumps(xx, ((-1200, -96), (-230, -84), (-160, -74), (-100, -58), (-50, -38), (-16, -20), (14, -12), (27, 4), (42, 32), (78, 58), (130, 84), (200, 118), (280, 140), (1200, 300)))+5*np.sin(xx*.075)+3*np.sin(xx*.19+1)+2.5*(s(12, 9)-.5)*4
    path = [(x, y) for x, y in line([(-152, 52), (-128, 40), (-96, 34), (-70, 20), (-46, 2), (-24, 6), (4, 8)], 40)]; top = heath_floor(xx, yy, s, path); rim = np.clip(1-(yy-lip)/9, 0, 1)[..., None]; top = top*(1-rim*.6)+np.array((.80, .70, .55))*rim*.6; S = np.where(yy > lip, 2.5*(s(40, 5)-.5)*2, -1e9)
    # Below: an old shore, and far below that the next. A river has run through it, and its bed is still there
    f = s(300, 11); shore = lumps(xx, ((-1200, 0), (-600, 120), (-330, 210), (-90, 190), (80, 250), (260, 372), (470, 330), (760, 480), (1200, 600)))+34*np.sin(xx*.011)+18*np.sin(xx*.031)+8*np.sin(xx*.08); d = yy-shore; Z = -1000+50*(f-.5)+16*(s(80, 12)-.5); Z = np.where(d < 0, Z-620*np.clip(-d/60, 0, 1), Z); Z += 260*np.clip((yy-980-120*np.sin(xx*.006))/110, 0, 1)
    k = s(120, 13)[..., None]; C = np.array((.76, .68, .54))*(.80+.36*k); m = np.clip((s(190, 14)[..., None]-.5)*6, 0, 1); C = C*(1-m)+np.array((.56, .55, .42))*(.80+.36*k)*m
    for u, w in ((40, 8), (84, 7), (140, 9), (214, 8), (300, 8)): r = np.exp(-((d-u-16*np.sin(xx*.016+u))/w)**2)[..., None]*.6; C = C*(1-r)+np.array((.90, .83, .70))*r        # where the water stood, line by line
    bed = np.abs(xx-300-150*np.sin(yy*.0075+.9)-40*np.sin(yy*.025)); m = np.clip((24-bed)/6, 0, 1)[..., None]*(d > 0)[..., None]; C = C*(1-m)+np.array((.84, .77, .66))*m; m = (np.exp(-((bed-27)/5.)**2)*(d > 0))[..., None]*.8; C = C*(1-m)+np.array((.42, .36, .34))*m; low = (d < -50)[..., None]; C = np.where(low, np.array((.56, .58, .58))*(.84+.32*k), C)
    L = Land(Z, np.clip(C*(.66, .70, .78), 0, 1), cell, o, deep.layers((0xA08068, 0x866552, 0xB59478, 0x765a4d, 0x957562, 0xC2A384), tall=15), S, 46, np.clip(top, 0, 1)); v = View(p, L, Eye.game((0, 0, 0), (W, H)), MORNING, 1700, 0xC4D2DC, sizes=FINE, veil=drift(-420, s, o, cell, .84, .57, free=((150, 110, 50),))); low_ = lambda x, y: level(Z, L.o, cell, x, y)
    # what stands down there, the far things first
    q = []; clump_ = s(130, 21)
    for _ in range(5200):
        x, y = g.uniform(-950, 950), g.uniform(-60, 1000); i, j = int((y-o[1])/cell), int((x-o[0])/cell); u = d[i, j]
        if clump_[i, j] > .55+.16*g.random() and bed[i, j] > 46 and (u > 24 or u < -90): q.append((y, x, 'tree' if g.random() < .88 else 'dead'))
    for x, y, a in ((150, 372, 30), (205, 430, 52), (590, 452, 160), (-60, 262, 20), (20, 300, 75)): q.append((y, x, a))
    q += [(y, x, 'house') for x, y in ((392, 430), (480, 436), (330, 476))]
    for y, x, what in sorted(q, key=lambda a: -a[0]):
        b = Bodies(); z = low_(x, y)
        if what == 'tree': small_tree(v, x, y, z, g.uniform(7, 15), ((0xB5B68C, 0x858D64, 0x56625A), (0xA8AD82, 0x78825F, 0x4F5B56), (0xBDB288, 0x8E8762, 0x5F6256))[int(g.integers(3))], g); continue
        if what == 'dead': dead(b, g, 44)
        elif what == 'house': house = House(b, [(-34, 0), (34, 6)], [15, 18, 18], [12, 13, 13], [26, 34, 34], TURF, name='f', n=8)
        else: boat(b, what, roll=22, size=1.7)
        v.put(b, (x, y, z), shadow=(34, 20), least=1.)
    # up here
    edge = lambda x: float(np.interp(x, xx[0], lip[0])); z0 = lambda x, y: float(S[int((y-L.o[1])/cell), int((x-L.o[0])/cell)])
    for _ in range(150):
        x = g.uniform(-205, 205); y = edge(x)+(g.uniform(1, 7) if g.random() < .5 else g.uniform(8, 150))
        if y > 128 or min(np.hypot(x-a, y-c) for a, c in path) < 15 or (x < -96 and 44 < y < 118): continue
        b = Bodies(); tuft(b, g, n=int(g.integers(5, 11)), tall=g.uniform(5, 10), col=(0xCDB469, 0xA9924F, 0xE3CE8E, 0x8C7B4C)) if g.random() < .8 else b.ball((0, 0, .8), (g.uniform(1.5, 3.4), g.uniform(1.5, 2.6), 1.7), (0xD3C8B6, 0x9C9088, 0x6B6470)); v.put(b, (x, y, max(z0(x, y), 0)), hide=False)
    b = Bodies(); h = House(b, [(-262, 92), (-112, 84)], [17, 21, 23, 23], [11, 12, 13, 13], [26, 33, 37, 37], TURF, name='g'); h.stones(g, 120); h.crest(g, .1); h.grass(g, 240, 5, STRAWS); h.rope(g, (.42, .58, .74, .9)); h.smoke(.66); door(b, (h.foot(.72, -1)*.7+h.on(.72, -1)*.3)*[1, 1, 0], h.along[18], -h.side[18], 20, 11, leaf=False); v.put(b, (0, 0, 0), shadow=None, hide=False)
    wall = [[(-215, edge(-200)+20), (-160, edge(-160)+19), (-110, edge(-110)+20), (-66, edge(-66)+22), (-47, edge(-47)+28)], [(-20, 40), (0, 54), (38, 74), (84, 98), (136, 122), (200, 152)]]
    for part in wall[::-1]:
        for a, c in zip(part[:-1], part[1:]): b = Bodies(); row(b, [a, c], g, 3.3, 3); m = np.add(a, c)/2; v.p.stroke([v.e.on((x-7, y+2, .3))[:2] for x, y in line([a, c], 6)], 11*U, 0x9A92A8, multiply=True, dry=.1, tooth=.1); v.put(b, (0, 0, 0), hide=False)
    b = Bodies(); b.put(-112, 6, 0, -14); [b.limb((x, y, 0), (x, y, 7), 1.2, 1.1, 0x6E5644) for x in (-13, 13) for y in (-2.5, 2.5)]; b.sheet(([(-17, 4, 7.5), (17, 4, 7.5)], [(-17, -4, 7.5), (17, -4, 7.5)]), (0xC9A57A, 0xA17D5A, 0x6B5344)); b.back(); v.put(b, (0, 0, 0), hide=False)
    v.her((4, 4, 1), 62)


def harbour(p, night=False):
    """The first shore. By day the breath goes down and the boats hang, at night it comes up and they stand over the mole"""
    n, cell, up = 1000, 1.5, 420; xx, yy, s = grid(n, cell, 5, up); o = (-n*cell/2, -n*cell/2+up); g = np.random.default_rng(11); mid = lambda y: 6+.16*(y+10)
    lip = lumps(xx, ((-750, 60), (-230, 22), (-160, 4), (-96, -6), (-40, 6), (30, 12), (90, -4), (150, -26), (220, -34), (750, -40)))+5*np.sin(xx*.06)+3*np.sin(xx*.17+1)+4*(s(14, 9)-.5); u = yy-lip+5*np.sin(xx*.045+2); mole = (np.abs(xx-mid(yy)) < 12+1.3*np.sin(yy*.4)) & (yy > -62) & (yy < 30)
    # the lake has left a step in the ground wherever it stood still for long
    S = np.zeros_like(u); k = s(40, 1)[..., None]; fine = s(13, 2)[..., None]; C = np.array((.76, .65, .50))*(.82+.24*k+.12*fine)
    for at, high in ((30, 6), (58, 7), (92, 8), (134, 9)): S += high*np.clip((u-at)/3.2, 0, 1); r = (np.exp(-((u-at+7)/5)**2))[..., None]*.6; C = C*(1-r)+np.array((.90, .82, .68))*r
    for at in (9, 16, 42, 49, 74, 82, 110, 120, 152): r = np.exp(-((u-at-2*np.sin(xx*.09+at))/1.6)**2)[..., None]*.55; C = C*(1-r)+np.array((.62, .51, .42))*r
    m = np.clip((s(50, 3)[..., None]-.58)*8, 0, 1)*(u > 92)[..., None]; C = C*(1-m)+np.array((.60, .50, .46))*m; C = np.where(mole[..., None], np.array((.66, .60, .54))*(.78+.35*fine), C); rim = np.clip(1-u/7, 0, 1)[..., None]*~mole[..., None]; C = C*(1-rim*.5)+np.array((.86, .77, .63))*rim*.5
    top = np.where((u > 0) | mole, S+1.6*(s(26, 5)-.5), -1e9); f = s(260, 11); shore = lumps(xx, ((-750, -40), (-300, 60), (0, 20), (260, 120), (750, 60)))+26*np.sin(xx*.013); d = yy-shore; Z = -560+36*(f-.5); Z = np.where(d < 0, Z-420*np.clip(-d/50, 0, 1), Z); q = s(90, 13)[..., None]; G = np.array((.74, .67, .55))*(.82+.34*q)
    for a, w in ((26, 6), (64, 6), (110, 7), (170, 7)): r = np.exp(-((d-a-12*np.sin(xx*.02+a))/w)**2)[..., None]*.6; G = G*(1-r)+np.array((.88, .82, .70))*r
    G = np.where((d < -44)[..., None], np.array((.60, .62, .62))*(.84+.32*q), G); light = NIGHT if night else MORNING; v = View(p, Land(Z, np.clip(G*(1. if night else np.array((.74, .78, .86))), 0, 1), cell, o, deep.layers((0xA08068, 0x866552, 0xB59478, 0x765A4D, 0x957562, 0xC2A384), tall=15), top, 54, np.clip(C*(1. if night else .86), 0, 1)), Eye.game((0, 0, 0), (W, H)), light, 640 if night else 980, 0x53617E if night else 0xD3DEE4, sizes=FINE, veil=drift(-260, s, o, cell, .6, .6)); z0 = lambda x, y: max(level(top, o, cell, x, y), 0); tree = ((0xB5B68C, 0x858D64, 0x56625A), (0xBDB288, 0x8E8762, 0x5F6256))
    if night: tree = tuple(tuple(mixed(c, 0x2B3550, .55) for c in q) for q in tree)
    for _ in range(420):
        x, y = g.uniform(-480, 480), g.uniform(-120, 300); i, j = int((y-o[1])/cell), int((x-o[0])/cell)
        if f[i, j]+.25*q[i, j, 0] > .66 and d[i, j] > 16: small_tree(v, x, y, float(Z[i, j]), g.uniform(6, 11), tree[int(g.integers(2))], g)
    # the boats that hang come before whatever they hang on
    hang = lambda x, y, z, yaw, k=1.25, **a: (lambda b: (boat(b, yaw, **a), v.put(b, (x, y, z), k, hide=False)))(Bodies()); rope = 0xB9AE9A if night else 0xD8C196
    if not night:
        for x, y, z, yaw, a in ((mid(-44)-44, -40, -46, 78, 10), (mid(-50)+50, -34, -112, 62, -8)): hang(x, y, z, yaw, roll=a, pitch=4); w = np.array([np.cos(np.radians(yaw)), np.sin(np.radians(yaw))])*15; [v.line([(x+w[0]*k, y+w[1]*k, z+8), (mid(-50)+(9 if x > 0 else -9)+k*2, -46+5*k, 3)], .9, rope) for k in (-1, 1)]
    for i, (y, far) in enumerate(((-60, 32),)): v.stage((mid(y), y, 1), far, 19, 180, legs=((4, 26), (27, 18)), seed=8, step=4.4)
    for e in (-1, 1):
        P = [(mid(y)+e*11, y) for y in np.linspace(26, -60, 9)]
        for a, c in zip(P[:-1], P[1:]): b = Bodies(); row(b, [a, c], g, 2.3, 1); v.put(b, (0, 0, 1), hide=False)
    for x, y in ((mid(-50)-9, -48), (mid(-50)+9, -48), (mid(-20)+9, -18)): b = Bodies(); b.limb((0, 0, 0), (0, 0, 10), 1.9, 1.6, 0x6E5644); b.ball((0, 0, 10.5), (2.2, 2.2, 1), 0xA08062); v.put(b, (x, y, 1), hide=False)
    for _ in range(150):
        x, y = g.uniform(-210, 210), g.uniform(-40, 128); i, j = int((y-o[1])/cell), int((x-o[0])/cell)
        if u[i, j] < 4 or abs(x-mid(y)) < 22: continue
        b = Bodies(); tuft(b, g, n=7, tall=g.uniform(4, 9), col=(0xCDB469, 0xA9924F, 0x8C7B4C)) if u[i, j] > 92 and g.random() < .8 else b.ball((0, 0, .6), (g.uniform(1.3, 3.6), g.uniform(1.2, 2.6), 1.5), (0xD3C8B6, 0x9C9088, 0x6B6470)); v.put(b, (x, y, z0(x, y)), hide=False)
    for a, c, wide, seed in (((-176, 92), (-84, 84), 22, 1), ((118, 70), (206, 62), 23, 2)):
        b = Bodies(); h = House(b, [a, c] if seed == 1 else [c, a], [wide*.8, wide, wide], [10, 11, 12], [23, 29, 31], TURF, name='g', n=18); h.stones(g, 90); h.crest(g, .08); h.grass(g, 120, 5, STRAWS); h.rope(g, (.3, .5, .7, .9)); k = -1 if seed == 1 else 1; door(b, (h.foot(.66, k)*.7+h.on(.66, k)*.3)*[1, 1, 0], h.along[10], k*h.side[10], 18, 12, leaf=False); m = np.add(a, c)/2; z = z0(*m); v.p.stroke([v.e.on((m[0]+e*48-(8 if not night else 4), m[1]-5, z+.3))[:2] for e in (-1, 0, 1)], (40 if not night else 26)*U, 0xA8A0B4 if not night else 0xA4ACC8, multiply=True, dry=.1, tooth=.1); v.put(b, (0, 0, z), hide=False)
    b = Bodies(); boat(b, 24, roll=20, size=1.25); x, y = -70, 42; v.put(b, (x, y, z0(x, y)), shadow=(20, 15), hide=False)
    v.her((mid(-50), -50, 2) if not night else (mid(-34), -34, 2), 20 if not night else 120, **({'arm': 'hat'} if night else {}))
    if night:                       # the higher, the nearer to the eye and the larger
        for x, y, z, yaw, post in ((mid(-50)-62, -22, 74, 20, (mid(-50)-9, -48)), (mid(-20)+50, 14, 104, -28, (mid(-20)+9, -18))):
            if level(top, o, cell, x-z*.42, y-z*.34) > -50: v.p.stroke([v.e.on((x-z*.42+a*np.cos(np.radians(yaw)), y-z*.34+a*np.sin(np.radians(yaw)), max(z0(x-z*.42, y-z*.34), 0)+.3))[:2] for a in (-17, 0, 17)], 12*U, 0x7C86A8, multiply=True, dry=.1, tooth=.1)
            w = np.array([np.cos(np.radians(yaw)), np.sin(np.radians(yaw))])*14; [v.line([(post[0], post[1], 10), ((post[0]*.5+(x+w[0]*k)*.5), (post[1]+y+w[1]*k)/2, z*.52), (x+w[0]*k, y+w[1]*k, z+2)], .8, rope) for k in (-1, 1)]; hang(x, y, z, yaw, roll=-10, pitch=7)


def day(p): harbour(p)


def night(p): harbour(p, True)


def near_pile(v, g, cols):
    """One of them, near enough to see it: the lowest stone has let go, one climbs, and one lies down on top"""
    b = Bodies(); h, s = 0, 1.9
    for i in range(8):
        w = (14-5.5*i/8+g.normal())*s; th = g.uniform(3.6, 4.8)*s; lean = (3.2*np.sin(i*.8)+i*.9)*s*.6; b.ball((lean, 0, h+th*.9+(1.6*s if i == 0 else 0)), (w, w*.72, th), cols[i*2 % 5], rot=(0, 0, g.normal()*4+(9 if i == 7 else 0))); h += th*1.68
    for x, z, a, w in ((-19, 7, 64, 10), (-15.5, 27, 82, 9), (9, 65, -38, 8)): b.ball((x*s*.95, -5, z*s*.95), (w*s, w*s*.7, 3.7*s), cols[int(g.integers(5))], rot=(0, 0, a))
    for i in range(5): v.p.stroke([v.e.on((150+i*27-9, 20-i*2, .4))[:2], v.e.on((150+i*27+9, 20-i*2, .4))[:2]], 9*v.e.on((150, 20, 0))[2]*.45, 0xB9A0A0, multiply=True, dry=.2, tooth=.15)
    v.put(b, (112, 20, 0), shadow=(120, 42), hide=False, least=1.6)


def stones(p): deep.n7(p, near_pile)


def shell(b, r, yaw, pitch, roll, x=0, y=0, z=0):
    """A chip of a shell: bright inside, dark outside"""
    b.put(x, y, z, yaw, r, pitch, roll); a = np.linspace(-1.1, 1.1, 8); rim = [(np.sin(u)*1., np.cos(u)*1.25, .42*np.cos(u*1.3)) for u in a]; mid = [(np.sin(u)*.55, np.cos(u)*.6-.1, -.12) for u in a]; root = [(np.sin(u)*.18, -.45, .12) for u in a]
    for p_, q in ((rim, mid), (mid, root)): b.sheet((p_, q), (0xFFF6E2, 0xF2DEC2, 0xC9A99B), (0x9A7F86, 0x6F5A68, 0x4A3E50))
    b.back()


def near_shells(v, g):
    """The end of the flock, near enough to see them: each turns over, and those that have landed lie still"""
    P = [(30+150*t+g.normal()*9, -34-52*t+g.normal()*9, 78-64*t+22*np.sin(t*5)+g.normal()*9, g.uniform(2.4, 4.4)) for t in np.sort(g.random(70))]
    for x, y, z, r in sorted(P, key=lambda q: -q[1]): b = Bodies(); shell(b, r, g.uniform(0, 360), g.uniform(-70, 70), g.uniform(-80, 80)); v.put(b, (x, y, max(z, 3)), hide=False, least=1.1)
    for _ in range(46):
        x, y = 40+g.uniform(-20, 130), -50+g.normal()*17; b = Bodies(); shell(b, g.uniform(2.6, 4.2), g.uniform(0, 360), g.normal()*12, 180*(g.random() < .4)+g.normal()*10); v.put(b, (x, y, 1.2), shadow=(6, 5), hide=False, least=1.1)
    for x in np.sort(g.uniform(-26, 190, 15)): b = Bodies(); shell(b, g.uniform(2.6, 3.6), g.uniform(-40, 40), 30+g.normal()*20, g.normal()*25); v.put(b, (x, -8, 15.6), hide=False, least=1.1)


def shells(p): deep.n6(p, near_shells)


def pool(p): deep.s2(p)


ALL = dict(land=land, day=day, night=night, pool=pool, stones=stones, shells=shells)

if __name__ == '__main__':
    import time
    t = time.time(); deep.KEEP = None if SMALL else sys.argv[1]+'.npz'; p = Paper(W, H, dict(night=0x5E6880, pool=0x6A7284).get(sys.argv[2], 0xC9B89C), 51); ALL[sys.argv[2]](p); p.save(sys.argv[1]); print(sys.argv[2], p.marks, 'strokes', round(time.time()-t), 's')
