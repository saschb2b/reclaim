"""python tools/paint/harbour.py OUT.png table|orchard|channel [small]: an afternoon in the harbour, three times, each around something that people have made there with their own hands.

From the game's own eye, as in `below.py`. A large one takes several goes: call it again until the picture is there.
"""
import sys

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
    if hat: b.ball(H_+(0, .6, 2.6), (6., 5.6, .6), (0xF0D79A, 0xCBA766, 0x8C6C4C)); b.ball(H_+(0, .7, 3.8), (3.1, 3., 1.9), (0xF0D79A, 0xCBA766, 0x8C6C4C))
    for s in (-1, 1): b.dab(H_+(s*1.3, -3.0, -.1), .9, 0x2B1D1E, (0, -1, .2), .1)
    b.back()


def hull(b, l=18., w=5.4, h=5., col=P_[0], inside=0x6B4F3B, rim=0xE2C592):
    """An old boat. Its side is painted"""
    t = np.linspace(-1, 1, 13); k = w*(1-np.abs(t)**2.6)**.7; a = [(x*l, -c, h+h*.7*x*x) for x, c in zip(t, k)]; c_ = [(x*l, c, h+h*.7*x*x) for x, c in zip(t, k)]; m = [(x*l*.9, -c*.62, .6+h*.55*abs(x)**4) for x, c in zip(t, k)]; n = [(x*l*.9, c*.62, .6+h*.55*abs(x)**4) for x, c in zip(t, k)]
    b.sheet((a, m), col, inside, flow=(1, 0, 0), group='hull'); b.sheet((m, n), col, inside, group='hull'); b.sheet((n, c_), col, inside, flow=(1, 0, 0), group='hull'); b.tube(a, (w*.10,), rim, n=14); b.tube(c_, (w*.10,), rim, n=14)


def ground(p, edge, seed, deck, rest=None):
    """The sea wall at the back, a stage of boards in front of it, and the deep below. edge: where the boards end, for each x"""
    n, cell, up = 900, 1.5, 330; xx, yy, s = below.grid(n, cell, seed, up); o = (-n*cell/2, -n*cell/2+up); g = np.random.default_rng(seed); wall = 92+7*np.sin(xx*.021+seed)+3.5*np.sin(xx*.063)
    S = np.where(yy > edge(xx), 0., -1e9); r = np.clip(yy-wall, 0, None); S = np.where(yy > wall, r*.75, S)
    wide = 5.2; i = np.floor(yy/wide).astype(int); dice = np.random.default_rng(seed+1); off = dice.random(4000)*90; j = np.floor((xx+off[i % 4000])/88).astype(int); tone = np.array([deep.rgb(c) for c in BOARDS])[dice.integers(5, size=(997,))[(i*31+j*17) % 997]]; near = np.abs(yy/wide-i-.5) > .42; join = np.abs(((xx+off[i % 4000])/88) % 1) < .018
    C = tone*(.80+.14*s(30, 2)[..., None])*np.where(near | join, .66, 1.)[..., None]; bed = np.array([deep.rgb(c) for c in (0x8E7E78, 0x786A6A, 0xA39186, 0x857470, 0xAE9C8E)])[(np.floor((r+4*np.sin(xx*.03)+8*(s(40, 6)-.5))/7.5)).astype(int) % 5]; rock = bed*(.74+.30*s(22, 3)[..., None])*np.clip(.62+r/14, 0, 1)[..., None]; C = np.where((yy > wall-1)[..., None], rock, C)
    f = s(260, 11); Z = -560+36*(f-.5); G = np.array((.74, .70, .56))*(.80+.36*s(60, 13)[..., None]); wood = np.clip((f-.46)*9, 0, 1)[..., None]; G = G*(1-wood)+np.array((.52, .62, .44))*(.80+.36*s(40, 14)[..., None])*wood; G = np.where((np.abs(f-.40) < .012)[..., None] | (np.abs(f-.34) < .012)[..., None], G*1.14, G); v = View(p, Land(Z, np.clip(G*(.80, .86, .96), 0, 1), cell, o, deep.layers((0xB08A68, 0x94705A, 0xC4A078, 0x85644F, 0xA88468, 0xD0B084), tall=9), S, 12, np.clip(C, 0, 1)), Eye.game((0, 0, 0), (W, H)), LIGHT, 1150, 0xBFD8DE, sizes=below.FINE, veil=below.drift(-260, s, o, cell, .16, .7)); d = f; T_ = ((0xB5BE90, 0x85946A, 0x566A62), (0xC2BE90, 0x94936A, 0x62705E))
    for y, x in sorted(((g.uniform(-160, 420), g.uniform(-520, 520)) for _ in range(2600)), reverse=True):
        i_, j_ = int((y-o[1])/cell), int((x-o[0])/cell)
        if 0 <= i_ < n and 0 <= j_ < n and d[i_, j_] > .50: below.small_tree(v, x, y, float(Z[i_, j_]), g.uniform(7, 13), T_[int(g.integers(2))], g)
    return v, g


def under(v, edge, xs, g):
    """The posts on which the stage stands, and the beam along its edge"""
    X = np.linspace(-215, 215, 60); v.line([(x, edge(x)-.5, -5) for x in X], 5, 0x6B5146)
    for x in xs:
        y = edge(x); [v.line([(x-(q-150)*.02, y+3, -q), (x-(q-60)*.02, y+4, -q-95)], 5.5, mixed(0x8A6C56, 0xB4C6C8, min(.25+.16*i, .85)), press=(1, 1, 1)) for i, q in reversed(list(enumerate(range(140, 560, 90))))]; v.line([(x, y-1, -6), (x+1, y-1, -60), (x, y+2, -150)], 5.5, 0x8A6C56); v.line([(x+1.6, y-1.4, -6), (x+2.4, y-1.4, -58)], 1.6, 0xC79E78); v.line([(x, y-1, -38), (x+22, edge(x+22)-1, -7)], 2.8, 0x7A5E4C)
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


def crown(v, g, at, r, fruit, n=230):
    """A fruit tree that somebody has cut every year for forty years: a short trunk, and the crown in some round heaps"""
    x, y, z = at; L = np.array(v.light)/np.linalg.norm(v.light); b = Bodies(); b.tube([(0, 0, -1), (1.2, 0, 7), (-.6, 0, 15)], (2.6, 2., 1.5), (0xA9876C, 0x75594E, 0x46383C), n=8); [b.tube([(-.2, 0, 11), (np.cos(q)*r*.35, np.sin(q)*r*.3, 15+r*.2), (np.cos(q)*r*.6, np.sin(q)*r*.5, 18+r*.4)], (1.3, .9, .6), (0xA9876C, 0x75594E, 0x46383C), n=6) for q in (.4, 2.2, 4., 5.4)]; v.put(b, at, hide=False, least=1.)
    heaps = [(a3(np.cos(q)*r*.55*k, np.sin(q)*r*.45*k, 17+r*.45+up), r*s) for q, k, up, s in ((0, 0, r*.35, .62), (.3, 1, 0, .5), (1.6, 1, r*.1, .5), (2.9, 1, 0, .52), (4.1, 1, -r*.15, .46), (5.3, 1, -r*.12, .48))]; D = []
    for c, s in heaps:
        for _ in range(int(n*s/r)): q = g.normal(size=3); q /= np.linalg.norm(q); q = q if q[2] > -.35 else -q; D.append((c+q*s*(.86+.2*g.random()), q))
    for c, s in heaps: X, Y, k = v.e.on(a3(x, y, z)+c); v.p.stroke([(X-s*.5*k, Y), (X+s*.5*k, Y)], s*1.7*k, 0x4A6248, press=(.8, 1, .8), dry=.05, tooth=.1, step=2, pick=0)
    for q, m in sorted(D, key=lambda a: a[0][2]*.6-a[0][1]):
        t = float(np.clip(m@L*.62+.42+g.normal()*.12, 0, 1)); c = mixed(0x4A6A4A, 0x86A550, t*2) if t < .5 else mixed(0x86A550, 0xD2D477, t*2-1); w = a3(g.normal(), g.normal()*.5, -.5-.6*g.random()); w = w/np.linalg.norm(w)*g.uniform(1.5, 2.9); v.line([a3(x, y, z)+q-w, a3(x, y, z)+q+w], g.uniform(1.6, 2.6), c, press=(.6, 1, .3))
        if g.random() < .11 and m[2] > -.3: X, Y, k = v.e.on(a3(x, y, z)+q*1.04+(0, -.6, 0)); v.p.stroke([(X-.3*k, Y), (X+.4*k, Y+.2*k)], 2.3*k, mixed(fruit, 0x7A3A44, .5-.5*t), press=(1, 1, 1), dry=.02, tooth=.05, step=1, pick=0); v.p.stroke([(X-.6*k, Y-.5*k), (X-.1*k, Y-.5*k)], .8*k, 0xFFF0C8, press=(1, 1, 1), step=1, pick=0)


def play(v, g, todo):
    for _, f in sorted(todo, key=lambda q: -q[0]): f(v, g)


def side(v, at, yaw, k, l, w, h, col):
    """The painted side of a boat, as far as one sees it from above"""
    d = a3(np.cos(np.radians(yaw)), np.sin(np.radians(yaw))); n = a3(d[1], -d[0]) if d[0] > 0 else a3(-d[1], d[0]); T = np.linspace(-.97, .97, 15)
    for i, f in enumerate((.62, .42, .22, .05)):
        P = [a3(*at)+np.r_[(d*t*l*(1-.10*f)+n*w*(1-abs(t)**2.6)**.7*(1-.38*f))*k, (1-f)*(h+h*.7*t*t)*k+f*(.6+h*.55*abs(t)**4)*k] for t in T]; v.line(P, h*k*.24, mixed(PAINT[col][1], PAINT[col][2], .9-.28*i), press=(.7, 1, .7))


def hanging(v, edge, x, down, col, yaw):
    """A boat on its ropes. At night the breath lifts it"""
    y = edge(x)-16; d = a3(np.cos(np.radians(yaw)), np.sin(np.radians(yaw))); b = Bodies(); b.put(0, 0, 0, yaw, 1.7); hull(b, 18, 5.6, 6, PAINT[col]); [b.limb((q, -4.4, 5.4), (q, 4.4, 5.4), .9, .9, 0xC79E6E) for q in (-7, 1, 8)]; b.back(); v.put(b, (x, y, -down), hide=False, least=1.); side(v, (x, y, -down), yaw, 1.7, 18, 5.6, 6, col); [v.line([(x+d[0]*s*29, y+d[1]*s*29, -down+14), (x+s*24, edge(x+s*24), 1)], 1.3, ROPE) for s in (-1, 1)]


def table(p):
    """One table for the whole place. Each family has brought a board of its own boat for it, and there is always room for one more"""
    edge = lambda x: -84+9*np.sin(x*.012+.6)+2*np.sin(x*.05); v, g = ground(p, edge, 31, None); hanging(v, edge, 120, 30, 'blue', 6); under(v, edge, (-170, -108, -44, 22, 88, 176), g); todo = [home((-196, 84), (-112, 82), 19, 'blue', seed=1), home((-62, 86), (24, 88), 18, 'ochre', at=.4, seed=2), home((88, 82), (176, 80), 20, 'red', seed=3)]
    mid = lambda t: a3(-168+336*t, 8+20*np.sin(t*3.6-.5)-14*t); way_ = lambda t: (mid(t+.01)-mid(t-.01))/np.linalg.norm(mid(t+.01)-mid(t-.01)); names = ('blue', 'white', 'red', 'ochre', 'green', 'plum', 'blue', 'red', 'white', 'ochre', 'green', 'blue')
    n = len(names); B = np.linspace(.03, .97, n+1)
    def board(i):
        def draw(v, g):
            a, c = mid(B[i]), mid(B[i+1]); d = (c-a)/np.linalg.norm(c-a); q = a3(-d[1], d[0]); w = 9.5+(i*37 % 5)*.35; z = 9.5+(i*13 % 3)*.3; b = Bodies(); at = lambda e, s, h: (*(e+q*s), h)
            [b.limb(at(a+d*(3 if k else 24), s, 0), at(a+d*(3 if k else 24), s*.8, z), 1.1, 1., POST) for k in (0, 1) for s in (-7, 7)]
            col = PAINT[names[i]]
            m = (a+c)/2; v.p.stroke([v.e.on((*(e+(9, 4)), .3))[:2] for e in (a, m, c)], 22*U*.83, 0x9A90A6, multiply=True, dry=.05, tooth=.1); v.put(b, (0, 0, 0), hide=False, least=1.)
            v.line([at(a+d, -w-.6, z-1.6), at(c-d, -w-.6, z-1.6)], 2.6, col[2], press=(1, 1, 1)); ends = (d*(1.6+(i*7 % 3)*.5), d*(1.6+(i*5 % 3)*.5))
            for s in np.linspace(.9, -.9, 9): v.line([at(a+ends[0], s*w, z), at(c-ends[1], s*w, z)], w*.27, mixed(mixed(col[0], col[1], .35+.4*g.random()), 0xF3E6CC, .12), press=(1, 1, 1))
            for s in (-.34, .33): v.line([at(a+ends[0], s*w, z+.1), at(c-ends[1], s*w, z+.1)], .6, col[2], load=.8)
            for s in (-1, 1):
                for e in (.28, .74):                              # bowls, cups and bread, as far as they have got with it
                    if i > 8 and s > 0 or i > 10: continue
                    x, y, z1 = at(a+(c-a)*e, s*w*.62, z+.5); k = (0xF7EEDC, 0xD98468, 0x7FB0BE, 0xECC071)[int(g.integers(4))]; b = Bodies(); b.limb((0, 0, 0), (0, 0, 1.3), 1.5, 2.4, k); b.ball((0, 0, 1.7), (1.8, 1.7, .4), (0xC9783E, 0xF0D08A, 0x8FA650)[int(g.integers(3))]); v.put(b, (x, y, z1), shadow=(4, 4), hide=False, least=1.)
            x, y, z1 = at(m, 0, z+.5); b = Bodies()
            if i % 4 == 1: b.ball((0, 0, 1.8), (5, 3, 2.4), (0xEBB873, 0xC2854A, 0x7E5238)); [v.line([(x+q, y-1.4, z1+4), (x+q+1, y+1.2, z1+4.2)], .6, 0xFFE2AA) for q in (-2, 0, 2)]
            elif i % 4 == 3: b.limb((0, 0, 0), (0, 0, 4.5), 3.8, 4.4, (0x8C8088, 0x5D545F, 0x3A3540)); b.ball((0, 0, 4.9), (3.7, 3.6, .5), 0xD98A45)
            elif i % 4 == 2: b.limb((0, 0, 0), (0, 0, 4), 1.8, 1.5, (0xF6ECD8, 0xD6C8B2, 0x92888C)); [b.ball((np.cos(q)*2, np.sin(q)*1.6, 6.5+np.sin(q*3)), (1.3, 1.3, 1.2), (0xE8785A, 0xF0B84E, 0xF7EEDC)[int(q*2) % 3]) for q in np.linspace(0, 6, 7)]
            v.put(b, (x, y, z1), shadow=(5, 5), hide=False, least=1.)
        return (mid((B[i]+B[i+1])/2))[1], draw
    todo += [board(i) for i in range(n)]
    def bench(t0, t1, s, col):
        def draw(v, g):
            b = Bodies(); Q = [mid(t)+a3(-way_(t)[1], way_(t)[0])*s*17 for t in np.linspace(t0, t1, 4)]; [b.limb((*q, 0), (*q, 5), 1., 1., POST) for q in Q[::3]]; b.tube([(*q, 5.6) for q in Q], (1.7,), PAINT[col], n=10); v.p.stroke([v.e.on((q[0]+4, q[1]+2, .3))[:2] for q in Q], 5*U, 0x9A90A6, multiply=True, dry=.05, tooth=.1); v.put(b, (0, 0, 0), hide=False, least=1.)
        return float(np.mean([mid(t)[1] for t in (t0, t1)])+s*17), draw
    for t0, s, col in ((.06, 1, 'red'), (.29, 1, 'white'), (.52, 1, 'green'), (.06, -1, 'ochre'), (.30, -1, 'blue'), (.56, -1, 'plum')): todo.append(bench(t0, t0+.19, s, col))
    seat = lambda t, s, **k: (lambda y, f: (y-12, f))(*who(*(mid(t)+a3(-way_(t)[1], way_(t)[0])*s*17), 0 if s > 0 else 180, pose='sit', **k)); up = ((-2.4, -4.6, 12), (2.4, -4.6, 12))
    todo += [seat(.10, 1, coat='ochre', hair=2, skin=0, hands=up), seat(.17, 1, coat='green', hair=3, skin=1), seat(.34, 1, coat='plum', hair=1, skin=2, scarf='white', hands=up), seat(.13, -1, coat='red', hair=0, skin=1, size=.72), seat(.19, -1, coat='white', hair=5, skin=2, size=.66), seat(.38, -1, coat='blue', hair=2, skin=3, hat=True), seat(.60, 1, coat='white', hair=4, skin=0, hands=up), seat(.07, -1, coat='plum', hair=4, skin=3), seat(.45, -1, coat='ochre', hair=0, skin=1, hands=up), seat(.27, 1, coat='blue', hair=5, skin=0), seat(.68, -1, coat='green', hair=3, skin=2), seat(.67, 1, coat='red', hair=1, skin=1, size=.7)]
    carry = ((-2.6, -5.2, 12.6), (2.6, -5.2, 12.6))
    def loaf(x, y, z, r, col, top): return things(x, y, lambda b, g: (b.limb((0, 0, 0), (0, 0, 2.4), r*.7, r, col), b.ball((0, 0, 2.8), (r*.8, r*.8, .7), top)), z)
    for x, y, a, k in ((-30, -36, 160, dict(coat='red', hair=4, skin=0, apron=True)), (56, 46, 20, dict(coat='blue', hair=0, skin=1, apron=True, scarf='ochre')), (134, -42, 200, dict(coat='green', hair=1, skin=3, hat=True))): q = np.radians(a); todo += [who(x, y, a, pose='walk', hands=carry, **k), loaf(x+np.sin(q)*6, y-np.cos(q)*6-.3, 13, 4.4, (0xF7EEDC, 0xD6C8B2, 0x92888C), (0xD98A45, 0x8FA650, 0xEBB873)[x % 3])]
    # the last board is new today: two of them fit it in, and its paint is still wet
    x, y = mid(.985); todo += [who(x-6, y-20, 170, coat='ochre', hair=3, skin=1, pose='kneel', hands=((-2, -5, 13), (3, -6, 15))), who(x+19, y+5, 275, coat='plum', hair=0, skin=2, hands=((-3, -5, 10), (3, -5, 10)))]
    todo += [things(x+12, y-26, lambda b, g: (b.limb((0, 0, 0), (0, 0, 4), 2.6, 2.9, POST), b.ball((0, 0, 4.2), (2.5, 2.4, .4), 0x7FB0BE)), shadow=(6, 5))]
    for x, y, a, k in ((-118, -52, 120, dict(coat='blue', hair=0, skin=2, size=.68)), (-96, -46, 110, dict(coat='ochre', hair=5, skin=1, size=.62)), (-138, -60, 100, dict(coat='white', hair=1, skin=3, size=.6))): todo.append(who(x, y, a, pose='walk', hands=((-5, -1, 13), (5, 1, 11)), **k))
    hen = lambda b, g: (b.ball((0, 0, 3), (3.4, 2.2, 2.3), 0xC9783E), b.ball((2.9, 0, 5.4), (1.3, 1.2, 1.3), 0xC9783E), b.limb((-2.6, 0, 4), (-4.6, 0, 6), 1.2, .6, 0x5D3A34), b.ball((3.2, 0, 6.6), (.8, .5, .6), 0xD24A3A)); todo += [things(20, -58, hen, shadow=(6, 4)), things(34, -50, hen, shadow=(6, 4)), things(28, -66, hen, shadow=(6, 4))]
    todo.append((-34, lambda v, g: v.her((88, -40, 0), 300, blow=.3))); play(v, g, todo)


def orchard(p):
    """Nobody has any earth here. So they have filled their old boats with it, and planted a tree in each"""
    edge = lambda x: -34+16*np.sin(x*.016+2.2)+3*np.sin(x*.05); v, g = ground(p, edge, 37, None); todo = [home((-204, 86), (-128, 84), 18, 'red', seed=1), home((122, 84), (204, 82), 19, 'green', at=.3, seed=2)]
    def tree_boat(x, y, z, yaw, col, r, fruit, k=2.1, ropes=()):
        def draw(v, g):
            if z == 0: v.p.stroke([v.e.on((x+q*np.cos(np.radians(yaw))*36+12, y+q*np.sin(np.radians(yaw))*36+4, .3))[:2] for q in (-1, 0, 1)], 34*U, 0x9A90A6, multiply=True, dry=.05, tooth=.1)
            d = a3(np.cos(np.radians(yaw)), np.sin(np.radians(yaw))); b = Bodies(); b.put(0, 0, 0, yaw); z == 0 and [b.ball((q, 0, 0), (2.2, 6, 2), POST) for q in (-7, 7)]; b.back(); b.put(0, 0, 1.5, yaw); hull(b, 18, 6., 7.5, col=PAINT[col]); b.ball((0, 0, 6.), (14.5, 4.2, 2.2), (0x8A6A50, 0x654B40, 0x43343A)); b.back(); v.put(b, (x, y, z), k, hide=False, least=1.); side(v, (x, y, z+1.5*k), yaw, k, 18, 6., 7.5, col)
            for s in (-1, 1):
                for q in ropes: e = a3(x+d[0]*s*17*k, y+d[1]*s*17*k, z+9*k); v.line([e, (e+a3(*q))/2+(0, 0, -5), q], 1.2, ROPE)
            for _ in range(70): q, s = g.uniform(-13, 13)*k, g.uniform(-3.6, 3.6)*k; a = a3(x+d[0]*q-d[1]*s, y+d[1]*q+d[0]*s, z+9*k); v.line([a, a+(g.normal()*1.5, 0, g.uniform(2.5, 6))], 1.1, (0x86A550, 0xB9C667, 0x5F7F4A, 0xF3D77A)[int(g.integers(4))], press=(1, .8, .3))
            crown(v, g, (x, y, z+8.5*k), r, fruit); q = a3(x, y, z)+a3(d[0], d[1], 0)*-26; crown_ = None
        return y, draw
    RED, GOLD, PLUM = 0xE2523A, 0xF4BE45, 0x8C5A96
    posts = ((-128, edge(-128)+5), (-62, edge(-62)+5), (52, edge(52)+5), (120, edge(120)+5))
    # three hang in front of the stage, and at night the breath lifts them
    for x, y, z, yaw, col, r, f, q in ((-98, edge(-98)-48, -34, 8, 'blue', 23, RED, (posts[0], posts[1])), (88, edge(88)-44, -42, -10, 'ochre', 22, PLUM, (posts[2], posts[3]))):
        e = lambda a: (a[0], a[1], 9); _, f_ = tree_boat(x, y, z, yaw, col, r, f); f_(v, g); d = a3(np.cos(np.radians(yaw)), np.sin(np.radians(yaw))); [v.line([(x+d[0]*s*34, y+d[1]*s*34, z+17), ((x+d[0]*s*34+a[0])/2, (y+d[1]*s*34+a[1])/2, (z+17)/2), e(a)], 1.3, ROPE) for s, a in zip((-1, 1), q)]
    under(v, edge, (-160, -40, 8, 160), g)
    for x, y in posts: todo.append(things(x, y, lambda b, g: (b.limb((0, 0, 0), (0, 0, 13), 2.4, 2.2, POST), b.limb((0, 0, 3.5), (0, 0, 5.5), 2.8, 2.8, 0xC9AE82)), shadow=(14, 5)))
    todo += [tree_boat(-58, 50, 0, 6, 'white', 25, GOLD), tree_boat(40, 56, 0, -7, 'red', 26, RED), tree_boat(-150, 22, 0, 24, 'green', 20, PLUM, 1.8)]
    basket = lambda col: lambda b, g: (b.limb((0, 0, 0), (0, 0, 5), 4, 5.2, (0xE4BE82, 0xB98C56, 0x77583F)), [b.ball((np.cos(a)*q, np.sin(a)*q, 5.4), (1.5, 1.5, 1.4), col) for a, q in ((0, 0), (0, 2.8), (1.2, 2.9), (2.4, 2.8), (3.6, 2.8), (4.9, 2.8))])
    # somebody is up on a ladder, and the others take what comes down
    def ladder(v, g): [v.line([(66+s*3, 32, 0), (58+s*2.4, 44, 40)], 1.4, 0xE2C08C) for s in (-1, 1)]; [v.line([(66-8*t-3, 32+12*t, 40*t), (66-8*t+3, 32+12*t, 40*t)], 1.1, 0xC79E6E) for t in np.linspace(.08, .95, 9)]
    todo += [(33, ladder), (31, who(62.5, 37, 170, z=18, coat='blue', hair=0, skin=1, hands=((-3, -5, 17), (3, -4, 20)))[1]), who(44, 20, 160, coat='ochre', hair=2, skin=0, apron=True, hands=((-4, -5, 15), (4, -5, 15))), things(80, 22, basket(RED), shadow=(8, 8)), things(94, 28, basket(RED), shadow=(8, 8)), who(104, 16, 250, coat='plum', hair=4, skin=2, pose='kneel', hands=((-2, -5, 11), (2, -5, 11)))]
    # two pull the boat with the apples to the edge, so that a third one can reach it
    x, y = posts[1]; todo += [who(x-14, y+14, 20, coat='red', hair=3, skin=3, pose='walk', hands=((-1, -6, 11), (1, -5, 10))), who(x-26, y+20, 20, coat='green', hair=5, skin=1, pose='walk', hands=((-1, -6, 11), (1, -5, 10))), (y+2, lambda v, g, x=x, y=y: v.line([(x-31, y+24, 9), (x-20, y+15, 10), (x-9, y+6, 11), (x-4, edge(x)-3, 2), (x-3, edge(x)-26, -20)], 1.5, ROPE))]
    x = -104; y = edge(x)+5; todo += [who(x, y, 10, coat='white', hair=1, skin=2, hat=True, hands=((-3, -7, 12), (3, -7, 13))), things(x-16, y+6, basket(GOLD), shadow=(8, 8))]
    # an old man sleeps in the shade of the tree that he once planted
    todo += [who(-46, 30, 15, coat='blue', hair=2, skin=0, pose='sit', hat=True), things(-46, 32, lambda b, g: [b.limb((-7, 0, 4.5), (7, 0, 4.5), 1.8, 1.8, PAINT['ochre']), b.limb((-6, 0, 0), (-6, 0, 4), 1, 1, POST), b.limb((6, 0, 0), (6, 0, 4), 1, 1, POST)], shadow=(10, 12))]
    for x, y, a, k in ((-6, 2, 250, dict(coat='ochre', hair=0, skin=1, size=.66)), (8, 10, 240, dict(coat='red', hair=5, skin=2, size=.6))): todo.append(who(x, y, a, pose='walk', hands=((-4, -3, 12), (4, -3, 13)), **k))
    for q in g.uniform(-1, 1, (16, 2)): todo.append(things(20+q[0]*50, 26+q[1]*13, lambda b, g: b.ball((0, 0, 1.2), (1.5, 1.5, 1.4), (RED, GOLD)[int(g.integers(2))]), shadow=(3, 2.6)))
    todo.append((4, lambda v, g: v.her((20, 4, 0), 50, blow=.3))); play(v, g, todo)


def channel(p):
    """The spring runs past every door, in a channel that they have built and mended for forty years. In the afternoon the small boats race in it"""
    edge = lambda x: -98+8*np.sin(x*.013+1.)+2*np.sin(x*.06); v, g = ground(p, edge, 43, None); hanging(v, edge, -92, 18, 'red', -5); under(v, edge, (-176, -40, 20, 80, 130, 186), g); todo = [home((-206, 86), (-142, 84), 17, 'ochre', at=.6, seed=1), home((-46, 88), (34, 86), 18, 'green', at=.5, seed=2), home((112, 72), (196, 66), 20, 'blue', at=.4, seed=3)]
    K = [(-96, 92), (-92, 62), (-120, 38), (-158, 16), (-150, -20), (-104, -34), (-52, -18), (-14, 14), (34, 26), (74, 8), (92, -26), (132, -48), (182, -46), (225, -40)]; t = np.arange(len(K)); T = np.linspace(0, len(K)-1, 220)
    from scipy.interpolate import CubicSpline
    Q = np.c_[CubicSpline(t, [q[0] for q in K])(T), CubicSpline(t, [q[1] for q in K])(T)]; D = np.gradient(Q, axis=0); D /= np.hypot(*D.T)[:, None]; N = np.c_[-D[:, 1], D[:, 0]]; z = np.interp(T, (0, len(K)-1), (14, 5)); w = 7.
    def trough(i, j):
        def draw(v, g):
            I = range(i, j+1); side = lambda s, h: [(*(Q[k]+N[k]*s), z[k]+h) for k in I]
            v.p.stroke([v.e.on((Q[k][0]+8, Q[k][1]+3, .3))[:2] for k in I], 15*U, 0x9A90A6, multiply=True, dry=.02, tooth=.05); m = (i+j)//2; [v.line([(*(Q[m]+N[m]*s*w), 0), (*(Q[m]+N[m]*s*w), z[m])], 2., 0x7C5E4A) for s in (-1, 1)]
            c = P_[(i//10*5+i//30) % 6] if i//10 % 3 else (0xD6AE7C, 0xA98260, 0x66504A); front = -1 if N[m][1] > 0 else 1; [v.line(side(w*front, h_), 2.6, mixed(c[1], c[2], t_), press=(1, 1, 1)) for h_, t_ in ((-1.6, .6), (.6, .3), (2.8, .0))]; v.line(side(-w*front*.96, 2.6), 2.4, 0x6B5448, press=(1, 1, 1))
            for s in np.linspace(-.8, .8, 6): v.line(side(s*w, 2), w*.42, mixed(0x5A98A6, 0xA2CFCD, .5+.5*np.sin(s*5+i)), load=.95)
            v.line([(*(Q[m]+N[m]*s*w*1.05), z[m]+4.6) for s in (-1, 1)], 1.5, 0xB98C60); v.line([(*(Q[m]+N[m]*s*w*1.05), z[m]+5.2) for s in (-1, 1)], .5, 0xF0D6A8)
            for _ in range(5): k = int(g.integers(i, max(j-3, i+1))); s = g.uniform(-.7, .7)*w; v.line([(*(Q[q]+N[q]*s), z[q]+2.3) for q in range(k, min(k+5, 220))], .7, 0xF2FFFB, press=(.3, 1, .3))
            [v.line(side(s*w, 4.2), 1.7, 0xEACB98 if s*front < 0 else 0xD9B484) for s in (front*-1, front)]
        return float(Q[(i+j)//2][1]), draw
    todo += [trough(i, min(i+10, 219)) for i in range(0, 219, 10)]
    def race(k, s, col, size=1.):
        def draw(v, g):
            o_, d = a3(*(Q[k]+N[k]*s), z[k]+2.4), a3(*D[k], 0); c = PAINT[col]; at = lambda f, h: o_+d*f*size+(0, 0, h*size); [v.line([(*(Q[k-q]+N[k-q]*(s+o*q*.35)), z[k]+2.4) for q in (4, 7, 10)], .7, 0xF6FFFC) for o in (-1, 1)]
            v.line([at(-5.2, .6), at(0, .2), at(5.6, 1.4)], 3.6*size, c[2], press=(.8, 1, .3)); v.line([at(-5, 2.2), at(0, 1.7), at(5.8, 2.8)], 2.6*size, 0xE9CFA0, press=(.8, 1, .3)); v.line([at(-3.6, 2.3), at(0, 1.9), at(3.6, 2.5)], 1.4*size, 0x7A5A48); v.line([at(.8, 1.5), at(.8, 12)], .6*size, 0x6B4A38, press=(1, 1, 1))
            for q in np.linspace(0, 1, 8): v.line([at(.3, 3.2+8.4*q), at(-5.6*(1-q)*.5, 2.9+8.5*q), at(.3-6.2*(1-q), 3+8.6*q)], 1.35*size, mixed(c[0], c[1], .55*q), press=(1, 1, 1))
        return float(Q[k][1])-1.2, draw
    todo += [race(99, -1.5, 'red', 2.1), race(109, 2., 'white', 1.9), race(121, -1, 'ochre', 2.1), race(85, 1, 'plum', 2.), race(62, 0, 'green', 1.9)]
    run = ((-5, -1, 14), (5, 2, 12)); by = lambda k, s: Q[k]+N[k]*s
    for k, s, a, c in ((112, -17, 120, dict(coat='red', hair=0, skin=1, size=.68)), (102, -19, 115, dict(coat='white', hair=5, skin=2, size=.62)), (122, 19, 95, dict(coat='ochre', hair=1, skin=3, size=.7)), (88, 18, 60, dict(coat='plum', hair=4, skin=0, size=.64))): todo.append(who(*by(k, s), a, pose='walk', hands=run, **c))
    x, y = by(60, -16); todo.append(who(x, y, 185, coat='green', hair=0, skin=2, size=.66, pose='kneel', hands=((-1, -7, 11), (1, -7, 11))))
    # two old people on a bench have bet on the red one
    todo += [things(12, 50, lambda b, g: [b.limb((-13, 0, 5), (13, 0, 5), 2., 2., PAINT['red']), b.limb((-11, 0, 0), (-11, 0, 5), 1, 1, POST), b.limb((11, 0, 0), (11, 0, 5), 1, 1, POST)], shadow=(12, 20)), who(5, 48, 5, coat='blue', hair=2, skin=0, pose='sit', hands=((-3, -4, 9), (6, -4, 18))), who(19, 48, 0, coat='plum', hair=3, skin=1, pose='sit', scarf='white')]
    # somebody washes, somebody mends the channel, and somebody waters the beans
    x, y = by(30, -18); todo += [who(x-2, y-6, 200, coat='ochre', hair=4, skin=2, apron=True, scarf='red', hands=((-3, -6, 10), (3, -6, 10)))]
    def washing(v, g):
        a, c = a3(54, 66, 24), a3(108, 42, 24); [v.line([(q[0], q[1], 0), (q[0], q[1], 25)], 1.8, 0x8A6C56) for q in (a, c)]; at = lambda t: a*(1-t)+c*t-(0, 0, 5*np.sin(np.pi*t)); v.line([at(t) for t in np.linspace(0, 1, 9)], .8, ROPE)
        for i, (t0, t1, l) in enumerate(((.05, .22, 15), (.26, .36, 10), (.40, .62, 16), (.66, .76, 9), (.80, .95, 14))): c_ = P_[(4, 1, 0, 2, 5)[i]]; [v.line([at(t), at(t)+(1.2, 0, -l*.5), at(t)+(4+np.sin(t*40), -1, -l)], 3.4, mixed(c_[0], c_[1], .5+.5*np.sin(t*70)), press=(1, 1, 1)) for t in np.linspace(t0, t1, 9)]
    todo += [(52, washing)]
    def bed(x, y, l, col): return things(x, y, lambda b, g: (hull(b, l, 6, 5, PAINT[col]), b.ball((0, 0, 4), (l*.8, 4.4, 2), 0x654B40), [b.hair([(q, g.normal()*2.4, 5), (q+g.normal(), g.normal()*2.4, 9), (q+g.normal()*2.4, g.normal()*2.6, 12+g.random()*4)], 1.5, (0x86A550, 0xB9C667, 0x5F7F4A)[int(g.integers(3))]) for q in np.linspace(-l*.75, l*.75, 46)], [b.ball((g.uniform(-l*.7, l*.7), g.normal()*3, 9+g.random()*5), (1.1, 1.1, 1.1), (0xE8573F, 0xF7E9DA)[i % 2]) for i in range(14)]), shadow=(20, 14))
    todo += [bed(-72, -66, 20, 'blue'), bed(18, -50, 22, 'red'), bed(-20, -80, 18, 'white'), who(44, -62, 260, coat='green', hair=1, skin=3, hat=True, hands=((-2, -6, 11), (3, -6, 12)))]
    todo.append((Q[140][1]-16, lambda v, g: v.her((*by(140, -18), 0), 300, blow=.5))); play(v, g, todo)


if __name__ == '__main__':
    import time
    t = time.time(); deep.KEEP = None if below.SMALL else sys.argv[1]+'.npz'; p = Paper(W, H, 0xC9B48E, 51); {'table': table, 'orchard': orchard, 'channel': channel}[sys.argv[2]](p); p.save(sys.argv[1]); print(p.marks, 'strokes', round(time.time()-t), 's')
