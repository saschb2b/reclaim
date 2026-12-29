"""python tools/paint/three_hands.py OUT.png: the same tree in the wind with Taper beside it, in all three hands. Takes about ten seconds."""
import concurrent.futures as cf
import sys

import numpy as np

import hand
from brush import Paper
from people import BRIM, LINING, taper
from shape import Bodies, Seen
from sheet import sheet
from trees import grow

BARK, LEAF = 0x8C7C70, 0x71793F


def scene(seed=4):
    rng = np.random.default_rng(seed); b = Bodies(); tips = []
    grow(b, (-14, 6, 0), (.15, 0, 1), 30, 3.6, rng, BARK, bow=1., rise=.35, forks=3, depth=4, spread=.75, tips=tips)
    for a in np.linspace(0, 6.28, 6)[:-1]: b.tube([(-14, 6, 3), (-14+np.cos(a)*4, 6+np.sin(a)*4, .9), (-14+np.cos(a)*9, 6+np.sin(a)*8, -.5)], (2.2, 1.3, .4), BARK, n=5)
    p = np.array([t[0] for t in tips]); p = p[np.argsort(p[:, 0])][int(len(p)*.22):]; rng.shuffle(p); lo, long = p[:, 0].min(), np.ptp(p[:, 0])
    for c in p[:46]: q = np.clip((c[0]-lo)/long, 0, 1); b.ball(c+[1.5, 0, .5], (rng.uniform(3.4, 5)+3*q, rng.uniform(2.6, 4)+1.6*q, rng.uniform(1.3, 2)+.9*q), LEAF, rot=(rng.uniform(-14, 14), 0, rng.uniform(-12, 2)), flow=(1, 0, .12), group='leaf')
    taper(b, 27, -15, looks=-38, arm='hat'); return b


def one(what):
    name, tone, pitch, height, at = what; p = Paper(900, height, tone, 3); v = Seen(scene(), (900, height), 10, at, pitch, far=46, near=34)
    g = hand.grass(v, p.rng, 170, where=lambda x, y: .95 if np.sin(x*.09+y*.13) > -.1 else .12, near=34, far=40, wide=62)
    if name == 'chalk': hand.chalk(p, v, g[::2], loud=(LINING, BRIM))
    elif name == 'gouache': hand.gouache(p, v, stalks=g, sky=0xBFCBC6 if pitch < 30 else None)
    else: hand.ink(p, v, stalks=g)
    return p.im


if __name__ == '__main__':
    todo = [(n, c, *o) for o in ((14, 720, (.36, .86)), (56, 760, (.34, .62))) for n, c in (('ink', 0xEFE4CC), ('gouache', 0xE9DDC2), ('chalk', 0xA38F78))]
    with cf.ProcessPoolExecutor(6) as ex: r = list(ex.map(one, todo))
    say = (('Ink and thin colour', 'A line that comes and goes. Good for faces, small things and maps.'), ('Thick colour', 'No line, only light and dark. Good for trees, ground and whole lands.'), ('Chalk', 'Black, white and one colour. Good for outlines and for how somebody attacks.'))
    sheet(sys.argv[1], 'The same tree in three hands', 'A tree in the wind, and Taper holds on to her hat. Above from the ground, below as the game sees it.', [(np.vstack([r[i], r[i+3]]), *say[i]) for i in range(3)], 3)
