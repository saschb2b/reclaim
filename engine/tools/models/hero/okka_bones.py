"""Okka's skeleton. Both hands open and close, and her skirt goes with her legs: four bones round her thighs and four round its hem. Before and behind they lie between both legs, so the cloth is a lap when
she sits and a bell when she stands. Her apron hangs on the same bones at the same places. Places are as in body.Person. At rest she stands as in okka.POSES['neutral']."""
import math

import numpy as np

import hands
import okka
from bones import about, shortest
from her_bones import HIDDEN, SIDE, nearest
from ways import frame, smooth, unit, vec

AROUND = ('front', 'left', 'behind', 'right')
SMALL = .02  # a spoon that she does not hold
GROWN = 'glad', 'shut', 'spoon'
BONES = [('root', None), ('hips', 'root'), ('waist', 'hips'), ('chest', 'waist'), ('head', 'chest'), ('glad', 'head'), ('shut', 'head'),
         *[(n + e, o if o == 'chest' else o + e) for e in ('_r', '_l') for n, o in (('cap', 'chest'), ('arm', 'cap'), ('fore', 'arm'), ('hand', 'fore'), ('finger', 'hand'), ('tip', 'finger'), ('thumb', 'hand'))],
         *[(n + e, o if o == 'hips' else o + e) for e in ('_r', '_l') for n, o in (('leg', 'hips'), ('shin', 'leg'), ('foot', 'shin'))],
         *[(f'lap {n}', 'hips') for n in AROUND], *[(f'hem {n}', f'lap {n}') for n in AROUND], ('spoon', 'hand_r'),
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


class Skeleton:
    names, parents, grown = NAMES, PARENTS, GROWN

    def __init__(self, of=None):
        self.rest = None
        w = okka.person(okka.POSES['neutral'])
        self.skirt = okka.skirt_as(w)
        self.rest = self.joints(okka.POSES['neutral'])
        self.at_rest = np.array([self.rest[n][0] for n in NAMES])

    def joints(self, p):
        """Of every bone its joint and its directions."""
        w, first = okka.person(p), self.rest is None
        out = {'root': (vec(0, 0, 0), np.eye(3)), 'hips': (w.places[0], w.frames[0]), 'waist': (w.places[12], w.frames[12]), 'chest': (w.places[24], w.frames[24]), 'head': (w.head_at, w.head_ways)}
        out['glad'] = out['shut'] = w.head_at + w.head_ways @ vec(0, .05, .42) * w.b['head'], w.head_ways
        for s in (-1, 1):
            a, l, e = w.arms[s], w.legs[s], SIDE[s]
            u, f = unit(a['elbow'] - a['shoulder']), unit(a['wrist'] - a['elbow'])
            hinge = unit(np.cross(u, f))
            upper, fore = (np.stack([hinge, np.cross(way, hinge), way], axis=1) for way in (u, f))
            chest = w.ways(19.75)
            held = np.eye(3) if first else chest @ self.rest['chest at' + e].T
            out['cap' + e] = a['shoulder'], np.eye(3) if first else shortest(held @ self.rest['arm' + e][1][:, 2], u) @ held
            out['chest at' + e] = chest
            b = a['ways'][:, 1]
            twist = math.atan2(b @ -fore[:, 0], b @ fore[:, 1])
            if not first:  # the wrist turns the forearm
                twist = (twist - self.rest['twist' + e] + math.pi) % (2 * math.pi) - math.pi
                fore = fore @ about((0, 0, 1), twist / 2)
            out['twist' + e] = twist
            out['arm' + e], out['fore' + e], out['hand' + e] = (a['shoulder'], upper), (a['elbow'], fore), (a['wrist'], a['ways'])
            out['palm' + e] = a['at'], a['big']
            for name, (at, turned) in zip(('finger', 'tip', 'thumb'), hands.joints(hands.BARE, a['closed'])):
                out[name + e] = a['at'] + a['ways'] @ at * a['big'], a['ways'] @ turned
            along = unit(l['ankle'] - l['hip'])  # the way that the knee points, at right angles to her leg, or her thigh turns over
            ahead = l['pole'] - along * (l['pole'] @ along)
            out['leg' + e], out['shin' + e] = (l['hip'], frame(l['knee'] - l['hip'], ahead)), (l['knee'], frame(l['ankle'] - l['knee'], ahead))
            out['foot' + e] = l['ankle'], np.stack([np.cross(l['way'], l['up']), l['way'], l['up']], axis=1)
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

    def pose(self, p):
        now = self.joints(p)
        turns = np.array([now[n][1] @ self.rest[n][1].T for n in NAMES])
        shows = p.get('shows', {})
        return turns, np.array([now[n][0] for n in NAMES]), [*[HIDDEN + (1 - HIDDEN) * shows.get(n, 0) for n in ('glad', 'shut')], max(p.get('spoon', 0), SMALL)]

    def weights(self, light):
        return weights(self, light)

    def local(self, turns, places):
        r, t = turns.copy(), places.copy()
        for i, parent in enumerate(PARENTS):
            if parent >= 0:
                r[i], t[i] = turns[parent].T @ turns[i], turns[parent].T @ (places[i] - places[parent])
        return r, t


def weights(skeleton, light):
    """Of each corner how much every bone has of it."""
    q, rest = light.places, skeleton.rest
    of = np.full(len(q), -1)
    of[light.triangles.reshape(-1)] = np.repeat(light.group, 3)
    out = np.zeros((len(q), len(NAMES)))
    joint = lambda name: rest[name][0]
    give = lambda who, bone, much: np.add.at(out, (who, NAMES.index(bone)), much)
    group = lambda *names: np.flatnonzero(np.isin(of, [i for i, n in enumerate(light.names) if n in names]))

    def spine(who, share=1.0):
        low, high = joint('hips'), joint('chest')
        t = smooth(0, 1, (q[who] - low) @ (high - low) / ((high - low) @ (high - low))) * 2
        give(who, 'hips', np.clip(1 - t, 0, 1) * share), give(who, 'waist', (1 - np.abs(t - 1)) * share), give(who, 'chest', np.clip(t - 1, 0, 1) * share)

    def limb(who, names, share, zones):
        ends, left = [joint(n) for n in names], np.ones(len(who)) * share
        for i in range(len(names) - 1):
            before = unit(ends[i + 1] - ends[i])
            after = unit((ends[i + 2] if i + 2 < len(ends) else 2 * ends[i + 1] - ends[i]) - ends[i + 1])
            on = smooth(-zones[i], zones[i], (q[who] - ends[i + 1]) @ unit(before + after))
            give(who, names[i], left * (1 - on))
            left = left * on
        give(who, names[-1], left)
    up = rest['head'][1][:, 2]
    who = group('face', 'breast')
    on = smooth(-1.5, .35, (q[who] - joint('head')) @ up)
    give(who, 'head', on), give(who, 'chest', 1 - on)
    give(group('hair', 'scarf', 'knot'), 'head', 1.0), give(group('glad'), 'glad', 1.0), give(group('shut'), 'shut', 1.0), give(group('spoon'), 'spoon', 1.0)
    give(group('bow'), 'hips', 1.0)
    for s in (-1, 1):
        who, e = group(f'end{s}'), SIDE[s]
        first, second = joint('end' + e), joint('tip of end' + e)
        way = unit(second - first)
        begins, goes = smooth(-.1, .9, (q[who] - first) @ way), smooth(-.9, .9, (q[who] - second) @ way)
        give(who, 'head', 1 - begins), give(who, 'end' + e, begins * (1 - goes)), give(who, 'tip of end' + e, begins * goes)
    who = group('dress')
    left = np.ones(len(who))
    for s in (-1, 1):
        e = SIDE[s]
        shoulder, elbow = joint('cap' + e), joint('fore' + e)
        way = unit(elbow - shoulder)
        along = (q[who] - shoulder) @ way
        beside = np.linalg.norm(q[who] - shoulder - along[:, None] * way, axis=1)
        on = smooth(-.85, .95, along) * np.where(along > 2.5, 1, smooth(2.0, 1.25, beside)) * (beside < 2.5) * (((q[who] - joint('chest')) @ rest['chest'][1][:, 0]) * s > .9)
        turns = smooth(.50, 2.9, along)
        give(who, 'cap' + e, on * (1 - turns))
        limb(who, ['arm' + e, 'fore' + e], on * turns, (.45,))
        left = left - on
    spine(who, left.clip(0))
    for s in (-1, 1):
        who, e = group(f'arm{s}'), SIDE[s]
        first, second, thumb = hands.shares(hands.BARE, (q[who] - rest['palm' + e][0]) @ rest['hand' + e][1] / rest['palm' + e][1])
        give(who, 'finger' + e, first), give(who, 'tip' + e, second), give(who, 'thumb' + e, thumb)
        limb(who, ['arm' + e, 'fore' + e, 'hand' + e], 1 - first - second - thumb, (.60, .40))
        who = group(f'boot{s}')
        high = (q[who] - joint('foot' + e)) @ rest['foot' + e][1][:, 2]
        on, over = smooth(.30, 1.35, high), smooth(-.6, .6, (q[who] - joint('shin' + e))[:, 2])
        give(who, 'foot' + e, 1 - on), give(who, 'shin' + e, on * (1 - over)), give(who, 'leg' + e, on * over)
    for name in ('skirt', 'apron'):
        who = group(name)
        row, column, _ = nearest(q[who], skeleton.skirt)
        out[np.ix_(who, [NAMES.index('hips'), *[NAMES.index(f'{k} {n}') for k in ('lap', 'hem') for n in AROUND]])] = on_skirt(row / (skeleton.skirt.shape[0] - 1), column / skeleton.skirt.shape[1])
    least = np.sort(out, axis=1)[:, -3][:, None]
    out = np.where(out >= least, out, 0).clip(0)
    lost = np.flatnonzero((out.sum(axis=1) < 1e-6) & (of >= 0))
    assert not len(lost), f'{len(lost)} corners without a bone, in {sorted({light.names[i] for i in of[lost]})}'
    out[of < 0, 0] = 1
    return out / np.maximum(out.sum(axis=1, keepdims=True), 1e-9)
