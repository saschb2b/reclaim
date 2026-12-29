"""Rough heaths out of lines: ridges and streams with heights. Draws them from above and through the game's camera.

A scribble for docs/research/maps.md and not a tool of the game: it goes when a land is really drawn. It needs numpy, scipy and Pillow.
    python tools/sketch/lands.py a            # the land a, b or c from above, into .build/shots/scribbles/
    python tools/sketch/lands.py a 3560 3300  # and as bare ground in the game's camera, where she stands there
    python tools/sketch/rise.py               # which rise one sees at all
    python tools/sketch/wide.py               # the same places in a wider picture
"""
import heapq, os, numpy as np
from scipy import ndimage as nd
from PIL import Image, ImageDraw, ImageFont
C = 16            # pixels of the land for a cell
EYE = np.array([199., 379.7094, 374.2880])   # TiltedCamera, for a picture of 398 x 224 whose floor begins at 0, 0
OUT = '.build/shots/scribbles/'
os.makedirs(OUT, exist_ok=True)
ROCK = 1          # 0: steep ground has no colour of its own

def noise(shape, size, seed, octaves=4):
    rng = np.random.default_rng(seed); out = np.zeros(shape); amp = 1.; total = 0
    for o in range(octaves):
        s = max(size / 2**o / C, 1.0); g = rng.random((int(shape[0]/s)+4, int(shape[1]/s)+4))
        yy, xx = np.mgrid[0:shape[0], 0:shape[1]] / s + 1
        out += amp * nd.map_coordinates(g, [yy, xx], order=3, mode='nearest'); total += amp; amp *= .5
    return out/total - .5

def line_field(shape, pts):
    """For every cell: how far to a line, the numbers of its points there (from the third on), and on which side it is (-1: west of a line that goes south)."""
    y, x = (np.mgrid[0:shape[0], 0:shape[1]] + .5) * C
    best = np.full(shape, 1e9); vals = [np.zeros(shape) for _ in pts[0][2:]]; side = np.zeros(shape)
    for a, b in zip(pts, pts[1:]):
        dx, dy = b[0]-a[0], b[1]-a[1]; t = np.clip(((x-a[0])*dx + (y-a[1])*dy) / (dx*dx+dy*dy), 0, 1)
        px, py = x-a[0]-t*dx, y-a[1]-t*dy; d = np.hypot(px, py); near = d < best
        best = np.where(near, d, best); side = np.where(near, np.clip(px/260, -1, 1), side)
        for v, p, q in zip(vals, a[2:], b[2:]): v[near] = (p + (q-p)*t)[near]
    return best, vals, side

smooth = lambda a, b, x: (lambda t: t*t*(3-2*t))(np.clip((x-a)/(b-a), 0, 1))

def build(land):
    w, h = land['size']; shape = (h//C, w//C); y, x = (np.mgrid[0:shape[0], 0:shape[1]] + .5) * C
    far = np.minimum(np.minimum(x, w-x), np.minimum(y, h-y)); loose = smooth(0, 500, far) + .55   # the border wanders in and out
    wx, wy = x + 620*noise(shape, 1500, land['seed']+7, 3)*loose, y + 620*noise(shape, 1300, land['seed']+8, 3)*loose
    z = land['base'](wx, wy) + 26 * noise(shape, 900, land['seed']) + 9 * noise(shape, 220, land['seed']+1)
    bend = 160 * noise(shape, 700, land['seed']+2), 60 * noise(shape, 260, land['seed']+3)
    for pts, west, east in land['ridges']:                 # x, y, height above what is there, on a foot so wide in the west and in the east
        d, (top,), side = line_field(shape, pts); foot = west + (east-west)*smooth(-1, 1, side)
        d = np.maximum(d + bend[0]*.5 + bend[1]*.5, 0); z += top * (1 - smooth(0, 1, d/foot))**1.0
    for cx, cy, rx, ry, top, nose in land.get('dunes', []):  # a parabola of sand, its nose downwind in the east
        u, v = (x-cx)/rx, (y-cy)/ry; r = np.hypot(u, v) + bend[1]/400
        rim = np.exp(-((r-1)/.17)**2) * smooth(-.9, .7, u)
        z += top*rim - nose*np.exp(-(r/.75)**2)
    if 'after' in land: z = land['after'](x, y, z, bend)
    for pts in land['streams']:                            # x, y, height of its bed, half the width of its valley
        d, (bed, wide), side = line_field(shape, pts); d = np.maximum(d + bend[1]*.7 - 18, 0)
        k = smooth(0, 1, d/wide); z = np.where(d < wide, np.minimum(bed + (z-bed)*k, np.maximum(z, bed)), z)
    lake = np.zeros(shape, bool)
    for cx, cy, rx, ry, bed, level in land.get('lakes', []):
        r = np.hypot((x-cx)/rx, (y-cy)/ry) + bend[1]/300 + bend[0]/900
        z = np.where(r < 1.35, bed + (z-bed)*smooth(.55, 1.35, r), z); lake |= (r < 1.3) & (z < level)
    for cx, cy, r, top in land.get('knolls', []): z += top*np.exp(-(np.hypot(x-cx, y-cy)/r)**2*1.6)
    return z, lake & (np.ones(shape, bool))

def drain(z, lake, ends):
    """Priority-Flood: where water goes from everywhere, and how deep it would stand where it should not."""
    h, w = z.shape; filled = z.copy(); done = np.zeros(z.shape, bool); to = np.full(z.shape, -1, np.int64); order = []; heap = []
    for ex, ey in ends:
        i, j = min(int(ey)//C, h-1), min(int(ex)//C, w-1); heapq.heappush(heap, (z[i, j], i, j)); done[i, j] = True
    while heap:
        level, i, j = heapq.heappop(heap); order.append(i*w+j)
        for a, b in ((-1,0),(1,0),(0,-1),(0,1),(-1,-1),(-1,1),(1,-1),(1,1)):
            p, q = i+a, j+b
            if 0 <= p < h and 0 <= q < w and not done[p, q]:
                done[p, q] = True; filled[p, q] = max(z[p, q], level + .01); to[p, q] = i*w+j; heapq.heappush(heap, (filled[p, q], p, q))
    flow = np.ones(h*w); flat = to.ravel()
    for c in reversed(order):
        if flat[c] >= 0: flow[flat[c]] += flow[c]
    return flow.reshape(z.shape), filled - z

def calm(z, wind=1):
    """Lee of a wind that blows to the east: behind a height it is calm for seven times as far as that is high."""
    s = z[:, ::wind].copy()
    for j in range(1, s.shape[1]): s[:, j] = np.maximum(s[:, j], s[:, j-1] - C/7)
    return (s[:, ::wind] - z) > 12

def font(size, bold=False):
    for name in (('segoeuib.ttf', 'DejaVuSans-Bold.ttf') if bold else ('segoeui.ttf', 'DejaVuSans.ttf')):
        try: return ImageFont.truetype(name, size)
        except OSError: pass
    return ImageFont.load_default(size)

def plan(name, land, z, lake):
    k = 5; w, h = land['size']; flow, pond = drain(z, lake, land['ends'])
    zz = nd.zoom(z, C/k, order=1); gy, gx = np.gradient(zz, k); up = np.sqrt(gx*gx+gy*gy+1)
    light = np.clip((.55*gx + .55*gy + .85*1) / up / .85, .25, 1.5)
    stops = [(-60,(96,120,104)),(0,(134,150,104)),(60,(176,176,112)),(130,(206,186,128)),(220,(196,156,112)),(330,(150,130,118)),(480,(196,192,190)),(700,(236,236,238))]
    im = np.stack([np.interp(zz, [s[0] for s in stops], [s[1][c] for s in stops]) for c in range(3)], -1)
    still = nd.zoom(calm(z).astype(float), C/k, order=1)[..., None] > .5
    im = im*(.55+.45*light[..., None]); im = np.where(still & (zz[..., None] < 330), im*.80 + np.array([70,60,130])*.20, im)
    lines = np.floor(zz/24); edge = (lines != np.roll(lines, 1, 0)) | (lines != np.roll(lines, 1, 1)); strong = (np.floor(zz/120) != np.roll(np.floor(zz/120), 1, 0)) | (np.floor(zz/120) != np.roll(np.floor(zz/120), 1, 1))
    im[edge] = im[edge]*.80; im[strong] = im[strong]*.62
    sands = nd.zoom(land['sand'](*(np.mgrid[0:z.shape[0], 0:z.shape[1]][::-1]*C)).astype(float), C/k, order=1) > .5
    im[sands] = im[sands]*.55 + np.array([244,212,130])*.45
    im[nd.zoom(lake.astype(float), C/k, order=1) > .5] = (92,142,176)
    pic = Image.fromarray(np.clip(im, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(pic, 'RGBA')
    wide = nd.maximum_filter(flow, 1)
    for i, j in zip(*np.nonzero((flow > 2600) & ~lake & (z > -40))):
        r = min(1 + flow[i, j]**.5/60, 4); d.ellipse([j*C/k-r, i*C/k-r, j*C/k+r, i*C/k+r], fill=(52,110,160,255))
    for pts in land['streams']:
        c = [(p[0]/k, p[1]/k) for p in curve(pts)]; d.line(c, fill=(40,96,150,255), width=8, joint='curve')
    bad = (pond > 6) & ~lake
    for i, j in zip(*np.nonzero(bad)): d.rectangle([j*C/k, i*C/k, j*C/k+3, i*C/k+3], fill=(40,90,120,60))
    P = lambda pts: [(p[0]/k, p[1]/k) for p in pts]
    for way in land['ways']:
        pts = curve(way); d.line(P(pts), fill=(255,250,232,170), width=8, joint='curve'); d.line(P(pts), fill=(120,74,40,255), width=4, joint='curve')
    for way in land.get('trails', []):
        pts = P(curve(way))
        for a in range(0, len(pts)-2, 4): d.line(pts[a:a+3], fill=(150,40,40,255), width=3)
    for n, (px, py, text) in enumerate(land['places'], 1):
        a, b = px/k, py/k; d.ellipse([a-15, b-15, a+15, b+15], fill=(30,26,34,235), outline=(255,255,255,255), width=2); t = str(n); d.text((a, b-1), t, font=font(18, True), fill='white', anchor='mm')
    a, b = land['places'][0][0]/k, land['places'][0][1]/k
    d.rectangle([a, b-22, a+398/k, b+22], outline=(255,40,40,255), width=2)
    side = 560; sheet = Image.new('RGB', (pic.width+side, max(pic.height, 900)+70), (247,244,238)); sheet.paste(pic, (0, 70)); d = ImageDraw.Draw(sheet)
    way = land['ways'][0]; pts = np.array(curve(way)); long = np.hypot(*np.diff(pts, axis=0).T).sum()
    d.text((16, 14), land['title'], font=font(34, True), fill=(30,26,34)); x0 = pic.width+22; y0 = 76
    every = sum(np.hypot(*np.diff(np.array(curve(q)), axis=0).T).sum() for q in land['ways'])
    facts = f"{w} x {h}, {w*h/1920/1200:.0f} times today's land\n{w/98:.0f} s across, {h/98:.0f} s from north to south\nThe main way: {long/98/60:.1f} minutes without a stop. All ways: {every/98/60:.1f}\nHeights: {z.min():.0f} to {z.max():.0f}. A line for every 24, as high as Taper"
    for line in facts.split('\n'): d.text((x0, y0), line, font=font(19), fill=(60,54,64)); y0 += 27
    y0 += 10
    for n, (_, _, text) in enumerate(land['places'], 1):
        d.ellipse([x0, y0+2, x0+26, y0+28], fill=(30,26,34)); d.text((x0+13, y0+14), str(n), font=font(15, True), fill='white', anchor='mm')
        for line in wrap(text, 52): d.text((x0+36, y0+2), line, font=font(18), fill=(30,26,34)); y0 += 24
        y0 += 7
    y0 += 8
    for colour, text in (((120,74,40), 'way of people'), ((150,40,40), 'way of the pack'), ((52,110,160), 'water, once it runs'), ((150,130,150), 'calm in a west wind (7 times the height)'), ((255,40,40), 'what one picture shows: 4 s wide')):
        d.rectangle([x0, y0+6, x0+26, y0+18], fill=colour); d.text((x0+36, y0), text, font=font(17), fill=(60,54,64)); y0 += 25
    sheet.save(OUT + name + '.png'); far = bad.mean()
    print(name, z.shape, 'all ways', round(every/98), 's', 'main way', round(long/98), 's; water stands where nobody drew it on', f'{far:.1%}', 'calm', f'{calm(z).mean():.0%}')

def wrap(text, n):
    lines = ['']
    for word in text.split(): lines[-1:] = [lines[-1] + ' ' + word] if len(lines[-1]) + len(word) < n else [lines[-1], word]
    return [l.strip() for l in lines]

def curve(pts, n=14):
    p = np.array([q[:2] for q in pts], float); p = np.vstack([2*p[0]-p[1], p, 2*p[-1]-p[-2]]); out = []
    for a, b, c, d in zip(p, p[1:], p[2:], p[3:]):
        for t in np.linspace(0, 1, n, endpoint=False): out.append(.5*(2*b + (c-a)*t + (2*a-5*b+4*c-d)*t*t + (3*b-a-3*c+d)*t**3))
    return [tuple(q) for q in out] + [tuple(p[-2])]

def camera(name, land, z, lake, at, sun, scale=3, wide=1):
    """Bare ground through the eye of the game, which rides on the height of where she stands."""
    W, H = 398*scale, 224*scale; x0, y0 = at[0]-199*wide, at[1]-118*wide
    get = lambda f, x, y: nd.map_coordinates(f, [np.clip(y/C-.5, 0, z.shape[0]-1), np.clip(x/C-.5, 0, z.shape[1]-1)], order=1)
    fine = nd.zoom(noise((90, 160), 220, 5, 4), 1); full = nd.spline_filter(z, order=3)
    zed = lambda x, y: nd.map_coordinates(full, [np.clip(y/C-.5, 0, z.shape[0]-1), np.clip(x/C-.5, 0, z.shape[1]-1)], order=3, prefilter=False)
    ground = float(zed(np.array([at[0]]), np.array([at[1]]))[0])
    v, u = np.mgrid[0:H, 0:W]; u = (u+.5)/scale; v = (v+.5)/scale; fx, fy = floor(u, v); fx, fy = fx*wide, fy*wide; EYE = globals()['EYE']*wide
    dx, dy = fx-EYE[0], fy-EYE[1]; t = np.full(u.shape, .35); hit = np.zeros(u.shape, bool); last = t.copy()
    for s in np.linspace(.35, 1.9, 150):                    # from the eye along each ray: 1 is where it meets a level floor
        px, py, pz = x0+EYE[0]+dx*s, y0+EYE[1]+dy*s, ground+EYE[2]*(1-s); below = pz < nd.map_coordinates(z, [np.clip(py/C-.5, 0, z.shape[0]-1), np.clip(px/C-.5, 0, z.shape[1]-1)], order=1)
        t = np.where(below & ~hit, s, t); hit |= below; 
        if hit.all(): break
    lo, hi = t-.0105, t
    for _ in range(9):
        m = (lo+hi)/2; px, py, pz = x0+EYE[0]+dx*m, y0+EYE[1]+dy*m, ground+EYE[2]*(1-m); b = pz < zed(px, py); hi = np.where(b, m, hi); lo = np.where(b, lo, m)
    px, py = x0+EYE[0]+dx*hi, y0+EYE[1]+dy*hi; e = 6.; gx = (zed(px+e, py)-zed(px-e, py))/(2*e); gy = (zed(px, py+e)-zed(px, py-e))/(2*e)
    grain = (1 if wide == 1 else .5)*nd.map_coordinates(noise((900, 900), 60, 9, 3), [np.abs(py/2) % 899, np.abs(px/2) % 899], order=1); gx += grain*.12
    n = np.stack([-gx, -gy, np.ones_like(gx)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True); s = np.array(sun)/np.linalg.norm(sun)
    dot = np.clip((n*s).sum(-1), 0, 1); pz = zed(px, py); shade = np.ones(u.shape)
    for far in np.geomspace(8, 420, 26): shade = np.minimum(shade, np.clip((pz + 1.5 + far*s[2]/np.hypot(s[0], s[1]) - zed(px+far*s[0]/np.hypot(s[0], s[1]), py+far*s[1]/np.hypot(s[0], s[1])))/5+1, 0, 1))
    sand = land['sand'](px, py)[..., None]; steep = smooth(.55, 1.0, np.hypot(gx, gy))[..., None] * ROCK
    col = np.where(sand, np.array([222,184,112]), np.array([170,146,84])) * (1+.35*grain[..., None]); col = col*(1-steep) + np.array([140,122,104])*steep
    wet = get(lake.astype(float), px, py)[..., None] > .5; col = np.where(wet, np.array([150,132,110]), col)
    lit = np.array([.40,.46,.58])*(.55+.45*n[..., 2:]) + np.array([1.02,.90,.68])*(dot*shade)[..., None]
    pic = Image.fromarray(np.clip(col*lit, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(pic)
    q = lambda x, y, zz: project((x-x0)/wide, (y-y0)/wide, (zz-ground)/wide, scale)
    for (mx, my) in [at] + [(p[0], p[1]) for p in land['places'][1:]]:
        g = float(zed(np.array([mx]), np.array([my]))[0]); a = q(mx, my, g); b = q(mx, my, g+24)
        if -40 < a[0] < W+40 and -40 < a[1] < H+60:
            r = max(5*scale*.9/wide, 3); d.ellipse([a[0]-r, a[1]-r*.6, a[0]+r, a[1]+r*.6], fill=(40,30,30)); d.rounded_rectangle([a[0]-r*.8, b[1], a[0]+r*.8, a[1]], 6, fill=(226,96,40) if (mx, my) == tuple(at) else (110,112,120), outline=(30,20,20), width=2)
    return pic

def floor(u, v):
    """Where the picture shows level ground: the inverse of TiltedCamera::project at height 0, read off that."""
    a, c = M; y = v/(a - c*v); size = EYE_FAR(y); return EYE[0] + (u-199)*size, y
def solve():
    # v = a y/(1 + c y), with 224 -> 224 and 20 -> 15.539
    m = np.linalg.solve(np.array([[224, -224*224.], [20, -20*15.539]]), np.array([224, 15.539])); return m
M = solve()
def EYE_FAR(y):  # how much wider the floor is than its picture in that row: linear in depth, from P(50, 20) -> 57.689 and P(50, 200) -> 23.064
    a, b = 149/(199-57.689), 149/(199-23.064); return a + (b-a)*(y-20)/180
def project(x, y, zz, scale):
    k = EYE[2]/(EYE[2]-zz); fx, fy = EYE[0]+(x-EYE[0])*k, EYE[1]+(y-EYE[1])*k; a, c = M; return (199+(fx-199)/EYE_FAR(fy))*scale, a*fy/(1+c*fy)*scale
