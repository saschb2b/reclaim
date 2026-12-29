"""The second way: Taper's own. A pane out of a window of her house, blackened over one of her tapers. What she has seen she wipes and scratches free, and the light of the hour falls through it."""
from common import *
from cloth import hachures, cracks

SIN, COS = .62, .80


def soot(shape, u, seed):
    """How much light the soot lets through where nobody has touched it: a little, in feathers, as smoke lays it down."""
    s = cloud(shape, 420*u, seed, 5); y, x = np.mgrid[0:shape[0], 0:shape[1]].astype(F); f = cloud(shape, 90*u, seed+1, 3)
    return np.clip(.030 + .022*s + .012*np.sin(y/(34*u) + 3.5*s + 2*f) + .008*f, .004, 1)


def through(clear, light, u, seed=3):
    """The pane before the light: `clear` 0 to 1, `light` what is behind it."""
    h, w = clear.shape; dirt = cloud((h, w), 26*u, seed, 3); out = light*clear[..., None]; glow = haze(out, 19*u); y, x = np.mgrid[0:h, 0:w].astype(F)
    shine = np.exp(-(((x-y*.55)/w-.10)/.05)**2)*.020 + np.exp(-(((x-y*.55)/w-.19)/.012)**2)*.014
    return out + glow*.16 + rgb(15, 12, 14)*(1+.35*dirt)[..., None]*(1-clear)[..., None] + (shine*(1-clear*.5))[..., None]*rgb(180, 200, 230)


def wax(out, x, y, r, way, u, hot=1.):
    """A drop out of her taper. The one that is still warm runs out into a point: that way she looks. The cold ones say where she has rested."""
    h, w = out.shape[:2]; q = int(r*4.2); x0, x1, y0, y1 = max(int(x)-q, 0), min(int(x)+q, w), max(int(y)-q, 0), min(int(y)+q, h); yy, xx = np.mgrid[y0:y1, x0:x1].astype(F); px, py = (xx-x)/r, (yy-y)/r
    n = np.hypot(*way); t = (px*way[0]+py*way[1])/n; s = (-px*way[1]+py*way[0])/n; long = 2.5 if hot > .5 else 1.0
    wide = np.where(t > 0, np.clip(1-t/long, 0, 1)**.85, np.sqrt(np.clip(1-t*t, 0, 1))); inside = np.clip((wide-np.abs(s))*r+.5, 0, 1)*(t > -1)*(t < long)
    k = np.clip(np.abs(s)/np.maximum(wide, .05), 0, 1); high = np.sqrt(np.clip(1-k*k, 0, 1))*wide; gy, gx = np.gradient(nd.gaussian_filter(high*r, .10*r)); dot = np.clip(.55 - .55*gx - .7*gy, 0, 1.6)
    col = mix(rgb(120, 26, 8), rgb(255, 128, 26), np.clip(.25+.75*high, 0, 1)[..., None])*(.55+.6*dot)[..., None] if hot > .5 else mix(rgb(120, 60, 24), rgb(236, 172, 96), np.clip(.3+.6*high, 0, 1)[..., None])*(.6+.5*dot)[..., None]
    hill = np.exp(-((px+.30)**2+(py+.38)**2)/.035); col = col + hill[..., None]*(.8 if hot > .5 else .35); shadow = nd.gaussian_filter(np.roll(inside, (int(.18*r), int(.12*r)), (0, 1)), .16*r)
    p = out[y0:y1, x0:x1]; p = p*(1-.75*shadow[..., None]); p = p + rgb(255, 120, 30)*(np.exp(-np.maximum(np.hypot(px, py)-1, 0)/1.1)*.26*(hot > .5))[..., None]; out[y0:y1, x0:x1] = mix(p, col, inside[..., None])


def map_page(land, st, W, H, over, scene):
    small = H < 700; w, h = W*over, H*over; u = H/1080*over*(1 if not small else 1.4); k = (.232*over if not small else .0965*over); rng = np.random.default_rng(3)
    x0 = 3200 - w/2/k; top = 150*H/1080*over if not small else 66*over; pad = nd.gaussian_filter(land.z, .7); pad = np.where(pad < 230, pad*1.75, 402+(pad-230)*.62)
    if st['wet']: pad = np.where(land.lake, 31, pad)
    tall = lambda x, y: land.at(pad, x, np.clip(y, 0, 6399))
    xs, gy = tilt(tall, x0, x0+w/k, 0, 6400, (h, w), SIN, COS, k, top); lx = np.broadcast_to(xs, gy.shape); inside = (lx > 0) & (lx < 6400) & np.isfinite(gy); g = np.nan_to_num(gy, nan=-9999.); rim = smooth(0, 520, np.minimum(np.minimum(lx, 6400-lx), np.minimum(g+260, 6400-g)) + 260*cloud((h, w), 260*u, 41, 3) - 60)
    see = seen(land, st); known = np.where(inside, land.at(see, lx, g)*rim, 0).astype(F)
    P = lambda line: (lambda q: np.stack([(q[:, 0]-x0)*k, q[:, 1]*SIN*k - tall(q[:, 0], q[:, 1])*COS*k + top], 1))(np.asarray(line, float))
    def open_(p, q):                                          # can one see that place from here?
        r, c = int(p[1]), int(p[0]); return 0 <= r < h and 0 <= c < w and abs(g[min(r, h-1), c]-q[1]) < 60
    clear = soot((h, w), u, 5)
    # the ground she has seen: wiped with the ball of the hand, not clean
    y, x = np.mgrid[0:h, 0:w].astype(F); streak = nd.gaussian_filter1d(cloud((h, w), 16*u, 8, 3), 26*u, axis=1)*2.6 + .5*cloud((h, w), 130*u, 9, 3)
    hand = np.clip(known*1.25-.12, 0, 1)*np.clip(.20 + .11*streak, .03, .5)
    slope = np.where(inside, land.at(land.gy*.9+land.gx*.55, lx, g), 0); hand *= np.clip(1 - 1.5*slope, .12, 1.75); clear = np.maximum(clear, hand)
    # edges: where one height stands before the next
    jump = np.zeros((h, w), F); jump[:-1] = np.clip(g[1:]-g[:-1], 0, 4000)*(inside[1:]); firm = smooth(16, 70, jump); k_ = nd.maximum_filter(known, int(6*u)); firm = nd.maximum_filter(firm, (max(int(2.2*u), 1), max(int(1.6*u), 1)))
    lines = np.clip(nd.gaussian_filter(firm, .55*u)*1.7, 0, 1)*np.clip(1+.5*cloud((h, w), 26*u, 12, 2), .35, 1); clear = np.maximum(clear, lines*np.clip(k_*1.3, 0, 1)*.96)
    # scratches with a thorn, on the sides that the light meets
    im = np.zeros((h, w), F); short = []; faint = []
    for a, b, dx, dy, s in hachures(land, see, 7.4*u/k, u, rng, 27 if not small else 34):
        if not .5 < land.at(see, a, b) + rng.uniform(-.2, .2): continue
        lit = -dx*.55 + dy*.85; near = min(a, 6400-a, b+260, 6400-b)
        if s < .17 or near < rng.uniform(90, 480): continue
        long = np.clip(22/s, 10*u/k*.5, 26*u/k); q = np.array([[a, b], [a+dx*long, b+dy*long]]); p = P(q)
        if open_(p[0], q[0]) and lit > -.25: (short if lit > .35 else faint).append(p + rng.normal(0, .5*u, (2, 2)))
    clear = np.maximum(clear, .85*strokes((h, w), short, 1.8*u)); clear = np.maximum(clear, .45*strokes((h, w), faint, 1.2*u))
    # water
    lake = np.where(inside, land.at(land.shore, lx, g) < 0, False); sky = np.zeros((h, w), F)
    if st['wet']:
        full = nd.gaussian_filter(lake.astype(F), 1.2*u)*np.clip(.90+.10*streak, .6, 1); sky = np.maximum(sky, full); clear = np.maximum(clear, full)
        rows = [P(np.stack([np.linspace(a, a+l, 12), b + 12*np.sin(np.linspace(0, 7, 12))], 1)) for a, b, l in zip(rng.uniform(2500, 3700, 60), rng.uniform(2300, 4400, 60), rng.uniform(120, 420, 60)) if land.at(land.shore, a, b) < -60 and land.at(land.shore, a+l, b) < -60]
        clear -= .42*nd.gaussian_filter(strokes((h, w), rows, 1.8*u), .4*u)*full
    elif st['rested']:
        clear = np.where(lake, clear*.75, clear); f, t = cracks(np.stack([rng.uniform(2300, 4100, 130), rng.uniform(2000, 4500, 130)], 1))
        c = [P([a, b]) for a, b in zip(f, t) if land.at(land.shore, *((a+b)/2)) < -25 and land.at(see, *((a+b)/2)) > .5]; clear = np.maximum(clear, .80*strokes((h, w), c, 1.7*u))
        shore = np.abs(land.at(land.shore, lx, g)); clear = np.maximum(clear, .55*np.exp(-(shore*k/(1.4*u))**2)*known*inside)
    for s in land.streams:
        s = s[(land.at(land.shore, s[:, 0], s[:, 1]) > -20) & (s[:, 1] < 6390)]; p = P(s); see_ = [land.at(see, *q) > .5 and open_(a, q) for a, q in zip(p, s)]
        bits = [p[i:i+2] for i in range(len(p)-1) if see_[i] and see_[i+1]]
        if st['wet']: m = strokes((h, w), bits, 6*u); clear = np.maximum(clear, m*.95); sky = np.maximum(sky, m)
        else: clear = np.maximum(clear, .55*strokes((h, w), [b + rng.normal(0, 1.5*u, 2) for b in bits], 1.4*u))
    # where she went: the tip of a finger
    for line in st['walked']:
        m = strokes((h, w), [P(even(line, 40))], 6.0*u); clear = np.where(nd.gaussian_filter(m, 2*u) > .06, clear*.35, clear); clear = np.maximum(clear, .94*nd.gaussian_filter(m, .5*u))
    # houses, stones, a tree
    def draw(at, size, polygons, fill=.62):
        nonlocal clear
        o = P([at])[0]; size *= u
        for ring, closed in polygons:
            q = [tuple(o + np.array([a, -b])*size) for a, b in ring]; im = Image.new('L', (w, h)); d = ImageDraw.Draw(im)
            if closed: d.polygon(q, fill=255); m = np.asarray(im, F)/255; clear = np.where(m > .5, fill*closed, clear); q = q + q[:1]
            clear = np.maximum(clear, strokes((h, w), [np.array(q)], 2.0*u))
    big = 1. if not small else 1.12
    if land.at(see, 1500, 3650) > .5:
        for x_, y_, t in CAMP[:3]: hut(draw, (1500+(x_-1510)*1.7, 3620+(y_-3580)*2.0), 21*big)
    if land.at(see, *MOUND) > .5: draw((MOUND[0], MOUND[1]), 15, [([(a-.2, 0), (a-.17, .8-abs(a)*.25), (a+.17, .85-abs(a)*.25), (a+.2, 0)], .9) for a in (-.7, 0, .7)])
    if land.at(see, *STONE) > .5:
        draw((STONE[0]+80, STONE[1]), 21, [([(-.3, 0), (-.27, 1.2), (.1, 1.4), (.32, 1.1), (.3, 0)], .95)]); draw((STONE[0]-90, STONE[1]-20), 38, [([(0, 0), (.05, .6), (-.4, 1.1)], 0), ([(.04, .5), (.45, 1.05), (.8, 1.0)], 0), ([(-.18, .85), (-.12, 1.35)], 0), ([(.25, .8), (.22, 1.4)], 0)])
        if st['wet']: o = P([(STONE[0]-70, STONE[1]-20)])[0] - np.array([0, 42*u]); dots = [o + np.array([np.cos(a), .55*np.sin(a)])*r*32*u for a, r in zip(rng.uniform(0, 6.3, 60), rng.random(60)**.5)]; clear = np.maximum(clear, .9*strokes((h, w), [np.array([q, q+.5]) for q in dots], 5*u))
    if st['wet']:
        tufts = []
        for a, b in zip(rng.uniform(300, 6100, 6000), rng.uniform(500, 6100, 6000)):
            d = min([land.at(land.shore, a, b)] + [float(np.hypot(s[:, 0]-a, s[:, 1]-b).min()) for s in land.streams])
            if d > 50 and rng.random() < np.exp(-d/300) and land.at(see, a, b) > .5:
                p = P([(a, b)])[0]
                if open_(p, (a, b)): tufts += [np.array([p, p+np.array([l*u, -8*u])]) for l in (-3.5, 0, 3.5)]
        clear = np.maximum(clear, .92*strokes((h, w), tufts, 1.5*u))
    # her house, on the pane before this one
    behind = np.asarray(scene.resize((w//16, h//16), Image.LANCZOS).resize((w, h), Image.BICUBIC), F)/255; behind = haze(behind, 90*u); behind = mix(behind.mean(-1, keepdims=True), behind, .55)*rgb(255, 240, 214)
    light = np.clip(behind/behind.mean((0, 1)).max()*.78 + .22, 0, 1.15)*(1.10-.25*np.abs(y/h-.45))[..., None]; light = mix(light, mix(rgb(142, 206, 236), rgb(226, 244, 248), (y/h)[..., None]), sky[..., None])
    lead = 0*x; edges = (-420, 6960) if not small else ()
    if not small:
        cut = (-420-x0)*k; clear = np.where(x < cut, soot((h, w), u, 15), clear); o = np.array([cut*.52, h*.54]); m = np.exp(-(((x-o[0])/(64*u))**2+((y-o[1])/(40*u))**2)**2); clear = np.maximum(clear, m*np.clip(.22+.12*streak, .04, .5))
        def there(at, size, polygons):
            nonlocal clear
            for ring, closed in polygons:
                q = [tuple(o + np.array([a, -b])*size*u) for a, b in ring]; im = Image.new('L', (w, h)); ImageDraw.Draw(im).polygon(q, fill=255); m = np.asarray(im, F)/255; clear = np.where(m > .5, .62*closed, clear); clear = np.maximum(clear, strokes((h, w), [np.array(q + q[:1])], 2.2*u))
        hut(there, None, 34); clear = np.maximum(clear, .94*strokes((h, w), [np.array([[o[0]+6*u, o[1]+4*u], [o[0]+22*u, o[1]+20*u], [cut, o[1]+27*u]])], 6*u)); go = P([(20, 3750)])[0]; clear = np.maximum(clear, .94*strokes((h, w), [np.array([[cut, o[1]+27*u], [(cut+go[0])/2, (o[1]+27*u+go[1])/2+4*u], go])], 6*u))
    out = through(np.clip(clear, 0, 1), light, u)
    for e in edges:                                           # the lead between two panes
        s = (x-(e-x0)*k)/(9*u); m = np.clip((1-np.abs(s))*9*u+.5, 0, 1); body = rgb(74, 78, 88)*(.45+.55*np.clip(1-(s+.35)**2*1.5, 0, 1)+.08*cloud((h, w), 14*u, 6, 3))[..., None]; fall = np.exp(-np.clip(np.abs(s)-1, 0, None)/.7)*.6; out = mix(out*(1-fall)[..., None], body, m[..., None])
    for q in st['rested']: p = P([q])[0]; wax(out, p[0], p[1], 7.5*u*big, (0, 1), u, 0)
    p = P([st['at']])[0]; way = np.array([st['look'][0], st['look'][1]*SIN]); wax(out, p[0], p[1], 15*u*big, way, u, 1)
    return out


def hut(draw, at, size):
    draw(at, size, [([(-.75, 0), (-.75, .55), (.75, .55), (.75, 0)], .7), ([(-1.05, .5), (-.45, 1.2), (.45, 1.2), (1.05, .5)], 1.45), ([(-.1, 0), (-.1, .36), (.16, .36), (.16, 0)], .06)])


def pause(scene, W, H, over, words, title, below, chosen=0):
    small = H < 700; w, h = W*over, H*over; k = h/1080; z = 1 if not small else 1.45; y, x = np.mgrid[0:h, 0:w].astype(F); u = k*z
    clear = soot((h, w), k*1.2, 11); side = smooth(.30, 1.0, x/w + .10*cloud((h, w), 500*k, 4, 4)); clear = clear*1.3 + .30*side*np.clip(1+.5*cloud((h, w), 60*k, 14, 4), .2, 2)
    x0 = w*.10; lines, _ = write(title, x0, h*.19, 74*k*z, 4); put = lambda l, wide, much: nd.gaussian_filter(strokes((h, w), l, wide), .7*k)*np.clip(much + .10*cloud((h, w), 30*k, 7, 2), 0, 1)
    clear = np.maximum(clear, put(lines, 11*u, .97)); lines, _ = write(below, x0+3*k, h*(.19+.068*z**.5), 29*k*z, 5); clear = np.maximum(clear, put(lines, 3.8*u, .85))
    for i, text in enumerate(words):
        yb = h*(.42+.095*i); lines, end = write(text, x0, yb, 42*k*z, 9+i)
        if i == chosen:                                       # wiped free with the flat hand, and the word is what stays black
            a, b = x0-34*k*z, end+30*k*z; swipe = [np.array([[a+18*k*z, yb-36*k*z], [b-30*k*z, yb-39*k*z]]), np.array([[a, yb-15*k*z], [b, yb-17*k*z]]), np.array([[a+10*k*z, yb+5*k*z], [b-12*k*z, yb+3*k*z]])]
            m = nd.gaussian_filter(strokes((h, w), swipe, 27*u), 1.2*k)*np.clip(.92+.35*nd.gaussian_filter1d(cloud((h, w), 9*k, 5, 2), 40*k, axis=1)*2, .5, 1); clear = np.maximum(clear, m); clear *= 1-.96*put(lines, 6.6*u, 1)
        else: clear = np.maximum(clear, put(lines, 5.8*u, .92))
    marks = []
    for i, (sign, text) in enumerate((('A', 'Choose'), ('B', 'Back'))):
        r = 17*k*z; bx = x0 + i*w*(.125 if not small else .27); clear = np.maximum(clear, np.clip((r-np.hypot(x-bx, y-h*.93))+.5, 0, 1)*.93); l, _ = write(sign, bx-L[sign][0]*r*1.05/7.4/2, h*.93+r*.52, r*1.05, 3, .03); clear *= 1-.96*put(l, 3.6*u, 1); l, _ = write(text, bx+r*1.6, h*.93+10*k*z, 25*k*z, 12+i); clear = np.maximum(clear, put(l, 3.6*u, .9))
    pic = np.asarray(scene.resize((w, h), Image.LANCZOS), F)/255; soft = haze(pic, 3*k); wide = haze(pic, 60*k); left = 1-smooth(.38, .62, x/w)
    light = mix(soft*1.25, np.clip(wide*1.15+.34, 0, 1.1), left[..., None]); return through(np.clip(clear, 0, 1), light, k)
