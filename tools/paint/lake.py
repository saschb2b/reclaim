"""python tools/paint/lake.py OUT.png [small]: the evening at the lake, from the game's own eye.

The water is back. Five hills stand at the shore and drink, Taper stands between them, and the sixth is still on its way. A large one takes several goes: call it again until the picture is there.
"""
import sys

import numpy as np
from scipy.ndimage import gaussian_filter

import below
import deep
import thirst
from brush import Paper
from deep import View, level, tuft
from far import Eye, Land
from hand import mixed
from shape import Bodies

W, H, U = below.W, below.H, below.U
LAST = dict(sun=(-.80, .34, .34), warm=(1.02, .60, .30), cool=(.43, .43, .60)); deep.LIGHT[id(LAST)] = (-.80, .34, .40)
SLOPE = .42; N_ = np.array((SLOPE, -1.))/np.hypot(SLOPE, 1); ALONG = np.array((-N_[1], N_[0]))      # the way to the water, and the way along the shore
wave = lambda q: 5*np.sin(q*.031+1)+3*np.sin(q*.077)+1.2*np.sin(q*.19+2)


def inland(x, y): q = x*ALONG[0]+y*ALONG[1]; return -(x*N_[0]+(y+12)*N_[1])+wave(q)


def shore(q, s=0.):
    """The place that lies q along the shore and s inland"""
    a = np.array((0, -12.))+ALONG*q; return a-N_*(s-wave(q))


DRINK = ((-148, 0, 3), (-88, 2, -14), (-30, 1, 8), (66, 3, -9), (124, 4, 11))                         # where along the shore, which of the six, and how far it is turned
SIXTH = (-62, 88)


def hill(b, x, y, i, g, yaw, drink):
    """One of the six. The grass on its back has begun to turn green"""
    keep = thirst.TURF, thirst.STRAW; thirst.TURF, thirst.STRAW = (0xE2C265, 0x8E924A, 0x4B4A44), (0xF6D27A, 0xCDBE5C, 0x9AAA4E, 0xEBB25E); thirst.sleeper(b, x, y, i, g, yaw, 1., drink); thirst.TURF, thirst.STRAW = keep


def evening(p):
    n, cell = 760, .72; xx, yy, s = below.grid(n, cell, 61, 10); o = (-n*cell/2, -n*cell/2+10); g = np.random.default_rng(18); d = inland(xx, yy); fine, mid, big = s(5, 1)[..., None], s(22, 2)[..., None], s(70, 3)[..., None]
    Z = np.where(d > 0, .6+np.minimum(d, 60)*.10+np.clip(d-60, 0, None)*.04+(big[..., 0]-.5)*8*np.clip(d/50, 0, 1)+(mid[..., 0]-.5)*2.4*np.clip(d/14, 0, 1), 0.)
    mud = np.array((.47, .36, .30))*(.82+.3*fine); straw = np.array((.74, .60, .34))*(.80+.25*mid+.16*fine); green = np.array((.47, .58, .27))*(.76+.28*mid+.18*fine); heather = np.array((.55, .40, .47))*(.85+.3*fine)
    k = np.clip((d[..., None]+70*(mid-.5)-78)/34, 0, 1); C = green*(1-k)+straw*k; h = np.clip((s(38, 5)[..., None]-.62)*9, 0, 1)*np.clip((d[..., None]-40)/30, 0, 1); C = C*(1-h)+heather*h; w = np.clip(1-(d[..., None]+10*(fine-.5)-3)/7, 0, 1); C = C*(1-w)+mud*w
    a, b_ = np.array((SIXTH[0], SIXTH[1])), np.array((-150, 168)); t = np.clip(((xx-a[0])*(b_-a)[0]+(yy-a[1])*(b_-a)[1])/((b_-a)@(b_-a)), 0, 1); r = np.hypot(xx-a[0]-t*(b_-a)[0]-7*np.sin(t*9), yy-a[1]-t*(b_-a)[1]); k = (np.clip((13-r)/4, 0, 1)*np.clip(t*12, 0, 1))[..., None]; C = C*(1-.55*k)+np.array((.80, .68, .42))*.55*k                # where the sixth has come through, the grass lies flat
    for q, i, _ in DRINK:                                         # and the tracks of the five
        a = shore(q, 20); b_ = shore(q-24+g.normal()*14, 190); t = np.clip(((xx-a[0])*(b_-a)[0]+(yy-a[1])*(b_-a)[1])/((b_-a)@(b_-a)), 0, 1); r = np.hypot(xx-a[0]-t*(b_-a)[0]-6*np.sin(t*7+q), yy-a[1]-t*(b_-a)[1]); k = (np.clip((11-r)/5, 0, 1)*(1-t))[..., None]; C = C*(1-.30*k)+np.array((.70, .62, .36))*.30*k
    dep = np.clip(-d, 0, None)[..., None]; bed = np.array((.50, .42, .34))*(.84+.3*fine); crack = np.abs(s(16, 7)-.5)[..., None] < .018; bed = np.where(crack, bed*.72, bed); k1, k2 = np.clip(dep/26, 0, 1)**.7, np.clip(dep/130, 0, 1)**.8; deep_ = np.array((.42, .50, .62))*(1-k2)+np.array((.20, .27, .46))*k2; water = bed*(1-np.clip(.18+.82*k1, 0, 1))+deep_*np.clip(.18+.82*k1, 0, 1)
    band = lambda k, q: gaussian_filter(s(k, q), (0, 26))[..., None].squeeze(-1); shine = np.clip((band(16, 8)*.6+band(40, 9)*.4-.50)*6+(.5-.5*np.clip((xx+40)/260, -1, 1))*.35, 0, 1)[..., None]*np.clip(dep/10, 0, 1); water = water*(1-.50*shine)+np.array((.98, .66, .50))*.50*shine; C = np.where(d[..., None] > 0, C, water*1.12)
    v = View(p, Land(Z, np.clip(C, 0, 1), cell, o, lambda x, y, z: np.zeros(np.shape(x)+(3,))+(.5, .38, .3)), Eye.game((0, 8, 0), (W, H)), LAST, 9000, 0xC79A86, above=900, sizes=below.FINE); z0 = lambda x, y: level(Z, o, cell, x, y); on = lambda x, y, z=0.: v.e.on((x, y, z))[:2]
    def ink(pts, w, c, **k): v.p.stroke([on(*q) for q in pts], max(w*U, 1), c, **{**dict(dry=.15, tooth=.15, step=2, pick=0), **k})
    # light on the water, and the line where it ends
    for _ in range(190):
        x, y = g.uniform(-200, 210), g.uniform(-140, 120); q = inland(x, y)
        if q < -8: l = g.uniform(4, 15); ink([(x-l, y, 0), (x+l, y+g.normal()*.5, 0)], g.uniform(.4, 1.0), mixed(0xFFC9A0, 0xC9A6BE, g.random()), load=.7)
    Q = np.arange(-230, 235, 4.)
    for off, w, c in ((-1.0, .9, 0xFFE3C0), (-4.5, .5, 0xE9BFA6)):
        for i in range(0, len(Q)-6, 5): g.random() < .9 and ink([(*shore(q, off+g.normal()*.3), 0) for q in Q[i:i+6]], w, c, press=(.5, 1, .5))
    # what stands in the water shows in it
    def mirror(x, y, w, l, c, much):
        for k in range(7): f = k/6; u = (1-f*.55)*w; ink([(x-u+g.normal(), y-l*f, 0), (x+u+g.normal(), y-l*f, 0)], l/5.2, c, load=much*(1-f*.75), tooth=.35)
    todo = []
    for q, i, turn in DRINK:
        l = thirst.SHAPE[i][0]; x, y = shore(q, 9+l*.35); yaw = np.degrees(np.arctan2(N_[1], N_[0]))+turn; f = np.array((np.cos(np.radians(yaw)), np.sin(np.radians(yaw)))); m = np.array((x, y))+f*l*1.02; mirror(m[0]+1, m[1]-4, 12, 17, 0x3B3848, .62)
        for k, r in enumerate((6, 11, 17, 24, 32)):               # each one that drinks sends out rings
            A = np.linspace(-1.15, 1.15, 13)+np.arctan2(f[1], f[0])+g.normal()*.1; P = [(m[0]+np.cos(a)*r*1.15, m[1]+np.sin(a)*r*1.0, 0) for a in A]; P = [a for a in P if inland(a[0], a[1]) < -1]; len(P) > 3 and ink(P, .85-.11*k, mixed(0xFFE9D2, 0xC7A9BC, k/5), load=.95-.12*k, press=(.3, 1, .3))
        todo.append((y, 'hill', (x, y, i, yaw, True)))
    todo.append((SIXTH[1], 'hill', (*SIXTH, 5, -52, False))); T = shore(17, 5); todo.append((T[1], 'her', T)); mirror(T[0]+1.5, T[1]-8, 3.2, 15, 0xC9683A, .6); mirror(T[0]+1.5, T[1]-14, 2.2, 9, 0x35606A, .5)
    for _ in range(620):
        x, y = g.uniform(-215, 215), g.uniform(-135, 165); q = inland(x, y)
        if q > 7: todo.append((y, 'grass', (x, y, q)))
    for _ in range(46): q = g.uniform(-215, 215); todo.append((shore(q, 2)[1], 'reed', shore(q, g.uniform(-4, 4)))) if min(abs(q-a[0]) for a in DRINK) > 20 and abs(q-17) > 15 else None
    for _, what, a in sorted(todo, key=lambda q: -q[0]):
        b = Bodies()
        if what == 'hill': x, y, i, yaw, drink = a; h = g.spawn(1)[0]; hill(b, 0, 0, i, h, yaw, drink); v.put(b, (x, y, z0(x, y)*.6), shadow=(62, 34), hide=False, least=1.)
        elif what == 'her': v.her((*a, z0(*a)), 24, blow=.25)
        elif what == 'grass':
            x, y, q = a; old = q+70*(g.random()-.5) > 82; tuft(b, g, n=int(g.integers(5, 10)), tall=g.uniform(5, 10), col=(0xE2BE70, 0xC79A52, 0xF0D088) if old else (0x93A648, 0xC4BE60, 0x6F8A40, 0xE0CE78)); v.put(b, (x, y, z0(x, y)), shadow=(g.uniform(6, 14), 1.6) if g.random() < .6 else None, hide=False, least=1.)
        else: tuft(b, g, n=6, tall=g.uniform(9, 15), col=(0x7D9144, 0xB7B55C, 0x5E7A3C)); v.put(b, (*a, 0), hide=False, least=1.)


if __name__ == '__main__':
    import time
    t = time.time(); deep.KEEP = None if below.SMALL else sys.argv[1]+'.npz'; p = Paper(W, H, 0xB98F78, 51); evening(p); p.save(sys.argv[1]); print(p.marks, 'strokes', round(time.time()-t), 's')
