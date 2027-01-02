"""Okka's skeleton. Both hands open and close, and her skirt goes with her legs: four bones round her thighs and four round its hem. Before and behind they lie between both legs, so the cloth is a lap when
she sits and a bell when she stands. Her apron hangs on the same bones at the same places. Places are as in body.Person. At rest she stands as in okka.POSES['neutral']."""
import math

import numpy as np

import okka
import camp_bones
from bones import shortest
from camp_bones import BODY, RINGS, Shares, on_skirt
from her_bones import SIDE, nearest
from ways import smooth, unit, vec

SMALL = .02  # a spoon that she does not hold
BONES = [*BODY, *RINGS, ('spoon', 'hand_r'),
         *[(n + e, o if o == 'head' else o + e) for e in ('_r', '_l') for n, o in (('end', 'head'), ('tip of end', 'end'))]]
NAMES = [n for n, _ in BONES]
PARENTS = [NAMES.index(p) if p else -1 for _, p in BONES]
SEAT = dict(leg=(4.1, 3.9), shin=(1.0, 4.5))  # when she sits, how high both rings of her skirt are at least, and how far from her middle: wider than a stump


class Skeleton(camp_bones.Skeleton):
    bones, grown = BONES, ('glad', 'shut', 'spoon')

    def __init__(self, of=okka):
        self.skirt = okka.skirt_as(okka.person(okka.POSES['neutral']))
        super().__init__(of)

    def joints(self, p):
        w, first = okka.person(p), self.rest is None
        out = self.body(w)
        # The ends of her cloth hang from her head and not from her back: they go down wherever she looks, and the wind has them
        whole = None if first else w.head_ways @ self.rest['head'][1].T
        for s in (-1, 1):
            e, line = SIDE[s], okka.hangs_down(w, s)
            if first:
                out['end' + e], out['tip of end' + e], out['last' + e] = (line[0], np.eye(3)), (line[2], np.eye(3)), line[3]
                continue
            at, turned = w.head_at + whole @ (self.rest['end' + e][0] - self.rest['head'][0]), whole
            for name, after, late in (('end', 'tip of end', 0), ('tip of end', 'last', .17)):
                there = self.rest[after + e] if after == 'last' else self.rest[after + e][0]
                way = turned @ (there - self.rest[name + e][0])
                long, blows = np.linalg.norm(way), p.get('gust', 0) - late - .09 * s
                much = .16 + .13 * math.sin(2 * math.pi * blows) + .05 * math.sin(4 * math.pi * blows + 1)
                aim = unit(.45 * way / long + vec(0, 0, -.55) + (1 + 1.2 * (after == 'last')) * much * vec(.9, .35, .25))
                turned = shortest(way / long, aim) @ turned
                out[name + e] = at, turned
                at = at + turned @ (there - self.rest[name + e][0])
        out['spoon'] = out['palm_r'][0], w.arms[-1]['ways']
        self.rings(out, self.skirt, (.34, .92), lambda a: round(a * 96), SEAT)
        return out

    def sizes(self, p):
        return [*super().sizes(p), max(p.get('spoon', 0), SMALL)]

    def weights(self, light):
        return weights(self, light)


def weights(skeleton, light):
    """Of each corner how much every bone has of it."""
    of = Shares(skeleton, light)
    q, joint, give, group = of.q, of.joint, of.give, of.group
    of.head('hair', 'scarf', 'knot')
    give(group('spoon'), 'spoon', 1.0), give(group('bow'), 'hips', 1.0)
    for s in (-1, 1):
        who, e = group(f'end{s}'), SIDE[s]
        first, second = joint('end' + e), joint('tip of end' + e)
        way = unit(second - first)
        begins, goes = smooth(-.1, .9, (q[who] - first) @ way), smooth(-.9, .9, (q[who] - second) @ way)
        give(who, 'head', 1 - begins), give(who, 'end' + e, begins * (1 - goes)), give(who, 'tip of end' + e, begins * goes)
    who = group('dress')
    of.spine(who, of.sleeves(who))
    of.arms(), of.boots()
    for name in ('skirt', 'apron'):
        who = group(name)
        row, column, _ = nearest(q[who], skeleton.skirt)
        of.out[np.ix_(who, [NAMES.index('hips'), *[NAMES.index(n) for n, _ in RINGS]])] = on_skirt(row / (skeleton.skirt.shape[0] - 1), column / skeleton.skirt.shape[1])
    return of.whole()
