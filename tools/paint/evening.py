"""python tools/paint/evening.py OUT.png: the evening walk. The six have got up beside the stone and trot down to the last mud, in a line, past the camp.

One picture in coloured chalk on dark paper, from the notch in the south where Taper comes into the land. The points of the way, the heights and the place of the eye are those of the plan of
the land: x to the east, y to the south, z over the bottom of the lake. Heights are drawn larger than they are, and whoever walks as well, as a painter does with what matters.
"""
import sys

import numpy as np
from scipy.ndimage import gaussian_filter

from brush import Paper, noise, rgb
from hand import _dab, mixed, pulls
from people import taper
from shape import Bodies, Seen

W, H = 2400, 1230
EYE, LOOK, WIDE, TALL, LEVEL = np.array([2660., 3560., 178.]), np.radians(-15), 1500., 1.45, 455
SUN = 0xFFD08A
STONE, TREE = (3253, 636, 446), (3282, 640, 446)
WALK = [(3253, 636, 434), (3219, 857, 400), (2854, 1053, 330), (2200, 1030, 319), (1712, 1293, 300), (1636, 2000, 262), (1600, 2075, 230), (1722, 2292, 144), (1900, 2520, 84), (2150, 2670, 30), (2420, 2810, 1)]
EDGE = [(-900, 3000), (-200, 2560), (420, 2300), (1000, 2130), (1420, 2030), (1590, 2010), (1690, 1990), (2050, 1900), (2600, 1800), (3050, 1840), (3420, 2060), (3800, 2480), (4100, 3000)]      # the long wall


def at(x, y, z):
    """Where a point of the land lies in the picture, and how large something is there"""
    d = np.array([x-EYE[0], EYE[1]-y]); f = d@[np.sin(LOOK), np.cos(LOOK)]; r = d@[np.cos(LOOK), -np.sin(LOOK)]; f = max(f, 30.); return np.array([W/2+WIDE*r/f, LEVEL-(z-EYE[2])*TALL*WIDE/f]), WIDE/f


def within(poly):
    from PIL import Image, ImageDraw
    im = Image.new('L', (W, H)); ImageDraw.Draw(im).polygon([tuple(p) for p in poly], fill=255); return np.asarray(im) > 0


def fill(p, m, cols, flow, least, most, enough=.95, load=(.8, 1.1), tooth=.6, long=8, over=.3, many=900):
    """Broad chalk, laid side by side. cols: a list, or what a place gets"""
    r = p.rng; way = np.zeros((H, W, 2), np.float32); a = flow+(noise((H, W), 160, r)-.5)*.5 if np.isscalar(flow) else flow; way[..., 0] = np.cos(a); way[..., 1] = np.sin(a)
    for q, b in pulls(m, way, r, least=least, most=most, long=long, enough=enough, many=many, over=over):
        c = cols(*q[len(q)//2, :2]) if callable(cols) else cols[int(r.integers(len(cols)))]; p.chalk(q+r.normal(size=(1, 2))*2, b, c, load=r.uniform(*load), tooth=tooth)


def beast(v, i, g, near, open_=.5):
    """A piece of the heath that has got up. No legs: a torn rim that goes in waves, grass on top, and where others have a face it is hollow"""
    b = Bodies(); l, w, h = ((20, 12, 18), (24, 13, 15), (17, 13, 20), (22, 14, 16), (19, 12, 16), (21, 13, 19))[i]; hump = (-.15, .2, 0, .3, -.3, .1)[i]*l; turf = (0xD3A65C, 0x7E6245, 0x332B39)
    b.ball((hump, 0, h*.42), (min(l*.72, l*.86-hump), w, h*.62), turf, flow=(.35, 0, 1), group='turf'); b.ball((-l*.42, 0, h*.26), (l*.62, w*.86, h*.42), turf, flow=(.35, 0, 1), group='turf'); b.ball((l*.34, 0, h*.36), (l*.5, w*.9, h*.52), turf, flow=(.35, 0, 1), group='turf')
    A = np.linspace(-2.5, 2.5, 19)+np.pi; R = [(np.cos(a)*(l+1), np.sin(a)*(w+1), 2.6+1.5*np.sin(4*a+i*1.7)+g.normal()*.35) for a in A]; b.tube(R, (.5, .95, .8, 1., .5), (0xE6C08A, 0xA17F66, 0x4A3D47), n=36, group='rim')      # one sees where it ends
    c = np.array([l*.86, -1., h*.44]); b.ball(c-[l*.1, 0, 0], (l*.2, w*.62*(.5+open_), h*.36*(.5+open_)), (0x1C1620, 0x130F18, 0x0E0B12), group='hollow'); b.tube([c+[-l*.05-l*.1*abs(np.cos(a)), np.cos(a)*w*.66*(.5+open_), np.sin(a)*h*.39*(.5+open_)] for a in np.linspace(-.5, np.pi+.5, 13)], (.8,), (0xE6C08A, 0xB08E70, 0x54444C), n=20, group='lip')
    for _ in range(9): a = g.uniform(2.2, 4.1); q = np.array([np.cos(a)*(l+1), np.sin(a)*w, 3.]); b.hair([q, q+[-3-g.random()*4, 0, -1.8], q+[-7-g.random()*9, g.normal()*2, -2.2]], .5, 0x2A2028)            # roots trail behind
    for _ in range(230 if near else 130):
        u, t = g.uniform(-1, .72), g.uniform(-1, .7); z = h*(.98-.5*abs(u-hump/l)**1.8)*np.sqrt(max(1-t*t*.85, .05)); q = np.array([u*l*.95, t*w*.95, z]); s = g.uniform(3.5, 8); lit = np.clip(.62-.5*u+.25*g.normal(), 0, 1); b.hair([q, q+[s*.12-v, 0, s*.55], q+[s*.6-2*v, g.normal(), s*.8]], .62, mixed(0x5A4840, 0xF6D08C, lit))
    return b


def put(p, b, x, y, z, big, yaw=0, light=(-.93, -.15, .32), pitch=9, rough=1.):
    """Somebody at a place of the land, painted in chalk with the last sun from the left"""
    (X, Y), k = at(x, y, z); k *= big; m = int(56*k)+8; c = Bodies(); c.put(0, 0, 0, yaw=yaw)
    for o in b.balls: c.balls.append((c.P(o[0]), c.at[-1][0]@o[1]@c.at[-1][0].T, o[2], c.kind(*b.stuff[o[3]-1]), c.V(o[4])))
    for o in b.limbs: c.limbs.append((c.P(o[0]), c.P(o[1]), o[2], o[3], c.kind(*b.stuff[o[4]-1]), c.V(o[5])))
    for o in b.sheets: c.sheets.append((*[c.P(q) for q in o[:3]], c.V(o[3]), c.kind(*b.stuff[o[4]-1]), c.kind(*b.stuff[o[5]-1]), c.V(o[6])))
    c.hairs = [(np.array([c.P(q) for q in o[0]]), o[1], o[2]) for o in b.hairs]; v = Seen(c, (2*m, 2*m), k, (.5, .62), pitch, light=light, far=0, near=0); off = np.array([X-m, Y-m*1.24]); r = p.rng
    # its shadow is as long as the evening
    for j in range(int(9+k*3)): q = np.linspace(0, 1, 6); e = np.clip(g_(r), -1.4, 1.4); p.chalk(np.c_[X+(-14+3*e*e+q*(70+g_(r)*14-8*e*e))*k, Y+(q*4+e*4.6)*k], max(3.4*k, 2.5), 0x2B2534, load=.95, tooth=.45, press=(1, .8, .3))
    for i in range(1, len(c.stuff)+1):
        w = v.what == i
        if w.sum() < 5: continue
        col = c.stuff[i-1][0]; light_, mid, dark = [rgb(a) if isinstance(a, int) else a for a in (col if isinstance(col, tuple) else (mixed(col, 0xFFD9A0, .35), col, mixed(col, 0x1E1824, .5)))]; size = np.sqrt(w.sum()); t = gaussian_filter(v.tone, max(k*.5, .6))
        for f, cc, e in ((w, dark, .97), (w & (t > .30), mid, .92), (w & (t > .50), light_, .85)):
            if f.sum() > 4:
                for q, wd in pulls(f, v.way, r, least=1.5, most=max(size*.3, 4), long=9, enough=e, over=.12): p.chalk(q+off, wd*1.05, mixed(cc, mid, .15*r.random()), load=1.15, tooth=.35)
    for q, wd, cc in c.hairs:
        a = np.array([v.on(o)[:2] for o in q]); mid_ = q[0]
        if v.free(mid_, 3): p.chalk(a+off, max(wd*k, 1.3), cc, load=1.1, tooth=.3, press=(1, .9, .4))
    return X, Y, k


def g_(r): return float(np.clip(r.normal(), -1.6, 1.6))


def paint(path):
    p = Paper(W, H, 0x5E5360, 11, 1.2); r = p.rng; yy, xx = np.mgrid[0:H, 0:W]; sun = np.array([150., 372.])
    # ---- the sky: warm where the sun goes down, and the wind has combed it
    top = [at(x, y, 300+.02*max(x-1600, 0)+14*np.sin(x*.004))[0] for x, y in EDGE]; heath = [(x, 640-160*np.sin(np.pi*(x+300)/4600), 424+62*np.exp(-((x-3260)/420.)**2)+16*np.sin(x*.0031)+10*np.sin(x*.0083)) for x in range(-2600, 6200, 90)]; sky_line = np.array([at(*q)[0] for q in heath]); sky_line = sky_line[(sky_line[:, 0] > -300) & (sky_line[:, 0] < W+300)]; low = np.interp(np.arange(W), sky_line[:, 0], sky_line[:, 1]); sky = yy < low[None]+6; sun[1] = low[150]-16
    def air(x, y): d = np.hypot((x-sun[0])/1.7, (y-sun[1])*1.5); t = np.clip(d/900+.10*r.normal(), 0, 1); s = np.array([0, .16, .36, .62, 1.]); c = [rgb(q) for q in (0xFFD796, 0xF0AE74, 0xC58F80, 0x8A7890, 0x565672)]; j = min(int(np.searchsorted(s, t, 'right'))-1, 3); u = (t-s[j])/(s[j+1]-s[j]); return c[j]*(1-u)+c[j+1]*u
    fill(p, sky, air, -.02, 9, 62, load=(.85, 1.15), tooth=.5, long=12, many=1500)
    for _ in range(26):
        x, y = r.uniform(-100, W*.9), r.uniform(20, low.min()-40); l = r.uniform(260, 800); q = np.linspace(0, 1, 7); p.chalk(np.c_[x+q*l, y-22*q+8*np.sin(q*3+x)], r.uniform(5, 26), mixed(air(x, y+60), 0xFFE3B8, .42*r.random()), load=r.uniform(.45, .8), tooth=.85, press=(.3, 1, .2))
    for w, c, l in ((120, 0xF9C083, 0), (78, 0xFFDFA6, 0), (62, 0xFFF4D6, 0)): _dab(p, sun[0], sun[1], w, c, 0)
    # ---- the high heath, and the long wall across the whole picture
    T = np.array(top); T = T[np.argsort(T[:, 0])]; edge = np.interp(np.arange(W), T[:, 0], T[:, 1])+4*np.sin(np.arange(W)*.05)*(np.arange(W) % 170 > 60); edge = np.maximum(edge, low+8)
    foot3 = [at(x, y+16, 196-.012*max(x-1600, 0))[0] for x, y in EDGE]; F = np.array(foot3); F = F[np.argsort(F[:, 0])]; foot = np.interp(np.arange(W), F[:, 0], F[:, 1])+7*np.sin(np.arange(W)*.021); glow = lambda x: np.clip(1-abs(x-sun[0])/1500, 0, 1)
    fill(p, (yy >= low[None]) & (yy < edge[None]+4), lambda x, y: mixed(mixed(0x5B4B55, 0x7A5F55, r.random()), 0xE0A062, .5*glow(x)*r.random()), 0., 4, 20, long=14)
    for _ in range(260): x = r.uniform(0, W-1); y = low[int(x)]+r.random()**2*max(edge[int(x)]-low[int(x)], 6); l = r.uniform(7, 22); p.chalk([(x, y), (x+l*.5, y-l*.35), (x+l, y-l*.3)], 1.8, mixed(0x8A6C58, 0xF0B878, glow(x)*r.random()), load=1.)
    wall = (yy >= edge[None]) & (yy < foot[None]); fill(p, wall, (0x2F2836, 0x352D3B, 0x29232F), 0., 10, 50, load=(1.15, 1.3), tooth=.2); fill(p, wall & (noise((H, W), 70, r) > .42), lambda x, y: mixed(mixed(0x2C2633, 0x453A46, r.random()), 0x8E5B4C, .35*glow(x)*r.random()), 1.25, 8, 34, long=4, enough=.7, load=(.8, 1.1), tooth=.6)
    for _ in range(330):                                                                                 # its layers, and every edge that still has some sun
        x = r.uniform(0, W-80); i = int(x); y = edge[i]+r.random()*(foot[i]-edge[i]); l = r.uniform(18, 95); s = (foot[min(i+60, W-1)]-foot[i])/60; p.chalk([(x, y), (x+l*.5, y+s*l*.5+r.normal()), (x+l, y+s*l)], r.uniform(2, 6), mixed(0x5A4B55, 0xE79C66, glow(x)*r.uniform(.1, .9)) if r.random() < .6 else 0x1F1A26, load=.9, tooth=.7)
    for i in range(0, W-40, 34): p.chalk([(i, edge[i]), (i+20, edge[min(i+20, W-1)]-1), (i+44, edge[min(i+44, W-1)])], r.uniform(3, 6), mixed(0x8C6E60, 0xFFC584, .25+.7*glow(i)), load=1.05, tooth=.6)
    # ---- the slope below it, the old shores, and the bed of the lake
    ground = yy >= foot[None]; near = lambda y: np.clip((y-foot.mean())/(H-foot.mean()), 0, 1)
    fill(p, ground, lambda x, y: mixed(mixed(0x6E5A56, 0x8C7262, r.random()), mixed(0xD79A68, 0x4C424E, near(y)), .22+.38*r.random()), .04, 8, 54, long=13, many=1500)
    for k, z in enumerate((150, 118, 90, 66, 44, 26, 12)):                                               # shore below shore, as the water went
        q = np.array([at(2380+np.cos(a)*(330+z*7.5), 2700-np.sin(a)*(150+z*4.1)*(1+.05*np.sin(5*a+k)), z)[0] for a in np.linspace(-.55, 3.7, 46)]); q = q[(q[:, 0] > -500) & (q[:, 0] < W+500) & (q[:, 1] < H+300)]
        for a in range(0, len(q)-4, 3): p.chalk(q[a:a+5]+r.normal(size=(1, 2))*2, 4+k*1.3, mixed(0xC79C78, 0xF1CFA0, r.random()), load=.5+.035*k, tooth=.88); p.chalk(q[a:a+5]+[0, 7+k], 4+k, 0x4A3E4A, load=.5, tooth=.85)
    # ---- the last mud: pale plates round a dark wet heart, and the sky lies in it
    ring = lambda u, n=44: np.array([at(2420+np.cos(a)*130*u*(1+.06*np.sin(3*a)), 2810+np.sin(a)*105*u, 0)[0] for a in np.linspace(0, 2*np.pi, n)])
    fill(p, within(ring(1.12)), (0xC4A88C, 0xD9BE9E, 0xAE9480), .0, 5, 26, load=(1, 1.2), tooth=.4); fill(p, within(ring(.5)), (0x2C2836, 0x37303F), .0, 4, 20, load=(1.1, 1.25), tooth=.3)
    for u in (.62, .78, .95): q = ring(u, 60); [p.chalk(q[a:a+4], 2.2, 0x5C4A50, load=1.) for a in range(0, 56, 4)]
    for a in np.linspace(0, 2*np.pi, 27)[:-1]: A, B = [at(2420+np.cos(a+d)*130*u, 2810+np.sin(a+d)*105*u, 0)[0] for u, d in ((.52, 0), (1.08, .09))]; p.chalk([A, (A+B)/2+r.normal(size=2)*3, B], 2.2, 0x5C4A50, load=1.)
    q = ring(.5); cx, cy = q.mean(0); [p.chalk([(cx-60+j*9, cy-9+j*5), (cx+10+j*3, cy-9+j*5), (cx+62-j*8, cy-8+j*5)], 4, (0xF3B57C, 0xD79A80, 0x9C8194)[j % 3], load=1.05, tooth=.4) for j in range(4)]
    # ---- on the skyline a stone and a tree, and nobody lies there any more
    (X, Y), k = at(*STONE); Y = low[int(X)]+2; p.chalk([(X-4, Y), (X-6, Y-17), (X-5, Y-33)], 17, 0x2A2431, load=1.25, tooth=.2, press=(1, .95, .7)); X += 38
    p.chalk([(X, Y+2), (X-3, Y-20), (X+6, Y-42), (X+20, Y-54)], 7, 0x2A2431, load=1.25, tooth=.2, press=(1, .8, .5))
    for _ in range(34): t = r.uniform(.45, 1); x, y = X+20*t**2, Y-54*t; l = r.uniform(22, 58); p.chalk([(x, y), (x+l*.5, y-l*.22+r.normal()*5), (x+l, y-l*.16+r.normal()*9)], r.uniform(1.4, 3), 0x2A2431, load=1.2, tooth=.25, press=(1, .8, .3))
    # ---- the camp in the lee of the wall. They sit with their backs to the way, and count by ear
    fx, fy = at(1560, 2420, 144)[0]; warm = np.exp(-(((xx-fx)/170.)**2+((yy-fy-6)/46.)**2)); fill(p, (warm > .22) & ground, lambda x, y: mixed(0xB9764C, 0xFFB45E, float(warm[int(np.clip(y, 0, H-1)), int(np.clip(x, 0, W-1))])), 0., 4, 20, load=(.7, 1.05), tooth=.65)
    for x, y, w, h, prow in ((1330, 2330, 88, 40, 1), (1450, 2290, 70, 34, 0), (1610, 2300, 60, 30, 0), (1400, 2440, 74, 34, 1)):
        (a, c), k = at(x, y, 150); k *= 1.35; L, R, T_ = a-w*k/2, a+w*k/2, h*k*TALL*.62; roof = [(L, c), (L+(6 if prow else w*.12*k), c-T_*(.35 if prow else .9)), (R-(2 if prow else w*.12*k), c-T_), (R, c)]
        fill(p, within(roof), (0x3A313C, 0x4A3D44), -.15 if prow else 0., 3, 14, load=(1.1, 1.25), tooth=.3); p.chalk(roof[1:3], 4, 0xE8A870, load=1.1, tooth=.4); p.chalk(roof[:2], 4, 0xFFC98C, load=1.1, tooth=.4); p.chalk([(R-9, c), (R-9, c-13)], 9, 0xFFB862, load=1.2, tooth=.2)
    for i in range(9): q = np.linspace(0, 1, 8); p.chalk(np.c_[fx+q*(150+i*22), fy-20-q**.6*(46+i*5)+6*np.sin(q*5+i)], 5+i*.9, mixed(0xC99A84, 0x857488, r.random()), load=.55, tooth=.85, press=(.4, 1, .4))
    for dx, h in ((-34, 25), (-14, 21), (22, 24), (40, 17)): p.chalk([(fx+dx, fy+11), (fx+dx+1, fy+11-h*.55), (fx+dx+2, fy+11-h)], h*.52, 0x2A222C, load=1.25, tooth=.2, press=(1.1, .9, .6)); p.chalk([(fx+dx+(4 if dx < 0 else -4), fy+8), (fx+dx+(4 if dx < 0 else -4), fy+8-h*.8)], 2.5, 0xFFB866, load=1.1)
    for w, c, h in ((15, 0xF08A3C, 27), (10, 0xFFC25C, 21), (5, 0xFFF0C0, 13)): p.chalk([(fx, fy+4), (fx+2, fy+4-h*.6), (fx+7, fy+4-h)], w, c, load=1.25, tooth=.15, press=(1, .9, .25))
    # ---- the way out of the wall, which people once cut for their water
    c = [np.array([q, edge[int(q)]-1]) for q in (at(1590, 2030, 300)[0][0], at(1680, 2025, 300)[0][0])]+[None]; c = [c[0], c[1], at(1652, 2040, 246)[0], at(1668, 2075, 196)[0], at(1590, 2075, 196)[0], at(1604, 2040, 246)[0]]; fill(p, within(c), (0x17131D, 0x201A26), 1.5, 4, 18, load=(1.2, 1.3), tooth=.2); p.chalk([c[0], c[5], c[4]], 5, 0x8A6A62, load=1.); p.chalk([c[1], c[2], c[3]], 6, 0xF0B47C, load=1.1, tooth=.4)
    way = np.array([at(*q)[0] for q in WALK[6:]]); s = np.linspace(0, len(way)-1, 40); way = np.c_[np.interp(s, np.arange(len(way)), way[:, 0]), np.interp(s, np.arange(len(way)), way[:, 1])]
    for a in range(0, 36, 2): p.chalk(way[a:a+5]+r.normal(size=(1, 2))*2, 7+a*.6, 0xD9B48C, load=.62, tooth=.8)      # they go there every evening, and one sees it
    # ---- five of them, and the sixth has overslept
    D = np.array(WALK[6:], float); d = np.r_[0, np.cumsum(np.hypot(*np.diff(D[:, :2], axis=0).T))]; spot = lambda t: [np.interp(t*d[-1], d, D[:, j]) for j in range(3)]; out = []
    for i, t in enumerate((.03, .25, .44, .63, .85)): x, y, z = spot(t); hop = (10, 3, 5, 2, 6)[i]; out.append(put(p, beast((.5, .3, .6, .3, .5)[i], (4, 2, 1, 5, 3)[i], np.random.default_rng(60+i), t > .3, (.4, .5, .5, .55, .6)[i]), x, y, z+hop, (2.9, 2.95, 3., 3.05, 3.1)[i], yaw=(-50, -34, -28, -26, -24)[i]))
    (X, Y), k = at(3110, 720, 440); Y = low[int(X)]; [p.chalk([(X-28+q*2, Y+4), (X-14+q, Y-13+q*2.6), (X+7-q, Y-15+q*2.6), (X+27-q*2, Y+4)], 9, 0x2A2431, load=1.25, tooth=.2, press=(.7, 1.1, .7)) for q in range(5)]; [p.chalk([(X-18+j*4, Y-10), (X-13+j*4, Y-22-g_(r)*2), (X-7+j*4, Y-24)], 1.8, 0x2A2431, load=1.2, tooth=.2) for j in range(10)]
    # ---- the notch, and Taper in it
    rim = [(W*.50, H+10), (W*.60, H-70), (W*.70, H-118), (W*.80, H-150), (W*.90, H-196), (W+10, H-250), (W+10, H+10)]; fill(p, within(rim), (0x241E2A, 0x2F2732, 0x3A2F38), -.18, 8, 46, load=(1.1, 1.25), tooth=.3)
    for _ in range(210): u = r.random(); x = W*.55+u*W*.45; y = np.interp(x, [q[0] for q in rim[:6]], [q[1] for q in rim[:6]])+r.random()**2*70; l = r.uniform(24, 62); p.chalk([(x, y), (x+l*.2, y-l*.5), (x+l*.8, y-l*.72)], r.uniform(2, 4), mixed(0x4A3C42, 0xF0B97A, r.random()**2), load=1.05, tooth=.4, press=(1, .8, .3))
    b = Bodies(); taper(b, 0, 0, looks=205); k = 7.2; m = 330; v = Seen(b, (m, m), k, (.45, .8), 12, light=(-.9, -.2, .35), far=0, near=0); off = np.array([W*.795-m*.45, H-128-m*.8])
    for i in range(1, len(b.stuff)+1):
        w = v.what == i
        if w.sum() < 5: continue
        col = b.stuff[i-1][0]; L, M, Dk = [rgb(a) if isinstance(a, int) else a for a in (col if isinstance(col, tuple) else (mixed(col, 0xFFD9A0, .3), mixed(col, 0x3A2F3C, .2), mixed(col, 0x1E1824, .6)))]; size = np.sqrt(w.sum())
        for f, cc in ((w, Dk), (w & (v.tone > .34), M), (w & (v.tone > .55), L)):
            if f.sum() > 4: [p.chalk(q+off, wd*1.05, cc, load=1.2, tooth=.25) for q, wd in pulls(f, v.way, r, least=1.6, most=max(size*.35, 4), long=9, enough=.93, over=.1)]
    for q, wd, cc in b.hairs: p.chalk(np.array([v.on(o)[:2] for o in q])+off, max(wd*k, 1.4), cc, load=1.1, tooth=.3) if v.free(q[0], 3) else None
    p.save(path); return p.marks


if __name__ == '__main__': print(paint(sys.argv[1]), 'strokes')
