"""python tools/paint/below.py OUT.png NAME: the chosen ideas for the deep, painted properly. NAME: land, drip, fog, day, night, pool, stones, shells. A large one takes several goes: call it again until the picture is there. With `small` it is half as large, for a quick look.

All from the game's own eye: 56 degrees down, 460 away, 400 wide. Taper is 22 high. What lies far below is smaller there by itself.
"""
import sys

import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates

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
LATE = dict(sun=(-.62, -.42, .66), warm=(1.04, .95, .80), cool=(.52, .57, .70)); deep.LIGHT[id(LATE)] = (-.66, -.4, .62)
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
    X, Y, q = v.e.on((x, y, z))
    if v.veil[min(max(int(Y), 0), H-1), min(max(int(X), 0), W-1)] > .4: return
    a = max(float(v.haze(x, y, z)), float(v.veil[min(max(int(Y), 0), H-1), min(max(int(X), 0), W-1)])*.9); r *= q; f = lambda c: mixed(c, v.col, a*.85); w = lambda: g.uniform(.8, 1.15); p = v.p
    p.stroke([(X-r*.2, Y+r*.1), (X-r*2.1, Y+r*.5)], r*1.3, mixed(0x8C90A6, 0xFFFFFF, a*.7), multiply=True, dry=.1, tooth=.08, step=1)
    for dx, dy, k, col in ((0, -.5, 1.9, c[2]), (.15, -.95, 1.55, c[1]), (.45, -1.3, .85, c[0])): p.stroke([(X+(dx-.35)*r, Y+dy*r*w()), (X+(dx+.35)*r, Y+dy*r*w())], k*r*w(), f(col), dry=.1, tooth=.1, step=1, pick=0)


def puffs(at, seed=4, low=-420, c=0xFAFAF6, shade=0xB4C3D2):
    """Clouds that float between the edge and the ground below. at: where in the picture, how wide, how high. Each one lays its shade on the land under it"""
    def veil(P, K, e):
        def lay_(col):
            from cut import Scene
            q = Scene(W, H, 0, 0, seed, (-.75, -.66)); q.C = col.astype(np.float32); under = ((K == 0) | (P[..., 2] < low)).astype(np.float32); all_ = np.zeros((H, W), np.float32); still = np.random.default_rng(seed)
            for shadow in (1, 0):
                for k, (x, y, w, h) in enumerate(at):
                    q.r = np.random.default_rng(seed*50+k)
                    if shadow: b = q.C.copy(); a = q.cloud((x+.05)*W, (y+.13)*H, w*W*.9, h*H*.8, 0, 0, 30, flat=False, where=under); q.C = b*(1-.30*a[..., None]*(1-np.array((.45, .55, .75))))
                    else: all_ = np.maximum(all_, q.cloud(x*W, y*H, w*W, h*H, c, shade, 34, flat=False, where=under))
            return q.C, all_
        return lay_
    return veil


def at_(u, v, z=0.):
    """Which place of the world lies at u, v of the picture (0 to 1) if its height is z"""
    e = Eye.game((0, 0, 0), (W, H)); a, b = (u-.5)*W/e.focal, (.5-v)*H/e.focal; d = e.F+e.R*a+e.U*b; return (e.at+d*(z-e.at[2])/d[2])[:2]


def land(p):
    """A whole land below. She stands on the tip of the headland. The edge runs from north-west to south-east, and Gran's yard lies behind her"""
    n, cell, up, one, two = 1300, 2.0, 1060, -1500, -1960; xx, yy, s = grid(n, cell, 3, up); o = (-n*cell/2, -n*cell/2+up); g = np.random.default_rng(7)
    lip_ = [(-1200, 330)]+[tuple(at_(u, v)) for u, v in ((-.1, -.13), (.0, -.03), (.10, .07), (.20, .13), (.28, .24), (.36, .31), (.43, .40), (.48, .475), (.525, .505), (.565, .50), (.61, .57), (.68, .67), (.75, .76), (.82, .87), (.90, .95), (1., 1.06), (1.1, 1.16))]+[(1200, -560)]
    lip = lumps(xx, lip_)+4*np.sin(xx*.075)+3*np.sin(xx*.19+1)+2.5*(s(12, 9)-.5)*4; path = [tuple(q) for q in line([at_(u, v) for u, v in ((.80, .24), (.76, .31), (.70, .37), (.64, .43), (.58, .455), (.53, .47))], 40)]
    top = heath_floor(xx, yy, s, path); rim = np.clip(1-(yy-lip)/9, 0, 1)[..., None]; top = top*(1-rim*.6)+np.array((.80, .70, .55))*rim*.6; S = np.where(yy > lip, 2.5*(s(40, 5)-.5)*2, -1e9)
    # The land below ends as well: there is a second edge, and under it a second ground
    f = s(300, 11); shore = lumps(xx, [(-1400, 1500)]+[tuple(at_(u, v, one)) for u, v in ((-.1, .40), (.0, .45), (.07, .53), (.14, .55), (.20, .65), (.29, .69), (.34, .80), (.43, .86), (.48, .99), (.6, 1.1))]+[(1400, 300)])+22*np.sin(xx*.021)+14*np.sin(xx*.05); d = yy-shore; Z = one+70*(f-.5)+20*(s(80, 12)-.5); Z = np.where(d < 0, Z+(two-one)*np.clip(-d/46, 0, 1), Z)
    for u, v, w, h in ((.17, .30, 90, 150), (.335, .50, 60, 110), (.02, .26, 120, 190)): x, y = at_(u, v, one); k = np.hypot((xx-x)/1.5, yy-y)*(1+.22*np.sin(3*np.arctan2(yy-y, xx-x)+u*9)+.1*np.sin(7*np.arctan2(yy-y, xx-x))); Z += h*np.clip((w-k)/16, 0, 1)*(d > 20)
    k = s(120, 13)[..., None]; C = np.array((.74, .69, .55))*(.80+.36*k); wood = np.clip((s(200, 14)-.47)*7, 0, 1)*np.clip((d-14)/20, 0, 1); C = C*(1-wood[..., None])+np.array((.47, .53, .40))*(.80+.36*k)*wood[..., None]
    for u, w in ((30, 7), (66, 6), (118, 8), (190, 8), (280, 8)): r = np.exp(-((d-u-16*np.sin(xx*.016+u))/w)**2)[..., None]*.5*(1-wood[..., None]); C = C*(1-r)+np.array((.92, .86, .72))*r        # where the water stood, line by line
    mid = line([at_(u, v, one) for u, v in ((.34, .16), (.30, .33), (.245, .42), (.26, .55), (.20, .64), (.215, .74))], 300); bed = np.full_like(xx, 1e9)
    for a, c in mid: q = np.s_[max(int((c-o[1])/cell)-30, 0):int((c-o[1])/cell)+30, max(int((a-o[0])/cell)-30, 0):int((a-o[0])/cell)+30]; bed[q] = np.minimum(bed[q], np.hypot(xx[q]-a-9*np.sin(c*.03), yy[q]-c))
    m = np.clip((15-bed)/5, 0, 1)[..., None]*(d > 0)[..., None]; C = C*(1-m)+np.array((.93, .87, .76))*m; m = (np.exp(-((bed-17)/4.)**2)*(d > 0))[..., None]*.7; C = C*(1-m)+np.array((.42, .38, .36))*m; deep_ = (d < -40)[..., None]; low_wood = np.clip((s(150, 17)-.5)*7, 0, 1)[..., None]; C = np.where(deep_, np.array((.78, .82, .84))*(1-low_wood)*(.90+.2*k)+np.array((.56, .66, .68))*low_wood, C)
    sky = ((.035, .33, .16, .11), (.29, .60, .11, .07), (.245, .93, .09, .06), (.03, 1.0, .11, .09), (.505, .93, .10, .06), (.17, .20, .08, .04))
    near, far_ = deep.layers((0xA08068, 0x866552, 0xB59478, 0x765a4d, 0x957562, 0xC2A384), tall=15), deep.layers((0x9C8C80, 0x8C7E78, 0xA8988A, 0x94857C), tall=120); wall_ = lambda x, y, z: np.where((z < one-60)[..., None], far_(x, y, z), near(x, y, z))
    L = Land(Z, np.clip(C*(.70, .74, .80), 0, 1), cell, o, wall_, S, 46, np.clip(top, 0, 1)); v = View(p, L, Eye.game((0, 0, 0), (W, H)), LATE, 2100, 0xC4D2DC, sizes=FINE, veil=puffs(sky)); low_ = lambda x, y: level(Z, L.o, cell, x, y)
    q = []; G = ((0xB5BA8C, 0x7F8C60, 0x4E5E54), (0xA8B182, 0x70805A, 0x475850), (0xBDB288, 0x87845E, 0x565E54))
    for _ in range(60000):
        x, y = g.uniform(-800, 800), g.uniform(380, 1850); i, j = int((y-o[1])/cell), int((x-o[0])/cell)
        if d[i, j] > 16 and bed[i, j] > 22 and g.random() < wood[i, j]*.30+.008: q.append((y, x, 'tree'))
    for _ in range(16000):
        x, y = g.uniform(-1400, 200), g.uniform(900, 2350); i, j = int((y-o[1])/cell), int((x-o[0])/cell)
        if 0 <= i < n and 0 <= j < n and d[i, j] < -50 and g.random() < low_wood[i, j, 0]*.3+.01: q.append((y, x, 'tree'))
    print(len(q), 'trees')
    for u, v_ in ((.425, .615), (.442, .595), (.458, .625), (.412, .64)): x, y = at_(u, v_, one); q.append((y, x, 'house'))
    for u, v_, a in ((.365, .80, 30), (.335, .735, 70), (.395, .85, 10)): x, y = at_(u, v_, one); q.append((y, x, a))
    for y, x, what in sorted(q, key=lambda a: -a[0]):
        z = low_(x, y)
        if what == 'tree': small_tree(v, x, y, z, g.uniform(3.2, 6)*(1 if z > one-200 else .5), G[int(g.integers(3))], g); continue
        b = Bodies()
        if what == 'house': House(b, [(-34, 0), (34, 6)], [15, 18, 18], [12, 13, 13], [26, 34, 34], TURF, name='f', n=8)
        else: boat(b, what, roll=22, size=1.6)
        v.put(b, (x, y, z), .36, shadow=(14, 9), least=1.)
    # up here
    edge = lambda x: float(np.interp(x, xx[0], lip[0])); z0 = lambda x, y: float(S[int((y-L.o[1])/cell), int((x-L.o[0])/cell)])
    for _ in range(170):
        x = g.uniform(-205, 205); y = edge(x)+(g.uniform(1, 7) if g.random() < .5 else g.uniform(8, 150))
        if y > 128 or min(np.hypot(x-a, y-c) for a, c in path) < 15 or (x > 96 and 44 < y < 118): continue
        b = Bodies(); tuft(b, g, n=int(g.integers(5, 11)), tall=g.uniform(5, 10), col=(0xCDB469, 0xA9924F, 0xE3CE8E, 0x8C7B4C)) if g.random() < .8 else b.ball((0, 0, .8), (g.uniform(1.5, 3.4), g.uniform(1.5, 2.6), 1.7), (0xD3C8B6, 0x9C9088, 0x6B6470)); v.put(b, (x, y, max(z0(x, y), 0)), hide=False)
    b = Bodies(); h = House(b, [(112, 88), (262, 96)], [23, 23, 21, 17], [13, 13, 12, 11], [37, 37, 33, 26], TURF, name='g'); h.stones(g, 120); h.crest(g, .1); h.grass(g, 240, 5, STRAWS); h.rope(g, (.1, .26, .42, .58)); h.smoke(.34); door(b, (h.foot(.28, -1)*.7+h.on(.28, -1)*.3)*[1, 1, 0], h.along[7], -h.side[7], 20, 11, leaf=False); v.put(b, (0, 0, 0), shadow=None, hide=False)
    wall = [[tuple(at_(a, c)) for a, c in q] for q in (((.205, -.02), (.28, .09), (.36, .19), (.43, .27), (.475, .345)), ((.625, .475), (.68, .565), (.745, .655), (.81, .755), (.88, .83), (.96, .91), (1.05, 1.0)))]
    for part in wall:
        for a, c in sorted(zip(part[:-1], part[1:]), key=lambda q: -q[0][1]): b = Bodies(); row(b, [a, c], g, 3.3, 3); v.p.stroke([v.e.on((x-7, y+2, .3))[:2] for x, y in line([a, c], 6)], 11*U, 0x9A92A8, multiply=True, dry=.1, tooth=.1); v.put(b, (0, 0, 0), hide=False)
    x, y = at_(.655, .40); b = Bodies(); b.put(x, y, 0, -38); [b.limb((x, y, 0), (x, y, 7), 1.2, 1.1, 0x6E5644) for x in (-13, 13) for y in (-2.5, 2.5)]; b.sheet(([(-17, 4, 7.5), (17, 4, 7.5)], [(-17, -4, 7.5), (17, -4, 7.5)]), (0xC9A57A, 0xA17D5A, 0x6B5344)); b.back(); v.put(b, (0, 0, 0), hide=False)
    x, y = at_(.527, .47); v.her((x, y, 1), 235)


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


FOG = dict(sun=(-.5, -.45, .74), warm=(.66, .67, .62), cool=(.50, .56, .64)); deep.LIGHT[id(FOG)] = (-.5, -.45, .74)
# the basins of the second shore: where, how high their rim is, how wide, how old (0 thin and white, 1 thick and grown over), and into which one they run over
BOWLS = ((-182, 46, 44, 30, .25, 5), (-112, 44, 40, 38, .95, 6), (-30, 42, 44, 24, 0., 7), (36, 42, 36, 40, .55, 8), (112, 42, 42, 27, .05, 9), (-158, -4, 14, 27, .6, 11), (-92, -10, 6, 24, 0., 12), (-14, -14, 8, 43, 1., 13), (66, -12, 12, 26, .2, 14), (134, -14, 10, 38, .85, 15), (172, 44, 34, 34, .75, 9),
         (-186, -56, -16, 36, .1, 17), (-106, -58, -22, 29, .7, 18), (-42, -70, -24, 24, .05, 19), (40, -62, -22, 34, .4, 19), (104, -72, -28, 30, 0., 20), (172, -66, -24, 36, .65, 21), (-150, -112, -52, 34, .85, None), (-72, -118, -54, 30, .2, None), (4, -116, -54, 36, .95, None), (74, -120, -58, 28, .1, None), (140, -124, -60, 34, .5, None))


def sheet(v, g, z0, A, B, E, z, Z2, w):
    """Water that runs over: a thin sheet with gaps, narrow at the rim. It bends, and it spreads where it lands"""
    d = (E-B)/(np.hypot(*(E-B))+1e-6); c = np.array((-d[1], d[0])); turn = g.choice((-1, 1))*g.uniform(1.2, 2.6); U_ = np.linspace(0, 1, 12)
    def at(u, o):
        q = B*(1-u)+E*u+c*(turn*np.sin(u*3.14)*u*1.6+o*w*(.50+.22*u+.75*u**4)); return (*q, max(z-.8-(z-.8-Z2+1.2)*u**1.9, min(z0(*q)+.5, z-.8)) if u < .97 else Z2-1.2)
    for o in np.linspace(-.8, .8, 5): v.line([(*(A+c*o*w*.4), z-1.3)]+[at(u, o) for u in U_], w*.34, mixed(0xA9CDCE, 0xD5E8E7, g.random()), load=.75)
    for o in g.uniform(-1, 1, 9): a, b = sorted(g.uniform(0, 1, 2)); b = min(b+.25, 1); v.line([at(u, o+.12*np.sin(u*5+o*9)) for u in np.linspace(a, b, 8)], g.uniform(.5, 1.1), (0xFFFFFF, 0xEFF8F6, 0x86B3B8)[int(g.choice(3, p=(.5, .3, .2)))], press=(.4, 1, .5))
    for o in np.linspace(-1.5, 1.5, 13): q = at(1, o*.75); t = np.arctan2(d[1], d[0])+o*.8+g.normal()*.3; l = g.uniform(.8, 2.6); v.line([q, (q[0]+np.cos(t)*l, q[1]+np.sin(t)*l, Z2-1.2)], g.uniform(.5, 1.0), 0xFFFFFF, press=(1, .8, .5))
    for k in (1.3, 2.1, 3.1): a = np.arctan2(d[1], d[0]); v.p.stroke([v.e.on((E[0]+np.cos(a+u)*w*k, E[1]+np.sin(a+u)*w*k, Z2-1.5))[:2] for u in np.linspace(-1.2, 1.2, 9)+g.normal()*.2], max((1.3-.25*k)*U*.5, 1), 0xF6FFFC, dry=.1, tooth=.1, step=2, pick=0)


def meadow(v, g, net, n, nearest, fall, z0):
    """Moss that has grown through an old net. It hangs by its ropes and sags in the middle, its edge is uneven, and in places one sees the net"""
    x, y, z, w, l, sag = net; f = g.uniform(0, 6.3, 6); wave = lambda u, k: .6*np.sin(u*5.1+f[k])+.4*np.sin(u*11.7+f[k+1]); HOLD = (-.98, -.5, .04, .52, .98)
    def hang(u, t):
        dip = np.interp(abs(u-min(HOLD, key=lambda k: abs(k-u))), (0, .25), (0, 1)); e = abs(t)**3
        return np.array((x+u*w/2*(1-.07*t*t+.05*wave(t*1.3, 4)), y+t*l/2*(1-.22*u*u)*(1+.13*wave(u, 0 if t < 0 else 2))-(1 if t < 0 else -1)*-3.5*dip*e, z-sag*(1-u*u)*(1-.35*t*t)-4.5*dip*e))
    deep_ = lambda u: 5+4.5*(.5+.5*wave(u*1.4, 1)); top = lambda k: (x+k*w*.36, y+34, z+190)
    for k in HOLD[1:4]: q = hang(k, .93); v.line([top(k), tuple((np.array(top(k))+q)/2+(0, 0, -7)), q], .8, 0xA99C78)
    b = Bodies(); V, P = np.linspace(-1, 1, 11), np.linspace(-1, 1, 29)
    for a, c in zip(V[:-1], V[1:]): b.sheet(([hang(u, a) for u in P], [hang(u, c) for u in P]), (0x93AE5A, 0x77954C, 0x56703C), 0x4B4230, group='net')
    v.put(b, (0, 0, 0), hide=False)
    for _ in range(int(w*1.1)): u, t = g.uniform(-.95, .95), g.uniform(-.95, .9); low = (1-u*u)*(1-.5*t*t); q = hang(u, t); d = g.uniform(.03, .08); v.line([hang(u-d, t), q, hang(u+d, t+g.normal()*.04)], g.uniform(1.6, 3.2), mixed((0xA9C164, 0x9CB65A)[g.integers(2)], (0x4F6B3C, 0x5D7B42)[g.integers(2)], float(np.clip(low*1.5-.35+g.normal()*.12, 0, 1))), press=(.5, 1, .5))
    spots = [(u+g.normal()*.05, t, g.uniform(.07, .12), g.uniform(.22, .36)) for u, t in ((-.72, -.35), (-.22, -.62), (.30, -.25), (.70, -.6), (.02, .35))][:3 if w < 100 else 5]
    for n2, (u0, t0, ru, rt) in enumerate(spots):                 # here the moss has not closed yet
        f2 = g.uniform(0, 6.3, 3); rag = lambda a: 1+.30*np.sin(2*a+f2[0])+.22*np.sin(3*a+f2[1])+.12*np.sin(7*a+f2[2]); inside = lambda u, t, k=1.: np.hypot((u-u0)/ru, (t-t0)/rt) < k*rag(np.arctan2((t-t0)/rt, (u-u0)/ru))
        for t in np.linspace(t0-rt*1.5, t0+rt*1.5, 15):
            row = [u for u in np.linspace(u0-ru*1.6, u0+ru*1.6, 33) if inside(u, t)]
            if len(row) > 2: v.line([hang(u, t) for u in row], rt*l*.13, mixed(0x42574F, 0x5E7466, g.random()*.8), press=(.6, 1, .6))
        for s_ in (-1, 1):
            for m in np.linspace(-2.6, 2.6, 12):                  # the net itself goes both ways, and it is a little slack
                P_ = [(u0+ru*(m+s_*q*.9+.07*np.sin(q*4+m)), t0+rt*q) for q in np.linspace(-1.5, 1.5, 25)]; P_ = [a for a in P_ if inside(*a, 1.08)]; len(P_) > 2 and v.line([hang(*a)+(0, 0, .3) for a in P_], .5, 0xBDB389)
        for a in g.uniform(0, 6.28, 60): k = rag(a)*g.uniform(.86, 1.2); u, t = u0+ru*np.cos(a)*k, t0+rt*np.sin(a)*k; q = hang(u, t); v.line([q, q+(g.normal()*2.4, 0, g.uniform(-3.5, 3.5))], g.uniform(1, 2.4), (0x86A350, 0xA9C164, 0x6A8A45, 0x5D7B42)[g.integers(4)], press=(1, .8, .3))
    for _ in range(int(w*2)):
        u, t = g.uniform(-.97, .97), g.uniform(-1, .95); q = hang(u, t)
        if all(((u-a)/c)**2+((t-b_)/d)**2 > 1.1 for a, b_, c, d in spots): v.line([q, q+(g.normal()*1.2, 0, g.uniform(2, 5.5))], .75, (0x6F9646, 0x9FB95C, 0xC3D07C, 0x5F8040)[g.integers(4)], press=(1, .8, .3))
    for a, t in ((-.50, .25), (-.42, .55), (.16, .7), (.52, .3), (.60, .62)): q = hang(a+g.normal()*.05, t); b = Bodies(); r = g.uniform(4, 6.5); b.limb((0, 0, 0), (0, 0, 7), 1.1, .8, 0x6B5243); b.ball((0, 0, 9+r*.4), (r, r, r*.8), 0x6E8E48); b.ball((-r*.5, -1, 8+r*.2), (r*.6, r*.6, r*.5), 0x8AA95A); v.put(b, q, hide=False)
    # the front edge: the net hangs over, the moss as well, and the drops gather at its lowest threads
    low = lambda u, k: hang(u, -1)+(0, -.5-k, -deep_(u)*k); E = np.linspace(-.97, .97, int(w/3.6))
    for s_ in (-1, 1): [v.line([low(u, 0), low(np.clip(u+s_*(E[1]-E[0])*1.5, -.98, .98), 1)], .55, 0xC9B888) for u in E]
    v.line([low(u, .5) for u in E], .5, 0xC9B888); v.line([low(u, 1) for u in E], .9, 0xB8A577); v.line([low(u, 0) for u in E], 1.5, 0xDCCB9C)
    for u in g.uniform(-.97, .97, int(w*1.5)):
        m = np.clip(.5+1.3*wave(u*2.2, 3), 0, 1)
        if g.random() < m: v.line([low(u, 0)+(0, 0, 1.5), low(u+g.normal()*.01, .25+.8*m*g.random())], g.uniform(1.1, 2.1), (0x6F9646, 0x86A350, 0x5F8040, 0xA9C164)[g.integers(4)], press=(1, .9, .3))
    for k in HOLD: q = hang(k, -.97); v.line([top(k), tuple((np.array(top(k))+q)/2+(0, 0, -9)), q], 1.5, 0x8F8058); v.line([top(k), tuple((np.array(top(k))+q)/2+(-.4, 0, -8.6)), q], .8, 0xDCCB9C); v.line([q+(-1.6, 0, .6), q+(1.6, 0, .6)], 2.2, 0xB8A577)
    for u in g.uniform(-.74, .74, int(w/7)):                      # the drops fall from the lower edge, straight into the water below it
        q = low(u, 1); X, Y, Z2, r = BOWLS[nearest(q)][:4]; c = (np.clip(q[0], X-r*.55, X+r*.55), np.clip(q[1]+g.uniform(-9, 9), Y-r*.5, Y+r*.5)); z0(*c) < Z2+.4 and fall(*c, Z2-1.5, q[2])
    for u in g.uniform(-.95, .95, int(w/8)): q = low(u, 1); v.line([q, q-(0, 0, 1.6)], 1.2, 0xFFFFFF)


def bank(v, g, fall):
    """Fog, in three veils one behind the other. About three basins stay clear, and the next ones are only guessed"""
    from far import lay
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32); cx, cy = v.e.on((8, 8, 12))[:2]; N = [noise((H, W), 150*U/4, np.random.default_rng(40+k), 4) for k in range(4)]; d = np.hypot((xx-cx)/(96*U), (yy-cy)/(70*U)); want = v.p.im.copy(); alpha = np.zeros((H, W), np.float32); step = lambda x: np.clip(x, 0, 1)**2*(3-2*np.clip(x, 0, 1))
    lie = np.where(v.K > 0, np.clip((-12-v.P[..., 2])/30, 0, 1), 0)*.35      # it lies between them, where it is low
    for k, (near, much, edge, c, c2) in enumerate(((1.20, .74, .16, 0xAEBEC2, 0xCBD6D6), (.96, .58, .16, 0xBCCACB, 0xDCE4E0), (.75, .46, .18, 0xC8D4D3, 0xF0F2EC))):
        q = d+.85*(N[k]-.5)+lie; a = step((q-near)/edge)*much; big = gaussian_filter(N[k], 5*U); t = np.clip(.5+(big-np.pad(big, ((int(9*U), 0), (int(6*U), 0)), 'edge')[:H, :W])*3.2+.5*(N[3]-.5), 0, 1)[..., None]; col = rgb_(c)*(1-t)+rgb_(c2)*t; want = want*(1-a[..., None])+col*a[..., None]; alpha = 1-(1-alpha)*(1-a)
    from cut import Scene
    q = Scene(W, H, 0, 0, 12, (-.6, -.8)); q.C = want.astype(np.float32); inside = (alpha > .5).astype(np.float32)
    for x, y, w, h, much in ((.12, .30, .42, .13, .34), (.90, .24, .40, .12, .34), (.10, .62, .40, .15, .45), (.93, .60, .36, .14, .45), (.30, .90, .50, .16, .6), (.76, .93, .56, .17, .6)): q.cloud(x*W, y*H, w*W, h*H, 0xF2F3ED, 0xAFBFC4, 34, flat=False, where=inside, much=much)
    want = q.C
    way = np.stack([np.ones((H, W)), .35*np.sin(xx/(60*U)+N[0]*5)], -1); lay(v.p, want.astype(np.float32), way, mask=alpha > .05, sizes=tuple((a, b, .5) for a, b, _ in FINE[1:]), miss=(.035, .03, .025), jitter=.012)
    for x, y in ((30, 36), (40, 29), (52, 38), (22, 28), (-8, -6)): fall(x, y, BOWLS[3][2]-1.5 if y > 10 else BOWLS[7][2]-1.5, 92 if y > 10 else 58)


def rgb_(c): return np.array([(c >> k & 255)/255 for k in (16, 8, 0)], np.float32)


def drip(p, mist=False):
    """The second shore from the game's own view. The meadows hang behind her, over the highest basins, so that nothing is ever between her and the eye"""
    from cut import lime
    n, cell, up = 900, .7, 20; xx, yy, s = grid(n, cell, 5, up); o = (-n*cell/2, -n*cell/2+up); g = np.random.default_rng(9); base = .42*yy-26+5*(s(40, 1)-.5); base = base+np.clip(yy-78-9*np.sin(xx*.035)-6*np.sin(xx*.09), 0, 60)*6; Z = base.copy(); k = s(30, 2)[..., None]; fine = s(7, 3)[..., None]; C = np.array((.60, .63, .60))*(.82+.2*k+.14*fine); rock = np.clip((base-34)/20, 0, 1)[..., None]*(yy > 70)[..., None]; C = C*(1-rock)+np.array((.40, .43, .40))*(.7+.35*k+.25*fine)*rock; out = []
    for i, (x, y, z, r, age, to) in enumerate(BOWLS):
        q = [(m, g.uniform(.02, b), g.uniform(0, 6.3)) for m, b in ((2, .09), (3, .07), (5, .03))]; f = lambda t, q=q: 1+sum(a*np.sin(m*t+u) for m, a, u in q); out.append(f); t = np.arctan2(yy-y, xx-x); d = np.hypot(xx-x, yy-y)/f(t); rim = r*(.09+.24*age); inner = r-rim; flute = (1.1-.5*age)*np.sin(t*(26-10*age)+4*np.sin(t*3+i))+.8*np.sin(t*11+i); spread = 3.2-1.5*age
        lip = z+1.6*np.sqrt(np.clip(1-((d-inner-rim*.5)/(rim*.56))**2, 0, 1))*(1+age); side = z-np.clip(d-r+1.1+flute*.5*np.clip((d-r)/5, 0, 1), 0, None)*spread-.06*np.clip(d-r, 0, None)**2*0; h = np.where(d < inner, z-1.8, np.where(d < r, lip, side))
        if to is not None:                                        # the place where it runs over is a little lower, and smooth from the water
            a = np.arctan2(BOWLS[to][1]-y, BOWLS[to][0]-x); w = np.abs(np.arctan2(np.sin(t-a), np.cos(t-a)))*r < 3.6+1.5*age; h = np.where(w & (d >= inner) & (d < r), z-1.5, h)
        m = h > Z-.01; m &= (d < r) | (h > base); Z = np.where(m, h, Z); c = mixed(lime(age), 0x6E7884, .04); tone = np.ones_like(d)*(.90+.12*fine[..., 0]); side_ = (d >= r); tone = np.where(side_, .86+.10*np.sin(t*(26-10*age)+4*np.sin(t*3+i))-.16*np.clip((d-r)/14, 0, 1), tone)
        if age > .4 and m.any(): tone = np.where((d >= inner) & (d < r), tone-.13*(np.sin((d-inner)/rim*6.28*(1.5+2*age)+.7*np.sin(t*7)) > .72), tone)
        c_ = c*tone[..., None]; moss = np.clip((s(9, 4)+.25*s(3, 6)-1.02+.52*age)*6, 0, 1)*(d > inner+1.2)*np.clip((r+15-d)/9, 0, 1)*(age > .5); c_ = c_*(1-moss[..., None])+np.array((.42, .53, .28))*(.75+.5*fine)*moss[..., None]; wet = (d < inner)[..., None]; deep_ = np.clip((inner-d)/(inner*.55), 0, 1)[..., None]; water = mixed(0xB4CDC9, 0x7FA098, age)*(1-deep_)+mixed(0x86B1AD, 0x345F5E, age)*deep_; C = np.where(m[..., None], np.where(wet, water*(.96+.08*k), c_), C)
    low = np.clip(1-(Z-base)/10, 0, 1)*np.clip((70-yy)/20, 0, 1); C = C*(1-.22*low[..., None])                # it is darker between them
    nets = ((-108, 52, 98, 128, 44, 24), (46, 54, 99, 138, 46, 26), (180, 58, 104, 88, 38, 18))
    for x, y, z, w, l, sag in nets: a = np.hypot((xx-x-14)/(w*.55), (yy-y-12)/(l*.9)); C = C*(1-.24*np.clip((1.15-a)/.4, 0, 1)[..., None]*np.array((1, .9, .75)))
    wall = lambda x, y, z: C[np.clip(((np.asarray(y)-o[1])/cell+.5).astype(int), 0, n-1), np.clip(((np.asarray(x)-o[0])/cell+.5).astype(int), 0, n-1)]; sky = ((.05, .98, .13, .10), (.93, 1.0, .13, .11), (.45, 1.07, .20, .09), (-.01, .55, .05, .06), (1.0, .50, .05, .06))
    v = View(p, Land(Z, np.clip(C, 0, 1), cell, o, wall), Eye.game((0, 8, 0), (W, H)), FOG, 95, 0xC6D3D4, above=30, sizes=FINE, veil=puffs(sky, 9, 60, 0xDCE4E2, 0xB3C3C8)); z0 = lambda x, y: level(Z, o, cell, x, y); on = lambda i, t, k=1.: (BOWLS[i][0]+np.cos(t)*BOWLS[i][3]*out[i](t)*k, BOWLS[i][1]+np.sin(t)*BOWLS[i][3]*out[i](t)*k)
    for i in np.argsort([-b[1] for b in BOWLS]):
        x, y, z, r, age, to = BOWLS[i]; a = float(np.clip(1-np.exp(min(z+38, 0)/95), 0, 1))
        for _ in range(int(3+r*.12)): t, k = g.uniform(0, 6.3), g.uniform(0, .5); q = on(i, t, k); v.line([(q[0]-2.5, q[1], z-1.6), (q[0]+g.uniform(2, 5), q[1], z-1.6)], .5, mixed(0xF6FFFC, 0xC6D3D4, a))
        if age > .5:
            for t in g.uniform(0, 6.3, int(30*age)): q = on(i, t, g.uniform(1-.2*age, 1.0)); b = Bodies(); tuft(b, g, n=int(g.integers(3, 7)), tall=g.uniform(2.5, 5.5), col=(0x7E9E4E, 0x9DB862, 0x5F8040, 0xB9CC7A)); v.put(b, (*q, max(z0(*q), z)), hide=False, least=1.)
        if to is not None:                                        # it runs over into the next one
            X, Y, Z2, r2 = BOWLS[to][:4]; t = np.arctan2(Y-y, X-x); w = 3.4+1.6*age; back = np.arctan2(y-Y, x-X); wet = lambda k: all(z0(*(np.array(on(to, back, k))+d)) < Z2+.4 for d in ((0, 0), (w*.8, 0), (-w*.8, 0), (0, w))); A, B, E = (np.array(q) for q in (on(i, t, 1-(.09+.24*age)-.06), on(i, t, 1.), on(to, back, next((k for k in np.linspace(.8, -.3, 23) if wet(k)), .2))))
            sheet(v, g, z0, A, B, E, z, Z2, w)
    fall = lambda x, y, z, top: [v.line([(x, y, h), (x, y, max(h-g.uniform(3, 5.5), z))], .62, 0xFFFFFF) for h in np.arange(top-g.uniform(0, 6), z+3, -g.uniform(8, 11))]+[v.p.stroke([v.e.on((x+np.cos(u)*q, y+np.sin(u)*q, z+.2))[:2] for u in np.linspace(0, 6.28, 14)], max(.35*U, 1), 0xFFFFFF, dry=.1, tooth=.1, step=2, pick=0) for q in (2.2, 4.6)]
    for n_, net in enumerate(sorted(nets, key=lambda q: -q[1])): meadow(v, g, net, n_, lambda q: min(range(len(BOWLS)), key=lambda i: np.hypot(BOWLS[i][0]-q[0], BOWLS[i][1]-q[1]+4)), fall, z0)
    if mist: bank(v, g, fall)
    i = 7; q = on(i, -2.35, .84); v.her((*q, z0(*q)), 60)


def drip_fog(p): drip(p, True)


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


DEEP = dict(sun=(-.42, -.46, .78), warm=(.10, .12, .15), cool=(.54, .60, .70)); deep.LIGHT[id(DEEP)] = (-.42, -.46, .78)
# the heads of the pillars: where, how high, how broad
TOPS = ((-66, -14, 0, 41), (26, 12, -5, 36), (104, 44, 6, 37), (10, 88, 12, 35), (-94, 72, 4, 35), (116, -46, -16, 38), (26, -74, -24, 37), (-66, -104, -34, 38), (-162, 4, -12, 36), (-182, 92, 8, 38), (186, 2, -8, 36), (190, 98, 12, 38), (92, 132, 20, 34), (-40, 158, 22, 36), (-156, -84, -34, 37), (200, -88, -34, 38), (-126, 158, 20, 32), (160, 176, 26, 34), (106, -128, -50, 38), (12, -152, -56, 36),
        (-22, 50, -190, 30), (64, -32, -210, 32), (-112, 20, -180, 26), (62, 84, -230, 30), (154, -28, -200, 30), (-18, -62, -230, 32), (-108, -58, -240, 32), (150, 78, -210, 28), (-50, 118, -210, 26), (-140, 60, -250, 30))

TOPS = tuple((x, y, z, r*(.82 if z > -100 else .9)) for x, y, z, r in TOPS)


def pool(p):
    """The third shore from the game's own view: single pillars, and one pool of sun that goes over them. Where it is, the plants lie down across the gaps. Where it has been they get up again"""
    n, cell = 940, .95; xx, yy, s = grid(n, cell, 7, 60); o = (-n*cell/2, -n*cell/2+60); g = np.random.default_rng(21); Z = np.full((n, n), -520.)+60*s(60, 1); C = np.zeros((n, n, 3))+.5; fine, mid_ = s(6, 2)[..., None], s(22, 3)[..., None]
    shape = lambda a: np.hypot((a[0]-4)/132, (a[1]-22)/84)/(1+.07*np.sin(3*np.arctan2(a[1]-22, a[0]-4)+1)+.05*np.sin(5*np.arctan2(a[1]-22, a[0]-4)))
    here = lambda x, y, z: shape((np.asarray(x)+.54*np.asarray(z), np.asarray(y)+.59*np.asarray(z)))      # the light comes in from one side, so further down the pool lies further back
    sun = lambda x, y, z: np.clip((1-here(x, y, z))*13, 0, 1); rims = []
    for i, (x, y, z, r) in enumerate(TOPS):
        q = [(m, g.uniform(.02, b), g.uniform(0, 6.3)) for m, b in ((2, .09), (3, .08), (5, .05), (9, .025))]; f = lambda t, q=q: 1+sum(a*np.sin(m*t+u) for m, a, u in q); rims.append(f); t = np.arctan2(yy-y, xx-x); e = np.hypot(xx-x, yy-y)-r*f(t)
        h = np.where(e < 0, z+1.5*(s(18, 10+i % 7)-.5)-2.2*np.exp(np.minimum(e, 0)/2.), z-3-np.clip(e, 0, None)*16-5*np.clip((e-2)/3, 0, 1)); m = h > Z; Z = np.where(m, h, Z); on = sun(xx, yy, z)[..., None]; old = np.clip((xx-20+70)/-60, 0, 1)[..., None]*(here(xx, yy, z) < 2.3)[..., None]
        turf = np.array((.47, .47, .40))*(.78+.34*fine+.12*mid_); was = np.array((.46, .54, .36))*(.78+.34*fine+.1*mid_); lit = np.where(mid_ > .46, np.array((1.13, 1.16, .60)), np.array((1.34, 1.22, .74)))*(.84+.26*fine); c = (turf*(1-old)+was*old)*(1-on)+lit*on; k = np.clip((e+3.4)/2.2, 0, 1)[..., None]; c = c*(1-k)+(np.array((.66, .63, .58))*(1-on)+np.array((1.55, 1.34, .96))*on)*(.85+.25*fine)*k; C = np.where(m[..., None], c, C)
    def wall(x, y, z):                                            # beds of stone, and the sun on the side that looks to it
        x, y, z = (np.asarray(a, float) for a in (x, y, z)); a = np.sin(z*.34+1.6*np.sin(x*.05)+.9*np.sin(z*.11+y*.04)); b = np.sin(z*.95+2*np.sin(x*.09)); w = np.sin(x*.42+1.4*np.sin(z*.09))*.5; c = np.array((.60, .57, .56))*(.88+.13*np.sign(a)*np.minimum(abs(a)*3, 1)+.06*b+.05*w)[..., None]; on = sun(x, y, z)[..., None]; return c*(1-on)+c*np.array((2.1, 1.82, 1.34))*on
    v = View(p, Land(Z, np.clip(C, 0, 1.6), cell, o, wall), Eye.game((0, 8, 0), (W, H)), DEEP, 105, 0x9DB0C0, above=26, sizes=FINE); z0 = lambda x, y: level(Z, o, cell, x, y); lit_ = lambda x, y, z: float(sun(x, y, z))
    edge = lambda i, j, k=.9: (lambda t: (TOPS[i][0]+np.cos(t)*TOPS[i][3]*rims[i](t)*k, TOPS[i][1]+np.sin(t)*TOPS[i][3]*rims[i](t)*k))(np.arctan2(TOPS[j][1]-TOPS[i][1], TOPS[j][0]-TOPS[i][0]))
    todo = []
    for i, (x, y, z, r) in enumerate(TOPS[:20]):                  # what grows on top: awake in the sun, brown and shut outside it
        for _ in range(int(r*1.5)):
            t, k = g.uniform(0, 6.3), np.sqrt(g.uniform(0, .86)); a, b_ = x+np.cos(t)*r*rims[i](t)*k, y+np.sin(t)*r*rims[i](t)*k; on = lit_(a, b_, z); todo.append((b_, 'grass', (a, b_, z0(a, b_)), on, g.random()))
    LIE = ((0, 1, 1.), (1, 3, 1.), (1, 2, .60), (4, 3, .36))
    for i, j, down in LIE: a, b_ = edge(i, j), edge(j, i, .62); todo.append((min(a[1], b_[1])+(6 if down < 1 else 2), 'lies', (a, b_, TOPS[i][2], TOPS[j][2]), down, 0))
    for i, a, b_, tall in ((2, 8, 12, 46), (2, -16, -8, 38), (5, -6, 8, 50), (5, 14, -4, 34), (10, -10, 4, 46), (11, -6, 2, 44), (12, 4, 2, 44), (8, 4, 6, 44), (8, -14, -6, 32), (9, 8, 0, 44), (6, 10, 2, 40), (6, -12, 8, 32), (7, -8, 0, 36), (14, 6, 4, 38), (15, -8, 2, 40), (13, -4, 0, 40)): x, y = TOPS[i][0]+a, TOPS[i][1]+b_; todo.append((y, 'shut', (x, y, z0(x, y)), lit_(x, y, TOPS[i][2]), tall))
    for _, what, at, on, k in sorted(todo, key=lambda q: -q[0]):
        if what == 'grass':
            b = Bodies(); near = on > .5
            if near: tuft(b, g, n=int(g.integers(5, 9)), tall=g.uniform(4, 9), col=(0x8FAE4E, 0xB9CC6A, 0x6E9142, 0xD3D77E)); k < .22 and b.ball((0, 0, 8), 1.9, (0xF0D070, 0xFFF6DA, 0xE9A24C)[g.integers(3)])
            elif k < .55: tuft(b, g, n=5, tall=g.uniform(3, 6), col=(0x75705F, 0x8B8470, 0x666A58))
            else: continue
            v.put(b, at, hide=False, least=1.)
        elif what == 'shut': shut(v, g, at, k)
        else: lies(v, g, *at, on)
    a, b_ = np.array(edge(0, 1)), np.array(edge(1, 0, .62)); q = a*.56+b_*.44; v.her((*q, TOPS[0][2]*.56+TOPS[1][2]*.44+9.5), 70)


def blend(a, b, t):
    """As `mixed`, but it gives a number, as the bodies want it"""
    return sum(int((a >> k & 255)*(1-t)+(b >> k & 255)*t+.5) << k for k in (16, 8, 0))


def leaf(b, root, tip, wide, col, side=None, bend=0.):
    """One broad leaf with a rib in the middle"""
    root, tip = np.array(root, float), np.array(tip, float); d = tip-root; l = np.linalg.norm(d)+1e-6; n_ = np.cross(d/l, (0, 0, 1)) if side is None else np.array(side, float); n_ = n_/(np.linalg.norm(n_)+1e-6); T = np.linspace(0, 1, 7); m = [root+d*t+np.array((0, 0, bend*np.sin(np.pi*t))) for t in T]; w = wide*np.sin(np.pi*np.linspace(.07, .97, 7)**.8)
    b.sheet(([q+n_*a for q, a in zip(m, w)], m), col, blend(col, 0x5A6E3C, .5)); b.sheet((m, [q-n_*a for q, a in zip(m, w)]), blend(col, 0x6F8A40, .25), blend(col, 0x5A6E3C, .5))


def shut(v, g, at, tall):
    """The same plant without the sun: it stands straight up and has wrapped its leaves around itself"""
    b = Bodies(); lean = g.normal(size=2)*tall*.06; top = np.array((*lean, tall)); b.tube([(0, 0, 0), (lean[0]*.3, lean[1]*.3, tall*.5), tuple(top)], (2.3, 1.9, 1.3), 0x6E7358, n=7)
    for i in range(5): a = i*1.257+g.uniform(0, .6); q = np.array((np.cos(a), np.sin(a), 0)); b.limb((0, 0, 1.5), q*g.uniform(6, 9)+(0, 0, .4), 1.3, .5, 0x746558)
    for i in range(7): h = .32+.1*i; a = i*2.4; q = np.array((np.cos(a), np.sin(a), 0)); c = np.r_[lean*h, tall*h]; leaf(b, c+q*1.2, c+q*2.6+(0, 0, tall*.30), 3.6, (0x6F7F5C, 0x7E8A63, 0x61704F)[i % 3], side=(-q[1], q[0], 0), bend=0)
    v.put(b, at, shadow=(12, 6), hide=False)


def lies(v, g, a, b_, za, zb, down):
    """A plant that bridges a gap. down: 1 it lies over it, 0 it stands up"""
    a, b_ = np.array(a), np.array(b_); d = b_-a; l = np.hypot(*d); d = d/l; c = np.array((-d[1], d[0], 0.)); ang = (1-down)*1.35; B = Bodies(); T = np.linspace(0, 1, 9)
    def at(t):
        k = t*l; flat = np.array((d[0]*k, d[1]*k, za+(zb-za)*t+3.+9*np.sin(np.pi*min(t*1.05, 1))*(.5+.5*down)))-np.array((0, 0, za))
        if down >= 1: return flat
        u = ang*min(t*2.4, 1); return np.array((d[0]*k*np.cos(u), d[1]*k*np.cos(u), 3+k*np.sin(u)+4*np.sin(np.pi*t)))
    col = lambda i: blend((0xA9C258, 0x93B04C, 0xC4CF70)[i % 3], 0x6F7F5C, float(np.clip(1-down*1.15, 0, .75)))
    for i in range(7): t = i*.9+g.uniform(0, .5); q = np.array((np.cos(t), np.sin(t), 0)); B.tube([(0, 0, 3.4), tuple(q*6+(0, 0, 3)), tuple(q*g.uniform(10, 15)+(0, 0, .3))], (1.9, 1.4, .5), (0xA98660, 0x8D6E50)[i % 2], n=5)
    n = int(l/6.5)
    for i in range(n):                                            # the leaves lie flat on both sides, like the boards of a bridge
        t = .10+.84*i/(n-1); q = at(t); w = (11.5+2.5*np.sin(t*9))*(1-.35*t); ahead = np.array((d[0], d[1], 0))*3.5; rise = np.array((0, 0, 5.*(1-down)))
        for s_ in (-1, 1): leaf(B, q+(0, 0, .5), q+c*s_*w+ahead+rise+np.array((0, 0, g.normal()*.6-1.2*down)), 4.1, col(i+(s_ > 0)), side=(d[0], d[1], 0), bend=1.6)
    B.tube([tuple(at(t)) for t in T], (3.2, 2.9, 2.4, 1.7), blend(0x93A24E, 0x6E7358, float(1-down)*.7), n=14); q = at(1.)
    for i in range(6): t = i*1.05; e = np.array((np.cos(t), np.sin(t), .12)); leaf(B, q, q+e*(9 if down > .5 else 6)+(0, 0, 0 if down >= 1 else 3), 3.4, col(i), bend=1.2)
    for t in np.arange(7)*.898: B.ball(q+(np.cos(t)*3.2, np.sin(t)*3.2, 2.6), (1.9, 1.1, .7), 0xFFF3D2, rot=(np.degrees(t), 0, 0))
    B.ball(q+(0, 0, 3), 1.7, 0xE9A24C)
    if down >= 1: m = (a+b_)/2; e = b_-d*6; v.p.stroke([v.e.on((*(e-d*14+(6, 7)), zb+.4))[:2], v.e.on((*(e+d*12+(6, 7)), zb+.4))[:2]], 11*U, 0xB6A98C, multiply=True, dry=.1, tooth=.08, step=2)
    v.put(B, (*a, za), hide=False)


ALL = dict(land=land, drip=drip, fog=drip_fog, day=day, night=night, pool=pool, stones=stones, shells=shells)

if __name__ == '__main__':
    import time
    t = time.time(); deep.KEEP = None if SMALL else sys.argv[1]+'.npz'; p = Paper(W, H, dict(night=0x5E6880, pool=0x7E8EA0).get(sys.argv[2], 0xC9B89C), 51); ALL[sys.argv[2]](p); p.save(sys.argv[1]); print(sys.argv[2], p.marks, 'strokes', round(time.time()-t), 's')
