"""python tools/paint/what_grows.py OUT [numbers]: eighteen ways in which something lives on the heath after a hundred years of wind.

Each is painted three times: dry from the ground, dry from the game's camera with Taper, and from there again after the water. What comes back comes back from where it was alive.
Two pages, OUT-trees.png and OUT-ground.png. The wind blows to the right. Taper is 22 high.
"""
import concurrent.futures as cf
import sys

import numpy as np
from PIL import Image

import hand
from brush import Paper
from people import taper
from shape import Bodies, Seen
from trees import grow

TAU = 2*np.pi
v3 = lambda *a: np.array(a, float)
DEAD = (0xD6CCBC, 0xA79B90, 0x625867)          # wood that the wind has polished
LIVE = (0xB9805A, 0x8A5A44, 0x4C3440)          # bark that still carries something
DARK = (0x8C7468, 0x5F4C4B, 0x352C3A)
SAND = (0xF6E8C4, 0xE3CA98, 0x9A8778)
ROCK = (0xC3BEB6, 0x918C8E, 0x565468)
EARTH = (0x9A7657, 0x6E5142, 0x40303A)
GREEN = ((0xBFCB66, 0x8DA44C, 0x4B6845), (0xCFD27C, 0xA0AE55, 0x5A7446), (0xA6BC62, 0x748F49, 0x3D5942))
STRAW = (0xE2C987, 0xC9A864, 0xA98B52, 0xEEDDA6)
BLADE = (0x9DB152, 0x7C9547, 0xBCC769, 0x5F7C43)


def clump(b, p, r, g, n=5, flat=.5, col=GREEN, stream=.8):
    """Leaves as somebody sees them with half shut eyes: a few flat heaps that stream away"""
    for i in range(n): q = np.asarray(p, float)+v3(g.normal()*r*.55+stream*r*i/n, g.normal()*r*.45, g.normal()*r*flat*.4); s = r*g.uniform(.55, .85)*(1-.35*i/n); b.ball(q, (s*1.35, s, s*flat), col[int(g.integers(len(col)))], rot=(g.uniform(-15, 15), 0, g.uniform(-14, 4)), flow=(1, 0, .15), group='leaf')


def blooms(b, places, g, n, r, col, w=.9):
    """Flowers, as single touches"""
    places = [np.asarray(p, float) for p in places]
    for _ in range(n): p = places[int(g.integers(len(places)))]; b.dab(p+g.normal(size=3)*[r, r, r*.45]+[0, 0, r*.45], w*g.uniform(.7, 1.3), col if isinstance(col, int) else col[int(g.integers(len(col)))], None, .25)


def twigs(b, p, way, g, n, long, col, w=.28, spread=.45):
    for _ in range(n): d = np.asarray(way, float)+g.normal(size=3)*spread; d /= np.linalg.norm(d); l = long*g.uniform(.5, 1.2); q = np.asarray(p, float); b.hair([q, q+d*l*.5, q+d*l+v3(l*.28, 0, -.05*l)], w*g.uniform(.7, 1.4), col if isinstance(col, int) else col[int(g.integers(len(col)))])


def blades(b, p, g, n, long, col, area=(1, 1), lean=.7, w=.34, up=1.):
    for _ in range(n): q = np.asarray(p, float)+v3(g.normal()*area[0], g.normal()*area[1], 0); l = long*g.uniform(.6, 1.25); s = g.normal()*.25; b.hair([q, q+v3(l*lean*.25, s*l*.5, l*.55*up), q+v3(l*lean*.9, s*l, l*.8*up)], w*g.uniform(.7, 1.3), col[int(g.integers(len(col)))])


def roots(b, p, r, g, n, long, col):
    for a in np.linspace(0, TAU, n+1)[:-1]+g.random(): l = long*g.uniform(.6, 1.2); d = v3(np.cos(a), np.sin(a), 0); p = np.asarray(p, float); b.tube([p+[0, 0, r*1.1], p+d*l*.45+[0, 0, r*.4], p+d*l+[0, 0, -.4]], (r*.6, r*.36, r*.1), col, n=6)


def fray(b, tips, g, n, long, col, way=(1, 0, .12), w=.26, spread=.4):
    """Where a bough ends it goes out in thin twigs, and between them is sky"""
    for p in tips: twigs(b, p[0]-p[1]*long*.3, p[1]*.6+np.asarray(way), g, n, long, col, w, spread)


SILVER = (0xA79B90, 0x877B7A, 0xC9BFB0, 0x6B606A)


# ---- trees and shrubs. wet: after the water. g: its own dice, the same ones dry and wet for everything that is drawn before `wet` is asked

def lying(b, wet, g):
    p = [(-21, 0, -1), (-20.5, 0, 6), (-14, 0, 11), (-4, 1, 7.5), (6, 0, 3), (15, -1, 3.6), (24, 0, 8)]; b.tube(p, (4.2, 3.7, 3.3, 2.8, 2.5, 1.9, 1.), DEAD, n=22); roots(b, (-21, 0, 0), 3.2, g, 5, 9, DEAD); tips = []
    for x, y, z, w, l in ((-15, 0, 12, (.9, .5, .5), 10), (-6, 1, 9, (1, -.5, .35), 13), (2, 1, 5, (1, .6, .3), 14), (12, -1, 5, (1, -.4, .4), 13), (22, 0, 8, (1, .2, .3), 11)): grow(b, (x, y, z), w, l, 1.5, g, DEAD, bow=1.3, rise=.05, forks=3, depth=2, spread=.55, flat=.25, tips=tips)
    fray(b, tips, g, 4, 8, SILVER)
    for x in (4, 7.5, 11): roots(b, (x, 0, 0), 1.6, g, 3, 5, LIVE)                              # where its belly lies on the ground it has made new roots
    if wet:
        b.tube([(1, -1.4, 4.4), (6, -1.8, 3), (13, -2.4, 3.2), (22, -.8, 7.4)], (1., 1.5, 1.3, .6), LIVE, n=12)
        for x, z, r in ((6, 5.5, 4.5), (12, 6.5, 5.5), (19, 9.5, 6), (27, 11, 5), (34, 11, 3.4)): clump(b, (x, g.normal()*2, z), r, g, 5, .42)
        clump(b, (8, -5, 1.4), 3.4, g, 4, .4); blooms(b, [(12, -2, 8), (20, -1, 11), (28, 0, 12)], g, 26, 3.6, (0xF6E9CF, 0xE9B7A0))


def flag(b, wet, g):
    b.tube([(0, 0, -1), (-.6, 0, 14), (2, 0, 30), (8, 0, 47), (12, 0, 51)], (3.4, 2.5, 1.7, .6, .15), DEAD, n=20, flow=(0, 0, 1)); roots(b, (0, 0, 0), 2.6, g, 6, 9, DEAD); b.tube([(2.4, -1.7, 0), (1.4, -1.6, 13), (3, -1., 29)], (1.2, 1., .4), LIVE, n=12, flow=(0, 0, 1)); tips = {}
    for i, (z, l, y, up) in enumerate(((13, 13, -.5, -.1), (18, 21, .35, .12), (23, 12, -.2, .3), (30, 19, .1, .02), (36, 9, -.4, .35), (41, 13, .25, .1), (46, 7, 0, .1))):
        x = -.6+max(z-14, 0)*.22; tips[i] = []; grow(b, (x, 0, z), (1, y, up), l, .95, g, DEAD, bow=.6, rise=-.12, forks=4, depth=2, spread=.5, flat=.35, tips=tips[i], min_r=.1, crook=.22); fray(b, tips[i], g, 5, 7, SILVER, (1, 0, -.02), .24, .3)
    for z in (10, 19, 27, 34): b.tube([(max(z-14, 0)*.2-1, 0, z), (max(z-14, 0)*.2-3.6, g.normal()*1.5, z+.8)], (.8, .3), DEAD, n=3)      # what grew into the wind is broken off
    if wet:
        for i in (0, 1, 2, 3):
            q = [t[0] for t in tips[i]]
            for j in range(i % 2, len(q), 4): clump(b, q[j]+[0, 0, .3], 2.7, g, 4, .28, stream=1.5)


def ramp(b, wet, g):
    h = lambda x: 1.5+18*np.clip((x+22)/40, 0, 1)**1.25
    for x in np.linspace(-19, 17, 17):
        for y in g.uniform(-6.5, 6.5, 2): b.tube([(x-3, y, 0), (x-1, y, h(x)*.5), (x+2.5, y*1.1, h(x))], (.75, .55, .2), DARK, n=6); twigs(b, (x+1, y, h(x)*.82), (1, 0, .38), g, 10, 7, (0x5F4C4B, 0x7D6660, 0x43363F, 0x9A8478), .3, .3)
    for x in np.linspace(-14, 14, 8): b.ball((x, .5, h(x)*.52), (4.4, 6, h(x)*.34), (0x7A6560, 0x574648, 0x332B39), rot=(0, 0, -24), group='core')
    for x, y in ((12, -5), (17, -3), (15, 4)): b.tube([(x-3, y, 0), (x-2, y, 8), (x+3, y, 16)], (1.2, 1, .5), DARK, n=7)
    if wet:
        for x in np.linspace(-9, 19, 10): clump(b, (x, g.normal()*2.6, h(x)*.9), 3.2+.09*(x+9), g, 4, .5)
        blooms(b, [(x, y, h(x)+.6) for x in np.linspace(0, 21, 12) for y in (-5, -2, 1, 4)], g, 150, 1.7, (0xFFF9EC, 0xF6EAD8, 0xFFFFFF), .95)


def double(b, wet, g):
    O = np.array([(-9.5, 0), (-8.6, 7), (-5.6, 17), (-3.4, 22.5), (.4, 21), (2, 13.4), (5.4, 12), (8.6, 7.6), (10.4, 0)], float)      # the outline that both of them have
    def slab(x0, k, col, group):
        F = [v3(x0+x*k, -5+z*.13, z*k) for x, z in O]; B = [v3(x0+x*k+.8, 6-z*.13, z*k*.98) for x, z in O]; b.sheet((F, [v3(p[0], -5.6, 0) for p in F]), col, col, group=group+'f', flow=(.35, 0, 1)); b.sheet((B, F), col, col, group=group+'t'); b.sheet((B, [v3(p[0], 6.4, 0) for p in B]), col, col, group=group+'b')
    slab(-13, 1., ROCK, 'rock'); b.ball((-24, -4, .8), (2.6, 2.2, 1.7), ROCK, group='chip'); b.pen([(-17.6, -4.2, 6), (-15.4, -3.8, 10), (-15.8, -3.2, 15)], .32, 0x5B5768); slab(10, .95, DARK if not wet else GREEN[2], 'core')
    col = (0x6B5753, 0x9A8372, 0x453842, 0xB59C86) if not wet else BLADE; t = np.linspace(0, 1, 60); X = np.interp(t*8, range(9), O[:, 0]); Z = np.interp(t*8, range(9), O[:, 1])
    for _ in range(520):                                                                                 # out of twigs, and all of them end where the stone ends
        x = g.uniform(-9, 10); top = np.interp(x, X, Z); z = top*np.sqrt(g.random()); q = v3(10+x*.95, -5.2+z*.13 if g.random() < .7 else g.uniform(-4, 5), z*.95); dx = 1.6; up = np.clip((np.interp(x+dx, X, Z)-top)/dx, -1.6, 1.6)*(z/(top+1e-6)); w = v3(1, g.normal()*.25, up+g.normal()*.35); w *= g.uniform(1.6, 3.4)/np.linalg.norm(w); b.hair([q, q+w*.5+[0, -.3, .12], q+w], .32*g.uniform(.7, 1.4), col[int(g.integers(4))])
    roots(b, (9, -4, 0), 1.2, g, 5, 7, LIVE)
    if wet: b.tube([(6.4, 0, 20), (7, 0, 24.5), (11, 0, 26.6), (18, 0, 26)], (.5, .42, .3, .12), LIVE, n=9); clump(b, (13, 0, 26.8), 1.8, g, 4, .4, stream=2.4); blooms(b, [(6, -3, 16), (3, -5, 8), (12, -4, 10), (16, -5, 5)], g, 40, 2., (0xF2C84B, 0xF7DF8C), .8)


def root_only(b, wet, g):
    b.tube([(0, 0, -1), (-.4, 0, 9), (1, 0, 19), (3.4, 0, 27)], (6.4, 4.9, 4.2, 2.8), DEAD, n=14, flow=(.1, 0, 1)); roots(b, (0, 0, 0), 4.6, g, 7, 13, DEAD)
    for a, l in ((-.7, 6.5), (.1, 9), (.8, 5)): b.tube([(3+a, a*2, 25), (4.6+a*2, a*3, 25+l*.6), (6.5+a*3, a*3.4, 26+l)], (1.5, .8, .1), DEAD, n=6)      # splinters where it broke
    for z, l, y in ((17, 17, -1), (22, 14, 1.5)): b.tube([(1.4, y, z), (8, y*2, z+3.4), (1.4+l, y*3, z+2.6), (5+l, y*3.4, z+.4)], (2., 1.4, .8, .2), DEAD, n=10); twigs(b, (l, y*3, z+2.6), (1, 0, -.1), g, 5, 5, 0xA79B90, .45, .3)
    b.ball((-.5, -4.2, 8.5), (2.1, 1.6, 4.6), (0x5B4A50, 0x3C313B, 0x211C28), rot=(0, 0, 8), group='hollow')
    for a in np.linspace(-.6, 3.7, 9): c = v3(np.cos(a)*6.4, np.sin(a)*-5.4, .7); b.ball(c, (1.9, 1.7, 1.3), LIVE, group='burl')                              # the swelling at its foot in which buds sleep
    if wet:
        for a in np.linspace(-.8, 3.9, 17):
            c = v3(np.cos(a)*6.8, np.sin(a)*-5.8, 1); h = g.uniform(7, 14)*(1.15 if np.cos(a) > 0 else .7); e = c+v3(np.cos(a)*2+h*.35, -np.sin(a)*2.4, h); b.tube([c, (c+e)/2+[-.8, 0, .8], e], (.55, .4, .2), LIVE, n=6); clump(b, e-[.6, 0, 1.6], 2.7, g, 3, .75, stream=.6)
            if a % .6 < .35: clump(b, c+[0, 0, 2.2], 2.6, g, 2, .7)


def ring(b, wet, g):
    twigs(b, (0, 0, .4), (.6, 0, .35), g, 26, 8, (0xA79B90, 0xC9BFAF, 0x7C7078), .5, 1.); [b.tube([(np.cos(a)*2, np.sin(a)*2, .8), (np.cos(a)*7, np.sin(a)*6, 1.6), (np.cos(a)*12, np.sin(a)*10, 1.)], (1., .9, .6), DEAD, n=6) for a in np.linspace(.5, 5.8, 9)]
    old = ((0xA79C62, 0x7F7A50, 0x4B4A46), (0x97915E, 0x6F6F4D, 0x434647), (0xB3A067, 0x8D7B50, 0x544A46))
    for a in np.linspace(.62, TAU-.62, 21):                                                               # it is open on the side without wind
        r = g.uniform(.94, 1.08); c = v3(np.cos(a)*18*r, np.sin(a)*15*r, 0); h = 2.4+2.6*(.5+.5*np.cos(a))+g.random(); clump(b, c+[0, 0, h*.7], h*(1.25 if wet else 1.05), g, 4, .62, GREEN if wet else old, stream=.7); twigs(b, c+[0, 0, h], (1, 0, .5), g, 7, 4, (0x8A7C52, 0x5C5A48) if not wet else BLADE, .4, .4)
    if wet: blades(b, (0, 0, 0), g, 210, 3.6, BLADE, (6.2, 5.2)); blooms(b, [(x, y, 2.4) for x in (-5, 0, 5, 9) for y in (-5, 0, 4)], g, 60, 2, (0xFFF6E0, 0xF2C84B, 0xC98BC0), .95)


def dune(b, wet, g):
    b.ball((0, 0, 1), (15, 10.5, 9.6), SAND, flow=(1, 0, 0), group='dune1'); [b.pen([(x-3, -10.4*np.sqrt(max(1-((x-3)/15)**2-(z/9.6)**2, .02)), z+1), (x+2, -10.6*np.sqrt(max(1-((x+2)/15)**2-((z+.8)/9.6)**2, .02)), z+1.8), (x+7, -10.5*np.sqrt(max(1-((x+7)/15)**2-((z+.3)/9.6)**2, .02)), z+1.3)], .3, 0xA98F70) for x, z in ((-5, 2), (1, 3.6), (4, 1.2), (-2, 5.4))]; b.ball((15, 0, -.4), (21, 7, 5.6), SAND, flow=(1, 0, 0), group='dune'); b.ball((-8, 0, -1), (10, 11.5, 6), SAND, flow=(1, 0, 0), group='dune')
    for y, z in ((-7, 4), (-4, 6.4), (-1, 7.4), (2.6, 7), (5.6, 5)): l = g.uniform(8, 13); b.tube([(-9.5, y*.8, z+.6), (-15, y, z*.95), (-14.6-l*.3, y*1.2, z*.45), (-14-l, y*1.4, -.4)], (1.25, 1., .7, .2), DARK, n=10)      # the wind has dug its roots out
    top = [(x, y, 1+9.6*np.sqrt(max(1-(x/15)**2-(y/10.5)**2, .05))) for x, y in ((-7, -3), (-5, 3), (-2, -5), (-1, 0), (2, 4), (4, -4), (6, 1), (9, -2), (9, 4))]
    for p in top:
        for _ in range(3): d = v3(.7+g.normal()*.3, g.normal()*.45, .9); l = g.uniform(5, 9); q = v3(*p); b.tube([q, q+d*l*.55, q+d*l+[l*.45, 0, -.2*l]], (.55, .4, .14), LIVE, n=5); twigs(b, q+d*l*.8, (1, 0, .3), g, 7, 5.5, (0x6E4C42, 0x9A705A, 0x4C3440), .28)
    if wet:
        for p in top: clump(b, v3(*p)+[2, 0, 2.6], 4.2, g, 5, .62, stream=.6)
        for x, y, z in ((-9, -6, 4), (-2, -8.4, 4), (6, -7, 4.6), (14, -5, 3.6), (21, -3, 3), (16, 2, 4.6), (27, 0, 2.2)): clump(b, (x, y, z), 3.4, g, 4, .4)
        blooms(b, [v3(*p)+[3, -1, 4] for p in top]+[(-2, -8, 5), (14, -5, 5)], g, 80, 2.4, (0xF2C84B, 0xF9E08A), .95)


def went_on(b, wet, g):
    b.ball((-19, 0, 7), (2.6, 8.5, 9), EARTH, rot=(0, 0, 8), group='plate')
    for a in np.linspace(0, TAU, 15)[:-1]: l = g.uniform(9.5, 14); b.tube([(-20.5, 0, 7.4), (-21.6, np.cos(a)*l*.6, 7.4+np.sin(a)*l*.6), (-21+g.normal(), np.cos(a)*l*.95, max(7.4+np.sin(a)*l, .2))], (1.5, .9, .15), DARK, n=6)
    b.tube([(-19, 0, 7), (-9, 0, 5), (4, 1, 3), (17, .4, 2.4), (29, 0, 1.4)], (3.8, 3.3, 2.7, 1.9, .6), DEAD, n=18); [twigs(b, (x, 0, 2.4), (1, 0, 0), g, 6, 8, 0xA79B90, .5, .5) for x in (23, 28)]; tops = []
    for x, h in ((-13, 21), (-6.5, 19), (0, 16), (6.5, 12.5), (13, 9), (19, 6)): z = 7-(x+19)*.11; b.ball((x, 0, z-.8), (2, 1.8, 1.6), LIVE, group='knob'); p = v3(x+h*.22, g.normal(), z+h*.72); b.tube([(x, 0, z-1), (x-.3, 0, z+h*.35), p], (1.2, 1., .55), LIVE, n=8); t = []; grow(b, p, (.75, g.normal()*.2, .8), h*.32, .55, g, LIVE, bow=.8, rise=.2, forks=3, depth=2, spread=.6, tips=t, min_r=.14); tops.append((p, h)); fray(b, t, g, 5, h*.36, (0x8A5A44, 0x5F4C4B, 0xA9775A), (.9, 0, .45), .26)      # boughs that were on its upper side are trees now
    if wet:
        for p, h in tops: clump(b, p+[h*.12, 0, h*.14], h*.30, g, 8, .62, stream=.55)


def two(b, wet, g):
    b.tube([(-9, 0, -1), (-6, 0, 10), (-1.5, 0, 21), (5, 0, 31), (12, 0, 36)], (4, 3.3, 2.7, 1.9, .5), DEAD, n=18); roots(b, (-9, 0, 0), 3, g, 5, 9, DEAD); grow(b, (1, 0, 25), (1, -.3, .5), 12, 1.4, g, DEAD, bow=1, rise=0, forks=3, depth=1, spread=.5); b.tube([(-5.6, 0, 12), (-8.4, .6, 15.4)], (1.2, .4), DEAD, n=3)
    t = np.linspace(0, 1, 15); x = 9-13.5*np.clip(t*2.2, 0, 1)+18*np.clip(t-.42, 0, 1); z = -1+36*t; a = 2.6+t*TAU*1.35; r = np.where(t < .3, 3+9*(.3-t), 3.5-1.6*t); q = np.c_[np.where(t < .3, x, np.interp(z, (-1, 10, 21, 31, 36), (-9, -6, -1.5, 5, 12))+np.cos(a)*r), np.sin(a)*r, z]; b.tube(q, np.linspace(2.5, .8, 8), LIVE, n=44); roots(b, (9, 1, 0), 2.1, g, 5, 7, LIVE); tips = []      # the living one has grown round the dead one
    for w, l in (((1, .3, .3), 13), ((1, -.5, .15), 12), ((.9, 0, .6), 10)): grow(b, q[-1], w, l, .8, g, LIVE, bow=1.1, rise=.05, forks=3, depth=2, spread=.5, flat=.2, tips=tips, min_r=.14)
    fray(b, tips, g, 5, 7, (0x8A5A44, 0xB9805A, 0x5B3B40))
    if wet:
        for p in tips[::3]: clump(b, p[0], 4., g, 3, .42)
        for i in (22, 27, 31, 36): j = min(i*14//44, 14); clump(b, q[j]+[1.5, 0, .5], 3.2, g, 3, .5)
        clump(b, (12, 0, 38), 5.5, g, 6, .45, stream=1.8); blooms(b, [t[0] for t in tips[::3]], g, 40, 2.6, (0xF6D6C6, 0xFFF4E6), .85)


def fist(b, wet, g):
    roots(b, (0, 0, 0), 1.6, g, 6, 6, LIVE); b.ball((0, 0, 1), (2.6, 2.4, 1.6), LIVE, group='heart')
    for k, (n, s) in enumerate(((12, 1.), (9, .74), (6, .5))):
        for a in np.linspace(0, TAU, n+1)[:-1]+k*.3:
            d = v3(np.cos(a), np.sin(a), 0); u = v3(0, 0, 1)
            if not wet: b.ball((0, 0, 5), (3.6, 3.4, 3.4), GREEN[2], group='heart2'); lean = v3(1, 0, 0); p = [d*1.5+u, d*7.4*s+u*2.6, d*8.2*s+u*8*s+u*2, d*4.6*s+u*(13.4*s+1.2), d*1.2*s+u*(12.6*s+1), d*2.6*s+u*(10.6*s+1)]; p = [q+lean*(q[2]*.28) for q in p]; b.tube(p, (.62, .56, .46, .34, .22, .1), ((0xC09A70, 0x8E6B50, 0x4A3843), (0xA98560, 0x7A5A4A, 0x43343F))[int(g.integers(2))], n=16, group=f'rib{k}'); [b.hair([v3(*p[j]), v3(*p[j])-d*1.1+u*.7, v3(*p[j])-d*2.2+u*.4], .34, (0x9A7A55, 0x6B5244)[j % 2]) for j in (2, 3)]
            else:
                l = 15*s+3; p = [d*1.5+u, d*l*.4+u*(3.4+k*2.2), d*l*.8+u*(3+k*2.6), d*l+u*(1.6+k*2.4)]; b.tube(p, (.95, .75, .5, .15), GREEN[k], n=10, group=f'rib{k}'); e = np.cross(u, d)
                for t in np.linspace(.3, .98, 9): c = d*l*t+u*(np.interp(t, (0, .4, .8, 1), (1, 3.4+k*2.2, 3+k*2.6, 1.6+k*2.4))); [b.hair([c, c+e*o*1.7+d*.8+u*.3, c+e*o*3*(1.15-t*.6)+d*1.8-u*.1], .75, BLADE[int(g.integers(4))]) for o in (-1, 1)]
    if wet: blooms(b, [(0, 0, 9)], g, 14, 1.3, (0xF2A65E, 0xF8D28A), 1.3)


def whips(b, wet, g):
    b.ball((-15, 0, 1.6), (4.4, 4, 3), LIVE, group='stump'); roots(b, (-15, 0, 0), 1.8, g, 6, 7, LIVE); ends = []
    for i in range(150):
        y = g.normal()*.42; l = g.uniform(20, 40); h = g.uniform(2, 11); s = v3(-14+g.normal()*1.6, g.normal()*1.8, 2.6); lift = 1.5 if wet else 1.
        p = [s, s+[l*.16, y*l*.18, h*lift], s+[l*.5, y*l*.42, h*1.1*lift+g.normal()], s+[l*(.86 if wet else 1), y*l*.62, h*(.95 if wet else .55)*lift]]; q = [p[0], (p[0]+p[1]*2)/3+[0, 0, .3], p[1], (p[1]+p[2])/2+[0, 0, .3], p[2], (p[2]+p[3])/2+[0, 0, .1], p[3]]; b.hair(q, g.uniform(.3, .62), ((0xB59D67, 0x8D7A54, 0x6B5C4B, 0xD3BD85) if not wet else BLADE)[int(g.integers(4))]); ends.append(p)
    if wet:
        for p in ends[::2]: blooms(b, [p[2]*(1-t)+p[3]*t for t in (0, .3, .6, .9)], g, 4, .35, (0xF4C93F, 0xF9E08A, 0xE5AC34), .95)


# ---- low ones, which close the ground

def gorse(b, wet, g):
    for x0, y0, s in ((-14, 5, .95), (4, -7, 1.2), (14, 11, .8)):
        for i in range(20):                                                                               # bare and grey where the wind comes from, and close in the lee
            y = y0+g.normal()*2.8*s; h = g.uniform(3.5, 9)*s; x = x0+g.uniform(-1.5, 1.5)*s; b.tube([(x0+1*s, y0+(y-y0)*.4, 0), (x-4.4*s, y, h*.4), (x-4.2*s, y, h*.75), (x-1*s, y*1., h)], (.5, .42, .32, .1), DEAD, n=8); twigs(b, (x-4*s, y, h*.75), (.8, 0, .7), g, 3, 3.6*s, SILVER, .24, .35)
        for t in np.linspace(0, 1, 9): c = v3(x0+(2+7.4*t)*s, y0+g.normal()*1.5*s, (3.4+4.6*np.sin(min(t*1.7+.4, 2.7)))*s); clump(b, c-[0, 0, 1.3*s], 2.9*s, g, 3, .8, ((0x9A9358, 0x6D6E48, 0x3E4240), (0xAA9A5C, 0x7B7449, 0x474541)) if not wet else GREEN, stream=.4); twigs(b, c, (1, 0, .55), g, 10, 3.6*s, (0x7C7448, 0x565840, 0xA79A5C) if not wet else BLADE, .26, .4)
        if wet: blooms(b, [(x0+(2+7.4*t)*s, y0+o*s, (4+4.6*np.sin(min(t*1.7+.4, 2.7)))*s) for t in np.linspace(.1, 1, 7) for o in (-2.4, 0, 1.6)], g, int(64*s), 1.3, (0xF4C93F, 0xF9E08A, 0xE5AC34), .8)


def candle(b, wet, g):
    for x, y, h in ((-3, 0, 27), (12, 9, 15)):
        p = [(x, y, 0), (x+.4, y, h*.35), (x+h*.07, y, h*.7), (x+h*.2, y, h)]; b.tube(p, (.8, .62, .5, .4), (0xA58462, 0x7A5C4C, 0x43343E), n=12)
        for t in np.linspace(.42, 1, int(h*1.5)): z = h*t; c = v3(np.interp(t, (0, .35, .7, 1), (x, x+.4, x+h*.07, x+h*.2)), y, z); [b.dab(c+v3(np.cos(a), np.sin(a), 0)*.62, .72, (0x5C4640, 0x8E6D55, 0xB08C66)[int(g.integers(3))], None, .1) for a in g.uniform(0, TAU, 3)]      # full of small empty cups that rattle
        for i, a in enumerate(np.linspace(0, TAU, 12)[:-1]):
            d = v3(np.cos(a), np.sin(a), 0); e = v3(-d[1], d[0], 0); l = h*.26*g.uniform(.8, 1.15); m = np.linspace(0, 1, 6); wide = .30*l*np.sin(np.pi*m**.75); up = (.5+3.2*np.sin(m*2.2)*(1-m*.5) if not wet else .6+1.7*np.sin(m*np.pi*.8)); curl = d*l; mid = [v3(x, y, 0)+curl*q*(.62 if not wet else 1.1)+[0, 0, z] for q, z in zip(m, up)]; c = ((0xB9AE93, 0x8F826E, 0x57505A) if not wet else (0xC3D0A0, 0x94AD78, 0x54745C)); b.sheet(([q+e*o for q, o in zip(mid, wide)], [q-e*o for q, o in zip(mid, wide)]), c, c, group=f'leaf{i % 3}')
    if wet:
        for x, y, h in ((-6, -4, 21), (1, 3, 17), (13, 5, 12)): b.tube([(x+1.4, y, 0), (x+.6, y, h*.5), (x+h*.16, y, h)], (.8, .75, .3), GREEN[1], n=9); blooms(b, [(x+.6+max(t-.5, 0)*h*.3, y-.5, h*t) for t in np.linspace(.4, .97, 12)], g, 46, .55, (0xF6D65A, 0xFBE99C, 0xEDBB3C), 1.)


def over_stone(b, wet, g):
    R = [((-2, 1, 2.5), (11.5, 9, 6.6), (10, 0, -6)), ((8, -4, 1), (8, 6.5, 4), (-20, 0, 6))]
    for i, (c, r, t) in enumerate(R): b.ball(c, r, ROCK, rot=t, group=f'rock{i}')
    col = ((0xA7805E, 0x7B5A4C, 0x44343F), (0x93805A, 0x6C6048, 0x403D42), (0xB59268, 0x8A694F, 0x4D3A40)) if not wet else GREEN
    for _ in range(430):
        d = g.normal(size=3); d /= np.linalg.norm(d); i = int(g.random() < .35); c, r, _ = R[i]
        if d[2] < -.1 or d[0] < -.42+.32*np.sin(d[1]*6)+(0 if wet else .22): continue                    # it comes up out of the lee and stops where the wind takes hold of it
        q = np.array(c)+d*np.array(r)*1.03; w = v3(-1, g.normal()*.5, 0); w -= d*(w@d); b.ball(q, (1.7, 1.25, .5), col[int(g.integers(3))], rot=(g.uniform(0, 180), 0, -38*d[0]), group=f'mat{g.integers(3)}'); g.random() < .4 and b.hair([q, q+w*1.4+d*.2, q+w*2.8+d*.1], .3, 0x5F4640 if not wet else BLADE[1])
    for y in np.linspace(-11, 11, 13): x = 10+6*np.cos(y*.13)+g.normal(); b.ball((x, y, .4), (3.4, 2.2, .9), col[int(g.integers(3))], group=f'mat{g.integers(3)}')
    for y, z in ((-3, 8), (1, 8.8), (5, 7.6)): b.tube([(2, y, z), (-4, y+.6, z+.2), (-9, y+g.normal(), z-2.6)], (.5, .36, .1), LIVE, n=8)      # feelers that look over the edge
    if wet: blooms(b, [(x, y, 2.5+6.4*np.sqrt(max(1-((x+2)/11.5)**2-(y/9)**2, .02))) for x in (-5, -1, 3, 7) for y in (-6, -3, 0, 4)]+[(12, -7, 3), (15, -2, 2)], g, 90, 1.1, (0xE9A3C4, 0xF7D3E2, 0xD67FAE), .75)


def stripes(b, wet, g):
    for i, x0 in enumerate((-24, -10, 4, 18)):
        for y in np.linspace(-15, 15, 15):
            x = x0+2.4*np.sin(y*.21+i*1.3)+g.normal()*.5; s = g.uniform(.85, 1.2)
            twigs(b, (x-2.4, y, .4), (.4, 0, .8), g, 5, 3, (0xB5AAA0, 0x8D8288, 0xD2C8BA), .32, .45)
            b.ball((x+.6, y, 1.2*s), (2.8*s, 1.9, 1.8*s), ((0x8E7466, 0x695251, 0x3D3340), (0x9C7F62, 0x745C4E, 0x43363F))[int(g.integers(2))] if not wet else GREEN[2], rot=(0, 0, -14), group='heather'); blades(b, (x+1, y, 1.4*s), g, 13, 3, (0x86685E, 0xA58468, 0x5F4A50, 0x8F6480) if not wet else (0xB061A4, 0xC981B6, 0x8C4A8E, 0x7C9547), (1.5, 1), .8, .42)
            if wet and g.random() < .8: blades(b, (x+6.5+g.normal()*1.6, y, 0), g, 6, 2., BLADE, (1.4, 1), .5, .36)


def cushions(b, wet, g):
    for x, y, r in ((-15, 3, 6.6), (-3, -7, 5), (0, 6.5, 4.6), (10, -1, 6), (21, 6, 3.8), (20, -8, 4.4), (-20, -9, 3.4), (8, 12, 3.), (-9, 13, 3.4)):
        b.ball((x+r*1.3, y, -.2), (r*1.9, r*.72, r*.26), SAND, flow=(1, 0, 0), group='tail'); c = ((0xB9AE7C, 0x8F8760, 0x55524E), (0xA79C72, 0x7E785A, 0x4B4A4C))[int(g.integers(2))] if not wet else GREEN[int(g.integers(3))]; b.ball((x, y, .2), (r, r*.93, r*.74), c, group=f'cushion{x}')
        for _ in range(int(r*r*4.2)):
            d = g.normal(size=3); d /= np.linalg.norm(d)
            if d[2] < .05: continue
            q = v3(x, y, .2)+d*[r, r*.93, r*.74]; b.dab(q, .62*g.uniform(.7, 1.3), ((0xD2C58C, 0x6F6A52, 0xA0956A) if not wet else (0xD3DA84, 0x5E7D45, 0xA9BC5C))[int(g.integers(3))], d, .1)
            if wet and g.random() < .32: b.dab(q+d*.3, .95, (0xFFF8EA, 0xF0B7C6, 0xFFFFFF)[int(g.integers(3))], d, 0)


def thatch(b, wet, g):
    for _ in range(46):
        x, y = g.uniform(-27, 20), g.uniform(-14, 15)
        for _ in range(15): l = g.uniform(7, 14); q = v3(x+g.normal()*1.4, y+g.normal()*1.2, .3); s = g.normal()*.16; b.hair([q, q+[l*.2, s*l*.3, 2.3], q+[l*.6, s*l*.7, 1.7+g.random()], q+[l, s*l, .4+g.random()*.6]], .42*g.uniform(.7, 1.3), STRAW[int(g.integers(4))])
        b.ball((x, y, .2), (3, 2.2, 1.2), (0xBFA064, 0x957A50, 0x5D4E4A), group='sod')
    if wet:
        for _ in range(70): blades(b, (g.uniform(-26, 27), g.uniform(-14, 15), .5), g, 8, g.uniform(4, 8.5), BLADE, (1.1, .9), .5, .42, 1.15)


def crust(b, wet, g):
    U = (0xE7E0C4, 0xC9C2A4, 0x8C8A80); O = ((0x9A9A84, 0x71745F, 0x44474C), (0x8A8D7E, 0x64695E, 0x3D424A)) if not wet else ((0xA8C49A, 0x739A7C, 0x3C5F5C), (0xC0CF8C, 0x8DA962, 0x4C6C4E), (0x97BBA4, 0x628F82, 0x34585C))
    P = [(x+g.normal()*1.2+(3 if j % 2 else 0), y+g.normal()*.9) for j, y in enumerate(np.linspace(-12, 13, 6)) for x in np.linspace(-23, 21, 8)]
    for i, (x, y) in enumerate(P):
        r = g.uniform(2.2, 3.3); a = np.linspace(0, TAU, 19); w = 1+.13*np.sin(a*5+i)+.07*np.sin(a*9+i*2); c = O[i % len(O)]; row = lambda k, z: [v3(x+np.cos(q)*r*k*f, y+np.sin(q)*r*k*f, z+.12*np.sin(q*7+i)*z) for q, f in zip(a, w)]
        if wet: R = [row(.02, .5+.05*(i % 5)), row(.75, .55+.05*(i % 5)), row(1.45, .25+.05*(i % 5))]
        else: R = [row(.02, .15), row(.62, .3), row(.86, 1.3), row(.74, 2.3), row(.5, 2.4)]
        for k in range(len(R)-1): b.sheet((R[k], R[k+1]), U if wet or k == 0 else U, c if wet or k == 0 else c, group=f'lobe{i % 4}')
        if wet and i % 2: blooms(b, [(x, y, 1.)], g, 3, 1.3, (0xE5823F, 0xF2B05E), .7)
        if wet and i % 3 == 0: blades(b, (x+3, y, .2), g, 6, 2.6, BLADE, (.5, .4), .5, .3)


WHO = [  # what, name, what the wind has done, what is still alive, what comes back, why I would keep it, where Taper stands and looks
    (lying, 'Lies down', 'fell over long ago and grew on along the ground', 'alive: its belly, where it touches the earth', 'wakes from below, the raised trunk stays silver', 'One walks beside it for ten steps, and it is one tree', (6, -25, 40)),
    (flag, 'Flag', 'every bough on the wind side is gone', 'alive: one strip of bark in the lee', 'wakes in thin plates, never up at the top', None, (-15, -5, 40)),
    (ramp, 'Ramp', 'a thicket of thorns, cut off by the wind like a roof', 'alive: the high end, and there one can hide', 'white flowers first, the leaves come after', None, (32, -7, -20)),
    (double, 'The stone again', 'lives behind a stone and has exactly its outline', 'alive: all that the stone hides', 'a green stone, and one twig that dares to look over', 'One reads the wind from it without a word', (31, -10, -20)),
    (root_only, 'Only the root', 'dead for a hundred years, and still standing', 'alive: the swelling at its foot', 'a wreath of young rods, the old one never wakes', None, (-18, -9, 40)),
    (ring, 'Ring', 'grew outwards, and its middle died', 'alive: the rim, open where there is no wind', 'the rim closes up, grass and flowers in the middle', None, (26, -4, -40)),
    (dune, 'Up to its neck', 'has caught so much sand that only its tips look out', 'alive: whatever is below the sand', 'the wet sand holds, and is a hill with flowers', None, (4, -27, 30)),
    (went_on, 'Went on', 'blown over, its root stands up like a wall', 'alive: the upper side of the trunk', 'its boughs are a row of trees, the highest behind the wall', None, (6, -24, 20)),
    (two, 'Two', 'one died in the wind, the other holds on to it', 'alive: the one in the lee', 'it covers both of them with leaves', 'Whoever has died still gives shelter, like Gran', (26, -12, -30)),
    (gorse, 'Shoulder', 'up to her hip, grey and bare towards the wind', 'alive: the thick side in the lee', 'yellow in the lee, and the bare side stays bare', None, (30, -15, -20)),
    (candle, 'Candle', 'one dry stalk, full of small cups that rattle', 'alive: the leaves at its foot', 'new ones flower beside it, the old one stays', None, (22, -8, -30)),
    (over_stone, 'Over the stone', 'climbs a stone from behind, and stops where the wind begins', 'alive: the lower side', 'thick and pink, up to the same line', None, (27, -10, -30)),
    (fist, 'Fist', 'has shut itself up round its last green', 'alive: the inside', 'opens like a hand, within one rain', 'One sees it wake, and wants to run to the next one', (22, -8, -30)),
    (whips, 'Hair', 'all of it streams one way, and it hisses', 'alive: the stump', 'rises a little, flowers from the middle to the tips', 'The wind itself, for somebody who has no sound', (-4, -20, 40)),
    (stripes, 'Heather in waves', 'each wave dies in front and grows on behind', 'alive: the side without wind', 'violet waves, with grass in the furrows', None, (30, -10, -30)),
    (cushions, 'Cushions', 'as hard as a stone, each with its tail of sand', 'alive: the skin', 'little stars all over', None, (3, -14, 30)),
    (thatch, 'Thatch', 'old grass, combed flat, one year on top of the other', 'alive: below it', 'green stands up through the straw', None, (24, -14, -30)),
    (crust, 'Rolled up', 'thin skins that curl up when it is dry', 'alive: all of it, asleep', 'lie down flat and close the ground', 'They crackle under her boots. Wet, she is silent', (22, -14, -30)),
]
PAGES = (('Trees where one wind has blown for a hundred years', range(0, 9)), ('What closes the ground below them', range(9, 18)))
TONE = 0xEADFC6


def picture(what):
    i, m = what; f, *_, T = WHO[i]; low = i >= 14; b = Bodies(); b.deep = 1.6; g = np.random.default_rng(300+i); f(b, m == 'wet', g); big = m == 'side'
    W, H, pitch, k0 = (600, 620, 13 if not low else 22, 17) if big else (980, 640, 56, 15.5 if low else 14); c, n = np.cos(np.radians(pitch)), np.sin(np.radians(pitch)); d = b if m != 'wet' else Bodies()
    if m == 'wet': f(d, False, np.random.default_rng(300+i))                                    # the same place as when it was dry
    if not big: taper(b, T[0], T[1], looks=T[2]); d is not b and taper(d, T[0], T[1], looks=T[2])
    P = np.array([(p[0]+s*r, -(p[1]*n+p[2]*c)+s*r) for p, _, r, *_ in d.balls for s in (-1, 1)]+[(p[0], -(p[1]*n+p[2]*c)) for o in d.limbs for p in o[:2]]+[(p[0], -(p[1]*n+p[2]*c)) for h in d.hairs for p in h[0]]+[(p[0], -(p[1]*n+p[2]*c)) for o in d.sheets for p in o[:3]])
    lo, hi = P.min(0), P.max(0); k = min((W-70)/(hi[0]-lo[0]), (H-100)/(hi[1]-lo[1]), k0); at = (.5-(lo[0]+hi[0])/2*k/W, (.5 if not big else .53)-(lo[1]+hi[1])/2*k/H)
    if low and big: k = 15.; at = (.5, .60)
    p = Paper(W, H, TONE, 40+i); v = Seen(b, (W, H), k, at, pitch, far=60 if not big else 34, near=60, light=(-.55, -.42, .72)); wet = m == 'wet'
    s = hand.shorn(v, hand.grass(v, p.rng, (90 if big else 150) if not low else 40, tall=4.2, near=30, far=34, wide=40, where=lambda x, y: .95 if np.sin(x*.13+y*.17+i) > -.1 else .2))
    hand.gouache(p, v, stalks=s, sky=0xB9C6C4 if big else None, blades=(0xB99A4E, 0xD9BE74, 0x8F7A46) if not wet else (0x8FA64C, 0xB4C065, 0x6E8A45), ground=(0xCDB077, 0xB8935A, 0xE0C891) if not wet else (0xA9AE68, 0x8A8F56, 0xC6C184))
    r = np.clip(p.im/p.bare, 0, 1.16); yy, xx = np.mgrid[0:H, 0:W]; q = np.clip(np.minimum.reduce([xx, yy, W-1-xx, H-1-yy])/40, 0, 1); r = 1+(r-1)*(q*q*(3-2*q))[..., None]
    return r if big else np.asarray(Image.fromarray((r*200).astype(np.uint8)).resize((W//2, H//2), Image.LANCZOS)).astype(np.float32)/200


if __name__ == '__main__':
    pick = [int(a)-1 for a in sys.argv[2:]] or list(range(len(WHO))); todo = [(i, m) for i in pick for m in ('side', 'dry', 'wet')]
    with cf.ProcessPoolExecutor(2) as ex: r = dict(zip(todo, ex.map(picture, todo)))
    from sheet import page
    for (title, who), end in zip(PAGES, ('trees', 'ground')):
        cells = [(i+1, WHO[i][1:6], [r[i, m] for m in ('side', 'dry', 'wet')]) for i in who if i in pick]
        if cells: page(f'{sys.argv[1]}-{end}.png', title, 'Dry from the ground, dry as the game sees it, and below that after the water. The wind comes from the left.', cells, min(3, len(cells)), TONE, 1150, '')
