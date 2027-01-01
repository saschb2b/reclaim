"""The whole world on one sheet, in ink: wide above, deep in the middle, home at its edge, and all rivers end in the air.

After the map "One land" (docs/concepts/one-land-1-painted.jpg): short strokes run downhill, the steeper the denser.
"""
import numpy as np
from scipy.ndimage import gaussian_filter

from brush import Paper, curve, noise
from hand import mixed

W, H = 1836, 1180
CX, CY, R = 1040, 600, 372
SEPIA, FAR, RUST, BLUE, DRY = 0x3A2D26, 0x8296A6, 0x8A4A2E, 0x3E6A94, 0x80644A


def paint(path=None):
    p = Paper(W, H, 0xF0E5CB, 12); r = p.rng; yy, xx = np.mgrid[0:H, 0:W].astype(float); dx, dy = xx-CX, (yy-CY)*1.16; a, d = np.arctan2(dy, dx), np.hypot(dx, dy); wob = sum(k*np.sin(n*a+f) for n, k, f in ((2, .05, 1.), (3, .045, 2.2), (5, .03, .4), (9, .016, 3.), (17, .008, 1.1), (29, .005, 2.)))
    edge = [R*(1-.155*i)*(1+wob*(1+.12*i)+.014*np.sin(7*a+i*2.1)) for i in range(7)]; Z = 26*noise((H, W), 90, r)+10*noise((H, W), 24, r)
    border = np.minimum.reduce([xx/260, (W-xx)/260, yy/190, (H-yy)/170]); mount = np.clip(1-border, 0, 1)**1.3*(.35+1.2*noise((H, W), 120, r)); rough = noise((H, W), 46, r); ridge = 1-np.abs(2*noise((H, W), 70, r)-1)*2.4; Z += mount*(150*np.clip(ridge, 0, 1)+120*rough)
    lake = np.hypot((xx-318)*.82, (yy-640)*1.1)*(1+.1*np.sin(3*np.arctan2(yy-640, xx-318)+1)+.05*np.sin(7*np.arctan2(yy-640, xx-318))); Z -= 26*np.clip((150-lake)/22, 0, 1)+14*np.clip((118-lake)/16, 0, 1)
    for i, e in enumerate(edge): Z -= (105+10*i)*np.clip((e-d)/(17-i), 0, 1)
    # washes first
    p.wash(gaussian_filter(((noise((H, W), 120, r) > .56) & (d > R*1.1)).astype(np.float32), 5), 0xE6CDC0, .55); p.wash((lake < 104).astype(np.float32), 0x9CC4D0, .75); p.wash((d < edge[0]).astype(np.float32), 0xD9DCD8, .55, edge=.1)
    for i, c in ((2, 0xC7D3D6), (4, 0xBBCAD2), (6, 0xAFC2CE)): p.wash((d < edge[i]).astype(np.float32), c, .5, edge=.1)
    sun = np.hypot((xx-1178)/62, (yy-690)/27) < 1; p.wash(sun.astype(np.float32), 0xF3D879, .9, edge=.1); tail = (np.hypot((xx-1100)/90, (yy-716)/20) < 1) & ~sun; p.wash(gaussian_filter(tail.astype(np.float32), 5), 0xB9C98A, .6, edge=0)
    # downhill, the steeper the denser
    gy, gx = np.gradient(gaussian_filter(Z, 1.6)); s = np.hypot(gx, gy); inner = d < edge[0]+6; busy = np.zeros((H, W), bool)
    for b in range(5): busy |= (d < edge[0]+30) & (d > edge[0]-4)
    flow = np.clip(s/3.2, 0, 1); n = 62000; xs, ys = r.integers(6, W-6, n), r.integers(6, H-6, n); keep = r.random(n) < flow[ys, xs]**1.15*(.42+.58*inner[ys, xs])+.02
    for x, y in zip(xs[keep], ys[keep]):
        k = s[y, x]; g = np.array([-gx[y, x], -gy[y, x]])/(k+1e-9); deep = np.clip((R-d[y, x])/R, 0, 1) if inner[y, x] else 0; l = 5+(10+4*inner[y, x])*min(k/4, 1)+r.normal()*1.5
        if k < .25: l = 4; g = np.array([.25*r.normal(), -1])
        b = np.array([x, y])+g*l*.5+r.normal(size=2)*1.1; col = mixed(SEPIA, FAR, deep**.8*.95); q = [(x, y), ((x+b[0])/2-g[1]*.8, (y+b[1])/2+g[0]*.8), (x+g[0]*l, y+g[1]*l)]; p.ink(q, 1.25+.9*min(k/5, 1), mixed(col, 0xF0E5CB, 0 if k > .8 else .3))
    # each lip once more, as one line that now and then is lost
    for i, e in enumerate(edge):
        t = np.linspace(0, 2*np.pi, 500); ei = np.interp(np.arctan2(np.sin(t), np.cos(t)), np.linspace(-np.pi, np.pi, 720), [e[int(np.clip(CY+np.sin(u)*R*(1-.155*i)/1.16, 0, H-1)), int(np.clip(CX+np.cos(u)*R*(1-.155*i), 0, W-1))] for u in np.linspace(-np.pi, np.pi, 720)]); c = np.c_[CX+np.cos(t)*ei, CY+np.sin(t)*ei/1.16]; j = 0
        while j < 498:
            m = int(r.integers(14, 46)); p.ink(c[j:min(j+m, 499)], 2.4-.2*i, mixed(SEPIA, FAR, (i/7)**.8)) if len(c[j:min(j+m, 499)]) > 2 else None; j += m+int(r.integers(0, 3))
    def rim(t): i = int(np.clip(CY+np.sin(t)*R/1.16, 0, H-1)), int(np.clip(CX+np.cos(t)*R, 0, W-1)); e = edge[0][i]; return np.array([CX+np.cos(t)*e, CY+np.sin(t)*e/1.16])
    # rivers: one has water again, the others are dry. All end in the air
    def river(way, t, wet):
        e = rim(t); out = np.array([np.cos(t), np.sin(t)/1.16]); q = curve(list(way)+[tuple(e+out*26), tuple(e)], 4.)[:, :2]; q = q+np.c_[np.sin(np.arange(len(q))*.16)*3.5, np.cos(np.arange(len(q))*.13)*3.5]*np.minimum(1, (len(q)-np.arange(len(q)))/8)[:, None]; nrm = np.gradient(q, axis=0)[:, ::-1]*(1, -1); nrm /= np.linalg.norm(nrm, axis=1)[:, None]+1e-9
        if wet: p.stroke(q, 7, 0x7FB3CC, dry=.1, tooth=.3, press=(.5, 1, 1)); [p.ink(q+nrm*k*3.6, 1.5, BLUE, press=(.6, 1, .9)) for k in (-1, 1)]
        else:
            for k in (-1, 1):
                for j in range(0, len(q)-4, 7): p.ink(q[j:j+5]+nrm[j:j+5]*k*3.2, 1.4, DRY, press=(.6, 1, .6))
        for _ in range(60 if wet else 30):                     # and there it falls, and is thinner and thinner
            f = r.random(); z = e-out*(4+f*74)+r.normal(size=2)*(1.5+10*f)+(0, f*26); p.ink([z, z-out*(11-7*f)+(0, 4)], 2.3-1.5*f, BLUE if wet else DRY, press=(1, 1, .4))
    river([(330, 300), (352, 400), (322, 500), (330, 545)][::1]+[(330, 560)], 0, False) if False else None
    q = curve([(372, 262), (350, 330), (372, 420), (338, 500), (330, 560)], 4.)[:, :2]; p.stroke(q, 6, 0x7FB3CC, dry=.1, tooth=.3); river([(356, 742), (430, 838), (560, 850), (640, 760)], np.pi*.965, True)
    river([(900, 60), (930, 130), (890, 190)], -1.85, False); river([(1560, 110), (1470, 210), (1440, 290)], -.72, False); river([(1780, 690), (1640, 640), (1540, 690)], .12, False); river([(1180, 1120), (1140, 1040), (1190, 990)], 1.25, False)
    # what stands there
    def tree(x, y, c=0xA3A878, s=1.): t = np.linspace(0, 6.6, 9); w = 7*s*(1+.18*np.sin(t*3+x)); f = np.hypot(xx[int(y)-14:int(y)+14, int(x)-14:int(x)+14]-x, yy[int(y)-14:int(y)+14, int(x)-14:int(x)+14]-y) < 6.5*s; p.im[int(y)-14:int(y)+14, int(x)-14:int(x)+14][f] *= mixed(c, 0xFFFFFF, .1); p.ink(np.c_[x+np.cos(t)*w, y+np.sin(t)*w*.9], 1.5, SEPIA, press=(1, 1, 1))
    def woods(x, y, n, w, h, c): [tree(x+r.normal()*w, y+r.normal()*h, c, r.uniform(.8, 1.3)) for _ in range(n)]
    woods(560, 330, 30, 60, 26, 0xA9AC78); woods(190, 480, 16, 24, 40, 0xA9AC78); woods(900, 1040, 34, 90, 24, 0xB59A6C); woods(1330, 1050, 40, 80, 26, 0xB59A6C)
    for _ in range(170): x, y = 800+r.normal()*90, 150+r.normal()*34; p.ink([(x, y), (x+r.normal()*1.5, y-9)], 1.4, 0x6E7A54); r.random() < .3 and p.ink([(x-7, y+2), (x+8, y+2)], 1.2, 0x7E9AA4)
    for _ in range(46): x, y = 1600+r.normal()*80, 830+r.normal()*60; p.ink(curve([(x-22, y+5), (x-4, y-5), (x+20, y+4)]), 1.5, 0x9A7B48); [p.ink([(x+r.normal()*14, y+r.uniform(3, 12)), (x+r.normal()*14, y+r.uniform(3, 12)+1.5)], 1.2, 0xB08F55) for _ in range(0)]
    for _ in range(34):
        x, y = 1480+r.normal()*70, 215+r.normal()*40; w = r.uniform(7, 15); p.ink([(x-w, y), (x-w*.5, y-w*1.1), (x+w*.5, y-w*.9), (x+w, y)], 1.6, SEPIA, press=(1, 1, 1)); p.ink([(x+w*.5, y-w*.9), (x+w*.35, y)], 1.2, SEPIA)
    for i in range(6): t = np.pi*(1.08+.168*i); x, y = 380+np.cos(t)*50, 246+np.sin(t)*26; f = ((xx-x)/10)**2+((yy-y)/7)**2 < 1; f &= yy < y+1; p.im[f] *= mixed(0x6F7C48, 0xFFFFFF, 0); p.ink([(x+np.cos(u)*10, y-np.sin(u)*7) for u in np.linspace(0, np.pi, 6)], 1.7, SEPIA, press=(1, 1, 1))
    p.ink([(380, 246), (378, 226)], 6, 0x3A2A3E, press=(1, 1, .5))
    def hut(x, y, s=1., c=0xB9784A):
        q = np.array([(-11, 0), (-11, -9), (0, -18), (11, -9), (11, 0), (-11, 0)])*s+(x, y); p.stroke([(x-8*s, y-5*s), (x+8*s, y-5*s)], 9*s, 0xE8CFA2, dry=0, tooth=.1); p.stroke([(x-10*s, y-10*s), (x, y-15*s), (x+10*s, y-10*s)], 6*s, c, dry=0, tooth=.1)
        for u, w in zip(q[:-1], q[1:]): p.ink([u, (u+w)/2, w], 1.8, SEPIA, press=(1, 1, 1))
    h = rim(np.pi*1.03); hut(h[0]-34, h[1]-6, 1.5); [p.ink([(h[0]-58+k*9, h[1]+10), (h[0]-58+k*9, h[1]+1)], 1.5, SEPIA) for k in range(6)]; p.ink([(h[0]-60, h[1]+5), (h[0]-8, h[1]+5)], 1.4, SEPIA, press=(1, 1, 1)); [hut(x, y, .8, 0x9A6A4C) for x, y in ((302, 480), (270, 496), (244, 512))]
    for t in (2.35, 2.5, 2.66, 2.84):                           # the harbour: stages over the next wall, and a boat on each rope
        out = np.array([np.cos(t), np.sin(t)/1.16]); m = np.array([CX, CY])+out*R*(.86+.3*wob[int(CY+np.sin(t)*300), int(CX+np.cos(t)*300)]); n_ = np.array([-out[1], out[0]])
        for k in (-1, 1): p.ink([m+n_*k*3.5, m-out*17+n_*k*3.5, m-out*34+n_*k*3.5], 1.6, SEPIA, press=(1, 1, 1))
        for k in range(7): p.ink([m-out*k*5.4-n_*5, m-out*k*5.4, m-out*k*5.4+n_*5], 1.3, RUST, press=(1, 1, 1))
        e = m-out*48; p.stroke([e-n_*10, e, e+n_*10], 6.5, 0xC08552, dry=0, tooth=.1, press=(.3, 1, .3)); p.ink([e-n_*11, e+out*3.5, e+n_*11], 1.5, SEPIA, press=(1, 1, 1)); p.ink([e-n_*11, e-out*3.5, e+n_*11], 1.5, SEPIA, press=(1, 1, 1)); p.ink([m-out*34, (m-out*34+e)/2, e], 1., SEPIA)
    for i in range(5):                                         # nets in the drip
        t = -1.9+i*.2; x, y = CX+np.cos(t)*R*.66, CY+np.sin(t)*R*.6; [p.ink([(x+k*5-12, y-9), (x+k*5-10, y), (x+k*5-12, y+8)], 1., 0x6C7C86, press=(1, 1, 1)) for k in range(5)]; [p.ink([(x-13, y-6+k*6), (x, y-3+k*6), (x+11, y-6+k*6)], 1., 0x6C7C86, press=(1, 1, 1)) for k in range(3)]
    for _ in range(22): u = r.uniform(0, 6.3); k = r.uniform(.2, 1); x, y = 1178+np.cos(u)*52*k, 690+np.sin(u)*20*k; p.ink([(x, y), (x-3, y-5)], 1.3, 0x6E8A3E); p.ink([(x, y), (x+3, y-6)], 1.3, 0x6E8A3E)
    way = curve([(h[0]-10, h[1]+2), (712, 668), (760, 735), (835, 800), (930, 830), (1040, 825), (1130, 770), (1160, 712)], 4.)[:, :2]; way = way[way[:, 0] > h[0]+2]; [p.ink(way[j:j+4], 2, RUST, press=(1, 1, 1)) for j in range(0, len(way)-4, 6)]
    road = curve([(h[0]-60, h[1]+4), (560, 560), (470, 470), (360, 500), (310, 470), (250, 380), (360, 268)], 4.)[:, :2]; [p.ink(road[j:j+4], 1.8, RUST, press=(1, 1, 1)) for j in range(0, len(road)-4, 6)]
    for e in ((14, 3.2), (22, 1.4)): a_, w = e; [p.ink(np.linspace(u, v, 30), w, SEPIA, press=(1, 1, 1), dry=.05) for u, v in (((a_, a_), (W-a_, a_)), ((W-a_, a_), (W-a_, H-a_)), ((W-a_, H-a_), (a_, H-a_)), ((a_, H-a_), (a_, a_)))]
    def say(x, y, t, s=30, head=False, c=SEPIA):
        from brush import letters
        w = letters(s, head).getlength(t); m = np.zeros((H, W), np.float32); m[int(y-s*.55):int(y+s*.6), int(max(x-7, 0)):int(x+w+7)] = .78; m = gaussian_filter(m, 3)[..., None]; p.im = (p.im*(1-m)+np.array((.95, .90, .80))*m).astype(np.float32); p.words(x, y, t, s, c, head)
    say(150, 300, 'The heath', 46, True); say(h[0]-112, h[1]-52, 'Home', 42, True); say(444, 226, 'the stone and the six', 26); say(228, 645, 'the camp’s lake', 26); say(752, 866, '1  the harbour', 30); say(1090, 348, '2  the drip', 30); say(1236, 742, '3  one hour of sun', 30); say(CX-12, CY-6, '?', 64, True, 0x5A6E7E); say(1450, 300, 'later', 26); say(1660, 760, 'later', 26); say(760, 90, 'later', 26); say(1300, 1124, 'later', 26)
    if path: p.save(path)
    return p


if __name__ == '__main__':
    import sys
    print(paint(sys.argv[1]).marks, 'strokes')
