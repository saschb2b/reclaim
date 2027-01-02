"""The pen and the brush of the storyboards: black, white and three greys, and only water is blue.

All numbers stand in a frame of 960 x 540. A point with a third number is a corner."""
import sys
from contextlib import contextmanager
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter

sys.path.append(str(Path(__file__).resolve().parents[1]))
from brush import Paper  # noqa: E402

S = 2                    # how many pixels are drawn for one
W, H = 960, 540
STIFF = [.5]             # how straight a line runs between two points: 0 is a soft curve, 1 is a ruler


def spline(P, closed=False, step=3.):
    """Through all points. A point with a third number is a corner"""
    P = [tuple(p) for p in P]
    n = len(P)
    X = np.array([p[:2] for p in P], float)
    co = [len(p) > 2 for p in P]
    out = []
    for i in range(n if closed else n-1):
        a, b = X[i], X[(i+1) % n]
        p0 = X[i-1] if (i > 0 or closed) else a*2-b
        p3 = X[(i+2) % n] if (i+2 < n or closed) else b*2-a
        if co[i]:
            p0 = a-(b-a)*.6
        if co[(i+1) % n]:
            p3 = b+(b-a)*.6
        d = lambda u, v: max(np.linalg.norm(v-u), 1e-3)**.5
        t0 = 0
        t1 = t0+d(p0, a)
        t2 = t1+d(a, b)
        t3 = t2+d(b, p3)
        t = np.linspace(t1, t2, max(int(np.linalg.norm(b-a)/step*2), 3), endpoint=False)[:, None]
        A1 = (t1-t)/(t1-t0)*p0+(t-t0)/(t1-t0)*a
        A2 = (t2-t)/(t2-t1)*a+(t-t1)/(t2-t1)*b
        A3 = (t3-t)/(t3-t2)*b+(t-t2)/(t3-t2)*p3
        B1 = (t2-t)/(t2-t0)*A1+(t-t0)/(t2-t0)*A2
        B2 = (t3-t)/(t3-t1)*A2+(t-t1)/(t3-t1)*A3
        C = (t2-t)/(t2-t1)*B1+(t-t1)/(t2-t1)*B2
        u = (t-t1)/(t2-t1)
        out.append(C*(1-STIFF[0])+(a*(1-u)+b*u)*STIFF[0])
    return np.vstack(out+([] if closed else [X[-1:]]))


class Board:

    def __init__(s, tone=.8, seed=1):
        s.p = Paper(W*S, H*S, 0xFFFFFF, seed)
        s.p.im[:] = tone
        s.g = np.random.default_rng(seed)
        s.v = (1., 0., 0.)
    turn = None          # (angle, x, y): everything drawn leans about this point

    def at(s, Q):
        if s.turn:
            a, x, y = s.turn
            c, k = np.cos(a), np.sin(a)
            Q = (Q-(x, y))@np.array(((c, k), (-k, c)))+(x, y)
        return Q*s.v[0]+np.array(s.v[1:])

    def look(s, k, a, b):
        """The camera goes nearer: k times as large, and the point a comes to lie at b"""
        s.v = (k, b[0]-a[0]*k, b[1]-a[1]*k)

    def mask(s, P, closed=True, straight=False):
        Q = np.array([p[:2] for p in P], float) if straight else spline(P, closed)
        Q = s.at(Q)
        o = np.zeros((H*S, W*S), np.float32)
        Q = Q*S
        x0, y0 = np.maximum(np.floor(Q.min(0)).astype(int)-2, 0)
        x1, y1 = np.minimum(np.ceil(Q.max(0)).astype(int)+2, (W*S, H*S))
        if x1 <= x0 or y1 <= y0:
            return o
        im = Image.new('L', ((x1-x0)*3, (y1-y0)*3))
        ImageDraw.Draw(im).polygon([tuple(q) for q in (Q-(x0, y0))*3], fill=255)
        o[y0:y1, x0:x1] = np.asarray(im.resize((x1-x0, y1-y0), Image.BOX)).astype(np.float32)/255
        return o

    def fill(s, m, v):
        m = m[..., None]
        v = np.broadcast_to(np.array(v, np.float32), (3,))
        s.p.im[:] = s.p.im*(1-m)+v*m

    def pen(s, P, w=2.4, v=.05, press=(.35, 1, .8, .25), closed=False, shake=.35, clip=None):
        """A line of ink. w: its widest. press: how hard along the way"""
        w = w*s.v[0]
        Q = s.at(spline(P, closed))*S
        d = np.r_[0, np.cumsum(np.hypot(*np.diff(Q, axis=0).T))]
        n = max(int(d[-1]/2), 4)
        t = np.linspace(0, d[-1], n)
        Q = np.c_[np.interp(t, d, Q[:, 0]), np.interp(t, d, Q[:, 1])]
        g = s.g
        j = lambda a, k: gaussian_filter(g.normal(size=n), k, mode='nearest')*np.sqrt(k)*a
        Q = Q+np.c_[j(shake*S*.55, 16), j(shake*S*.55, 16)]
        r = np.interp(t/d[-1], np.linspace(0, 1, len(press)), press)*w*S/2*(1+np.clip(j(.14, 12), -.3, .3))
        r = np.maximum(r, .35)
        x0, y0 = np.floor(Q.min(0)-w*S-3).astype(int)
        x1, y1 = np.ceil(Q.max(0)+w*S+3).astype(int)
        x0, y0 = max(x0, 0), max(y0, 0)
        x1, y1 = min(x1, W*S), min(y1, H*S)
        if x1 <= x0 or y1 <= y0:
            return
        im = Image.new('L', ((x1-x0)*2, (y1-y0)*2))
        D = ImageDraw.Draw(im)
        for (x, y), q in zip(Q, r):
            D.ellipse([(x-x0-q)*2, (y-y0-q)*2, (x-x0+q)*2, (y-y0+q)*2], fill=255)
        m = np.asarray(im.resize((x1-x0, y1-y0), Image.BOX)).astype(np.float32)/255
        m = m if clip is None else m*clip[y0:y1, x0:x1]
        k = np.s_[y0:y1, x0:x1]
        s.p.im[k] = s.p.im[k]*(1-m[..., None])+np.float32(v)*m[..., None]

    def brush(s, P, w, v, clip=None, **k):
        c = np.clip(np.broadcast_to(np.array(v, float), (3,)), 0, 1).astype(np.float32)
        s.p.stroke(s.at(spline(P))*S, w*S*s.v[0], c, clip=clip, **{**dict(dry=.35, tooth=.25, streak=.06, pick=0, step=3, ragged=.5), **k})

    def save(s, name):
        im = Image.fromarray((np.clip(s.p.im, 0, 1)*255+.5).astype(np.uint8)).resize((W, H), Image.LANCZOS)
        im.save(name)
        return im
HAIR, COAT, TROU, SKIN, LIT, HAT, GLOVE, WRAP, BOOT = .035, .13, .08, .40, .60, .96, .26, .88, .07
WATER = (.22, .56, .78)
rot = lambda P, k, a, to: [(to[0]+(p[0]*np.cos(a)-p[1]*np.sin(a))*k, to[1]+(p[0]*np.sin(a)+p[1]*np.cos(a))*k)+tuple(p[2:]) for p in P]


def mass(b, P, v, way=0, n=14, w=10, spread=.05, hi=None, lo=None, torn=(), m=None):
    """One shape out of the brush: filled, with the hairs of the brush along `way` in it. hi, lo: lines of strokes that are lighter or darker. torn: pieces of its edge where the brush ran dry"""
    m = b.mask(P) if m is None else m
    b.fill(m, v)
    g = b.g
    y, x = np.nonzero(m > .5)
    if not len(y):
        return m
    x0, x1, y0, y1 = (q/S for q in (x.min(), x.max(), y.min(), y.max()))
    d = np.array((np.cos(np.radians(way)), np.sin(np.radians(way))))
    L = .32*max(x1-x0, y1-y0)
    save = b.v, b.turn, getattr(b, 'flip', False)
    b.v, b.turn, b.flip = (1., 0., 0.), None, False
    w0 = w
    w = w*save[0][0]
    for _ in range(n):
        c = np.array((g.uniform(x0, x1), g.uniform(y0, y1)))
        l = L*g.uniform(.5, 1.2)
        b.brush([tuple(c-d*l), tuple(c+np.array((-d[1], d[0]))*g.normal()*l*.08), tuple(c+d*l)], w*g.uniform(.5, 1.4), v+g.normal()*spread, clip=m,
                dry=1., tooth=.6, press=(.7, 1, .3), ragged=1.)
    b.v, b.turn, b.flip = save
    w = w0
    for Q, t, c in (hi or [])+(lo or []):
        b.brush(Q, t, c, clip=m, dry=.6, tooth=.4, press=(.6, 1, .35))
    for Q in torn:
        b.brush(Q, w*.8, v, dry=1., tooth=.6, press=(.6, 1, .2), ragged=1.2)
    return m


def crumbs(b, n, box, l=(8, 30), way=(-1, .06), v=(.18, .95), w=(1.5, 4.5)):
    g = b.g
    for k in range(n):
        x, y = g.uniform(box[0], box[1]), g.uniform(box[2], box[3])
        q = g.uniform(*l)
        b.brush([(x, y), (x+way[0]*q, y+way[1]*q+g.normal())], g.uniform(*w), v[k % len(v)], dry=.2)


def finger(b0, t, w, bend=.18):
    """From where it comes round the glass to its tip: a knuckle, a little narrower before the tip"""
    b0, t = np.array(b0, float), np.array(t, float)
    d = (t-b0)/np.linalg.norm(t-b0)
    n = np.array((-d[1], d[0]))
    L = np.linalg.norm(t-b0)
    q = lambda s, o: tuple(b0+d*s*L+n*o*w)
    return [q(.02,-.50), q(-.10,-.34)+(1,), q(-.15,0), q(-.08,.38)+(1,), q(.06,.52), q(.40,.48)+(1,), q(.70,.50), q(.95,.36), q(1.03,.06),
            q(1.0,-.24), q(.86,-.44), q(.55,-.45)+(1,), q(.28,-.52)], q


def put(b, f, x, y, k, flip=False, **a):
    """Draws one of them with its foot at x, y, k times as large"""
    v, b.v, b.flip, t, b.turn = b.v, (k, x, y), flip, b.turn, None
    old = STIFF[0]
    STIFF[0] = .25
    f(b, **a)
    STIFF[0] = old
    b.v, b.flip, b.turn = v, False, t


def down(b, P, n, v, way, l=(18, 42), w=(3, 7), lit=.18, out=.1, seed=1, mid=None):
    """Down, clotted with dust: short strokes that lie along `way` (a function of the place), and some stick out over the edge"""
    g = np.random.default_rng(seed)
    m = b.mask(P)
    A = np.array([p[:2] for p in P])
    x0, y0 = A.min(0)
    x1, y1 = A.max(0)
    V = spline(P, True)
    V2 = np.roll(V, -1, 0)
    I = lambda q: (((V[:, 1] > q[1]) != (V2[:, 1] > q[1])) & (q[0] < (V2[:, 0]-V[:, 0])*(q[1]-V[:, 1])/(V2[:, 1]-V[:, 1]+1e-9)+V[:, 0])).sum() % 2
    k = 0
    for _ in range(n*6):
        q = np.array((g.uniform(x0, x1), g.uniform(y0, y1)))
        if not I(q):
            continue
        d = np.array(way(*q), float)
        d /= np.hypot(*d)+1e-6
        d += g.normal(size=2)*.16
        L = g.uniform(*l)
        c = v+lit*(1-2*(q[1]-y0)/(y1-y0))+g.normal()*.07
        n_ = np.array((-d[1], d[0]))*L*.10*g.normal()
        b.pen([tuple(q-d*L*.5), tuple(q+n_), tuple(q+d*L*.5)], g.uniform(*w), float(np.clip(c, .05, .96)), (.5, 1, .12),
                clip=None if g.random() < out else m)
        k += 1
        if k >= n:
            break
    return m


def leaf(b, a, c, w, v, rib=.1):
    a, c = np.array(a, float), np.array(c, float)
    d = c-a
    n = np.array((-d[1], d[0]))/np.hypot(*d)
    q = lambda s, o: tuple(a+d*s+n*o*w)
    mass(b, [q(0, 0)+(1,), q(.3, .5), q(.65, .42), q(1, 0)+(1,), q(.7, -.30), q(.3, -.42)], v, 0, 2, 5, .03)
    b.pen([q(.02, 0), q(.5, .07), q(.95, 0)], w*.10, rib, (1, .8, .2))
LIGHT = np.array((-.55, -.83))
INK = .03


def ink(b, P, w=5., v=INK, closed=True, seed=1, over=7, thin=.16, holes=.5, side=1., clip=None):
    """The edge of a shape, one stroke from corner to corner"""
    g = np.random.default_rng(seed+int(abs(P[0][0]*7+P[0][1])))
    n = len(P)
    co = [i for i in range(n) if len(P[i]) > 2]
    A = np.array([p[:2] for p in P], float)
    area = np.sum(A[:, 0]*np.roll(A[:, 1], -1)-np.roll(A[:, 0], -1)*A[:, 1])
    s = np.sign(area) if closed else side
    if closed:
        co = co or [0]
        runs = [[P[(a+k) % n] for k in range(((co[(j+1) % len(co)]-a) % n or n)+1)] for j, a in enumerate(co)]
    else:
        co = sorted({0, n-1, *co})
        runs = [P[a:c+1] for a, c in zip(co, co[1:])]
    old = STIFF[0]
    STIFF[0] = min(old, .25)
    for R in runs:
        if len(R) < 2:
            continue
        Q = spline([tuple(p[:2]) for p in R])
        d = np.gradient(Q, axis=0)
        d /= np.hypot(*d.T)[:, None]+1e-6
        N = np.c_[d[:, 1], -d[:, 0]]*s
        lit = N@LIGHT
        pr = np.clip(.52-.62*lit, thin, 1.05)
        m = len(Q)
        t = np.linspace(0, 1, m)
        pr = pr*np.clip(np.minimum(t, 1-t)*9+.45, 0, 1)
        o = over*g.uniform(.3, 1.)
        Q = np.vstack([Q[0]-d[0]*o*.5, Q, Q[-1]+d[-1]*o])
        pr = np.r_[.1, pr, .06]
        if (lit > .45).mean() > .5 and m > 24 and g.random() < holes:
            a = int(m*g.uniform(.3, .55))
            z = a+max(int(m*g.uniform(.10, .22)), 4)
            parts = ((0, a), (z, len(Q)))
        else:
            parts = ((0, len(Q)),)
        for a, z in parts:
            if z-a > 3:
                k = max((z-a)//24, 1)
                b.pen([tuple(q) for q in Q[a:z:k]], w, v, pr[a:z:k], shake=.45, clip=clip)
    STIFF[0] = old


def form(b, P, v, way=0, n=12, w=12, spread=.05, line=5., miss=2.6, hi=None, lo=None, seed=1, lv=INK, **k):
    """A shape out of the brush whose grey does not quite meet its line"""
    g = np.random.default_rng(seed+int(abs(P[0][0]*3+P[0][1]*5)))
    o = g.normal(size=2)*miss*.5+LIGHT*-miss*.35
    Q = [(p[0]+o[0]+g.normal()*miss*.45, p[1]+o[1]+g.normal()*miss*.45)+tuple(p[2:]) for p in P]
    m = mass(b, Q, v, way, n, w, spread, hi, lo)
    ink(b, P, line, lv, seed=seed, **k)
    return m


def tube(b, P, W_, v, line=4., hi=LIT, dark=.14, miss=1.6, seed=1, lv=INK, tip=False, n=90):
    """A limb or a finger: a bent way with its thickness at every place, as one shape"""
    old = STIFF[0]
    STIFF[0] = 0.
    C = spline(P)
    L = np.r_[0, np.cumsum(np.hypot(*np.diff(C, axis=0).T))]
    t = np.linspace(0, L[-1], n)
    C = np.c_[np.interp(t, L, C[:, 0]), np.interp(t, L, C[:, 1])]
    C = np.c_[gaussian_filter(C[:, 0], 2, mode='nearest'), gaussian_filter(C[:, 1], 2, mode='nearest')]
    r = np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(W_)), W_)
    r = gaussian_filter(r, 2.5, mode='nearest')/2
    d = np.gradient(C, axis=0)
    d /= np.hypot(*d.T)[:, None]+1e-6
    N = np.c_[d[:, 1], -d[:, 0]]
    im = Image.new('L', (W*S, H*S))
    D = ImageDraw.Draw(im)
    K = b.v[0]*S
    g = np.random.default_rng(seed)
    o = g.normal(size=2)*miss*.4-LIGHT*miss*.3
    for q, x in zip(b.at(C+o)*S, r*K):
        D.ellipse([q[0]-x, q[1]-x, q[0]+x, q[1]+x], fill=255)
    m = gaussian_filter(np.asarray(im).astype(np.float32)/255, .6)
    b.fill(m, v)
    s = 1 if (N[n//2]@LIGHT) > 0 else -1
    sh = C-N*s*(r*.62)[:, None]
    li = C+N*s*(r*.52)[:, None]
    w = float(r.mean())
    J = lambda Q, a, z: [tuple(q) for q in Q[int(a*n):int(z*n)][::6]]
    b.brush(J(sh, .0, 1.), w*.75, v-dark, clip=m, dry=.5, tooth=.4, press=(.8, 1, .9, .5))
    hi and b.brush(J(li, .08, .9), w*.42, hi, clip=m, dry=.7, tooth=.5, press=(.3, 1, .8, .2))
    for e, k, sd in ((C+N*r[:, None], 1, 1.), (C-N*r[:, None], -1, -1.)):
        E = [tuple(q) for q in e[::6]]
        if k == -s and tip:
            E = E+[tuple(C[-1]+d[-1]*r[-1]*1.02)]
        ink(b, E, line, lv, closed=False, seed=seed+k, side=sd, over=4 if tip else 7, holes=.7)
    STIFF[0] = old
    return C, r, m
ARM = (1., 1.05, .94, .80, .70, .74, .86, .84, .70, .56, .47, .46)


def arm(b, sh, el, wr, w, v, **k):
    """Thick at the shoulder, narrow above the elbow, thick below it, narrow at the wrist"""
    sh, el, wr = (np.array(q, float) for q in (sh, el, wr))
    out = el-(sh+wr)/2
    out /= np.hypot(*out)+1e-6
    P = [sh, sh*.5+el*.5+out*w*.10, el*.9+sh*.1+out*w*.02, el*.9+wr*.1+out*w*.02, el*.55+wr*.45+out*w*.07, wr]
    r = tube(b, [tuple(p) for p in P], [q*w for q in ARM], v, **k)
    e = el-out*w*.16
    u = (wr-sh)/np.hypot(*(wr-sh))
    b.pen([tuple(e-u*w*.10), tuple(e-out*w*.10), tuple(e+u*w*.08-out*w*.02)], w*.05, INK, (.2, 1, .2))
    return r


def fing(b, R, P, w, v, line, seed, hi=LIT, nail=False):
    """A finger with two joints: a straight piece, a knuckle, a straight piece"""
    C, r, m = tube(b, R(P), [w*1.02, w, w*.90, w*1.0, w*.86, w*.78, w*.66], v, line, hi, .13, 1.0, seed, tip=True, n=54)
    d = C[-1]-C[-7]
    d /= np.hypot(*d)+1e-6
    n = np.array((-d[1], d[0]))
    tp = C[-1]+d*r[-1]*.92
    s = 1 if n@LIGHT < 0 else -1
    b.pen([tuple(C[-1]+n*s*r[-1]), tuple(C[-1]+(n*s*.7+d*.72)*r[-1]), tuple(tp), tuple(C[-1]+(-n*s*.7+d*.72)*r[-1])], line*.8, INK, (1, .9, .6, .2))
    return C
GR = np.random.default_rng


@contextmanager


def mirror(b):
    """Inside, left is right. x becomes W-x"""
    b.p.im[:] = b.p.im[:, ::-1].copy()
    yield
    b.p.im[:] = b.p.im[:, ::-1].copy()


def a3(*q):
    return np.array(q, float)


def blades(b, P, n, l, w, v, way, seed=1, spread=.10, curl=.35, dark=.30, rows=1., clip=None):
    """Long grass that hangs. P: a shape the roots lie in. The low ones first, so each row lies over the one below it. way(x, y): where a blade goes"""
    g = GR(seed)
    A = np.array([p[:2] for p in P], float)
    V = spline(P, True)
    V2 = np.roll(V, -1, 0)
    ins = lambda q: (((V[:, 1] > q[1]) != (V2[:, 1] > q[1])) & (q[0] < (V2[:, 0]-V[:, 0])*(q[1]-V[:, 1])/(V2[:, 1]-V[:, 1]+1e-9)+V[:, 0])).sum() % 2
    (x0, y0), (x1, y1) = A.min(0), A.max(0)
    R = []
    while len(R) < n:
        q = (g.uniform(x0, x1), g.uniform(y0, y1))
        if ins(q):
            R.append(q)
    old = STIFF[0]
    STIFF[0] = 0.
    for x, y in sorted(R, key=lambda q: -q[1]):
        t = (y-y0)/(y1-y0+1e-6)
        d = np.array(way(x, y), float)
        d /= np.hypot(*d)+1e-6
        d += g.normal(size=2)*spread
        L = l*g.uniform(.7, 1.2)
        s = np.array((-d[1], d[0]))*L*curl*.3*g.choice((-1, 1))*g.random()
        c = v-dark*t*g.uniform(.4, 1.1)-(.26 if g.random() < .22 else 0)+g.normal()*.05
        b.pen([(x, y), (x+d[0]*L*.45+s[0], y+d[1]*L*.45+s[1]), (x+d[0]*L, y+d[1]*L+L*.06)], w*g.uniform(.7, 1.3), float(np.clip(c, .05, .95)),
                (.7, 1, .7, .05), shake=.15, clip=clip)
    STIFF[0] = old


@contextmanager


def mirrorless(b):
    """Turns one part round its own place: x becomes 144-x"""
    f = b.at
    keep = type(b).at
    b.at = lambda Q, k=keep: k(b, np.asarray(Q, float)*(-1, 1)+(144, 0))
    yield
    del b.at


def glow(b, P, v=.80, much=.6, blur=50):
    b.fill(gaussian_filter(b.mask(P), blur)*much, v)


@contextmanager


def scaled(b, k, x=0, y=0):
    """Everything inside is k times as large and moved by x, y"""
    v = b.v
    b.v = (v[0]*k, v[1]+v[0]*x, v[2]+v[0]*y)
    yield
    b.v = v


def under(b, x, y, w, v=.12):
    b.brush([(x-w/2, y), (x, y+3), (x+w/2, y-1)], 13, v, dry=.45)
    b.brush([(x-w*.3, y+5), (x+w*.35, y+4)], 9, v, dry=.5)
