"""The first way: her wrap. Grey felt outside, and inside the red lining into which she has sewn the land while there still was water."""
from common import *

FELT, LINING = rgb(96, 100, 110), rgb(142, 56, 44)
LINEN, WAX, LEAF, DARK, INK = rgb(240, 222, 184), rgb(255, 200, 84), rgb(70, 160, 116), rgb(70, 22, 30), rgb(34, 58, 126)


class Sewn:
    """A cloth: its colour, its height, and what is sewn onto it. `u`: one thread's width in pixels."""
    def __init__(self, shape, u, colour, seed, weave=1.):
        self.shape, self.u = shape, u; h, w = shape; self.rng = np.random.default_rng(seed); y, x = np.mgrid[0:h, 0:w].astype(F)
        fluff = cloud(shape, 5*u, seed, 3); self.fluff = fluff; worn = cloud(shape, 380*u, seed+1, 4); bend = 1.5*u*cloud(shape, 60*u, seed+2, 2)
        twill = np.sin((x+y*.9+bend)*2*np.pi/(3.4*u)) * .5 + .28*np.sin((x-y+bend)*2*np.pi/(1.9*u))
        hair = cloud(shape, 13*u, seed+5, 3)*(1-weave)                 # felt has no threads: it is matted wool
        self.base = colour*(1 + (.085*twill*weave + .07*fluff + .10*worn + .10*hair)[..., None]); self.high = (.30*twill*weave + .5*fluff + 1.1*hair)*u*.5
        self.soft = 1.0 + .10*cloud(shape, 700*u, seed+3, 2)           # how it lies: wide soft waves
        self.top = np.zeros(shape, F); self.thread = np.zeros((*shape, 3), F); self.on = np.zeros(shape, F)

    def crease(self, line, wide, deep=.22):
        """Where it has been folded for years. A light side and a dark one."""
        h, w = self.shape; y, x = np.mgrid[0:h, 0:w].astype(F); (a, b), (c, d) = line; n = np.hypot(c-a, d-b)
        s = ((x-a)*(d-b) - (y-b)*(c-a))/n + 5*self.u*cloud(self.shape, 160*self.u, int(a+b)+3, 2); self.soft += deep*(np.exp(-((s+wide*.45)/wide)**2) - np.exp(-((s-wide*.45)/wide)**2))
        self.base *= (1 + .10*np.exp(-(s/(wide*.22))**2))[..., None]

    def patch(self, mask, colour, seed=4, lift=.9):
        """A piece of other cloth sewn on. `mask` from 0 to 1."""
        u = self.u; m = nd.gaussian_filter(mask.astype(F), .6*u); m = smooth(.35, .65, m + .12*self.fluff); h, w = self.shape; y, x = np.mgrid[0:h, 0:w].astype(F)
        plain = .5*np.sin(x*2*np.pi/(2.1*u))*np.sin(y*2*np.pi/(2.1*u)); tone = 1 + .10*plain + .08*cloud(self.shape, 70*u, seed, 4) + .05*self.fluff
        self.base = mix(self.base, colour*tone[..., None], m[..., None]); self.high = mix(self.high, .35*plain*u, m) + lift*u*nd.gaussian_filter(m, .8*u)

    def stitch(self, a, b, wide, colour, lift=1., seed_tone=.10):
        """One stitch of wool from a to b: it comes out, lies on the cloth, and goes in again."""
        u = self.u; r = wide/2; n = max(np.hypot(b[0]-a[0], b[1]-a[1]), 1e-3); h, w = self.shape
        x0, x1 = int(max(min(a[0], b[0])-r-2, 0)), int(min(max(a[0], b[0])+r+3, w)); y0, y1 = int(max(min(a[1], b[1])-r-2, 0)), int(min(max(a[1], b[1])+r+3, h))
        if x1 <= x0 or y1 <= y0: return
        y, x = np.mgrid[y0:y1, x0:x1].astype(F); dx, dy = (b[0]-a[0])/n, (b[1]-a[1])/n; t = (x-a[0])*dx + (y-a[1])*dy; s = -(x-a[0])*dy + (y-a[1])*dx
        e = np.clip(np.maximum(-t, t-n)+r*.8, 0, None); d = np.hypot(s, e)/r; k = np.clip(1-d*d, 0, 1); body = np.sqrt(k); tt = np.clip(t/n, 0, 1); arch = .45 + .55*np.sqrt(np.clip(4*tt*(1-tt), 0, 1))
        high = body*arch*r*1.5*lift; old = self.top[y0:y1, x0:x1]; put = (k > .02) & (high > old*.6)
        twist = .5+.5*np.sin((t + s*1.5)*2*np.pi/(wide*.95)); tone = (1 + self.rng.normal(0, seed_tone))*(.74 + .34*twist)
        old[put] = high[put]; self.thread[y0:y1, x0:x1][put] = (colour*tone[..., None])[put]; on = self.on[y0:y1, x0:x1]; on[put] = np.maximum(on, np.clip(k*5, 0, 1))[put]

    def running(self, line, wide, long, gap, colour, lift=1., keep=1., shake=.12):
        """A row of stitches along a line. `keep`: how many of them time has left."""
        p = even(line, long+gap); q = np.diff(p, axis=0)
        for a, v in zip(p, q):
            if self.rng.random() > keep: continue
            j = self.rng.normal(0, shake*wide, 4); f = long/(long+gap); self.stitch((a[0]+j[0], a[1]+j[1]), (a[0]+v[0]*f+j[2], a[1]+v[1]*f+j[3]), wide, colour, lift)

    def chain(self, line, wide, colour, lift=1.):
        """Loops, one out of the other: her line for running water."""
        p = even(line, wide*1.7)
        for a, b in zip(p, p[1:]):
            d = b-a; n = np.array([-d[1], d[0]])*.26
            for s in (1, -1): self.stitch(a, a + d*.62 + n*s*1.3, wide*.42, colour, lift); self.stitch(a + d*.55 + n*s*1.3, b, wide*.42, colour, lift)

    def satin(self, lines, wide, colour, lift=1.):
        """Letters: short stitches side by side across the stroke."""
        for l in lines:
            p = even(l, self.u*1.25); d = np.gradient(p, axis=0) if len(p) > 1 else np.array([[1, 0]]*len(p)); d /= np.maximum(np.hypot(*d.T), 1e-6)[:, None]
            for a, v in zip(p, d):
                n = np.array([-v[1]*.86 + v[0]*.5, v[0]*.86 + v[1]*.5])*wide/2*self.rng.normal(1, .06); self.stitch(a-n, a+n, self.u*1.9, colour, lift, .06)

    def knot(self, x, y, r, colour):
        self.stitch((x-.2*r, y), (x+.2*r, y+.1*r), r*2, colour, 1.2)

    def star(self, x, y, r, colour, middle):
        for i in range(8):
            a = i*np.pi/4 + .2; self.stitch((x+np.cos(a)*r*.25, y+np.sin(a)*r*.25), (x+np.cos(a)*r, y+np.sin(a)*r), self.u*2.3, colour, 1.2)
        self.knot(x, y, r*.30, middle)

    def needle(self, x, y, way, long, wide=None):
        """Her needle of steel. It sticks in the cloth where Taper is, and it points where she looks."""
        u = self.u; h, w = self.shape; way = np.array(way, float)/np.hypot(*way); wide = wide or u*4.2; a = np.array([x, y]) - way*long*.40
        r = int(long+8*u); x0, x1, y0, y1 = max(int(x)-r, 0), min(int(x)+r, w), max(int(y)-r, 0), min(int(y)+r, h); yy, xx = np.mgrid[y0:y1, x0:x1].astype(F)
        def shape(ox, oy):
            t = ((xx-a[0]-ox)*way[0] + (yy-a[1]-oy)*way[1])/long; s = -(xx-a[0]-ox)*way[1] + (yy-a[1]-oy)*way[0]
            half = wide/2*np.where(t < .16, .72+.62*np.sin(np.clip(t/.16, 0, 1)*np.pi)**.7, np.clip((1-t)/.62, 0, 1)**.65); m = np.clip(half-np.abs(s)+.5, 0, 1)*(t > 0)*(t < 1)
            hole = np.clip(wide*.24-np.abs(s)+.5, 0, 1)*(t > .045)*(t < .125); return m*(1-hole), s/np.maximum(half, .5), t
        self.late = getattr(self, 'late', []); shadow = nd.gaussian_filter(shape(3.2*u, 4.2*u)[0], 1.5*u); body, s, t = shape(0, 0)
        light = np.clip(.62 - .55*s*np.sign(way[0]*.6+way[1]*-.8+1e-6)*-1 + .1*np.sin(t*40), .16, 1.)[..., None]; steel = mix(rgb(46, 52, 66), rgb(250, 252, 255), light**1.3)
        self.late.append((slice(y0, y1), slice(x0, x1), shadow, body, steel)); return a + way*long*.085

    def loose(self, line, wide, colour):
        """A thread that lies on the cloth and is not sewn yet."""
        h, w = self.shape; m = strokes(self.shape, [line], wide); shadow = np.roll(nd.gaussian_filter(m, 1.6*self.u), (int(3*self.u), int(2.4*self.u)), (0, 1)); hill = nd.gaussian_filter(m, wide*.25); gy, gx = np.gradient(hill)
        y, x = np.mgrid[0:h, 0:w].astype(F); tone = np.clip(.82 + (-gx-gy)*wide*-.9 + .12*np.sin((x+y)*2*np.pi/(wide*.9)), .35, 1.25); self.late = getattr(self, 'late', []); self.late.append((slice(0, h), slice(0, w), shadow, np.clip(m, 0, 1), colour*tone[..., None]))

    def button(self, x, y, r, sign):
        """A button of horn with its letter cut in, for the button that one presses."""
        h, w = self.shape; q = int(r*1.8); x0, x1, y0, y1 = max(int(x)-q, 0), min(int(x)+q, w), max(int(y)-q, 0), min(int(y)+q, h); yy, xx = np.mgrid[y0:y1, x0:x1].astype(F); d = np.hypot(xx-x, yy-y)/r
        body = np.clip((1-d)*r+.5, 0, 1); shadow = nd.gaussian_filter((np.hypot(xx-x-.16*r, yy-y-.24*r) < r).astype(F), .12*r); rim = np.exp(-((d-.86)/.09)**2)
        side = ((xx-x)*-.55 + (yy-y)*-.75)/r; grain = .5+.5*np.sin((xx*.5+yy*.2)/r*9 + 2*np.sin(yy/r*4)); col = mix(rgb(232, 206, 160), rgb(250, 236, 206), grain[..., None])*(.86+.22*side*rim*1.6 + .10*side)[..., None]
        cut = strokes(self.shape, write(sign, x-L[sign][0]*r*.95/7.4/2, y+r*.47, r*.95, 3, .03)[0], r*.19)[y0:y1, x0:x1]; col = mix(col, rgb(64, 36, 34), cut[..., None]); self.late = getattr(self, 'late', []); self.late.append((slice(y0, y1), slice(x0, x1), shadow, body, col))

    def finish(self, warm=1.):
        u = self.u; high = self.high*(1-self.on) + self.top; gy, gx = np.gradient(high); light = np.array([-.52, -.62, .59])
        k = 1/np.sqrt(gx*gx*.55+gy*gy*.55+1); dot = np.clip((-gx*.74*light[0] - gy*.74*light[1] + light[2])*k, 0, 1.4)/light[2]
        near = nd.gaussian_filter(self.top, 1.7*u); near = np.roll(near, (int(1.1*u), int(.9*u)), (0, 1)); shade = np.clip(1 - .85*np.clip(near-self.top, 0, None)/u, .35, 1)
        col = mix(self.base, self.thread, np.clip(self.on, 0, 1)[..., None]); lit = (.40 + .60*dot)*shade*self.soft
        out = col*(mix(rgb(120, 116, 160), rgb(255, 248, 232), np.clip(lit, 0, 1)[..., None])*np.maximum(lit, .25)[..., None])*1.12
        for ys, xs, shadow, body, colour in getattr(self, 'late', []):
            p = out[ys, xs]*(1-.72*shadow[..., None]); out[ys, xs] = mix(p, colour, body[..., None])
        return out


def hachures(land, where, step, u, rng, level):
    """Stitches that run downhill, in rows along the heights: many where it is steep and none where it is flat. Places in the land."""
    n = int(6400/step); y, x = (np.mgrid[0:n, 0:n]+.5)*step; x = (x+rng.uniform(-.5, .5, x.shape)*step).ravel(); y = (y+rng.uniform(-.5, .5, y.shape)*step).ravel()
    for _ in range(3):
        z, gx, gy = land.at(land.z, x, y), land.at(land.gx, x, y), land.at(land.gy, x, y); g2 = gx*gx+gy*gy+1e-4; to = np.round(z/level)*level
        move = np.clip((to-z)/g2, -60/np.sqrt(g2), 60/np.sqrt(g2)); x, y = x+move*gx, y+move*gy
    gx, gy = land.at(land.gx, x, y), land.at(land.gy, x, y); g = np.hypot(gx, gy); ok = (g > .10) & (x > 10) & (x < 6390) & (y > 10) & (y < 6390) & (np.abs(land.at(land.z, x, y)/level % 1 - .5) > .42)
    taken = set(); out = []
    for i in np.nonzero(ok)[0]:
        key = (int(x[i]/step/1.02), int(y[i]/step/1.02))
        if key in taken: continue
        taken.add(key); out.append((x[i], y[i], -gx[i]/g[i], -gy[i]/g[i], g[i]))
    return out


def map_page(land, st, W, H, over, needle=True):
    small = H < 700; u = H/1080*over*(1.0 if not small else 1.35); w, h = W*over, H*over; s = h/(6650. if not small else 6250); cx, cy = (3000, 3290) if not small else (3150, 3250)
    X = lambda x: (np.asarray(x)-cx)*s + w/2; Y = lambda y: (np.asarray(y)-cy)*s + h/2; P = lambda line: np.stack([X(np.asarray(line)[:, 0]), Y(np.asarray(line)[:, 1])], 1)
    c = Sewn((h, w), u, LINING, 21); see = seen(land, st); gy, gx = np.mgrid[0:h, 0:w].astype(F); lx, ly = (gx-w/2)/s+cx, (gy-h/2)/s+cy
    # it has been folded round the jar, twice each way
    for a in (.0, .5): c.crease(((X(40+6500*a), 0), (X(-10+6500*a), h)), 17*u, .17)
    c.crease(((0, Y(2130)), (w, Y(2090))), 17*u, .15); c.crease(((0, Y(4330)), (w, Y(4350))), 17*u, .17)
    # what is high is padded with wool from behind, so light falls on it as on the land
    pad = nd.gaussian_filter(land.z, 3); pad = np.minimum(pad, 260) + np.clip(pad-260, 0, None)*.35; py, px = np.gradient(pad, C); inside = smooth(-900, 500, np.minimum(np.minimum(lx, 6400-lx), np.minimum(ly, 6400-ly)) + 420*cloud((h, w), 1300*s, 31, 2))
    c.soft += inside*np.clip(land.at(-px*.8-py*1.0, lx, ly)*-1.15, -.34, .30) + inside*np.clip(land.at(pad, lx, ly)/2600, -.02, .07)
    c.base *= (1 - .20*smooth(.35, 1.0, np.hypot((gx/w-.48)*1.5, (gy/h-.48)*1.25)))[..., None]
    # the lake: a piece of her blue linen. Years of sun have taken its colour
    lake = (land.at(land.shore, lx, ly) < 0) & (np.abs(lx-3200) < 1500); wet = st['wet']
    blue = rgb(30, 92, 160) if wet else rgb(108, 116, 142); c.patch(lake, blue, lift=.8)
    sea = land.at(land.shore, lx, ly)
    rng = c.rng; step = 5.6*u/s; level = 24 if not small else 30
    for x, y, dx, dy, g in hachures(land, see, step, u, rng, level):
        k = float(land.at(see, x, y)); edge = min(min(x, 6400-x) + 330*np.sin(y/290)+190*np.sin(y/117+1), min(y+330, 6400-y) + 300*np.sin(x/410)+170*np.sin(x/150+2)) + rng.uniform(-240, 240)
        if edge < 330 or rng.random() > .97: continue
        if float(land.at(land.shore, x, y)) < 30: continue
        long = np.clip(level/g*.78*s, 3.5*u, 15*u); lit = np.clip(.5 + .75*(-dx*.55 - dy*.75)*-1*-1, 0, 1)
        if k > .5 + rng.uniform(-.25, .25): col, wide = mix(DARK, LINEN*(1 if not wet else .98), lit), 3.1*u
        else: col, wide = mix(LINING*.66, LINING*1.30, lit), 1.9*u
        a = np.array([float(X(x)), float(Y(y))]); c.stitch(a, a+np.array([dx, dy])*long, wide, col)
    # sand: knots
    n = int(6400/(12*u/s)); q, p = (np.mgrid[0:n, 0:n]+rng.uniform(0, 1, (2, n, n)))*(12*u/s)
    for x, y in zip(p.ravel(), q.ravel()):
        if land.at(land.sand, x, y) > .5 and land.at(see, x, y) > .5 and rng.random() < .8: c.knot(float(X(x)), float(Y(y)), 1.7*u, rgb(236, 186, 92))
    # water: her rows along the shore, and brooks in loops
    old, new = rgb(150, 160, 184), rgb(96, 170, 220)
    turn = np.linspace(0, 2*np.pi, 181); far = np.arange(0, 1400, 8.)[:, None]; ray = land.at(nd.gaussian_filter(land.shore, 1.5), 3200+far*np.cos(turn), 3300+far*np.sin(turn))
    for deep in np.arange(13*u, 560*s, 15*u)/s:
        reach = far[len(far)-1-np.argmax(ray[::-1] < -deep, 0), 0]*(ray.min(0) < -deep); good = reach > 60
        if good.mean() < .3: break
        reach = nd.gaussian_filter1d(reach, 1.5, mode='wrap'); line = np.stack([X(3200+reach*np.cos(turn)), Y(3300+reach*np.sin(turn))], 1)
        for part in np.split(line, np.nonzero(~good)[0]):
            if len(part) > 6: c.running(part[1:], 2.6*u, 9*u, 7*u, new if wet else old, .9, .95 if wet else .55)
    for i, line in enumerate(land.streams):
        out = line[(land.at(land.shore, line[:, 0], line[:, 1]) > 10) & (line[:, 1] < 6330)]
        if len(out) < 4: continue
        if wet: c.chain(P(out), 8.5*u, rgb(74, 150, 210))
        else: c.running(P(out), 4.2*u, 8*u, 6*u, rgb(148, 136, 156), .8, .72)
    # ways of the people, as she knew them, and then the thread of Taper
    for way in land.ways: c.running(P(way), 2.4*u, 6*u, 7*u, rgb(214, 132, 96), .8, .9)
    if st['rested']:                                         # what Taper has seen of the lake: cracks, where she has walked on it
        if not wet:
            pts = np.stack([rng.uniform(2450, 4000, 110), rng.uniform(2200, 4400, 110)], 1); from_, to = cracks(pts); trod = np.concatenate(st['walked'])
            for a, b in zip(from_, to):
                m = (a+b)/2
                if land.at(land.shore, *m) < -30 and (np.hypot(*(m-np.array(st['at']))) < 620 or np.hypot(*(trod-m).T).min() < 260): c.running(np.stack([[X(a[0]), Y(a[1])], [X(b[0]), Y(b[1])]]), 2.5*u, 8*u, 2.5*u, rgb(58, 40, 52))
    if wet:                                                   # green follows the water
        for x, y in zip(rng.uniform(300, 6100, 15000), rng.uniform(500, 6100, 15000)):
            d = float(land.at(land.shore, x, y)); d = min([d] + [float(np.hypot(l[:, 0]-x, l[:, 1]-y).min()) for l in land.streams])
            if d > 45 and rng.random() < np.exp(-d/330) and land.at(see, x, y) > .4:
                a = np.array([float(X(x)), float(Y(y))])
                if rng.random() < .16: c.knot(*a, 2.4*u, LINEN if rng.random() < .6 else WAX)
                else:
                    for lean in (-3, 0, 3): c.stitch(a, a+np.array([lean*u, -7.5*u]), 2.*u, rgb(92, 176, 98) if lean else rgb(60, 142, 92))
    big = 1. if not small else 1.15
    for x, y, turn in CAMP[:3]: house(c, float(X(1500))+(x-1510)*s*1.55*big, float(Y(3600))+(y-3580)*s*1.7*big, 22*u*big, turn, land.at(see, 1500, 3650) > .5)
    if not small:                                            # her own house, from where they set out
        home = P([(-1560, 3560), (-1250, 3790), (-760, 3700), (-380, 3780), (0, 3750)]); house(c, float(X(-1600)), float(Y(3480)), 30*u, 0, True); c.running(swing(home), 5*u, 13*u, 5*u, WAX, 1.15)
    known = lambda p: land.at(see, *p) > .5
    if known(MOUND):
        for i in (-1, 0, 1): c.stitch((X(MOUND[0])+i*9*u, Y(MOUND[1])), (X(MOUND[0])+i*9*u, Y(MOUND[1])-(15-abs(i)*4)*u), 6*u, rgb(150, 158, 176))
    if known(STONE): tree(c, float(X(STONE[0]-60)), float(Y(STONE[1])), 34*u*big, wet); c.patch(np.hypot((gx-X(3010))/(9*u), (gy-Y(800))/(12*u)) < 1, FELT*1.25, 9)
    for i, line in enumerate(st['walked']):
        c.running(P(line), 5.0*u*big, 13*u, 5*u, WAX, 1.15)
    for x, y in st['rested']: c.star(float(X(x)), float(Y(y))+0*u, 15*u*big, rgb(255, 232, 186), rgb(250, 112, 30))
    # a corner of it is still folded over: another land is under it
    if not small: folded(c, w, h, u, X(6900), 23)
    if needle:
        a = np.array([float(X(st['at'][0])), float(Y(st['at'][1]))]); way = np.array(st['look'])/np.hypot(*st['look']); eye = a - way*125*u*.40 + way*125*u*.085
        trail = P(np.concatenate(st['walked'])); end = trail[np.argmin(np.hypot(*(trail-a).T))] if st['rested'] else trail[-1]
        side = np.array([-way[1], way[0]])*26*u; c.loose(swing([end, end*.6+eye*.4+side*.9, eye*.75+end*.25+side*1.1 - way*16*u, eye]), 3.6*u, WAX); c.needle(*a, st['look'], 125*u, 9.5*u)
    return c


def cracks(points):
    from scipy.spatial import Voronoi
    v = Voronoi(points); e = [r for r in v.ridge_vertices if min(r) >= 0]; return [v.vertices[a] for a, _ in e], [v.vertices[b] for _, b in e]


def house(c, x, y, r, turn, known):
    """A house as one sews it: a wall of linen and a roof of straw."""
    u = c.u; wall, roof, line = (LINEN*.95, rgb(226, 160, 70), rgb(64, 28, 34)) if known else (LINING*1.42, LINING*1.2, LINING*.55)
    for i in np.arange(-.72, .73, .16): c.stitch((x+i*r, y), (x+i*r, y-.55*r), .20*r, wall)
    for i in np.arange(0, 1.01, .14): c.stitch((x-(1.05-i*.75)*r, y-(.5+i*.62)*r), (x+(1.05-i*.75)*r, y-(.5+i*.62)*r), .19*r, roof)
    c.stitch((x+.12*r*(1-2*turn), y), (x+.12*r*(1-2*turn), y-.38*r), .22*r, line)
    for a, b in (((-1.1, .5), (-.3, 1.2)), ((-.3, 1.2), (.3, 1.2)), ((.3, 1.2), (1.1, .5)), ((-1.1, .46), (1.1, .46))): c.running(np.array([[x+a[0]*r, y-a[1]*r], [x+b[0]*r, y-b[1]*r]]), 2.2*u, 6*u, 1*u, line)


def tree(c, x, y, r, green):
    bark = rgb(60, 32, 38)
    for a, b, w in (((0, 0), (.05, .6), 5), ((.05, .5), (-.45, 1.05), 3.6), ((.05, .55), (.5, .95), 3.6), ((-.2, .8), (-.15, 1.25), 2.8), ((.25, .75), (.2, 1.3), 2.8), ((.3, .8), (.75, .85), 2.6)): c.stitch((x+a[0]*r, y-a[1]*r), (x+b[0]*r, y-b[1]*r), w*c.u, bark)
    if green:
        for _ in range(46): a, q = c.rng.uniform(0, 6.28), c.rng.random()**.5; c.knot(x+.05*r+np.cos(a)*q*.75*r, y-.98*r+np.sin(a)*q*.45*r, 2.6*c.u, rgb(108, 186, 104) if c.rng.random() < .8 else LINEN)


def folded(c, w, h, u, at, seed):
    """The outside of the wrap, turned over from the right: felt, with the two bands that run along its hem."""
    y, x = np.mgrid[0:h, 0:w].astype(F); edge = at + 26*u*cloud((h, 1), 500*u, seed, 2) + 10*u*np.sin(y/(210*u)); s = x-edge; o = Sewn((h, w), u, FELT, seed, 0.); m = np.clip(s+.5, 0, 1)
    fall = nd.gaussian_filter(m, 13*u); fall = np.roll(fall, (int(4*u), -int(9*u)), (0, 1)); c.soft *= 1-.62*fall*(1-m)
    c.top *= (1-m); c.on *= (1-m); o.soft += .30*np.exp(-((s-10*u)/(11*u))**2) - .22*np.exp(-((s-70*u)/(40*u))**2) + .10*cloud((h, w), 300*u, 3, 2)
    c.base = mix(c.base, o.base, m[..., None]); c.high = mix(c.high, o.high, m); c.soft = mix(c.soft, o.soft, m)
    e = edge[::max(int(6*u), 1), 0]; yy = np.arange(0, h, max(int(6*u), 1))[:len(e)]
    c.running(np.stack([e+9*u, yy], 1), 3.6*u, 11*u, 8*u, LINEN*.92)
    for off, wide, col in ((40, 12, rgb(178, 82, 50)), (58, 5, rgb(222, 196, 142))):
        for a, b in zip(yy, e):
            for q in np.arange(0, 6, 3.2): c.stitch((b+(off-wide/2)*u, a+q*u), (b+(off+wide/2)*u, a+(q+1.6)*u), 3.0*u, col)


def pause(scene, W, H, over, words, title, below, chosen=0):
    """Her wrap lies over the left of the picture, with its outside up. The words are sewn on, and the needle sticks beside the one that is chosen."""
    small = H < 700; u = H/1080*over*(1 if not small else 1.45); w, h = W*over, H*over; k = h/1080; c = Sewn((h, w), u, FELT, 8, 0.); y, x = np.mgrid[0:h, 0:w].astype(F)
    edge = (w*.415 if not small else w*.60) + 30*k*np.sin(y/(230*k)+.6) + 16*k*cloud((h, w), 420*k, 3, 2) - y*.05; m = smooth(-.7, .7, edge-x)
    for a, b in ((.18, .06), (.62, -.05)): c.crease(((w*a*.5, 0), (w*(a*.5+b), h)), 120*k, .15)
    c.soft += .30*np.exp(-((edge-x-12*k)/(12*k))**2) - .16*np.exp(-((edge-x-60*k)/(45*k))**2)
    yy = np.arange(0, h, max(int(5*u), 1)); e = edge[yy, np.clip((edge[yy, w//2]).astype(int), 0, w-1)]
    c.running(np.stack([e-10*u, yy], 1), 3.8*u, 12*u, 8*u, LINEN*.92)
    for off, wide, col in ((44, 14, rgb(186, 84, 50)), (64, 5, rgb(228, 200, 144))):
        for a, b in zip(yy, e):
            for q in np.arange(0, 5, 3.0): c.stitch((b-(off-wide/2)*u, a+q*u), (b-(off+wide/2)*u, a+(q+1.6)*u), 2.9*u, col)
    x0 = w*.085; z = 1 if not small else 1.42; lines, _ = write(title, x0, h*.17, 62*k*z, 4); c.satin(lines, 9.5*u, LINEN)
    lines, _ = write(below, x0+2*k, h*(.17+.062*z**.5), 27*k*z*1.1, 5); c.satin(lines, 4.6*u, LINEN*.80)
    for i, text in enumerate(words):
        yb = h*(.40+.098*i); on = i == chosen; lines, end = write(text, x0 + (34*k*z if on else 0), yb, 41*k*z, 9+i); c.satin(lines, 7*u, WAX if on else LINEN*.93)
        if on: c.running(np.array([[x0+30*k*z, yb+17*k*z], [end+10*k, yb+15*k*z]]), 3.4*u, 10*u, 6*u, WAX); c.needle(x0-16*k, yb-14*k*z, (1, -.10), 100*k*z**.7, 9*k*z)
    for i, (sign, text) in enumerate((('A', 'Choose'), ('B', 'Back'))):
        r = 17*k*z; bx = x0 + r*.6 + i*w*(.125 if not small else .27); c.button(bx, h*.93, r, sign); lines, _ = write(text, bx+r*1.5, h*.93+10*k*z, 24*k*z, 12+i); c.satin(lines, 4.0*u, LINEN*.95)
    out = c.finish(); fall = nd.gaussian_filter(m, 20*k); fall = np.roll(fall, (int(8*k), int(20*k)), (0, 1)); inside = smooth(-.7, .7, edge + 9*k + 7*k*np.sin(y/(90*k)) - x)
    ground = scene*(1-.66*fall[..., None]); lining = LINING*(.62+.25*cloud((h, w), 30*k, 4)[..., None]); return mix(mix(ground, lining, inside[..., None]), out, m[..., None])
