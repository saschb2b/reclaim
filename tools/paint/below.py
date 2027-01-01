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
