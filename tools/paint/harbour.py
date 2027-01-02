"""python tools/paint/harbour.py OUT.png [small]: an afternoon in the harbour, the first shore. An orchard in old boats, and one long table between the trees.

From the game's own eye, as in `below.py`. A large one takes several goes: call it again until the picture is there.
"""
import os
import pathlib
import pickle
import sys
import time

import numpy as np

import below
import deep
from brush import Paper
from deep import View, level
from far import Eye, Land
from hand import mixed
from shape import Bodies

W, H, U = below.W, below.H, below.U
LIGHT = dict(sun=(-.66, -.40, .60), warm=(1.10, .97, .78), cool=(.52, .55, .68)); deep.LIGHT[id(LIGHT)] = (-.70, -.36, .58)
BOARDS = (0xBFA07C, 0xB4936F, 0xC9AC88, 0xA98A6C, 0xBCA184); POST = (0xA98260, 0x7C5E4A, 0x4E3E3C); ROPE = 0xE0CB9E
# the colours of the old boats: each family has painted its own, and they are everywhere
PAINT = {'blue': (0x7FB0BE, 0x4F8496, 0x35566C), 'red': (0xD98468, 0xB35A48, 0x71393C), 'ochre': (0xECC071, 0xC9934A, 0x845C3C), 'green': (0xA3B98A, 0x718F6B, 0x475E54), 'white': (0xF6ECD8, 0xD6C8B2, 0x92888C), 'plum': (0xB48A9C, 0x86607A, 0x553F58)}; P_ = list(PAINT.values())
SKINS = (0xC98F68, 0xA86F4E, 0xE0B08A, 0x8A5A42); HAIRS = (0x3A2C30, 0x6B4A38, 0xD8D0C8, 0x9A9498, 0x4A3A3C, 0xB08050)
a3 = lambda *q: np.array(q, float)


def folk(b, looks=0, coat='blue', skin=0, hair=0, pose='stand', hands=None, size=1., apron=False, scarf=None, hat=False):
    """Somebody who lives here, built as Taper is. looks: 0 towards the eye, 90 to the right. hands: where they are, to the right, ahead and up"""
    b.put(0, 0, 0, looks, size); C, S, R = PAINT[coat], SKINS[skin], HAIRS[hair]; d = {'sit': -3.6, 'kneel': -4.6}.get(pose, 0)
    for s in (-1, 1):
        if pose == 'sit': b.limb((s*1.7, -.5, 5.4), (s*1.9, -4.6, 5.2), 1.6, 1.4, 0x6A5A58); b.limb((s*1.9, -4.8, 4.8), (s*1.9, -4.9, 1), 1.3, 1.1, 0x6A5A58)
        elif pose == 'walk': b.limb((s*1.4, 0, 7.6), (s*1.6, -2.8*s, 1.2), 1.5, 1.1, 0x6A5A58); b.ball((s*1.6, -2.8*s-.8, .9), (1.3, 2, .9), 0x4A3634)
        elif pose == 'stand': b.limb((s*1.5, 0, 7.6), (s*1.7, 0, 1.2), 1.5, 1.1, 0x6A5A58); b.ball((s*1.7, -.8, .9), (1.3, 2, .9), 0x4A3634)
    b.limb((0, 0, 11.4+d), (0, .2, 7.2+d), 2., 3.5, C, flow=(0, 0, -1)); b.ball((0, 0, 13+d), (2.9, 2.1, 2.5), C)
    if apron: b.sheet(([(-1.8, -2.5, 12.4+d), (1.8, -2.5, 12.4+d)], [(-2.9, -3.9, 6+d), (2.9, -3.9, 6+d)]), 0xF2E8D4)
    hands = hands or ((-3.9, -1.2, 8.8), (3.9, -1.2, 8.8))
    for s, h in zip((-1, 1), hands): h = a3(*h)+(0, 0, d); sh = a3(s*2.7, 0, 13.6+d); e = (sh+h)/2+(s*1.0, .5, -.5); b.limb(sh, e, 1.15, 1., C); b.limb(e, h, .9, .9, S)
    H_ = a3(0, -.4, 18.2+d); b.limb((0, 0, 14.6+d), (0, -.2, 16+d), 1, 1, S); b.ball(H_, (3.1, 3., 3.4), S); b.ball(H_+(0, 1.1, .9), (3.4, 3.1, 3.4), PAINT[scarf] if scarf else R); hair in (2, 3) and not scarf and b.ball(H_+(0, 3.4, 2.2), (1.6, 1.5, 1.5), R)
    if hat: b.ball(H_+(0, .6, 2.6), (5., 4.7, .6), (0xF0D79A, 0xCBA766, 0x8C6C4C)); b.ball(H_+(0, .7, 3.8), (2.9, 2.8, 1.9), (0xF0D79A, 0xCBA766, 0x8C6C4C))
    for s in (-1, 1): b.dab(H_+(s*1.3, -3.0, -.1), .9, 0x2B1D1E, (0, -1, .2), .1)
    b.back()


def hull(b, l=18., w=5.4, h=5., col=P_[0], inside=0x6B4F3B, rim=0xE2C592):
    """An old boat. Its side is painted"""
    t = np.linspace(-1, 1, 13); k = w*(1-np.abs(t)**2.6)**.7; a = [(x*l, -c, h+h*.7*x*x) for x, c in zip(t, k)]; c_ = [(x*l, c, h+h*.7*x*x) for x, c in zip(t, k)]; m = [(x*l*.9, -c*.62, .6+h*.55*abs(x)**4) for x, c in zip(t, k)]; n = [(x*l*.9, c*.62, .6+h*.55*abs(x)**4) for x, c in zip(t, k)]
    b.sheet((a, m), col, inside, flow=(1, 0, 0), group='hull'); b.sheet((m, n), col, inside, group='hull'); b.sheet((n, c_), col, inside, flow=(1, 0, 0), group='hull'); b.tube(a, (w*.10,), rim, n=14); b.tube(c_, (w*.10,), rim, n=14)


def smooth(a, b, x): t = np.clip((x-a)/(b-a), 0, 1); return t*t*(3-2*t)


def lit(P, balls):
    """How much sun comes to each point past all crowns, boats and houses. A ball is a centre and a radius"""
    L = np.array(LIGHT['sun'])/np.linalg.norm(LIGHT['sun']); P = np.asarray(P, np.float32); out = np.ones(P.shape[:-1], np.float32)
    for c, r in balls: d = np.asarray(c, np.float32)-P; k = d@L.astype(np.float32); miss = np.sqrt(np.maximum((d*d).sum(-1)-k*k, 0)); out *= 1-np.where(k > 0, 1-smooth(r*.72, r*1.06, miss), 0)*.94
    return out


def ground(p, edge, seed, balls):
    """The old sea wall at the back, a stage of boards on its beams, and the deep below. Returns the view, the dice and the light on the stage"""
    n, cell, up = 900, 1.5, 330; xx, yy, s = below.grid(n, cell, seed, up); o = (-n*cell/2, -n*cell/2+up); g = np.random.default_rng(seed); wall = 106+2*np.sin(xx*.021+seed)
    S = np.where(yy > edge(xx), 0., -1e9); r = np.clip(yy-wall, 0, None); S = np.where(yy > wall, r*.95, S)
    wide = 5.6; i = np.floor(yy/wide).astype(int); dice = np.random.default_rng(seed+1); off = dice.random(4000)*90; j = np.floor((xx+off[i % 4000])/74).astype(int); pick = (i*31+j*17) % 997
    old = [deep.rgb(c) for c in BOARDS for _ in range(6)]+[np.array(deep.rgb(c[1]))*.55+np.array(deep.rgb(BOARDS[0]))*.45 for c in P_[:4]]                 # a worn board is replaced by one of an old boat
    tone = np.array(old)[dice.integers(len(old), size=(997,))[pick]]*(.90+.18*dice.random(997)[pick])[..., None]; near = np.abs(yy/wide-i-.5) > .43; join = np.abs(((xx+off[i % 4000])/74) % 1) < .016
    C = tone*(.82+.16*s(30, 2)[..., None])*np.where(near | join, .60, 1.)[..., None]
    sun = lit(np.stack([xx, yy, np.zeros_like(xx)], -1), balls); holes = smooth(.60, .70, s(9, 21)); sun = np.clip(sun+holes*.75*(sun < .8), 0, 1); C = C*(np.array((.60, .63, .80))*(1-sun[..., None])+np.array((1.05, 1.02, .97))*sun[..., None])
    row = np.floor(r/9.5); q = (xx+(row % 2)*17+6*np.sin(row*5))/34; stone = (row.astype(int)*13+np.floor(q).astype(int)*7) % 97; bed = np.array([deep.rgb(c) for c in (0xA89A92, 0x94858A, 0xB8A898, 0x8C8488, 0xA29490, 0xB0A49A)])[dice.integers(6, size=97)[stone]]
    gap = (np.abs(q % 1-.5) > .472) | (np.abs(r/9.5-row-.5) > .42); rock = bed*(.80+.24*s(18, 3)[..., None])*np.where(gap, .68, 1.)[..., None]; moss = smooth(.56, .68, s(26, 8))[..., None]*.5; rock = rock*(1-moss)+np.array((.50, .56, .38))*moss; rock *= np.clip(.66+r/16, 0, 1)[..., None]; C = np.where((yy > wall-1)[..., None], rock, C)
    f = s(260, 11); Z = -560+36*(f-.5); G = np.array((.74, .70, .56))*(.80+.36*s(60, 13)[..., None]); wood = np.clip((f-.46)*9, 0, 1)[..., None]; G = G*(1-wood)+np.array((.52, .62, .44))*(.80+.36*s(40, 14)[..., None])*wood
    v = View(p, Land(Z, np.clip(G*(.80, .86, .96), 0, 1), cell, o, deep.layers((0xB08A68, 0x94705A, 0xC4A078, 0x85644F, 0xA88468, 0xD0B084), tall=9), S, 12, np.clip(C, 0, 1)), Eye.game((0, 0, 0), (W, H)), LIGHT, 1150, 0xBFD8DE, sizes=below.FINE, veil=below.drift(-260, s, o, cell, .16, .7)); T_ = ((0xB5BE90, 0x85946A, 0x566A62), (0xC2BE90, 0x94936A, 0x62705E))
    woods = []
    for y, x in sorted(((g.uniform(-160, 420), g.uniform(-520, 520)) for _ in range(2600)), reverse=True):
        i_, j_ = int((y-o[1])/cell), int((x-o[0])/cell)
        if 0 <= i_ < n and 0 <= j_ < n and f[i_, j_] > .50: woods.append((x, y, float(Z[i_, j_]), g.uniform(7, 13), T_[int(g.integers(2))]))
    wood = lambda some: lambda v, g: [below.small_tree(v, *a, g) for a in some]
    return v, g, [wood(woods[i:i+100]) for i in range(0, len(woods), 100)], lambda x, y: sun[np.clip(((y-o[1])/cell).astype(int), 0, n-1), np.clip(((x-o[0])/cell).astype(int), 0, n-1)]


def under(v, edge, xs, g):
    """The posts on which the stage stands, and the beam along its edge"""
    X = np.linspace(-215, 215, 260); v.line([(x, edge(x)-.5, -5) for x in X], 5, 0x6B5146)
    for x in xs:
        y = edge(x); [v.line([(x-(q-150)*.02, y+3, -q), (x-(q-60)*.02, y+4, -q-95)], 5.5, mixed(0x8A6C56, 0xB4C6C8, min(.25+.16*i, .85)), press=(1, 1, 1)) for i, q in reversed(list(enumerate(range(140, 560, 90))))]; v.line([(x, y-1, -6), (x+1, y-1, -60), (x, y+2, -150)], 5.5, 0x8A6C56); v.line([(x+1.6, y-1.4, -6), (x+2.4, y-1.4, -58)], 1.6, 0xC79E78)
    v.line([(x, edge(x)-.3, .6) for x in X], 2.2, 0xE6C593)


def home(a, c, wide, col, z=0, at=.55, seed=1):
    """A low house of boards. Its roof was once the two sides of a boat, and so it has the colour of the family"""
    a, c = a3(*a), a3(*c); L = np.hypot(*(c-a)); d = (c-a)/L; n = a3(-d[1], d[0]); C = PAINT[col]; WOOD_ = (0xCFAB80, 0xB48E68, 0xC29C72)
    def draw(v, g):
        q = lambda t, s, h: (*(a+d*L*t+n*s), z+h); eave = lambda t: 17.5; ridge = lambda t: 35-7*abs(2*t-1)**2.4; T = np.linspace(-.05, 1.05, 15); on = lambda t, k, up=0.: q(.5+(t-.5)*(.74+.26*abs(k)**.7), wide*k, ridge(t)+(eave(t)-ridge(t))*abs(k)**1.5+up)
        v.p.stroke([v.e.on((*(a+d*L*t+(13, 1)), z+.3))[:2] for t in (0, .5, 1)], wide*2.1*U, 0xA096AA, multiply=True, dry=.03, tooth=.08)
        for h in np.arange(1.4, 17, 2.8): v.line([q(0, -wide*.86, h), q(1, -wide*.86, h)], 2.9, mixed(WOOD_[int(g.integers(3))], 0x6F5A62, .22+.02*h), press=(1, 1, 1))
        v.line([q(at, -wide*.9, 0), q(at, -wide*.9, 14.5)], 10, 0x5A3E38, press=(1, 1, 1)); [v.line([q(at+s*6/L, -wide*.92, 0), q(at+s*6/L, -wide*.92, 15)], 1.5, 0xE0BE90) for s in (-1, 1)]; v.line([q(at-5/L, -wide-5, .6), q(at+5/L, -wide-5, .6)], 5, 0xD9B78C)
        for t in (.2, .84): v.line([q(t-3.4/L, -wide*.9, 9), q(t+3.4/L, -wide*.9, 9)], 7.6, 0xE0BE90, press=(1, 1, 1)); v.line([q(t-2.6/L, -wide*.92, 9), q(t+2.6/L, -wide*.92, 9)], 5, 0x5D4B52, press=(1, 1, 1)); v.line([q(t-4/L, -wide*.95, 4.4), q(t+4/L, -wide*.95, 4.4)], 2.4, C[1]); [v.line([q(t+e/L, -wide*.95, 5), q(t+e/L+.004, -wide*.95, 7.5)], 1.7, (0x86A550, 0xE8785A, 0xF7EEDC)[int(g.integers(3))]) for e in (-3, -1, 1, 3)]
        for side in (1, -1):                                      # board by board, from the ridge down at the back, and up at the front
            K = np.linspace(.0, 1, 8); rows = K if side > 0 else K[::-1]
            for k in rows:
                tone = mixed(C[0] if side < 0 else C[1], C[1], .25+.5*g.random()); side > 0 and (tone := mixed(tone, C[2], .18)); P = [on(t, side*k) for t in T]; v.line(P, wide*.205, tone, press=(1, 1, 1)); v.line([p_-a3(0, .25, 1.) for p_ in map(np.array, P)], .55, C[2], load=.75, press=(1, 1, 1))
                t = g.uniform(.05, .8); v.line([on(x, side*k, .3) for x in (t, t+.07, t+.14)], wide*.16, mixed(tone, 0xF3E6CC, .28), load=.7)
        for t in (.16, .5, .84): v.line([on(t, s, 1) for s in np.linspace(-1, 1, 9)], 1.1, ROPE)
        v.line([on(t, 0, 1) for t in T], 2.8, 0xE9CFA0); f = a3(*on(.74, .2)); b = Bodies(); b.limb((0, 0, -3), (0, 0, 6), 2.6, 2.2, (0xCDBFAE, 0x95878A, 0x5F5864)); v.put(b, f, hide=False); [v.p.stroke([v.e.on(f+(3*k+2*np.sin(k*2), 0, 7+k*6))[:2] for k in np.arange(i, i+2.1, .5)], (2.5+1.4*i)*U, 0xF2ECE2, load=.42-.07*i, dry=.03, tooth=.05, step=2, pick=0) for i in range(5)]
    return (a[1]+c[1])/2-4, draw


def who(x, y, looks, z=0, far=(20, 7), **k):
    def draw(v, g): b = Bodies(); folk(b, looks, **k); s = k.get('size', 1.); v.put(b, (x, y, z), 1.12, shadow=(far[0]*s, far[1]*s), hide=False, least=1.)
    return y, draw


def things(x, y, make, z=0, shadow=None, k=1.):
    def draw(v, g): b = Bodies(); make(b, g); v.put(b, (x, y, z), k, shadow=shadow, hide=False, least=1.)
    return y, draw


def side(v, at, yaw, k, l, w, h, col):
    """The painted side of a boat, as far as one sees it from above"""
    d = a3(np.cos(np.radians(yaw)), np.sin(np.radians(yaw))); n = a3(d[1], -d[0]) if d[0] > 0 else a3(-d[1], d[0]); T = np.linspace(-.97, .97, 15)
    for i, f in enumerate((.62, .42, .22, .05)):
        P = [a3(*at)+np.r_[(d*t*l*(1-.10*f)+n*w*(1-abs(t)**2.6)**.7*(1-.38*f))*k, (1-f)*(h+h*.7*t*t)*k+f*(.6+h*.55*abs(t)**4)*k] for t in T]; v.line(P, h*k*.24, mixed(PAINT[col][1], PAINT[col][2], .9-.28*i), press=(.7, 1, .7))


# a fruit tree: dark, middle and bright leaves, and its fruit
KINDS = {'apple': (0x3E5E48, 0x7C9E4A, 0xD2D272, 0xE2523A), 'pear': (0x566A3E, 0x9DAA48, 0xEADB7C, 0xF6C14A), 'plum': (0x3C5A52, 0x6C9468, 0xB8CF8C, 0x8A5596), 'peach': (0x4C6440, 0x8CA850, 0xDDD884, 0xF59A62)}


class Tree:
    """An old boat full of earth, and a fruit tree in it, which somebody has cut each year for forty years"""
    def __init__(s, x, y, z, yaw, col, r, kind, seed, k=2.1, lean=0., ropes=()):
        s.at, s.yaw, s.col, s.r, s.kind, s.k, s.ropes = a3(x, y, z), yaw, col, r, kind, k, ropes; s.g = g = np.random.default_rng(seed); s.d = a3(np.cos(np.radians(yaw)), np.sin(np.radians(yaw)), 0); s.foot = s.at+(0, 0, 8.*k); s.fork = s.foot+(lean*6, 0, 12+r*.66)
        n = 6; q = g.uniform(0, 6.28)+np.arange(n)*6.28/n+g.normal(size=n)*.16; s.heaps = [(s.fork+(np.cos(a)*r*.70+lean*r*.35, np.sin(a)*r*(.56 if np.sin(a) > 0 else .40), r*(g.uniform(.10, .36)-.10*np.sin(a))), r*(g.uniform(.38, .47) if np.sin(a) > -.3 else g.uniform(.30, .38))) for a in q]+[(s.fork+(lean*r*.5+np.cos(a)*r*.27, np.sin(a)*r*.24, r*g.uniform(.72, .98)), r*g.uniform(.40, .48)) for a in (1., 3.2, 5.2)]
        s.balls = s.heaps+[(s.at+s.d*q_*k+(0, 0, 5*k), 6.6*k*(1-.5*abs(q_/14)**2)) for q_ in (-13, -7, 0, 7, 13)]

    def boat(s, v, g):
        (x, y, z), k, d = s.at, s.k, s.d; b = Bodies(); b.put(0, 0, 0, s.yaw); z == 0 and [b.ball((q, 0, 0), (2.2, 6, 2), POST) for q in (-7, 7)]; b.back(); b.put(0, 0, 1.5, s.yaw); hull(b, 18, 6., 7.5, col=PAINT[s.col]); b.ball((0, 0, 6.), (14.5, 4.2, 2.2), (0x8A6A50, 0x654B40, 0x43343A)); b.back(); v.put(b, (x, y, z), k, hide=False, least=1.); side(v, (x, y, z+1.5*k), s.yaw, k, 18, 6., 7.5, s.col)
        for e, to in zip((-1, 1), s.ropes): a = a3(x, y, z+12.5*k)+d*e*17*k; v.line([a, (a+a3(*to))/2+(0, 0, -2), to], 1.3, ROPE); v.line([a, a-d*e*5*k-(0, 0, 3*k)], 1.3, ROPE)
        for _ in range(110): q, w = g.uniform(-13, 13)*k, g.uniform(-3.6, 3.6)*k; a = a3(x+d[0]*q-d[1]*w, y+d[1]*q+d[0]*w, z+9*k); v.line([a, a+(g.normal()*1.5, 0, g.uniform(2.5, 6))], 1.1, (0x86A550, 0xB9C667, 0x5F7F4A, 0xF3D77A)[int(g.integers(4))], press=(1, .8, .3))

    def crown(s, v, g):
        g, r, e = s.g, s.r, v.e; DARK, MID, BRIGHT, FRUIT = KINDS[s.kind]; BARK = (0xA9876C, 0x75594E, 0x46383C); b = Bodies(); o = s.foot; f = s.fork-o
        b.tube([(0, 0, -1), f*.5+(.8, 0, 0), f], (r*.13, r*.10, r*.085), BARK, n=8)
        for c, w in s.heaps: c = c-o; b.tube([f-(0, 0, 1), (f+c)/2+(g.normal()*1.2, 0, -1.5), c], (r*.07, r*.05, .6), BARK, n=8)
        v.put(b, o, hide=False, least=1.); L = np.array(LIGHT['sun'])/np.linalg.norm(LIGHT['sun']); order = sorted(s.heaps, key=lambda h: h[0][2]*.55-h[0][1]*.83)
        for c, w in order:                                       # heap by heap, the far and low ones first: a dark bed, and then the leaves on it
            for _ in range(7): a = c+g.normal(size=3)*w*.30-(0, 0, w*.25); X, Y, k = e.on(a); t = g.uniform(0, 3.14); l = w*.42*k; v.p.stroke([(X-l*np.cos(t), Y-l*.7*np.sin(t)), (X+l*np.cos(t), Y+l*.7*np.sin(t))], w*.62*k, mixed(DARK, 0x34484A, g.uniform(0, .4)), press=(.6, 1, .6), dry=.08, tooth=.2, step=2, pick=0)
            n = int(21*w*w/10+60); m = g.normal(size=(n, 3)); m /= np.linalg.norm(m, axis=1)[:, None]; m[:, 2] = np.where(m[:, 2] < -.45, -m[:, 2], m[:, 2]); m = m[m@a3(0, -.83, .56) > -.55]; P = c+m*w*(.80+.30*g.random((len(m), 1))); sun = lit(P, [(a_, w_*.86) for a_, w_ in s.heaps if a_ is not c]); T = np.clip(.16+sun*(.12+.78*np.clip(m@L, 0, 1))+.10*np.clip(m[:, 2], 0, 1)+g.normal(size=len(m))*.09, 0, 1)
            for i in np.argsort(T+P[:, 2]*.004):
                t = T[i]; c_ = mixed(DARK, MID, t*2) if t < .5 else mixed(MID, BRIGHT, t*2-1); w_ = m[i]*.5+a3(g.normal()*.8, g.normal()*.4, -.55); w_ = w_/np.linalg.norm(w_)*g.uniform(1.3, 2.7); v.line([P[i]-w_, P[i]+w_], g.uniform(1.5, 2.7), c_, press=(.5, 1, .2))
                if g.random() < .055 and t > .22:
                    for _ in range(int(g.integers(1, 4))): X, Y, k = e.on(P[i]+g.normal(size=3)*1.9+(0, -.8, -.8)); u = float(np.clip(t+.15, 0, 1)); v.p.stroke([(X-.3*k, Y), (X+.4*k, Y+.3*k)], 2.9*k, mixed(mixed(FRUIT, 0x5E3444, .5), FRUIT, u), press=(1, 1, 1), dry=.02, tooth=.05, step=1, pick=0); u > .5 and v.p.stroke([(X-.7*k, Y-.6*k), (X-.2*k, Y-.7*k)], .9*k, 0xFFF3D2, press=(1, 1, 1), step=1, pick=0)


def play(v, g, first, todo, sun):
    """First what lies below, and then everything from the back to the front. What stands in the shade of a tree gets the same patches of light as the boards"""
    d = v.e.F[:, None, None]+v.e.R[:, None, None]*((np.arange(W)-W/2)/v.e.focal)[None, None, :]+v.e.U[:, None, None]*((H/2-np.arange(H))/v.e.focal)[None, :, None]; L = LIGHT['sun']; maps = {}
    def light(h):                                                 # the light at the height h is the light where the ray comes to the boards
        if h not in maps: k = (h-v.e.at[2])/d[2]; maps[h] = sun(v.e.at[0]+d[0]*k-L[0]/L[2]*h, v.e.at[1]+d[1]*k-L[1]/L[2]*h)[..., None]
        return maps[h]
    steps = [(f, 0) for f in first]+[(f, h[0] if h else 12) for _, f, *h in sorted(todo, key=lambda q: -q[0])]; file, start, done = sys.argv[1]+'.steps.pkl', time.time(), 0
    if os.path.exists(file): done, v.p.im[:], g.bit_generator.state, v.p.rng.bit_generator.state = pickle.loads(pathlib.Path(file).read_bytes())
    for i, (f, h) in enumerate(steps):
        if i < done: continue
        if time.time()-start > 40: pathlib.Path(file).write_bytes(pickle.dumps((i, v.p.im, g.bit_generator.state, v.p.rng.bit_generator.state))); print('kept after step', i, 'of', len(steps)); sys.exit()
        was = v.p.im.copy() if h else 0; f(v, g)
        if h: new = np.abs(v.p.im-was).max(-1, keepdims=True) > .012; s = light(h); v.p.im[:] = np.where(new, v.p.im*(np.array((.68, .71, .86))*(1-s)+s), v.p.im)


def basket(col): return lambda b, g: (b.limb((0, 0, 0), (0, 0, 5), 4, 5.2, (0xE4BE82, 0xB98C56, 0x77583F)), [b.ball((np.cos(a)*q, np.sin(a)*q, 5.4), (1.5, 1.5, 1.4), col) for a, q in ((0, 0), (0, 2.8), (1.2, 2.9), (2.4, 2.8), (3.6, 2.8), (4.9, 2.8))])


def hen(b, g): b.ball((0, 0, 3), (3.4, 2.2, 2.3), 0xC9783E); b.ball((2.9, 0, 5.4), (1.3, 1.2, 1.3), 0xC9783E); b.limb((-2.6, 0, 4), (-4.6, 0, 6), 1.2, .6, 0x5D3A34); b.ball((3.2, 0, 6.6), (.8, .5, .6), 0xD24A3A)


def dish(x, y, z, r, col, top): return things(x, y, lambda b, g: (b.limb((0, 0, 0), (0, 0, 2.4), r*.7, r, col), b.ball((0, 0, 2.8), (r*.8, r*.8, .7), top)), z)


def table(todo, mid, names, last):
    """One table for the whole place. Each family has brought a board of its own boat for it, and there is always room for one more"""
    way = lambda t: (mid(t+.01)-mid(t-.01))/np.linalg.norm(mid(t+.01)-mid(t-.01)); n = len(names); B = np.linspace(0, 1, n+1)
    def board(i):
        def draw(v, g):
            a, c = mid(B[i]), mid(B[i+1]); d = (c-a)/np.linalg.norm(c-a); q = a3(-d[1], d[0]); w = 9.5+(i*37 % 5)*.35; z = 9.5+(i*13 % 3)*.3; b = Bodies(); at = lambda e, s, h: (*(e+q*s), h); col = PAINT[names[i]]; m = (a+c)/2
            [b.limb(at(a+d*(3 if k else 24), s, 0), at(a+d*(3 if k else 24), s*.8, z), 1.1, 1., POST) for k in (0, 1) for s in (-7, 7)]; v.p.stroke([v.e.on((*(e+(9, 5)), .3))[:2] for e in (a, m, c)], 22*U*.83, 0x9A90A6, multiply=True, dry=.05, tooth=.1); v.put(b, (0, 0, 0), hide=False, least=1.)
            v.line([at(a+d, -w-.6, z-1.6), at(c-d, -w-.6, z-1.6)], 2.6, col[2], press=(1, 1, 1)); ends = (d*(1.6+(i*7 % 3)*.5), d*(1.6+(i*5 % 3)*.5))
            for s in np.linspace(.9, -.9, 9): v.line([at(a+ends[0], s*w, z), at(c-ends[1], s*w, z)], w*.27, mixed(mixed(col[0], col[1], .35+.4*g.random()), 0xF3E6CC, .12), press=(1, 1, 1))
            for s in (-.34, .33): v.line([at(a+ends[0], s*w, z+.1), at(c-ends[1], s*w, z+.1)], .6, col[2], load=.8)
            for s in (-1, 1):
                for e in (.28, .74):
                    if i == n-1 and not last: continue
                    k = (0xF7EEDC, 0xD98468, 0x7FB0BE, 0xECC071)[int(g.integers(4))]; b = Bodies(); b.limb((0, 0, 0), (0, 0, 1.3), 1.5, 2.4, k); b.ball((0, 0, 1.7), (1.8, 1.7, .4), (0xC9783E, 0xF0D08A, 0x8FA650)[int(g.integers(3))]); v.put(b, at(a+(c-a)*e, s*w*.62, z+.5), shadow=(4, 4), hide=False, least=1.)
            if i == n-1: return
            x, y, z1 = at(m, 0, z+.5); b = Bodies()
            if i % 4 == 1: b.ball((0, 0, 1.8), (5, 3, 2.4), (0xEBB873, 0xC2854A, 0x7E5238)); v.put(b, (x, y, z1), shadow=(5, 5), hide=False, least=1.); [v.line([(x+q, y-1.4, z1+4), (x+q+1, y+1.2, z1+4.2)], .6, 0xFFE2AA) for q in (-2, 0, 2)]; return
            if i % 4 == 3: b.limb((0, 0, 0), (0, 0, 4.5), 3.8, 4.4, (0x8C8088, 0x5D545F, 0x3A3540)); b.ball((0, 0, 4.9), (3.7, 3.6, .5), 0xD98A45)
            elif i % 4 == 2: b.limb((0, 0, 0), (0, 0, 4), 1.8, 1.5, (0xF6ECD8, 0xD6C8B2, 0x92888C)); [b.ball((np.cos(q)*2, np.sin(q)*1.6, 6.5+np.sin(q*3)), (1.3, 1.3, 1.2), (0xE8785A, 0xF0B84E, 0xF7EEDC)[int(q*2) % 3]) for q in np.linspace(0, 6, 7)]
            else: b.limb((0, 0, 0), (0, 0, 1.4), 2.6, 4.4, (0xF6ECD8, 0xD6C8B2, 0x92888C)); [b.ball((np.cos(q)*2, np.sin(q)*1.8, 2.6), (1.4, 1.4, 1.3), (0xE2523A, 0xF4BE45, 0x8A5596)[int(q) % 3]) for q in np.linspace(0, 5.4, 6)]; b.ball((0, 0, 3.6), (1.4, 1.4, 1.3), 0xE2523A)
            v.put(b, (x, y, z1), shadow=(5, 5), hide=False, least=1.)
        return mid((B[i]+B[i+1])/2)[1], draw
    def bench(t0, t1, s, col):
        def draw(v, g):
            b = Bodies(); Q = [mid(t)+a3(-way(t)[1], way(t)[0])*s*17 for t in np.linspace(t0, t1, 4)]; [b.limb((*q, 0), (*q, 5), 1., 1., POST) for q in Q[::3]]; b.tube([(*q, 5.6) for q in Q], (1.7,), PAINT[col], n=10); v.p.stroke([v.e.on((q[0]+4, q[1]+2, .3))[:2] for q in Q], 5*U, 0x9A90A6, multiply=True, dry=.05, tooth=.1); v.put(b, (0, 0, 0), hide=False, least=1.)
        return float(np.mean([mid(t)[1] for t in (t0, t1)])+s*17), draw
    def seat(t, s, turn=0, **k): x, y = mid(t)+a3(-way(t)[1], way(t)[0])*s*17; y_, f = who(x, y, (0 if s > 0 else 180)+turn, pose='sit', **k); return y_-12 if s < 0 else y_, f
    todo += [board(i) for i in range(n)]; return bench, seat


def harbour(p):
    """Nobody has any earth here. So they have filled their old boats with it, and planted a tree in each. This afternoon they eat together"""
    edge = lambda x: -46+8*np.sin(x*.019+1.2)+2*np.sin(x*.06)-44*smooth(112, 122, x)*(1-smooth(178, 188, x)); APPLE, PEAR, PLUM = (KINDS[k][3] for k in ('apple', 'pear', 'plum'))
    post = lambda x, e=5: (x, edge(x)+e, 9); posts = [post(x) for x in (-132, -52, 20, 98)]
    low = [Tree(-94, edge(-94)-38, -28, 7, 'blue', 23, 'apple', 3, ropes=(posts[0], posts[1])), Tree(60, edge(60)-38, -32, -8, 'ochre', 22, 'plum', 8, ropes=(posts[2], posts[3]), lean=-.3)]
    high = [Tree(-98, 56, 0, 7, 'white', 26, 'pear', 11, lean=.3), Tree(94, 54, 0, -8, 'red', 27, 'apple', 12), Tree(-166, 2, 0, 28, 'green', 23, 'plum', 13, 1.9, lean=.2), Tree(178, 8, 0, 74, 'plum', 17, 'peach', 15, 1.5)]
    v, g, first, sun = ground(p, edge, 37, [b for t in low+high for b in t.balls]); todo = [(*home((-216, 88), (-146, 90), 18, 'blue', seed=1), 0), (*home((-26, 90), (48, 92), 18, 'ochre', at=.44, seed=2), 0), (*home((142, 88), (222, 84), 19, 'green', at=.34, seed=3), 0)]
    birds = lambda v, g: [v.line([(x, y, z), (x+e*4*k, y+1.5*k, z+2*k), (x+e*9*k, y-.5*k, z+1*k)], 2.2*k, 0xFBF8F0, press=(1, .8, .2)) for x, y, z, k in ((-22, 44, -190, 1.3), (-6, 32, -190, 1.1), (10, 20, -190, 1.4), (20, 46, -210, 1.1), (-170, 36, -210, 1.3)) for e in (-1, 1)]
    first += [birds]+[f for t in low for f in (t.boat, t.crown)]+[lambda v, g: under(v, edge, (-172, -20, 8, 124, 177), g), lambda v, g: steps(v, g)]
    def steps(v, g):                                              # once they went on down to the ground. Now they end in the air
        y = edge(150); [v.line([(150+s*9, y-1, -2), (150+s*9, y-22, -32)], 2.2, 0x7A5E4C, press=(1, 1, 1)) for s in (-1, 1)]; [v.line([(140, y-3-5*i, -4-7*i), (160, y-3-5*i, -4-7*i)], 3.6, mixed(0xD9B78C, 0xA98260, .2*i), press=(1, 1, 1)) for i in range(4)]
    for x, y, _ in posts: todo.append(things(x, y, lambda b, g: (b.limb((0, 0, 0), (0, 0, 13), 2.4, 2.2, POST), b.limb((0, 0, 3.5), (0, 0, 5.5), 2.8, 2.8, 0xC9AE82)), shadow=(14, 5)))
    for t in high: todo += [(t.at[1], t.boat), (t.at[1]-.1, t.crown, 0)]

    mid = lambda t: a3(-112+236*t, 16+15*np.sin(t*4.4-.2)-22*t); bench, seat = table(todo, mid, ('blue', 'white', 'red', 'ochre', 'green', 'plum', 'blue', 'white', 'red'), True); up = ((-2.4, -4.6, 12), (2.4, -4.6, 12))
    for t0, s, col in ((.04, 1, 'red'), (.32, 1, 'white'), (.62, 1, 'green'), (.10, -1, 'ochre'), (.40, -1, 'blue'), (.72, -1, 'plum')): todo.append(bench(t0, t0+.22, s, col))
    todo += [seat(.08, 1, 20, coat='ochre', hair=2, hands=up), seat(.17, 1, -25, coat='green', hair=3, skin=1), seat(.37, 1, coat='plum', hair=1, skin=2, scarf='white', hands=up), seat(.48, 1, -30, coat='blue', hair=5, hands=((-3, -4, 10), (5.6, -4, 15))), seat(.66, 1, coat='white', hair=4, hands=up), seat(.76, 1, 35, coat='red', hair=1, skin=1, size=.7),
             seat(.13, -1, 20, coat='red', hair=0, skin=1, size=.72), seat(.20, -1, -20, coat='white', hair=5, skin=2, size=.66), seat(.29, -1, coat='plum', hair=4, skin=3), seat(.43, -1, 30, coat='ochre', hair=0, skin=1, hands=up), seat(.54, -1, -20, coat='blue', hair=2, skin=3, hat=True), seat(.75, -1, coat='green', hair=3, skin=2)]
    # out of the doors come those who have cooked
    carry = ((-2.6, -5.2, 12.6), (2.6, -5.2, 12.6))
    for x, y, a, k in ((-2, 58, 340, dict(coat='red', hair=4, apron=True)), (26, 64, 10, dict(coat='white', hair=0, skin=1, scarf='ochre', size=.72)), (-76, -20, 150, dict(coat='green', hair=1, skin=3, scarf='white', apron=True))): q, s = np.radians(a), k.get('size', 1); todo += [who(x, y, a, pose='walk', hands=carry, **k), dish(x+np.sin(q)*6*s, y-np.cos(q)*6*s-.3, 13*s, 4.6*s, (0xF7EEDC, 0xD6C8B2, 0x92888C), (0xD98A45, 0x8FA650, 0xEBB873)[abs(x) % 3])]
    # one is up on the ladder, and another takes what comes down
    def ladder(v, g): [v.line([(56+s*3, 20, 0), (67+s*2.4, 40, 54)], 1.5, 0xE2C08C) for s in (-1, 1)]; [v.line([(56+11*t-3, 20+20*t, 54*t), (56+11*t+3, 20+20*t, 54*t)], 1.1, 0xC79E6E) for t in np.linspace(.08, .95, 10)]
    todo += [(27, ladder), (26, who(62.5, 31, 165, z=29, coat='blue', hair=0, skin=1, hands=((-3, -5, 17), (3, -4, 20)))[1]), who(44, 36, 130, coat='ochre', hair=2, scarf='red', hands=((-4, -5, 15), (4, -5, 15))), things(112, 32, basket(APPLE), shadow=(8, 8)), things(124, 37, basket(APPLE), shadow=(8, 8))]
    for q in g.uniform(-1, 1, (16, 2)): todo.append(things(92+q[0]*36, 38+q[1]*9, lambda b, g: b.ball((0, 0, 1.2), (1.5, 1.5, 1.4), (APPLE, APPLE, PEAR)[int(g.integers(3))]), shadow=(3, 2.6)))
    # two pull a tree to the edge, so that a third one can reach the apples. A child has gone along in the boat
    x, y, _ = posts[1]; todo += [who(x+14, y+10, 340, coat='red', hair=3, skin=3, pose='walk', hands=((-1, -6, 11), (1, -5, 10))), who(x+27, y+14, 340, coat='plum', hair=5, skin=1, pose='walk', hands=((-1, -6, 11), (1, -5, 10))), (y+2, lambda v, g, x=x, y=y: v.line([(x+34, y+17, 9), (x+20, y+10, 10), (x+9, y+4, 11), (x+2, y, 12)], 1.5, ROPE))]
    x = -106; todo += [who(x, edge(x)+6, 10, coat='white', hair=1, skin=2, hat=True, hands=((-3, -7, 12), (3, -7, 13))), things(x-16, edge(x)+12, basket(APPLE), shadow=(8, 8))]
    # an old one sleeps in the shade
    todo += [things(-128, -14, lambda b, g: [b.limb((-7, 0, 4.5), (7, 0, 4.5), 1.8, 1.8, PAINT['ochre']), b.limb((-6, 0, 0), (-6, 0, 4), 1, 1, POST), b.limb((6, 0, 0), (6, 0, 4), 1, 1, POST)], shadow=(10, 12)), who(-128, -16, 20, coat='blue', hair=2, pose='sit', hat=True)]
    # children and hens, where there is room to run
    for x, y, a, k in ((16, -30, 120, dict(coat='ochre', hair=0, skin=1, size=.68)), (34, -24, 110, dict(coat='red', hair=5, skin=2, size=.62)), (0, -37, 100, dict(coat='white', hair=1, skin=3, size=.58))): todo.append(who(x, y, a, pose='walk', hands=((-5, -1, 13), (5, 1, 11)), **k))
    todo += [things(x, y, hen, shadow=(6, 4)) for x, y in ((62, -32), (72, -24), (80, -35))]
    def cat(b, g): b.ball((0, 0, 1.8), (4.2, 2.6, 2), 0x8C8088); b.ball((3.9, -.8, 2.6), (1.7, 1.6, 1.5), 0x8C8088); [b.ball((3.9+s*.9, -.6, 4.1), (.5, .4, .8), 0x5D545F) for s in (-1, 1)]; b.tube([(-3.8, 0, 1.2), (-6, -1.6, .9), (-5, -3.4, .9)], (.8, .6), 0x5D545F, n=6)
    todo += [things(167, -62, basket(PLUM), shadow=(8, 8)), things(172, -72, basket(PEAR), shadow=(8, 8)), things(134, -76, cat, shadow=(9, 4))]
    # a stranger has come up over the jetty. There is a place for her, and somebody already brings the bowl
    todo += [(-46, lambda v, g: v.her((152, -46, 0), 300, blow=.3)), who(134, -28, 50, coat='ochre', hair=2, skin=0, apron=True, hands=carry), dish(138.6, -32.2, 13, 3.6, 0x7FB0BE, 0xD98A45)]
    play(v, g, first, todo, sun)


if __name__ == '__main__':
    t = time.time(); deep.KEEP = sys.argv[1]+'.npz'; p = Paper(W, H, 0xC9B48E, 51); harbour(p); p.save(sys.argv[1]); print(p.marks, 'strokes', round(time.time()-t), 's')
