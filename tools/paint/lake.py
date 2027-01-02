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


LIT, TURF, COOL = (0xF0C45C, 0xE0B450, 0xCDB650, 0xEAB456), (0xA79B45, 0x93934A, 0xB19A48, 0x8A8C42), (0x59643F, 0x4C5940, 0x646A42, 0x525A46)
BLOOM = ((0xD9988E, 0xCC8590, 0xE0A592), (0xA9707F, 0x9A6479, 0xB57C82), (0x6A4C62, 0x5C4560, 0x735266))


def hill(v, x, y, z, i, g, yaw, drink):
    """One of the six, as they are in the game: a piece of heath. Grass stands up all over it, its edge is pale earth with roots, and the front edge lies in the water when it drinks"""
    l, w, h = thirst.SHAPE[i]; l, w, h = l*1.02, w*1.42, h*.92; a = np.radians(yaw); f, t = np.array((np.cos(a), np.sin(a))), np.array((-np.sin(a), np.cos(a))); k0 = v.e.on((x, y, z))[2]; L = np.array(v.light, float); L /= np.linalg.norm(L); eye = np.array((0, -np.cos(np.radians(56)), np.sin(np.radians(56)))); up = 0 if drink else 2.5
    lump = g.uniform(0, 6.3, 3); edge = lambda b: 1+.075*np.sin(3*b+lump[0])+.05*np.sin(5*b+lump[1])+.03*np.sin(2*b+lump[2])
    def at(u, q):
        """A place on its back: u from the tail to the front, q across"""
        m = np.sqrt(max(1-u*u-q*q, 0)); rise = h*m**.85*(1-.34*u)*(1+.20*np.sin(3.4*u+lump[2])*np.cos(3*q+lump[0])); e = edge(np.arctan2(q, u)); P = f*u*l*e+t*q*w*e; return np.array((x+P[0], y+P[1], z+up+(2.6 if not drink else 2.6-3.4*max(u, 0))+rise))
    on = lambda q: v.e.on(q)[:2]
    def ink(pts, wide, c, **k): v.p.stroke([on(q) for q in pts], max(wide*k0, 1), c, **{**dict(dry=.06, tooth=.08, step=1.5, pick=0), **k})
    # its shadow, as long as everything else has one tonight
    from PIL import Image, ImageDraw
    from scipy.spatial import ConvexHull
    d = -np.array(v.light[:2], float); d /= np.hypot(*d); A = np.linspace(0, 2*np.pi, 40); Q = []
    for c in (0, .35, .65, .86, .97):
        m = np.sqrt(1-c*c); Q += [on((*(np.array((x, y))+f*np.cos(b)*l*m+t*np.sin(b)*w*m+d*c*h*3.3), 0 if drink else z)) for b in A]
    Q = np.array(Q); im = Image.new('L', (W, H)); ImageDraw.Draw(im).polygon([tuple(q) for q in Q[ConvexHull(Q).vertices]], fill=255); m = gaussian_filter(np.asarray(im).astype(np.float32)/255, 1.5*k0); rough = gaussian_filter(np.random.default_rng(i).normal(size=(H, W)), (1.1*k0, .35*k0)); m = np.clip((m-.5+rough/(rough.std()*9))*5+.5, 0, 1)[..., None]; v.p.im[:] = v.p.im*(1-m*(1-np.array((.54, .53, .68))))
    # the body, and the pale edge where it was torn out
    b = Bodies(); dark = (0xA0934A, 0x74764A, 0x484C40) if i != 1 else (0xA8806A, 0x80606A, 0x4E4250)
    for c, s_, hh in ((-.10, 1., 1.), (.28, .80, .84)): b.ball((*(f*c*l*.9), up+1.5+h*.22), (l*s_*.86, w*s_*.86, h*hh*.70), dark, rot=(yaw, 0, 0), flow=(0, 0, 1), group='sod')
    v.put(b, (x, y, z), hide=False, least=1.)
    def rim(q, down=0., out=1.): e = edge(q)*out; P = f*np.cos(q)*l*e+t*np.sin(q)*w*e; return np.array((x+P[0], y+P[1], z+up+1.9-down+.7*np.sin(4*q+lump[1])))
    wet = lambda q: drink and inland(*rim(q)[:2]) < 2.5; face = lambda q: (f*np.cos(q)/l+t*np.sin(q)/w)@np.array((0, -1.)) > -.022; A = [q for q in np.linspace(-np.pi, np.pi, 61)]
    for q0, q1 in zip(A[:-1], A[1:]):
        if not face(q0) or wet(q0): continue
        n = f*np.cos(q0)/l+t*np.sin(q0)/w; lit = np.clip(n@L[:2]/np.hypot(*n)*.7+.45, 0, 1); ink([rim(q0, 1.9), rim(q1, 1.9)], 2.2, 0x45343A, press=(1, 1, 1)); ink([rim(q0), rim(q1)], 2.7+.7*np.sin(q0*9+lump[2]), mixed(0x8E7468, 0xE8C796, lit), press=(1, 1, 1)); g.random() < .3 and ink([rim(q0, .9), rim(q0, 2.4)], .5, 0x7B5F54)
    for q in g.uniform(-np.pi, np.pi, 15):                        # roots hang out of it
        if not face(q) or wet(q): continue
        a0 = rim(q, 1.2); n = f*np.cos(q)+t*np.sin(q); l_ = g.uniform(5, 11); s_ = g.normal()*.5; side = np.array((-n[1], n[0]))*s_; P = [a0, a0+np.r_[(n*.5+side*.3)*l_, -.5], a0+np.r_[(n*.9+side)*l_, -1.6]]; ink(P, 1.15, 0x6B4A40, press=(1.2, .8, .3)); ink([P[1], P[1]+np.r_[(n*.3-side*.9)*l_*.5+d*1.5, -.6]], .7, 0x6B4A40, press=(1, .7, .3))
    hollow = i in (3, 5)
    if hollow:                                                    # two of them show a little of what is hollow in them
        c = [at(.84, q) for q in np.linspace(-.34, .34, 7)]; ink([a_-[0, 0, 1.5] for a_ in c], 4.4, 0x4A3434, press=(.3, 1, .3)); ink([a_+[0, 0, .9] for a_ in c], 1.1, 0xCFAE86, press=(.3, 1, .3))
    # the grass, from the back to the front
    B = []
    while len(B) < 800:
        u, q = g.uniform(-1, 1, 2)
        if u*u+q*q > .985: continue
        a0 = at(u, q); n = np.cross(at(u+.02, q)-at(u-.02, q), at(u, q+.02)-at(u, q-.02)); n /= np.linalg.norm(n)+1e-9; n = n if n[2] > 0 else -n
        if n@eye < -.12 or drink and inland(*a0[:2]) < -4 and a0[2] < 3 or hollow and u > .70 and abs(q) < .36 and g.random() < .8: continue
        B.append((a0[1]-.35*a0[2], a0, n))
    for _, a0, n in sorted(B, key=lambda q: -q[0]):
        lit = float(np.clip(n@L*1.55+.10+g.normal()*.12, 0, 1)); T = g.uniform(5, 10)*(1.15 if i == 4 else 1); lean = n*np.array((1, 1, .3))*.55+np.array((.34, -.06, .9))+g.normal(size=3)*.13; lean /= np.linalg.norm(lean); tip = a0+lean*T+np.array((.9, -.2, -.3)); mid = a0+lean*T*.55; k = int(g.integers(3)); G = (LIT, TURF, COOL)
        c = mixed(G[2][k], G[1][k], min(lit*2, 1)) if lit < .5 else mixed(G[1][k], G[0][k], lit*2-1)
        if i == 2: c = mixed(c, 0x7F9A45, .28)
        ink([a0, mid], 1.5, mixed(c, 0x4A4A38, .45), press=(1, 1, .8)); ink([a0+(mid-a0)*.3, mid, tip], 1.35, c, press=(1, .85, .2))
        if i == 1 and g.random() < .7 or i == 4 and g.random() < .05:
            c = BLOOM[0 if lit > .55 else 1 if lit > .28 else 2][k]; ink([mid, tip+[0, 0, .8]], 1.7, c, press=(.6, 1, .5))
    if i == 3:                                                    # a stone has come along on its back
        b = Bodies(); q = at(-.42, .18); [b.ball(c, r_, (0xD9B79C, 0x92858C, 0x5A5668), rot=(q0, 0, q1), group=f'stone{q1}') for c, r_, q0, q1 in (((-1.5, .5, 1.2), (5.6, 4.2, 4.6), 20, 22), ((2.6, -.4, .6), (4.6, 4., 3.3), -20, -14), ((-.5, -2.6, .2), (4.4, 2.6, 2.4), 8, 5))]; v.put(b, q-[0, 0, .5], hide=False, least=1.)
        for _ in range(26): a_ = g.uniform(np.pi*.95, np.pi*2.05); p0 = q+np.array((np.cos(a_)*7.2, np.sin(a_)*5.2-1, -2.)); ink([p0, p0+[.5, 0, 2.6], p0+[1.6, 0, g.uniform(4, 6)]], 1.3, TURF[int(g.integers(4))] if p0[0] > q[0] else LIT[int(g.integers(4))], press=(1, .85, .2))
    if drink:                                                     # the water closes around its front edge
        for off, wide, c, much in ((1.02, 1.5, 0x3C4058, .75), (1.10, .7, 0xE9C3A4, .8)):
            P = [(*rim(q, 0, off)[:2], 0) for q in np.linspace(-1.5, 1.5, 41) if inland(*rim(q, 0, off)[:2]) < 0]; len(P) > 3 and ink(P, wide, c, load=much, press=(.3, 1, .3))


def evening(p):
    n, cell = 760, .72; xx, yy, s = below.grid(n, cell, 61, 10); o = (-n*cell/2, -n*cell/2+10); g = np.random.default_rng(18); d = inland(xx, yy); fine, mid, big = s(5, 1)[..., None], s(22, 2)[..., None], s(70, 3)[..., None]
    Z = np.where(d > 0, .6+np.minimum(d, 60)*.10+np.clip(d-60, 0, None)*.04+(big[..., 0]-.5)*8*np.clip(d/50, 0, 1)+(mid[..., 0]-.5)*2.4*np.clip(d/14, 0, 1), 0.)
    mud = np.array((.47, .36, .30))*(.82+.3*fine); straw = np.array((.74, .60, .34))*(.80+.25*mid+.16*fine); green = np.array((.47, .58, .27))*(.76+.28*mid+.18*fine); heather = np.array((.55, .40, .47))*(.85+.3*fine)
    k = np.clip((d[..., None]+70*(mid-.5)-78)/34, 0, 1); C = green*(1-k)+straw*k; h = np.clip((s(38, 5)[..., None]-.62)*9, 0, 1)*np.clip((d[..., None]-40)/30, 0, 1); C = C*(1-h)+heather*h; w = np.clip(1-(d[..., None]+10*(fine-.5)-3)/7, 0, 1); C = C*(1-w)+mud*w
    a, b_ = np.array((SIXTH[0], SIXTH[1])), np.array((-150, 168)); t = np.clip(((xx-a[0])*(b_-a)[0]+(yy-a[1])*(b_-a)[1])/((b_-a)@(b_-a)), 0, 1); r = np.hypot(xx-a[0]-t*(b_-a)[0]-7*np.sin(t*9), yy-a[1]-t*(b_-a)[1]); k = (np.clip((13-r)/4, 0, 1)*np.clip(t*12, 0, 1))[..., None]; C = C*(1-.55*k)+np.array((.80, .68, .42))*.55*k                # where the sixth has come through, the grass lies flat
    for q, i, _ in DRINK:                                         # and the tracks of the five
        a = shore(q, 20); b_ = shore(q-24+g.normal()*14, 190); t = np.clip(((xx-a[0])*(b_-a)[0]+(yy-a[1])*(b_-a)[1])/((b_-a)@(b_-a)), 0, 1); r = np.hypot(xx-a[0]-t*(b_-a)[0]-6*np.sin(t*7+q), yy-a[1]-t*(b_-a)[1]); k = (np.clip((11-r)/5, 0, 1)*(1-t))[..., None]; C = C*(1-.30*k)+np.array((.70, .62, .36))*.30*k
    dep = np.clip(-d, 0, None)[..., None]; bed = np.array((.50, .42, .34))*(.84+.3*fine); crack = np.abs(s(16, 7)-.5)[..., None] < .018; bed = np.where(crack, bed*.72, bed); k1, k2 = np.clip(dep/26, 0, 1)**.7, np.clip(dep/130, 0, 1)**.8; deep_ = np.array((.42, .50, .62))*(1-k2)+np.array((.20, .27, .46))*k2; water = bed*(1-np.clip(.18+.82*k1, 0, 1))+deep_*np.clip(.18+.82*k1, 0, 1)
    band = lambda k, q: gaussian_filter(s(k, q), (0, 26))[..., None].squeeze(-1); near = np.clip((yy+125)/190, 0, 1); shine = np.clip((band(16, 8)*near+band(7, 9)*(1-near)-.53+.05*near)*5, 0, 1)[..., None]*np.clip(dep/10, 0, 1)*(.30+.55*near)[..., None]; water = water*(1-.44*shine)+np.array((.86, .58, .52))*.44*shine; C = np.where(d[..., None] > 0, C, water*1.12)
    v = View(p, Land(Z, np.clip(C, 0, 1), cell, o, lambda x, y, z: np.zeros(np.shape(x)+(3,))+(.5, .38, .3)), Eye.game((0, 8, 0), (W, H)), LAST, 9000, 0xC79A86, above=900, sizes=below.FINE); z0 = lambda x, y: level(Z, o, cell, x, y); on = lambda x, y, z=0.: v.e.on((x, y, z))[:2]
    def ink(pts, w, c, **k): v.p.stroke([on(*q) for q in pts], max(w*U, 1), c, **{**dict(dry=.15, tooth=.15, step=2, pick=0), **k})
    # light on the water, and the line where it ends
    for _ in range(190):
        x, y = g.uniform(-200, 210), g.uniform(-140, 120); q = inland(x, y)
        if q < -8: l = g.uniform(4, 15); ink([(x-l, y, 0), (x+l, y+g.normal()*.5, 0)], g.uniform(.3, .8), mixed(0xE8AE92, 0xA996B8, g.random()), load=.6)
    Q = np.arange(-230, 235, 4.)
    for off, w, c in ((-1.0, .9, 0xFFE3C0), (-4.5, .5, 0xE9BFA6)):
        for i in range(0, len(Q)-6, 5): g.random() < .9 and ink([(*shore(q, off+g.normal()*.3), 0) for q in Q[i:i+6]], w, c, press=(.5, 1, .5))
    # what stands in the water shows in it
    def mirror(x, y, w, l, c, much):
        for k in range(7): f = k/6; u = (1-f*.55)*w; ink([(x-u+g.normal(), y-l*f, 0), (x+u+g.normal(), y-l*f, 0)], l/5.2, c, load=much*(1-f*.75), tooth=.05, dry=.03)
    todo = []
    for q, i, turn in DRINK:
        l = thirst.SHAPE[i][0]; x, y = shore(q, 9+l*.06+3); yaw = np.degrees(np.arctan2(N_[1], N_[0]))+turn; f = np.array((np.cos(np.radians(yaw)), np.sin(np.radians(yaw)))); m = np.array((x, y))+f*l*1.06; mirror(m[0]+1, m[1]-2, 15, 15, 0x4A4C50, .5)
        for k, r in enumerate((8, 14, 21, 29, 38)):               # each one that drinks sends out rings
            A = np.linspace(-1.15, 1.15, 13)+np.arctan2(f[1], f[0])+g.normal()*.1; P = [(m[0]+np.cos(a)*r*1.15, m[1]+np.sin(a)*r*1.0, 0) for a in A]; P = [a for a in P if inland(a[0], a[1]) < -1]; len(P) > 3 and ink(P, .85-.11*k, mixed(0xFFE9D2, 0xC7A9BC, k/5), load=.95-.12*k, press=(.3, 1, .3))
        todo.append((y, 'hill', (x, y, i, yaw, True)))
    todo.append((SIXTH[1], 'hill', (*SIXTH, 5, -52, False))); T = shore(17, 5); todo.append((T[1], 'her', T)); mirror(T[0]+1.5, T[1]-8, 3.2, 15, 0xC9683A, .6); mirror(T[0]+1.5, T[1]-14, 2.2, 9, 0x35606A, .5)
    for _ in range(620):
        x, y = g.uniform(-215, 215), g.uniform(-135, 165); q = inland(x, y)
        if q > 7: todo.append((y, 'grass', (x, y, q)))
    for _ in range(46): q = g.uniform(-215, 215); todo.append((shore(q, 2)[1], 'reed', shore(q, g.uniform(-4, 4)))) if min(abs(q-a[0]) for a in DRINK) > 20 and abs(q-17) > 15 else None
    for _, what, a in sorted(todo, key=lambda q: -q[0]):
        b = Bodies()
        if what == 'hill': x, y, i, yaw, drink = a; hill(v, x, y, .3 if drink else z0(x, y), i, g.spawn(1)[0], yaw, drink)
        elif what == 'her': v.her((*a, z0(*a)), 24, blow=.25)
        elif what == 'grass':
            x, y, q = a; old = q+70*(g.random()-.5) > 82; tuft(b, g, n=int(g.integers(5, 10)), tall=g.uniform(5, 10), col=(0xE2BE70, 0xC79A52, 0xF0D088) if old else (0x93A648, 0xC4BE60, 0x6F8A40, 0xE0CE78)); v.put(b, (x, y, z0(x, y)), shadow=(g.uniform(5, 9), 1.3) if g.random() < .4 else None, hide=False, least=1.)
        else: tuft(b, g, n=6, tall=g.uniform(9, 15), col=(0x7D9144, 0xB7B55C, 0x5E7A3C)); v.put(b, (*a, 0), hide=False, least=1.)


if __name__ == '__main__':
    import time
    t = time.time(); deep.KEEP = None if below.SMALL else sys.argv[1]+'.npz'; p = Paper(W, H, 0xB98F78, 51); evening(p); p.save(sys.argv[1]); print(p.marks, 'strokes', round(time.time()-t), 's')
