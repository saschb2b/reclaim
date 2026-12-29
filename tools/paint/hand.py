"""How somebody quick would paint what stands there: the largest brush that fits comes first, along the form, and it stops when the shape is said.

Three hands: `gouache` with thick colour and no line, `ink` with a line that comes and goes over thin colour, `chalk` on dark paper with black, white and one colour.
"""
import numba as nb
import numpy as np
from scipy.ndimage import distance_transform_edt, gaussian_filter, zoom
from brush import curve, noise, rgb, smooth

LINE = 0x2B221F


def mixed(a, b, t): return rgb(a)*(1-t)+rgb(b)*t if isinstance(a, int) else np.asarray(a)*(1-t)+(rgb(b) if isinstance(b, int) else np.asarray(b))*t


def three(col):
    """Light, middle and shade out of one colour: the light goes warm, the shade cool, never black"""
    if isinstance(col, tuple): return [rgb(c) for c in col]
    c = rgb(col); g = float(c@[.3, .6, .1]); light = np.clip(c*1.16+np.array([.09, .06, .01]), 0, 1); shade = np.clip((c*.52+np.array([.02, .03, .085]))*(1-.1*g), 0, 1); return [light, c, shade]


@nb.njit(cache=True)
def _rub(m, p, r):
    H, W = m.shape
    for i in range(len(p)):
        for y in range(max(int(p[i, 1]-r), 0), min(int(p[i, 1]+r)+2, H)):
            for x in range(max(int(p[i, 0]-r), 0), min(int(p[i, 0]+r)+2, W)):
                if (x-p[i, 0])**2+(y-p[i, 1])**2 < r*r: m[y, x] = False


@nb.njit(cache=True)
def _trace(m, F, x, y, dx, dy, step, n, over):
    H, W = m.shape; out = [(x, y)]; left = over
    for _ in range(n):
        i, j = min(max(int(y), 0), H-1), min(max(int(x), 0), W-1); fx, fy = F[i, j, 0], F[i, j, 1]; l = np.sqrt(fx*fx+fy*fy)
        if l > .05 and m[i, j]:
            if fx*dx+fy*dy < 0: fx, fy = -fx, -fy
            fx, fy = dx*.45+fx/l*.55, dy*.45+fy/l*.55; l = np.sqrt(fx*fx+fy*fy)+1e-9; dx, dy = fx/l, fy/l
        x += dx*step; y += dy*step
        if x < 0 or y < 0 or x >= W or y >= H: break
        if not m[int(y), int(x)]:
            left -= step
            if left < 0: break
        out.append((x, y))
    return out


def pulls(mask, way, rng, least=2.5, most=60, long=9., enough=.9, many=400, over=.5, fine=None):
    """Which strokes fill a shape: again and again the largest that fits into what is still bare. Gives (points, width)"""
    ys, xs = np.nonzero(mask)
    if not len(ys): return []
    q = fine or max(1, min(4, int(np.sqrt(len(ys))/70))); y0, x0 = max(ys.min()-6, 0), max(xs.min()-6, 0); y1, x1 = ys.max()+7, xs.max()+7; m = mask[y0:y1:q, x0:x1:q].copy(); F = gaussian_filter(way[y0:y1:q, x0:x1:q], (1.5, 1.5, 0)); left = m.copy(); total = m.sum(); out = []
    for _ in range(many):
        if left.sum() < total*(1-enough): break
        d = distance_transform_edt(np.pad(left, 1))[1:-1, 1:-1]; r = float(d.max())
        if r*q*2 < least: break
        c = np.argwhere(d > r*.86); i, j = c[rng.integers(len(c))]; r = min(r, most/2/q); f = F[i, j]; l = np.hypot(*f)
        if l < .05: f = np.array([1., .15]); l = 1.
        f = f/l; n = int(long*r/2)+2; step = max(r*.4, 1.); a = _trace(m, F, float(j), float(i), f[0], f[1], step, int(n*rng.uniform(.6, 1.1)), r*over); b = _trace(m, F, float(j), float(i), -f[0], -f[1], step, int(n*rng.uniform(.6, 1.1)), r*over); p = np.array(b[::-1]+a[1:], float)
        if len(p) < 2: p = np.array([[j-f[0]*r*.6, i-f[1]*r*.6], [j+f[0]*r*.6, i+f[1]*r*.6]])
        _rub(left, p, r*1.02); out.append((p[::2 if len(p) > 6 else 1]*q+[x0, y0] if len(p) > 1 else p, r*q*2.15))
    return out


def _parts(v):
    """All that is made of one stuff, from the furthest to the nearest"""
    ids = [i for i in np.unique(v.what) if i > 0]; return sorted(ids, key=lambda i: np.median(v.D[v.what == i]))


def _planes(v, m, soft):
    """Where it is light, and where it is in the shade, in large flat pieces"""
    f = gaussian_filter(np.where(m, v.tone, 0), soft)/(gaussian_filter(m.astype(float), soft)+1e-6); return m & (f > .60), m & (f < .40)


def grass(v, rng, many, tall=4.5, where=None, near=60, far=60, wide=80, lean=.8):
    """Stalks in tufts, bent by the wind: (points on the paper, how far away)"""
    out = []
    for _ in range(many):
        x, y = rng.uniform(-wide, wide), rng.uniform(-near, far); a = 1. if where is None else where(x, y)
        if rng.random() > a: continue
        for _ in range(rng.integers(3, 7)):
            X, Y = x+rng.normal()*1.3, y+rng.normal()*.8; h = tall*rng.uniform(.5, 1.25); l = lean*rng.uniform(.6, 1.3); p = [(X, Y, 0), (X+v.wind[0]*h*l*.35, Y+v.wind[1]*h*l*.35, h*.6), (X+v.wind[0]*h*l, Y+v.wind[1]*h*l, h*.95)]
            q = [v.on(a) for a in p]
            if v.free((X, Y, .3), 1.): out.append((np.array([a[:2] for a in q]), Y))
    return sorted(out, key=lambda q: -q[1])


def shorn(v, stalks):
    """The same stalks, but each ends where it would run across somebody"""
    out = []
    for p, y in stalks:
        t = np.linspace(0, 1, 14)[:, None]; q = (1-t)**2*p[0]+2*t*(1-t)*(2*p[1]-(p[0]+p[2])/2)+t*t*p[2]; a = np.clip(q.astype(int), 0, [v.W-1, v.H-1]); hit = np.nonzero(v.what[a[:, 1], a[:, 0]] > 0)[0]; n = hit[0] if len(hit) else 14
        if n > 5: out.append((q[:n], y))
    return out


def leaves(v, m, rng, size, much=1.):
    """Short touches of the brush where leaves are: most of them at the rim, all combed by the wind"""
    d = distance_transform_edt(m); ys, xs = np.nonzero(m)
    if len(ys) < 20: return []
    n = int(len(ys)/size**2*.55*much)+4; w = np.exp(-d[ys, xs]/(size*1.6))+.12; pick = rng.choice(len(ys), n, p=w/w.sum()); a = v.wind[0], -v.wind[1]*np.sin(np.radians(v.pitch)); out = []
    for i in pick:
        t = np.arctan2(a[1], a[0])+rng.normal()*.55-.15; l = size*rng.uniform(.8, 2.); x, y = xs[i], ys[i]; out.append((np.array([[x-np.cos(t)*l*.4, y-np.sin(t)*l*.4], [x+np.cos(t)*l*.3, y+np.sin(t)*l*.3-l*.12], [x+np.cos(t)*l*.9, y+np.sin(t)*l*.9]]), size*rng.uniform(.45, .8), v.tone[y, x]))
    return out


def _is_leaf(v, i): return v.b.stuff[i-1][1] == 'leaf'


def _is_soft(v, i): return v.b.stuff[i-1][1] in ('face', 'belly', 'f1', 'f2', 'fluff')      # a face runs into the head it is on, and gets no rim


def _seen_part(v, p, by):
    """A long hair ends where it goes behind somebody"""
    if np.linalg.norm(p[-1]-p[0]) < 5: return p
    t = np.linspace(0, len(p)-1, 12); q = np.array([[np.interp(a, range(len(p)), p[:, i]) for i in range(3)] for a in t]); ok = [v.free(a, by) for a in q]; best = (0, 0); at = 0
    for i, o in enumerate(ok+[False]):
        if not o: best = max(best, (i-at, at)); at = i+1
    n, at = best; return p if n == 12 else q[at:at+n] if n > 2 else None


def _things(v, what):
    """Hairs or dabs that one can see"""
    if what == 'hairs':
        eyes = [(np.array(v.on(p)[:2]), r*v.k*1.25) for p, r, *_ in v.b.eyes]; clear = lambda q: all(np.hypot(*(q[0]+(q[-1]-q[0])*t-e)) > r for e, r in eyes for t in (0, .25, .5, .75, 1))      # nothing hangs over an eye
        return [(q, w*v.k, c, np.array(p)) for p, w, c in v.b.hairs if v.free(p[0], v.b.deep) or v.free(p[-1], min(.8, v.b.deep)) for p in [_seen_part(v, p, v.b.deep)] if p is not None for q in [np.array([v.on(a)[:2] for a in p])] if clear(q)]
    out = []
    for p, w, c, n, long in v.b.dabs:
        if v.free(p, .9) and (n is None or (v.B@n)[2] > .08): x, y, _ = v.on(p); out.append((x, y, w*v.k, c, long))
    return out


def faces(paper, v):
    """Eyes and thin lines, last of all: whether one likes somebody hangs on these"""
    k = v.k
    for p, w, c in v.b.pens:
        if v.free(p[len(p)//2], .5): paper.ink(np.array([v.on(q)[:2] for q in p]), max(w*k, 1.), c, press=(.6, 1, .7), dry=.1)
    for p, r, n, shut, glance in v.b.eyes:
        q = v.B@n
        if q[2] < .12 or not v.free(p, .7): continue
        x, y, _ = v.on(p); R = r*k; m = int(R*1.7+3); yy, xx = np.mgrid[int(y)-m:int(y)+m+1, int(x)-m:int(x)+m+1].astype(float); ok = (yy.min() >= 0) and (xx.min() >= 0) and (yy.max() < v.H) and (xx.max() < v.W)
        if not ok: continue
        if shut: paper.ink([(x-R*.95, y-R*.1), (x-R*.4, y+R*.42), (x+R*.4, y+R*.42), (x+R*.95, y-R*.1)], max(R*.34, 1.1), LINE, press=(.6, 1, .6), dry=0); continue
        l = np.hypot(q[0], q[1])+1e-9; ux, uy = q[0]/l, q[1]/l; f = max(q[2], .5); du, dv = ((xx-x)*ux+(yy-y)*uy)/f, -(xx-x)*uy+(yy-y)*ux; a = np.arctan2(dv, du); d = np.hypot(du, dv)/(R*(1+.03*np.sin(3*a+x))); cut = paper.im[int(y)-m:int(y)+m+1, int(x)-m:int(x)+m+1]; soft = 1.1/R
        put = lambda al, c: cut.__setitem__(slice(None), cut*(1-al[..., None])+rgb(c)*al[..., None]); hole = smooth(1+soft, 1-soft, d); put(hole, 0x231A1C)
        gx, gy = glance[0]*R*.25, glance[1]*R*.25; put(hole*.75*smooth(.62, .30, np.hypot(xx-x-gx*1.5-R*.1, yy-y-gy*1.5-R*.52)/R), 0x7A5136)                                      # a warm shine below
        put(hole*smooth(.32+soft, .32-soft, np.hypot(xx-x+R*.36-gx, yy-y+R*.38-gy)/R), 0xFFFBF0); put(hole*.8*smooth(.14+soft, .14-soft, np.hypot(xx-x-R*.4-gx, yy-y-R*.2-gy)/R), 0xFFFBF0)


def _tone_at(v, p): x, y, _ = v.on(p); return v.tone[min(max(int(y), 0), v.H-1), min(max(int(x), 0), v.W-1)]


def _dab(paper, x, y, w, c, long):
    c = rgb(c); l = w*(.35+long); paper.stroke([(x-l*.5, y+w*.06), (x+l*.5, y-w*.06)], w, c, load=1.2, dry=0, tooth=0, streak=.03, soft=.12, pick=0, ragged=.08, press=(1, 1, 1), step=1.)


def gouache(paper, v, ground=(0xCDB077, 0xB8935A, 0xE0C891), shade=0x6F6470, blades=(0xB99A4E, 0xD9BE74, 0x8F7A46), stalks=None, rough=1., least=2.4, sky=None):
    r = paper.rng; k = v.k
    # The ground: a few broad pulls that run out into the paper
    on = v.what == 0; flat = np.zeros_like(v.way); sway = (noise((v.H, v.W), 34*k, r)-.5)*1.1; a = np.arctan2(-v.wind[1]*np.sin(np.radians(v.pitch)), v.wind[0]+1e-9)+sway*np.sin(np.radians(v.pitch)); flat[..., 0] = np.cos(a); flat[..., 1] = np.sin(a)
    if sky is not None:
        body = gaussian_filter((v.what > 0).astype(np.float32), 9*k); f = (body/(body.max()+1e-6)+.5*(noise((v.H, v.W), 26*k, r)-.5) > .3) & (np.cumsum(v.land, 0) == 0)
        for p, b in pulls(f, flat, r, least=6*k, most=17*k, long=6, enough=.93, over=.8): paper.stroke(p+r.normal(size=(1, 2))*k, b, mixed(sky, 0xF2E8D2, .35*r.random()), dry=r.uniform(.5, 1.1), tooth=.45, streak=.06, pick=.15)
    if on.any():
        d = np.hypot((v.gx-0)/(v.gx[on].max()+1e-6), (np.arange(v.H)[:, None]-v.H*.56)/(v.H*.44)); lost = noise((v.H, v.W), v.W/7, r); m = (d+.55*(lost-.5) < .92) & v.land
        for i, (c, e, w) in enumerate(((ground[1], .93, 24*k), (ground[0], .6, 15*k), (ground[2], .3, 9*k))):
            f = m if i == 0 else m & (noise((v.H, v.W), 26*k, r) > (.42 if i == 1 else .62))
            for p, b in pulls(f, flat, r, least=5*k, most=w, long=7, enough=e, over=.9): paper.stroke(p+r.normal(size=(1, 2))*k*.5, b, mixed(c, ground[2-i], .22*r.random()), rgb(c)*r.uniform(.94, 1.06), dry=r.uniform(.5, 1.05), tooth=.4, streak=.12, pick=.2)
        dim = gaussian_filter(v.shadow.astype(np.float32), .9*k) > .42
        for p, b in pulls(dim, flat, r, least=1.6*k, most=7*k, long=5, enough=.95, over=.25): paper.stroke(p, b*1.15, mixed(shade, ground[1], .05+.25*r.random()), dry=r.uniform(.1, .7), tooth=.3, streak=.1, pick=.25, ragged=.7)
    for p, y in stalks or ():
        c = blades[int(r.integers(len(blades)))]; x, yy = np.clip(p[0].astype(int), 0, [v.W-1, v.H-1])
        if v.shadow[yy, x]: c = mixed(c, shade, .55)
        paper.stroke(p, k*r.uniform(.5, .95), c, dry=.5, tooth=.15, press=(.9, .8, .15), ragged=.1, step=2)
    for i in _parts(v):
        m = v.what == i; col = v.b.stuff[i-1][0]; light, mid, dark = three(col); n = m.sum()
        if n < 5: continue
        size = np.sqrt(n); q = max(least, size*.05); lit, low = _planes(v, m, max(size*.035, 1.2)); way = v.way
        small = size < 5*k; leaf = _is_leaf(v, i)
        if small: paper.im[m] = paper.im[m]*.15+mid*.85                                    # so small that one touch says it
        for p, b in pulls(m, way, r, least=max(q*.8, 1.6), most=max(size*.42, 5), enough=.9 if small else .97, over=.12 if small else .35): paper.stroke(p, b*1.06, mid, mixed(mid, dark, .25), dry=.25*rough, tooth=.12, streak=.10, pick=.05 if small else .12, ragged=.1 if small else .3)
        for f, c, e in ((low, dark, .94), (lit, light, .86)):
            if f.sum() > 6:
                for p, b in pulls(f, way, r, least=max(q*.7, 2.4 if small else 1.6), most=max(size*.30, 4), long=14 if small else 9, enough=.75 if small else e, over=.1 if small else .25): paper.stroke(p, b, mixed(c, mid, .14*r.random()), mixed(c, mid, .22), dry=r.uniform(.2, .5) if small else r.uniform(.3, .85)*rough, tooth=.2, streak=.12, pick=.08 if small else .16, ragged=.12 if small else .35)
        if leaf:
            for p, b, t in leaves(v, m, r, 1.5*k): paper.stroke(p, b, mixed(dark, mid, r.random()) if t < .42 else mixed(mid, light, r.random()) if t < .62 else mixed(light, 0xF4E6A8, .35*r.random()), dry=.4, tooth=.15, press=(.7, 1, .3), ragged=.2, step=2, pick=.05)
    for p, w, c, q in _things(v, 'hairs'):
        light, mid, dark = three(c); t = r.random(); paper.stroke(p, max(w, 1.2), light if t > .62 else mid if t > .25 else dark, dry=.35, tooth=.1, press=(.9, .9, .3), ragged=.1, step=2, pick=.05)
    for x, y, w, c, long in _things(v, 'dabs'): _dab(paper, x, y, w, c, long)
    faces(paper, v)


def outline(m, least=14):
    """The rim of a shape as long lines"""
    f = gaussian_filter(m.astype(np.float32), 1.1); up = f > .5; H, W = up.shape; link = {}
    for r, c in np.argwhere(~((up[:-1, :-1] == up[1:, :-1]) & (up[:-1, :-1] == up[:-1, 1:]) & (up[:-1, :-1] == up[1:, 1:]))):
        e = []
        if up[r, c] != up[r, c+1]: e.append((0, r, c))
        if up[r, c+1] != up[r+1, c+1]: e.append((1, r, c+1))
        if up[r+1, c] != up[r+1, c+1]: e.append((0, r+1, c))
        if up[r, c] != up[r+1, c]: e.append((1, r, c))
        for i in range(0, len(e)-1, 2): link.setdefault(e[i], []).append(e[i+1]); link.setdefault(e[i+1], []).append(e[i])
    def place(q): o, r, c = q; a = f[r, c]; b = f[r, c+1] if o == 0 else f[r+1, c]; t = (.5-a)/(b-a); return (c+t, r) if o == 0 else (c, r+t)
    seen = set(); out = []
    for start in sorted(link, key=lambda q: len(link[q])):
        if start in seen: continue
        run = [start]; seen.add(start)
        while True:
            on = [q for q in link[run[-1]] if q not in seen]
            if not on: break
            run.append(on[0]); seen.add(on[0])
        if len(run) >= least:
            p = np.array([place(q) for q in run])
            if np.hypot(*(p[0]-p[-1])) < 3: p = np.vstack([p, p[:1]])
            out.append(p)
    return out


def lines(v, rng, lose=.5):
    """Where a pen would go: the rim of whatever stands in front of something else. (points, how much in the shade)"""
    L = (v.B@v.L)[:2]; L = L/(np.hypot(*L)+1e-9); out = []
    for i in _parts(v):
        m = v.what == i
        for p in outline(m, max(int(1.2*v.k), 9)):
            p = np.c_[gaussian_filter(p[:, 0], 1.2, mode='nearest'), gaussian_filter(p[:, 1], 1.2, mode='nearest')]; t = np.gradient(p, axis=0); n = np.c_[t[:, 1], -t[:, 0]]; n /= np.hypot(*n.T)[:, None]+1e-9
            a = np.clip((p+n*2.6).astype(int), 0, [v.W-1, v.H-1]); b = np.clip((p-n*2.6).astype(int), 0, [v.W-1, v.H-1]); ia = v.what[a[:, 1], a[:, 0]] == i; s = np.where(ia.mean() > .5, -1, 1); n = n*s; o, q = (a, b) if s > 0 else (b, a)
            front = (v.D[q[:, 1], q[:, 0]] > v.D[o[:, 1], o[:, 0]]-.2*v.k) | (v.what[o[:, 1], o[:, 0]] <= 0); dark = -(n@L); own = v.what[o[:, 1], o[:, 0]]; near = abs(v.D[q[:, 1], q[:, 0]]-v.D[o[:, 1], o[:, 0]]) < .45*v.k; soft = np.isin(own, [j for j in range(1, len(v.b.stuff)+1) if _is_soft(v, j)]); front = front & ((own <= 0) | ((not _is_soft(v, i)) & ~(soft & near))); hide = gaussian_filter(rng.random(len(p)), 9); hide = (hide-hide.min())/(np.ptp(hide)+1e-9); keep = front & ~((dark < -.15) & (hide < lose)); bend = np.r_[0, abs(np.diff(np.unwrap(np.arctan2(t[:, 1], t[:, 0]))))]; cut = gaussian_filter(bend, 1.5) > .42
            j = 0
            while j < len(p):
                if not keep[j]: j += 1; continue
                e = j
                while e+1 < len(p) and keep[e+1] and not (cut[e] and e-j > 6): e += 1
                if e-j > 4: out.append((p[j:e+1:3] if e-j > 9 else p[[j, e]], float(dark[j:e+1].mean()), m.sum(), i))
                j = e+1
    return out


def ink(paper, v, ground=(0xD9BE8C, 0xC9A46C), shade=0x8E8896, blades=0x5A4A34, stalks=None, line=1., tint=1., lose=.5):
    r = paper.rng; k = v.k; on = v.what == 0
    if on.any():
        d = np.hypot(v.gx/(v.gx[on].max()+1e-6), (np.arange(v.H)[:, None]-v.H*.56)/(v.H*.44)); f = 1-(d+.7*(noise((v.H, v.W), v.W/5, r)-.5)); top = np.nonzero(v.land.any(1))[0][0]; f = f*smooth(top-2*k, top+v.H*.16, np.arange(v.H))[:, None]; paper.wash(np.where(v.land, f, 0)*1.1, ground[0], .55*tint, edge=.3, bleed=k*5); paper.wash((noise((v.H, v.W), 22*k, r) > .6)*(f > .45)*on, ground[1], .4*tint, edge=.4, bleed=k*2)
        paper.wash(v.shadow, shade, .75, edge=.3, bleed=k*1.2)
    for i in _parts(v):
        m = v.what == i; light, mid, dark = three(v.b.stuff[i-1][0]); n = m.sum(); size = np.sqrt(n)
        if n < 5: continue
        lit, low = _planes(v, m, max(size*.03, 1.2)); off = r.normal(size=2)*k*.18; mm = np.roll(m, (int(off[0]), int(off[1])), (0, 1)); paper.im[m] = paper.im[m]*.25+paper.bare[m]*.75
        over = lambda a, b: np.clip(np.asarray(a)/(np.asarray(b)+1e-3), 0, 1); paper.wash(mm, light, tint, edge=.15, gran=.18); paper.wash(mm & ~lit, over(mid, light), .95*tint, edge=.22, bleed=k*.5); paper.wash(low, over(dark, mid), .85*tint, edge=.25, bleed=k*.6)
        if _is_leaf(v, i):
            for p, b, t in leaves(v, m, r, 1.5*k, .8):
                if r.random() < .6: paper.stroke(p, b, mixed(dark, mid, r.random()), dry=.3, tooth=.1, press=(.7, 1, .3), multiply=True, step=2, pick=0)
                else: paper.ink(p, max(k*.2*line, 1), LINE, press=(.4, 1, .2))
    for p, y in stalks or (): paper.ink(p, k*r.uniform(.12, .3)*line, blades, press=(1, .7, .2))
    for p, w, c, q in _things(v, 'hairs'): paper.stroke(p, max(w, 1.2), rgb(c)*r.uniform(.86, 1.1), dry=.25, tooth=.1, press=(.9, .9, .3), step=2, pick=0); paper.ink(p, max(w*.22*line**.5, .8), mixed(c, LINE, .75)) if r.random() < .3 else None
    for p, dark, n, i in lines(v, r, lose):
        if _is_leaf(v, i) and r.random() < .55: continue
        w = k*(.20+.34*max(dark+.25, 0))*line*(1 if n > 90*k else .7); a, b = r.uniform(.2, .8), r.uniform(.1, .6); paper.ink(p+r.normal(size=(1, 2))*k*.06, max(w, 1.1), LINE, press=(a, 1, .8, b), dry=r.uniform(.1, .5))
    # A few strokes in the shade, along the form
    for i in _parts(v):
        m = v.what == i; size = np.sqrt(m.sum()); _, low = _planes(v, m, max(size*.03, 1.2))
        if low.sum() < 30*k: continue
        for p, b in pulls(low, v.way, r, least=k*.9, most=k*1.5, long=11, enough=.42, over=.2)[:26]: paper.ink(p, max(k*.16*line, 1), LINE, press=(.3, 1, .2), load=.9)
    for x, y, w, c, long in _things(v, 'dabs'): _dab(paper, x, y, w, c, long)
    faces(paper, v)


def chalk(paper, v, stalks=None, loud=(), white=0xF3E9D6, black=0x1F1B1D, strong=1.):
    """loud: the colours that keep theirs"""
    r = paper.rng; k = v.k; on = v.what == 0
    if on.any():
        d = np.hypot(v.gx/(v.gx[on].max()+1e-6), (np.arange(v.H)[:, None]-v.H*.56)/(v.H*.44)); m = (d+.6*(noise((v.H, v.W), v.W/6, r)-.5) < .8) & v.land
        for p, b in pulls(m & (noise((v.H, v.W), 24*k, r) > .5), v.way, r, least=4*k, most=9*k, long=7, enough=.6, over=.9): paper.chalk(p, b, white, load=r.uniform(.30, .46))
        for p, b in pulls(v.shadow, v.way, r, least=1.4*k, most=9*k, long=7, enough=.93, over=.5): paper.chalk(p, b, black, load=.74)
    for p, y in stalks or (): paper.chalk(p, k*r.uniform(.5, .9), white if r.random() < .6 else black, load=.8, press=(.9, .8, .3))
    for i in _parts(v):
        m = v.what == i; col = v.b.stuff[i-1][0]; light, mid, dark = three(col); g = float(mid@[.3, .6, .1]); n = m.sum(); size = np.sqrt(n)
        if n < 5: continue
        lit, low = _planes(v, m, max(size*.035, 1.2)); own = col in loud; paper.im[m] = paper.im[m]*.25+paper.bare[m]*.75
        if own:
            for p, b in pulls(m, v.way, r, least=2, most=max(size*.35, 5), enough=.97): paper.chalk(p, b, mid, load=1.05, tooth=.6)
        elif g < .62:
            for p, b in pulls(m & ~lit, v.way, r, least=2, most=max(size*.4, 5), enough=.95, over=.2): paper.chalk(p, b, black, load=.72+.34*(1-g), tooth=.8)
        else:
            for p, b in pulls(m, v.way, r, least=2, most=max(size*.4, 5), enough=.9, over=.1): paper.chalk(p, b, white, load=.95, tooth=.6)
        if size < 3*k: continue
        for p, b in pulls(low, v.way, r, least=2, most=max(size*.3, 4), enough=.93, over=.15): paper.chalk(p, b, black, load=1.05, tooth=.7)
        for p, b in pulls(lit, v.way, r, least=2, most=max(size*.26, 4), enough=.8, over=.1): paper.chalk(p, b, white if not own else light, load=.55+.5*g, tooth=.75)
        if _is_leaf(v, i):
            for p, b, t in leaves(v, m, r, 1.7*k, .8): paper.chalk(p, b*1.1, white if t > .55 and r.random() < .8 else black, load=.95, tooth=.6, press=(.7, 1, .3))
    for p, w, c, q in _things(v, 'hairs'): paper.chalk(p, max(w, 1.4), three(c)[1] if c in loud else (white if r.random() > .4 else black), load=1., press=(1, .9, .4))
    for p, dark, n, i in lines(v, r, .7):
        if dark > .05: paper.chalk(p, max(k*.34*strong, 1.6), black, load=1.05, tooth=.6)
    for x, y, w, c, long in _things(v, 'dabs'): _dab(paper, x, y, w, c, long)
    faces(paper, v)
