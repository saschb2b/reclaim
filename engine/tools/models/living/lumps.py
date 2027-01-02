"""The other two small ones as they lie on the dry lake, before anybody has given them water: python lumps.py FOLDER [SHEET.png]
FOLDER gets tussock-dry.glb and sip-dry.glb with their pictures, and small-dry.glb, the chick under its crust. SHEET.png has all three from the game's camera, in colour and in black.
game/models/living has them, and the scene in which one of the three gets the last sip shows them. Tussock learns from a badger cub and Last sip from a beaver kit (docs/research/choosing-a-companion.md)."""
import pathlib
import sys

import numpy as np

import chick
import clay
from rig import RUN, STEPS, UP, Rig, ball, bent, limb, pictures, skin, together, turn, unit, vec, write

SMALL = .88      # as large as they are beside the chick
BURNT = .56      # Dry clay at night is as dark as the lake around it, or they would shine like chalk.
SHADES = 32
MOVES = ('lies', 'stands', 'grazes', 'sleeps', 'lifts', 'walks')   # Whatever the game asks for, it lies there.


def cut(shape, out_of_it, k):
    """What is left of it, with a soft edge."""
    def far(p):
        a, b = shape(p), -out_of_it(p)
        h = np.maximum(k - np.abs(a - b), 0) / k
        return np.maximum(a, b) + h * h * k / 4
    return far


class Lump(Rig):
    """Pieces of dry earth, each with an ink of its own, and blades of dry grass. `clay`: the colours that its earth has from dark to pale, in SHADES steps. `run`: those that a blade goes through from its root to its tip."""

    def __init__(self, name, inks, clay, run, seed=5):
        super().__init__(name)
        self.first = len(inks)
        inks = dict(inks, **{f'shade{i}': colour for i, colour in enumerate(chick.on_run(clay, np.linspace(0, 1, SHADES)))})
        self.names, self.inks, self.run, self.dice = list(inks), list(inks.values()), run, np.random.default_rng(seed)
        self.picture = (len(inks), True)
        self.parts, self.small = [], SMALL
        self.bone('root', None, (0, .5, 0))
        for move in MOVES:
            self.move(move, 1, (lambda u: self.pose((0, 0, 0)), 1), loop=True)

    def shade(self, part):
        """The ink of earth that is so pale, from 0 to 1"""
        return self.first + np.round(np.clip(part, 0, 1) * (SHADES - 1)).astype(int)

    def piece(self, shape, ink, low, high, fine, seen=None, bone=0):
        """`ink`: its name, or what says for each place which one it has. `seen`: nobody sees what of it looks away from there."""
        p, q, n = skin(shape, low, high, fine)
        if seen is not None:
            q = q[~(n @ seen < -.25)[q].all(axis=1)]
            used, q = np.unique(q, return_inverse=True)
            p, n, q = p[used], n[used], q.reshape(-1, 4)
        self.parts.append((p, q, n, ink(p, n) if callable(ink) else np.full(len(p), self.names.index(ink)), bone))

    def line(self, points, thick, ink, fine=.10, lies_on=None, above=.0):
        """A crack, a shut eye or a toe, along these places. `lies_on`: the surface to which they are drawn."""
        points = np.array(points, float)
        if lies_on is not None:                 # A straight piece would dive into what is round.
            many = np.linspace(0, len(points) - 1, 4 * len(points) - 3)
            points = np.column_stack([np.interp(many, np.arange(len(points)), points[:, k]) for k in range(3)])
            points = on(lies_on, points, above)
        ends = np.linspace(thick, thick * .5, len(points))
        self.piece(together([limb(a, b, t, u) for a, b, t, u in zip(points, points[1:], ends, ends[1:])], .03), ink, points.min(axis=0) - .3, points.max(axis=0) + .3, fine)

    def crack(self, points, shape, wide=.06, ends=.10, each=.17, up=None):
        """A thin gap in dry clay: dark below, with a broken edge that has the colour of the clay around it. It gets thinner to its end and is nowhere straight. `up`: these places lie on the surface already, and it faces that way."""
        flat = up is not None
        points, dice = np.array(points, float), self.dice
        long = np.append(0, np.cumsum(np.linalg.norm(np.diff(points, axis=0), axis=1)))
        many = np.linspace(0, long[-1], max(4, int(long[-1] / each)))
        p = np.column_stack([np.interp(many, long, points[:, k]) for k in range(3)])
        p = p if flat else on(shape, p, 0)
        up = np.broadcast_to(up, p.shape) if flat else surface_way(shape, p)
        along = np.gradient(p, axis=0)
        side = np.cross(up, along)
        side /= np.maximum(np.linalg.norm(side, axis=1, keepdims=True), 1e-6)
        n = len(p)
        p = p + side * dice.normal(0, .055, (n, 1))
        p = p if flat else on(shape, p, 0)
        thin = np.interp(np.linspace(0, 1, n), (0, .3, 1), (.8, 1, .25))
        for above, much, tone, uneven in ((.045, 1.7, .36, .5), (.065, 1, ends, .35)):
            left, right = (wide * much * thin * np.exp(dice.normal(0, uneven, n)) for _ in range(2))
            corner = np.stack([p + up * above - side * left[:, None], p + up * above + side * right[:, None]], axis=1).reshape(-1, 3)
            first = 2 * np.arange(n - 1)[:, None]
            self.parts.append((corner, first + (0, 1, 3, 2), np.repeat(up, 2, axis=0), np.repeat(self.shade(tone + dice.normal(0, .03, n)), 2), 0))

    def blades(self, shape, at, way, long, wide, lifts, root, tip, falls=.0, pieces=3):
        """Each goes `way` and lies on that surface, which it leaves by `lifts` at its tip. `root` and `tip` are places on the run."""
        n, rows, p = len(at), [], at.copy()
        aside = None
        for k in range(pieces + 1):
            part = k / pieces
            up = surface_way(shape, p)
            flat = way - up * (way * up).sum(axis=1, keepdims=True)
            flat /= np.maximum(np.linalg.norm(flat, axis=1, keepdims=True), 1e-6)
            aside = np.cross(up, flat) if aside is None else aside
            middle = p + up * (lifts * part ** 1.5)[:, None] - UP * np.broadcast_to(falls * part ** 3, n)[:, None]
            if k == 0:
                light = up
            w = (wide * (1 - .85 * part))[:, None]
            rows += [middle - aside * w, middle + aside * w]
            p = on(shape, p + flat * (long / pieces)[:, None], .03)
        lit = light + .5 * UP + self.dice.normal(0, .08, (n, 3))
        lit /= np.linalg.norm(lit, axis=1, keepdims=True)
        corner = np.stack(rows, axis=1).reshape(-1, 3)
        corner[:, 1] = np.maximum(corner[:, 1], .05)
        count = 2 * (pieces + 1)
        first = np.arange(n)[:, None] * count
        quads = np.vstack([first + (2 * k, 2 * k + 1, 2 * k + 3, 2 * k + 2) for k in range(pieces)])
        tone = np.stack([root + (tip - root) * (k // 2 / pieces) ** .7 for k in range(count)], axis=1)
        self.parts.append((corner, quads, np.repeat(lit, count, axis=0), RUN + np.round(np.clip(tone, 0, 1) * (STEPS - 1)).astype(int).reshape(-1), 0))

    def body(self):
        places, quads, normal, hangs, ink, count = [], [], [], [], [], 0
        for p, q, n, i, bone in self.parts:
            places.append(p), quads.append(q + count), normal.append(n), ink.append(i), hangs.append(np.eye(len(self.bones))[np.full(len(p), bone)])
            count += len(p)
        return self.small * np.concatenate(places), np.concatenate(quads), np.concatenate(normal), np.concatenate(hangs), np.concatenate(ink)

    def put(self, folder, name):
        for what, picture in zip(('colour', 'shape'), pictures(self.inks, self.run)):
            clay.png(folder / f'{name}-{what}.png', picture)
        write(self, folder / f'{name}.glb', name)

    def palette(self):
        return np.array(self.inks + chick.on_run(self.run, np.linspace(0, 1, STEPS)), float)

    def seen_ink(self):
        ink = self.body()[4]
        return np.where(ink < RUN, ink, ink - RUN + len(self.inks))


def surface_way(shape, p, h=.05):
    out = np.stack([shape(p + step) - shape(p - step) for step in np.eye(3) * h], axis=1)
    return out / np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-9)


def on(shape, p, above=0.):
    for _ in range(3):
        p = p - surface_way(shape, p) * (shape(p) - above)[:, None]
    return p


def scales(tail, at, dice, way=(0, 0, -1), tones_=(.0, .08, .22, .08)):
    """The flat tail of a beaver has scales like a fish, and each lies over the next one. `at`: places above it. They come down onto it, and only those stay that lie on it as a whole. `way`: to its end"""
    back = unit(vec(*way))
    side = np.cross(UP, back)
    for _ in range(25):
        at[:, 1] = np.clip(at[:, 1] - tail(at), -.5, 2)
    stays = np.abs(tail(at)) < .05
    for o in (side * .34, -side * .34, back * .5):
        stays &= tail(at + o - UP * .1) < -.02
    at = at[stays]
    up = surface_way(tail, at)
    at, up = at[up[:, 1] > .75], up[up[:, 1] > .75]
    n = len(at)
    corner = np.stack([at - back * .10 + UP * .01, at + side * .25 + back * .16 + UP * .03, at + back * .44 + UP * .10, at - side * .25 + back * .16 + UP * .03], axis=1).reshape(-1, 3)
    colour = np.clip(np.array(tones_) + dice.normal(0, .025, (n, 1)), 0, 1)
    return corner, np.arange(4 * n).reshape(n, 4), np.repeat(up, 4, axis=0), RUN + np.round(colour * (STEPS - 1)).astype(int).reshape(-1), at


def tones(p, seed, waves=(1.5, 3.5)):
    """Uneven earth: around 0, from about -1 to 1."""
    dice = np.random.default_rng(seed)
    wave = dice.normal(0, 1, (16, 3))
    wave *= dice.uniform(*waves, 16)[:, None] / np.linalg.norm(wave, axis=1, keepdims=True)
    return np.cos(p @ wave.T + dice.uniform(0, 2 * np.pi, 16)).sum(axis=1) / 8 ** .5


def rough(shape, seed, much=.07):
    """Dry earth is no dough: it has dents and crumbling edges."""
    return lambda p: shape(p) + much * tones(p, seed, (3, 6)) * .6 + much * .5 * tones(p, seed + 1, (9, 13)) * .6


def burnt(*colours):
    return [tuple(int(round(BURNT * c)) for c in colour) for colour in colours]


def step(a, b, x):
    x = np.clip((x - a) / (b - a), 0, 1)
    return x * x * (3 - 2 * x)


# --- Tussock: a badger cub out of dry ground and straw, stretched out on its belly ------------------------------------------

def tussock():
    dark, earth, line = burnt((62, 51, 41), (150, 135, 113), (222, 210, 182))
    straw = ((0, (36, 29, 22)), (.25, (70, 56, 33)), (.5, (118, 98, 52)), (.75, (150, 130, 78)), (1, (168, 153, 108)))
    r = Lump('tussock-dry', dict(zip(('shut', 'nose', 'claw', 'line'), (*burnt((36, 29, 26), (62, 50, 46), (165, 150, 126)), line))),
             ((0, dark), (1, earth)), straw)
    spine = [vec(.25, 1.28, -3.1), vec(-.15, 1.42, -1.5), vec(-.2, 1.28, .2), vec(.05, 1.10, 1.5)]
    thick = (1.42, 1.62, 1.45, 1.10)
    head, snout = vec(.35, 1.16, 2.70), vec(.66, .58, 3.95)
    trunk = together([limb(a, b, t, u) for a, b, t, u in zip(spine, spine[1:], thick, thick[1:])], .6)
    skull = together([limb(spine[-1], head, 1.0, 1.05), ball(head, (1.48, 1.14, 1.26)), limb(head + (.08, -.22, .5), snout, .84, .48)], .35)
    ears = [ball(head + o, (.56, .58, .28)) for o in ((1.36, .78, -.40), (-1.18, .86, -.22))]
    legs = [limb((1.15, .75, .9), (1.75, .32, 2.5), .55, .34), limb((-1.05, .75, 1.1), (-.85, .32, 2.9), .55, .34),            # before it, beside its chin
            limb((1.1, .8, -2.7), (2.05, .34, -2.0), .70, .40), limb((-1.0, .8, -2.9), (-1.75, .34, -3.4), .70, .38)]
    tail = limb(spine[0] + (.1, -.2, -1.0), (1.05, .45, -5.3), .55, .20)
    whole = rough(together([trunk, skull, *ears, *legs, tail], .25), 20)

    def ink(p, n):
        return r.shade(.55 + .20 * tones(p, 4) + .22 * n[:, 1] - .25 * step(.7, .2, p[:, 1]))
    r.piece(whole, ink, (-3.2, 0, -6), (3.2, 3.6, 5.2), .25, UP * .8)
    # One pale line goes from its nose over its head, and by that one sees from above where it looks. It lies on it like a seam of other clay.
    stripe = [snout + (-.02, .5, -.25), (snout + head) / 2 + (0, 1.0, 0), head + (0, 1.4, 0), (head + spine[-1]) / 2 + (0, 1.3, -.1), spine[-1] + (-.05, 1.4, -.1)]
    many = np.linspace(0, 4, 13)
    stripe = on(whole, np.column_stack([np.interp(many, range(5), [q[k] for q in stripe]) for k in range(3)]), -.17)
    wide = np.interp(many, (0, 1, 2.5, 4), (.20, .27, .38, .26))
    r.piece(together([limb(a, b, t, u) for a, b, t, u in zip(stripe, stripe[1:], wide, wide[1:])], .08), 'line', stripe.min(axis=0) - .5, stripe.max(axis=0) + .5, .14, UP)
    r.piece(ball(snout + (.05, .06, .24), (.24, .20, .20)), 'nose', snout - .5, snout + .7, .11)
    forward = unit((snout - head) * (1, 0, 1))
    left = np.cross(UP, forward)
    for d in (1, -1):
        way = [head + forward * (.55 + .32 * k) + left * d * (.98 - .05 * k) + UP * (.36 - .20 * abs(k - 1) ** 1.5) for k in (0, .5, 1, 1.5, 2)]
        r.line(way, .10, 'shut', .09, skull, .02)
    for toe, way in (((1.75, .32, 2.5), (.12, 0, 1)), ((-.85, .32, 2.9), (.05, 0, 1)), ((2.05, .34, -2.0), (.3, 0, 1)), ((-1.75, .34, -3.4), (-.4, 0, .9))):
        toe, way = vec(*toe), unit(vec(*way))
        side = np.cross(UP, way)
        for k in (-1, 0, 1):
            a = toe + side * .22 * k + way * .22
            r.line([a, a + way * .28 - (0, .06, 0), a + way * .50 - (0, .16, 0)], .13, 'claw', .10)
    # Cracks where it has dried out
    for points in ([(-.45, 2, 1.9), (-.85, 2, 2.3), (-.9, 1.6, 2.9), (-1.2, 1.1, 3.1)], [(1.2, 1.6, 1.5), (1.4, 1.2, 1.9), (1.5, .8, 1.7)], [(1.3, 1.5, -2.8), (1.9, 1.0, -2.6), (2.0, .6, -2.2)], [(1.3, .7, 1.5), (1.9, .7, 2.0)]):
        r.crack(points, whole)

    # The grass on its back. It has grown in tufts, parts along its spine, and the wind has laid it over to one side and backwards. Its ends hang to the ground.
    dice, tufts, ridge, each = r.dice, 84, 16, 9
    def on_back(part, around):
        along = np.column_stack([np.interp(part, np.linspace(0, 1, 4), [q[k] for q in spine]) for k in range(3)])
        radius = np.interp(part, np.linspace(0, 1, 4), thick)
        return on(trunk, along + np.column_stack([np.sin(around) * radius, np.cos(around) * radius, np.zeros(len(part))]), -.02)
    part, around = (np.arange(tufts) + dice.random(tufts)) / tufts, dice.uniform(-1.25, 1.35, tufts)
    part, around, tufts = np.append(part, np.linspace(0, 1, ridge)), np.append(around, dice.normal(0, .12, ridge)), tufts + ridge      # Its parting is not bald.
    way = np.column_stack([np.sin(around) * 1.5 + .25, np.full(tufts, -.3), np.full(tufts, -.8)]) + dice.normal(0, .32, (tufts, 3))
    tone, size = dice.normal(0, .13, tufts), .7 + .6 * dice.random(tufts)
    n = tufts * each
    part, around, way, tone, size = (np.repeat(v, each, axis=0) for v in (part, around, way, tone, size))
    at = on_back(np.clip(part + dice.normal(0, .028, n), 0, 1), around + dice.normal(0, .16, n))
    r.blades(trunk, at, way + dice.normal(0, .20, (n, 3)), size * (1.3 + 1.3 * dice.random(n)), .070 + .045 * dice.random(n), .14 + .36 * dice.random(n) ** 2, .06 + tone * .3, .58 + tone + .25 * dice.random(n), .35)
    # A few still stand, and hang over like a broken reed. They break its outline, so that it is no stone.
    n = 13
    r.blades(trunk, on_back(dice.uniform(.05, .8, n), dice.normal(0, .3, n)), np.column_stack([dice.normal(.6, .4, n), np.full(n, .2), np.full(n, -.8)]), 1.9 + .9 * dice.random(n), np.full(n, .065), 2.2 + .8 * dice.random(n), np.full(n, .25), np.full(n, .85), 1.7 + .6 * dice.random(n), pieces=5)
    # and a tuft at the end of its tail
    n = 60
    at = vec(1.0, .45, -5.1) + dice.normal(0, .16, (n, 3))
    r.blades(tail, at, np.column_stack([dice.normal(.35, .25, n), np.zeros(n), np.full(n, -1.)]), .9 + .9 * dice.random(n), np.full(n, .075), .1 + .3 * dice.random(n), np.full(n, .2), .6 + .3 * dice.random(n), .2)
    return r


# --- Last sip: a beaver kit out of the clay of the lake, which has sunk down around its bowl --------------------------------

def sip():
    mud, deep, wet, earth, sun = burnt((27, 21, 18), (74, 61, 51), (108, 92, 77), (158, 141, 120), (246, 230, 200))
    r = Lump('sip-dry', dict(zip(('shut', 'tooth'), burnt((30, 24, 22), (164, 128, 78)))), ((0, mud), (.12, deep), (.32, wet), (.62, earth), (1, sun)), ((0, mud), (.6, deep), (1, wet)))
    belly = ball((0, 1.10, .40), (3.35, 1.32, 2.85))
    hollow = ball((0, 2.75, .85), (2.40, 2.00, 2.00))
    round_ = np.linspace(0, 2 * np.pi, 19)
    rim = [vec(2.55 * np.sin(w) * (1 + .05 * np.sin(3 * w)), 1.92 + .11 * np.sin(2 * w + 1) + .10 * np.cos(w) + .07 * np.sin(5 * w), .78 + 2.18 * np.cos(w) * (1 + .05 * np.cos(2 * w + 1))) for w in round_]
    # It has sunk over its bowl to one side, and its chin lies on its hands.
    head, sinks = vec(.40, 2.46, -1.15), bent(10, 10, 17)
    of_head = lambda *p: head + sinks @ vec(*p)
    shape_ = together([ball((0, 0, 0), (1.62, 1.12, 1.25)), ball((0, -.28, 1.00), (1.00, .60, .66)), *[ball((d * .85, -.35, .55), (.72, .58, .68)) for d in (1, -1)]], .35)      # broad, with full cheeks
    skull = lambda p: shape_((p - head) @ sinks)
    neck = limb((0, 1.3, -2.1), head + (-.1, -.3, -.3), 1.0, .8)
    ears = [ball(of_head(d * 1.22, .92, -.25), (.42, .42, .26)) for d in (1, -1)]
    feet = [together([ball((d * 1.85, .42, 2.60), (.80, .40, .70)), *[limb((d * 1.85 + x, .38, 2.8), (d * 1.85 + 1.5 * x + .15 * d, .22, 3.45), .26, .17) for x in (-.42, 0, .42)]], .30) for d in (1, -1)]            # webbed
    lies = turn(UP, 24)                      # its tail: broad, flat and dark, on the ground behind it
    end = vec(-1.75, .32, -5.1)
    flap = ball((0, 0, 0), (1.95, .28, 2.35))
    tail = together([lambda p: flap((p - end) @ lies), limb((-.2, 1.0, -2.2), (-.95, .48, -3.5), .78, .50)], .45)
    vessel = cut(together([belly, *[limb(a, b, .36, .36) for a, b in zip(rim, rim[1:])]], .35), hollow, .18)
    whole = rough(together([vessel, skull, neck, *ears, *feet, tail], .22), 30, .08)

    def ink(p, n):
        """Dark and deep inside, pale where the sun has burnt its rim"""
        inside = step(.22, .04, hollow(p)) * step(2.15, 1.85, p[:, 1])
        bottom = np.clip(.02 + .22 * (p[:, 1] - .85) + .03 * tones(p, 8), 0, .3)
        tone = np.clip(.56 + .07 * tones(p, 6) + .09 * n[:, 1] - .16 * step(.8, .1, p[:, 1]), .3, 1)
        tone = tone + (.05 + .03 * tones(p, 6) - tone) * step(.25, .05, tail(p)) * step(-2.4, -3.3, p[:, 2])
        return r.shade(tone + (bottom - tone) * inside)
    r.piece(whole, ink, (-5.4, 0, -8.2), (4.2, 4.2, 4.4), .27, UP * .8)
    # Its two hands lie over the dent in which there is nothing any more.
    for d in (1, -1):
        shoulder, elbow, wrist, palm = vec(1.75 * d, 1.75, -1.10), vec(2.38 * d, 2.02, .05), vec(1.80 * d, 2.24, .86), vec(1.26 * d, 2.14, 1.06 + .12 * d)
        arm = [limb(shoulder, elbow, .58, .50), limb(elbow, wrist, .50, .36), ball(palm, (.54, .28, .50))]
        for k, z in enumerate((-.42, -.15, .14, .42)):
            knuckle = palm + (-.30 * d, .04, z)
            bent_ = knuckle + (-.36 * d, .02, z * .35)
            arm.append(limb(knuckle, bent_, .155, .14)), arm.append(limb(bent_, bent_ + (-.26 * d, -.26, z * .12), .14, .095))
        shape = rough(together(arm, .09), 40, .045)
        r.piece(shape, lambda p, n: r.shade(.74 + .20 * n[:, 1] + .04 * tones(p, 9)), np.minimum(palm, elbow) - 1.45, np.maximum(palm, elbow) + 1.3, .135, UP)
        eye = [of_head(d * (.58 + .22 * k), .30 + .10 * (k - 1) ** 2, .98 - .14 * k) for k in (0, .5, 1, 1.5, 2)]
        r.line(eye, .10, 'shut', .09, skull, .02)
    nose = of_head(0, .02, 1.46)
    r.piece(ball(nose, (.34, .20, .20)), 'shut', nose - .5, nose + .5, .10)
    # The clay has cracked, most of all at the bottom of the bowl.
    bottom = lambda x, z: (x, 1.3, z)
    for points in ([bottom(0, .9), bottom(.35, 1.5), bottom(.9, 2.0)], [bottom(0, .9), bottom(-.6, 1.3), bottom(-1.2, 1.5)], [bottom(0, .9), bottom(.1, .2), bottom(-.3, -.5)], [bottom(.1, .3), bottom(.8, .0), bottom(1.3, -.1)]):
        r.crack(points, vessel, .075, .0)
    for points in ([(.5, 2.5, 2.5), (.9, 1.9, 2.9), (.6, 1.3, 3.0), (.8, .8, 2.9)], [(-.8, 2.5, 2.4), (-1.0, 1.8, 2.8), (-.5, 1.4, 3.0)], [(-2.4, 2.4, 1.2), (-3.0, 1.8, 1.4), (-3.0, 1.1, .8)], [(2.3, 2.4, 1.6), (2.9, 1.7, 1.5), (3.1, 1.2, .9)],
                   [(.1, 4, -1.0), (-.3, 3.6, -1.6), (.0, 3.0, -2.1), (-.5, 2.4, -2.4)], [(1.3, 3.6, -1.1), (1.8, 3.1, -1.6)]):
        r.crack(points, whole)
    at = np.array([(x + (.24 if k % 2 else 0), 2, z) for k, z in enumerate(np.arange(2.2, -2.4, -.36)) for x in np.arange(-1.92, 1.93, .48)])
    corner, quads, lit, colour, _ = scales(rough(tail, 30, .08), end + at @ lies.T, r.dice, lies @ (0, 0, -1), (.0, .15, .55, .15))
    r.parts.append((corner, quads, lit, colour, 0))
    for d in (1, -1):
        tooth = of_head(.13 * d, -.62, 1.50)
        r.piece(ball(tooth, (.11, .24, .08)), 'tooth', tooth - .4, tooth + .4, .07)
    return r


# --- The chick under its crust ----------------------------------------------------------------------------------------------------

def floor(of, x, z):
    """The ground of the hollow on the chick's head, at this place from its middle"""
    far = np.hypot(x, z)
    return of.in_dent(x * of.round[0], of.round[1] * (1 - far ** 2) ** .5 - chick.DEEP * (1 - min(far / chick.rim_at(np.arctan2(x, z)), 1) ** 6) + .02, z * of.round[2])


def dry():
    """The chick as it lies there (chick.py), and dry earth around it in plates with cracks between them. Its hollow is open, or no sip could get in, and where a piece is missing one sees its down.
    Three bones, for the earth comes off in three pieces: the left half, the right one, and what is behind. Both are one body, because the game draws one figure after the other and never one inside of another."""
    of = chick.made()
    lies = next(m['poses'] for m in of.moves if m['name'] == 'lies')[0]
    joint, world = lies[3] / chick.SMALL, lies[4]
    rest = np.array([of.at[name] for name in of.bones]) / chick.SMALL
    lumps_ = [(lambda p, i=i, shape=shape: shape((p - joint[i]) @ world[i] + rest[i])) for i, shape, _ in of.lumps if of.bones[i].split('_')[0] not in ('thigh', 'shin', 'foot')]
    inside = together(lumps_, .6)
    dent, head = joint[of.bones.index('water')], joint[of.bones.index('head')]
    deep, earth_, sun = burnt((30, 24, 21), (132, 117, 99), (206, 192, 166))
    grey = lambda colours: [tuple(.66 * np.array(c)) for c in colours]
    dull = dict(chick.LOOK, ink=dict(chick.LOOK['ink'], shoot=(92, 88, 50), leaf=(112, 106, 62)))          # Nothing on this land is fresh green any more.
    bird = {f'bird{i}': colour for i, colour in enumerate(grey(chick.colours(dull, .55)))}
    run_ = chick.run(chick.LOOK, .55)
    r = Lump('small-dry', dict(bird, shut=burnt((26, 21, 19))[0]), ((0, deep), (.45, earth_), (1, sun)), tuple(zip([place for place, _ in run_], grey([c for _, c in run_]))))
    r.small = chick.SMALL
    for name in ('left', 'right', 'behind'):
        r.bone(name, 'root', (0, 1.5, 0))
    for m in r.moves:
        m['poses'] = [r.pose() for _ in m['poses']]
    # The plates are what lies nearest to one of these places, as on a dried lake.
    middle = vec(0, 1.9, -.2)
    i = np.arange(15) + .5
    high, turn_ = 1 - 1.25 * i / 15, i * np.pi * (1 + 5 ** .5)
    seeds = np.column_stack([np.sqrt(np.maximum(1 - high * high, 0)) * np.cos(turn_), high, np.sqrt(np.maximum(1 - high * high, 0)) * np.sin(turn_)]) + np.random.default_rng(4).normal(0, .10, (15, 3))
    of_piece = np.where(seeds[:, 2] < -.35, 2, np.where(seeds[:, 0] > 0, 0, 1))
    bare = middle + unit(vec(-.55, .62, .45)) * 1.0
    for _ in range(12):
        bare = bare - surface_way(inside, bare[None])[0] * inside(bare[None])
    k = of.bones.index('head')
    posed = lambda at: joint[k] + world[k] @ (at - rest[k])
    face = [posed(of.head_at + way * of.round * .95) for way in of.eye_way.values()] + [posed(of.head_at + vec(0, -.14, 1.2) * of.round)]

    def plates(p):
        way = (p - middle) / (1, .85, 1)
        way = way / np.maximum(np.linalg.norm(way, axis=1, keepdims=True), 1e-6) + .05 * np.column_stack([tones(p, 50 + k, (2, 4)) for k in range(3)])
        near = -(way @ seeds.T)
        first = near.argmin(axis=1)
        order = np.partition(near, 1, axis=1)
        return first, (order[:, 1] - order[:, 0]) * 1.6
    shapes = []
    for piece in range(3):
        def shape(p, piece=piece):
            first, to_edge = plates(p)
            far = inside(p)
            out = far - .34 - .03 * tones(p, 61, (1.5, 3)) + .20 * np.exp(-(to_edge / .075) ** 2)
            # Its face looks out, with a torn edge around it.
            open_ = np.min([np.linalg.norm(p - at, axis=1) - wide for at, wide in zip((*face, bare), (1.05, 1.05, .9, .95))], axis=0) + .22 * tones(p, 64, (3, 6)) * .7
            other = np.where(of_piece[first] == piece, -to_edge, to_edge) + .02
            return np.maximum.reduce([rough(lambda q: out, 62, .04)(p), -far - .02, other, 1.30 - np.linalg.norm((p - dent) * (1, .8, 1), axis=1), -open_, .03 - p[:, 1]])

        def ink(p, n):
            _, to_edge = plates(p)
            tone = np.clip(.52 + .07 * tones(p, 63) + .16 * n[:, 1] - .16 * step(.9, .1, p[:, 1]), .2, 1)
            return r.shade(tone * (.34 + .66 * step(.0, .075, to_edge + .02 * tones(p, 65, (5, 9)))))
        shapes.append(shape)
        r.piece(shape, ink, (-4.4, 0, -4.6), (4.4, 5.4, 4.6), .21, UP * .7, bone=piece + 1)

    # Of the bird only what the earth does not hide
    at, quads, normal, much, inks = of.body()
    at, rests = at / chick.SMALL, rest
    bent_ = sum(much[:, [b]] * ((at - rests[b]) @ world[b].T + joint[b]) for b in range(len(of.bones)))
    faces = sum(much[:, [b]] * (normal @ world[b].T) for b in range(len(of.bones)))
    corner = bent_[quads]
    under = np.min([one(corner.reshape(-1, 3)) for one in shapes], axis=0).reshape(-1, 4)
    off = np.linalg.norm((corner - dent) * (1, .8, 1), axis=2).min(axis=1) > 1.85
    opened = np.min([np.linalg.norm(corner - place, axis=2).min(axis=1) - wide for place, wide in zip((*face, bare), (1.35, 1.35, 1.2, 1.5))], axis=0) < 0
    wet = np.isin(inks[quads[:, 0]], [chick.I[k] for k in ('water', 'shallow', 'glint')])
    seen = (under.max(axis=1) > 0) & (~off | opened | (inside(corner.mean(axis=1)) > .25)) & ~wet & (faces[quads].mean(axis=1)[:, 1] > -.35)
    # The crack in its empty hollow is thin as well, and not the one of chick.py.
    way, turned = world[k] @ chick.DENT, lambda x, z: posed(floor(of, x, z))
    seen &= ~((inks[quads[:, 0]] == chick.I['eye']) & (np.linalg.norm(corner.mean(axis=1) - turned(0, 0), axis=1) < 1.35))
    for points in (((-.02, .02), (.12, -.12), (.14, -.27), (.25, -.36)), ((-.02, .02), (-.20, -.06), (-.33, -.20)), ((-.02, .02), (-.02, .20), (.09, .36))):
        r.crack([turned(x, z) for x, z in points], None, .055, .0, up=way @ UP)
    used, left = np.unique(quads[seen], return_inverse=True)
    r.parts.append((bent_[used], left.reshape(-1, 4), faces[used], inks[used], 0))
    return r


if __name__ == '__main__':
    folder = pathlib.Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    both = {'tussock-dry': tussock(), 'sip-dry': sip(), 'small-dry': dry()}
    for name_, one in both.items():
        one.put(folder, name_)
    if len(sys.argv) > 2:
        from PIL import Image

        import look
        all_ = [(*one.body()[:3], one.seen_ink(), one.palette()) for one in (both[name_] for name_ in ('small-dry', 'tussock-dry', 'sip-dry'))]
        rows = [np.hstack([look.picture(p, q, n, i, t, large, (16, 14), .62, black=black, palette=c) for (p, q, n, i, c), t in zip(all_, turned)])
                for turned, large, black in (((-15, 65, 0), 40, False), ((-15, 65, 0), 40, True), ((140, -50, 60), 40, False))]
        Image.fromarray(np.vstack(rows)).save(sys.argv[2])
