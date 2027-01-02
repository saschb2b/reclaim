"""The other two small ones as they lie on the dry lake, before anybody has given them water: python lumps.py FOLDER [SHEET.png]
FOLDER gets tussock.glb and sip.glb with their pictures. SHEET.png has all three from the game's camera, in colour and in black.
game/models/living has both, and the scene in which one of the three gets the last sip shows them. Tussock learns from a badger cub and Last sip from a beaver kit (docs/research/choosing-a-companion.md)."""
import pathlib
import sys

import numpy as np

import chick
import clay
from rig import RUN, STEPS, UP, Rig, ball, bent, limb, pictures, skin, together, unit, vec, write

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
        self.parts = []
        self.bone('root', None, (0, .5, 0))
        for move in MOVES:
            self.move(move, 1, (lambda u: self.pose((0, 0, 0)), 1), loop=True)

    def shade(self, part):
        """The ink of earth that is so pale, from 0 to 1"""
        return self.first + np.round(np.clip(part, 0, 1) * (SHADES - 1)).astype(int)

    def piece(self, shape, ink, low, high, fine, seen=None):
        """`ink`: its name, or what says for each place which one it has. `seen`: nobody sees what of it looks away from there."""
        p, q, n = skin(shape, low, high, fine)
        if seen is not None:
            q = q[~(n @ seen < -.25)[q].all(axis=1)]
            used, q = np.unique(q, return_inverse=True)
            p, n, q = p[used], n[used], q.reshape(-1, 4)
        self.parts.append((p, q, n, ink(p, n) if callable(ink) else np.full(len(p), self.names.index(ink))))

    def line(self, points, thick, ink, fine=.10, lies_on=None, above=.0):
        """A crack, a shut eye or a toe, along these places. `lies_on`: the surface to which they are drawn."""
        points = np.array(points, float)
        if lies_on is not None:                 # A straight piece would dive into what is round.
            many = np.linspace(0, len(points) - 1, 4 * len(points) - 3)
            points = np.column_stack([np.interp(many, np.arange(len(points)), points[:, k]) for k in range(3)])
            points = on(lies_on, points, above)
        ends = np.linspace(thick, thick * .5, len(points))
        self.piece(together([limb(a, b, t, u) for a, b, t, u in zip(points, points[1:], ends, ends[1:])], .03), ink, points.min(axis=0) - .3, points.max(axis=0) + .3, fine)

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
        self.parts.append((corner, quads, np.repeat(lit, count, axis=0), RUN + np.round(np.clip(tone, 0, 1) * (STEPS - 1)).astype(int).reshape(-1)))

    def body(self):
        places, quads, normal, ink, count = [], [], [], [], 0
        for p, q, n, i in self.parts:
            places.append(p), quads.append(q + count), normal.append(n), ink.append(i)
            count += len(p)
        return SMALL * np.concatenate(places), np.concatenate(quads), np.concatenate(normal), np.ones((count, 1)), np.concatenate(ink)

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
    r = Lump('tussock', dict(zip(('shut', 'nose', 'claw', 'line'), (*burnt((36, 29, 26), (62, 50, 46), (165, 150, 126)), line))),
             ((0, dark), (1, earth)), straw)
    spine = [vec(.25, 1.28, -3.1), vec(-.15, 1.42, -1.5), vec(-.2, 1.28, .2), vec(.05, 1.10, 1.5)]
    thick = (1.42, 1.62, 1.45, 1.10)
    head, snout = vec(.35, 1.06, 2.75), vec(.68, .56, 4.05)
    trunk = together([limb(a, b, t, u) for a, b, t, u in zip(spine, spine[1:], thick, thick[1:])], .6)
    skull = together([limb(spine[-1], head, .95, .95), ball(head, (1.20, .95, 1.08)), limb(head + (.08, -.16, .3), snout, .80, .38)], .35)
    ears = [ball(head + o, (.34, .36, .22)) for o in ((1.05, .62, -.38), (-.92, .70, -.18))]
    legs = [limb((1.15, .75, .9), (1.75, .32, 2.5), .55, .34), limb((-1.05, .75, 1.1), (-.85, .32, 2.9), .55, .34),            # before it, beside its chin
            limb((1.1, .8, -2.7), (2.05, .34, -2.0), .70, .40), limb((-1.0, .8, -2.9), (-1.75, .34, -3.4), .70, .38)]
    tail = limb(spine[0] + (.1, -.2, -1.0), (1.05, .45, -5.3), .55, .20)
    whole = rough(together([trunk, skull, *ears, *legs, tail], .25), 20)

    def ink(p, n):
        return r.shade(.55 + .20 * tones(p, 4) + .22 * n[:, 1] - .25 * step(.7, .2, p[:, 1]))
    r.piece(whole, ink, (-3.2, 0, -6), (3.2, 3.6, 5.2), .25, UP * .8)
    # One pale line goes from its nose over its head, and by that one sees from above where it looks. It lies on it like a seam of other clay.
    stripe = [snout + (-.02, .5, -.25), (snout + head) / 2 + (0, .9, 0), head + (0, 1.2, 0), (head + spine[-1]) / 2 + (0, 1.3, -.1), spine[-1] + (-.05, 1.4, -.1)]
    many = np.linspace(0, 4, 13)
    stripe = on(whole, np.column_stack([np.interp(many, range(5), [q[k] for q in stripe]) for k in range(3)]), -.17)
    wide = np.interp(many, (0, 1, 2.5, 4), (.20, .27, .38, .26))
    r.piece(together([limb(a, b, t, u) for a, b, t, u in zip(stripe, stripe[1:], wide, wide[1:])], .08), 'line', stripe.min(axis=0) - .5, stripe.max(axis=0) + .5, .14, UP)
    r.piece(ball(snout + (.05, .06, .24), (.24, .20, .20)), 'nose', snout - .5, snout + .7, .11)
    forward = unit((snout - head) * (1, 0, 1))
    left = np.cross(UP, forward)
    for d in (1, -1):
        way = [head + forward * (.45 + .30 * k) + left * d * (.80 - .05 * k) + UP * (.34 - .20 * abs(k - 1) ** 1.5) for k in (0, .5, 1, 1.5, 2)]
        r.line(way, .10, 'shut', .09, skull, .02)
    for toe, way in (((1.75, .32, 2.5), (.12, 0, 1)), ((-.85, .32, 2.9), (.05, 0, 1)), ((2.05, .34, -2.0), (.3, 0, 1)), ((-1.75, .34, -3.4), (-.4, 0, .9))):
        toe, way = vec(*toe), unit(vec(*way))
        side = np.cross(UP, way)
        for k in (-1, 0, 1):
            a = toe + side * .22 * k + way * .22
            r.line([a, a + way * .28 - (0, .06, 0), a + way * .50 - (0, .16, 0)], .13, 'claw', .10)
    # Cracks where it has dried out
    for points in ([(-.45, 2, 1.9), (-.85, 2, 2.3), (-.9, 1.6, 2.9), (-1.2, 1.1, 3.1)], [(1.2, 1.6, 1.5), (1.4, 1.2, 1.9), (1.5, .8, 1.7)], [(1.3, 1.5, -2.8), (1.9, 1.0, -2.6), (2.0, .6, -2.2)], [(1.3, .7, 1.5), (1.9, .7, 2.0)]):
        r.line(points, .085, 'shut', .09, whole, .02)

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
    deep, wet, earth, sun = burnt((30, 23, 20), (80, 66, 55), (158, 141, 120), (246, 230, 200))
    r = Lump('sip', dict(zip(('shut',), burnt((30, 24, 22)))), ((0, deep), (.30, wet), (.62, earth), (1, sun)), ((0, wet), (1, earth)))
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
    tail = together([ball((-3.05, .42, -2.05), (1.75, .30, 1.10)), limb((-1.6, .7, -1.5), (-2.5, .5, -1.9), .6, .5)], .3)
    vessel = cut(together([belly, *[limb(a, b, .36, .36) for a, b in zip(rim, rim[1:])]], .35), hollow, .18)
    whole = rough(together([vessel, skull, neck, *ears, *feet, tail], .22), 30, .08)

    def ink(p, n):
        """Dark and deep inside, pale where the sun has burnt its rim"""
        inside = step(.22, .04, hollow(p)) * step(2.15, 1.85, p[:, 1])
        bottom = np.clip(.02 + .22 * (p[:, 1] - .85) + .03 * tones(p, 8), 0, .3)
        tone = np.clip(.56 + .07 * tones(p, 6) + .09 * n[:, 1] - .16 * step(.8, .1, p[:, 1]), .3, 1)
        return r.shade(tone + (bottom - tone) * inside)
    r.piece(whole, ink, (-5.4, 0, -4.2), (4.2, 4.2, 4.4), .27, UP * .8)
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
        r.line(points, .085, 'shut', .10, vessel, .02)
    for points in ([(.5, 2.5, 2.5), (.9, 1.9, 2.9), (.6, 1.3, 3.0), (.8, .8, 2.9)], [(-.8, 2.5, 2.4), (-1.0, 1.8, 2.8), (-.5, 1.4, 3.0)], [(-2.4, 2.4, 1.2), (-3.0, 1.8, 1.4), (-3.0, 1.1, .8)], [(2.3, 2.4, 1.6), (2.9, 1.7, 1.5), (3.1, 1.2, .9)],
                   [(.1, 4, -1.0), (-.3, 3.6, -1.6), (.0, 3.0, -2.1), (-.5, 2.4, -2.4)], [(1.3, 3.6, -1.1), (1.8, 3.1, -1.6)]):
        r.line(points, .085, 'shut', .09, whole, .02)
    # The scales of its flat tail
    for a, b in (((-4.4, .7, -2.5), (-2.9, .7, -1.2)), ((-4.0, .7, -2.9), (-2.4, .7, -1.5)), ((-3.3, .7, -3.0), (-2.2, .7, -2.0)), ((-3.9, .7, -1.3), (-2.9, .7, -3.0)), ((-3.2, .7, -1.1), (-2.2, .7, -2.7))):
        r.line([a, b], .055, 'shut', .08, tail, .0)
    return r


if __name__ == '__main__':
    folder = pathlib.Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    both = dict(tussock=tussock(), sip=sip())
    for name_, one in both.items():
        one.put(folder, name_)
    if len(sys.argv) > 2:
        from PIL import Image

        import look
        first = chick.made()
        ink_ = first.body()[4]
        ink_ = np.where(ink_ < RUN, ink_, ink_ - RUN + len(chick.NAMES) + chick.UNDER)
        palette_ = np.array(chick.colours(chick.LOOK, 1) + chick.on_run(chick.run(chick.LOOK, 1), np.linspace(0, 1, STEPS)), float)
        lies = next(m['poses'] for m in first.moves if m['name'] == 'lies')[0]
        place, way_ = look.bent_to(first, first.body(), lies)
        quads_ = first.body()[1]
        quads_ = quads_[~np.isin(ink_[quads_[:, 0]], [chick.I[k] for k in ('water', 'shallow', 'glint')])]
        all_ = [(place, quads_, way_, ink_, palette_)] + [(*one.body()[:3], one.seen_ink(), one.palette()) for one in both.values()]
        rows = [np.hstack([look.picture(p, q, n, i, t, large, (16, 14), .62, black=black, palette=c) for (p, q, n, i, c), t in zip(all_, turned)])
                for turned, large, black in (((20, 65, 0), 40, False), ((20, 65, 0), 40, True), ((140, -50, 60), 40, False))]
        Image.fromarray(np.vstack(rows)).save(sys.argv[2])
