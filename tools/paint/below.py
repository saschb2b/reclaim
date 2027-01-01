"""python tools/paint/below.py OUT.png NAME: the chosen ideas for the deep, painted properly. NAME: land, day, night. With `small` it is half as large, for a quick look.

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
    f = s(300, 11); shore = lumps(xx, ((-1200, 0), (-600, 120), (-330, 210), (-90, 150), (80, 190), (260, 330), (470, 270), (760, 430), (1200, 600)))+34*np.sin(xx*.011)+18*np.sin(xx*.031)+8*np.sin(xx*.08); d = yy-shore; Z = -1000+50*(f-.5)+16*(s(80, 12)-.5); Z = np.where(d < 0, Z-620*np.clip(-d/60, 0, 1), Z); Z += 260*np.clip((yy-980-120*np.sin(xx*.006))/110, 0, 1)
    k = s(120, 13)[..., None]; C = np.array((.76, .68, .54))*(.80+.36*k); m = np.clip((s(190, 14)[..., None]-.5)*6, 0, 1); C = C*(1-m)+np.array((.56, .55, .42))*(.80+.36*k)*m
    for u, w in ((40, 8), (84, 7), (140, 9), (214, 8), (300, 8)): r = np.exp(-((d-u-16*np.sin(xx*.016+u))/w)**2)[..., None]*.6; C = C*(1-r)+np.array((.90, .83, .70))*r        # where the water stood, line by line
    bed = np.abs(xx-300-150*np.sin(yy*.0075+.9)-40*np.sin(yy*.025)); m = np.clip((24-bed)/6, 0, 1)[..., None]*(d > 0)[..., None]; C = C*(1-m)+np.array((.84, .77, .66))*m; m = (np.exp(-((bed-27)/5.)**2)*(d > 0))[..., None]*.8; C = C*(1-m)+np.array((.42, .36, .34))*m; low = (d < -50)[..., None]; C = np.where(low, np.array((.56, .58, .58))*(.84+.32*k), C)
    L = Land(Z, np.clip(C, 0, 1), cell, o, deep.layers((0xA08068, 0x866552, 0xB59478, 0x765a4d, 0x957562, 0xC2A384), tall=15), S, 46, np.clip(top, 0, 1)); v = View(p, L, Eye.game((0, 0, 0), (W, H)), MORNING, 1500, 0xD3DEE4, sizes=FINE, veil=drift(-420, s, o, cell, free=((150, 110, 60),))); low_ = lambda x, y: level(Z, L.o, cell, x, y)
    # what stands down there, the far things first
    q = []; clump_ = s(130, 21)
    for _ in range(5200):
        x, y = g.uniform(-950, 950), g.uniform(-60, 1000); i, j = int((y-o[1])/cell), int((x-o[0])/cell); u = d[i, j]
        if clump_[i, j] > .55+.16*g.random() and bed[i, j] > 46 and (u > 24 or u < -90): q.append((y, x, 'tree' if g.random() < .88 else 'dead'))
    for x, y, a in ((170, 330, 30), (214, 392, 52), (560, 370, 160), (-60, 236, 20), (20, 262, 75)): q.append((y, x, a))
    q += [(y, x, 'house') for x, y in ((392, 360), (474, 372), (330, 410))]
    for y, x, what in sorted(q, key=lambda a: -a[0]):
        b = Bodies(); z = low_(x, y)
        if what == 'tree': small_tree(v, x, y, z, g.uniform(7, 15), ((0xB5B68C, 0x858D64, 0x56625A), (0xA8AD82, 0x78825F, 0x4F5B56), (0xBDB288, 0x8E8762, 0x5F6256))[int(g.integers(3))], g); continue
        if what == 'dead': dead(b, g, 44)
        elif what == 'house': house = House(b, [(-34, 0), (34, 6)], [15, 18, 18], [12, 13, 13], [26, 34, 34], TURF, name='f', n=8)
        else: boat(b, what, roll=22, size=1.7)
        v.put(b, (x, y, z), shadow=(34, 20), least=1.)
    for x, y, l in ((430, 318, 70), (350, 352, 54)): v.stage((x, y, low_(x, y+30)+6), l, 20, 180, legs=((40, 40),), seed=3, step=7)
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


ALL = dict(land=land)

if __name__ == '__main__':
    import time
    t = time.time(); p = Paper(W, H, 0xC9B89C, 51); ALL[sys.argv[2]](p); p.save(sys.argv[1]); print(sys.argv[2], p.marks, 'strokes', round(time.time()-t), 's')
