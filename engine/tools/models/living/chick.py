"""The chick that goes with Taper: clay from the ground of the heath, the last water of the land in a dent on its head, and a shoot beside it. python chick.py [SHEET.png]
game/models/living/small.glb, small-colour.png and small-shape.png, and with a name a sheet of its states from the game's camera.

Made to its measure, then shrunk by SMALL. Dry it lies there under earth, and that falls off in three pieces. Each movement is made with a full hollow and
without earth: how much water there is, how far the shoot hangs and what earth is on it comes from the rules, and game/look/figures.cpp puts it on top."""
import pathlib
import sys

import numpy as np

import clay
from clay import step, wave
from rig import LEFT, RUN, STEPS, UP, Rig, ball, bent, frame, limb, pictures, skin, together, turn, unit, vec, write

# What is hard on it has one ink each. Its down has a run of colours, so that black, gold and white go over into each other.
# The chick of the golden plover: gold and black like lichen on a stone, white below, a dark cap over a pale face, and a white ring around its neck
LOOK = dict(
    ink=dict(pale=(246, 242, 230), leg=(74, 66, 62), eye=(16, 13, 14), glint=(214, 220, 214),
             water=(62, 92, 112), shallow=(112, 124, 108), horn=(128, 106, 88), shoot=(92, 122, 56), leaf=(122, 150, 70), hollow=(150, 120, 84)), dust=(138, 133, 127),
    run=((0, (38, 31, 27)), (.16, (64, 50, 36)), (.32, (118, 90, 46)), (.48, (176, 142, 60)), (.62, (212, 184, 104)), (.74, (222, 206, 162)), (.85, (222, 214, 200)), (1, (250, 247, 238))),
    long=.50, lifts=.20, body=(1.42, 1.3, 1.95), head=(2.0, 1.82, 1.95), legs=1.45, beak=((0, .0, 1.75), .35), messy=.5, every=.0262)
NAMES = list(LOOK['ink'])
I = {name: i for i, name in enumerate(NAMES)}
UNDER = 16                                     # Its skin below the down has the run of colours in so many steps.
SMALL = .97
EYE = .96                                      # Half of it lies in its head, so what one sees of it is .76 to each side.
LEAN = 10                                      # The hollow leans ahead, and is level when it looks up by that much.
DENT = turn(LEFT, LEAN)
ARM, FORE, HAND = 1.5, 1.6, 2.1
PULLS = 1.8                                    # So far somebody moves each time it pulls, a hand's width of hers.
LOOKS = -19                                    # It looks up at her, whatever it does.
SIDES = (('l', 1), ('r', -1))
HINGE = vec(0, -.08, .05)                       # of its lower beak, from where the beak begins
RIM = .64                                      # so far from the middle of its head, as a part of that, is the rim of the hollow
LEVEL, DEEP = .74, .62                         # how high the water in it is, as a part of that, and how deep the hollow
WIDE = .95                                     # from its middle to a foot


def soft(a, b, u):
    t = np.clip((u - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def bump(a, b, c, d, u):
    return soft(a, b, u) - soft(c, d, u)


def blinks(u, *when):
    return max(bump(a - .018, a, a + .012, a + .04, u) for a in when)


def held(t, *when, quick=.13):
    """How a young plover moves: it stands quite still, and then its head is somewhere else within an eighth of a second. `when`: from which second on it holds which values."""
    out = np.array(when[0][1], float)
    for (_, old), (begins, new) in zip(when, when[1:]):
        out = out + (np.array(new, float) - np.array(old, float)) * soft(begins, begins + quick, t)
    return out


def rim_at(w):
    """How far out the rim of its hollow is that way: a puddle, and no bowl."""
    return RIM * (1 - .20 * np.cos(2 * w + .5) + .12 * np.sin(3 * w + 2))


class Chick(Rig):
    """A soft skin around its lumps, on which its down grows in tufts. What is hard (eyes, beak, legs, water) has a skin of its own."""

    def __init__(self, look, seed=3):
        super().__init__('small')
        self.picture = (len(NAMES) + UNDER, True)
        self.look, self.hard, self.made, self.dice = look, [], None, np.random.default_rng(seed)
        self.body_at, self.head_at = vec(0, 2.55 + look['legs'], -.3), vec(0, 5.12 + look['legs'], .80)
        self.round, self.legs_ = np.array(look['head']), look['legs']
        self.eye_way = {s_: unit(vec(.67 * d, .06, .74)) for s_, d in SIDES}

    def eye_at(self, side):
        return self.head_at + self.eye_way[side] * self.round * .635

    def stone(self, bone, shape, ink, at, reach, fine, seen=None):
        """`ink`: its name, or what says for each place which one it has. `seen`: nobody sees what of it looks away from there."""
        at = np.array(at, float)
        self.hard.append((self.bones.index(bone), shape, I[ink] if isinstance(ink, str) else ink, at - reach, at + reach, fine, seen))

    def in_dent(self, x, y, z):
        return self.head_at + DENT @ vec(x, y, z)

    def from_dent(self, p):
        return (p - self.head_at) @ DENT

    def body(self, soft_=.3):
        if self.made:
            return self.made
        places, quads, normal = skin(together([shape for _, shape, _ in self.lumps], .45), (-8, -.5, -5), (8, 10, 6), .42)
        # the shallow hollow on its head is pressed into that skin
        q = self.from_dent(places)
        top = self.round[1]
        out = q / self.round
        far = np.hypot(out[:, 0], out[:, 2]) / rim_at(np.arctan2(out[:, 0], out[:, 2]))
        in_it = (q[:, 1] > .3 * top) & (far < 1)
        places = places - (DENT @ UP) * (np.where(in_it, DEEP * np.maximum(1 - far ** 6, 0), 0))[:, None]
        apart = np.stack([shape(places) for _, shape, _ in self.lumps], axis=1)
        share, much = np.exp(-(apart - apart.min(axis=1, keepdims=True)) / soft_), np.zeros((len(places), len(self.bones)))
        for i, (bone, _, _) in enumerate(self.lumps):
            much[:, bone] = np.maximum(much[:, bone], share[:, i])
        much[much < .06] = 0
        much /= much.sum(axis=1, keepdims=True)
        out = [[places], [quads], [normal], [much], [self.skin_ink(places, much, in_it & (far < .92))]]
        count = len(places)
        for p, q_, n, m, c in (self.down(places, quads, normal, much), *(self.stones())):
            for to, what in zip(out, (p, q_ + count, n, m, c)):
                to.append(what)
            count += len(p)
        places, *rest = (np.concatenate(o) for o in out)
        self.made = (places * SMALL, *rest)
        return self.made

    def skin_ink(self, places, much, in_hollow):
        """What shows between its hairs has the colour of their roots."""
        bone = much.argmax(axis=1)
        root, _, white = self.wears(places, bone, 0)
        return np.where(in_hollow, I['hollow'], len(NAMES) + np.clip(np.round((root + .04 + .05 * white) * (UNDER - 1)), 0, UNDER - 1).astype(int))

    def is_part(self, bone, *names):
        return np.isin(bone, [i for i, name in enumerate(self.bones) if name.split('_')[0] in names])

    def wears(self, at, bone, uneven):
        """Where on the run from black over gold to white a hair has its root and its tip, and how white it is. Nowhere is there a border:
        `uneven`: so much each hair differs from those around it, and where two colours meet, single hairs of one stand in the other."""
        dice, n = np.random.default_rng(5), len(at)
        of_its_own = lambda: uneven * dice.normal(0, 1, n)
        on_head, on_wing = self.is_part(bone, 'head', 'throat'), self.is_part(bone, 'arm', 'fore', 'hand')
        on_wing &= np.abs(at[:, 0]) > self.look['body'][0] + .25   # Where it grows out of the body it is as light as that, or there is a dark slit.
        h, b = self.from_dent(at) / self.round, (at - self.body_at) / np.array(self.look['body'])
        to_eye = np.min([np.linalg.norm(at - self.eye_at(s_) - w * EYE, axis=1) for s_, w in self.eye_way.items()], axis=0)
        far_out = (np.abs(at[:, 0]) - self.look['body'][0] * .80 - ARM - FORE) / HAND
        # Uneven dark specks, as on lichen, and more of them on its cap. Its forehead is the palest of it.
        gold = .50 - (.30 if uneven else .10) * self.specks(at) + np.where(on_head, np.where(h[:, 2] > -.1, .16, .04), 0) - .12 * on_wing + .12 * of_its_own()
        # White is its belly, what is below its beak, and a ring around its neck, which parts the head from the body, so one sees from far away where it looks.
        neck = self.head_at + (0, -1.5, -.75)
        belly = np.maximum(-.15 - b[:, 1], np.minimum(b[:, 2] - .50, .95 - b[:, 1]))
        ring = np.where(on_head, np.where(h[:, 2] < -.2, .24, -.62) - h[:, 1], (1.6 - np.linalg.norm((at - neck) / (1.15, .9, 1), axis=1)) * .6)
        face = np.minimum(h[:, 2] + .10, -.22 - .9 * np.maximum(np.abs(h[:, 0]) - .22, 0) - h[:, 1])   # below its beak only: with white around both eyes at once it is an owl
        white = np.where(on_wing, far_out - .32, np.maximum(ring, np.where(on_head, face, belly)))
        white = soft(-.16, .16, white + .09 * of_its_own())
        # Black above an eye is an angry brow. So a narrow ring of pale down lies around it, and its crown comes down to the beak between the two.
        white = np.maximum(white, on_head * soft(1.08, .88, to_eye + .05 * of_its_own()))
        gold = np.clip(gold, 0, 1)
        root, tip = np.interp(gold, (0, .3, .6, 1), (.0, .04, .20, .36)), np.interp(gold, (0, .25, .5, 1), (.05, .22, .50, .66))
        pale = .08 * of_its_own()
        return root + (.77 - root) * white, np.clip(tip + (.95 + pale - tip) * white, 0, 1), white

    def specks(self, places):
        """Around 0, and above it where its down is dark."""
        dice = np.random.default_rng(11)
        waves = dice.normal(0, 1, (24, 3))
        waves *= dice.uniform(6, 11, 24)[:, None] / np.linalg.norm(waves, axis=1, keepdims=True)
        return np.cos(places @ waves.T + dice.uniform(0, 2 * np.pi, 24)).sum(axis=1) / 12 ** .5

    def stones(self):
        whole = together([shape for _, shape, _ in self.lumps], .45)
        for bone, shape, ink, low, high, fine, seen in self.hard:
            p, q, n = skin(shape, low, high, fine)
            # Nobody sees what lies in its body, and what looks down in the hollow
            in_hollow = self.from_dent(p)[:, 1] > .42 * self.round[1]
            hidden = np.where(in_hollow, n @ (DENT @ UP) < -.3, whole(p) < -.16) if self.bones[bone] in ('head', 'water', 'sky') or self.bones[bone].startswith('thigh') else np.zeros(len(p), bool)
            if seen is not None:
                hidden |= n @ seen < -.1
            q = q[~hidden[q].all(axis=1)]
            used, q = np.unique(q, return_inverse=True)
            p, n, q = p[used], n[used], q.reshape(-1, 4)
            yield p, q, n, np.eye(len(self.bones))[np.full(len(p), bone)], ink(p, n) if callable(ink) else np.full(len(p), ink)

    def down(self, places, quads, normal, much):
        """Short hairs, two from each root, dark there and paler at the tip. Their light is that of the body below them, or it would glitter."""
        look, dice = self.look, self.dice
        a, b, c, d = (places[quads[:, k]] for k in range(4))
        size = (np.linalg.norm(np.cross(b - a, c - a), axis=1) + np.linalg.norm(np.cross(c - a, d - a), axis=1)) / 2
        every = look['every']
        # Nobody sees it from below, and somebody comes near to its head.
        facing, of_head = normal[quads].mean(axis=1)[:, 1], self.is_part(much[quads[:, 0]].argmax(axis=1), 'head')
        wants = size / every * np.where(facing < -.80, .3, 1) * np.where(of_head, 1.15, 1)
        count = np.diff(np.floor(np.cumsum(wants) + dice.random()), prepend=0).astype(int)   # evenly, for by chance alone there would be bare places
        which = np.repeat(np.arange(len(quads)), count)
        s_, t_ = dice.random((2, len(which), 1))
        at = (1 - s_) * (1 - t_) * a[which] + s_ * (1 - t_) * b[which] + s_ * t_ * c[which] + (1 - s_) * t_ * d[which]
        up, hangs = normal[quads[which, 0]], much[quads[which, 0]]
        bone = hangs.argmax(axis=1)
        on_head, on_wing = self.is_part(bone, 'head', 'throat'), self.is_part(bone, 'arm', 'fore', 'hand')
        h = self.from_dent(at) / self.round           # on a ball
        b_ = (at - self.body_at) / np.array(look['body'])
        from_middle = np.hypot(h[:, 0], h[:, 2])
        edge = rim_at(np.arctan2(h[:, 0], h[:, 2]))
        in_hollow = on_head & (h[:, 1] > .3) & (from_middle < edge + .01)
        on_rim = on_head & (h[:, 1] > .3) & (from_middle < edge + .15)
        to_eye = np.min([np.linalg.norm(at - self.eye_at(s_) - w * EYE, axis=1) for s_, w in self.eye_way.items()], axis=0)
        by_eye = to_eye < .76
        by_beak = np.linalg.norm(at - (self.head_at + vec(0, -.14, .98) * self.round), axis=1) < .42
        stays = ~(in_hollow | by_eye | by_beak)
        at, up, hangs, bone, on_head, on_wing, on_rim, h, b_ = (v[stays] for v in (at, up, hangs, bone, on_head, on_wing, on_rim, h, b_))
        n = len(at)
        # which way it grows: back from the beak, back and down along the body, out along a wing
        way = np.tile(vec(0, -.35, -1), (n, 1))
        way[on_head] = np.column_stack([.5 * h[on_head, 0], -.45 - .3 * (h[on_head, 1] < 0), np.full(on_head.sum(), -1)])
        way[on_wing] = np.column_stack([np.sign(at[on_wing, 0]), np.zeros(on_wing.sum()), np.full(on_wing.sum(), -.5)])
        way[on_rim] = np.column_stack([h[on_rim, 0], np.full(on_rim.sum(), -.2), h[on_rim, 2]]) * 2       # away from its water, on all sides
        # Around its eyes away from them, or what hangs over them is a frown
        from_eye = np.stack([at - self.eye_at(s_) - w * EYE for s_, w in self.eye_way.items()])
        to_eye = np.linalg.norm(from_eye, axis=2)
        nearer = to_eye.argmin(axis=0)
        by_eye = to_eye.min(axis=0) < 1.35
        way = np.where(by_eye[:, None], from_eye[nearer, np.arange(n)] * 1.5, way)
        over = on_rim & (dice.random(n) < .42)
        way[over] *= -1                                 # Some hang over the rim into it, or it would look like the frame of a glass.
        way = way + dice.normal(0, look['messy'] * .45, (n, 3))
        at = at + up * (.16 * on_rim)[:, None]          # They grow out of the rim.
        way -= up * (way * up).sum(axis=1, keepdims=True)
        way /= np.maximum(np.linalg.norm(way, axis=1, keepdims=True), 1e-6)
        aside = np.cross(up, way)
        root, tip, white = self.wears(at, bone, 1)
        half = .5 + .5 * (1 - white)                    # What is white is fluff, and shorter
        long = look['long'] * np.where(on_head, np.where(h[:, 1] > .5, .7, .8), 1) * (.5 + .5 * half) * np.where(on_wing, .7, 1) * np.where(by_eye, .7, 1) * np.where(over, .9, 1)
        wide, rows = .065 + .030 * dice.random(n), []
        for side in (-1, 1):
            far, lifts = long * (.65 + .7 * dice.random(n)), look['lifts'] * (.3 + 1.2 * dice.random(n))
            rows += [at - (way * .10 * far[:, None]) - up * .03 + aside * (side * wide)[:, None],
                     at + way * far[:, None] + up * (far * lifts)[:, None] + aside * (side * (.05 + .22 * dice.random(n)) * far)[:, None]]
        lit = up + .45 * UP + dice.normal(0, .05, (n, 3))
        lit /= np.linalg.norm(lit, axis=1, keepdims=True)
        # The game draws a quad as two triangles that share the edge between its first and its third corner. So that is the root, and each of them is a hair.
        corner = np.stack([rows[0], rows[1], rows[2], rows[3]], axis=1).reshape(-1, 3)
        faces = np.arange(n * 4).reshape(n, 4)
        differs = dice.normal(0, .05, (2, n))
        colour = RUN + np.round(np.clip(np.stack([root, tip + differs[0], root, tip + differs[1]], axis=1), 0, 1) * (STEPS - 1)).astype(int).reshape(-1)
        # Its outer end hangs on a bone of its own, too: that is how wind and a shake go through it.
        loose = np.where(on_head, self.bones.index('crest'), self.bones.index('coat'))
        weights = np.repeat(hangs, 4, axis=0)
        most = np.argsort(-weights, axis=1)[:, 2:]
        np.put_along_axis(weights, most, 0, axis=1)
        weights /= weights.sum(axis=1, keepdims=True)
        follows = np.tile([0, .4, 0, .4], n) * np.repeat(~on_wing, 4)
        weights *= (1 - follows)[:, None]
        weights[np.arange(len(weights)), np.repeat(loose, 4)] += follows
        return corner, faces, np.repeat(lit, 4, axis=0), weights, colour

    def shrink(self):
        """All of it, when it is finished."""
        self.body()
        self.at = {name: at * SMALL for name, at in self.at.items()}
        for m in self.moves:
            m['poses'] = [(q, t * SMALL, s_, joint * SMALL, world) for q, t, s_, joint, world in m['poses']]
            m['ahead'] *= SMALL


# --- Its body --------------------------------------------------------------------------------------------------------------

def made(seed=3):
    look = LOOK
    r = Chick(look, seed)
    body, head, tall = r.body_at, r.head_at, look['legs']
    wide, high, deep = look['body']
    hip = 1.25 + tall
    r.bone('root', None, body + (0, -.1, .1))
    r.bone('head', 'root', head + (0, -1.3, -.55))
    r.bone('tail', 'root', body + (0, .3, -deep * .8))
    r.bone('water', 'head', r.in_dent(0, r.round[1] * LEVEL, 0))
    r.bone('sky', 'water', r.in_dent(0, r.round[1] * LEVEL, 0))
    base = r.in_dent(r.round[0] * rim_at(2.3) * np.sin(2.3), .84 * r.round[1], r.round[2] * rim_at(2.3) * np.cos(2.3))   # on the rim
    top = base + (.1, 1.15, -.1)
    r.bone('shoot', 'head', base)
    r.bone('leaves', 'shoot', top)
    r.bone('drop', 'root', body)
    for s_, d in SIDES:
        x = wide * .92
        for name, parent, long in (('arm_', 'root', ARM), ('fore_', 'arm_' + s_, FORE), ('hand_', 'fore_' + s_, HAND)):
            r.bone(name + s_, parent, (x * d, body[1] + .55, .35))
            x += long
    for s_, d in SIDES:
        r.bone('thigh_' + s_, 'root', (WIDE * d, hip, -.1))
        r.bone('shin_' + s_, 'thigh_' + s_, (WIDE * d, hip * .58, -.45))
        r.bone('foot_' + s_, 'shin_' + s_, (WIDE * d, .3, 0))
        r.leg('leg_' + s_, 'thigh_' + s_, 'shin_' + s_, 'foot_' + s_, (WIDE * d, .1, 0), -1)
    for s_, way in r.eye_way.items():
        r.bone('lid_' + s_, 'head', head + way * r.round * .85)
    r.bone('coat', 'root', body)                # the loose ends of the down on its body,
    r.bone('crest', 'head', head)               # and on its head
    r.bone('jaw', 'head', head + vec(0, -.14, .86) * r.round + HINGE)      # When it calls, its beak opens and its throat swells. The game does that, whatever else it does (figures.cpp).
    r.bone('throat', 'head', head + (0, -.80, .90))

    r.lump('root', ball(body, (wide, high, deep)), 0)
    r.lump('root', ball(body + (0, .25, .75), (wide * .82, high * .9, deep * .6)), 0)
    r.lump('head', limb(body + (0, .7, .9), head + (0, -.6, -.3), .98, .88), 0)
    r.lump('head', ball(head, r.round), 0)
    r.lump('throat', ball(head + (0, -.80, .90), .72), 0)
    r.lump('tail', limb(body + (0, .2, -deep * .75), body + (0, .45, -deep * 1.25), .75, .3), 0)
    for s_, d in SIDES:
        r.lump('thigh_' + s_, limb((WIDE * d, hip + .3, -.15), (WIDE * d, hip * .74, -.30), .56, .32), 0)
        a, b, c = (r.at[name + s_] for name in ('arm_', 'fore_', 'hand_'))
        r.lump('arm_' + s_, limb(a, b, .42, .42), 0)
        r.lump('fore_' + s_, limb(b, c, .40, .36), 0)
        r.lump('hand_' + s_, limb(c, c + (HAND * d * .8, 0, 0), .38, .2, flat=.6, over=(0, 1, 0)), 0)

        knee, ankle = r.at['shin_' + s_], r.at['foot_' + s_]
        r.stone('thigh_' + s_, limb((WIDE * d, hip * .9, -.18), knee, .20, .14), 'leg', knee + (0, .4, .1), 1.0, .17)
        r.stone('shin_' + s_, together([limb(knee, ankle, .125, .11), ball(knee, .17)], .1), 'leg', (knee + ankle) / 2, .5 + hip * .35, .15)
        # Three toes ahead and a short one behind, with knots like a root
        toes = [limb(ankle + (0, -.08, 0), ankle + (x, -.19, z), .13, .07) for x, z in ((-.62, .95), (0, 1.25), (.62, .95), (0, -.5))]
        r.stone('foot_' + s_, together([ball(ankle, .17), *toes], .08), 'leg', ankle + (0, 0, .35), 1.15, .13)

    # A short, broad beak of horn, with a light on its upper edge and a mouth that goes up at its corners
    (bx, by, bz), thick = look['beak']
    start = head + vec(0, -.14, .86) * r.round
    tip = start + (bx, by, bz)
    middle = (start * .55 + tip * .45) + (0, .10, 0)
    beak, gape = together([limb(start, middle, thick, thick * .74), limb(middle, tip, thick * .74, .09)], .10), start[1] + HINGE[1]
    r.stone('head', lambda p: np.maximum(beak(p), gape - p[:, 1]), lambda p, n: np.where(n[:, 1] < -.9, I['eye'], I['horn']), (start + tip) / 2, .62 + bz * .5, .15)
    r.stone('jaw', lambda p: np.maximum(beak(p), p[:, 1] - gape), lambda p, n: np.where(n[:, 1] > .9, I['eye'], I['horn']), (start + tip) / 2, .62 + bz * .5, .14)
    r.stone('head', limb(start + (0, thick * .80, .12), middle + (0, thick * .60, .10), .07, .05), 'pale', (start + middle) / 2 + (0, thick * .8, .1), .5, .09)
    for _, d in SIDES:
        mouth = [start + (d * (thick + .02), -.10, .16), (start + tip) / 2 + (d * thick * .74, -.08, .05), tip + (d * .05, -.07, -.10)]
        r.stone('head', together([limb(a, b, .055) for a, b in zip(mouth, mouth[1:])], .02), 'eye', (start + tip) / 2 + (d * .2, 0, 0), .95, .11)
    for s_, way in r.eye_way.items():
        at = r.eye_at(s_)
        r.stone('head', ball(at, EYE), 'eye', at, EYE + .15, .19)
        # one small light in each, on the same side: more or larger ones are those of a toy
        light = at + unit(way + vec(.30, .46, 0)) * (EYE - .11)
        r.stone('head', ball(light, .18), 'glint', light, .30, .11, way)
        r.stone('lid_' + s_, ball(at, EYE + .11), 'hollow', at, EYE + .25, .30, way)
        # and shut, one sees a dark line with a bow, so there is a face even then
        aside = unit(np.cross(UP, way))
        above = np.cross(way, aside)
        line = [at + (EYE + .12) * unit(way + aside * k - above * (.42 - .62 * k * k)) for k in (-.68, -.36, 0, .36, .68)]
        r.stone('lid_' + s_, together([limb(a, b, .09) for a, b in zip(line, line[1:])], .03), 'eye', line[2], .95, .13, way)
    level = r.round[1] * LEVEL
    r.stone('water', lambda p: ball((0, level, 0), (r.round[0] * .66, .12, r.round[2] * .66))(r.from_dent(p)), 'shallow', r.in_dent(0, level, 0), (1.7, .8, 1.7), .25)
    # Deep only in the middle
    def deep(p):
        q = r.from_dent(p)
        w = np.arctan2(q[:, 0], q[:, 2])
        return (np.hypot(q[:, 0] / r.round[0], q[:, 2] / r.round[2]) - .40 * (1 + .20 * np.sin(2 * w + 1.2) + .13 * np.sin(3 * w + .4))) * 1.4 + np.maximum(np.abs(q[:, 1] - level) - .13, 0) * 2
    r.stone('water', deep, 'water', r.in_dent(0, level, 0), (1.3, .4, 1.3), .22)
    # The sky in it, as small waves and never as a spot, or it would be an eye. They have a bone of their own, because they lie level in the picture however the head turns (figures.cpp).
    for x, z, wide in ((-.10, -.36, .30), (.16, -.12, .20), (-.16, .10, .15)):
        wave_ = [r.in_dent((x + a * wide) * r.round[0], level + .19, (z + b) * r.round[2]) for a, b in ((-1, .05), (-.4, -.03), (.2, .02), (1, -.03))]
        r.stone('sky', together([limb(a, b, t, u) for a, b, t, u in zip(wave_, wave_[1:], (.03, .07, .08), (.07, .08, .03))], .03), 'glint', r.in_dent(x * r.round[0], level, z * r.round[2]), .8, .10)
    # A rim of earth around it, uneven, from which its down and the shoot grow
    rim = [(w, r.in_dent(r.round[0] * rim_at(w) * np.sin(w), r.round[1] * (1 - rim_at(w) ** 2) ** .5 + .03 + .07 * np.sin(3 * w + 1), r.round[2] * rim_at(w) * np.cos(w))) for w in np.linspace(0, 2 * np.pi, 19)]
    r.stone('head', together([limb(a, b, .13 + .05 * np.sin(4 * v), .13 + .05 * np.sin(4 * w)) for (v, a), (w, b) in zip(rim, rim[1:])], .05), 'hollow', r.in_dent(0, r.round[1] * .8, 0), 2.1, .20)

    # Cushions of moss on it, only around the shoot: green all around would be the ring of an eye
    for begins, ends, much in ((1.7, 3.15, 5),):
        moss = []
        for k, w in enumerate(np.linspace(begins, ends, much)):
            at = r.in_dent(r.round[0] * (rim_at(w) + .03) * np.sin(w), r.round[1] * (1 - rim_at(w) ** 2) ** .5 + .10, r.round[2] * (rim_at(w) + .03) * np.cos(w))
            moss.append(ball(at, .27 + .07 * np.sin(5 * k + 1)))
        middle_ = (begins + ends) / 2
        r.stone('head', together(moss, .06), 'leaf', r.in_dent(r.round[0] * .5 * np.sin(middle_), r.round[1] * .8, r.round[2] * .5 * np.cos(middle_)), 1.5, .20)

    # Thin blades stand in the water at the other side, and a pebble lies there
    for x, z, high, leans in ((-.44, .04, 1.05, -.30), (-.36, .17, .75, -.05), (-.50, -.10, .70, -.42)):
        foot, tip = r.in_dent(x * r.round[0], level - .1, z * r.round[2]), r.in_dent(x * r.round[0] + leans, level + high, z * r.round[2] + .1)
        r.stone('head', limb(foot, tip, .09, .04), 'leaf', (foot + tip) / 2, .75, .08)
    at = r.in_dent(.36 * r.round[0], level + .05, .20 * r.round[2])
    r.stone('head', ball(at, .2), 'hollow', at, .32, .09)

    def floor(x, z):
        far = np.hypot(x, z)
        return r.in_dent(x * r.round[0], r.round[1] * (1 - far ** 2) ** .5 - DEEP * (1 - min(far / rim_at(np.arctan2(x, z)), 1) ** 6) + .02, z * r.round[2])
    # Empty, that is dry earth with a crack in it.
    for way_ in (((-.02, .02), (.12, -.12), (.14, -.27), (.25, -.36)), ((-.02, .02), (-.20, -.06), (-.33, -.20)), ((-.02, .02), (-.02, .20), (.09, .36))):
        crack = [floor(x, z) for x, z in way_]
        r.stone('head', together([limb(a, b, .085, .06) for a, b in zip(crack, crack[1:])], .02), 'eye', crack[1], .9, .11)
    r.stone('drop', ball(body, (.3, .38, .3)), 'water', body, .6, .15)
    r.stone('shoot', limb(base - (0, .4, 0), top, .11, .07), 'shoot', (base + top) / 2, 1.1, .1)
    for d, long, ink in ((1, .85, 'leaf'), (-1, .62, 'shoot')):
        r.stone('leaves', limb(top, top + (.95 * d * long, .55 * long, .1 * d), .10, .26 * long, flat=.35, over=(0, 1, 0)), ink, top, 1.3, .11)
    moves(r)
    r.shrink()
    return r


# --- How it holds itself ---------------------------------------------------------------------------------------------------

# Which way each part of a wing goes, and which way its upper side looks
FOLDED = ((.02, -.42, -.9), (.05, -.30, .95), (-.02, -.25, -.95)), ((1, .2, 0), (1, .2, 0), (1, .25, 0))
COVERS = ((.20, .72, -.66), (-.15, .85, .50), (-.90, .20, .38)), ((1, 0, 0), (1, .3, 0), (.1, 1, 0))                          # close to its head, and the pale tips meet over the hollow
TUCKS = ((.62, .80, .15), (-.28, 1, .12), (-.99, .16, .10)), ((.7, -.7, 0), (1, -.1, 0), (.42, 1, 0))                # over its face, while it lies there dry
SPREAD = ((.9, .1, -.1), (.95, .1, -.1), (.95, .0, -.25)), ((0, 1, 0),) * 3


def wings_of(whole, kinds):
    """For each wing how far it covers the dent, how far it spreads, how high that is in degrees, and if it is not COVERS, how it covers."""
    out = {}
    for (s, d), (covers, spreads, up, *other) in zip(SIDES, kinds):
        over_it = other[0] if other else COVERS
        last, rise = whole, bent(0, 0, up)
        for i, name in enumerate(('arm_', 'fore_', 'hand_')):
            along, over = (unit((vec(*FOLDED[k][i]) * max(0, 1 - covers - spreads) + vec(*over_it[k][i]) * covers + rise @ vec(*SPREAD[k][i]) * spreads) * (d, 1, 1)) for k in (0, 1))
            want = whole @ frame(along, over) @ frame(vec(d, 0, 0), UP).T
            out[name + s] = last.T @ want
            last = want
    return out


def pose(r, high=0, ahead=0, pitch=0, tilt=0, around=0, head=(0, 0, 0), rise=0, out=0, wings=(0, 0, 0), shoot=(0, 0), tail=(0, 0), slosh=(0, 0), feet=((0, 0, 0),) * 2, drop=None, shut=0, flows=9, blown=(0, 0, 0), stands=(0, 0)):
    """`wings`: one for both or one for each (wings_of). `shut`: how far its eyes are. `flows`: so many degrees at most the water stays level while its head leans.
    One number for both eyes, or one for the left and one for the right.
    `blown`: so far the loose ends of its down go to the left, up and ahead. `stands`: for each foot how far it has turned to the left around its middle, in degrees."""
    rest = dict(r.at)
    wings = wings if isinstance(wings[0], tuple) else (wings, wings)
    shut = dict(zip('lr', shut if isinstance(shut, tuple) else (shut, shut)))
    for name in ('head', 'water', 'sky', 'shoot', 'leaves', 'lid_l', 'lid_r', 'crest', 'jaw', 'throat'):
        r.at[name] = r.at[name] + (0, rise, out)
    for (s, d), (covers, *_) in zip(SIDES, wings):
        r.at['lid_' + s] = r.at['lid_' + s] - r.eye_way[s] * 1.1 * (1 - shut[s])
        for name in ('arm_', 'fore_', 'hand_'):
            r.at[name + s] = r.at[name + s] + vec(.35 * d, 1.55 + rise, -.45) * covers
    if drop is not None:
        r.at['drop'] = vec(*drop)
    root, neck = bent(pitch, around, tilt), bent(*head)
    normal, up = DENT @ UP, (root @ neck).T @ UP
    axis = np.cross(normal, up)
    size = np.linalg.norm(axis)
    level = turn(axis / size, min(.6 * np.degrees(np.arcsin(min(size, 1))), flows)) if size > 1e-4 else np.eye(3)
    for name, turned in (('coat', root), ('crest', root @ neck)):
        r.at[name] = r.at[name] + turned.T @ vec(*blown)
    spec = {f'leg_{s}': (turn(UP, way) @ vec(WIDE * d, .1 + y, z), lifts, way) for (s, d), (z, y, lifts), way in zip(SIDES, feet, stands)}
    made_ = r.pose((0, high, ahead), feet=spec, root=root, head=neck, water=level @ bent(slosh[0], 0, slosh[1]), tail=bent(-tail[0], tail[1]), shoot=bent(shoot[0], 0, shoot[1]),
                   leaves=bent(shoot[0] * .7, 0, shoot[1] * .7), **wings_of(root, wings))
    r.at = rest
    return made_


# --- What it does ----------------------------------------------------------------------------------------------------------

def curled(r):
    """Down on the ground, its head turned to its left and drawn in under that wing. The hollow on its head still looks up, or no sip could get into it."""
    return dict(high=-.95 - r.legs_, tilt=6, head=(28, 95, 20), rise=-1.3, out=-.5, wings=((.16, .10, 0, TUCKS), (0, 0, 0)), tail=(-20, 14), feet=((-.3, 0, 0),) * 2, shut=1)


def moves(r):
    def stands(u):
        """It breathes twice, moves its weight, and looks round."""
        side, other, air, leg = bump(.08, .13, .30, .36, u), bump(.60, .66, .82, .88, u), .5 - .5 * np.cos(4 * np.pi * u), bump(.44, .47, .50, .53, u)
        return pose(r, high=-.18 + .34 * air, tilt=5 * side - 5 * other, head=(LOOKS + 5 * air, 32 * side - 26 * other, 11 * side - 12 * other), rise=.16 * air, slosh=(3 * wave(3 * u), 4 * wave(2 * u)),
                    wings=(0, .07 + .07 * air + .25 * leg * abs(wave(14 * u)), -22 + 14 * air), shoot=(7 * wave(2 * u, .1), 9 * wave(u) + 8 * side), tail=(8 * air, 20 * leg * wave(16 * u)),
                    feet=((0, 0, 0), (0, .8 * leg, 10 * leg)), shut=blinks(u, .07, .40, .58, .93))
    r.move('stands', 4.2, (stands, 64), loop=True)

    def hops(u):
        """Both feet, one a little before the other, and its wings help."""
        feet = [step(u + k, .24, 4.4, 2.0) for k in (0, .12)]
        up = max(0, wave(u, -.26))
        return pose(r, high=1.8 * up - .35 * (1 - up), pitch=9 - 9 * wave(u, .1), tilt=3 * wave(u), head=(LOOKS - 4 + 5 * wave(u, .2), 0, -5 * wave(u)), rise=-.15 + .3 * up, wings=(0, .34 + .14 * up, 30 * wave(u, -.1)),
                    slosh=(6 * wave(u, .2), 5 * wave(u)), shoot=(-24 + 22 * wave(u, .35), 6 * wave(u)), tail=(16 * wave(u, .3), 0), feet=feet)
    r.move('walks', .36, (hops, 20), loop=True, ahead=19)

    def runs(u):
        """One foot after the other, and both wings over its water."""
        feet = [step(u + k, .32, 5.0, 1.6) for k in (0, .5)]
        return pose(r, high=.4 * abs(wave(u)) - .25, pitch=15, tilt=8 * wave(u), around=-7 * wave(u), head=(LOOKS - 8, 5 * wave(u), -5 * wave(u)), out=.2, wings=(1, 0, 0), slosh=(5 * wave(2 * u), 6 * wave(u)),
                    shoot=(-44 + 12 * wave(2 * u), 0), tail=(8 * wave(2 * u), 12 * wave(u)), feet=feet)
    r.move('runs', .26, (runs, 16), loop=True, ahead=16)

    def halts(u):
        """Its feet stand, and the water does not yet."""
        k, fall = np.exp(-4.2 * u), np.clip((u - .05) / .42, 0, 1)
        drop = (.5 + .6 * fall, 7.9 + 4 * fall - 11.6 * fall * fall, 2.2 + 3.6 * fall) if .04 < u < .47 else None
        return pose(r, high=-.5 * bump(0, .06, .12, .4, u), pitch=20 * k * np.cos(3.2 * np.pi * u), head=(LOOKS + 12 * k * np.cos(3.2 * np.pi * u - .9), 0, 5 * k * wave(2 * u)), wings=(0, .55 * k + .06, 20 * k),
                    slosh=(13 * k * np.cos(6 * np.pi * u), 9 * k * wave(3 * u)), shoot=(44 * k * np.cos(4.4 * np.pi * u), 8 * k * wave(2 * u)), tail=(24 * k, 0), feet=((.5 * k, 0, 0), (-.3 * k, 0, 0)), drop=drop, shut=blinks(u, .55))
    r.move('halts', 1.1, (halts, 50))

    def covers(u):
        return pose(r, high=-.6 - .6 * r.legs_ + .05 * wave(3 * u), pitch=5, tilt=1.5 * wave(3 * u), head=(LOOKS + 4, 0, 2 * wave(4 * u)), rise=-.3, wings=(1, 0, 0), slosh=(4 * wave(4 * u), 4 * wave(3 * u)),
                    shoot=(6 * wave(3 * u), -44 + 14 * wave(2 * u)), tail=(22, 8 * wave(4 * u)), feet=((.4, 0, 0),) * 2)
    for name in ('braces', 'hides'):           # in the wind, and behind her
        r.move(name, .6, (covers, 20), loop=True)

    def gazes(u):
        """Up at her, first with its head to one side and then to the other."""
        air, tilt = .5 - .5 * np.cos(4 * np.pi * u), 15 * soft(.05, .2, u) - 15 * soft(.55, .7, u)
        return pose(r, high=-.05 + .3 * air, pitch=-5, head=(LOOKS - 11, 0, tilt), rise=.1 + .15 * air, wings=(0, .1 + .12 * air, -20 + 12 * air), slosh=(3 * wave(2 * u), 3 * wave(u)),
                    shoot=(6 * wave(2 * u), 9 * wave(u, .1)), tail=(8, 16 * wave(7 * u)), shut=blinks(u, .32, .40, .85))
    r.move('gazes', 2.6, (gazes, 40), loop=True)
    r.move('stares', .6, (lambda u: gazes(.2 * u), 12))

    def shows(u):
        """It sits down before what it has found, and one wing points there."""
        return pose(r, high=-.9 - r.legs_ + .08 * wave(u), head=(LOOKS + 24, 20, 10), rise=-.7, wings=((0, 0, 0), (.9, 0, 0)), shoot=(0, 8 * wave(u)), feet=((.9, 0, 0),) * 2)
    r.move('shows', 3, (shows, 16), loop=True)

    def gives(u):
        """It leans over, two drops run out of the dent, and it shakes itself."""
        over, shakes = soft(.06, .24, u) - soft(.66, .80, u), bump(.82, .86, .92, .99, u)
        drop = None
        for begins in (.26, .46):
            fall = (u - begins) / .15
            if 0 <= fall <= 1:
                drop = (.2, 6.5 - 3.6 * fall * fall, 4.3 + .9 * fall)
        return pose(r, high=.25 * over, ahead=.4 * over, pitch=24 * over, head=(LOOKS + 50 * over, 0, 16 * shakes * wave(9 * u)), out=.5 * over, wings=(0, .1 + .35 * over + .3 * shakes, -14 + 20 * over), slosh=(4 * wave(3 * u), 0), flows=9 + 13 * over,
                    shoot=(30 * over, 18 * shakes * wave(9 * u, .2)), tail=(26 * over, 24 * shakes * wave(9 * u)), feet=((.3 * over, 0, 0), (-.3 * over, 0, 0)), drop=drop, shut=max(bump(.28, .33, .56, .62, u), blinks(u, .9)))
    r.move('gives', 2.8, (gives, 84))

    def peers(u):
        """Into the mouth of the empty bottle, which she holds before it. Birds look into something with one eye and then with the other one. There is nothing in there, so it looks at her."""
        t = 4.2 * u
        down, left, over, near, tall = held(t, (0, (LOOKS - 11, 0, 0, 0, 0)), (.35, (-4, 0, 0, .35, .5)), (.95, (2, -44, -9, .80, .6)), (1.55, (6, -44, -14, 1.15, .75)), (2.15, (2, 44, 9, .80, .6)), (2.60, (6, 44, 14, 1.15, .75)),
                                           (3.15, (LOOKS - 11, 0, 0, 0, .1)), (3.55, (LOOKS - 13, 0, 17, 0, .1)))
        return pose(r, high=.55 * tall, ahead=.55 * near, pitch=7 * near, head=(down - 7 * near, left, over), rise=.45 * tall, out=.75 * near, wings=(0, .05 + .16 * near, -24 + 16 * near), shoot=(9 * near + 5 * wave(1.3 * t), .5 * over), tail=(-6 * near, 14 * bump(.90, .92, .97, 1, u) * wave(6 * t)),
                    slosh=(2 * wave(t), 2 * wave(.7 * t)), feet=((0, 0, 24 * tall),) * 2, shut=blinks(u, .20, .83, .95))
    r.move('peers', 4.2, (peers, 126))

    def looks_back(u):
        """On the way it hops round and looks up at the two in her arms, at one and then at the other one. Then it hops round again and goes on ahead of her."""
        t, feet, ways = 2.6 * u, [], []
        goes = 158 * (soft(.06, .30, t) - soft(2.20, 2.46, t))
        for late in (0, .05):
            ways.append(158 * (soft(.08 + late, .26 + late, t) - soft(2.22 + late, 2.40 + late, t)))
            feet.append((0, .75 * (bump(.05 + late, .12 + late, .20 + late, .29 + late, t) + bump(2.18 + late, 2.26 + late, 2.34 + late, 2.43 + late, t)), 0))
        up, down, left, over = held(t, (0, (0, LOOKS, 0, 0)), (.20, (1, LOOKS - 13, 16, 7)), (.95, (1, LOOKS - 13, -14, -9)), (1.60, (1, LOOKS - 10, 2, 13)), (2.15, (0, LOOKS, 0, 0)))
        hops = bump(.02, .14, .18, .30, t) + bump(2.14, 2.28, 2.32, 2.46, t)
        return pose(r, high=.20 * up + .75 * hops, around=goes, pitch=-5 * up, head=(down, left, over), rise=.35 * up, wings=(0, .06 + .40 * hops, -20 + 40 * hops), slosh=(4 * hops * wave(5 * t), 7 * hops * wave(4 * t)),
                    shoot=(5 * wave(t), 20 * hops * wave(3 * t) + .6 * over), tail=(8 * up, 10 * up * wave(5 * t)), feet=feet, stands=ways, shut=blinks(u, .47))
    r.move('looks_back', 2.6, (looks_back, 96))

    def listens(u):
        """The side of its head lies against the jar, and it does not move at all. Nobody answers. It listens once more, and then it looks up at her."""
        t = 5.2 * u
        down, left, over, lies = held(t, (0, (LOOKS, 0, 0, 0)), (.30, (LOOKS + 6, -30, 0, .2)), (.70, (-2, -84, -10, 1)), (2.95, (-2, -70, -2, .72)), (3.35, (-2, -86, -13, 1.05)), (4.25, (LOOKS - 11, 0, 0, 0)), (4.70, (LOOKS - 11, 0, -14, 0)), quick=.24)
        air = .5 - .5 * np.cos(2 * np.pi * t / 1.7)
        return pose(r, high=.10 * lies + .04 * air, ahead=.55 * lies, pitch=11 * lies, head=(down, left, over), rise=.10, out=.85 * lies, wings=(0, .04 + .03 * air, -24), shoot=(6 * lies, 6 * lies), tail=(4 * lies, 0), slosh=(1.5 * (1 - lies), 0), flows=15,
                    feet=((-.25 * lies, 0, 18 * max(lies, 0)), (.45 * lies, 0, 0)), shut=max(.55 * bump(1.0, 1.5, 2.75, 2.95, t), blinks(u, .86)))
    r.move('listens', 5.2, (listens, 156))

    # At the fire it sits beside her. Out there something digs: it looks there, and then up at her. Where that is the game knows, so both look straight ahead, and it turns its head.
    def sits(t, down, over, tall, lasts):
        air = .5 - .5 * np.cos(2 * np.pi * t / lasts * 2)
        return dict(high=-.95 - r.legs_ + .45 * tall + .07 * air, head=(down, 0, over), rise=-.75 + 1.35 * tall + .08 * air, wings=(0, .03 + .04 * air, -25), slosh=(1.2 * wave(2 * t / lasts), 0), feet=((.9, 0, 0),) * 2)

    def hears(u):
        """Tall and quite still. Only its head leans, now with one ear out there and now with the other one."""
        t = 3.6 * u
        over, tall = held(t, (0, (13, 1)), (1.60, (-15, .95)), (3.40, (13, 1)))
        return pose(r, **sits(t, LOOKS + 10, over, tall, 3.6), shoot=(-5, -.5 * over), tail=(0, 0), shut=blinks(u, .39, .88))
    r.move('hears', 3.6, (hears, 108), loop=True)

    def asks(u):
        """Up at her: have you heard that, too?"""
        t = 2.8 * u
        over, tall = held(t, (0, (-13, .7)), (1.30, (14, .8)), (2.62, (-13, .7)))
        return pose(r, **sits(t, LOOKS - 13, over, tall, 2.8), shoot=(6 * wave(2 * u), 9 * wave(u, .1)), tail=(8, 14 * bump(.50, .54, .66, .72, u) * wave(6 * t)), shut=blinks(u, .22, .80))
    r.move('asks', 2.8, (asks, 84), loop=True)

    def pulls(u):
        """It has the grass of somebody in its beak and leans back with all its weight, and that one moves a little. Then its feet come after it, and it looks up at her and does not let go."""
        hard, slides, asks = bump(.04, .30, .50, .60, u), soft(.30, .52, u), bump(.56, .62, .68, .74, u)
        behind = PULLS * (slides - soft(.74, .94, u))      # While its feet come after it the rules move it by as much (small_one.cpp).
        feet = []
        for begins in (.74, .84):
            comes, goes = soft(begins, begins + .10, u), soft(.74, .94, u)
            feet.append((.75 + PULLS * (goes - comes), .9 * wave((u - begins) / .20) if begins < u < begins + .10 else 0, 0))
        quivers = hard * (1 - .6 * slides) * wave(26 * u)
        return pose(r, high=-.35 - .30 * r.legs_ - .35 * hard, ahead=-.25 - .75 * hard - behind, pitch=-6 - 25 * hard + .9 * quivers, tilt=2.2 * quivers, head=(-4 + 25 * hard - 10 * asks, 0, 9 * asks + 2 * quivers), rise=-.35 - .25 * hard, out=.3 + .75 * hard,
                    wings=(0, .12 + .42 * hard, -30 + 12 * hard + 9 * quivers), shoot=(-16 * hard, 8 * quivers), tail=(-16 * hard, 5 * quivers), slosh=(3 * quivers, 3 * quivers), flows=16, feet=feet, shut=max(.15 * hard, blinks(u, .66)))
    r.move('pulls', 2.4, (pulls, 72), loop=True)

    def sleeps(u):
        """With water in its dent, so its head stays level even now."""
        air = .5 - .5 * np.cos(2 * np.pi * u)
        return pose(r, high=-.95 - r.legs_ + .18 * air, head=(-13, 0, 7), rise=-.95 + .22 * air, wings=(0, .05 * air, -25), slosh=(1.5 * wave(u), 0), shoot=(20, 26 + 5 * air), tail=(-8 + 6 * air, 0), feet=((.9, 0, 0),) * 2, shut=1)
    r.move('sleeps', 3.6, (sleeps, 24), loop=True)

    # Dry, it is a piece of the heath. This one does not breathe.
    r.move('lies', 1, (lambda u: pose(r, **curled(r)), 1), loop=True)

    def wakes(u):
        """The sip runs in, it trembles, and its head comes out. The earth falls off the left half of its face, and that eye opens and looks at her. Only then it shakes the rest off, and gets up."""
        lies = curled(r)
        k, looks, gets_up = soft(.19, .31, u), soft(.40, .47, u), soft(.80, .90, u)
        trembles, shakes = bump(.14, .20, .24, .30, u), bump(.61, .65, .72, .77, u)
        mixed = {name: lies[name] + (b - lies[name]) * k for name, b in dict(high=-.8 - r.legs_, rise=-.35, out=0, tilt=0).items()}
        up, aside, over = (a + (b - a) * k for a, b in zip(lies['head'], (-32, -34, 0)))
        rolls = wave(19 * u)
        return pose(r, high=mixed['high'] + gets_up * (.62 + r.legs_ + .4 * bump(.83, .87, .90, .96, u)), rise=mixed['rise'] + .35 * gets_up, out=mixed['out'], tilt=mixed['tilt'] + 9 * shakes * rolls + 1.6 * trembles * wave(42 * u), around=10 * shakes * wave(19 * u, .15),
                    head=(up - 9 * looks, aside * (1 - 1.4 * soft(.66, .77, u)) * (1 - gets_up) + 2 * trembles * wave(41 * u), over + 8 * looks * (1 - gets_up) + 10 * shakes * wave(19 * u, .25) + 10 * bump(.91, .95, .985, 1, u)),
                    wings=((.16 * (1 - k), .10 * (1 - k) + .45 * shakes, 24 * rolls * shakes, TUCKS), (0, .45 * shakes, -24 * rolls * shakes)),
                    slosh=(9 * bump(.04, .07, .14, .21, u) * wave(14 * u), 8 * shakes * wave(13 * u)), shoot=(14 * shakes * wave(13 * u), 20 * shakes * wave(19 * u, .3)), tail=(-20 * (1 - k) + 6 * k, 14 * (1 - k) + 22 * shakes * wave(19 * u, .4)),
                    feet=((-.3 * (1 - gets_up), 0, 0),) * 2, shut=(1 - soft(.385, .43, u) + bump(.515, .525, .53, .545, u) + .8 * shakes, 1 - soft(.76, .80, u)), blown=(.35 * shakes * wave(19 * u, .35), .22 * shakes, 0))
    r.move('wakes', 4.8, (wakes, 184))


def dusty(look, colour, much):
    grey, own = np.array(look['dust'], float), np.array(colour, float)
    return tuple(int(min(v, 255)) for v in own * (1 - much) + grey * (.55 + .45 * own.mean() / 140) * much)


def run(look, dust=0):
    """From black over gold to white, under so much dust"""
    return [(place, dusty(look, colour, dust * .86)) for place, colour in look['run']]


def on_run(stops, places):
    return [tuple(float(np.interp(p, [q for q, _ in stops], [c[k] for _, c in stops])) for k in range(3)) for p in places]


def colours(look, dust=0):
    """Its inks, under so much dust, and after them the steps of that run."""
    return [dusty(look, look['ink'][name], dust * (0 if name in ('eye', 'glint', 'water', 'shallow') else dict(shoot=.5, leaf=.5).get(name, .86))) for name in NAMES] + on_run(run(look, dust), np.linspace(0, 1, UNDER))


def put(chick, folder, dust=0):
    for name_, picture in zip(('colour', 'shape'), pictures(colours(chick.look, dust), run(chick.look, dust))):
        clay.png(folder / f'small-{name_}.png', picture)
    write(chick, folder / 'small.glb', 'small')


if __name__ == '__main__':
    chick = made()
    if len(sys.argv) < 2:
        put(chick, clay.TO)
    else:
        from PIL import Image

        import look
        corners, quads_, normal_, much_, ink_ = chick.body()
        ink_ = np.where(ink_ < RUN, ink_, ink_ - RUN + len(NAMES) + UNDER)

        def seen(move, part, turned, large=15, steep=56):
            look.STEEP = steep
            poses = next(m['poses'] for m in chick.moves if m['name'] == move)
            places_, way_ = look.bent_to(chick, chick.body(), poses[round(part * (len(poses) - 1))])
            stays = ~np.isin(ink_[quads_[:, 0]], [I[name] for name in (('water', 'shallow', 'glint') if move == 'lies' else ())])
            return look.picture(places_, quads_[stays], way_, ink_, turned, large, (15, 14), .70, palette=np.array(colours(chick.look, move == 'lies') + on_run(run(chick.look, move == 'lies'), np.linspace(0, 1, STEPS)), float))
        rows = [[('stands', 0, t, 24, 12) for t in (0, 45, 90, 180)], [('stands', 0, t, 24) for t in (0, 45, 90, 180)], [('lies', 0, 20, 24), ('lies', 0, 120, 24), ('sleeps', .5, 20, 24), ('braces', .2, 30, 24)],
                [('walks', .4, 45, 24), ('runs', .2, 45, 24), ('gives', .4, 60, 24), ('wakes', .5, 20, 24)]]
        Image.fromarray(np.vstack([np.hstack([seen(*one) for one in row]) for row in rows])).save(pathlib.Path(sys.argv[1]))
