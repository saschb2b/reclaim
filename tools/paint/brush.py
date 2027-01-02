"""Paper, and what one puts on it: a brush with bristles that runs dry, a thin wash with a dried edge, ink, and chalk that only takes on the tooth of the paper.

Everything here draws one mark and knows nothing of what it means. `hand.py` decides where the marks go.
"""
from pathlib import Path

import numba as nb
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter, zoom

GAME = Path(__file__).resolve().parents[2]/'game/interface'


def rgb(h):
    return np.array([h >> 16 & 255, h >> 8 & 255, h & 255], np.float32)/255


def noise(shape, size, rng, octaves=3):
    """Soft spots of about `size` pixels, between 0 and 1"""
    h, w = shape; out = np.zeros(shape, np.float32); much = 1.; total = 0.
    for _ in range(octaves):
        a = rng.random((int(h/size)+4, int(w/size)+4)).astype(np.float32); b = zoom(a, max(size, 1), order=1) if size > 1 else a
        out += much*b[:h, :w]; total += much; much *= .55; size = max(size/2, 1)
    out = out/total; return np.clip((out-.5)*1.9+.5, 0, 1)


def smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0, 1); return t*t*(3-2*t)


def curve(points, step=3.):
    """A soft line through some points, every `step` pixels. Further columns, such as the width, come along"""
    p = np.asarray(points, np.float64)
    if len(p) == 2: p = np.array([p[0], (p[0]+p[1])/2, p[1]])
    q = np.vstack([2*p[0]-p[1], p, 2*p[-1]-p[-2]]); out = []
    for i in range(1, len(q)-2):
        a, b, c, d = q[i-1:i+3]; n = max(int(np.hypot(*(c-b)[:2])/step), 1); t = np.arange(n)[:, None]/n
        out.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return np.vstack(out+[p[-1:]])


@nb.njit(cache=True, fastmath=True)
def _mark(im, grain, pts, w, s, col, col2, hair, begin, end, load, dry, tooth, streak, soft, pick, multiply, clip, use_clip):
    """One stroke. hair: how much each bristle holds, across and along. begin, end: where each bristle comes down and leaves"""
    H, W = grain.shape; n = len(pts); m = w.max()*1.15+2
    x0 = max(int(pts[:, 0].min()-m), 0); x1 = min(int(pts[:, 0].max()+m)+1, W); y0 = max(int(pts[:, 1].min()-m), 0); y1 = min(int(pts[:, 1].max()+m)+1, H)
    if x1 <= x0 or y1 <= y0: return
    bw, bh = x1-x0, y1-y0; best = np.full((bh, bw), 1e9, np.float32); bv = np.zeros((bh, bw), np.float32); bs = np.zeros((bh, bw), np.float32)
    for i in range(n-1):
        ax, ay, cx, cy = pts[i, 0], pts[i, 1], pts[i+1, 0], pts[i+1, 1]; dx, dy = cx-ax, cy-ay; l2 = dx*dx+dy*dy
        if l2 < 1e-9: continue
        r = max(w[i], w[i+1])*1.12+1.5; l = np.sqrt(l2)
        for y in range(max(int(min(ay, cy)-r), y0), min(int(max(ay, cy)+r)+1, y1)):
            for x in range(max(int(min(ax, cx)-r), x0), min(int(max(ax, cx)+r)+1, x1)):
                t = ((x-ax)*dx+(y-ay)*dy)/l2; t = min(max(t, 0.), 1.); qx, qy = ax+dx*t-x, ay+dy*t-y; d2 = qx*qx+qy*qy
                ww = w[i]*(1-t)+w[i+1]*t
                if d2 < best[y-y0, x-x0] and d2 < (ww*1.12+1.5)**2:
                    best[y-y0, x-x0] = d2; side = dx*(y-ay)-dy*(x-ax); v = np.sqrt(d2)/max(ww, .3); bv[y-y0, x-x0] = v if side > 0 else -v; bs[y-y0, x-x0] = s[i]+l*t
    S = s[-1]; nh, ns = hair.shape; k = int(np.argmin(np.abs(s-S*.12))); px, py = min(max(int(pts[k, 0]), 0), W-1), min(max(int(pts[k, 1]), 0), H-1); under = im[py, px].copy(); mw = w.mean()
    for y in range(bh):
        for x in range(bw):
            if best[y, x] > 1e8: continue
            v, q = bv[y, x], bs[y, x]; a = abs(v); f = (v*.5+.5)*(nh-1); f = min(max(f, 0.), nh-1.001); j = int(f); f -= j
            b0 = begin[j]*(1-f)+begin[j+1]*f; e0 = end[j]*(1-f)+end[j+1]*f
            g = q/14.; g = g % (ns-1); u = int(g); g -= u
            b = (hair[j, u]*(1-g)+hair[j, u+1]*g)*(1-f)+(hair[j+1, u]*(1-g)+hair[j+1, u+1]*g)*f
            left = load-dry*(q/max(S, 1.))**1.6; gr = grain[y+y0, x+x0]
            al = min(max((left-b*.62-(1-gr)*tooth+.10)/.16, 0.), 1.)
            al *= min(max((q-b0)/2.+.5, 0.), 1.)*min(max((e0-q)/2.+.5, 0.), 1.)
            rim = (1-a+.10*(b-.5))*mw; al *= min(max(rim/max(soft*mw, 1.2)+.25, 0.), 1.)
            if use_clip: al *= clip[y+y0, x+x0]
            if al <= .003: continue
            mix = min(max((v*.5+.5)*.8+.35*(b-.5), 0.), 1.); fade = pick*max(1-q/(S*.6+1), 0.)
            for c in range(3):
                t = (col[c]*(1-mix)+col2[c]*mix)*(1+streak*(b-.5)); t = t*(1-fade)+under[c]*fade; o = im[y+y0, x+x0, c]
                im[y+y0, x+x0, c] = o*(1-al)+(o*min(t, 1.) if multiply else min(max(t, 0.), 1.))*al


class Paper:
    def __init__(self, w, h, tone=0xEEE2C8, seed=1, tooth=1.):
        self.w, self.h, self.rng = w, h, np.random.default_rng(seed); r = self.rng
        fibre = gaussian_filter(r.random((h, w)).astype(np.float32), .8); fibre = (fibre-fibre.mean())/fibre.std(); big = gaussian_filter(r.random((h, w)).astype(np.float32), 1.9); big = (big-big.mean())/big.std()
        self.grain = np.clip(.5+.17*fibre+.17*big, 0, 1).astype(np.float32); spot = noise((h, w), max(w, h)/3, r)-.5
        self.im = np.clip(rgb(tone)[None, None]*(1+.05*spot+.035*tooth*(self.grain-.5))[..., None], 0, 1).astype(np.float32); self.bare = self.im.copy(); self.marks = 0
        self.no = np.zeros((1, 1), np.float32)

    def stroke(self, points, width, col, col2=None, load=1., dry=.5, tooth=.25, streak=.12, soft=.05, pick=.12, ragged=.5, press=(.75, 1, .85), multiply=False, clip=None, step=3.):
        """One pull of the brush. width: how broad it is. press: how hard at the start, in the middle and at the end. load, dry: how much paint it has and how much it loses on the way"""
        r = self.rng; p = curve(points, step); w = p[:, 2] if p.shape[1] > 2 else None; p = p[:, :2]; s = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]
        if s[-1] < 1: return
        t = s/s[-1]; w = (np.interp(t, np.linspace(0, 1, len(press)), press) if w is None else w)*width/2; ww = float(w.mean())
        a, b = p[1]-p[0], p[-1]-p[-2]; a, b = a/(np.hypot(*a)+1e-9), b/(np.hypot(*b)+1e-9); p = np.vstack([p[0]-a*ww*.6, p, p[-1]+b*ww*.6]); w = np.r_[w[0], w, w[-1]]; s = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]
        nh = int(np.clip(ww*1.1, 5, 46)); ns = int(s[-1]/14)+4; hair = r.random((nh, ns)).astype(np.float32); one = r.random((nh, 1)).astype(np.float32)
        hair = gaussian_filter(hair, (0, 2.2), mode='wrap'); hair = np.clip((hair-.5)*2.4+.5, 0, 1)*.5+one*.5; v = np.linspace(-1, 1, nh); round_ = ww*(1-np.sqrt(np.clip(1-v*v, 0, 1)))
        jag = gaussian_filter(r.normal(size=nh), 1.)*ww*ragged; begin = (round_*.8+abs(jag)*.5).astype(np.float32); end = (s[-1]-round_*.7-abs(np.roll(jag, 3))*1.4).astype(np.float32)
        col = rgb(col) if isinstance(col, int) else np.asarray(col, np.float32); col2 = col if col2 is None else rgb(col2) if isinstance(col2, int) else np.asarray(col2, np.float32)
        _mark(self.im, self.grain, p.astype(np.float64), w.astype(np.float64), s, col, col2, hair, begin, end, load, dry, tooth, streak, soft, pick, multiply, self.no if clip is None else clip.astype(np.float32, copy=False), clip is not None); self.marks += 1

    def ink(self, points, width, col=0x2E2620, press=(.35, 1, .5, .15), load=1.15, dry=.35):
        self.stroke(points, width, col, load=load, dry=dry, tooth=.12, streak=0, soft=.02, pick=0, ragged=.15, press=press, step=2.5)

    def chalk(self, points, width, col, load=.62, dry=.12, tooth=.9, press=(.8, 1, .8)):
        """Lies on the tooth of the paper only. load .4 is a breath of it, 1 is pressed hard"""
        self.stroke(points, width, col, load=load, dry=dry, tooth=tooth, streak=.05, soft=.25, pick=0, ragged=.3, press=press)

    def wash(self, field, col, much=.7, edge=.35, bleed=0., shift=0., gran=.25):
        """Thin colour where the field is over a half. It dries with a dark rim, pools here and there, and may bleed out of its shape on some sides"""
        f = np.asarray(field, np.float32); ys, xs = np.nonzero(f > .02)
        if not len(ys): return
        m = int(26+bleed*3); y0, y1, x0, x1 = max(ys.min()-m, 0), min(ys.max()+m, self.h), max(xs.min()-m, 0), min(xs.max()+m, self.w); f = f[y0:y1, x0:x1]; r = self.rng; sh = f.shape
        wob = noise(sh, 34, r)-.5; f = gaussian_filter(f, 2.4)+.20*wob+shift; hard = smooth(.44, .56, f)
        if bleed: far = gaussian_filter(hard, bleed); t = smooth(.45, .7, noise(sh, max(sh)/3+8, r, 2)); hard = hard*(1-t)+far*t
        else: t = 0
        rim = np.exp(-((f-.56)/.09)**2)*edge*(1-t); pool = noise(sh, max(max(sh)/3.5, 20), r, 3)
        a = np.clip(hard*(.62+.62*pool)+rim*hard, 0, 1.25)*much*(1+gran*(.5-self.grain[y0:y1, x0:x1])*1.6); c = rgb(col) if isinstance(col, int) else np.asarray(col, np.float32)
        self.im[y0:y1, x0:x1] *= np.clip(1-a[..., None]*(1-c), 0, 1); self.marks += 1

    def lift(self, points, width, much=.6, blur=5):
        """A damp brush along an edge: it gets lost"""
        q = Paper.__new__(Paper); q.rng = self.rng; q.w, q.h = self.w, self.h; q.no = self.no; q.marks = 0; q.grain = self.grain; q.im = np.zeros_like(self.im)
        q.stroke(points, width, 0xFFFFFF, dry=0, tooth=.1, streak=0, soft=.6, pick=0); p = np.asarray(points)[:, :2]; m = int(width+blur*3); y0, y1, x0, x1 = max(int(p[:, 1].min()-m), 0), int(p[:, 1].max()+m), max(int(p[:, 0].min()-m), 0), int(p[:, 0].max()+m)
        a = q.im[y0:y1, x0:x1, :1]*much; cut = self.im[y0:y1, x0:x1]
        if cut.size: self.im[y0:y1, x0:x1] = cut*(1-a)+gaussian_filter(cut, (blur, blur, 0))*a

    def words(self, x, y, text, size=30, col=0x2E2620, bold=False, anchor='lm'):
        im = Image.fromarray((np.clip(self.im, 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im); d.text((x, y), text, font=letters(size, bold), fill=tuple(int(c*255) for c in rgb(col)), anchor=anchor); self.im = np.asarray(im).astype(np.float32)/255

    def save(self, path):
        Image.fromarray((np.clip(self.im, 0, 1)*255+.5).astype(np.uint8)).save(path)


def letters(size, head=False):
    """Those of the game: one for headings and names, one for the rest"""
    f = ImageFont.truetype(str(GAME/('Grenze.ttf' if head else 'FiraSansCondensed.ttf')), size); f.set_variation_by_axes([600 if head else 400]) if head else None; return f
