"""Rough bodies in the round, as somebody sets them up with their thumbs before they paint: balls, limbs, thin sheets, and single hairs and stalks.

x goes to the right, y away from the eye, z up, in units of the land. Taper is 22 high. `seen` looks at them from any height, 56 degrees for the game's own camera, and says for each point
of the paper what is there, how it is turned, whether the light reaches it, and which way a brush would follow it.
"""
import numba as nb
import numpy as np
from scipy.ndimage import gaussian_filter

GAME = 56


@nb.njit(cache=True, fastmath=True)
def _ball(D, I, N, F, c, A, box, i, flow, use_flow):
    H, W = D.shape; a = A[2, 2]
    for y in range(max(int(c[1]-box[1]), 0), min(int(c[1]+box[1])+2, H)):
        for x in range(max(int(c[0]-box[0]), 0), min(int(c[0]+box[0])+2, W)):
            u, v = x-c[0], y-c[1]; b = A[0, 2]*u+A[1, 2]*v; q = A[0, 0]*u*u+2*A[0, 1]*u*v+A[1, 1]*v*v-1; e = b*b-a*q
            if e < 0: continue
            d = (-b+np.sqrt(e))/a; z = c[2]+d
            if z <= D[y, x]: continue
            nx, ny, nz = A[0, 0]*u+A[0, 1]*v+A[0, 2]*d, A[1, 0]*u+A[1, 1]*v+A[1, 2]*d, A[2, 0]*u+A[2, 1]*v+A[2, 2]*d; l = np.sqrt(nx*nx+ny*ny+nz*nz)+1e-12
            D[y, x] = z; I[y, x] = i; N[y, x, 0] = nx/l; N[y, x, 1] = ny/l; N[y, x, 2] = nz/l
            if use_flow: F[y, x, 0] = flow[0]; F[y, x, 1] = flow[1]
            else: F[y, x, 0] = -ny/l; F[y, x, 1] = nx/l+.05


@nb.njit(cache=True, fastmath=True)
def _limb(D, I, N, F, a, b, ra, rb, i, flow, use_flow):
    H, W = D.shape; r = max(ra, rb)+1; fx, fy = b[0]-a[0], b[1]-a[1]; l = np.sqrt(fx*fx+fy*fy)+1e-9; fx /= l; fy /= l
    for y in range(max(int(min(a[1], b[1])-r), 0), min(int(max(a[1], b[1])+r)+2, H)):
        for x in range(max(int(min(a[0], b[0])-r), 0), min(int(max(a[0], b[0])+r)+2, W)):
            top = -1e18; t = min(max(((x-a[0])*fx+(y-a[1])*fy)/l, 0.), 1.); tt = t; lo, hi, n = 0., 1., 9; px, py = a[0]+(b[0]-a[0])*t-x, a[1]+(b[1]-a[1])*t-y; rr = ra+(rb-ra)*t; e = rr*rr-px*px-py*py
            if e >= 0: top = a[2]+(b[2]-a[2])*t+np.sqrt(e)
            for _ in range(3):
                for k in range(n+1):
                    t = lo+(hi-lo)*k/n; px, py = a[0]+(b[0]-a[0])*t-x, a[1]+(b[1]-a[1])*t-y; rr = ra+(rb-ra)*t; e = rr*rr-px*px-py*py
                    if e < 0: continue
                    z = a[2]+(b[2]-a[2])*t+np.sqrt(e)
                    if z > top: top = z; tt = t
                if top < -1e17: break
                g = (hi-lo)/n; lo, hi, n = max(tt-g, 0.), min(tt+g, 1.), 4
            if top <= D[y, x]: continue
            rr = ra+(rb-ra)*tt; D[y, x] = top; I[y, x] = i
            N[y, x, 0] = (x-a[0]-(b[0]-a[0])*tt)/rr; N[y, x, 1] = (y-a[1]-(b[1]-a[1])*tt)/rr; N[y, x, 2] = (top-a[2]-(b[2]-a[2])*tt)/rr
            F[y, x, 0] = flow[0] if use_flow else fx; F[y, x, 1] = flow[1] if use_flow else fy


@nb.njit(cache=True, fastmath=True)
def _sheet(D, I, N, F, a, b, c, n, i, j, flow):
    H, W = D.shape; q = (b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1])
    if abs(q) < 1e-6: return
    s = 1. if n[2] >= 0 else -1.
    for y in range(max(int(min(a[1], b[1], c[1])), 0), min(int(max(a[1], b[1], c[1]))+2, H)):
        for x in range(max(int(min(a[0], b[0], c[0])), 0), min(int(max(a[0], b[0], c[0]))+2, W)):
            u = ((x-a[0])*(c[1]-a[1])-(c[0]-a[0])*(y-a[1]))/q; v = ((b[0]-a[0])*(y-a[1])-(x-a[0])*(b[1]-a[1]))/q
            if u < -.01 or v < -.01 or u+v > 1.01: continue
            z = a[2]+(b[2]-a[2])*u+(c[2]-a[2])*v
            if z <= D[y, x]: continue
            D[y, x] = z; I[y, x] = i if s > 0 else j; N[y, x, 0] = n[0]*s; N[y, x, 1] = n[1]*s; N[y, x, 2] = n[2]*s; F[y, x, 0] = flow[0]; F[y, x, 1] = flow[1]


def turn(yaw=0, pitch=0, roll=0):
    """Degrees: yaw round z, pitch lifts the front, which is y, roll tips it to the side"""
    a, b, c = np.radians((yaw, pitch, roll)); Z = np.array([[np.cos(a), -np.sin(a), 0], [np.sin(a), np.cos(a), 0], [0, 0, 1]])
    X = np.array([[1, 0, 0], [0, np.cos(b), -np.sin(b)], [0, np.sin(b), np.cos(b)]]); Y = np.array([[np.cos(c), 0, np.sin(c)], [0, 1, 0], [-np.sin(c), 0, np.cos(c)]]); return Z@X@Y


class Bodies:
    """What stands there. col is what it is made of: a colour, or (light, middle, shade)"""
    def __init__(s): s.balls, s.limbs, s.sheets, s.hairs, s.dabs, s.eyes, s.pens, s.stuff = [], [], [], [], [], [], [], []; s.deep = 2.2; s.at = [(np.eye(3), np.zeros(3), 1.)]
    def kind(s, col, group=None):
        k = (col, group)
        if k not in s.stuff: s.stuff.append(k)
        return s.stuff.index(k)+1
    # Everything between `put` and `back` stands at a place of its own, turned and in its own size
    def put(s, x=0, y=0, z=0, yaw=0, size=1., pitch=0, roll=0):
        R, o, k = s.at[-1]; s.at.append((R@turn(yaw, pitch, roll), o+R@(np.array([x, y, z], float)*k), k*size)); return s
    def back(s): s.at.pop(); return s
    def P(s, p): R, o, k = s.at[-1]; return o+R@(np.asarray(p, float)*k)
    def V(s, v): return None if v is None else s.at[-1][0]@np.asarray(v, float)
    def ball(s, c, r, col, rot=(0, 0, 0), flow=None, group=None):
        R, _, k = s.at[-1]; r = np.broadcast_to(np.asarray(r, float), 3)*k; Q = R@turn(*rot); s.balls.append((s.P(c), Q@np.diag(r**-2.)@Q.T, float(r.max()), s.kind(col, group), s.V(flow))); return s
    def limb(s, a, b, ra, rb, col, flow=None, group=None): k = s.at[-1][2]; s.limbs.append((s.P(a), s.P(b), ra*k, rb*k, s.kind(col, group), s.V(flow))); return s
    def tube(s, points, radii, col, flow=None, group=None, n=10):
        from brush import curve
        q = np.c_[np.asarray(points, float), np.interp(np.linspace(0, 1, len(points)), np.linspace(0, 1, len(np.atleast_1d(radii))), np.atleast_1d(radii))]; l = np.hypot(*np.diff(q[:, :2], axis=0).T).sum()+abs(np.diff(q[:, 2])).sum()
        t = np.linspace(0, len(q)-1, n+1); i = np.clip(t.astype(int), 0, len(q)-2); f = (t-i)[:, None]; e = np.vstack([2*q[0]-q[1], q, 2*q[-1]-q[-2]]); a, b, c, d = e[i], e[i+1], e[i+2], e[i+3]; q = .5*(2*b+(c-a)*f+(2*a-5*b+4*c-d)*f**2+(3*b-a-3*c+d)*f**3)
        for a, b in zip(q[:-1], q[1:]): s.limb(a[:3], b[:3], max(a[3], .02), max(b[3], .02), col, flow, group)
        return s
    def sheet(s, points, col, inside=None, flow=None, group=None):
        """A thin thing: two rows of points, one along each of its long sides. inside: the colour of its back"""
        L, R = [np.array([s.P(p) for p in row]) for row in points]; i = s.kind(col, group); j = s.kind(inside or col, group); f = s.V(flow)
        for a, b, c, d in zip(L[:-1], L[1:], R[:-1], R[1:]):
            for t in ((a, b, c), (c, b, d)):
                n = np.cross(t[1]-t[0], t[2]-t[0]); s.sheets.append((*t, n/(np.linalg.norm(n)+1e-9), i, j, b-a if f is None else f))
        return s
    def hair(s, points, width, col): s.hairs.append((np.array([s.P(p) for p in points]), width*s.at[-1][2], col)); return s
    def eye(s, p, r, looks, shut=False, glance=(0, 0)): s.eyes.append((s.P(p), r*s.at[-1][2], s.V(looks)/np.linalg.norm(s.V(looks)), shut, glance)); return s
    def pen(s, points, width=.12, col=0x2B221F): s.pens.append((np.array([s.P(p) for p in points]), width*s.at[-1][2], col)); return s
    def dab(s, p, width, col, looks=None, long=0): s.dabs.append((s.P(p), width*s.at[-1][2], col, s.V(looks), long)); return s


def _look(s, B, k, cx, cy, W, H, ground=None):
    """B: rows are right, down, and towards the eye"""
    D = np.full((H, W), -1e18); I = np.zeros((H, W), np.int32); N = np.zeros((H, W, 3)); F = np.zeros((H, W, 2)); q = lambda p: (B@p)*k+np.array([cx, cy, 0.])
    if ground is not None: ground(D, I, N, F)
    no = np.zeros(2)
    fl = lambda f: no if f is None else (B@f)[:2]/(np.hypot(*(B@f)[:2])+1e-9)
    for c, A, r, i, f in s.balls: M = B@A@B.T/k**2; e = np.linalg.inv(M); _ball(D, I, N, F, q(c), M, np.sqrt(np.diag(e))[:2], i, fl(f), f is not None)
    for a, b, ra, rb, i, f in s.limbs: _limb(D, I, N, F, q(a), q(b), ra*k, rb*k, i, fl(f), f is not None)
    for a, b, c, n, i, j, f in s.sheets: _sheet(D, I, N, F, q(a), q(b), q(c), B@n, i, j, fl(f))
    return D, I, N, F


class Seen:
    """What the eye has of it. what: which stuff, 0 is the ground, -1 is nothing. tone: how light, between 0 and 1. way: where a brush goes"""
    def __init__(s, bodies, size, k, at=(.5, .7), pitch=GAME, light=(-.62, .25, .74), wind=(1, 0), far=60, near=60, wide=None):
        W, H = size; s.b, s.k, s.W, s.H, s.pitch = bodies, k, W, H, pitch; p = np.radians(pitch); c, n = np.cos(p), np.sin(p); s.o = np.array([W*at[0], H*at[1], 0.])
        s.B = B = np.array([[1, 0, 0], [0, -n, -c], [0, -c, n]]); L = np.array(light, float); L /= np.linalg.norm(L); s.L = L; s.wind = wind
        yy, xx = np.mgrid[0:H, 0:W].astype(float); X, Y = (xx-s.o[0])/k, -(yy-s.o[1])/k/max(n, .02); s.gx, s.gy = X, Y; on = (Y < far) & (Y > -near)
        if wide: on &= abs(X) < wide
        s.land = on; up = B@np.array([0, 0, 1.]); w = B@np.array([wind[0], wind[1], 0.])
        def ground(D, I, N, F): D[on] = (-Y*c*k)[on]; I[:] = np.where(on, 0, -1); N[:] = up; F[:] = w[:2]/(np.hypot(*w[:2])+1e-9)
        s.D, I, N, F = _look(bodies, B, k, s.o[0], s.o[1], W, H, ground); s.what = I; s.way = F
        # Where does the light not get to? Look from the light
        r = np.cross([0, 0, 1.], L); r /= np.linalg.norm(r); LB = np.array([r, -np.cross(L, r), L]); kk = k*.6; pts = np.array([b[0] for b in bodies.balls]+[q for b in bodies.limbs for q in b[:2]]+[q for b in bodies.sheets for q in b[:3]] or [[0, 0, 0]]); q = (LB@pts.T).T*kk; m = 24*k*.6
        lo, hi = q.min(0)[:2]-m, q.max(0)[:2]+m; lw, lh = [int(min(v, 3000)) for v in hi-lo]; LD, _, _, _ = _look(bodies, LB, kk, -lo[0], -lo[1], lw, lh)
        d = np.where(s.D < -1e17, 0, s.D)/k; world = np.stack([X*0+(xx-s.o[0])/k, (yy-s.o[1])/k, d], -1)@B; g = world@LB.T*kk; u, v = np.clip((g[..., 0]-lo[0]).astype(int), 0, lw-1), np.clip((g[..., 1]-lo[1]).astype(int), 0, lh-1)
        s.sun = np.where(LD[v, u] > g[..., 2]+1.1*kk, 0., 1.); s.world = world; NW = N@B; s.N = N
        lit = np.clip(NW@L, 0, 1)*gaussian_filter(s.sun, .8); s.tone = np.clip(.16+.16*NW[..., 2]+.74*lit, 0, 1); s.shadow = (s.sun < .5) & (I == 0); s.lean = NW@L
    def on(s, p): q = s.B@np.asarray(p, float)*s.k; return q[0]+s.o[0], q[1]+s.o[1], q[2]
    def free(s, p, by=1.5):
        x, y, d = s.on(p); i, j = int(y), int(x); return 0 <= i < s.H and 0 <= j < s.W and s.D[i, j] < d+by*s.k
