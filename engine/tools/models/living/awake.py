"""What Tussock and Last sip have in common once they are awake: one soft skin over their lumps, in shades that go from dark to pale, and hard things of their own on it.
Both are made to their measure, then shrunk by SMALL."""
import numpy as np

import clay
from chick import on_run
from lumps import SMALL
from rig import RUN, STEPS, Rig, pictures, skin, together, write

UNDER = 24
SIDES = (('l', 1), ('r', -1))


class Awake(Rig):
    """`inks`: what is hard on it has one each. `colours`: the run from its darkest to its palest, for its skin in `under` steps and for its blades."""

    def __init__(self, name, inks, colours, seed, under=UNDER):
        super().__init__(name)
        self.names, self.inks, self.run = list(inks), list(inks.values()) + on_run(colours, np.linspace(0, 1, under)), colours
        self.under, self.dice, self.hard, self.made = under, np.random.default_rng(seed), [], None
        self.picture = (len(self.inks), True)

    def shade(self, place):
        """The ink of its skin at this place of the run"""
        return len(self.names) + np.round(np.clip(place, 0, 1) * (self.under - 1)).astype(int)

    def stone(self, bone, shape, ink, at, reach, fine, seen=None):
        """`ink`: its name, or what says for each place which one it has. `seen`: nobody sees what of it looks away from there."""
        at = np.array(at, float)
        self.hard.append((bone, shape, self.names.index(ink) if isinstance(ink, str) else ink, at - reach, at + reach, fine, seen))

    def whole(self, k=.35):
        return together([shape for _, shape, _ in self.lumps], k)

    def nearest(self, at):
        """How much each bone has of these places"""
        apart = np.stack([shape(at) for _, shape, _ in self.lumps], axis=1)
        share, much = np.exp(-(apart - apart.min(axis=1, keepdims=True)) / .38), np.zeros((len(at), len(self.bones)))
        for i, (bone, _, _) in enumerate(self.lumps):
            much[:, bone] = np.maximum(much[:, bone], share[:, i])
        return much

    @staticmethod
    def three(much, most=3):
        """No corner follows more than three bones."""
        much = much.copy()
        np.put_along_axis(much, np.argsort(-much, axis=1)[:, most:], 0, axis=1)
        much[much < .05 * much.max(axis=1, keepdims=True)] = 0
        return much / much.sum(axis=1, keepdims=True)

    def stones(self, whole):
        for bone, shape, ink, low, high, fine, seen in self.hard:
            p, q, n = skin(shape, low, high, fine)
            hidden = whole(p) < -.14 if not bone.startswith('lid') else np.zeros(len(p), bool)
            if seen is not None:
                hidden |= n @ seen < -.1
            q = q[~hidden[q].all(axis=1)]
            used, q = np.unique(q, return_inverse=True)
            yield p[used], q.reshape(-1, 4), n[used], np.eye(len(self.bones))[np.full(len(used), self.bones.index(bone))], ink(p[used], n[used]) if callable(ink) else np.full(len(used), ink)

    def put_together(self, *parts):
        """Places, quads, how they face, what they hang on and their inks, of all parts as one body"""
        out, count = [[], [], [], [], []], 0
        for p, q, n, m, c in parts:
            for to, what in zip(out, (p * SMALL, q + count, n, m, c)):
                to.append(what)
            count += len(p)
        self.made = tuple(np.concatenate(o) for o in out)
        return self.made

    def palette(self):
        return np.array(self.inks + on_run(self.run, np.linspace(0, 1, STEPS)), float)

    def seen_ink(self):
        ink = self.body()[4]
        return np.where(ink < RUN, ink, ink - RUN + len(self.inks))

    def put(self, folder, name=None):
        name = name or self.name
        for what, picture in zip(('colour', 'shape'), pictures(self.inks, self.run)):
            clay.png(folder / f'{name}-{what}.png', picture)
        write(self, folder / f'{name}.glb', name)

    def shrink(self):
        self.body()
        self.at = {name: at * SMALL for name, at in self.at.items()}
        for m in self.moves:
            m['poses'] = [(q, t * SMALL, s_, joint * SMALL, world) for q, t, s_, joint, world in m['poses']]
            m['ahead'] *= SMALL
