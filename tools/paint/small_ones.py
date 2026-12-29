"""python tools/paint/small_ones.py OUT.png [numbers]: sixteen small ones out of the ground of the heath, one of whom could go with Taper.

Each is painted three times: large, as small as in the game beside her, and asleep, when it is land again. About 8 units high, she is 22. Their front is -y, and the wind blows to the right.
"""
import concurrent.futures as cf
import sys

import numpy as np
from PIL import Image

import hand
from brush import Paper, letters, rgb
from people import taper
from shape import Bodies, Seen, turn

TAU = 2*np.pi
v3 = lambda *a: np.array(a, float)


def around(c, r, yaw, up):
    """A place on a ball, and the way out of it. yaw 0 is its front"""
    a, e = np.radians(yaw), np.radians(up); n = v3(np.sin(a)*np.cos(e), -np.cos(a)*np.cos(e), np.sin(e)); r = np.broadcast_to(np.asarray(r, float), 3); m = n/r; return np.asarray(c)+n*r, m/np.linalg.norm(m)


def face(b, c, r, eye=.52, wide=34, up=-4, nose=None, mouth='smile', shut=False, glance=(0, 0), size=1., cheek=0xE08E72):
    """Eyes low and far apart, a short blunt nose, a mouth that hardly shows"""
    for s in (-1, 1): p, n = around(c, r, s*wide, up); b.eye(p, eye, n, shut, glance)
    p, n = around(c, r, 0, up-15); w = np.mean(r)
    if nose: b.ball(p, (.36*size, .26*size, .24*size), nose, group='nose')
    q = mouth and [around(c, np.asarray(r)*1.02, a, up-u)[0] for a, u in {'smile': ((-13, 27), (-6, 32), (6, 32), (13, 27)), 'flat': ((-8, 30), (0, 30.5), (8, 29)), 'worried': ((-11, 33), (-4, 29), (4, 29), (11, 33)), 'o': ((-3, 28), (0, 33), (3, 28), (0, 26))}[mouth]]
    if q: b.pen(q, .15*size)
    if cheek:
        for s in (-1, 1): p, n = around(c, np.asarray(r)*1.01, s*(wide+16), up-20); b.dab(p, .42*size, cheek, n, .6)


def fur(b, c, r, rng, n, long, width, col, way=(0, 0, 0), only=None, stiff=.6):
    """Hairs all over a ball. way: where the wind or their weight takes them"""
    r = np.broadcast_to(np.asarray(r, float), 3)
    for _ in range(n):
        d = rng.normal(size=3); d /= np.linalg.norm(d)
        if only and not only(d): continue
        p = c+d*r*.93; o = d/r; o /= np.linalg.norm(o); l = long*rng.uniform(.6, 1.3); w = np.asarray(way, float); b.hair([p, p+o*l*stiff*.6+w*l*.25, p+o*l*stiff+w*l*.8], width*rng.uniform(.7, 1.3), col if isinstance(col, int) else col[rng.integers(len(col))])


def tuft(b, p, rng, n, long, width, col, lean=.7, spread=.6, wind=(1, 0, 0), area=None):
    """Stalks out of one place"""
    for _ in range(n):
        d = v3(rng.normal()*spread, rng.normal()*spread, 1); d /= np.linalg.norm(d); l = long*rng.uniform(.6, 1.2); q = np.asarray(p)+v3(rng.normal(), rng.normal(), 0)*(spread*.5 if area is None else np.asarray((*area, 0))*.5); w = np.asarray(wind, float)*lean; b.hair([q, q+d*l*.5+w*l*.14, q+d*l*.9+w*l*.62], width*rng.uniform(.7, 1.3), col if isinstance(col, int) else col[rng.integers(len(col))])


def foot(b, p, r, col, yaw=0, lift=0): b.ball(p, (r*.78, r*1.25, r*.62), col, rot=(yaw, -lift, 0), group=f'foot{len(b.balls)}')


def leg(b, points, r, col): b.tube(points, r, col, n=6, group=f'leg{len(b.limbs)}')


# ---- the sixteen. m: 'large', 'game' or 'asleep'

def cotton(b, m, g):
    W, S, R = (0xFFFDF4, 0xF6EEDD, 0xB8B0C0), (0xD9A878, 0xC08B5E, 0x7F5A4E), 0x9C5640
    if m == 'asleep':
        for x, y, h in ((-2.6, .6, 6.2), (.2, 1.4, 7.4), (2.4, .2, 5)):
            b.tube([(x, y, 0), (x+.4, y, h*.6), (x+1.5, y, h)], (.13, .1, .08), 0x8F8A4E); b.ball((x+2, y, h+.1), (1.3, .9, .85), W); fur(b, v3(x+2, y, h), (1.2, .8, .8), g, 26, 1.3, .16, (0xFFFBEF, 0xE4DAC4), way=(1.2, 0, -.25))
        foot(b, (1.6, -1.9, .4), .8, R, 40); return
    c = v3(1.4, 0, 5.4) if m == 'large' else v3(.6, 0, 5)
    b.ball(c+[.5, .5, .1], (2.7, 2.2, 2.3), W, group='fluff'); b.ball(c+[2.6, .5, .3], (1.8, 1.4, 1.5), W, group='fluff'); fur(b, c+[1, .5, .1], (3.1, 2.3, 2.3), g, 150, 2., .2, (0xFFFBEF, 0xF3EAD6, 0xD9CFC4), way=(1.3, 0, .1)); f = c+[-.9, -1.4, -.4]; b.ball(f, (1.75, 1.3, 1.6), S, rot=(-22, -18, 0), group='face')
    face(b, f, (1.8, 1.35, 1.65), .44, 36, 2, None, 'o', glance=(-.6, .1))
    if m == 'large':
        b.tube([(-3.2, 0, 0), (-3, 0, 5), (-2.2, 0, 10.4)], (.2, .16, .1), 0x9A9350, group='stalk'); tuft(b, (-2.2, 0, 10), g, 9, 2., .14, 0xA58A5A, spread=.25)
        for z in (6.2, 4.9): b.tube([f+[-.9, .1, -.3], (-2.2, -.4, z-.4), (-2.95, -.25, z)], (.26, .22, .3), S, group=f'arm{z}')
    for s, z in ((-.5, 4.4), (.7, 3.8)): e = v3(6.2 if m == 'large' else 3.4, s, z if m == 'large' else 1.2+s); leg(b, [c+[1.4, s-.6, -1.4], (c+[1.4, s-.6, -1.4]+e)/2-[0, 0, .5], e], .24, R); foot(b, e+[.3, 0, .1], .85, R, 70, 40)


def besom(b, m, g):
    T, F, H, G = 0x7A5440, (0xF0D0A6, 0xDDB487, 0x9C7460), (0xB56C8C, 0xC98AA2, 0x8C4F72), 0xD8B45E
    if m == 'asleep':
        b.ball((0, 0, .8), (3.4, 2.4, 1.3), 0x6E5A44); tuft(b, (-.6, 0, .8), g, 70, 4.2, .26, (0x7A5440, 0x8A6A48, 0x6E7046), spread=1.25); tuft(b, (-.4, 0, 2.2), g, 46, 3.2, .42, H, spread=1.2); foot(b, (2.9, -2, .5), .7, T, 50); return
    z = 1.5 if m == 'large' else .4; o = v3(0, 0, z); b.ball(o+[0, 0, -.3], .1, T)
    b.limb(o+[0, 0, 1], o+[0, 0, 3.4], 1.7, .8, T, flow=(0, 0, 1), group='broom')
    for a in np.linspace(0, TAU, 30): b.hair([o+[np.cos(a)*.7, np.sin(a)*.6, 3.3], o+[np.cos(a)*1.4, np.sin(a)*1.2, 1.8], o+[np.cos(a)*2.3-.3, np.sin(a)*1.9, .1+g.random()*.6]], .24, (T, 0x8A6A48, 0x5F4336)[g.integers(3)])
    b.limb(o+[0, 0, 3.2], o+[0, 0, 3.6], 1., 1., G, flow=(1, 0, 0), group='tie'); b.tube([o+[.8, -.5, 3.4], o+[2, -.7, 3.4], o+[2.9, -.6, 3]], (.2, .16, .08), G, group='tie')
    h = o+[0, -.1, 5.2]; b.ball(h, (2., 1.75, 1.75), F, group='head'); face(b, h, (2., 1.75, 1.75), .4, 40, -6, T, 'flat', cheek=None, glance=(.7, 0))
    for s in (-1, 1): b.tube([o+[s*.7, -.2, 3.9], o+[s*2.1, -.6, 3.7], o+[s*2.6, -.9, 4.7]], (.24, .2, .24), T, group=f'arm{s}')
    tuft(b, h+[0, .2, 1.], g, 46, 3.4, .5, H, spread=.42, lean=.8); tuft(b, h+[0, .1, 1.1], g, 14, 2.6, .24, 0x73774A, spread=.5)


def roller(b, m, g):
    L, F, R = (0xDCE0C2, 0xB9C2A0, 0x76847C), (0xF7DBB2, 0xE8C092, 0xAC8068), 0xA0604A
    if m == 'asleep':
        for x, y, r in ((0, 0, 2.6), (3.3, 1.1, 1.3), (-3, 1.4, 1.5), (2.2, -2.4, .9)): b.ball((x, y, r*.62), (r, r, r*.72), L, group=f'{x}'); fur(b, v3(x, y, r*.62), (r, r, r*.7), g, int(60*r/2), .7, .16, (0xE6E8CE, 0xA9B392, 0x8D9A80), only=lambda d: d[2] > -.1)
        return
    c = v3(0, 0, 3.4); b.ball(c, 3.3, L, group='ball'); fur(b, c, 3.3, g, 190, .8, .17, (0xEDEED8, 0xA9B392, 0x8D9A80), way=(.35, 0, 0), only=lambda d: not (d[1] < -.45 and abs(d[0]) < .72 and d[2] < .3))
    f = c+[0, -1.7, -.5]; b.ball(f, (2.1, 1.75, 1.75), F, group='face'); s = -1                                              # it has stopped upside down
    for x in (-1, 1): p, n = around(f, (2.1, 1.75, 1.75), x*32, -14); b.eye(p, .54, n, glance=(0, -.6)); p, n = around(f, (2.12, 1.77, 1.77), x*46, 8); b.dab(p, .42, 0xD98468, n, .6)
    p, n = around(f, (2.1, 1.75, 1.75), 0, 2); b.ball(p, (.36, .26, .24), R, group='nose'); b.pen([around(f, (2.14, 1.8, 1.8), a, u)[0] for a, u in ((-13, 16), (-6, 20), (6, 20), (13, 16))], .15)
    for x, t in ((-1.3, -.5), (1.4, .5)): leg(b, [c+[x, 0, 2.7], c+[x+t*.4, -.1, 4], c+[x+t*1.1, -.2, 4.9]], .3, R); foot(b, c+[x+t*1.3, -.5, 5.2], 1., R, -20*x, -60)
    for x in (-1, 1): b.tube([c+[x*2.7, -1.2, -.6], c+[x*3.6, -1.6, -1.6], c+[x*3.9, -1.9, -2.8]], (.26, .22, .3), R, group=f'arm{x}')


def digger(b, m, g):
    P, T, F, S = 0x5A4238, (0xA9A45A, 0x8A8646, 0x55573F), (0xF2CFA2, 0xE0B282, 0x9E7460), (0xB7C0CC, 0x8E98A8, 0x555D74)
    grass_ = (0xC9B25E, 0xA59A4C, 0x7F8444, 0xD8C47A)
    if m == 'asleep': b.ball((0, 0, .5), (4.4, 3.2, 1.5), T, group='lid'); tuft(b, (0, .2, 1.5), g, 190, 2.4, .24, grass_, spread=.3, area=(3.6, 2.6)); [b.ball((x, y, .2), .5, P, group='crumb') for x, y in ((-4.4, -1), (4.2, -1.6), (3, -2.8))]; return
    for a in np.linspace(0, TAU, 15): b.ball((np.cos(a)*(3.9+g.random()*.6), np.sin(a)*3.2-.4, .2), g.uniform(.45, .9), P, group=f'crumb{a}')
    c = v3(0, -.3, 2.4); b.ball(c, (2.7, 2.3, 2.7), P, group='body'); b.ball(c+[0, -1., .1], (2.2, 1.6, 1.7), F, group='face'); face(b, c+[0, -1., .1], (2.2, 1.6, 1.7), .68, 36, 4, P, None, glance=(.4, -.7), size=1.5)
    q = c+[.3, .5, 2.6]; b.ball(q, (3.9, 3.1, .85), T, rot=(0, 14, 10), group='lid'); b.ball(q-[0, 0, .55], (3.8, 3., .7), P, rot=(0, 14, 10), group='under'); tuft(b, q+[0, .2, .5], g, 170, 2.3, .26, grass_, spread=.3, area=(3.2, 2.5)); fur(b, q-[0, 0, .6], (3.6, 2.8, .4), g, 26, .9, .1, 0x4A362E, way=(0, 0, -1.2), only=lambda d: abs(d[2]) < .5)
    for s in (-1, 1): h = v3(s*3., -2.5, .9); b.ball(h, (1.25, .45, 1.25), S, rot=(s*18, -12, 0), group=f'spade{s}'); b.tube([c+[s*2.1, -.4, -.6], c+[s*3, -1, -.6], h+[0, .2, .4]], (.6, .5, .4), P, group=f'arm{s}')


def burr(b, m, g):
    B, F, H = (0xB9724C, 0x96523A, 0x5C3A3C), (0xF9DFB4, 0xEBC796, 0xAE856C), (0xC9A06A, 0xA9643F)
    if m == 'asleep':
        b.tube([(-3.4, 1, 0), (-2.6, 1, 4), (-1, .8, 7.4)], (.2, .16, .1), 0xA58F58)
        for p, r in (((-1, .8, 7.6), 1.), ((-3.3, .9, 4.6), .8), ((1.4, -1.2, 1.3), 1.4)): b.ball(p, r, B, group=f'{r}'); [b.hair([v3(*p)+d*r*.8, v3(*p)+d*r*1.35, v3(*p)+d*r*1.6+v3(d[1], -d[0], .2)*.25], .16, H[int(g.integers(2))]) for d in (lambda q: q/np.linalg.norm(q, axis=1)[:, None])(g.normal(size=(34, 3)))]
        return
    r = 2.; c = v3(0, 0, 3.3)
    b.ball(c, r, B, group='body'); d = g.normal(size=(90, 3)); d /= np.linalg.norm(d, axis=1)[:, None]
    for q in d:
        if q[1] < -.5 and abs(q[0]) < .75 and -.8 < q[2] < .6: continue
        t = v3(q[1], -q[0], .3); b.hair([c+q*r*.9, c+q*r*1.45, c+q*r*1.72+t*.12, c+q*r*1.6+t*.42], .24, H[int(g.integers(2))])
    b.ball(c+[0, -.85, -.1], (1.65, 1.4, 1.5), F, group='face'); face(b, c+[0, -.85, -.1], (1.65, 1.4, 1.5), .42, 42, 2, None, 'o' if m == 'large' else 'smile', glance=(0, -.8))
    for s in (-1, 1):
        e = c+[s*3.1, -1.2, 3.2]; b.tube([c+[s*1.5, -.5, .5], c+[s*2.9, -1, 1.2], e], (.26, .22, .2), B, group=f'arm{s}'); b.tube([e, e+[s*.1, -.1, .8], e+[-s*.6, -.2, .9], e+[-s*.7, -.2, .4]], (.2, .16, .14, .08), H[0], group=f'hook{s}')
        leg(b, [c+[s*.8, -.3, -1.6], (s*1., -.5, 1), (s*1.1, -.6, .5)], .22, B); foot(b, (s*1.2, -1.1, .45), .8, B, s*20)


def runner(b, m, g):
    S, L, F, Q = (0xE8CB82, 0xCDA657, 0x8A6A4C), 0xA5623C, (0xFFF6E2, 0xF3E3C4, 0xB39C88), (0xE3C473, 0xB98F45, 0xF1DC9C, 0x8F6E3C)
    if m == 'asleep': b.ball((0, 0, 1.2), (2.9, 2.5, 1.6), S, group='body'); fur(b, v3(0, 0, 1.2), (2.8, 2.4, 1.5), g, 130, 2.2, .24, Q, way=(1.1, 0, .2), only=lambda d: d[2] > -.2); foot(b, (-2.9, -1.5, .4), .8, L, -30); return
    b.put(0, 0, 0, 34 if m == 'large' else 10); c = v3(0, .8, 4.2); up = m == 'large'
    b.ball(c, (2., 2.6, 1.7), S, rot=(0, 14, 0), group='body'); fur(b, c, (2., 2.6, 1.7), g, 210, 1.7, .26, Q, way=(0, 1.1, -.1), only=lambda d: d[1] > -.15 or d[1] < -.62); fur(b, c+[0, -2.4, 3.3], (1.8, 1.6, 1.6), g, 60, 1.1, .24, Q, way=(0, 1.2, .1), only=lambda d: d[1] > -.1); [b.limb(c+[np.cos(a)*1.98, -.75+.12*np.sin(a*2), np.sin(a)*1.72-.1], c+[np.cos(a+.5)*1.98, -.75+.12*np.sin(a*2+1), np.sin(a+.5)*1.72-.1], .24, .24, 0xA5502F, group='tie') for a in np.arange(0, 6.2, .5)]
    for a in np.linspace(-1, 1, 13): e = c+[a*2.6, 4.6-abs(a), 2.4+g.random()*1.4]; b.hair([c+[a*.6, 1.9, .3], c+[a*1.4, 3.2, 1.3], e], .34, Q[int(g.integers(4))])
    b.tube([c+[0, -1.7, .6], c+[0, -2.5, 1.9], c+[0, -2.4, 3.]], (1., .75, .85), S, group='neck'); h = c+[0, -2.9, 4.1]; b.ball(h, (1.9, 1.7, 1.65), S, group='head'); b.ball(h+[0, -.6, -.35], (1.75, 1.35, 1.25), F, group='face'); face(b, h+[0, -.45, -.2], (1.85, 1.5, 1.4), .5, 40, -2, None, 'smile'); b.ball(h+[0, -2., -.55], (.62, .5, .36), 0xD08A52, group='nose')
    tuft(b, h+[0, .2, 1.3], g, 12, 2.2, .26, Q, spread=.35, wind=(.6, .9, 0))
    for s, l in ((-1, up), (1, False)): k = c+[s*1., -.2, -1.2]; e = v3(s*1.3, -2.4, 2.) if l else v3(s*1.2, .8 if up else -.2, .4); leg(b, [k, (k+e)/2+[0, -.7, .2], e], .36, L); foot(b, e+[0, -.7, 0], 1.15, L, s*12, 25 if l else 0)
    b.back()


def cup(b, m, g):
    C, W, D = (0xF3DCB6, 0xDDBB8E, 0x9A7A6C), (0xA9DDE2, 0x58A9BD, 0x2F6C88), 0xA98260
    blade = (0x7FA548, 0x5F8A3A)
    if m == 'asleep':
        for a in np.linspace(0, TAU, 10)[:-1]: q = v3(np.cos(a)*3.1, np.sin(a)*2.7, .18); b.ball(q, (1.2, .9, .28), C, rot=(np.degrees(a), 12, 0), group=f'plate{a}')
        b.ball((0, 0, .12), (2.5, 2.1, .2), W, flow=(1, 0, 0), group='water'); tuft(b, (.4, .2, .2), g, 5, 2.8, .26, blade, spread=.3); return
    b.limb((0, 0, 1.6), (0, 0, 2.7), 2.1, 2.62, C, flow=(1, 0, 0), group='bowl'); t = v3(.0, 0, 5.4)
    for i in range(18): a, e = i*TAU/18, (i+1)*TAU/18; w = lambda q: t+[np.cos(q)*2.75, np.sin(q)*2.5, .22*np.sin(q*3)]; b.limb(w(a), w(e), .36, .36, C, group='rim')
    b.ball(t+[0, 0, .05], (2.55, 2.3, .3), W, flow=(1, 0, 0), group='water'); tuft(b, t+[.5, .4, .2], g, 5, 2.9, .3, blade, spread=.22)
    c = v3(0, -.35, 3.); face(b, c, (2.5, 2.4, 2.1), .56, 33, 4, 0xC08A62, 'o', glance=(.2, -1)); b.pen([(-1.9, -1.9, 4.9), (-1.5, -2.2, 4.2), (-1.75, -2.2, 3.7)], .1, 0x6A4A3E); b.pen([(1.4, -2.4, 4.8), (1.7, -2.2, 4.4), (1.5, -2.3, 4.)], .1, 0x6A4A3E)
    for s in (-1, 1): b.tube([(s*2.3, -.6, 3), (s*3.7, -.9, 3.6), (s*3.3, -.8, 5.)], (.34, .3, .36), C, group=f'arm{s}'); foot(b, (s*1.35, -1.2+(.9 if s > 0 else 0), .5), 1.15, D, s*14); leg(b, [(s*1.2, -.2, 1.6), (s*1.3, -.4, .6)], .4, D)
    if m == 'large': b.ball((4.4, -.2, 5.8), (.4, .3, .28), W, group='drop'); b.ball((5.3, -.2, 5.2), (.24, .2, .2), W, group='drop2')


def root(b, m, g):
    B, hairs = (0xF1DAAE, 0xD5B184, 0x8F6C5C), (0xB98A60, 0xD5B184, 0x8B5B40)
    def hand_(e, d, s):
        for a in (-.5, 0, .5): b.tube([e, e+np.asarray(d)*.7+[a*.5, 0, 0], e+np.asarray(d)*1.3+[a*1., -.2, 0]], (.22, .16, .05), B, n=4, group=f'hand{s}')
    if m == 'asleep':
        b.tube([(-5.4, .4, 0), (-2.6, .2, 1.), (0, 0, 1.3), (2.8, -.3, 1.), (4.2, .2, .9)], (.2, .8, 1.3, 1.6, 1.1), B, n=16, group='body'); b.tube([(1.4, 0, 1), (.4, -1.9, .9), (-1.6, -2.8, 0)], (.5, .4, .12), B, group='c'); b.tube([(1.4, .4, 1.4), (.6, 2.2, 1.2), (-1.4, 2.9, 0)], (.4, .3, .1), B, group='d'); [b.hair([(4.4, 0, 1.2), (5.2+g.random(), g.normal()*.6, 1.6), (6.4+g.random(), g.normal(), 1.2+g.random())], .16, hairs[i % 3]) for i in range(16)]
        for x in (-1.6, .3, 2.2, 3.1): b.pen([(x, -1.1, 1.3), (x+.1, -.4, 2.2), (x, .5, 2.3)], .09, 0x8F6C5C)
        return
    big = m == 'large'
    if big: b.tube([(-6.5, .4, 9.6), (-2, .3, 10.2), (2.5, .4, 10), (7, .3, 10.8)], (.7, .6, .5, .3), (0xB7A898, 0x8C7C70, 0x54495A), n=12, group='branch'); c = v3(.9, 0, 4.4); e1, e2 = v3(-1.4, 0, 10.), v3(5.2, -.8, 6.4)
    else: c = v3(0, 0, 3.6); e1, e2 = v3(-3.4, -1.2, .7), v3(3.6, -1.2, .7)
    b.tube([c+[0, 0, 1.2], c+[0, 0, -.6], c+[.2, 0, -2.6], c+[.9, .2, -4.2 if big else -3.4]], (1.9, 1.8, .9, .12), B, n=14, flow=(1, 0, 0), group='body'); f = c+[0, -.05, .9]
    face(b, f, (1.9, 1.9, 1.9), .5, 36, -6, None, 'smile', glance=(.5, -.4), cheek=0xDD8E6E)
    for z, w in ((-1., 1.6), (-1.8, 1.2), (-2.5, .9)): b.pen([c+[-w*.5, -w*.95, z], c+[0, -w*1.08, z-.12], c+[w*.6, -w*.9, z+.05]], .09, 0x8F6C5C)
    for e, s_ in ((e1, -1), (e2, 1)): a = c+[s_*1.5, 0, .6]; q = (a+e)/2+([s_*.9, 0, .3] if big else [s_*1.2, 0, 1.9]); b.tube([a, q, e], (.42, .32, .28), B, n=9, group=f'arm{s_}'); hand_(e, (0, -.3, .35) if s_ < 0 and big else (.35, 0, .8) if big else (s_*.4, -.5, -.3), s_)
    for s_ in (-1, 1): e = c+[s_*1.5+(.6 if big else 0), -.5, -3.2]; b.tube([c+[s_*.7, 0, -1.7], c+[s_*1.4, -.2, -2.3], e], (.4, .3, .32), B, group=f'leg{s_}'); foot(b, e+[0, -.4, 0], .8, B, s_*20, 20 if big else 0)
    for _ in range(26): q = c+[g.normal()*.7, g.normal()*.5, 2.6]; b.hair([q, q+[.3+g.normal()*.4, g.normal()*.3, 1.], q+[1.5+g.normal()*.7, g.normal()*.5, 1.3+g.random()]], .17, hairs[int(g.integers(3))])


def stack(b, m, g):
    A, C, F, M = (0xD5D2CC, 0xADA9AA, 0x6B687C), (0xE4BF88, 0xC49A68, 0x7C605C), (0xF3E8D2, 0xDFCFB2, 0x9E8E84), (0x9FA85A, 0x7D8743, 0x4D5A3C)
    if m == 'asleep': b.ball((-.6, .4, 1.1), (2.6, 2.1, 1.3), A, group='1'); b.ball((3.1, -.6, .8), (1.9, 1.6, .95), C, rot=(20, 0, 8), group='2'); b.ball((-3.2, -1.5, .7), (1.4, 1.2, .8), F, rot=(0, 0, -20), group='3'); tuft(b, (-3.4, -1, 1.4), g, 12, 1., .2, (0x9FA85A, 0x7D8743), spread=.5); b.ball((1., -2.7, .35), (.8, .6, .45), A, group='4'); return
    w = 1 if m == 'large' else .55; c = v3(0, 0, 2.5); b.ball(c, (2.8, 2.3, 2.), A, rot=(0, 0, -5*w), group='1'); face(b, c, (2.8, 2.3, 2.), .46, 34, 6, None, 'worried', cheek=None, glance=(.7, -1.1))
    b.ball((.9*w, 0, 5.1), (2.2, 1.9, .95), C, rot=(-20, 0, 14*w), group='2'); h = v3(2.6*w, -.1, 7.2); b.ball(h, (1.5, 1.35, 1.05), F, rot=(0, 0, 30*w), group='3'); b.ball(h+[-.1, .2, .95], (.8, .75, .35), M, group='moss'); tuft(b, h+[-.1, .2, 1.1], g, 14, 1.1, .16, (0x9FA85A, 0xB9774A, 0x7D8743), spread=.4)
    for s in (-1, 1): foot(b, (s*1.6, -2., .45), 1.1, C, s*14)
    b.ball((-3.6, -1, 1.4), (.7, .6, .5), C, group='h1'); b.ball((3.9, -1.1, 3.2 if w == 1 else 1.4), (.7, .6, .5), C, rot=(0, 0, 20), group='h2')      # two pebbles for hands, held out against the fall


def house(b, m, g):
    H, F, S = (0xA9835A, 0x856140, 0x4E3C40), (0xF2D2A2, 0xDCB07C, 0x9A705A), ((0xD9CDB8, 0xB9AB98, 0x77707C), (0x9A6248, 0x7E4B3A, 0x4D3438), (0xAEB4B4, 0x8A9296, 0x565E70))
    wood = (0xB99266, 0x8F6A48, 0x6E5140, 0xC9B08C, 0x7A7462); yaw = 38 if m == 'large' else 25; b.put(0 if m == 'asleep' else -.5, 1.5, 0, 0 if m == 'asleep' else yaw)
    if m == 'asleep': b.put(0, -1, 0, 62)
    a, e = v3(0, -1.6, 2.4), v3(0, 5.4, 1.5); b.limb(a, e, 1.8, 1.2, H, flow=(0, 1, 0), group='tube')
    for i in range(20): q = i*TAU/20+g.random()*.2; o = v3(np.cos(q), 0, np.sin(q)); l = g.uniform(-.9, .5); b.limb(a+o*2.2+[0, l, 0], e+o*1.65+[0, g.uniform(-1.6, 1), 0], .42, .32, wood[int(g.integers(5))], group=f'stick{i}')
    for y, x, r, c in ((.4, .9, .95, 0), (2.6, -.4, .8, 1), (3.6, .8, .6, 2)): b.ball((x, y, 4.75-y*.2), (r, r*.9, r*.7), S[c], group=f'pebble{y}')
    tuft(b, (.2, 4.6, 2.6), g, 6, 3., .24, (0xD8BC6A, 0xB99A4E), spread=.25)
    if m == 'asleep': b.ball(a+[0, -.5, 0], (1.5, .5, 1.5), S[0], group='door'); b.back(); b.back(); return
    h = a+[0, -1.1, .2]; b.ball(h, (1.9, 1.5, 1.7), F, group='head'); face(b, h, (1.9, 1.5, 1.7), .6, 38, 0, 0xB97A58, 'flat', glance=(0, -.4))
    for s in (-1, 1): b.tube([h+[s*1.2, .3, -.9], h+[s*2.3, -.8, -1.2], (s*2., -4.4+(1 if s > 0 else 0), .4)], (.45, .42, .4), F, group=f'arm{s}'); foot(b, (s*2., -4.9+(1 if s > 0 else 0), .42), .95, F, s*10)
    b.back()


def kite(b, m, g):
    L, F, R = (0xF7DA92, 0xE9BE68, 0xA87A48), (0xFBE6BC, 0xF3D59E, 0xB98E68), 0xB2603A; big = m == 'large'
    def leaf_(u, half, bow, col):
        x = np.linspace(-1, 1, 11); h = half*np.sin(np.pi*(x*.5+.5)**.8)**.8; mid = [v3(a*u, -bow*(1-a*a), .5*np.sin(a*2.5)) for a in x]; b.sheet(([p+[0, .5, q] for p, q in zip(mid, h)], mid), col, col, flow=(1, 0, .3), group='blade1'); b.sheet((mid, [p+[0, .5, -q] for p, q in zip(mid, h)]), col, col, flow=(1, 0, -.3), group='blade2'); return mid
    if m == 'asleep':
        for x, y, r, w in ((0, 0, 10, .85), (3.6, 2., 60, .45), (-3.4, -1.4, -40, .42)): b.put(x, y, .5, r, w, -78); q = leaf_(4.4, 1.9, .5, L); b.pen([p+[0, -.1, 0] for p in q], .12, 0x8A5232); b.back()
        return
    c = v3(1., 0, 7.) if big else v3(2.6, 0, 9.4); b.put(*c, 0, 1 if big else .95, 26 if big else -34, -16); q = leaf_(5.6, 2.5, .8, L); b.pen([p+[0, -.1, 0] for p in q[:4]], .15, 0x8A5232); b.pen([p+[0, -.1, 0] for p in q[7:]], .15, 0x8A5232)
    for x, l in ((-3.2, .9), (3., 1.), (4., .7)): [b.pen([(x, -.5, .1), (x+.6, -.2, s*l*.7), (x+1.1, .1, s*l*1.2)], .09, 0xA5683C) for s in (-1, 1)]
    b.ball((-.2, -.9, -.1), (1.75, .8, 1.6), F, group='face'); face(b, v3(-.2, -.9, -.1), (1.75, .85, 1.6), .5, 38, 4, None, 'smile', glance=(-.7, .5))
    for s in (-1, 1): b.tube([(s*1.7-.2, -.8, .6), (s*2.5, -1.2, 1.1), (s*3., -1.4, 2.)], (.2, .17, .22), R, group=f'arm{s}'); leg(b, [(s*.8, -.7, -1.5), (s*.9+.5, -1.1, -2.6), (s*1.2+1.1, -1.3, -3.3)], .2, R); foot(b, (s*1.2+1.4, -1.6, -3.5), .9, R, s*20+30, 30)
    b.back(); b.pen([c+[-5.3, -.2, -1.5], c+[-6.4, -.6, -3.2], v3(-6.6, -1, .6) if big else v3(-7.2, 1.5, 9.)], .11, 0x6A5038)


def calf(b, m, g):
    T, H, F, N = (0xE6CB86, 0xCFAC62, 0x9A7C50), (0xF0DC9A, 0xC9A650, 0x9C7E40, 0xF8ECC0), (0xFFF4DC, 0xF2E0BC, 0xB29A88), 0xA0705E
    if m == 'asleep': b.ball((0, 0, 1.1), (3.3, 2.6, 1.6), T, group='body'); fur(b, v3(0, 0, .9), (3.1, 2.4, 1.6), g, 330, 2.4, .28, H, way=(.8, 0, -.3), only=lambda d: d[2] > -.1); foot(b, (2.7, -2.1, .4), .8, N, 60); foot(b, (1.5, -2.6, .4), .8, N, 40); return
    big = m == 'large'; b.put(0, 1.2, 0, 26 if big else 14); lift = 1.7 if big else 0
    c = v3(0, 1.1, 3.4+lift*.5); b.ball(c, (2.1, 2.6, 1.9), T, rot=(0, 26 if big else 0, 0), group='body'); fur(b, c, (2.1, 2.7, 1.9), g, 300, 1.7, .3, H, way=(.6, .3, -.6), only=lambda d: d[2] > -.4)
    for s in (-1, 1): leg(b, [(s*1.2, 2.4, 3+lift), (s*1.3, 2.6, 1.6), (s*1.3, 2.5, .6)], .62, T); foot(b, (s*1.35, 2.2, .5), 1., N); leg(b, [(s*1.5, -1, 2.6), (s*2.3, -2.6, 1.2 if big else 1.6), (s*2.5 if big else s*1.8, -4 if big else -1.6, .6)], .6, T); foot(b, (s*2.6 if big else s*1.8, -4.5 if big else -2, .5), 1.1, N, s*8)
    h = v3(0, -2.6, 4.5 if big else 5.); b.ball(h, (2.5, 2.1, 2.1), F, rot=(0, -12, 0), group='head'); face(b, h, (2.5, 2.1, 2.1), .54, 36, -6, None, 'smile'); b.ball(h+[0, -2.12, -.72], (.58, .34, .36), N, group='nose')
    fur(b, h+[0, .1, .2], (2.5, 2.1, 2.05), g, 300, 1.7, .32, H, way=(.75, .1, -.12), only=lambda d: d[1] > -.45 and d[2] > -.1 and (d[2] > .5 or d[1] > .15)); tuft(b, h+[-.3, -1.1, 1.75], g, 9, 1.5, .34, H, lean=1., spread=.5)
    for s in (-1, 1): b.ball(h+[s*2.95, -.5, .55], (1.35, .45, .75), (0xC98F52, 0xA8703E, 0x6E4A3A), rot=(0, 0, s*-24), group=f'ear{s}')
    t = c+[0, 2.4, 1.6 if big else .8]; b.tube([t, t+[.2, .5, 1.4], t+[1., .4, 2.4]], (.35, .25, .15), T, group='tail'); tuft(b, t+[.8, .4, 2.2], g, 22, 1.6, .26, H, spread=.35); b.back()


def slider(b, m, g):
    M, P, F, W = (0xB39184, 0x7F6056, 0x4A3A48), (0xF1DCB6, 0xD9BC92, 0x957768), (0xF4D9B4, 0xE2BC92, 0xA27C6A), 0x55403C
    if m == 'asleep': b.ball((0, 0, .1), (4.6, 3.1, .5), M, group='mud'); [b.ball((x, y, .45), (r, r*.8, .22), P, rot=(x*40, 0, 0), group=f'pl{x}') for x, y, r in ((-2.4, .8, 1.2), (.1, 1.3, 1.1), (2.3, .3, 1.2), (.4, -1.2, 1.1), (-2., -1.4, .9))]; return
    big = m == 'large'; b.put(0, .8 if big else 0, 0, -30 if big else -15)
    b.tube([(0, 7, .1), (0, 5.4, .2), (0, 3, .3)], (.9, 1.5, 2.2), W, group='track', flow=(0, 1, 0)); c = v3(0, 0, 1.7); b.ball(c, (3.3, 2.9, 1.7), M, group='body'); b.tube([(0, 1.6, 2.), (0, 3.6, 1.3), (.2, 5.2, .7)], (2., 1.4, .5), M, n=10, group='body')
    b.ball(c+[0, -1.2, -.25], (2.7, 1.9, 1.3), F, group='belly')
    face(b, c+[0, -.25, .1], (3.1, 2.85, 1.65), .56, 40, 22, None, 'smile', size=1.6, glance=(.4, -.4))
    for x, y, r in ((-.5, .2, 1.25), (-1.4, 1.7, .95), (1.1, 1.3, 1.05), (-.1, 3., .8)): b.ball((x, y, 3.55-abs(x)*.35-max(y-.5, 0)*.42), (r, r*.85, .3), P, rot=(x*50, 0, x*14), group=f'pl{x}{y}')
    for s in (-1, 1): b.ball((s*3.4, -.6, 1.1), (1.7, .8, .3), M, rot=(s*-24, 0, s*-14), group=f'fl{s}')
    if big: [b.ball((x, y, z), r, W, group='splash') for x, y, z, r in ((-3.6, -2.6, 1.3, .34), (3.4, -2.8, 1.6, .4), (-4.3, -1.2, 2.4, .24), (4.5, -1.6, 2.7, .26), (2.4, -3.8, .5, .4))]
    b.back()


def two(b, m, g):
    J, K, S, N = (0x8FA0C4, 0x55668F, 0x2F3657), (0xA39AC0, 0x6E6594, 0x3E3858), (0xFBE6C2, 0xEECB9E, 0xAE8670), 0x7E8A48
    if m == 'asleep':
        for a in range(7): e = v3(np.cos(a*.9+.2)*4.4, np.sin(a*.9+.2)*3, .5+a % 3*.7); b.tube([(-.4, 0, .3), e*.5+[0, 0, .8], e], (.3, .2, .1), 0x7A5A48, n=5, group='t'); [b.hair([e*t, e*t+v3(g.normal(), g.normal(), .7)*.9], .17, (N, 0x98A25A)[i % 2]) for i, t in enumerate(np.linspace(.35, 1, 14))]
        b.ball((.6, -1.4, 1.5), 1.5, J, group='1'); b.ball((-1.7, -.9, 1.1), 1.1, K, group='2'); b.ball((3.2, .4, .9), .8, J, group='3'); return
    c, d = v3(0, 0, 2.7), v3(.25, .1, 6.1); b.ball(c, (2.3, 2.1, 2.1), J, group='low'); b.ball(d, (1.75, 1.6, 1.6), K, group='high'); b.ball(c+[0, -.75, -.1], (1.9, 1.5, 1.5), S, group='f1'); b.ball(d+[0, -.55, -.1], (1.45, 1.2, 1.2), S, group='f2')
    f = c+[0, -.75, -.1]; p, n = around(f, (1.9, 1.5, 1.5), -34, -2); b.eye(p, .52, n, glance=(.4, -1)); face(b, d+[0, -.55, -.1], (1.45, 1.2, 1.2), .44, 34, -2, None, 'smile', size=.9); b.ball(around(f, (1.9, 1.5, 1.5), 0, -18)[0], (.34, .26, .24), K, group='nose'); b.pen([around(f, (1.94, 1.54, 1.54), a, u)[0] for a, u in ((-13, -34), (-4, -31), (4, -31), (13, -35))], .15)
    leg(b, [d+[.8, -.8, -1.2], d+[1.1, -1.9, -1.6], c+[1.1, -2.3, 1.3]], .24, K); foot(b, c+[1.05, -2.5, .35], .85, K, 8, -50); leg(b, [d+[-.9, -.8, -1.2], d+[-1.7, -1.6, -1.2], d+[-2.3, -2.2, -1.6]], .24, K); foot(b, d+[-2.5, -2.6, -1.6], .8, K, -20, 20)      # one foot lies on the eye of the one below
    b.tube([d+[1.2, -.4, .2], d+[2.6, -1, .4], d+[3.5, -1.5, .7]], (.24, .2, .22), K, group='arm'); b.ball(d+[3.7, -1.55, .75], .42, K, group='fist'); b.tube([d+[-1.3, -.5, -.2], d+[-2., -1.1, -.6], d+[-1.7, -1.5, -1.5]], (.24, .2, .24), K, group='arm2')
    for s in (-1, 1): foot(b, (s*1.35, -1., .5), 1.15, J, s*14); b.tube([c+[s*2., -.3, 0], c+[s*2.9, -.6, .9], c+[s*(2.3 if s > 0 else 2.6), -.7, 2.2]], (.28, .24, .26), J, group=f'a{s}')
    for a in range(9): q = d+[g.normal()*.3, g.normal()*.3, 1.4]; b.hair([q, q+[.3+g.normal()*.5, g.normal()*.4, .8], q+[1.2+g.normal()*.5, g.normal()*.5, 1.3+g.random()*.6]], .22, (N, 0x98A25A)[a % 2])


def coil(b, m, g):
    F, S, H = (0xD88B4C, 0xB0652F, 0x6B4038), (0xF6D9A8, 0xE4B981, 0xA0765C), (0xC97C3E, 0xE3B06A, 0x8E4E2C)
    big = m == 'large'; asleep = m == 'asleep'; n = 26; q = np.linspace(0, 1, n); lift = 3.2 if big else 0; c = v3(0, 0, (3.4 if not asleep else 2.4)+lift); size = .8 if asleep else 1.
    a = np.radians(200)+q*TAU*1.45; r = (3.1-2.2*q)*size; p = np.c_[c[0]+np.cos(a)*r, q*-.9, c[2]+np.sin(a)*r]; col = F if not asleep else (0xB9A060, 0x93793F, 0x5E4F44)
    b.tube(p, np.linspace(.8, .62, 6)*size, col, n=30, group='coil')
    for i in range(2, n-7): o = p[i]-c; o[1] = 0; o /= np.linalg.norm(o); t = v3(-o[2], 0, o[0]); [b.hair([p[i]+o*.6*size, p[i]+o*1.2*size-t*.3+[.2, s*.4, 0], p[i]+o*1.7*size-t*.9+[.5, s*.7, 0]], .26, H[int(g.integers(3))]) for s in (-1, 1)]
    if asleep: tuft(b, (2.6, .8, 0), g, 14, 5.5, .22, (0xB0652F, 0x93793F), spread=.35); return
    h = p[-1]+[0, -.6, -.1]; b.ball(h, (1.75, 1.4, 1.6), S, group='face'); face(b, h, (1.75, 1.4, 1.6), .58, 36, 2, None, 'smile' if not big else 'o', cheek=None, glance=(0, .6 if big else -.3))
    e = p[0]
    if big: b.tube([e, e+[-.9, 0, -1.8], e+[.6, 0, -3.2], e+[-.2, 0, -4.6]], (.75, .62, .55, .5), F, n=12, group='spring'); k = e+[-.2, 0, -4.8]; z = 30
    else: k = v3(-1.2, -.3, .5); b.tube([e, e+[-.4, 0, -1.3], k], (.75, .6, .5), F, group='spring'); z = 0
    for s in (-1, 1): foot(b, k+[s*.95+.2, -.7, 0], 1.15, F, s*24, z)


def stilts(b, m, g):
    P, R, F, L = (0xB98FA0, 0x93687E, 0x584158), (0xE9D49A, 0xC9AA66, 0x84694E), (0xFAEBCB, 0xEBCFA0, 0xA3856E), 0xA8894A
    plume = (0xB98FA0, 0x93687E, 0xD3B0B4, 0x7A566C)
    if m == 'asleep':
        for x, y, h in ((-1.6, 1, 8), (.4, 1.6, 9.5), (2, .6, 7.4)): b.tube([(x, y, 0), (x+.6, y, h*.6), (x+2, y, h)], (.17, .13, .08), L); [b.hair([(x+1.7+i*.05, y, h-1.4+i*.12), (x+2.6+g.random(), y+g.normal()*.3, h-1+i*.12), (x+3.8+g.random(), y+g.normal()*.5, h-1.6+i*.14)], .2, plume[i % 4]) for i in range(14)]
        foot(b, (-1.4, -1.6, .4), 1., L, 0); foot(b, (.6, -2, .4), 1., L, 20); return
    c = v3(0, 0, 7.6 if m == 'large' else 7.); b.ball(c, (1.95, 1.7, 1.75), R, group='body'); b.ball(c+[0, -.55, -.15], (1.75, 1.4, 1.45), F, group='face'); face(b, c+[0, -.5, -.1], (1.8, 1.45, 1.5), .46, 40, -4, 0xC98A5E, 'worried', cheek=None, glance=(0, .9))
    tuft(b, c+[0, .2, 1.3], g, 46, 3., .28, plume, spread=.34, lean=1.1)
    for i, (x, y, kx) in enumerate(((-2.7, -.6, -2.4), (1., -1.5, 2.2), (3.2, 1.4, 1.2)) if m == 'large' else ((-1.9, -.7, -1.6), (.8, -1.4, 1.2), (2.2, 1.2, 1.5))): e = v3(x, y, .4); k = v3(kx, y*.6, 4.3+i*.3); leg(b, [c+[(-1, .2, .9)[i], (0, -.4, .5)[i], -1.3], k, e], (.24, .3, .2), L); b.ball(k, .36, L, group=f'knee{i}'); foot(b, e+[0, -.5, 0], 1.15, L, x*8)


WHO = [  # who, name, what it is, all day, when afraid, and what I like about it if I would keep it
    (cotton, 'Cotton', 'cotton grass, on two bare feet', 'drifts, and holds on to things', 'lets go', None),
    (besom, 'Besom', 'a tuft of heather, tied up', 'hops, and sweeps its own tracks', 'stands there like a broom', None),
    (roller, 'Lichen ball', 'a ball of pale lichen', 'rolls, stops upside down', 'rolls away, wherever it is downhill', None),
    (digger, 'Turf cap', 'peat with a lid of turf', 'digs, comes up beside her', 'pulls the lid down', None),
    (burr, 'Burr', 'a burr with hooks', 'wants to be carried', 'clings to the nearest coat', None),
    (runner, 'Sheaf', 'straw with a string round its belly', 'runs ahead, runs back', 'puts its head into her coat', 'It runs, so one wants to run too. A bird, and straw all through'),
    (cup, 'Last sip', 'lake clay with the last water in it', 'carries it, spills nothing', 'covers it with both hands', 'From above one sees blue: the only water in the land'),
    (root, 'Rootling', 'a root with long arms', 'climbs whatever stands still', 'hangs on, eyes shut', None),
    (stack, 'Three stones', 'three stones, never glued', 'falls apart, piles itself up again', 'falls apart', None),
    (house, 'Twig house', 'somebody soft in a tube of sticks', 'drags its house, glues finds to it', 'goes in, shuts the door', None),
    (kite, 'Leaf on a string', 'a dry leaf', 'flies above her, tied to her plait', 'winds itself round her arm', None),
    (calf, 'Tussock', 'a clump of old grass, four feet', 'jumps about, wants to play', 'stands between her legs', 'It asks to play. Asleep, any clump of grass could be it'),
    (slider, 'Mudling', 'lake mud, its back dried up', 'slides on its belly', 'lies flat', None),
    (two, 'The two', 'two juniper berries', 'one walks, one says where to', 'both want to be below', None),
    (coil, 'Fern spring', 'a rolled up fern', 'winds itself up, jumps', 'rolls up tighter', None),
    (stilts, 'Plume', 'a reed on three legs', 'strides, trips, looks over the grass', 'stands among the reeds', None),
]
TONE = 0xEFE4CC


def picture(what):
    """One of the three pictures of one of them, as what it does to the paper"""
    i, m = what; f = WHO[i][0]; g = np.random.default_rng(100+i); b = Bodies(); b.deep = .5
    if m == 'game':
        W, H, k, pitch, at, line = 660, 600, 15, 56, (.47, .74), .8; h = taper(b, -5, 0, looks=52 if f is not kite else 20); b.deep = .8
        if f is burr: b.put(h[0]-5+8.2, h[1]-1.6, h[2]+3.4, 25, .85, -38)                      # on the brim of her hat, on the side without wind
        else: b.put(9. if f is not kite else 7., -7 if f is not kite else -3, 0, -10, 1., -14 if f not in (house, slider, calf) else 0)
        f(b, m, g); b.back()
    else:                                                                                       # as large as there is room for
        W, H, pitch, line = (560, 560, 20, .40) if m == 'large' else (600, 470, 56, .42); f(b, m, g); c, n = np.cos(np.radians(pitch)), np.sin(np.radians(pitch))
        q = np.array([[p[0]+s*r, -(p[1]*n+p[2]*c)+s*r] for p, _, r, *_ in b.balls for s in (-1, 1)]+[[p[0], -(p[1]*n+p[2]*c)] for o in b.limbs for p in o[:2]]+[[p[0], -(p[1]*n+p[2]*c)] for h in b.hairs for p in h[0]]+[[p[0], -(p[1]*n+p[2]*c)] for o in b.sheets for p in o[:3]]); z = len(b.hairs)*3; hard = q if not z else np.vstack([q[:len(b.balls)*2+len(b.limbs)*2], np.percentile(q, (3, 98.5), axis=0)]); lo, hi = hard.min(0), hard.max(0); k = min((W-80)/(hi[0]-lo[0]), (H-84)/(hi[1]-lo[1]), 54 if m == 'large' else 40); at = (.5-(lo[0]+hi[0])/2*k/W, .52-(lo[1]+hi[1])/2*k/H)
    p = Paper(W, H, TONE, 20+i); v = Seen(b, (W, H), k, at, pitch, far=60, near=40, light=(-.55, -.45, .7)); behind = 0xA98CA0 if f is cotton else None
    if behind: yy, xx = np.mgrid[0:H, 0:W]; p.wash(1.15-np.hypot((xx-W*.55)/W, (yy-H*.45)/H)*2., behind, .6, edge=.2, bleed=26)
    hand.ink(p, v, line=line, stalks=hand.shorn(v, [q for q in hand.grass(v, p.rng, 26 if m == 'large' else 60 if m == 'game' else 18, tall=3.6, near=9, far=12 if m != 'game' else 26, wide=9 if m != 'game' else 24) if m != 'large' or q[1] > 1.5 or p.rng.random() < .25]), ground=(0xDDC391, 0xCBA66E), lose=.45)
    r = np.clip(p.im/p.bare, 0, 1.12); yy, xx = np.mgrid[0:H, 0:W]; rim = np.clip(np.minimum.reduce([xx, yy, W-1-xx, H-1-yy])/34, 0, 1); r = 1+(r-1)*(rim*rim*(3-2*rim))[..., None]
    if m != 'large': r = np.asarray(Image.fromarray((r*200).astype(np.uint8)).resize((W//2, H//2), Image.LANCZOS)).astype(np.float32)/200
    return r


if __name__ == '__main__':
    pick = [int(a)-1 for a in sys.argv[2:]] or list(range(len(WHO))); todo = [(i, m) for i in pick for m in ('large', 'game', 'asleep')]
    with cf.ProcessPoolExecutor(6) as ex: r = dict(zip(todo, ex.map(picture, todo)))
    from sheet import page
    page(sys.argv[1], 'Somebody small who goes along', 'Large, as small as in the game beside Taper, and asleep. Out of the ground of the heath, about a third as high as she is.', [(i+1, WHO[i][1:], [r[i, m] for m in ('large', 'game', 'asleep')]) for i in pick], min(4, len(pick)), TONE)
