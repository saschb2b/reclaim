"""Okka's skeleton. Both hands open and close, and her skirt goes with her legs: four bones round her thighs and four round its hem. Before and behind they lie between both legs, so the cloth is a lap when
she sits and a bell when she stands. Her apron hangs on the same bones at the same places. Places are as in body.Person. At rest she stands as in okka.POSES['neutral']."""
import math

import numpy as np

import okka
import camp_bones
from bones import shortest
from camp_bones import BODY, Shares
from her_bones import SIDE, nearest
from ways import smooth, unit, vec

AROUND = ('front', 'left', 'behind', 'right')
SMALL = .02  # a spoon that she does not hold
BONES = [*BODY, *[(f'lap {n}', 'hips') for n in AROUND], *[(f'hem {n}', f'lap {n}') for n in AROUND], ('spoon', 'hand_r'),
         *[(n + e, o if o == 'head' else o + e) for e in ('_r', '_l') for n, o in (('end', 'head'), ('tip of end', 'end'))]]
NAMES = [n for n, _ in BONES]
PARENTS = [NAMES.index(p) if p else -1 for _, p in BONES]
SEAT = dict(leg=(4.1, 3.9), shin=(1.0, 4.5))  # when she sits, how high both rings of her skirt are at least, and how far from her middle: wider than a stump
LAP, KNEE = .16, .52  # so far down the skirt it goes with her thighs, and there with her shins


def on_skirt(r, a):
    """How much of each place on the skirt hangs on her hips, on each bone round her thighs and on each round the hem. Three at most. `a`: 0 to 1 round her, beginning in front, then to her left."""
    x = (a * 4) % 4
    j, t = x.astype(int) % 4, x % 1
    out, rows = np.zeros((len(r), 9)), np.arange(len(r))
    s = smooth(.02, LAP + .10, r)
    u = smooth(KNEE - .16, KNEE + .16, r)
    upper = u <= 0
    np.add.at(out, (rows[upper], 0), (1 - s)[upper])
    for k, much in ((j, 1 - t), ((j + 1) % 4, t)):
        np.add.at(out, (rows[upper], 1 + k[upper]), (s * much)[upper])
    low = ~upper
    first = u + t < 1
    for who, corners in ((low & first, ((0, 0, 1 - u - t), (1, 0, u), (0, 1, t))), (low & ~first, ((1, 1, u + t - 1), (1, 0, 1 - t), (0, 1, 1 - u)))):
        for down, beside, much in corners:
            np.add.at(out, (rows[who], 1 + 4 * down + (j[who] + beside) % 4), much[who])
    return out


def between_ways(one, two, much):
    u, _, v = np.linalg.svd(one * (1 - much) + two * much)
    return u @ np.diag([1, 1, np.sign(np.linalg.det(u @ v))]) @ v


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
        for row, bone in ((.34, 'leg'), (.92, 'shin')):
            k = round(row * (len(self.skirt) - 1))
            for j, name in enumerate(AROUND):
                full, at = ('lap ' if bone == 'leg' else 'hem ') + name, self.skirt[k, j * 24]
                if first:
                    out[full] = at, np.eye(3)
                    continue
                ways = {s: out[bone + SIDE[s]][1] @ self.rest[bone + SIDE[s]][1].T for s in (1, -1)}
                goes = {s: out[bone + SIDE[s]][0] + ways[s] @ (at - self.rest[bone + SIDE[s]][0]) for s in (1, -1)}
                if j % 2:  # beside her
                    s = 1 if j == 1 else -1
                    turned, now = ways[s], goes[s]
                else:
                    turned, now = between_ways(ways[1], ways[-1], .5), (goes[1] + goes[-1]) / 2
                # A lap is flat: the cloth lies on her thighs then, and does not stand off them as it does from a standing woman
                sits = smooth(.30, .95, -(turned @ vec(0, 0, -1))[1])
                if bone == 'leg' and sits > 0:
                    middle = (out['leg_l'][0] + out['leg_r'][0] + out['shin_l'][0] + out['shin_r'][0]) / 4
                    off = (now - middle) @ (turned @ vec(0, 1, 0)) * (turned @ vec(0, 1, 0))
                    now = now - off * .42 * sits
                # Behind her it stays where it was, and hangs over whatever she sits on
                stays = (0, .55, 1, .55)[j] * sits
                if stays > 0:
                    ways = out['hips'][1] @ self.rest['hips'][1].T
                    hangs = out['hips'][0] + ways @ (at - self.rest['hips'][0])
                    low, wide = SEAT[bone]
                    off = hangs - out['hips'][0]
                    off[2] = 0
                    hangs = out['hips'][0] + off * max(wide / np.linalg.norm(off), 1) + vec(0, 0, max(hangs[2], low) - out['hips'][0][2])
                    now, turned = now + (hangs - now) * stays, between_ways(turned, ways, stays)
                out[full] = now, turned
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
        of.out[np.ix_(who, [NAMES.index('hips'), *[NAMES.index(f'{k} {n}') for k in ('lap', 'hem') for n in AROUND]])] = on_skirt(row / (skeleton.skirt.shape[0] - 1), column / skeleton.skirt.shape[1])
    return of.whole()
