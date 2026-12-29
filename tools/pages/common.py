"""What the three maps share: the land as data, what somebody has seen of it by then, a hand of letters, and small helpers.

A study for the look of the pages and not a tool of the game. It needs numpy, scipy and Pillow. Start it with tools/pages/show.py.
"""
import os, sys
import numpy as np
from scipy import ndimage as nd
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'sketch'))
import lands, sketch
from sketch import C, curve, smooth

F = np.float32
mix = lambda a, b, t: a + (b - a)*t
rgb = lambda *c: np.array(c, F)/255


def cloud(shape, size, seed, octaves=3):
    """Soft noise between about -1 and 1. `size` is that of its largest lumps, in pixels."""
    rng = np.random.default_rng(seed); out = np.zeros(shape, F); amp = 1.; total = 0
    for o in range(octaves):
        s = max(size/2**o, 1.); g = rng.random((int(shape[0]/s)+3, int(shape[1]/s)+3)).astype(F)*2-1
        big = Image.fromarray(g).resize((int(g.shape[1]*s), int(g.shape[0]*s)), Image.BICUBIC)
        a = np.asarray(big, F); y = int(s/2); out += amp*a[y:y+shape[0], y:y+shape[1]]; total += amp; amp *= .55
    return out/total*1.5


def haze(a, s):
    """A wide blur, made small and cheap. `a`: rows, columns, and colours if it has them."""
    f = max(int(s/3), 1)
    if f < 2: return nd.gaussian_filter(a, (s, s, 0)[:a.ndim])
    if a.ndim == 3: return np.stack([haze(a[..., i], s) for i in range(a.shape[2])], -1)
    h, w = a.shape; m = Image.fromarray(a.astype(F)).resize((max(w//f, 2), max(h//f, 2)), Image.BOX); return np.asarray(Image.fromarray(nd.gaussian_filter(np.asarray(m, F), s/f)).resize((w, h), Image.BICUBIC), F)


class Land:
    """Land B out of tools/sketch. Heights and masks are read at any place, in pixels of the land."""
    def __init__(self):
        self.data = lands.LANDS['b']; z, lake = sketch.build(self.data)
        self.size = 6400; self.z = nd.gaussian_filter(z, .8).astype(F); self.lake = (lake & (z < 18)); self.level = 18
        self.lake = nd.binary_opening(self.lake, iterations=2); near = nd.label(self.lake)[0]; self.lake = near == near[200, 185]
        self.shore = (nd.distance_transform_edt(~self.lake) - nd.distance_transform_edt(self.lake)).astype(F)*C   # below 0: in the lake
        gy, gx = np.gradient(nd.gaussian_filter(self.z, 1.2), C); self.gx, self.gy = gx.astype(F), gy.astype(F)
        self.streams = [np.array(curve(s)) for s in self.data['streams']]; self.ways = [np.array(curve(w)) for w in self.data['ways']]
        y, x = (np.mgrid[0:400, 0:400] + .5)*C; self.sand = self.data['sand'](x, y).astype(F)

    def at(self, field, x, y):
        if np.ndim(x) == 0: return float(field[min(max(int(y/C), 0), 399), min(max(int(x/C), 0), 399)])
        return nd.map_coordinates(field, [np.clip(np.asarray(y)/C-.5, 0, 399), np.clip(np.asarray(x)/C-.5, 0, 399)], order=1)


CAMP = [(1430, 3560, 0), (1590, 3500, 1), (1640, 3680, 0), (1400, 3730, 1)]     # x, y, and which way its ridge runs
STONE, MOUND, ISLE, PASS = (2900, 800), (1950, 4450), (3420, 3150), (6200, 2030)


def state(land, which):
    """What has been walked, where she stands, which way she looks, where she has rested. `which`: 0 the first minute, 1 after some hours, 2 when the water is back."""
    a, b, c, d, e = land.ways
    until = lambda w, p: w[:int(np.argmin(np.hypot(w[:, 0]-p[0], w[:, 1]-p[1])))+1]
    since = lambda w, p: w[int(np.argmin(np.hypot(w[:, 0]-p[0], w[:, 1]-p[1]))):]
    if which == 0: return dict(walked=[until(a, (860, 3870))], at=(880, 3872), look=(1, .18), rested=[], ashes=False, wet=False)
    round_south = until(a, (4550, 3200)); isle = since(b, ISLE)
    if which == 1:
        return dict(walked=[round_south, isle[::-1] if False else isle, until(e, (3080, 5790))], at=(3330, 3235), look=(-.75, -.66), rested=[(1500, 3650), (3130, 5150), (4640, 3560)], ashes=False, wet=False)
    return dict(walked=[a, b, c, d, e], at=(4310, 2420), look=(-.80, .60), rested=[(1500, 3650), (3130, 5150), (4640, 3560), (1500, 2060), (3300, 930), (5700, 1900)], ashes=True, wet=True)


def seen(land, st):
    """0 to 1 for each cell: has she seen it with her own eyes? A strip along her way, and a wide round where she stood high."""
    rough = 120*cloud((400, 400), 34, 5, 3); far = np.full((400, 400), 1e9, F); y, x = (np.mgrid[0:400, 0:400] + .5)*C
    for way in st['walked']:
        mask = np.ones((400, 400), bool)
        for a, b in zip(way, way[1:]):
            for t in (0, .5): mask[min(max(int((a[1]+(b[1]-a[1])*t)/C), 0), 399), min(max(int((a[0]+(b[0]-a[0])*t)/C), 0), 399)] = False
        far = np.minimum(far, nd.distance_transform_edt(mask)*C)
    reach = 400 if not st['wet'] else 620
    far -= reach; far = np.minimum(far, np.hypot(x-st['at'][0], y-st['at'][1]) - (430 if st['rested'] else 560))
    if st['rested']: far = np.minimum(far, np.hypot(x-ISLE[0], y-ISLE[1]) - 900)
    return smooth(90, -90, far + rough).astype(F)


# A hand of letters ------------------------------------------------------------------------------
# Each letter is a few strokes of one tool, so a needle, a finger and a thorn can all write it. 'l' goes straight from point to point, 's' swings through them.
# The line is at 0, small letters are 5 high, large ones 7.4. Our own from the first point.
L = {
 'a': (4.9, 's 4.1,4.0 2.6,5.1 .7,3.6 .5,1.5 1.9,-.1 3.5,1.1 4.1,3.2', 'l 4.2,5 4.1,1 4.8,0'),
 'b': (4.8, 'l .7,7.6 .6,.1', 's .6,3.2 2.3,5 4.2,3.5 4.1,1.3 2.4,-.1 .6,1.1'),
 'c': (4.2, 's 3.8,4.0 2.5,5.0 .8,3.9 .5,1.8 1.7,.0 3.0,.1 4.0,1.1'),
 'd': (4.9, 's 4.0,3.4 2.6,5.0 .8,3.8 .5,1.6 1.9,-.1 3.5,.8 4.0,2.4', 'l 4.1,7.6 4.0,1 4.7,0'),
 'e': (4.5, 's .7,2.2 2.4,2.7 3.9,3.7 2.8,5.1 1.0,4.1 .5,2.0 1.7,.0 3.2,.1 4.2,1.2'),
 'f': (3.4, 's 3.4,6.9 2.3,7.6 1.4,6.3 1.3,3.5 1.2,0', 'l .1,4.6 2.9,4.9'),
 'g': (4.9, 's 4.0,3.6 2.5,5.1 .7,3.7 .6,1.7 1.9,.3 3.4,1.1 4.0,2.8', 's 4.1,5 4.1,1.4 3.7,-1.6 2.1,-2.5 .6,-1.6'),
 'h': (4.8, 'l .7,7.6 .6,0', 's .6,2.6 2.2,4.9 3.7,4.4 4.0,2.6 4.1,0'),
 'i': (1.8, 'l .9,5 .9,0', 'l .8,6.9 1.0,7.0'), 'j': (2.4, 's 1.4,5 1.4,1.4 1.2,-1.6 .1,-2.3', 'l 1.4,6.9 1.6,7.0'),
 'k': (4.4, 'l .7,7.6 .6,0', 'l 3.8,4.9 .7,2.1', 'l 1.6,2.9 4.2,0'), 'l': (2.1, 's .8,7.6 .7,4 .8,1 1.8,.1'),
 'm': (7.4, 'l .7,5 .6,0', 's .6,2.6 1.9,4.9 3.2,4.4 3.6,2.6 3.6,0', 's 3.6,2.6 4.9,4.9 6.2,4.4 6.6,2.6 6.7,0'),
 'n': (4.8, 'l .7,5 .6,0', 's .6,2.6 2.2,4.9 3.7,4.4 4.0,2.6 4.1,0'), 'o': (4.9, 's 2.9,5.0 1.1,4.5 .5,2.2 1.6,.1 3.4,.4 4.4,2.7 3.6,4.6 2.4,5.0'),
 'p': (4.8, 'l .7,5 .6,-2.5', 's .6,3.2 2.3,5 4.2,3.5 4.1,1.3 2.4,-.1 .6,1.1'), 'q': (4.8, 's 4.0,3.4 2.6,5.0 .8,3.8 .5,1.6 1.9,-.1 3.5,.8 4.0,2.4', 'l 4.1,5 4.0,-2.5'),
 'r': (3.4, 'l .7,5 .6,0', 's .6,2.6 1.7,4.6 3.3,4.7'), 's': (3.9, 's 3.4,4.2 2.2,5.1 .8,4.2 1.6,2.9 3.0,2.1 3.3,.8 2.0,-.1 .4,.8'),
 't': (3.4, 's 1.4,6.8 1.3,3 1.5,.6 2.5,0 3.3,.5', 'l .2,4.6 3.0,4.9'), 'u': (4.8, 's .7,5 .7,2.0 1.6,.1 3.2,.5 4.0,2.4', 'l 4.1,5 4.1,0'),
 'v': (4.4, 'l .4,5 2.1,.1 4.0,5'), 'w': (6.4, 'l .4,5 1.8,.1 3.2,4.3 4.7,.1 6.0,5'), 'x': (4.4, 'l .5,5 3.9,0', 'l 3.8,5 .4,0'), 'y': (4.4, 'l .4,5 2.3,.5', 'l 4.0,5 1.3,-2.5'), 'z': (4.2, 'l .5,4.9 3.7,4.9 .4,.1 3.8,.1'),
 'A': (6.0, 'l .4,0 3.1,7.5 5.7,0', 'l 1.4,2.4 4.8,2.6'), 'B': (5.4, 'l .8,7.3 .7,0', 's .8,7.3 3.3,7.2 4.2,5.6 3.0,4.0 .9,3.8', 's 1.6,3.8 4.0,3.6 4.9,1.9 3.6,.2 .7,.1'),
 'C': (5.7, 's 5.3,6.1 3.6,7.5 1.4,6.3 .5,3.6 1.4,.8 3.4,-.1 5.4,1.4'), 'D': (6.0, 'l .8,7.3 .7,0', 's .8,7.3 3.6,7.0 5.4,4.4 4.9,1.7 2.9,.1 .7,.1'),
 'E': (4.9, 'l 4.6,7.3 .8,7.3 .7,.1 4.7,.1', 'l .8,3.8 4.0,4.0'), 'G': (6.2, 's 5.4,6.2 3.6,7.5 1.4,6.3 .5,3.6 1.4,.8 3.5,-.1 5.5,1.0 5.6,3.2', 'l 3.6,3.2 6.0,3.2'),
 'F': (4.7, 'l 4.6,7.3 .8,7.3 .7,0', 'l .8,3.8 3.8,4.0'), 'I': (2.0, 'l .9,7.4 .9,0'), 'W': (8.4, 'l .4,7.4 2.2,.1 4.2,5.4 6.2,.1 8.0,7.4'),
 'H': (6.0, 'l .8,7.4 .7,0', 'l 5.2,7.4 5.2,0', 'l .8,3.7 5.2,4.0'), 'L': (4.7, 'l .8,7.4 .7,.1 4.6,.1'), 'M': (7.2, 'l .6,0 1.1,7.4 3.6,2.2 6.2,7.4 6.6,0'), 'N': (6.2, 'l .7,0 .8,7.4 5.4,0 5.4,7.4'),
 'O': (6.8, 's 4.0,7.4 1.7,6.7 .5,3.6 1.7,.6 4.0,.0 6.0,2.4 6.0,5.4 4.2,7.3 3.0,7.4'), 'P': (5.3, 'l .8,7.3 .7,0', 's .8,7.3 3.4,7.2 4.8,5.5 3.7,3.6 .8,3.2'),
 'Q': (6.9, 's 4.0,7.4 1.7,6.7 .5,3.6 1.7,.6 4.0,.0 6.0,2.4 6.0,5.4 4.2,7.3 3.0,7.4', 'l 3.9,2.1 6.6,-.9'), 'R': (5.6, 'l .8,7.3 .7,0', 's .8,7.3 3.4,7.2 4.7,5.6 3.6,3.9 .8,3.6', 'l 2.7,3.7 5.4,0'),
 'S': (5.2, 's 4.7,6.3 3.0,7.5 1.0,6.4 1.7,4.5 3.6,3.4 4.7,1.8 3.2,-.1 .6,1.1'), 'T': (5.6, 'l .3,7.2 5.4,7.4', 'l 2.9,7.3 2.8,0'), 'X': (5.6, 'l .5,7.4 5.2,0', 'l 5.0,7.4 .4,0'), 'Y': (5.4, 'l .4,7.4 2.8,3.6 5.2,7.4', 'l 2.8,3.6 2.7,0'),
 ' ': (2.6,), '?': (4.2, 's .5,6.2 2.0,7.5 3.8,6.3 3.2,4.6 2.0,3.4 1.9,2.0', 'l 1.9,.1 2.0,.2'), ',': (1.7, 'l 1.0,.5 .6,-1.0'), '.': (1.5, 'l .7,.1 .8,.2'),
}


def swing(points, n=8):
    p = np.array(points, float); p = np.vstack([2*p[0]-p[1], p, 2*p[-1]-p[-2]]); out = []
    for a, b, c, d in zip(p, p[1:], p[2:], p[3:]):
        for t in np.linspace(0, 1, n, endpoint=False): out.append(.5*(2*b + (c-a)*t + (2*a-5*b+4*c-d)*t*t + (3*b-a-3*c+d)*t**3))
    return np.array(out + [p[-2]])


def write(text, x, y, size, seed=1, loose=.10, space=.75):
    """The strokes of a text on the line y. `size`: how high a large letter is. Returns them and where the text ends. No two letters are the same."""
    k = size/7.4; rng = np.random.default_rng(seed); out = []
    for sign in text:
        wide, *strokes = L[sign]; lean, lift = rng.normal(0, loose*.25), rng.normal(0, loose*1.2)
        for s in strokes:
            kind, *points = s.split(); p = np.array([[float(v) for v in q.split(',')] for q in points]); p = p + rng.normal(0, loose*.7, p.shape)
            if kind == 's': p = swing(p)
            out.append(np.stack([x + (p[:, 0] + lean*p[:, 1])*k, y - (p[:, 1] + lift)*k], 1))
        x += (wide + space)*k
    return out, x


def even(line, step):
    """The same line with a point every `step`."""
    line = np.asarray(line, float); d = np.r_[0, np.cumsum(np.hypot(*np.diff(line, axis=0).T))]; n = max(int(round(d[-1]/step)), 1); t = np.linspace(0, d[-1], n+1)
    return np.stack([np.interp(t, d, line[:, 0]), np.interp(t, d, line[:, 1])], 1)


def strokes(shape, lines, wide, fill=255):
    """Lines with round ends as a mask from 0 to 1."""
    im = Image.new('L', (shape[1], shape[0])); d = ImageDraw.Draw(im); w = max(int(round(wide)), 1); r = w/2
    for p in lines:
        q = [tuple(v) for v in p]; d.line(q, fill=fill, width=w, joint='curve')
        for a, b in (q[0], q[-1]): d.ellipse([a-r, b-r, a+r, b+r], fill=fill)
    return np.asarray(im, F)/255


def tilt(z, x0, x1, y0, y1, shape, sin, cos, k, top):
    """The land seen at an angle: for each pixel the place of the land that one sees there (y of it, x is straight). `k` pixels for one of the land, `top`: the row of the picture on which y = 0 at height 0 lies.
    z is a function of x and y."""
    h, w = shape; x = x0 + (np.arange(w)+.5)/k; ys = np.arange(y1, y0, -.6/(k*sin)); out = np.full((h, w), np.nan, F)
    X, Y = np.meshgrid(x, ys); Z = z(X, Y); row = Y*sin*k - Z*cos*k + top; low = np.minimum.accumulate(row, 0)
    v = np.arange(h) + .5
    for i in range(w):
        c = -low[:, i]; j = np.searchsorted(c, -v); good = j < len(ys); j = np.minimum(j, len(ys)-1); out[:, i] = np.where(good & (v <= -c[0]), ys[j], np.nan)
    return x, out


def save(a, name, over=2):
    im = Image.fromarray((np.clip(a, 0, 1)*255 + .5).astype(np.uint8)); im = im.resize((im.width//over, im.height//over), Image.LANCZOS)
    os.makedirs(os.path.dirname(name), exist_ok=True); im.save(name); return im
