"""Trees out of limbs, grown in the wind: whatever wants to grow into it dies back, and whatever turns away lives."""
import numpy as np


def grow(b, start, way, length, r, rng, bark, wind=(1, 0), bow=.5, rise=.2, forks=3, depth=4, spread=.7, flat=0., tips=None, keep=.35, taper=.62, min_r=.12, crook=.16):
    """One limb and whatever grows out of it. bow: how much the wind turns it. rise: how much it wants up. tips: gets the end of each twig as (place, way, r)"""
    p = np.array(start, float); d = np.array(way, float); d /= np.linalg.norm(d); w = np.array([wind[0], wind[1], 0.]); n = 5; pts = [p.copy()]; ds = [d.copy()]
    for i in range(n): d = d+w*bow/n*(1.2 if depth < 4 else .8)+np.array([0, 0, rise/n])+rng.normal(size=3)*crook; d[2] *= 1-flat; d /= np.linalg.norm(d); p = p+d*length/n; p[2] = max(p[2], .5); pts.append(p.copy()); ds.append(d.copy())
    end = max(r*taper, min_r); b.tube(pts, np.linspace(r, end, n+1), bark, n=7 if depth > 1 else 3)
    if depth <= 0 or length < 1.5:
        if tips is not None: tips.append((p, d, end))
        return
    for j in range(forks):
        t = 1. if j == 0 else rng.uniform(keep, .95); i = min(int(t*n), n); s = rng.normal(size=3); s -= ds[i]*(s@ds[i]); s /= np.linalg.norm(s)+1e-9
        if s@w < 0 and rng.random() < .7: s = s-2*w*(s@w)
        grow(b, pts[i], ds[i]*(1-spread*.4)+s*spread, length*rng.uniform(.55, .8), max(r+(end-r)*t, min_r)*(.86 if j == 0 else .62), rng, bark, wind, bow, rise, forks, depth-1, spread, flat, tips, keep, taper, min_r, crook)
