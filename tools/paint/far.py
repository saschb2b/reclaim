"""A rough land of heights, seen from any eye, and painted from the broadest stroke to the smallest. For places that are too large and too deep for `shape.py`.

x goes to the right, y away from the eye, z up, in pixels of the game. `Eye.game` is the camera of the game itself: 56 degrees down, from 460 away, 400 wide. Whatever lies far below is smaller there.
"""
import numba as nb
import numpy as np
from scipy.ndimage import distance_transform_edt, gaussian_filter, map_coordinates, zoom

from brush import rgb
from hand import _rub, _trace, mixed, pulls, three
from shape import Seen


class Eye:
    def __init__(s, at, pitch, yaw, focal, size, mid=(.5, .5)):
        p, a = np.radians(pitch), np.radians(yaw); s.at = np.array(at, float); s.F = np.array([np.sin(a)*np.cos(p), np.cos(a)*np.cos(p), -np.sin(p)]); s.R = np.array([np.cos(a), -np.sin(a), 0.]); s.U = np.cross(s.R, s.F); s.focal, s.size, s.mid, s.pitch = focal, size, (size[0]*mid[0], size[1]*mid[1]), pitch

    @staticmethod
    def game(look, size):
        """What the game shows when `look` is in the middle"""
        e = Eye((0, 0, 0), 56, 0, 460*size[0]/400, size); e.at = np.array(look, float)-e.F*460; return e

    def on(s, P):
        """Where a point lies in the picture, and how many points one pixel of the game is there"""
        d = np.asarray(P, float)-s.at; f = max(float(d@s.F), 1.); return s.mid[0]+s.focal*(d@s.R)/f, s.mid[1]-s.focal*(d@s.U)/f, s.focal/f


@nb.njit(cache=True, fastmath=True)
def _high(Z, x, y):
    n, m = Z.shape; x = min(max(x, 0.), m-1.01); y = min(max(y, 0.), n-1.01); i, j = int(y), int(x); u, v = x-j, y-i
    return (Z[i, j]*(1-u)+Z[i, j+1]*u)*(1-v)+(Z[i+1, j]*(1-u)+Z[i+1, j+1]*u)*v


@nb.njit(cache=True, fastmath=True, parallel=False)
def _see(Z, S, thick, x0, y0, cell, eye, R, F, U, focal, cx, cy, W, H, q, top, far, P, K):
    for i in range(H):
        for j in range(W):
            a, b = (j*q-cx)/focal, -(i*q-cy)/focal; dx, dy, dz = F[0]+R[0]*a+U[0]*b, F[1]+R[1]*a+U[1]*b, F[2]+R[2]*a+U[2]*b; h = np.sqrt(dx*dx+dy*dy); dt = .8*cell/max(h, abs(dz)*.6); t = 1.
            if eye[2] > top:
                if dz >= 0: continue
                t = (eye[2]-top)/-dz
            while t < far:
                x, y, z = eye[0]+dx*t, eye[1]+dy*t, eye[2]+dz*t; u, v = (x-x0)/cell, (y-y0)/cell
                if dz > 0 and z > top: break
                e, f = int(v+.5), int(u+.5); s = S[e, f] if 0 <= e < S.shape[0] and 0 <= f < S.shape[1] else -1e9
                if s-thick < z < s: K[i, j] = 2; break
                if z < _high(Z, u, v): K[i, j] = 1; break
                t += dt*(1+t*.0004)
            if not K[i, j]: continue
            lo, hi = t-dt*(1+t*.0004), t
            for _ in range(7):
                t = (lo+hi)/2; x, y, z = eye[0]+dx*t, eye[1]+dy*t, eye[2]+dz*t; u, v = (x-x0)/cell, (y-y0)/cell; e, f = int(v+.5), int(u+.5); s = S[e, f] if 0 <= e < S.shape[0] and 0 <= f < S.shape[1] else -1e9
                if s-thick < z < s or z < _high(Z, u, v): hi = t
                else: lo = t
            x, y, z = eye[0]+dx*hi, eye[1]+dy*hi, eye[2]+dz*hi; P[i, j, 0], P[i, j, 1], P[i, j, 2] = x, y, z
            if K[i, j] == 2:
                e, f = int((y-y0)/cell+.5), int((x-x0)/cell+.5)
                if 0 <= e < S.shape[0] and 0 <= f < S.shape[1] and z < S[e, f]-max(1.5, .03*thick): K[i, j] = 3


@nb.njit(cache=True, fastmath=True)
def _shade(Z, S, thick, x0, y0, cell, L, P, K, top, out):
    for i in range(K.shape[0]):
        for j in range(K.shape[1]):
            if not K[i, j]: continue
            x, y, z = P[i, j, 0]+L[0]*cell*2, P[i, j, 1]+L[1]*cell*2, P[i, j, 2]+L[2]*cell*2+cell*.6; lit = 1.
            while z < top:
                u, v = (x-x0)/cell, (y-y0)/cell
                if u < 0 or v < 0 or u >= Z.shape[1]-1 or v >= Z.shape[0]-1: break
                s = S[int(v+.5), int(u+.5)]
                if z < _high(Z, u, v) or s-thick < z < s: lit = 0.; break
                x += L[0]*cell; y += L[1]*cell; z += L[2]*cell
            out[i, j] = lit


class Land:
    """Z: heights. col: what lies on them. wall(x, y, z, r): what one sees where it is steep. slab: a second ground above it, with its own top, that juts out"""
    def __init__(s, Z, col, cell, origin, wall, slab=None, thick=20., slab_col=None):
        s.Z, s.col, s.cell, s.o, s.wall = Z.astype(np.float64), col, cell, origin, wall; s.S = np.full_like(s.Z, -1e9) if slab is None else slab.astype(np.float64); s.thick = thick; s.scol = col if slab_col is None else slab_col

    def seen(s, eye, sun, warm=(1.08, .98, .80), cool=(.44, .50, .64), q=2, far=9000):
        """What the eye has of it. Gives colours, which way a brush goes, places, kinds (0 sky, 1 ground, 2 the slab, 3 its side) and how steep"""
        W, H = eye.size[0]//q, eye.size[1]//q; P = np.zeros((H, W, 3)); K = np.zeros((H, W), np.int8); L = np.array(sun, float); L /= np.linalg.norm(L); top = max(s.Z.max(), s.S.max())+1
        _see(s.Z, s.S, s.thick, s.o[0], s.o[1], s.cell, eye.at, eye.R, eye.F, eye.U, float(eye.focal), eye.mid[0], eye.mid[1], W, H, q, top, far, P, K); lit = np.ones((H, W)); _shade(s.Z, s.S, s.thick, s.o[0], s.o[1], s.cell, L, P, K, top, lit)
        at = [(P[..., 1]-s.o[1])/s.cell, (P[..., 0]-s.o[0])/s.cell]; get = lambda A: map_coordinates(A, at, order=1, mode='nearest'); gy, gx = np.gradient(gaussian_filter(s.Z, .7), s.cell); gy, gx = get(gy), get(gx); m = np.where(s.S > -1e8, 1., 0.); my, mx = np.gradient(gaussian_filter(m, 1.5)); my, mx = get(my), get(mx)
        steep = np.where(K == 3, 9., np.where(K == 2, 0, np.hypot(gx, gy))); N = np.stack([-gx, -gy, np.ones_like(gx)], -1); N[K == 2] = (0, 0, 1); side = np.stack([-mx, -my, np.zeros_like(mx)], -1); N = np.where((K == 3)[..., None], side, N); N /= np.linalg.norm(N, axis=-1, keepdims=True)+1e-9
        c = np.stack([get(s.col[..., i]) for i in range(3)], -1); c2 = np.stack([get(s.scol[..., i]) for i in range(3)], -1); c = np.where((K >= 2)[..., None], c2, c); w = np.clip((steep-.9)/.7, 0, 1)[..., None]; c = c*(1-w)+s.wall(P[..., 0], P[..., 1], P[..., 2])*w
        sunny = np.clip(N@L, 0, 1)**.8*gaussian_filter(lit, .8); c = c*(np.array(cool)*(1+.25*N[..., 2:3])+np.array(warm)*sunny[..., None]*1.12)
        # a brush goes along a shore and along a layer of the wall, and on level ground with the wind
        t = np.stack([-N[..., 1], N[..., 0], np.zeros_like(steep)], -1); flat = steep < .12; t[flat] = (1, .12, 0); way = np.stack([t@eye.R, -(t@eye.U)], -1); way /= np.linalg.norm(way, axis=-1, keepdims=True)+1e-9
        big = lambda A, o=1: zoom(A, (eye.size[1]/H, eye.size[0]/W)+(1,)*(A.ndim-2), order=o, mode='nearest', grid_mode=True); return big(c), big(way), big(P, 0), big(K, 0), big(steep)


def fog(c, P, K, much, col):
    """much(x, y, z): how much of the air lies before it, 0 to 1"""
    a = np.clip(much(P[..., 0], P[..., 1], P[..., 2]), 0, 1)*(K > 0); col = rgb(col) if isinstance(col, int) else np.asarray(col); return c*(1-a[..., None])+col*a[..., None]


def strokes(mask, way, r, least, most, long, enough, over, rounds=26):
    """As `hand.pulls`, but many strokes out of each look at what is still bare, for whole landscapes"""
    ys, xs = np.nonzero(mask); q = max(1, min(3, int(least/2.2))); y0, x0 = max(ys.min()-6, 0), max(xs.min()-6, 0); m = mask[y0:ys.max()+7:q, x0:xs.max()+7:q].copy(); F = way[y0:ys.max()+7:q, x0:xs.max()+7:q]; left = m.copy(); total = m.sum()
    for _ in range(rounds):
        if left.sum() < total*(1-enough): return
        d = distance_transform_edt(np.pad(left, 1))[1:-1, 1:-1]; top = float(d.max())
        if top*q*2 < least: return
        c = np.argwhere(d > max(top*.62, least/2/q)); c = c[r.permutation(len(c))[:max(60, int(len(c)/max(top, 1)**2*.5))]]
        for i, j in c:
            if not left[i, j]: continue
            w = min(float(d[i, j]), most/2/q); f = F[i, j]; l = np.hypot(*f); f = np.array([1., .15]) if l < .05 else f/l; n = int(long*w/2)+2; step = max(w*.4, 1.); a = _trace(m, F, float(j), float(i), f[0], f[1], step, int(n*r.uniform(.6, 1.1)), w*over); b = _trace(m, F, float(j), float(i), -f[0], -f[1], step, int(n*r.uniform(.6, 1.1)), w*over); p = np.array(b[::-1]+a[1:], float)
            if len(p) < 2: p = np.array([[j-f[0]*w*.6, i-f[1]*w*.6], [j+f[0]*w*.6, i+f[1]*w*.6]])
            _rub(left, p, w*1.02); yield p[::2 if len(p) > 6 else 1]*q+[x0, y0], w*q*2.15


def lay(p, want, way, mask=None, sizes=((64, 9, .6), (24, 3.4, .5), (8, 1.5, .5)), miss=(.07, .05), jitter=.04, rest=None):
    """Paints what `want` says: broad first, then smaller and only where the paint has missed it. sizes: the broadest and the narrowest brush of each round, and how much of the edge it may cross. rest(n) hears that round n is done"""
    r = p.rng; H, W = want.shape[:2]; mask = np.ones((H, W), bool) if mask is None else mask
    for n, (most, least, over) in enumerate(sizes):
        if rest and rest(n): continue
        s = gaussian_filter(want, (most*.05+.4,)*2+(0,)); f = mask if n == 0 else mask & (gaussian_filter(np.abs(gaussian_filter(p.im, (.8, .8, 0))-s).sum(-1), 1.) > miss[min(n-1, len(miss)-1)]*3); a = s[f]
        if len(a) < 40: return
        k = (8, 12, 14)[min(n, 2)]; c = a[r.integers(len(a), size=2500)]; m = c[r.integers(len(c), size=k)]
        for _ in range(8): d = ((c[:, None]-m[None])**2).sum(-1).argmin(1); m = np.array([c[d == i].mean(0) if (d == i).any() else c[r.integers(len(c))] for i in range(len(m))])
        d = np.stack([((s-q)**2).sum(-1) for q in m], -1).argmin(-1)
        for i in np.argsort([-((d == i) & f).sum() for i in range(len(m))]):
            g = gaussian_filter(((d == i) & f).astype(np.float32), .7) > .45
            if g.sum() < 12: continue
            clip = np.clip(gaussian_filter((gaussian_filter(g.astype(np.float32), 1.2) > .12).astype(np.float32), .7)*1.1, 0, 1)
            for q, b in strokes(g, way, r, least, most, (5, 8, 10)[min(n, 2)], (.985, .95, .88)[min(n, 2)], over):
                y, x = np.clip(q[len(q)//2, ::-1].astype(int), 0, [H-1, W-1]); cc = np.clip(s[y, x]*(1+r.normal()*jitter), 0, 1); p.stroke(q, b*1.1, cc, mixed(cc, cc*.93, .6), dry=r.uniform(.1, .5), tooth=.14, streak=.08, pick=.05, ragged=.3, clip=clip)


def body(p, b, X, Y, k, pitch, light=(-.6, -.3, .6), air=None, much=0., least=1.5, small=1., clip=None):
    """Something out of `shape.Bodies`, at a place of the picture. air, much: how far it has gone into the haze. clip: where nothing stands before it"""
    pts = np.array([q[0]+d*np.array(e) for q in b.balls for d in (q[2],) for e in ((1, 0, 0), (-1, 0, 0), (0, 0, 1), (0, 0, -1), (0, 1, 0), (0, -1, 0))]+[q for o in b.limbs for q in o[:2]]+[q for o in b.sheets for q in o[:3]]+[q for h in b.hairs for q in h[0]]+[h[0] for h in b.dabs] or [[0, 0, 0]])
    n, c = np.sin(np.radians(pitch)), np.cos(np.radians(pitch)); u, v = pts[:, 0]*k, -(pts[:, 1]*n+pts[:, 2]*c)*k; m = 8+2*k; W, H = int(np.ptp(u)+2*m), int(np.ptp(v)+2*m); at = ((m-u.min())/W, (m-v.min())/H); s = Seen(b, (W, H), k, at, pitch, light=light, far=0, near=0); off = np.array([X+u.min()-m, Y+v.min()-m]); r = p.rng; fade = lambda q: q if air is None else mixed(np.asarray(q), rgb(air), much)
    for i in range(1, len(b.stuff)+1):
        w = s.what == i
        if w.sum() < 3: continue
        L, M, D = three(b.stuff[i-1][0]); size = np.sqrt(w.sum())
        for f, q, e in ((w, M, .97), (w & (s.tone < .42), D, .92), (w & (s.tone > .66), L, .85)):
            if f.sum() > 3:
                for a, wd in pulls(f, s.way, r, least=least, most=max(size*.4, 4), long=9, enough=e, over=.15, many=120): p.stroke(a+off, wd*1.06, fade(mixed(q, M, .12*r.random())), dry=.3, tooth=.12, pick=.05, ragged=.15, step=2, clip=clip)
    for q, wd, cc in b.hairs:
        if s.free(q[0], 3): p.stroke(np.array([s.on(a)[:2] for a in q])+off, max(wd*k*small, .9), fade(three(cc)[1]), dry=.3, tooth=.1, press=(1, .8, .3), step=2, pick=0, clip=clip)
    for q, wd, cc, looks, l in b.dabs:
        if s.free(q, 2): x, y, _ = s.on(q); w = max(wd*k, 1); p.stroke([(x+off[0]-w*(.3+l), y+off[1]), (x+off[0]+w*(.3+l), y+off[1])], w, fade(rgb(cc)), dry=.1, tooth=.1, step=1, pick=0, clip=clip)
