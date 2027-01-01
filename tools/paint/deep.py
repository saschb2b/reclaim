"""python tools/paint/deep.py FOLDER NUMBERS: thumbnails of the deep, for one look and one choice. `page` instead of the numbers lays all of them on one sheet; the twentieth comes from `world.py`.

The edge in the morning, the evening on which it comes up, the harbour, the pool of sun, and the whole world on one sheet.
"""
import os
import sys
import time

import numpy as np

from brush import Paper, noise, rgb
from far import Eye, Land, body, fog, lay
from hand import mixed
from people import taper
from scipy.ndimage import gaussian_filter, map_coordinates

from shape import Bodies

W, H = 900, 504
KEEP = None                 # a file for the painted ground, so that a large picture can be made in two goes
SIZES = None                # the brushes of `far.lay`, if they are not its own
STRAW, HEATH, EARTH, CLAY, CHALK = (.80, .67, .42), (.56, .46, .42), (.52, .40, .32), (.66, .54, .44), (.76, .70, .60)


def wobble(a, seed, much=1.):
    """How far a shore is from a circle"""
    g = np.random.default_rng(seed); return 1+much*sum(g.uniform(.3, 1)*w*np.sin(k*a+g.uniform(0, 6.3)) for k, w in ((2, .06), (3, .05), (5, .03), (8, .018), (13, .012), (21, .008)))


def spot(n, size, seed): return noise((n, n), size, np.random.default_rng(seed))


def layers(pal, seed=1, tall=26.):
    """A wall out of the beds of an old lake, one on the other"""
    q = np.array([rgb(c) for c in pal]); g = np.random.default_rng(seed); o = g.integers(len(q), size=400)
    def wall(x, y, z): i = (-(z+9*np.sin(x*.011+y*.013)+4*np.sin(x*.05))/tall+200).astype(int) % 400; return q[o[i]]
    return wall


WALL = layers((0x9A7862, 0x85634F, 0xA88468, 0x74564A, 0x8F6E5A, 0xB09070))


def hole(n, cell, mid, R, steps, seed=3, rough=5.):
    """A round lake that has gone, shore by shore. steps: (how far down, how broad) of each shore. Gives heights and colours"""
    o = -n*cell/2; yy, xx = np.mgrid[0:n, 0:n]*cell+o; dx, dy = xx-mid[0], yy-mid[1]; r, a = np.hypot(dx, dy), np.arctan2(dy, dx); Z = (spot(n, 90, seed)-.5)*rough*3+(spot(n, 20, seed+1)-.5)*rough; C = np.array(STRAW)*(1-spot(n, 60, seed+2)[..., None]*.9)+np.array(HEATH)*spot(n, 60, seed+2)[..., None]*.9; edge = R*wobble(a, seed)
    for i, (down, broad) in enumerate(steps):
        inside = r < edge; Z = np.where(inside, down+(spot(n, 40, seed+5+i)-.5)*rough*2-9*np.clip((edge-r)/max(broad, 1), 0, 1), Z); c = np.array((CHALK, (.72, .62, .50), (.80, .75, .67))[i % 3])*(.85+.3*spot(n, 30, seed+9+i)[..., None]); C = np.where(inside[..., None], c, C); edge = (edge-broad)*wobble(a, seed+20+i, .7)
    return Z, np.clip(C, 0, 1), (o, o), r, a


MORNING = dict(sun=(.72, -.3, .55), warm=(1.08, .98, .80), cool=(.50, .56, .70))
LOW = dict(sun=(.9, .25, .26), warm=(1.14, .96, .72), cool=(.46, .52, .68))
EVENING = dict(sun=(-.9, -.28, .28), warm=(1.14, .84, .56), cool=(.47, .47, .62))
NIGHT = dict(sun=(.45, .35, .8), warm=(.38, .43, .52), cool=(.28, .34, .48))
LIGHT = {id(MORNING): (.72, -.3, .6), id(LOW): (.8, .1, .5), id(EVENING): (-.8, -.3, .35), id(NIGHT): (.5, .1, .8)}


class View:
    """A land, the eye and the light: paints the ground, then whatever stands there, each with its shadow and its share of the air"""
    def __init__(s, p, L, e, light, soft=640, col=0xDCE3E2, sky=(0xC9D6DC, 0xF0E4CC), above=10, far=9000, sizes=None, veil=None):
        s.p, s.e, s.soft, s.col, s.above, s.light = p, e, soft, rgb(col), above, LIGHT.get(id(light), (.8, .1, .5)); s.night = light is NIGHT
        done = 0
        if KEEP and os.path.exists(KEEP):
            q = np.load(KEEP); p.im, s.P, s.K, c, way, done = q['im'], q['P'], q['K'], q['c'], q['way'], int(q['done']); s.veil = q['veil'] if q['veil'].ndim else None
            if done < 0: return
        else:
            c, way, P, K, _ = L.seen(e, light['sun'], *[light[k] for k in ('warm', 'cool') if k in light], far=far); c = fog(c, P, K, lambda x, y, z: s.haze(x, y, z), s.col); s.veil = None if veil is None else veil(P, K, e); c, s.veil = s.veil(c) if callable(s.veil) else (c if veil is None else c*(1-s.veil[..., None])+rgb(0xEEF1EF)*s.veil[..., None], s.veil); t = np.linspace(0, 1, H)[:, None, None]**.8; up = rgb(sky[0])*(1-t)+rgb(sky[1])*t; c = np.where((K == 0)[..., None], up, c); way[K == 0] = (1, .06); s.P, s.K = P, K
        start = time.time()

        def keep(n): np.savez(KEEP, im=p.im, P=s.P, K=s.K, c=c, way=way, done=n, veil=0 if s.veil is None else s.veil); print('kept after round', n, flush=True)

        def rest(n):
            """Large pictures are made in several goes: after 40 seconds it keeps what it has and stops"""
            if KEEP and n > done and time.time()-start > 40: keep(n); sys.exit()
            return n < done
        if KEEP and not done: keep(0)
        lay(p, c, way, rest=rest, **({'sizes': sizes or SIZES} if sizes or SIZES else {}))
        if KEEP: keep(-1); sys.exit()
    def haze(s, x, y, z): return 1-np.exp(np.minimum(z+s.above, 0)/s.soft)
    def free(s, q):
        X, Y, _ = s.e.on(q); i, j = int(Y), int(X)
        return 0 <= i < H and 0 <= j < W and (s.K[i, j] == 0 or (s.P[i, j]-s.e.at)@s.e.F > (np.asarray(q)-s.e.at)@s.e.F-6)
    def put(s, b, at, size=1., shadow=None, hide=True, least=1.4, lift=0.):
        """shadow: how long and how broad it is on the ground"""
        if hide and not s.free(np.add(at, (0, 0, 6))): return
        X, Y, q = s.e.on(at); a = float(s.haze(*at))
        if s.veil is not None and at[2] < -200: a = max(a, float(s.veil[min(max(int(Y), 0), H-1), min(max(int(X), 0), W-1)])*.85)
        if shadow:
            l, w = shadow; d = np.array([-s.light[0], -s.light[1]]); d /= np.hypot(*d); g = (at[0], at[1], at[2]-lift); pts = [s.e.on((g[0]+d[0]*t*l, g[1]+d[1]*t*l, g[2]+.3))[:2] for t in (0, .5, 1)]; s.p.stroke(pts, max(w*q*min(1, .15+1.25*np.sin(np.radians(s.e.pitch))), 1.2), mixed(mixed(0x8C86A0, 0x6E7898, .5 if s.night else 0), 0xFFFFFF, a), multiply=True, dry=.1, tooth=.08, step=2)
        clip = None
        if at[2] < -20: clip = np.where((s.K == 0) | ((s.P-s.e.at)@s.e.F > (np.asarray(at, float)-s.e.at)@s.e.F-30), 1., 0.).astype(np.float32)
        col = 0x2B3550 if s.night else sum(int(c*255) << o for c, o in zip(s.col, (16, 8, 0))); a = max(a, .45) if s.night else a; body(s.p, b, X, Y, q*size, s.e.pitch, light=s.light, air=col if a > .02 else None, much=a, least=least, clip=clip)
    def her(s, at, looks=180, size=1.09, **k): b = Bodies(); taper(b, 0, 0, looks=looks, **k); s.put(b, at, size, shadow=(16, 6), hide=False)
    def lip(s, L, x, back=22):
        """The last safe place before the edge, straight ahead"""
        y = -60.
        while level(L.Z, L.o, L.cell, x, y+6) > -14 and y < 400: y += 3
        return x, y-back, level(L.Z, L.o, L.cell, x, y-back)
    def stage(s, at, far, wide=13, yaw=0, legs=(), seed=1, step=3.4):
        """A landing stage, board by board. yaw 0: away from the eye, 90: to the right, 180: towards the eye"""
        g = np.random.default_rng(seed); a = np.radians(yaw); f, c, o = np.array([np.sin(a), np.cos(a), 0]), np.array([np.cos(a), -np.sin(a), 0]), np.array(at, float); u = np.array([0, 0, 1.]); tone = lambda q, z=0: mixed(mixed(q, 0x2B3550, .5 if s.night else 0), s.col, float(s.haze(0, 0, z)))
        for d, deep in legs: [s.line([o+f*d+c*k*wide*.5+u*(0 if yaw != 180 else -2), o+f*d+c*k*wide*.5-u*deep], 2.6, tone(OLD)) for k in (-1, 1)]
        for k in (-.42, .42): s.line([o+c*k*wide-u*2.5, o+f*far*.5+c*k*wide-u*2.5, o+f*far+c*k*wide-u*2.5], 2.4, tone(0x54423A))
        n = int(far/step)
        for i in range(n)[::-1] if f[1] > .5 else range(n) if f[1] < -.5 else range(n):
            if g.random() < .05+.3*(i > n-4): continue
            d = o+f*i*step+u*g.normal()*.3; s.line([d-c*(wide/2+g.uniform(0, 1.8)), d+c*(wide/2+g.uniform(0, 1.8))+f*g.normal()*.5], step*(.86 if step < 4 else .72), tone((0xA98660, 0xB99772, 0x94755A)[g.integers(3)]))
        for d, deep in legs: [s.line([o+f*d+c*k*wide*.52-u*2, o+f*d+c*k*wide*.52+u*7], 2.6, tone(0x7A6049)) for k in (-1, 1)]
    def house(s, at, wide=40):
        """A low house with its eaves towards the eye, row by row from the ground to the ridge"""
        x, y, z = at; f = lambda c: mixed(c, 0x2B3550, .5 if s.night else 0); w = wide/2; s.p.stroke([s.e.on((x-w*1.2, y-6, z+.5))[:2], s.e.on((x-w*2.1, y+2, z+.5))[:2]], 20*s.e.on(at)[2]*min(1, .15+np.sin(np.radians(s.e.pitch))), 0x9A92A8, multiply=True, dry=.1, tooth=.1) if not s.night else None
        for k in range(5): s.line([(x-w, y-9, z+2+k*4.6), (x+w, y-9, z+2+k*4.6)], 6, f((0xC7AD8A, 0xD3BA97)[k % 2]))
        for k in range(4): s.line([(x-5, y-9.5, z+1+k*3.6), (x+4, y-9.5, z+1+k*3.6)], 4.4, f(0x4E3B33))
        s.line([(x+w*.5, y-9.5, z+11), (x+w*.72, y-9.5, z+11)], 5, f(0x5C483D))
        for k in range(7): q = k/6; s.line([(x-w-4+(k % 2), y-14+18*q, z+20+19*q), (x, y-14+18*q, z+20+19*q-.8), (x+w+4-(k % 3), y-14+18*q, z+20+19*q)], 5.4, f((0x8E6248, 0x9F7052, 0x845A44)[k % 3]))
        s.line([(x-w-5, y+4, z+40), (x+w+5, y+4, z+40)], 2.6, f(0xC08E62))
    def line(s, pts, w, col, **k): q = [s.e.on(a) for a in pts]; s.p.stroke([a[:2] for a in q], max(w*np.mean([a[2] for a in q]), 1), col, dry=.1, tooth=.1, step=2, pick=0, **k)


# ---- what stands there

WOOD, OLD, ROPE = 0x8A6A4C, 0x6E5644, 0xC9AE82


def boat(b, yaw=0, pitch=0, roll=0, z=0, size=1., col=0x9A7350, x=0, y=0):
    b.put(x, y, z, yaw, size, pitch, roll); t = np.linspace(-1, 1, 11); w = 5.4*(1-np.abs(t)**2.6)**.7; l = [(a*18, -c, 5+3.4*a*a) for a, c in zip(t, w)]; r = [(q[0], -q[1], q[2]) for q in l]; k = [(a*16, 0, .4+3.2*abs(a)**4) for a in t]; b.sheet((l, k), col, 0x5A4334); b.sheet((k, r), col, 0x6B4F3B); b.tube(l, (.7,), 0xB98F63, n=10); b.tube(r, (.7,), 0xB98F63, n=10)
    for a in (-7, 1, 8): b.limb((a, -4.6, 4.4), (a, 4.6, 4.4), .8, .8, WOOD)
    b.back()


def gate(b, wide=34, open_=0):
    """Gran's gate, seen from the yard"""
    for x in (-wide/2, wide/2): b.limb((x, 0, 0), (x, 0, 25), 2.1, 1.8, OLD)
    for z in (5, 12, 19): b.limb((-wide/2, 0, z), (wide/2, 0, z), 1.5, 1.5, WOOD)
    b.limb((-wide/2, .5, 5), (wide/2, .5, 19), 1.1, 1.1, WOOD)


def fence(v, xs, y, z=0, broken=()):
    b = Bodies(); g = np.random.default_rng(3); xs = list(xs)
    for a, c in zip(xs[:-1], xs[1:]): b.limb((a, y, z), (a, y, z+17+g.normal()), 1.6, 1.3, OLD); [b.limb((a, y, z+h+g.normal()), (c, y, z+h+g.normal()), 1.1, 1.1, WOOD) for h in (6, 13)]
    b.limb((xs[-1], y, z), (xs[-1], y, z+17), 1.6, 1.3, OLD); v.put(b, (0, 0, 0), hide=False)


def tuft(b, g, x=0, y=0, n=9, tall=8, col=(0xB9A357, 0x9A8A45, 0xCDB768)):
    for _ in range(n): a = g.uniform(0, 6.3); q = np.array([x+np.cos(a)*1.2, y+np.sin(a)*1.2, 0]); t = tall*g.uniform(.6, 1.1); b.hair([q, q+(np.cos(a)*t*.18, np.sin(a)*t*.18, t*.6), q+(np.cos(a)*t*.45, np.sin(a)*t*.45, t)], max(.55, tall*.045), col[g.integers(len(col))])


def dead(b, g, tall=30, col=0x6B5A50):
    b.tube([(0, 0, 0), (1, 0, tall*.4), (-1, 1, tall*.7)], (2, 1.3, .8), col, n=6)
    for _ in range(6): a = g.uniform(0, 6.3); h = tall*g.uniform(.4, .7); l = tall*g.uniform(.25, .4); b.tube([(0, 0, h), (np.cos(a)*l*.6, np.sin(a)*l*.6, h+l*.4), (np.cos(a)*l, np.sin(a)*l, h+l*.9)], (.9, .6, .3), col, n=4)


def level(Z, o, cell, x, y): i, j = int((y-o[1])/cell), int((x-o[0])/cell); return float(Z[min(max(i, 0), Z.shape[0]-1), min(max(j, 0), Z.shape[1]-1)])


def low(at, pitch=12, yaw=0, focal=780, mid=(.5, .5)): return Eye(at, pitch, yaw, focal*W/900, (W, H), mid)


# ---- the edge, in the morning

def e1(p):
    """From the game's eye. Shore below shore, the same step again and again, always smaller and always paler. On each of them lies a boat"""
    steps = [(-120-62*i-9*i*i, 84-3*i) for i in range(8)]; Z, C, o, r, a = hole(900, 1.8, (300, 600), 600, steps, 3, 3); v = View(p, Land(Z, C, 1.8, o, WALL), Eye.game((50, 122, -4), (W, H)), MORNING, 760); g = np.random.default_rng(5); R = 600.
    for i, (d, w) in enumerate(steps):
        for t in np.arange(-3.1, 3.1, .17)+g.uniform(0, .1):
            rr = (R-w*.5); x, y = 300+np.cos(t)*rr, 600+np.sin(t)*rr; z = level(Z, o, 1.8, x, y)
            if z > -60 or g.random() < .35: continue
            b = Bodies(); boat(b, g.uniform(0, 180), roll=g.choice([-25, 25])) if g.random() < .5 else dead(b, g, 22); v.put(b, (x, y, z), shadow=(14, 6), least=1)
        R -= w
    v.her((8, 62, 0), 160)


def e2(p):
    """From the game's eye. The ground ends in front of her, and what comes next is a whole land, far below"""
    n, cell = 900, 2.4; Z, C, o, r, a = hole(n, cell, (0, -500), 1000, ((-430, 260), (-640, 200), (-820, 500)), 8); yy, xx = np.mgrid[0:n, 0:n]*cell+o[0]; lip = -26+16*np.sin(xx*.021)+9*np.sin(xx*.06+1)+5*np.sin(xx*.13); back = yy > 74+10*np.sin(xx*.03); S = np.where(yy > lip, np.where(back, 90., 2*np.sin(xx*.05)), -1e9); c2 = np.where(back[..., None], np.array(HEATH), np.array(STRAW)*.9)*(.8+.35*spot(n, 30, 4)[..., None])
    bed = np.abs(xx-30-90*np.sin(yy*.012)-25*np.sin(yy*.03)) < 15; C[bed & (Z < -300)] = (.52, .62, .66); v = View(p, Land(Z, C, cell, o, WALL, S, 24, c2), Eye.game((0, -44, 0), (W, H)), MORNING, 900); g = np.random.default_rng(2)
    for _ in range(420):
        x, y = g.uniform(-420, 420), g.uniform(-60, 300); z = level(Z, o, cell, x, y)
        if spot_(x, y) > .1 and z < -300: b = Bodies(); dead(b, g, 26) if g.random() < .5 else b.ball((0, 0, 7), (8, 8, 7), 0x8E9468); v.put(b, (x, y, z), shadow=(16, 8), least=.9)
    v.her((-20, 8, 1), 20)


def spot_(x, y): return np.sin(x*.021+1)*np.cos(y*.027)+.4*np.sin(x*.05-y*.04)


def e3(p):
    """Low, over her shoulder: the sun has reached the far shore, and the shade goes down step by step"""
    Z, C, o, r, a = hole(900, 5, (-60, 1130), 1050, [(-130-95*i-12*i*i, 120-7*i) for i in range(7)], 11, 8); L = Land(Z, C, 5, o, WALL); v = View(p, L, low((40, -140, 104), 17, 0, 640, (.5, .55)), LOW, 1500, 0xD5DDE0); v.her(v.lip(L, -52, 16), 170)


def e4(p):
    """The morning still lies in it. Only the highest shores look out, as islands"""
    steps = [(-70-90*i, 170-10*i) for i in range(7)]; Z, C, o, r, a = hole(900, 5, (40, 1130), 1050, steps, 21, 8); f = -190+70*spot(900, 70, 5)+22*spot(900, 24, 6); w = Z < f; Z2 = np.maximum(Z, f); C[w] = (.84, .84, .88); g = np.random.default_rng(1); yy, xx = np.mgrid[0:900, 0:900]*5+o[0]; isles = ((-330, 620, 190, 46, -74), (300, 800, 130, 80, -60), (-120, 1180, 150, 60, -66), (480, 480, 170, 40, -84), (90, 430, 60, 34, -92))
    for i, (x, y, l, s, top) in enumerate(isles): k = np.hypot((xx-x)/l, (yy-y)/s)*wobble(np.arctan2((yy-y)/s, (xx-x)/l), i+3, 3.2); h = top-260*np.clip((k-1)*2.2, 0, 1)+3*spot(900, 12, i); m = h > Z2; Z2 = np.maximum(Z2, h); C[m] = np.array((.74, .62, .46))
    v = View(p, Land(Z2, C, 5, o, WALL), low((-30, -140, 104), 17, 0, 640, (.5, .55)), dict(LOW), 1e9, 0xE8E2DC)
    for x, y, l, s, top in isles:
        for _ in range(5): u = g.uniform(-.7, .7); b = Bodies(); dead(b, g, 34); v.put(b, (x+u*l, y+g.uniform(-.4, .4)*s, top), shadow=(30, 5), least=1)
    v.her(v.lip(Land(Z2, C, 5, o, WALL), 34, 14), 190)


def e5(p):
    """A river goes over the edge as it always did. It never lands: on the third shore it is only air"""
    Z, C, o, r, a = hole(900, 5, (-60, 1130), 1050, [(-210, 90), (-470, 150), (-760, 200), (-1000, 300)], 17, 8); yy, xx = np.mgrid[0:900, 0:900]*5+o[0]; y0 = 1180; row = Z[int((y0-o[1])/5)]; x0 = xx[0][np.nonzero((row < -60) & (xx[0] < 0))[0][0]]; bed = (np.abs(yy-y0-30*np.sin(xx*.01)*(xx < x0-60)) < 46) & (xx < x0); C[bed] = (.62, .74, .80); Z[bed] -= 6; v = View(p, Land(Z, C, 5, o, WALL), low((-150, -140, 104), 17, -8, 640, (.5, .55)), LOW, 1100, 0xD5DDE0); g = np.random.default_rng(3); 
    for i in range(420):
        t = g.random()**.8; s = 34+230*t**2.2; z = -4-560*t; q = [(x0+26+150*t**.6+g.normal()*s*.4+k*g.normal()*2, y0-10+g.normal()*s*.4, z-k*60*(1.3-t)) for k in (0, .5, 1)]
        if not v.free(q[-1]): continue
        e = [v.e.on(k) for k in q]; X = [k[:2] for k in e]; p.stroke(X, max((7+s*.3)*e[0][2], 1.6), mixed(0xF4F6F4, 0xD5DDE0, t), load=.9*(1-t)**.7+.12, dry=.3, tooth=.4, step=2)
    v.her((-130, 34, level(Z, o, 5, -130, 34)), 150)


# ---- the evening on which it comes up

def rim(seed, n=800, cell=3., y0=150, deep=-260, tilt=0.):
    """A yard at the edge: level ground, and from y0 on it goes down"""
    yy, xx = np.mgrid[0:n, 0:n]*cell; xx -= n*cell/2; yy -= 300; lip = y0+22*np.sin(xx*.011+seed)+9*np.sin(xx*.037); Z = (spot(n, 40, seed)-.5)*5; t = np.clip((yy-lip)/90, 0, 1); Z = Z+deep*t**1.3-np.clip(yy-lip-90, 0, 1e9)*.35; C = np.array(STRAW)*.95*(.8+.35*spot(n, 30, seed+2)[..., None]); m = spot(n, 50, seed+4)[..., None]; C = C*(1-m*.5)+np.array(HEATH)*m*.5; C[yy > lip] = np.array(CLAY)*.9; return Z, C, (-n*cell/2, -300.), xx, yy, lip


DUSK = (0x8C93AE, 0xF2C48C)


def rest(p, seed=11, flat=False, gap=(-95, -30)):
    """Behind Gran's fence in the evening: the yard, the edge, and the last sun on the far wall"""
    Z, C, o, r, a = hole(900, 5, (-60, 1130), 1050, [(-130-95*i-12*i*i, 120-7*i) for i in range(7)], seed, 8); L = Land(Z, C, 5, o, WALL); v = View(p, L, low((0, -190, 60), 4, 0, 640, (.5, .5)) if flat else low((0, -190, 96), 16, 0, 640, (.5, .55)), EVENING, 1500, 0xD9C3B4, sky=DUSK); v.L = L; return v


def yard(v, y=-6, closed=True):
    z = level(v.L.Z, v.L.o, 5, 0, y); fence(v, range(-28, 260, 32), y, z); fence(v, range(-254, -90, 32), y, z)
    if closed: b = Bodies(); gate(b, 60); v.put(b, (-61, y, z), hide=False)
    v.her((-64, y-20, level(v.L.Z, v.L.o, 5, -64, y-20)), 180)


def n1(p):
    """The old lake, for one night: mist up to its old shore, and the boats swim on it"""
    Z, C, o, xx, yy, lip = rim(1, y0=60, deep=-200); f = -9+1.1*np.sin(xx*.012+yy*.045+2*np.sin(xx*.011))+5*(spot(800, 46, 4)-.5)-900*np.clip(spot(800, 34, 14)-.76, 0, .3); m = Z < f; C[m] = (.74, .80, .86); Z = np.maximum(Z, f); v = View(p, Land(Z, C, 3, o, WALL), low((0, -150, 92), 14, 0, 640, (.5, .55)), EVENING, 9000, sky=DUSK)
    for x, y, a, s in ((150, 420, 20, 1.2), (-210, 620, 70, 1.3), (40, 900, 10, 1.4), (-60, 300, 150, 1.2)): b = Bodies(); boat(b, a, roll=6, z=-2); v.put(b, (x, y, -8), s, shadow=(26, 9), hide=False)
    v.stage((-92, 34, 4), 150, 20, legs=((60, 16), (104, 16), (146, 16)), seed=4); v.her((-92, 84, 5), 170)


def n2(p):
    """The river comes back up: its own bed, wet and slow, past the gate, for as long as one can look"""
    n, cell = 800, 1.5; yy, xx = np.mgrid[0:n, 0:n]*cell; xx -= 600; yy -= 400; Z = (spot(n, 30, 3)-.5)*4; C = np.array(STRAW)*.9*(.8+.35*spot(n, 26, 2)[..., None]); q = yy-40-34*np.sin(xx*.0135+.6)-10*np.sin(xx*.04); w = 46+5*np.sin(xx*.05)+4*np.sin(xx*.021); t = np.abs(q)/w; m = t < 1; h = 22*np.sqrt(np.clip(1-t**2.4, 0, 1))+5*spot(n, 30, 6); run = map_coordinates(spot(n, 12, 9), [np.clip(q*3+400, 0, n-1), np.clip((xx+600)/cell/6+40*spot(n, 60, 8), 0, n-1)], order=1); Z = np.where(m, np.maximum(Z, h), Z); wet = np.array((.40, .36, .38))*(.8+.5*spot(n, 14, 7)[..., None]); s = ((run > .6) & (t < .9))[..., None]; C = np.where(m[..., None], np.where(s, np.array((.78, .80, .84)), wet), C); tr = (np.abs(t-1.06) < .07)[..., None]; C = np.where(tr, np.array((.45, .36, .30)), C)
    v = View(p, Land(Z, C, cell, (-600, -400), WALL), Eye.game((0, 16, 0), (W, H)), EVENING, 9000); g = np.random.default_rng(8)
    for _ in range(26):
        x = g.uniform(-210, 210); y = 40+34*np.sin(x*.0135+.6)+10*np.sin(x*.04)+g.uniform(-26, 34); b = Bodies(); tuft(b, g, n=10, tall=15, col=(0x8F8A4E, 0x6F7040, 0xB5A560)); v.put(b, (x, y, level(Z, (-600, -400), cell, x, y)-1), hide=False)
    b = Bodies(); boat(b, 24, roll=14, pitch=-8); v.put(b, (62, 70, 18), 1.15, hide=False); b = Bodies(); gate(b); v.put(b, (-60, -46, 0), hide=False); fence(v, (-43, -10, 24, 58, 92, 126, 160, 194, 228), -46); fence(v, (-230, -196, -162, -128, -94, -77), -46); v.her((-58, -60, 0), 180)


def n3(p):
    """The dry skins of the mud get up on their corners, go to drink, and lie down somewhere else"""
    n, cell = 700, 1.5; yy, xx = np.mgrid[0:n, 0:n]*cell; xx -= 525; yy -= 400; Z = (spot(n, 30, 3)-.5)*3; C = np.array(STRAW)*.85*(.8+.35*spot(n, 26, 2)[..., None]); t = np.hypot((xx-96)/60, (yy-22)/27); C[t < 1] = (.50, .58, .66); C[(t >= 1) & (t < 1.22)] = (.42, .33, .28); v = View(p, Land(Z, C, cell, (-525, -400), WALL), Eye.game((0, 10, 0), (W, H)), EVENING, 9000); g = np.random.default_rng(4); pts = []
    for _ in range(1500):
        x, y = g.uniform(-195, 190), g.uniform(-90, 118); d = np.hypot((x-96)/60, (y-22)/27)
        if (abs(y-62+x*.3) < 40 and x < 60 or d < 1.9) and d > 1.28 and np.hypot(x+112, y+40) > 40 and all(np.hypot(x-a, (y-c)*1.2) > 24 for a, c in pts): pts.append((x, y))
    for x, y in sorted(pts, key=lambda q: -q[1]):
        b = Bodies(); m = int(g.integers(5, 7)); R = g.uniform(8.5, 12); a = np.arange(m+1)/m*6.283+g.uniform(0, 6); k = g.uniform(.8, 1.15, m); k = np.r_[k, k[0]]; up = g.uniform(2, 8, m); up = np.r_[up, up[0]]; ring = [(np.cos(q)*R*w, np.sin(q)*R*w*.9, 3+u) for q, w, u in zip(a, k, up)]; col = (0xE6D2B6, 0xD8C0A0, 0xCFB392)[g.integers(3)]
        b.sheet((ring, [(0, 0, 2.5)]*(m+1)), col, 0x7A5C4C); b.tube(ring, (.55,), 0xF1E2CA, n=m*3); v.put(b, (x, y, 0), shadow=(22, 15), hide=False)
    v.her((-112, -40, 0), 60)


def n4(p):
    """Balls of old rope and roots, rolled up the wall by the breath alone. In the morning they lie along the fence"""
    v = rest(p); g = np.random.default_rng(3); o = v.L.o; q = [(g.uniform(-900, 900), g.uniform(260, 2000), g.uniform(18, 30)) for _ in range(150)]+[(x, g.uniform(14, 62), g.uniform(7, 15)) for x in (-190, -128, -20, 36, 84, 150, 196, 120)]+[(x, 6, g.uniform(6, 10)) for x in range(-12, 210, 19)]
    for x, y, R in sorted(q, key=lambda k: -k[1]):
        z = level(v.L.Z, o, 5, x, y)
        if not v.free((x, y, z+R)): continue
        b = Bodies(); b.ball((0, 0, R), R*.8, 0x6A5040)
        for _ in range(int(min(R, 14)*2.6)): u = g.normal(size=3); u /= np.linalg.norm(u); w = np.cross(u, g.normal(size=3)); w /= np.linalg.norm(w); a0 = g.uniform(0, 6.3); b.hair([np.array([0, 0, R])+(u*np.cos(a0+t)+w*np.sin(a0+t))*R*g.uniform(.84, 1.12) for t in np.linspace(0, 2.3, 7)], R*.085, (0xC9A878, 0x9A7656, 0xE0C496, 0x5A4238, 0xB58A5E)[g.integers(5)])
        v.put(b, (x, y, z), shadow=(R*2.6, R*1.5), hide=False)
    yard(v, closed=False)


def stilt(b, g, tall, wide, green=False, step=0):
    """A piece of the old shore that has got up on its roots"""
    top = 0xB9A160 if not green else 0x9DB05C
    for i, (x, y) in enumerate(((-.62, .25), (.55, .3), (-.3, -.3), (.72, -.15))): x, y = x*wide, y*wide; f = np.sin(i*2.1+step)*wide*.5; s = wide/26; b.tube([(x*.8, y, tall), (x*1.25+f*.5, y*1.2, tall*.56), (x*1.05+f*.9, y*1.2, tall*.3), (x*1.1+f*1.3, y*1.4, 0)], (4.6*s, 2.3*s, 1.7*s, 1.2*s), 0x5B463A, n=10); [b.tube([(x*1.1+f*1.2, y*1.4, 3*s), (x*1.1+f*1.3+k*6*s, y*1.4-3, 0)], (1.2*s, .5*s), 0x5B463A, n=3) for k in (-1, 1)]
    deep = wide*.85
    for _ in range(9): a = g.uniform(0, 6.3); b.ball((np.cos(a)*wide*.5, np.sin(a)*wide*.3, tall+deep*g.uniform(.0, .5)), (wide*g.uniform(.3, .5), wide*.35, deep*g.uniform(.35, .5)), (0x7A5F4C, 0x8D6E55, 0x6C5343)[g.integers(3)])
    zt = tall+deep*.86; b.ball((0, 0, zt-3), (wide*.98, wide*.6, deep*.16), top); b.ball((-wide*.3, 0, zt-2), (wide*.6, wide*.5, deep*.2), top)
    for _ in range(int(14)): a = g.uniform(0, 6.3); x, y = np.cos(a)*wide*.7, np.sin(a)*wide*.45; b.tube([(x, y, tall+2), (x*1.04, y, tall-wide*.25), (x*1.04+g.normal()*2, y, tall-wide*g.uniform(.4, .9))], (.9*wide/26, .5*wide/26, .2), 0x6B5344, n=4)
    for _ in range(13): a = g.uniform(0, 6.3); r = g.uniform(0, .85); b.put(0, 0, zt); tuft(b, g, np.cos(a)*wide*r, np.sin(a)*wide*r*.5, 7, wide*(.95 if not green else .5), (0xC9AE62, 0x97904A, 0xE0CC86) if not green else (0x8FAE4E, 0x6E9142, 0xB9C867)); b.back()


def n5(p):
    """Pieces of the old shore, reeds and all, on roots as long as a house. They wade past and take no notice"""
    v = rest(p, flat=True); g = np.random.default_rng(6)
    for x, y, t, w, z in ((-560, 1500, 330, 90, -360), (420, 1250, 420, 100, -360), (-250, 700, 330, 62, -230), (250, 330, 250, 46, -128), (96, 62, 78, 27, 0)): b = Bodies(); stilt(b, g, t, w, step=x*.1); v.put(b, (x, y, z), shadow=(60, 16) if z == 0 else None, hide=False, least=1.2)
    yard(v)


def n6(p, near=None):
    """The chips of a thousand shells, one flock. It turns, and is bright; it turns again, and is gone"""
    v = rest(p, flat=True); g = np.random.default_rng(9); t = np.sort(g.random(6400)); a = t*7.4+.6; R = 90+330*t; x, y, z = np.cos(a)*R*(1+.3*t)-30, 720+np.sin(a)*R*.9, -330+620*t**.8+34*np.sin(a*2); wid = 12+34*np.sin(np.pi*t)**.7; x, y, z = x+g.normal(size=6400)*wid, y+g.normal(size=6400)*wid, z+g.normal(size=6400)*wid*.45; turn = np.sin(a*1.5+.5+g.normal(size=6400)*.25)
    for i in np.argsort(-y):
        X, Y, q = v.e.on((x[i], y[i], z[i]))
        if v.free((x[i], y[i], z[i])): d = np.array([np.sin(a[i]), .5*np.cos(a[i])])*q*g.uniform(3.2, 5.6); c = mixed(0x6F5A66, 0xFFE9C4, np.clip(turn[i]*.9+.45, 0, 1)); p.stroke([(X-d[0], Y-d[1]), (X+d[0], Y+d[1])], q*g.uniform(2.4, 3.8), c, dry=.1, tooth=.08, step=1, pick=0)
    yard(v)
    if near: near(v, g)


def n7(p, near=None):
    """Flat stones, one on the other. The lowest climbs up and lies down on top, and so the whole pile walks"""
    v = rest(p, flat=True); g = np.random.default_rng(12); cols = (0xB9A48C, 0xA08A76, 0xCBB79C, 0x8D7B70, 0xD6C6AC)
    for x, y, m, s, z in ((-420, 1000, 9, 4.2, -330), (150, 1150, 11, 4.6, -330), (-190, 520, 8, 2.6, -230), (330, 420, 10, 2.4, -130), (226, 250, 7, 1.9, -125), (-176, 64, 6, .9, 0), (-118, 58, 9, .8, 0), (24, 60, 11, 1.05, 0), (78, 66, 7, .95, 0), (146, 58, 12, 1., 0)):
        b = Bodies(); h = 0; sway = g.uniform(-.5, .5)
        for i in range(m): w = (13-7*i/m+g.normal()*1.6)*s; th = g.uniform(3.2, 5)*s; h += th*.9; b.ball((np.sin(i*.55+x)*3.4*s+sway*i*s*1.3, 0, h), (w, w*.75, th), cols[g.integers(5)], rot=(0, 0, g.normal()*6+sway*8)); h += th*.85
        k = 15*s*(1 if sway > 0 else -1); hh = h*g.uniform(.2, .8); b.ball((k+sway*hh*.2, -4, hh), (8*s, 6*s, 3.6*s), cols[g.integers(5)], rot=(0, 0, 62*np.sign(k))); v.put(b, (x, y, z), shadow=(h*1.4, 20*s) if z == 0 else None, hide=False, least=1.2)
    yard(v)
    if near: near(v, g, cols)


# ---- the harbour on the first shore

def cliff(seed, lip=0, slab=True, n=800, cell=1.8):
    """The edge of the first shore towards us, and everything below it"""
    Z, C, o, r, a = hole(n, cell, (0, -420), 900, ((-430, 200), (-620, 200), (-800, 500)), seed); yy, xx = np.mgrid[0:n, 0:n]*cell+o[0]; e = lip+9*np.sin(xx*.03+seed)+6*np.sin(xx*.08); S = np.where(yy > e, 1.5*np.sin(xx*.05)+np.clip(yy-130, 0, 200)*1.6, -1e9); c2 = np.array((.74, .63, .50))*(.8+.35*spot(n, 30, 4)[..., None]); return Land(Z, C, cell, o, WALL, S, 40, c2)


def h1(p):
    """By day, from the game's eye: landing stages over nothing, and under them hang the boats"""
    v = View(p, cliff(4, 34), Eye.game((0, -20, 0), (W, H)), MORNING, 900); g = np.random.default_rng(3); xs = (-128, -20, 92)
    for x, far, down in zip(xs, (62, 88, 54), ((70, 20), (150, 55), (110, 30))):
        for d, s in zip(down, (-1, 1)):
            bx, by = x+s*24, 30-far*.72; b = Bodies(); boat(b, 78+s*8); v.put(b, (bx, by, -d), 1.1, hide=False)
            for e in (-14, 14): v.line([(bx, by+e, -d+8), (x+s*6, by+e*.5, 0)], .8, ROPE)
    for x, far in zip(xs, (62, 88, 54)): v.stage((x, 42, 2), far+6, 16, 180, legs=((6, 14), (far, 14)), seed=x % 7)
    for x in (-70, 40, 150): v.house((x, 84, 0))
    v.her((-18, -34, 2), 0)


def h2(p):
    """By day, from the side: steps that end in the air, and the boats on their ropes, one below the other"""
    n, cell = 700, 3.; yy, xx = np.mgrid[0:n, 0:n]*cell; xx -= 1050; yy -= 300; e = -70+22*np.sin(yy*.013)+9*np.sin(yy*.05); Z = np.where(xx < e, 0., -700)+(spot(n, 30, 2)-.5)*4; Z = np.where(xx < e-130, 46., Z); far = xx > 560+60*np.sin(yy*.01); Z = np.where(far, -40.+np.clip(xx-620, 0, 400)*.25, Z); Z = np.where((xx > 420+60*np.sin(yy*.01)) & ~far, -260, Z); C = np.array((.74, .63, .50))*(.8+.35*spot(n, 30, 4)[..., None]); v = View(p, Land(Z, C, cell, (-1050, -300), WALL), low((60, -260, 66), 9, 0, 620, (.5, .42)), LOW, 620, 0xDBE2E2); g = np.random.default_rng(3)
    for y, l in ((420, 96), (240, 110), (80, 104)):
        x0 = -78+22*np.sin(y*.013)+9*np.sin(y*.05)
        for i, (dx, d) in enumerate(((l-22, 60), (l-66, 130))):
            if i and y == 420: continue
            b = Bodies(); boat(b, g.normal()*14, roll=8); v.put(b, (x0+dx, y-4, -d), 1.25, hide=False)
            for a in (-17, 17): v.line([(x0+dx+a, y-4, -d+8), (x0+dx+a*.3, y, 0)], .7, ROPE)
        v.stage((x0-6, y, 2), l, 24, 90, legs=((10, 34), (l*.55, 26)), seed=y % 5)
    for y in (300, 130): v.house((-160, y, 0), 50)
    v.her((18, 82, 3), 95)


def h3(p):
    """At night, from the side: the breath goes out, and every boat stands over its stage, tight on its rope"""
    n, cell = 700, 3.; yy, xx = np.mgrid[0:n, 0:n]*cell; xx -= 1050; yy -= 300; e = -70+22*np.sin(yy*.013)+9*np.sin(yy*.05); Z = np.where(xx < e, 0., -700)+(spot(n, 30, 2)-.5)*4; Z = np.where(xx < e-130, 46., Z); far = xx > 560+60*np.sin(yy*.01); Z = np.where(far, -40.+np.clip(xx-620, 0, 400)*.25, Z); C = np.array((.74, .63, .50))*(.8+.35*spot(n, 30, 4)[..., None]); v = View(p, Land(Z, C, cell, (-1050, -300), WALL), low((60, -260, 52), 1, 0, 620, (.5, .62)), NIGHT, 620, 0x4A5A78, sky=(0x2E3B58, 0x6F7C95)); g = np.random.default_rng(3)
    for y, l in ((420, 96), (240, 110), (80, 104)):
        x0 = -78+22*np.sin(y*.013)+9*np.sin(y*.05); v.stage((x0-6, y, 2), l, 24, 90, legs=((10, 34), (l*.55, 26)), seed=y % 5)
        for i, (dx, d) in enumerate(((l-22, 96), (l-62, 140))):
            lean = 16+g.normal()*4
            for a in (-12, 12): v.line([(x0+dx, y, 3), (x0+dx+lean*.4+a*.5, y, d*.55), (x0+dx+lean+a, y, d+2)], .8, 0xB9AE9A)
            b = Bodies(); boat(b, g.normal()*12, pitch=-9+g.normal()*5, roll=-12); v.put(b, (x0+dx+lean, y, d), 1.3, hide=False)
    for y in (300, 130): v.house((-160, y, 0), 50)
    v.her((10, 76, 3), 95)


def h4(p):
    """At night, from the game's eye: a boat over her, larger than it should be, and its shadow on the boards"""
    v = View(p, cliff(4, 20), Eye.game((0, -20, 0), (W, H)), NIGHT, 700, 0x53617E); g = np.random.default_rng(5)
    for x, far in ((-120, 60), (4, 96), (126, 62)): v.stage((x, 30, 2), far, 18, 180, legs=((6, 14), (far-6, 14)), seed=x % 7)
    v.p.stroke([v.e.on(q)[:2] for q in ((-8, -48, 3), (4, -46, 3), (18, -44, 3))], 24, 0x6E7898, multiply=True, dry=.1, tooth=.1); v.her((-2, -22, 2), 0, arm=(6, -3, 22))
    for x, y, z, a in ((-120, -14, 92, 80), (126, -18, 120, 96), (22, -30, 104, 30)):
        gx = {-120: -120, 126: 126, 22: 4}[x]
        for c in (-9, 9): v.line([(gx, y+6, 20 if x == 22 else 3), (x+c*.4, y+c, z)], .8, 0xB9AE9A)
        b = Bodies(); boat(b, a, pitch=6, roll=-10); v.put(b, (x, y, z), 1.2, hide=False)


# ---- the pool of sun

DIM = dict(sun=(.25, .3, 1.), warm=(.14, .15, .15), cool=(.46, .52, .60)); LIGHT[id(DIM)] = (-.25, -.1, 1)


def floor(pool, n=800, cell=3., seed=3, hilly=34, size=1.):
    """The ground down there, and where the sun falls on it. Behind the pool it is still green, before it nothing is awake yet"""
    yy, xx = np.mgrid[0:n, 0:n]*cell; xx -= n*cell/2; yy -= 300; x, y, R = pool; Z = (spot(n, 60, seed)-.5)*hilly+(spot(n, 14, seed+1)-.5)*4; d = np.hypot(xx-x, (yy-y)*1.15)/R*wobble(np.arctan2(yy-y, xx-x), 5, .8); back = np.exp(-np.clip(x-xx, 0, 1e9)/(R*1.5))*(np.abs(yy-y) < R*(.9+.08*np.sin(xx*.06)))*(xx < x); g = np.clip(np.where(d < 1, 1, back*.85), 0, 1)[..., None]; C = np.array((.52, .47, .46))*(.75+.5*spot(n, 24, seed+2)[..., None]); grn = np.array((.50, .56, .34))*(.75+.5*spot(n, 8, seed+3)[..., None]); C = C*(1-g)+grn*g; lit = np.clip((1-d)*14, 0, 1)[..., None]; C = C*(1-lit)+lit*(np.array((1.16, .98, .60))*(.82+.34*spot(n, 9, seed+5)[..., None])); return Z, C, (-n*cell/2, -300.), d


def walker(b, g, tall, leaves=4, kind=0):
    """A plant that has pulled its roots out and goes along with the sun"""
    lean = g.normal(size=2)*tall*.1+(tall*.12, 0); top = np.array([lean[0], lean[1], tall]); k = tall/30
    for i in range(5): a = i*1.257+g.uniform(0, .5); q = np.array([np.cos(a), np.sin(a)*.8, 0]); b.tube([(0, 0, 7*k), q*4*k+(0, 0, 5.5*k), q*8*k, q*(9.5+g.uniform(0, 3))*k+(0, 0, .2)], (1.3*k, 1.1*k, .9*k, .4*k), (0xA98660, 0x8D6E50)[i % 2], n=6)
    b.tube([(0, 0, 6*k), (lean[0]*.2, lean[1]*.2, tall*.5), tuple(top)], (1.6*k, 1.2*k, .9*k), 0x7F8E4A, n=7)
    for i in range(leaves):
        a = i*2.4+g.uniform(0, .6); h = g.uniform(.45, 1) if kind else g.uniform(.82, 1); l = tall*g.uniform(.34, .5); u = np.array([np.cos(a), np.sin(a), 0]); c = np.array([0, 0, 1.])*tall*h+np.r_[lean*h**2, 0]; n_ = np.array([-u[1], u[0], 0]); m = [c+u*l*s+np.array([0, 0, 1])*l*(.5*s-.55*s*s) for s in np.linspace(0, 1, 7)]; w = l*(.36 if kind else .5)*np.sin(np.pi*np.linspace(.06, .97, 7)**.8); col = (0xA3B655, 0x8CA548, 0xC0C76C)[int(g.integers(3))]; b.sheet(([q+n_*v_ for q, v_ in zip(m, w)], m), col, 0x6F8440); b.sheet((m, [q-n_*v_ for q, v_ in zip(m, w)]), col, 0x6F8440)
    if g.random() < .5:
        c = (0xF2DF9C, 0xE9B04C, 0xF1E6C4)[int(g.integers(3))]
        for a in np.arange(7)*.898: b.ball(top+(np.cos(a)*3*k, np.sin(a)*3*k, 1.6*k), (1.9*k, .8*k, .4*k), c, rot=(np.degrees(a), 0, 0))


def s1(p):
    """From far: one hour of sun goes over the ground of the deep, and a green trail closes behind it"""
    Z, C, o, d = floor((70, 400, 150), hilly=44); v = View(p, Land(Z, C, 3, o, WALL), low((0, -260, 190), 15, 0, 620, (.5, .36)), DIM, 9000, sky=(0x3E4856, 0x66727E)); g = np.random.default_rng(4); a, b_ = v.e.on((-70, 400, 0)), v.e.on((200, 400, 0)); yy, xx = np.mgrid[0:H, 0:W]; t = np.clip(1-yy/v.e.on((60, 400, 0))[1], 0, 1); l, r = a[0]+t*210, b_[0]+t*150; f = np.clip((xx-l)/30, 0, 1)*np.clip((r-xx)/30, 0, 1)*(yy < a[1]+18); p.im[:] = np.clip(p.im+gaussian_filter(f, 5)[..., None]*np.array((.34, .30, .20))*(.5+.5*t[..., None]), 0, 1)
    q = [(60+np.cos(u)*150*k-16, 400+np.sin(u)*122*k) for u, k in zip(g.uniform(0, 6.3, 46), g.uniform(.1, 1.02, 46)**.6)]+[(g.uniform(-330, -100), 400+g.normal()*50) for _ in range(7)]
    for x, y in sorted(q, key=lambda a: -a[1]): b = Bodies(); walker(b, g, g.uniform(18, 58), int(g.integers(3, 6)), int(g.integers(2))); v.put(b, (x, y, level(Z, o, 3, x, y)), 1., shadow=(10, 14), hide=False)
    v.her((-90, -20, level(Z, o, 3, -90, -20)), 150)


def s2(p):
    """From the game's eye: its rim wakes what lies before it, and behind it everything folds up again"""
    n, cell = 700, 1.5; Z, C, o, d = floor((30, 40, 118), n, cell, hilly=10); v = View(p, Land(Z, C, cell, o, WALL), Eye.game((0, 20, 0), (W, H)), DIM, 9000); g = np.random.default_rng(6); q = []
    for _ in range(330):
        x, y = g.uniform(-205, 205), g.uniform(-95, 150); k = np.hypot(x-30, (y-40)*1.15)/118; q.append((y, x, k, 't'))
    for x, y, t in ((96, 84, 44), (20, 104, 36), (62, 2, 40), (-62, 62, 30), (130, 20, 30), (34, 52, 52), (100, 44, 24), (-20, 84, 24), (4, 22, 30), (76, 120, 34), (-108, 44, 24), (-150, 70, 18)): q.append((y, x, t, 'w'))
    for y, x, k, w in sorted(q, key=lambda a: -a[0]):
        b = Bodies(); z = level(Z, o, cell, x, y)
        if w == 't':
            if k < 1: tuft(b, g, n=8, tall=9+7*(1-k), col=(0x8FAE4E, 0xA9C25A, 0x6E9142)); g.random() < .3 and b.ball((0, 0, 11), 2.2, (0xF0D070, 0xE8EAD0)[g.integers(2)])
            elif x < 10 and abs(y-40) < 100 and g.random() < .8: tuft(b, g, n=7, tall=5, col=(0x5E6E48, 0x4E5E44))
            else: b.ball((0, 0, .6), (2, 2, 1.6), 0x6B6262)
            v.put(b, (x, y, z), hide=False)
        else: walker(b, g, k, 5, int(g.integers(2))); v.put(b, (x, y, z), shadow=(9, k*.55), hide=False)
    v.her((-34, -18, 0), 130)


def s3(p):
    """One that walks with it: whoever carries a garden cannot stay where it is dark"""
    n, cell = 700, 1.5; Z, C, o, d = floor((70, 60, 150), n, cell, hilly=10); v = View(p, Land(Z, C, cell, o, WALL), low((0, -190, 60), 9, 0, 760, (.5, .5)), DIM, 9000, sky=(0x3E4856, 0x66727E)); g = np.random.default_rng(3)
    for x, y, t in ((220, 210, 88), (120, 190, 60), (10, 170, 72), (150, 80, 66), (56, 40, 84), (-20, 84, 40), (104, 10, 34), (0, 14, 26)): b = Bodies(); walker(b, g, t, 6, int(g.integers(2))); v.put(b, (x, y, 0), shadow=(14, t*.5), hide=False)
    for _ in range(90):
        x, y = g.uniform(-150, 190), g.uniform(-70, 140); k = np.hypot(x-70, (y-60)*1.15)/150; b = Bodies(); tuft(b, g, n=7, tall=10 if k < 1 else 5, col=(0x8FAE4E, 0xA9C25A, 0x6E9142) if k < 1 else (0x5E6E48, 0x4E5E44)); abs(x-40) > 40 and v.put(b, (x, y, level(Z, o, cell, x, y)), hide=False)
    v.her((-62, -20, 0), 110)


ALL = [e1, e2, e3, e4, e5, n1, n2, n3, n4, n5, n6, n7, h1, h2, h3, h4, s1, s2, s3]; DARK = (15, 16, 17, 18, 19)


NAMES = (('Shore below shore', 'the old shores as steps, with boats on them', ''),
         ('A whole land below', 'the ground ends, and far below are trees and a river bed', 'chosen'),
         ('The shade goes down', 'the morning sun on one wall of the hole', 'for the moment when the gate opens'),
         ('Full of morning', 'mist fills the hole, and five tops look out', ''),
         ('The river that never lands', 'a river falls over the edge and becomes mist', ''),
         ('The old lake, for one night', 'mist up to the old shore, with boats on it', 'open'),
         ('The river goes home', 'its wet bed comes up and moves past the gate', 'open'),
         ('The skins of the mud', 'dry pieces of mud go to the water and drink', ''),
         ('Balls of rope and roots', 'the wind rolls them up the wall to the fence', ''),
         ('Shores on roots', 'pieces of the shore with reeds walk past', ''),
         ('A thousand shells', 'one flock. It is bright when it turns', 'chosen'),
         ('Stones that climb over themselves', 'the lowest stone climbs on top, so the pile walks', 'chosen'),
         ('The harbour by day', 'the boats hang below the landing stages', 'chosen'),
         ('The harbour from the side', 'stages and steps that end in the air', ''),
         ('The harbour at night', 'the wind from below lifts the boats on their ropes', 'chosen'),
         ('A boat above her', 'the same night, from the game’s view', ''),
         ('An hour of sun', 'the sun moves over the ground, plants go with it', ''),
         ('The pool of sun', 'at its edge plants wake up, behind it they close', 'chosen'),
         ('The plants that walk', 'they stand on their own roots', ''),
         ('The whole world', 'home at the edge, the heath to the left, the shores as rings', 'chosen'))
GROUPS = {1: 'The edge, in the morning', 6: 'The evening on which it comes up', 13: 'The harbour on the first shore', 17: 'The pool of sun', 20: 'The world'}


def page(folder, path):
    """All on one sheet. The world takes the room of four"""
    from PIL import Image, ImageDraw
    from brush import letters
    gap, head, foot, top = 36, 62, 138, 190; cw, ch = W+gap, H+head+foot; im = Image.fromarray((np.clip(Paper(gap+4*cw, top+6*ch+20, 0xEFE4CC, 9).im, 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im); ink, mark = (46, 38, 32), (196, 87, 28); d.text((gap, 74), 'The deep', font=letters(84, True), fill=ink, anchor='lm'); d.text((gap, 146), 'Twenty rough ideas. A star marks what was chosen on 1 January 2027.', font=letters(38), fill=ink, anchor='lm')
    at = {i: ((i-1) % 4, (i-1)//4) for i in range(1, 17)}; at.update({20: (0, 4), 17: (2, 4), 18: (3, 4), 19: (2, 5)})
    for i, (cx, cy) in at.items():
        x, y = gap+cx*cw, top+cy*ch+head; q = Image.open(f'{folder}/{i:02}.png').convert('RGB'); im.paste(q, (x, y)); name, what, why = NAMES[i-1]; y += q.size[1]
        if i in GROUPS: d.text((x, y-q.size[1]-30), GROUPS[i], font=letters(44, True), fill=mark, anchor='lm')
        d.text((x, y+44), str(i), font=letters(74, True), fill=ink, anchor='lm'); k = x+(50 if i < 10 else 84); d.text((k, y+30), name, font=letters(42, True), fill=ink, anchor='lm'); d.text((k, y+72), what, font=letters(31), fill=ink, anchor='lm')
        if why == 'chosen': d.polygon([(k+14+np.sin(a*np.pi/5)*(14 if a % 2 == 0 else 6), y+110-np.cos(a*np.pi/5)*(14 if a % 2 == 0 else 6)) for a in range(10)], fill=mark)
        if why: d.text((k+38*(why == 'chosen'), y+110), why, font=letters(31), fill=mark, anchor='lm')
    im.save(path); return im.size


if __name__ == '__main__':
    from PIL import Image
    if sys.argv[2] == 'page': print(page(sys.argv[1], f'{sys.argv[1]}/../deep.png')); sys.exit()
    for a in sys.argv[2:]: i = int(a); t = time.time(); p = Paper(W, H, 0x6A7284 if i in DARK else 0xC9A884 if 6 <= i <= 12 else 0xE6DCC6, 40+i); ALL[i-1](p); Image.fromarray((np.clip(p.im, 0, 1)*255).astype(np.uint8)).save(f'{sys.argv[1]}/{i:02}.png'); print(i, ALL[i-1].__name__, p.marks, 'strokes', round(time.time()-t, 1), 's', flush=True)
