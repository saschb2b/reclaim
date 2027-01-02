"""python tools/paint/cut.py FOLDER NAMES: the whole deep from the side, as a cut through the land, in two versions. `page` lays them on one sheet.

a, b: the two cuts. a1..a3, b1..b3: what each shore is built of. If a large one is stopped, call it again and it goes on.
Everything is first laid out flat from the back to the front (`Scene`), then painted over from the broadest stroke to the smallest (`far.lay`), and then the small things are set on it, each with its share of the air.
"""
import copy
import os
import sys
import time

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter, zoom

from brush import Paper, curve, letters, noise, rgb, smooth
from far import lay
from hand import mixed

INK, RUST, MARK = 0x3A2D26, 0x8A4A2E, 0xC4571C


class Scene:
    def __init__(s, W, H, top, low, seed=1, light=(-.7, -.7)):
        s.W, s.H, s.r, s.L = W, H, np.random.default_rng(seed), light; s.y, s.x = np.mgrid[0:H, 0:W].astype(np.float32); t = (s.y/H)[..., None]; s.C = (rgb(top)*(1-t)+rgb(low)*t).astype(np.float32); s.F = np.zeros((H, W, 2), np.float32); s.F[..., 0] = 1
    def n(s, size, tall=1.):
        """Spots, 0 to 1. tall: how much higher than wide"""
        q = np.zeros((s.H, s.W), np.float32)
        for k, w in ((1, 1.), (.5, .5), (.25, .25)): a = max(size*k, 1.5); m = s.r.random((int(s.H/(a*tall))+3, int(s.W/a)+3)).astype(np.float32); q += w*np.asarray(Image.fromarray(m).resize((s.W, s.H), Image.BICUBIC, box=(.5, .5, .5+s.W/a, .5+min(s.H/(a*tall), m.shape[0]-1))))
        return np.clip((q/1.75-.5)*1.5+.5, 0, 1)
    def part(s, m, more=12):
        """Only the piece of the picture in which m lies. Whoever paints in it paints in the whole"""
        a, b = np.nonzero(m.max(1) > .004)[0], np.nonzero(m.max(0) > .004)[0]
        if not len(a): return None
        k = np.s_[max(a[0]-more, 0):a[-1]+more, max(b[0]-more, 0):b[-1]+more]; return s.crop(k), k
    def crop(s, k): q = Scene.__new__(Scene); q.r, q.L, q.x, q.y, q.C, q.F = s.r, s.L, s.x[k], s.y[k], s.C[k], s.F[k]; q.H, q.W = q.x.shape; return q
    def poly(s, pts, rough=4., step=14):
        """A shape with a broken edge"""
        q = []; g = s.r
        for a, b in zip(pts, list(pts[1:])+[pts[0]]):
            a, b = np.array(a[:2], float), np.array(b[:2], float); m = max(int(np.hypot(*(b-a))/step), 1); q += [tuple(a+(b-a)*k/m+(g.normal(size=2)*rough if 0 < k else 0)) for k in range(m)]
        im = Image.new('L', (s.W, s.H)); ImageDraw.Draw(im).polygon(q, fill=255); return np.asarray(im).astype(np.float32)/255
    def set(s, m, c, way=None):
        m = np.asarray(m, np.float32); s.C[:] = s.C*(1-m[..., None])+(rgb(c) if isinstance(c, int) else c)*m[..., None]
        if way is not None: s.F[m > .5] = way if np.ndim(way) == 1 else way[m > .5]
    def rock(s, m, c, size=46, tall=3., deep=1., air=0., into=0xDCE3E2, beds=0, way=(.12, 1), lip=7):
        """A wall: broken from top to bottom, lit from one side. beds: how high its layers are"""
        m = np.asarray(m, np.float32); q = s.part(m)
        if q is None: return
        s, k = q; m = m[k]; air = air[k] if np.ndim(air) else air; into, c = (a[k] if np.ndim(a) == 3 and a.shape[0] > 1 else a for a in (into, c)); h = 1-np.abs(2*s.n(size, tall)-1)*1.6+.6*s.n(size*.35, tall*.7); gy, gx = np.gradient(gaussian_filter(h, 1.2)); t = np.clip(.52-np.tanh((gx*s.L[0]+gy*s.L[1])*size*.16*deep)*.42+.16*(s.n(size*3, 1.5)-.5), 0, 1)
        if beds: k = np.sin((s.y+14*np.sin(s.x*.006)+5*np.sin(s.x*.023))/beds*6.28+4*s.n(160)); t = np.clip(t+.14*k, 0, 1); way = (1, .05)
        u = np.clip(m-np.roll(m, lip, 0), 0, 1); u[:lip] = 0; t = np.clip(t+.35*gaussian_filter(u, 1.5), 0, 1)[..., None]; c = rgb(c) if isinstance(c, int) else c; col = c*((.50, .54, .66)+t*((1.16, 1.11, 1.0)-np.array((.50, .54, .66)))); a = air if np.ndim(air) else np.full((s.H, s.W), air, np.float32); s.set(m, col*(1-a[..., None])+(rgb(into) if isinstance(into, int) else into)*a[..., None], way)
    def earth(s, m, c=(0x7D5B49, 0x6B4C40, 0x8C6A54, 0x5E443B, 0x775A4C), bed=34, tilt=.0):
        """The land itself, cut open: its beds, and stones in them"""
        q = np.array([rgb(k) for k in c]); i = ((s.y+tilt*s.x+16*np.sin(s.x*.005+1)+7*np.sin(s.x*.017)+30*s.n(220))/bed).astype(int) % 19; o = s.r.integers(len(q), size=19); col = q[o[i]]*(.9+.22*s.n(26)[..., None]); s.set(m, col, (1, .04)); e = np.clip(gaussian_filter(m, 9), 0, 1); s.set(m*np.clip((.86-e)*2.4, 0, .5), 0xA98468)
    def cloud(s, x, y, w, h, c=0xF1F0EA, shade=0xB7C2CE, n=26, much=.96, flat=True, where=None):
        """flat: with a level foot, as from the side. where: only there. Gives how much of it lies on each point"""
        all_ = np.zeros((s.H, s.W), np.float32); q = s.part((np.abs(s.x-x) < w*1.7+h) & (np.abs(s.y-y) < h*1.7))
        if q is None: return all_
        s, part = q; z = np.zeros((s.H, s.W), np.float32); g = s.r
        for _ in range(n):
            a = g.normal()*.42; R = h*g.uniform(.3, .62)*(1-.6*min(abs(a), 1)); X, Y = x+a*w, y-R*.45+g.normal()*h*.10; i0, i1, j0, j1 = [int(np.clip(k, 0, e)) for k, e in ((Y-R-s.y[0, 0], s.H), (Y+R-s.y[0, 0], s.H), (X-R*1.5-s.x[0, 0], s.W), (X+R*1.5-s.x[0, 0], s.W))]
            if i1 > i0 and j1 > j0: d = R*R-((s.x[i0:i1, j0:j1]-X)/1.4)**2-(s.y[i0:i1, j0:j1]-Y)**2; z[i0:i1, j0:j1] = np.maximum(z[i0:i1, j0:j1], np.sqrt(np.maximum(d, 0)))
        z += (s.n(max(h*.3, 9))-.5)*h*.12*(z > 0); gy, gx = np.gradient(gaussian_filter(z, 1.6)); t = np.clip(.62-(gx*s.L[0]+gy*s.L[1])*.42, 0, 1)*np.clip(1.25-(s.y-(y-h*.5))/h*.8, .2, 1); a = smooth(.02, .2, z/h)*much*(np.clip((y+h*.34-s.y)/(h*.3), 0, 1) if flat else 1)*(1 if where is None else where[part]); s.set(a, rgb(shade)*(1-t[..., None])+rgb(c)*t[..., None], (1, .1)); all_[part] = a; return all_
    def veil(s, m, c, much=1.): s.set(np.clip(np.asarray(m, np.float32)*much, 0, 1), c)
    def beam(s, a, b, wa, wb, c=0xFFF2C4, much=.34):
        """Sun that falls from a to b"""
        a, b = np.array(a, float), np.array(b, float); d = b-a; l = np.hypot(*d); d /= l; t = ((s.x-a[0])*d[0]+(s.y-a[1])*d[1])/l; q = np.abs((s.x-a[0])*-d[1]+(s.y-a[1])*d[0]); w = wa+(wb-wa)*t; s.veil(smooth(1.1, .8, q/np.maximum(w, 1))*(t > 0)*np.clip((1.02-t)*30, 0, 1)*(.7+.5*s.n(60, 5))*(1-.35*t), c, much)
    def paint(s, path, tone=0xB9A78E, seed=5, sizes=((74, 10, .5), (26, 4, .5), (9, 1.8, .5)), miss=(.06, .045)):
        """Gives the painted ground. A large one goes piece by piece, and each piece is kept, so it can go on where it was stopped"""
        keep = path+'.npz'; p = Paper(s.W, s.H, tone, seed); big = s.W > 1200; done = 0; t0 = time.time(); C = np.clip(s.C, 0, 1); n = 8 if big else 1; ws = s.W//4 if big else s.W; hs = s.H//2 if big else s.H; g = np.random.default_rng(seed); wx, wy = (gaussian_filter(g.normal(size=q), 9)*40 for q in (s.H, s.W)); X, Y = np.clip((s.x+wx[:, None])//ws, 0, n//2-1 if big else 0), np.clip((s.y+wy[None])//hs, 0, 1 if big else 0)
        if os.path.exists(keep): q = np.load(keep); p.im, done = q['im'], int(q['done'])
        for k in range(done, n):
            m = (Y*4+X == k) if big else np.ones((s.H, s.W), bool); a, b = np.nonzero(m.any(1))[0], np.nonzero(m.any(0))[0]; c = np.s_[max(a[0]-50, 0):a[-1]+50, max(b[0]-50, 0):b[-1]+50]; q = copy.copy(p); q.im, q.grain, q.marks = p.im[c], p.grain[c], 0; q.h, q.w = q.grain.shape; lay(q, C[c], s.F[c], m[c], sizes=sizes, miss=miss, jitter=.035); p.marks += q.marks
            if big: print('piece', k+1, 'of', n, round(time.time()-t0), 's', flush=True); np.savez(keep, im=p.im, done=k+1)
        s.p = p; return p

    # small things, painted on top. a: how much air lies before them, s.air its colour
    air = 0xDCE3E2
    def t(s, c, a): return mixed(c, s.air, a)
    def line(s, pts, w, c, a=0., **k): s.p.stroke(pts, max(w, 1), s.t(c, a), **{**dict(dry=.1, tooth=.1, step=2, pick=0), **k})
    def tree(s, x, y, h, c=0x8B8656, a=0., bare=False):
        g = s.r; s.line([(x, y), (x+g.normal()*h*.05, y-h*.6)], h*.11, 0x5E473A, a)
        if bare: [s.line([(x, y-h*q), (x+k*h*.3, y-h*(q+.35))], h*.06, 0x5E473A, a) for q, k in ((.35, -1), (.45, 1), (.55, -.3))]
        else: [s.line([(x+u*h-h*q, y-v*h), (x+u*h+h*q, y-v*h-h*.05)], h*w, mixed(c, k, .35), a) for u, v, q, w, k in ((0, .62, .22, .42, 0x40442E), (-.06, .78, .16, .34, c), (-.1, .9, .08, .2, 0xF0E2A0))]
    def hut(s, x, y, w, a=0., roof=0x9A6A4C, wall=0xD2B68F):
        """Low and wide, its roof deep over the wall, as on the heath"""
        h = w*.26; s.line([(x-w*.42, y-h*.5), (x+w*.42, y-h*.5)], h, wall, a, press=(1, 1, 1)); s.line([(x-w*.05, y-h*.1), (x-w*.05, y-h*.72)], w*.1, 0x4A382F, a, press=(1, 1, 1)); w > 40 and s.line([(x+w*.25, y-h*.3), (x+w*.25, y-h*.62)], w*.06, 0x6B5346, a, press=(1, 1, 1))
        for k in range(4 if w > 16 else 2): f = k/(3 if w > 16 else 1); s.line([(x-w*(.58-.22*f), y-h*(1+.95*f)), (x+w*(.58-.22*f), y-h*(1+.95*f))], h*.5, mixed(roof, 0xF0CFA0, .28*f), a, press=(1, 1, 1))
    def her(s, x, y, h):
        """Taper, for the size: her wide orange hat with the white feather, and her green coat"""
        s.line([(x-h*.10, y-h*.04), (x-h*.08, y-h*.3)], h*.13, 0x3A2E3A); s.line([(x+h*.10, y-h*.02), (x+h*.08, y-h*.3)], h*.13, 0x3A2E3A); s.line([(x, y-h*.24), (x, y-h*.58)], h*.36, 0x2C8273, press=(1, 1, .8)); s.line([(x-h*.17, y-h*.54), (x-h*.27, y-h*.28)], h*.10, 0x2C3358); s.line([(x-h*.13, y-h*.70), (x+h*.13, y-h*.70)], h*.26, 0x8A4A2A); s.line([(x-h*.40, y-h*.80), (x+h*.40, y-h*.84)], h*.20, 0xEE7A26); s.line([(x-h*.14, y-h*.94), (x+h*.16, y-h*.96)], h*.20, 0xF79646); s.line([(x+h*.02, y-h*.98), (x-h*.18, y-h*1.10)], h*.12, 0xFFF6E4)
    def hull(s, x, y, l, ang=0., c=0x8E6C50, a=0., deep=.24, under=False, rim=True):
        """A boat from the side"""
        g = s.r; q = np.radians(ang); R = np.array([[np.cos(q), -np.sin(q)], [np.sin(q), np.cos(q)]]); f = lambda u, v: np.array([x, y])+R@np.array([u*l, v*l]); n = 5 if l > 50 else 3
        for k in range(n): w = k/(n-1); e = .5-.20*w**1.7; s.line([f(-e, deep*(w*.92)-.05*(1-w)), f(-e*.5, deep*w), f(e*.5, deep*w), f(e, deep*(w*.92)-.05*(1-w))], deep*l/n*1.45, mixed(mixed(c, 0xF2D7AE, .30*(1-w)), 0x3B2F38, .42*w+.05*g.random()), a, press=(.55, 1, 1, .55))
        rim and s.line([f(-.53, -.10), f(-.25, -.02), f(.25, -.02), f(.53, -.10)], max(l*.035, 1.2), mixed(c, 0xFFE8C0, .5), a, press=(.8, 1, .8))
        if l > 70: [s.line([f(-.4+.1*k, deep*.1), f(-.34+.08*k, deep*.8)], 1.3, 0x4B392F, min(a+.2, 1)) for k in range(1, 8)]
    def net(s, a, b, sag, c=0xC9B48A, w=1.2, many=9, tall=26, air=0.):
        """Hangs between two points"""
        t = np.linspace(0, 1, 15)[:, None]; q = np.array(a)*(1-t)+np.array(b)*t; q[:, 1] += sag*4*(t*(1-t))[:, 0]
        for k in range(4): s.line(q+(0, k*tall/3), w*(1.6 if k in (0, 3) else 1), c, air)
        for k in range(many): i = k/(many-1)*13.9; j = int(i); f = i-j; o = q[j]*(1-f)+q[j+1]*f; s.line([o, o+(tall*.1, tall)], w, c, air)
        return q
    def dots(s, pts, w=3.6, c=0xE0793C):
        q = curve(pts, 4.)[:, :2]
        for j in range(0, len(q)-4, 7): s.p.ink(q[j:j+5], w, c, press=(1, 1, 1))
    def say(s, x, y, t, size):
        m = np.zeros((s.H, s.W), np.float32); w = letters(size, True).getlength(t); m[int(y-size*.5):int(y+size*.55), int(x-8):int(x+w+8)] = .8; m = gaussian_filter(m, 7)[..., None]; s.p.im = (s.p.im*(1-m)+rgb(0xF2E7CF)*m).astype(np.float32); s.p.words(x, y, t, size, INK, True)


def under(s, f): return (s.y > f).astype(np.float32)


def outline(s, pts, w=3.4, c=INK, seed=3):
    """The line along which the land is cut: a pen that is lost now and then"""
    g = np.random.default_rng(seed); q = curve(pts, 5.)[:, :2]; q = q+np.c_[gaussian_filter(g.normal(size=len(q)), 2), gaussian_filter(g.normal(size=len(q)), 2)]*5; j = 0
    while j < len(q)-3: m = int(g.integers(20, 60)); s.p.ink(q[j:j+m], w, c, press=(.7, 1, .7)) if len(q[j:j+m]) > 2 else None; j += m+int(g.integers(0, 2))


def heath(s, xs, y, n, tall, seed=2, a=0.):
    g = np.random.default_rng(seed)
    for x in np.sort(g.uniform(xs[0], xs[1], n)): s.tree(x, y(x)+2, tall*g.uniform(.6, 1.25), (0xA39A60, 0xB0935A, 0x8B7A58)[g.integers(3)], a, bare=g.random() < .45)


def ring(s, Y, A, mid, wide, c, air, into, band=16, top=0xB9A77C, size=40, ragged=7):
    """A shore on the far side of the hole: a narrow strip of ground that bends away, and the wall below it"""
    u = np.clip((s.x-mid)/wide, -1, 1); f = Y-A*np.sqrt(1-u*u)+ragged*2*(s.n(70)[0]-.5)*2+ragged*(s.n(16)[1]-.5); s.rock(under(s, f), c, size, 3.4, .8, air, into); m = under(s, f-band*(.5+.5*np.sqrt(1-u*u)))*(1-under(s, f)); k = air if not np.ndim(air) else air[..., None]; s.set(m, mixed(top, 0xFFFFFF, .05)*(1-k)+rgb(into)*k, (1, .05)); return f[0]


def fall(s, x, y, l, w, a=.2, c=0xFBFBF6):
    """Water or dust that falls and never lands: broad and white above, nothing below"""
    for k in range(9): f = k/9; s.p.stroke([(x+s.r.normal()*w*.2, y+l*f), (x+s.r.normal()*w*.25, y+l*(f+.2))], w*(1+1.2*f), c, load=(1-a)*(1-f)**1.3, dry=.1, tooth=.3, step=3, pick=0)


def bed(s, roof, x, y, w, a_, sag, lean=0.):
    """One meadow: a net slung from two points, moss all over it, and its ropes run up to the rock"""
    g = s.r; w_ = s.W; e = .17; rim = lambda t: np.array([x+np.cos(t)*w*.5, y+np.sin(t)*w*e*.5-abs(np.cos(t))**2*sag*.55+np.cos(t)*lean*w]); n = max(int(w/13), 7)
    hooks = [(x+k*w, max(roof[int(np.clip(x+k*w, 0, w_-1))]-4, -6)) for k in (-.30, .04, .34)]
    for t in np.linspace(np.pi+.25, 2*np.pi-.25, n): q = rim(t); h = hooks[int(np.argmin([abs(q[0]-k[0]) for k in hooks]))]; s.line([h, (h[0]*.35+q[0]*.65, h[1]*.45+q[1]*.55), q], 1.1, 0x9A8A6A, min(a_+.15, 1))
    for k in range(8): f = k/7; c = mixed(0x4B3E2E, 0x6E8447, max(0, 1-f*1.7)) if k else 0x6A9048; wd = w*(1-f**2*.62); s.line([(x-wd*.5, y-sag*.5*(1-f)**2+sag*.85*f-lean*wd), (x-wd*.25, y+sag*(.12+.82*f)), (x+wd*.25, y+sag*(.12+.82*f)), (x+wd*.5, y-sag*.5*(1-f)**2+sag*.85*f+lean*wd)], max(sag*.26, 3), c, a_, press=(.5, 1, 1, .5), tooth=.25)
    for k, c in ((0, 0x77984C), (1, 0x93B25A), (2, 0xB3C870)): s.line([rim(np.pi-.1)+(w*.04*k, 2), (x-w*.2, y+sag*.10-k*w*.016), (x+w*.2, y+sag*.10-k*w*.016), rim(.1)+(-w*.04*k, 2)], w*e*(.8-.26*k), c, a_, press=(.3, 1, 1, .3), tooth=.3)
    for k in np.linspace(-.42, .42, n): s.line([(x+k*w, y+sag*(.30-1.3*k*k)), (x+k*w*.9, y+sag*(.95-1.6*k*k))], 1.1, 0xCDBB8C, a_)
    for f in (.45, .75): s.line([(x-w*.46*(1.1-f*.5), y-sag*.05), (x, y+sag*(.2+.78*f)), (x+w*.46*(1.1-f*.5), y-sag*.05)], 1.1, 0xCDBB8C, a_)
    for t in np.linspace(.2, np.pi-.2, max(n//2, 4)): q = rim(t); h = hooks[int(np.argmin([abs(q[0]-k[0]) for k in hooks]))]; s.line([h, (h[0]*.35+q[0]*.65, h[1]*.45+q[1]*.55), q], 1.5, 0xE6D6AA, a_)
    for _ in range(int(w*.5)): k = g.uniform(-.46, .46); s.line([(x+k*w, y-k*k*sag*1.6+g.uniform(-.05, .09)*w*e*4), (x+k*w+g.normal()*2, y-k*k*sag*1.6-g.uniform(3, 10)*w/200)], max(1.5*w/220, 1), (0x6F9646, 0x9FB95C, 0xC3D07C)[g.integers(3)], a_)
    for _ in range(max(int(w/32), 2)): k = g.uniform(-.4, .4); s.tree(x+k*w, y-k*k*sag*1.6, g.uniform(.07, .12)*w+5, 0x72924A, a_)
    for _ in range(int(w/12)): k = g.uniform(-.35, .35); z = g.uniform(5, 30+w*.16); s.line([(x+k*w, y+sag*.9+z), (x+k*w, y+sag*.9+z+5)], 1.3, 0xF4FBFB, a_*.5)


LIME = (0xFFFEF8, 0xE9E3D4, 0xC2BBA6)


def lime(age): return mixed(LIME[0], LIME[1], age*2) if age < .5 else mixed(LIME[1], LIME[2], age*2-1)


class Bowl:
    """One basin of lime. It is one thing, with a shape and a rim of its own, and an age: 0 is thin and very white, 1 is thick and grown over"""
    def __init__(b, x, y, w, age, g, flat=.27): b.x, b.y, b.w, b.age, b.flat = x, y, w, age, flat; b.q = [(n, g.uniform(.02, k), g.uniform(0, 6.3)) for n, k in ((2, .11), (3, .08), (5, .025))]; b.rim = .07+.25*age; b.h = w*(.85+.25*age)*g.uniform(.9, 1.2)
    def out(b, t): return 1+sum(a*np.sin(n*t+f) for n, a, f in b.q)
    def on(b, t, k=1.): q = b.out(t)*k*b.w; return np.array([b.x+np.cos(t)*q, b.y+np.sin(t)*q*b.flat])
    def lay(b, s, air=0., into=0xB6C8CC, sun=1.):
        x, y, w = b.x, b.y, b.w; k = np.s_[max(int(y-w*.5), 0):max(int(y+b.h+w*.6), 0), max(int(x-w*1.7), 0):max(int(x+w*1.7), 0)]; X, Y = s.x[k], s.y[k]
        if not X.size or min(X.shape) < 4: return
        e = lambda dy: np.hypot((X-x)/w, (Y-y-dy)/(w*b.flat))/b.out(np.arctan2((Y-y-dy)/b.flat, X-x)); m = np.zeros(X.shape, bool)
        for t in np.linspace(0, 1, 26): m |= e(b.h*t) < 1-(.11-.05*b.age)*np.sin(min(t*2.2, 1)*np.pi)+(.24+.16*b.age)*t**1.5+.02*np.sin(t*19+b.x)        # it has run down its own side and spread out
        q = s.crop(k); c = lime(b.age); q.rock(m.astype(np.float32), mixed(mixed(c, 0xFFFFFF, .3*(1-b.age)), 0x76858C, .16*b.age), max(w*.10, 4), 5, .9, np.clip(air+.62*np.clip((Y-y)/b.h-.12, 0, 1)**1.3*(1-air), 0, 1), into, lip=2); d = e(0); f = lambda c_: mixed(c_, into, air)
        q.set((d < 1).astype(np.float32), f(mixed(c, 0xFFFFFF, .25)), (1, 0)); inner = 1-b.rim*1.25
        if b.age > .45: [q.set(((np.abs(d-j+.012*np.sin(9*np.arctan2(Y-y, X-x)+j*30)) < .010)).astype(np.float32), f(mixed(c, 0x7E8478, .30)), (1, 0)) for j in np.linspace(inner+.08, .93, 1+int(2.4*b.age))]
        q.set((d < inner).astype(np.float32), f(mixed(c, 0x56666E, .45)), (1, 0)); q.set((e(w*.03) < inner-.02).astype(np.float32), f(mixed(0xA9DAD4, 0x4F7F7C, b.age)), (1, 0))
    def grow(b, s, air=0., later=()):
        """What lives on an old one, and the light on the water. `later` are the basins in front: nothing is drawn across them"""
        g = s.r; free = lambda p: not any(c.hides(*p) for c in later)
        if b.age > .55:
            much = g.uniform(0, 6.3, 3)
            for t in much[g.integers(3, size=int(b.w*.8*b.age)+4)]+g.normal(size=int(b.w*.8*b.age)+4)*.42: p = b.on(t, g.uniform(1-b.rim, 1.04)); z = b.w*g.uniform(.03, .08); free(p) and s.line([p-(z, 0), p+(z, 0)], z*1.1, (0x6E8F48, 0x8FAE58, 0x557440)[g.integers(3)], air); g.random() < .5 and free(p) and s.line([p, p+(g.normal()*z*.4, -z*g.uniform(1.2, 2.6))], max(z*.22, 1), (0x8FAE58, 0xB3C870)[g.integers(2)], air)
            for t in [t for t in much[g.integers(3, size=int(b.w*.3))]+g.normal(size=int(b.w*.3))*.45 if .15 < t % 6.283 < 3.0]: p = b.on(t, 1.); h = b.h*g.uniform(.15, .5); free(p+(0, h)) and s.line([p, p+(0, h)], max(b.w*.035, 1), 0x6E8F48, air, press=(1, .7, .2))
        for _ in range(int(3+b.w*.03)): p = b.on(g.uniform(0, 6.3), g.uniform(0, .45)); free(p) and s.line([p, p+(b.w*g.uniform(.06, .18), 0)], max(b.w*.012, 1), 0xF6FFFC, air)
    def hides(b, x, y):
        """Whether the basin or its foot stands in front of this point"""
        u = (x-b.x)/(b.w*1.12); return abs(u) < 1 and y > b.y-b.w*b.flat*np.sqrt(1-u*u)-2
    def fall(b, s, later, air=0., keep=lambda x, y: False):
        """It runs over where its front rim is seen, and falls straight into the first basin below that place. `later` are the ones in front"""
        g = s.r; ways = []
        for t in np.linspace(.5, 2.64, 15):
            x, y = b.on(t, 1.02)
            if keep(x, y) or any(c.hides(x, y) for c in later): continue
            for c in later:
                u = (x-c.x)/(c.w*(1-c.rim)*.95); e = c.y-c.w*c.flat*.55*np.sqrt(max(1-u*u, 0))
                if abs(u) < .8 and e > y+5 and not any(o.hides(x, q) for o in later if o is not c for q in np.linspace(y, e, 9)) and not keep(x, e): ways.append((e-y+abs(t-1.57)*b.w*.3, x, y, e, t))
        if not ways: return
        _, x, y, e, t = min(ways); w = max(b.w*.07, 1.5); p = b.on(t, .9); n = max(int(w*.5), 1)
        s.line([p, (x, y), (x+w*.2, y*.6+e*.4), (x, e)], w, 0xD3E8E8, air, load=.9, press=(.6, .9, 1.35)); [s.line([(x+g.uniform(-.35, .35)*w, y+(e-y)*g.uniform(0, .4)), (x+g.uniform(-.5, .5)*w, y+(e-y)*g.uniform(.6, 1))], w*.28, 0xFFFFFF, air) for _ in range(n+1)]
        for k in (1, 1.7, 2.5): s.line([(x-w*k, e+k), (x, e+k*1.9), (x+w*k, e+k)], 1.3+.5*(k < 1.5), 0xF6FFFC, air)
    def spill(b, s, to, air=0.):
        """It runs over, into the one below it"""
        g = s.r; d = np.array([to.x-b.x, (to.y-b.y)/b.flat]); t = float(np.arctan2(max(d[1], abs(d[0])*.5), d[0])); p = b.on(t, .93); q = b.on(t, 1.01); e = np.array([q[0]*.75+np.clip(q[0], to.x-to.w*.6, to.x+to.w*.6)*.25, max(to.y+to.w*to.flat*.1-to.w*.10, q[1]+4)]); w = max(b.w*.10, 1.6)
        s.line([p, q, (q*.5+e*.5)+(0, -2), e], w, 0xD6ECEC, air, load=.9, press=(.7, 1, 1.1)); s.line([p, q, e], w*.35, 0xFFFFFF, air); [s.line([e+(-w*k, 2+k), e+(w*k, 2+k)], 1.3, 0xF6FFFC, air) for k in (1, 1.9)]


def drip(s, x, y0, y1, w=1.4, a=0., much=1.):
    """Drops that fall one after the other, and the ring where they land"""
    g = s.r; y = y0+g.uniform(0, 14)
    while y < y1-3: l = g.uniform(5, 11); g.random() < much and s.line([(x, y), (x, min(y+l, y1))], w, 0xFAFFFF, a); y += l+g.uniform(7, 16)
    s.line([(x-4*w, y1), (x+4*w, y1)], max(w*.8, 1), 0xFFFFFF, a)


# ---- the first version: open to the sky, and every shore is held from another side

def a(path):
    W, H = 2100, 1560; s = Scene(W, H, 0xA9C4D2, 0xF0E6CF, 3, (.8, -.55)); top = lambda x: 306-14*np.sin(x*.0061+.6)-7*np.sin(x*.021)+np.clip((x-640)/60, 0, 1)*-3
    for x, y, w, h in ((1120, 196, 420, 62), (1800, 150, 380, 74), (330, 176, 460, 56)): s.cloud(x, y, w, h, 0xFAF5E8, 0xC2CFD8)
    deep = smooth(300, 1500, s.y); mist = (rgb(0xD3DEE0)[None, None]*(1-deep[..., None])+rgb(0x56687C)*deep[..., None]); s.air = 0xD3DEE0
    far = [(326, 26, 1330, 900, 0xA98C74, .62, 0xD3DEE0, 12), (500, 40, 1310, 760, 0x9C7E68, .52, 0xCBD8DC, 20), (716, 56, 1290, 680, 0x87766C, .48, 0xB9CAD2, 24), (960, 60, 1270, 620, 0x6F6C72, .5, 0x8FA4B4, 26)]; f = [ring(s, *q[:5], q[5], q[6], q[7], ragged=13) for q in far]
    dark = smooth(1060, 1500, s.y)*.94; s.veil(dark, 0x3A4759); s.veil(smooth(330, 900, s.y)*(1-smooth(900, 1300, s.y))*.22, 0xDCE6E8)
    hid = np.zeros((H, W), np.float32)
    for x, y, w, h in ((1480, 610, 360, 74), (1130, 690, 300, 60), (1640, 846, 420, 96), (1250, 905, 460, 100), (1010, 1000, 260, 60), (1560, 1010, 340, 70)): hid = np.maximum(hid, s.cloud(x, y, w, h, 0xF4F3EC, 0xA9B8C6))
    # the third: pillars that stand on their own foot, far below
    g = np.random.default_rng(4); pil = []; lit = lambda x, y: np.exp(-((x-1236)/140)**4-((y-1236)/74)**4)
    for z, n in ((.34, 26), (.5, 19), (.72, 14), (1., 9)):
        for k in range(n): x = 650+(k+.5)*1250/n+g.normal()*240/n; pil.append((x, 1100+190*z+g.normal()*34*z-(g.random() < .2)*80*z, g.uniform(44, 74)*z, z))
    for x, y, w, z in pil:
        on = float(lit(x, y)); e = g.uniform(.32, .46, 4); m = s.poly([(x-w*.5, y), (x, y-w*.04), (x+w*.5, y), (x+w*e[0], y+w*1.1), (x+w*e[1], y+w*3), (x+w*.5, H+20), (x-w*.5, H+20), (x-w*e[2], y+w*2.6), (x-w*e[3], y+w)], 2.4*z, 12); s.rock(m, mixed(0x8E8880, 0xE2C68C, on), 20*z, 3, 1.1, np.clip(.52*(1-z)+np.clip((s.y-y)/(150+190*z), 0, 1)*.93, 0, .96), 0x3F4D60, beds=24*z, lip=4); q = s.poly([(x-w*.53, y+w*.03), (x-w*.3, y-w*.12), (x+w*.25, y-w*.13), (x+w*.53, y), (x+w*.3, y+w*.11), (x-w*.25, y+w*.12)], 1.2*z, 9); s.set(q, mixed(mixed(0xA59C88, 0xA9C064, on), 0x3F4D60, .5*(1-z)), (1, 0))
    s.beam((1690, -60), (1236, 1236), 60, 130, 0xFFF0BC, .42)
    # the land, cut open
    L = [(-20, 300)]+[(x, top(x)) for x in range(0, 700, 40)]+[(704, 306), (716, 380), (700, 470), (716, 606), (850, 612), (866, 640), (846, 680), (700, 694), (560, 716), (420, 770), (388, 860), (396, 960), (440, 1010), (560, 1052), (700, 1086), (830, 1128), (892, 1150), (900, 1176), (820, 1206), (690, 1226), (600, 1290), (560, 1400), (540, H+20), (-20, H+20)]
    R = [(1960, 296), (1930, 400), (1950, 520), (1900, 610), (1930, 760), (1990, 900), (1960, 1060), (1880, 1180), (1900, 1330), (1840, H+20), (W+20, H+20), (W+20, 292)]
    cave = s.poly([(560, 690), (900, 640), (760, 1120), (480, 1090), (370, 980), (370, 760)], 5); s.rock(cave*(s.x < 760-(s.y-680)*.1+60*(s.n(50)-.5)), 0x50655F, 34, 2.4, 1., np.clip((s.x-470)/420, 0, .8), 0x93A7B0)
    s.earth(s.poly(L, 4)); s.earth(s.poly(R, 5)); s.veil(smooth(1100, 1560, s.y)*np.maximum(s.poly(L, 0), s.poly(R, 0))*.55, 0x3A3540)
    s.cloud(700, 1000, 190, 56, 0xD3DEDD, 0x9FB2B6, much=.6); g = np.random.default_rng(21); floor = lambda x: np.interp(x, (440, 560, 700, 830, 892), (1010, 1052, 1086, 1128, 1150)); bowls = sorted([Bowl(x, floor(x)-up+g.normal()*3, w*g.uniform(.85, 1.15), (.9, .1, .5, 0, .75, .25)[k % 6], g) for k, (x, up, w) in enumerate([(446+i*56, 44, 21) for i in range(7)]+[(452+i*79, 12, 37) for i in range(6)])], key=lambda b: b.y)
    for b_ in bowls: b_.lay(s, .34*(b_.w < 28), 0x93A7B0)
    p = s.paint(path, 0xB9A78E); s.air = 0xD3DEE0
    # small things, from the back to the front
    g = np.random.default_rng(8); s.r = g
    for (Y, A, mid, wide, c, air, into, band), fy in zip(far, f):
        s.air = into
        for x in g.uniform(760, 1900, 90): (s.tree if g.random() < .8 else lambda x, y, h, c, a: s.hut(x, y, h*1.5, a))(x, float(fy[int(x)])-g.uniform(0, band*.6), g.uniform(7, 12), 0x7F8A62, air*.75) if fy[int(x)] < Y-3 and hid[int(fy[int(x)])-4, int(x)] < .2 and not (x < 900 and 640 < fy[int(x)]) else None
    s.air = 0xD3DEE0
    for x, k, l, w in ((1010, 0, 150, 5), (1790, 1, 130, 5)): fall(s, x, float(f[k][x])-2, l, w, .5, 0xEFE8DA)
    k = L.index((396, 960)); outline(s, L[1:k+1]); outline(s, L[L.index((900, 1176)):-2], seed=6); outline(s, R[:-2], seed=5)
    heath(s, (10, 560), top, 46, 17); [s.hut(x, top(x)+1, 17) for x in (120, 146, 168)]
    heath(s, (1970, 2095), lambda x: 296, 9, 16, 4); s.hut(664, top(664)+3, 24, roof=0xB9784A); [s.line([(x, top(x)+2), (x, top(x)-5)], 1.6, 0x6E5644) for x in range(684, 704, 5)]; s.her(648, top(648)+3, 9)
    # 1: wood, held by the wall
    for y, l, k in ((420, 120, 1), (474, 210, 0), (528, 150, 1), (566, 250, 0)):
        x0 = 706; s.line([(x0-26, y), (x0+l, y)], 4.6, 0xA98660, press=(1, 1, 1)); s.line([(x0-26, y+3.4), (x0+l, y+3.4)], 1.8, 0x5A4438, press=(1, 1, 1))
        for x in np.arange(x0+22, x0+l, 32): s.line([(x0-4, min(y+6+(x-x0)*.34, 606)), (x, y+2)], 2.4, 0x6E5644); s.line([(x, y+2), (x-5, y+9)], 1.4, 0x6E5644)
        for i in range(int(l/58)+k): x = x0+20+i*50+g.uniform(0, 9); s.hut(x, y-2, g.uniform(22, 30), roof=(0x9A6A4C, 0x86603F, 0xB07A52)[g.integers(3)])
        for i in range(int(l/70)+1): x = x0+l-8-i*64; d = g.uniform(20, 44); s.line([(x-6, y), (x-6, y+d)], 1, 0xD9C59C); s.line([(x+8, y), (x+8, y+d)], 1, 0xD9C59C); s.hull(x+1, y+d, 27, g.normal()*5)
    for y0, y1, x in ((420, 474, 742), (474, 528, 770), (528, 566, 750), (312, 420, 722)): s.line([(x-6, y0), (x+4, y1)], 1.4, 0x6E5644); s.line([(x-1, y0), (x+9, y1)], 1.4, 0x6E5644); [s.line([(x-6+10*q, y0+(y1-y0)*q), (x-1+10*q, y0+(y1-y0)*q)], 1.1, 0x6E5644) for q in np.arange(.06, 1, .1)]
    [s.hut(x, 612, w) for x, w in ((762, 30), (806, 26), (838, 22))]
    # 2: meadows that hang from the rock above them
    roof = np.interp(np.arange(W), (400, 440, 560, 700, 850, 890), (790, 752, 722, 698, 682, 650)); s.air = 0x93A7B0
    front = [b_ for b_ in bowls if b_.w > 28]; [b_.grow(s, 0) for b_ in front]; [b_.spill(s, c) for b_, c in zip(front[:-1], front[1:])]
    for q in ((640, 768, 74, .5, 9), (770, 772, 84, .5, 10), (500, 796, 92, .4, 13), (700, 822, 104, .3, 14, .02), (838, 788, 96, .3, 13, -.02), (456, 858, 90, .15, 15), (590, 868, 126, .05, 19, -.02), (752, 884, 136, 0, 20, .02)):
        bed(s, roof, *q)
        for x in q[0]+q[2]*g.uniform(-.36, .36, 5 if q[3] < .35 else 2): under_ = [b_ for b_ in bowls if abs(b_.x-x) < b_.w*.7]; under_ and drip(s, x, q[1]+q[4], under_[g.integers(len(under_))].y, 1.2, q[3]*.5)
    s.air = 0xD3DEE0
    # 3: a plant lies over each gap as long as the sun is on it
    near = sorted([q for q in pil if lit(*q[:2]) > .4], key=lambda q: q[0]); print(len(near), 'in the sun')
    for (xa, ya, wa, _), (xb, yb, wb, _) in zip(near[:-1], near[1:]): 28 < xb-xa < 170 and abs(ya-yb) < 60 and [s.line([(xa+wa*.3, ya+k*2), ((xa+xb)/2, min(ya, yb)-9+k*3), (xb-wb*.3, yb+k*2)], 2.8, (0x6F9646, 0xA5BE5C, 0x5F8040)[k], press=(1, .8, .4)) for k in range(3)]
    for x, y, w, z in [q for q in pil if q[0] > np.interp(q[1], (1150, 1176, 1206, 1226, 1290), (880, 915, 850, 720, 620))]:
        on = lit(x, y) > .4; [s.line([(x+u*w*.45, y+2), (x+u*w*.45+g.normal()*2, y-g.uniform(4, 13 if on else 7)*z)], 1.5, (0x7E9E48, 0xB9CC6A)[g.integers(2)] if on else 0x7D7768, .5*(1-z)) for u in g.uniform(-1, 1, int(16*z))]
        if g.random() < .6: s.tree(x+g.uniform(-.3, .3)*w, y, 14*z+2, 0x7E9A50, .5*(1-z), bare=not on)
    s.dots([(690, 312), (728, 420), (772, 474), (800, 528), (850, 600), (900, 690), (820, 790), (700, 824), (590, 870), (520, 930), (500, 1010), (600, 1046), (740, 1088), (880, 1136), (960, 1180), (1092, 1160), (1196, 1206), (1300, 1290), (1380, 1400), (1400, 1470)])
    s.line([(1404, 1496), (1410, 1496)], 6, 0xFFC36A); [p.words(x, y, t, z, c, True, 'mm') for x, y, t, z, c in ((996, 450, '1', 76, INK), (318, 880, '2', 76, 0xF2E7CF), (1812, 1250, '3', 76, 0xF2E7CF), (1250, 1466, '?', 110, 0xDCE3E2))]; s.say(470, 214, 'Gran’s house', 38); p.ink([(610, 240), (640, 262), (660, 288)], 2); return p


# ---- the second version: under the land. Only one opening, and the sun stands over it for an hour

def b(path):
    W, H = 2100, 1560; s = Scene(W, H, 0xA9C4D2, 0xF2E3C6, 7, (-.3, -.9)); top = lambda x: 250-12*np.sin(x*.0052+2)-6*np.sin(x*.019)
    for x, y, w, h in ((420, 118, 460, 60), (1640, 140, 520, 74)): s.cloud(x, y, w, h, 0xFAF5E8, 0xC2CFD8)
    y, x = s.y, s.x; roof = np.interp(np.arange(W), (0, 120, 330, 560, 760, 850, 862, 1172, 1180, 1280, 1500, 1750, 1960, 2100), (1040, 940, 800, 720, 668, 620, 600, 600, 640, 690, 720, 690, 800, 900))+16*(s.n(60)[3]-.5)+10*(s.n(22)[4]-.5); inside = np.maximum(under(s, roof[None]), s.poly([(852, 242), (1180, 242), (1192, 330), (1164, 430), (1188, 520), (1172, 640), (1100, 660), (900, 660), (862, 640), (844, 540), (872, 430), (850, 330)], 5))
    near = np.exp(-((x-940)/520)**2)[..., None]; s.set(inside, rgb(0x46566A)*(1-near)+rgb(0x93A9B6)*near, (0, 1)); s.rock(inside, rgb(0x5A6475)*(1-near)+rgb(0x9AA3A4)*near, 80, 3, .9, np.clip(.35+.4*near[..., 0], 0, 1), rgb(0x4B5B6E)*(1-near)+rgb(0xA3B8C2)*near); s.veil(smooth(620, 250, y)*inside, 0xD9CDB8, .55); s.rock(inside*((y > 300+14*np.sin(x*.05))*(y < 620)).astype(np.float32)*np.clip((640-y)/120, 0, 1), 0xB09A86, 30, 3, .9, .5, 0xD3D8D4)
    for i, (Y, w, c, a_) in enumerate(((1010, .8, 0x6A7480, .55), (1180, .6, 0x5A6674, .4))): s.rock(under(s, Y-150*np.exp(-((x-1660+i*300)/240)**2)+60*(s.n(120)[5]-.5)), c, 50, 2.5, 1, a_, 0x5C6E80)
    s.veil(smooth(1180, 1540, y)*.9*inside, 0x2F3B4C)
    # 3: basins of lime, each one on the rim of the one below it
    bas = []; g = np.random.default_rng(5); edge = lambda X: np.interp(X, (-20, 180, 520, 900, 1130, 1290, 1400), (980, 972, 1010, 1070, 1150, 1280, 1420)); yy = 0.
    while yy < 560:
        z = .42+.58*yy/560; w = 60*z
        for k in range(int(1500/(w*1.7))): X = -10+(k+.5*(len(bas) % 2))*w*1.7+g.normal()*w*.2; Y = edge(X)+6+yy+g.normal()*5; X < 1400 and Y < H+10 and bas.append((X, Y, w*g.uniform(.8, 1.2)))
        yy += 34*z+2
    hill = s.poly([(-20, 980), (180, 972), (520, 1010), (900, 1070), (1130, 1150), (1290, 1280), (1400, 1420), (1440, H+20), (-20, H+20)], 8); s.rock(hill, 0xB9BBB8, 30, 2, 1, np.clip((y-1180)/420, 0, .75), 0x39465A); sun = lambda X, Y: np.exp(-(((X-760)/230)**2+((Y-1190)/120)**2)**2)
    for bx, by, w in sorted(bas, key=lambda q: q[1]):
        l = sun(bx, by); d = np.clip((by-1120)/420, 0, .86)*(1-l); h = 8+w*.62; k = np.s_[max(int(by-w), 0):int(by+w+h), max(int(bx-w*1.1), 0):int(bx+w*1.1)+1]; X, Y = x[k], y[k]
        if not X.size: continue
        m = ((np.abs(X-bx) < w*np.sqrt(np.clip(1-((Y-by)/(h*1.9))**2, 0, 1))) & (Y > by) & (Y < by+h)).astype(np.float32); c = mixed(mixed(0x98A2AE, 0xFFF6DC, l), 0x39465A, d); s.crop(k).rock(m, c, 8, 6, 1.1, np.clip((Y-by)/h-.25, 0, 1)*.45, mixed(0x39465A, 0xB98E62, l*.7), lip=3)
        for q, v, c_ in ((1, .25, mixed(c, 0xFFFFFF, .35)), (.88, .19, mixed(mixed(0x6D7E8A, 0x86CFC2, l), 0x39465A, d*.8))): e = ((X-bx)/(w*q))**2+((Y-by-(q < 1)*1.5)/(w*v))**2 < 1; s.C[k][e] = c_; s.F[k][e] = (1, 0)
    s.beam((1110, -60), (760, 1210), 70, 210, 0xFFEFBE, .5)
    for cx, cy, w, h in ((1180, 1010, 330, 70), (1500, 1130, 420, 90), (1330, 900, 220, 46)): s.cloud(cx, cy, w, h, 0xC9D6DC, 0x7A8CA0, much=.85)
    # 2: roots
    roots = []; g = np.random.default_rng(9)
    for k in range(17): rx = 1250+k*44+g.normal()*9; roots.append((rx, g.uniform(.5, 1)**1.2))
    land = s.poly([(-20, 246)]+[(k, top(k)) for k in range(0, 840, 40)]+[(846, 250), (858, 330), (870, 430), (850, 540), (866, 620), (870, 700), (-20, 1100)], 4)+s.poly([(1186, 246)]+[(k, top(k)) for k in range(1200, 2110, 40)]+[(W+20, 250), (W+20, 960), (1170, 700), (1160, 600), (1186, 520), (1164, 420), (1180, 330)], 4); land = np.clip(land, 0, 1)*(1-inside); s.earth(land); w0 = s.poly([(-20, 900), (60, 930), (40, 1200), (-20, H+20)], 5)+s.poly([(W+20, 760), (1990, 830), (1960, 1000), (2010, 1200), (1930, 1400), (1900, H+20), (W+20, H+20)], 5); s.earth(np.clip(w0, 0, 1)); s.veil(w0*smooth(900, 1500, y)*.5, 0x2F3444)
    p = s.paint(path, 0x8F8A84); s.air = 0x8CA0AE; g = np.random.default_rng(8); s.r = g
    # the roots come out of the roof, and above them stand the bushes they belong to
    for (rx, big), a_ in sorted(zip(roots, g.permutation(np.linspace(0, .6, len(roots)))), key=lambda q: -q[1]):
        l = 250+330*big*np.sin(np.pi*np.clip((rx-1180)/820, 0, 1)); y0 = 262; w = 9+17*big; q = [(rx+g.normal()*4, y0), (rx+g.normal()*16, y0+190), (rx+g.normal()*22, roof[int(rx)]+40), (rx+g.normal()*30, roof[int(rx)]+l*.55), (rx+g.normal()*46, roof[int(rx)]+l)]
        for k, (o, c) in enumerate(((0, 0x6B4636), (-.2, 0x96664A), (-.32, 0xC48E64))): s.line([(u+o*w, v) for u, v in q], w*(1, .55, .2)[k], c, a_, press=(.25, .7, 1, .8, .16))
        for _ in range(7): u = g.uniform(.45, .95); c_ = curve(q, 6.)[:, :2]; o = c_[int(u*(len(c_)-1))]; k = g.choice([-1, 1]); s.line([o, o+(k*g.uniform(14, 40), g.uniform(20, 50)), o+(k*g.uniform(20, 60), g.uniform(60, 130))], w*.3*(1.2-u), 0x7E553F, a_, press=(1, .6, .15))
        a_ < .3 and [s.line([o+(0, k), o+(0, k+7)], 1.3, 0xDDECF0) for o in [curve(q, 6.)[-1, :2]] for k in g.uniform(8, 90, 5)]
    for xa, xb, yy, sag in ((1300, 1470, 830, 24), (1470, 1640, 900, 28), (1620, 1800, 850, 24), (1400, 1560, 1000, 22)): s.net((xa, yy), (xb, yy+g.normal()*20), sag, 0xD5C79E, 1.3, 15, 24)
    outline(s, [(k, top(k)) for k in range(0, 840, 40)]+[(846, 250), (858, 330), (870, 430), (850, 540), (866, 620)]); outline(s, [(W, 250)]+[(k, top(k)) for k in range(2080, 1199, -40)]+[(1186, 252), (1180, 330), (1164, 420), (1186, 520), (1160, 600)], seed=4); outline(s, [(k, float(roof[k])) for k in range(1170, W, 30)], 2.6); outline(s, [(k, float(roof[k])) for k in range(0, 860, 30)], 2.6)
    heath(s, (10, 760), top, 50, 15); [s.tree(rx, top(rx)+3, g.uniform(11, 17), 0x93924E) for rx, _ in roots]; heath(s, (2000, 2095), top, 6, 14); [s.hut(k, top(k)+1, 17) for k in (210, 236, 258)]
    s.hut(806, top(806)+3, 24, roof=0xB9784A); [s.line([(k, top(k)+2), (k, top(k)-5)], 1.6, 0x6E5644) for k in range(826, 846, 5)]; s.her(790, top(790)+3, 9)
    # 1: every boat of the lake went down here with the last water, and there they stuck
    jam = []
    for k in range(190):
        u, v = g.uniform(-1, 1), g.random(); lo = 566+64*u*u; hi = 424+10*np.sin(u*5+1)
        if abs(u+.28*(v-.5)-.04) > .11+.04*np.sin(v*7): jam.append((v, 1018+u*146, lo+(hi-lo)*v, g.uniform(40, 62)*(1-.15*v), g.normal()*10+(15 if u < 0 else -15)*(1-v), int(g.integers(6))))
    for v, bx, by, l, an, c in sorted(jam, key=lambda q: -q[0]): s.hull(np.clip(bx, 866+l*.46, 1174-l*.46), by, l, an, (0x8E6C50, 0xA98662, 0x9A9488, 0x7A6254, 0xB08E6A, 0x6F7C80)[c], .3*v, .27)
    for _ in range(26): u = g.uniform(-.9, .9); -.25 < u < .15 or s.line([(1016+u*140, 590+50*u*u), (1016+u*140+g.normal()*3, 610+60*u*u+g.uniform(10, 60))], 1, 0xD9C59C)
    for bx, c, h in ((896, 0, 1), (946, 1, 1), (988, 0, 0), (1092, 1, 1), (1140, 0, 1)): by = 420+8*np.sin(bx*.05); s.hull(bx, by, 48, g.normal()*3, (0xA98662, 0x9A9488)[c]); h and s.hut(bx, by-1, 27, 0, (0x9A6A4C, 0xB07A52)[c])
    for bx, by, w in bas:
        if sun(bx, by) > .3: [s.line([(bx+u*w*.9, by+6), (bx+u*w*.9+g.normal()*3, by-g.uniform(2, 8))], 1.5, (0x6F9646, 0xA5C05C, 0x86A84C)[g.integers(3)]) for u in np.r_[g.uniform(-1, -.5, 9), g.uniform(.5, 1, 9)]]
    s.dots([(846, 256), (868, 350), (930, 404), (1020, 416), (1096, 440), (1130, 540), (1160, 640), (1290, 740), (1310, 840), (1400, 860), (1470, 905), (1480, 1000), (1400, 1020), (1250, 1080), (1080, 1120), (900, 1130), (760, 1180), (820, 1270), (1000, 1340), (1200, 1400), (1500, 1460), (1640, 1476)])
    s.line([(1690, 1490), (1696, 1490)], 6, 0xFFC36A); [p.words(u, v, t, z, 0xF2E7CF, True, 'mm') for u, v, t, z in ((780, 470, '1', 76), (1880, 940, '2', 76), (120, 1180, '3', 76), (1560, 1380, '?', 110))]; s.say(560, 164, 'Gran’s house', 38); p.ink([(706, 186), (760, 200), (796, 228)], 2); return p


FINAL = {'c2': ('2', 'The drip', 'Nets with moss on them, and below them basins of lime.', 'The nets hang from the rock. The basins stand on each other.', 'The nets catch the mist. Drops fall into the basins, and each basin runs over into the next. One goes from net to net and down from rim to rim.')}


SMALL = dict(sizes=((46, 7, .5), (17, 3, .5), (6, 1.4, .5)), miss=(.05, .035)); w_, h_ = 800, 448


def a1(path):
    s = Scene(w_, h_, 0xB4CCD6, 0xEDE8D8, 2, (.8, -.5)); s.air = 0xD8E2E2
    for Y, A, c, a_ in ((120, 40, 0xA08B78, .78), (196, 34, 0x94806F, .66)): ring(s, Y, A, 600, 420, c, a_, 0xD8E2E2, 8, size=22)
    s.cloud(700, 250, 300, 50); s.rock(s.poly([(-9, 30), (380, 18), (540, 40), (560, 130), (530, 230), (556, 330), (530, 460), (-9, 460)], 4), 0xA58B74, 18, 2.2, 1, .52, 0xD8E2E2, beds=20); s.cloud(640, 372, 330, 74); s.rock(s.poly([(-9, 8), (250, -4), (372, 10), (352, 110), (384, 220), (350, 330), (372, 460), (-9, 460)], 5), 0xA98A70, 28, 2.2, 1, .26, 0xD8E2E2, beds=32); s.cloud(430, 440, 420, 84); s.cloud(740, 452, 300, 90)
    s.rock(s.poly([(-9, -9), (170, -9), (150, 90), (182, 200), (156, 300), (186, 460), (-9, 460)], 5), 0xA98465, 40, 2, 1, .02, beds=50); p = s.paint(path, **SMALL); g = s.r
    def stage(x0, y, l, z, a_, homes, boats):
        for x in np.arange(x0+30*z, x0+l, 42*z): s.line([(x0-6, y+10*z+(x-x0)*.46), (x, y+4*z)], 5*z, 0x5E4738, a_); z > .6 and s.line([(x0-6, y+8.6*z+(x-x0)*.46), (x, y+2.6*z)], 1.6*z, 0x9A7A5E, a_)
        for k in range(int((l+10)/(6*z))): s.line([(x0-10+k*6*z, y-2*z), (x0-10+k*6*z+.5, y+3.4*z)], 5.6*z, (0xB18C64, 0xA07B58, 0xC09C72)[g.integers(3)], a_, press=(1, 1, 1))
        s.line([(x0-10, y+5*z), (x0+l, y+5*z)], 2.4*z, 0x4F3C32, a_, press=(1, 1, 1))
        for k in range(homes): x = x0+24*z+k*(l-34*z)/max(homes, 1); s.hut(x+g.normal()*3*z, y-3*z, g.uniform(38, 54)*z, a_, (0x9A6A4C, 0x86603F, 0xB07A52)[g.integers(3)])
        for k in range(boats): x = x0+l-16*z-k*58*z; d = g.uniform(22, 58)*z; [s.line([(x+j*z, y+4*z), (x+j*.9*z, y+d)], 1.1, 0xE3D2A8, a_) for j in (-13, 13)]; s.hull(x, y+d, 44*z, g.normal()*5, a=a_)
    def ladder(x, y0, y1, z, a_): [s.line([(x+k*z, y0), (x+(k+7)*z, y1)], 1.5*z, 0x6E5644, a_) for k in (0, 8)]; [s.line([(x+7*z*q, y0+(y1-y0)*q), (x+(8+7*q)*z, y0+(y1-y0)*q)], 1.3*z, 0x8A6A50, a_) for q in np.arange(.05, 1, 7*z/abs(y1-y0))]
    for y in (70, 96, 124, 150, 186, 214, 250, 286, 312): stage(528+g.uniform(0, 12), y+g.normal()*4, g.uniform(26, 78), .30, .5, int(g.integers(1, 5)), 1)
    for y in (52, 96, 138, 190, 236, 282, 336, 380): stage(354+g.uniform(0, 18), y+g.normal()*5, g.uniform(60, 150), .55, .24, int(g.integers(1, 4)), int(g.integers(1, 3)))
    ladder(166, -4, 62, 1, 0); ladder(214, 62, 148, 1, 0); ladder(176, 148, 238, 1, 0); ladder(270, 238, 336, 1, 0)
    for y, l, n, b_ in ((62, 120, 2, 1), (148, 236, 3, 2), (238, 150, 2, 1), (336, 290, 4, 2)): stage(160, y, l, 1, 0, n, b_)
    s.her(386, 145, 12); return p


def a2(path):
    s = Scene(w_, h_, 0x8FA6AC, 0xC9D8D6, 4, (.9, -.3)); s.air = 0xB6C8CC; s.rock(s.poly([(-9, -9), (420, -9), (340, 200), (400, 330), (280, 460), (-9, 460)], 9), 0x6A8072, 40, 2.5, .8, np.clip((s.x-20)/420, .25, .85), 0xB6C8CC)
    for x, y, w, h in ((640, 380, 360, 70), (420, 448, 420, 80), (130, 420, 300, 70)): s.cloud(x, y, w, h, 0xEDF1EE, 0xA3B6BE)
    roof = np.interp(np.arange(w_), (0, 90, 200, 300, 460, 560, 640, 760, 800), (70, 84, 50, 74, 84, 48, 66, 22, -10))+26*(s.n(40)[2]-.5)+16*(s.n(12)[9]-.5); s.rock(1-under(s, roof[None]), 0x6A625C, 30, 1.2, 1, lip=3); p = s.paint(path, **SMALL); g = s.r
    for q in ((500, 132, 70, .66, 9), (404, 150, 90, .6, 12), (610, 164, 84, .62, 12), (700, 130, 96, .56, 12), (272, 160, 110, .46, 16), (120, 172, 130, .36, 20, .03), (556, 222, 150, .4, 20, -.03), (722, 226, 170, .24, 26), (366, 236, 160, .3, 24, .02), (176, 276, 210, .14, 34, -.02), (620, 322, 240, .06, 38, .02), (28, 356, 200, .04, 34), (380, 352, 290, 0, 46, -.01)): bed(s, roof, *q)
    s.her(420, 352, 12); return p


def c2(path):
    """The second shore as it is chosen: the meadows above catch the mist, and what falls from them fills the basins"""
    W, H = 1600, 896; s = Scene(W, H, 0xA6B9BD, 0xD3DEDC, 4, (.85, -.5)); s.air = 0xBFCFD1; s.rock(s.poly([(-9, -9), (760, -9), (640, 260), (700, 470), (560, 700), (560, H+9), (-9, H+9)], 14), 0x6A8072, 70, 2.5, .8, np.clip((s.x-20)/760, .25, .88), 0xBFCFD1); s.rock(s.poly([(900, H+9), (1000, 420), (1130, 330), (1300, 380), (1420, 300), (W+9, 340), (W+9, H+9)], 12), 0x7E8C88, 60, 2.5, .8, .78, 0xC6D4D5)
    for x, y, w, h in ((1180, 470, 700, 110), (620, 500, 620, 90), (200, 540, 420, 90)): s.cloud(x, y, w, h, 0xEDF1EE, 0xA9BAC0, much=.8)
    roof = np.interp(np.arange(W), (0, 180, 400, 600, 900, 1100, 1260, 1480, 1600), (120, 150, 92, 140, 150, 92, 120, 36, -20))+46*(s.n(80)[2]-.5)+26*(s.n(24)[9]-.5); s.rock(1-under(s, roof[None]), 0x6A625C, 50, 1.2, 1, lip=4); g = np.random.default_rng(15); bowls = []; ages = (.95, .05, .5, .2, .8, 0, .65, .3)
    for z, n in ((.16, 24), (.22, 19), (.30, 15), (.40, 12), (.53, 9), (.70, 7), (.95, 5)):
        for k in range(n): x = -60+(k+.5+.25*(-1)**int(z*50))*1720/n+g.normal()*150/n; bowls.append((Bowl(x, 452+400*z**1.1+(x-800)*.05*z+g.normal()*30*z, 178*z*g.uniform(.66, 1.16), ages[int(g.integers(8))], g, .24+.07*z), z))
    last = 0
    for b, z in bowls:
        if z != last: last = z; s.cloud(800+300*(-1)**int(z*50), 470+400*z, 1500, 30+46*z, 0xE2EAE8, 0xB4C4C8, 30, .5*(1-z))
        b.lay(s, max(.66-.8*z, 0), 0xBFCFD1)
    s.cloud(260, 916, 520, 70, 0xEDF1EE, 0xA9BAC0, much=.85); s.cloud(1420, 922, 460, 80, 0xEDF1EE, 0xA9BAC0, much=.85); p = s.paint(path, 0xA9B5B2, sizes=((60, 9, .5), (22, 3.4, .5), (7, 1.5, .5)), miss=(.05, .035)); g = np.random.default_rng(6); s.r = g
    at = min((b for b, z in bowls if z > .6 and b.age > .6), key=lambda b: abs(b.x-760)); me = at.on(2.35, 1-at.rim*.5); keep = lambda x, y: abs(x-me[0]) < 26 and -60 < y-me[1] < 60 or abs(x-me[0]) < 26 and y < me[1]
    for i, (b, z) in enumerate(bowls): a_ = max(.66-.8*z, 0); later = [c for c, _ in bowls[i+1:]]; b.grow(s, a_, later); g.random() < .8 and b.fall(s, later, a_, keep)
    nets = ((760, 236, 120, .62, 16), (980, 250, 140, .58, 18), (1180, 226, 130, .6, 17), (560, 262, 150, .5, 20), (330, 286, 200, .34, 28, .02), (860, 318, 210, .36, 29, -.02), (1130, 322, 220, .3, 30), (1400, 250, 210, .36, 27, .02), (110, 366, 270, .1, 40, .02), (610, 392, 320, .04, 46, -.01), (1010, 420, 300, 0, 46, .02), (1390, 384, 290, .06, 42, -.02))
    for q in nets:
        x, y, w, a_, sag = q[:5]; bed(s, roof, *q)
        for X in x+w*np.linspace(-.38, .38, int(w/26))+g.normal(size=int(w/26))*3:
            want = 1-a_*1.25; hit = sorted([(abs(z-want), b) for b, z in bowls if abs(b.x-X) < b.w*.7*(1-b.rim) and b.y > y+60], key=lambda k: k[0])
            if hit: drip(s, X, y+sag*(.95-1.6*((X-x)/w)**2), hit[0][1].y+g.normal()*2, 1.2+.9*(1-a_), a_*.4, .9)
    s.her(me[0], me[1]+2, 32); return p


def a3(path):
    s = Scene(w_, h_, 0x6F8698, 0x93A7B2, 6, (.75, -.6)); s.air = 0x7E94A4; g = np.random.default_rng(12); pil = []; lit = lambda x, y, z: np.exp(-((x-420)/150)**4-((z-.52)/.19)**4)
    for z, n in ((.16, 20), (.26, 15), (.40, 11), (.56, 9), (.78, 6), (1.05, 4)):
        for k in range(n): x = -30+(k+.5)*880/n+g.normal()*260/n; w = g.uniform(46, 104)*z; pil.append((x, 120+190*z+g.normal()*46*z-(g.random() < .22)*150*z, w, z))
    pil = [q for q in pil if not (q[3] > .7 and 210 < q[0] < 620 and q[1] < 300)]; last = 0
    for x, y, w, z in pil:
        if z != last: last = z; s.cloud(400, 196+235*z, 900, 30+50*z, 0xBCCAD0, 0x7F95A5, 34, .8); s.veil(smooth(150+200*z, 230+240*z, s.y), 0x8FA5B2, .5)
        on = float(lit(x, y, z)); a_ = .82*max(1-z, 0)**1.5; e = g.uniform(.3, .46, 4); body_ = s.poly([(x-w*.5, y+w*.05), (x-w*.25, y-w*.03), (x+w*.2, y+w*.02), (x+w*.5, y-w*.03), (x+w*e[0], y+w*.9), (x+w*e[1]*1.1, y+w*2.2), (x+w*.5, 470), (x-w*.5, 470), (x-w*e[2]*1.1, y+w*2), (x-w*e[3], y+w*.8)], 2.4*z+.4, max(12*z, 5))
        s.rock(body_, mixed(0x8B878A, 0xE0C488, on), max(20*z, 6), 3, 1, np.clip(a_+np.clip((s.y-y-w)/300, 0, .7), 0, .95), 0x8FA5B2, lip=4, beds=max(26*z, 7)); q = s.poly([(x-w*.54, y+w*.03), (x-w*.3, y-w*.13), (x+w*.25, y-w*.15), (x+w*.54, y-w*.02), (x+w*.3, y+w*.12), (x-w*.25, y+w*.13)], 1.6*z, max(10*z, 5)); s.set(q, mixed(mixed(0x9C988E, 0xA9C064, on), s.air, a_), (1, 0))
    s.cloud(400, 474, 900, 70, 0xC6D2D6, 0x7F95A5, 34, .85); m = np.zeros((h_, w_), np.float32)
    for k in range(5): b0 = s.C.copy(); s.beam((610+k*34, -40), (330+k*48, 250+g.uniform(-10, 24)), 12, 40, 0xFFF0BC, .26)
    p = s.paint(path, 0x6A7888, **SMALL); g = s.r
    for x, y, w, z in pil:
        on = float(lit(x, y, z)); a_ = .82*max(1-z, 0)**1.5
        for u in g.uniform(-1, 1, int(8+26*z)): s.line([(x+u*w*.5, y+w*.10*np.sqrt(1-u*u)*g.uniform(-1, 1)), (x+u*w*.52+g.normal()*2*z, y-g.uniform(.06, .24 if on > .4 else .12)*w)], max(w*.026, 1), (0x6F9646, 0xB9CC6A, 0x8DB04E)[g.integers(3)] if on > .4 else (0x77746C, 0x8D897E)[g.integers(2)], a_)
        if g.random() < .7: s.tree(x+g.uniform(-.3, .3)*w, y, 17*z+3, 0x7E9A50, a_, bare=on < .4)
    near = sorted([q for q in pil if lit(*q[:2], q[3]) > .35], key=lambda q: q[0]); print(len(near), 'in the sun')
    for a, b in zip(near[:-1], near[1:]):
        d = b[0]-a[0]
        if d > 190: continue
        for k in range(6): o = g.normal(size=2)*2; s.line([(a[0]+a[2]*.34+o[0], a[1]+o[1]), ((a[0]+b[0])/2+o[0], min(a[1], b[1])-3-d*.05+k*2), (b[0]-b[2]*.36+o[1], b[1]+o[0])], 3.6-.4*k, (0x4F7238, 0x6F9646, 0x8DB04E, 0xB9CC6A)[k % 4], press=(1, .8, .3))
    q = near[len(near)//2]; s.her(q[0], q[1]+2, 12); return p


def b1(path):
    s = Scene(w_, h_, 0xDCE6E2, 0x6E8290, 8, (-.2, -1)); s.air = 0xC6D3D4; s.rock(s.poly([(150, -9), (270, -9), (250, 120), (270, 260), (240, 460), (100, 460)], 5), 0x8A7668, 24, 2.6, 1, .5, 0xC6D3D4, beds=24); s.rock(s.poly([(700, -9), (560, -9), (584, 130), (556, 250), (590, 460), (700, 460)], 5), 0x8A7668, 24, 2.6, 1, .5, 0xC6D3D4, beds=24)
    for k in range(3): s.beam((440+k*18, -40), (350+k*34, 480), 9, 30, 0xFFF3CC, .34)
    s.rock(s.poly([(-9, -9), (200, -9), (176, 120), (214, 250), (184, 460), (-9, 460)], 6), 0x8A7668, 36, 2.6, 1, .05, 0xC6D3D4, beds=40); s.rock(s.poly([(w_+9, -9), (620, -9), (648, 130), (606, 240), (640, 460), (w_+9, 460)], 6), 0x7C6A60, 36, 2.6, 1, .05, 0xC6D3D4, beds=40); p = s.paint(path, **SMALL); g = s.r; jam = []
    for k in range(330):
        u, v = g.uniform(-1, 1), g.random(); x = 410+u*200; lo = 318+84*u*u+10*np.sin(u*9); hi = 142+16*np.sin(u*5+1); y = lo+(hi-lo)*v
        if abs(u+.28*(v-.5)-.04) > .085+.04*np.sin(v*7): jam.append((v, x, y, g.uniform(54, 84)*(1-.2*v), g.normal()*11+(15 if u < 0 else -15)*(1-v), int(g.integers(6))))
    for v, x, y, l, an, c in sorted(jam, key=lambda q: -q[0]): s.hull(x, y, l, an, (0x8E6C50, 0xA98662, 0x9A9488, 0x7A6254, 0xB08E6A, 0x6F7C80)[c], .5*v, .27)
    for _ in range(46): u = g.uniform(-.95, .95); -.14 < u-.18 < .12 or s.line([(410+u*195, 332+84*u*u), (410+u*195+g.normal()*3, 350+84*u*u+g.uniform(8, 66))], 1.2, 0xC9B58C)
    for x, c, h in ((246, 0, 1), (306, 1, 0), (356, 0, 1), (462, 1, 0), (512, 0, 1), (566, 1, 1)): y = 136+16*np.sin((x-410)/40+1)+g.normal()*2; s.hull(x, y, 62, g.normal()*3, (0xA98662, 0x9A9488)[c], .04); h and s.hut(x-2, y-2, 34, 0, (0x9A6A4C, 0xB07A52)[c])
    s.line([(388, 128), (410, 136), (434, 130)], 2, 0xD9C59C); s.line([(388, 118), (410, 126), (434, 120)], 1.1, 0xD9C59C); s.her(310, 126, 12); return p


def b2(path):
    s = Scene(w_, h_, 0x5E7484, 0xA6BBC2, 9, (-.6, -.6)); s.air = 0x93A9B4; s.veil(np.exp(-((s.x-500)/220)**2-((s.y-250)/170)**2), 0xC6D5D6, .6); roof = 40+30*(s.n(90)[3]-.5)+20*(s.n(26)[5]-.5); s.rock(1-under(s, roof[None]), 0x6A564C, 26, 1.2, 1, lip=3); s.cloud(420, 452, 900, 80, 0xC9D6DA, 0x8297A6, 34, .9); p = s.paint(path, 0x7E8E98, **SMALL); g = s.r
    def root(q, w, a_, deep=0):
        """One root. It grows thinner, and forks the way it grows"""
        q = np.array(q, float); taper_ = np.linspace(1.1, .34, 5)
        for o, k, c in ((0, 1, 0x573A30), (-.12, .7, 0x7E5442), (-.22, .4, 0xA8765A), (-.3, .13, 0xD9A880)): s.line(q+(o*w, 0), max(w*k, 1), c, a_, press=taper_, tooth=.3, streak=.25, ragged=.2)
        c_ = curve(q, 6.)[:, :2]; n = len(c_)
        if deep < 2 and w > 4:
            for u in np.sort(g.uniform(.2, .86, 2+(deep == 0)+(w > 30))):
                i = int(u*(n-1)); o = c_[i]; d = c_[min(i+3, n-1)]-c_[max(i-3, 0)]; d = d/(np.hypot(*d)+1e-9); k = g.choice([-1, 1]); side = np.array([d[1], -d[0]])*k; l = (1-u)*n*6*g.uniform(.7, 1.1)+40; z = w*(1.1-.7*u)*g.uniform(.42, .62); root([o, o+d*l*.22+side*l*.07, o+d*l*.5+side*l*.22+g.normal(size=2)*4, o+d*l*.8+side*l*.27+g.normal(size=2)*8, o+d*l*1.05+side*l*g.uniform(.2, .36)], z, a_, deep+1)
        elif w > 1.5 and a_ < .5: o = c_[-1]; [s.line([o+(0, z), o+(0, z+5)], 1.3, 0xF4FBFB, a_) for z in g.uniform(5, 60, 2)]
    down = lambda x, l, sway: [(x, 20), (x+g.normal()*sway, 20+l*.25), (x+g.normal()*sway*1.5, 20+l*.5), (x+g.normal()*sway*2, 20+l*.75), (x+g.normal()*sway*3, 20+l)]
    for x in np.linspace(20, 790, 17)+g.normal(size=17)*9: root(down(x, g.uniform(170, 330), 5), g.uniform(6, 11), .74)
    for x in (70, 168, 300, 372, 498, 590, 742): root(down(x, g.uniform(280, 400), 10), g.uniform(13, 20), .46)
    for x in (30, 246, 436, 700): root(down(x, g.uniform(380, 470), 13), g.uniform(24, 30), .18)
    for xa, xb, y, sag, a_ in ((168, 246, 150, 12, .35), (300, 436, 196, 20, .25), (498, 590, 168, 14, .4), (246, 436, 286, 24, .1), (590, 700, 250, 18, .25), (60, 170, 240, 18, .2)): s.net((xa, y), (xb, y+g.normal()*9), sag, 0xE0D3A8, 1.2, 14, 17, a_); [s.line([(x, y+20+k), (x, y+25+k)], 1.3, 0xF4FBFB, a_) for x, k in zip(g.uniform(xa+10, xb-10, 14), g.uniform(10, 110, 14))]
    root([(150, 20), (132, 130), (150, 250), (250, 330), (420, 344), (560, 318), (690, 350), (830, 330)], 34, 0, 1); root(down(560, 470, 12), 44, 0); root(down(118, 470, 8), 26, 0); s.her(372, 328, 12); return p


def b3(path):
    s = Scene(w_, h_, 0x3F4E60, 0x566778, 11, (.3, -1)); s.air = 0x53647A; g = np.random.default_rng(3); s.rock(np.ones((h_, w_), np.float32), 0x66707E, 44, 2.4, .8, .45, 0x465669); sun = lambda X, Y: np.exp(-(((X-400)/170)**2+((Y-250)/80)**2)**2); bas = []; y = 74.
    while y < 470:
        z = .16+.84*((y-74)/380)**1.15; w = 92*z; n = int(900/(w*1.62))+2
        for k in range(n): x = -40+(k+.5*(len(bas) % 2))*w*1.66+g.normal()*w*.16; bas.append((x, y+34*np.sin(x*.0085+1.1)*z+12*np.sin(x*.027)*z+g.normal()*5*z, w*g.uniform(.8, 1.22), z))
        y += 46*z+3
    for x, y, w, z in sorted(bas, key=lambda q: q[1]):
        l = sun(x, y); h = 46*z+6; c = mixed(0x97A1AC, 0xFFF6DE, l); c = mixed(c, 0x53647A, .62*(1-z)*(1-l*.7)); m = ((np.abs(s.x-x) < w*np.sqrt(np.clip(1-((s.y-y)/(h*1.9))**2, 0, 1))) & (s.y > y) & (s.y < y+h)).astype(np.float32); s.rock(m, c, max(9*z, 4), 7, 1.2, np.clip((s.y-y)/h-.25, 0, 1)*.4, mixed(0x3F4C5E, 0xB98E62, l*.7), lip=3); s.set(((s.x-x)/w)**2+((s.y-y)/(w*.23))**2 < 1, mixed(c, 0xFFFFFF, .4), (1, 0)); s.set(((s.x-x)/(w*.9))**2+((s.y-y-1.5*z)/(w*.185))**2 < 1, mixed(mixed(0x6B7A88, 0x53647A, .6*(1-z)), 0x86CFC2, l), (1, 0))
    for k in range(4): s.beam((560+k*40, -40), (290+k*74, 246+g.uniform(-16, 16)), 14, 52, 0xFFF0C4, .22)
    s.cloud(120, 92, 340, 26, 0x9FB0BC, 0x6B7E90, 24, .7); s.cloud(700, 80, 300, 26, 0x9FB0BC, 0x6B7E90, 24, .7); p = s.paint(path, 0x5A6674, **SMALL); g = s.r
    for x, y, w, z in sorted(bas, key=lambda q: q[1]):
        l = sun(x, y)
        for u in np.r_[g.uniform(-1, -.3, 15), g.uniform(.3, 1, 15)]:
            if l > .25: X, Y = x+u*w*.95, y+w*.21*np.sqrt(1-u*u)*g.choice([-1, 1]); s.line([(X, Y), (X+g.normal()*3*z, Y-g.uniform(6, 24)*z)], max(2.4*z, 1), (0x5F8A3E, 0x8DB04E, 0xBDD070)[g.integers(3)])
        l > .5 and [s.line([(x+a_*w*.5, y+b_*w*.1), (x+a_*w*.5+9*z, y+b_*w*.1)], 1.4, 0xF6FFFA) for a_, b_ in g.uniform(-1, 1, (4, 2))]
    q = min(bas, key=lambda q: abs(q[0]-470)+abs(q[1]-262)); s.her(q[0], q[1]+q[2]*.22, 12); return p


TEXT = {'a': ('A', 'Open to the sky', 'The hole is wide. Every shore is held from another side: by the wall, from above, from below.'), 'b': ('B', 'Under the land', 'The opening is narrow. Below it, the hole is wider than the land one has walked on. The sun stands over it for one hour.'),
        'a1': ('1', 'The harbour', 'Wood: stages, low houses, boats.', 'Beams in the old sea wall.', 'Ladders by day. At night the boats rise and one rides them.'),
        'a2': ('2', 'The hanging meadows', 'Moss that has grown through old nets.', 'Ropes from the rock above.', 'From net to net. Each one sinks and swings under a step.'),
        'a3': ('3', 'The pillars', 'Single stones, as high as hills.', 'Each stands on its own foot, far below.', 'Plants lie down across the gaps as long as the sun is on them.'),
        'b1': ('1', 'The boats that got stuck', 'All the boats of the lake. The last water took them down.', 'They are jammed between two walls and hold each other.', 'Over, under and through the boats. At night they lift a little, and other gaps open.'),
        'b2': ('2', 'The roots', 'The roots of the bushes on the heath.', 'They grow down out of the roof, to find water.', 'Along them and around them, and over nets that catch the drops.'),
        'b3': ('3', 'The white basins', 'Lime that the water has left behind.', 'Each basin rests on the rim of the one below it.', 'Down from rim to rim with the sun. In the shade the rims are slippery.')}


def page(folder, path, which='a', shores=('a1', 'c2', 'a3')):
    """The cut with its three shores beside it. Both old versions: page(folder, path, 'b', ('b1', 'b2', 'b3'))"""
    def wrap(t, f, w):
        out = ['']
        for k in t.split(): out = out+[k] if f.getlength(out[-1]+' '+k) > w else out[:-1]+[(out[-1]+' '+k).strip()]
        return out
    m, W, top = 56, 3720, 220; im = Image.fromarray((np.clip(Paper(W, top+1560+60, 0xEFE4CC, 9).im, 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im); ink, mark = (46, 38, 32), (196, 87, 28); d.text((m, 78), 'The whole deep from the side', font=letters(92, True), fill=ink, anchor='lm'); d.text((m, 162), 'The orange line is the way down. The question mark is the last shore, which nobody has seen.', font=letters(40), fill=ink, anchor='lm'); im.paste(Image.open(f'{folder}/cut-{which}.png').convert('RGB'), (m, top)); x = m+2100+50
    for k, v in enumerate(shores):
        yy = top+k*556; im.paste(Image.open(f'{folder}/cut-{v}.png').convert('RGB').resize((w_, h_), Image.LANCZOS), (x, yy)); n, name, *say = {**TEXT, **FINAL}[v]; tx = x+w_+34; w = W-tx-m+10; d.text((tx, yy+30), n, font=letters(74, True), fill=ink, anchor='lm'); q = tx+50; f = letters(52, True); rows = wrap(name, f, w-50); [d.text((q, yy+32+j*50), t, font=f, fill=ink, anchor='lm') for j, t in enumerate(rows)]; z = yy+48+len(rows)*50
        for head, t in zip(('Built of', 'Held by', 'The way through'), say):
            d.text((tx, z+10), head, font=letters(36, True), fill=mark, anchor='lm'); z += 42
            for t_ in wrap(t, letters(33), w): d.text((tx, z+6), t_, font=letters(33), fill=ink, anchor='lm'); z += 37
            z += 10
    im.save(path); return im.size


if __name__ == '__main__':
    folder = sys.argv[1]
    if sys.argv[2] == 'page': print(page(folder, f'{folder}/../cut.png')); sys.exit()
    for k in sys.argv[2:]: t = time.time(); out = f'{folder}/cut-{k}.png'; p = globals()[k](out); p.save(out); print(k, p.marks, 'strokes', round(time.time()-t), 's', flush=True)
