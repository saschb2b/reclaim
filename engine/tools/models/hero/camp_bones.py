"""What the skeletons of everybody at the camp share: a spine, a head with two more faces, two arms whose hands open and close, and two legs. Places are as in body.Person, and at rest each of them stands as
in their POSES['neutral']. Okka's skirt has bones of its own (okka_bones.py)."""
import math

import numpy as np

import hands
from bones import about, shortest
from her_bones import HIDDEN, SIDE
from ways import frame, smooth, unit, vec

BODY = [('root', None), ('hips', 'root'), ('waist', 'hips'), ('chest', 'waist'), ('head', 'chest'), ('glad', 'head'), ('shut', 'head'),
        *[(n + e, o if o == 'chest' else o + e) for e in ('_r', '_l') for n, o in (('cap', 'chest'), ('arm', 'cap'), ('fore', 'arm'), ('hand', 'fore'), ('finger', 'hand'), ('tip', 'finger'), ('thumb', 'hand'))],
        *[(n + e, o if o == 'hips' else o + e) for e in ('_r', '_l') for n, o in (('leg', 'hips'), ('shin', 'leg'), ('foot', 'shin'))]]


AROUND = ('front', 'left', 'behind', 'right')
RINGS = [*[(f'lap {n}', 'hips') for n in AROUND], *[(f'hem {n}', f'lap {n}') for n in AROUND]]


def on_skirt(r, a, lap=.16, knee=.52):
    """How much of each place on a skirt or a cloak hangs on the hips, on each bone round the thighs and on each round the hem. Three at most. `a`: 0 to 1 round somebody, beginning in front, then to the left.
    `lap` and `knee`: so far down it goes with the thighs, and there with the shins."""
    x = (a * 4) % 4
    j, t = x.astype(int) % 4, x % 1
    out, rows = np.zeros((len(r), 9)), np.arange(len(r))
    s = smooth(.02, lap + .10, r)
    u = smooth(knee - .16, knee + .16, r)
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
    bones, grown = BODY, ('glad', 'shut')

    def __init__(self, of):
        self.of, self.names = of, [n for n, _ in self.bones]
        self.parents = [self.names.index(p) if p else -1 for _, p in self.bones]
        self.rest = None
        self.rest = self.joints(of.POSES['neutral'])
        self.at_rest = np.array([self.rest[n][0] for n in self.names])

    def joints(self, p):
        """Of every bone its joint and its directions."""
        return self.body(self.of.person(p))

    def body(self, w):
        first = self.rest is None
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
            along = unit(l['ankle'] - l['hip'])  # the way that the knee points, at right angles to the leg, or a thigh turns over
            ahead = l['pole'] - along * (l['pole'] @ along)
            out['leg' + e], out['shin' + e] = (l['hip'], frame(l['knee'] - l['hip'], ahead)), (l['knee'], frame(l['ankle'] - l['knee'], ahead))
            out['foot' + e] = l['ankle'], np.stack([np.cross(l['way'], l['up']), l['way'], l['up']], axis=1)
        return out

    def rings(self, out, cloth, rows, column, seat, flat=.42):
        """Four bones round the thighs and four round the hem of something that hangs from somebody: `cloth` is it at rest, `rows` how far down both rings lie, and `column` gives the place in a row for 0 to 1
        round somebody. Before and behind they lie between both legs, so the cloth is a lap for whoever sits and a bell for whoever stands. `seat`: how high both rings are at least then, and how far out. `flat`: how much nearer to the thighs the cloth lies then."""
        first = self.rest is None
        for row, bone in zip(rows, ('leg', 'shin')):
            k = round(row * (len(cloth) - 1))
            for j, name in enumerate(AROUND):
                full, at = ('lap ' if bone == 'leg' else 'hem ') + name, cloth[k, column(j / 4)]
                if first:
                    out[full] = at, np.eye(3)
                    continue
                ways = {s: out[bone + SIDE[s]][1] @ self.rest[bone + SIDE[s]][1].T for s in (1, -1)}
                goes = {s: out[bone + SIDE[s]][0] + ways[s] @ (at - self.rest[bone + SIDE[s]][0]) for s in (1, -1)}
                if j % 2:  # beside somebody
                    s = 1 if j == 1 else -1
                    turned, now = ways[s], goes[s]
                else:
                    turned, now = between_ways(ways[1], ways[-1], .5), (goes[1] + goes[-1]) / 2
                # A lap is flat: the cloth lies on the thighs then, and does not stand off them as it does from somebody who stands
                sits = smooth(.30, .95, -(turned @ vec(0, 0, -1))[1])
                if bone == 'leg' and sits > 0:
                    middle = (out['leg_l'][0] + out['leg_r'][0] + out['shin_l'][0] + out['shin_r'][0]) / 4
                    off = (now - middle) @ (turned @ vec(0, 1, 0)) * (turned @ vec(0, 1, 0))
                    now = now - off * flat * sits
                # Behind somebody it stays where it was, and hangs over the seat
                stays = (0, .55, 1, .55)[j] * sits
                if stays > 0:
                    ways = out['hips'][1] @ self.rest['hips'][1].T
                    hangs = out['hips'][0] + ways @ (at - self.rest['hips'][0])
                    low, wide = seat[bone]
                    off = hangs - out['hips'][0]
                    off[2] = 0
                    hangs = out['hips'][0] + off * max(wide / np.linalg.norm(off), 1) + vec(0, 0, max(hangs[2], low) - out['hips'][0][2])
                    now, turned = now + (hangs - now) * stays, between_ways(turned, ways, stays)
                out[full] = now, turned

    def sizes(self, p):
        """Of the bones in `grown`."""
        shows = p.get('shows', {})
        return [HIDDEN + (1 - HIDDEN) * shows.get(n, 0) for n in ('glad', 'shut')]

    def pose(self, p):
        now = self.joints(p)
        return np.array([now[n][1] @ self.rest[n][1].T for n in self.names]), np.array([now[n][0] for n in self.names]), self.sizes(p)

    def local(self, turns, places):
        r, t = turns.copy(), places.copy()
        for i, parent in enumerate(self.parents):
            if parent >= 0:
                r[i], t[i] = turns[parent].T @ turns[i], turns[parent].T @ (places[i] - places[parent])
        return r, t


class Shares:
    """Of each corner of a light model how much every bone has of it."""

    def __init__(self, skeleton, light):
        self.skeleton, self.rest, self.names, self.q, self.light = skeleton, skeleton.rest, skeleton.names, light.places, light
        self.of = np.full(len(self.q), -1)
        self.of[light.triangles.reshape(-1)] = np.repeat(light.group, 3)
        self.out = np.zeros((len(self.q), len(self.names)))

    def joint(self, name):
        return self.rest[name][0]

    def give(self, who, bone, much):
        np.add.at(self.out, (who, self.names.index(bone)), much)

    def group(self, *names):
        return np.flatnonzero(np.isin(self.of, [i for i, n in enumerate(self.light.names) if n in names]))

    def spine(self, who, share=1.0):
        low, high = self.joint('hips'), self.joint('chest')
        t = smooth(0, 1, (self.q[who] - low) @ (high - low) / ((high - low) @ (high - low))) * 2
        self.give(who, 'hips', np.clip(1 - t, 0, 1) * share), self.give(who, 'waist', (1 - np.abs(t - 1)) * share), self.give(who, 'chest', np.clip(t - 1, 0, 1) * share)

    def limb(self, who, names, share, zones):
        ends, left = [self.joint(n) for n in names], np.ones(len(who)) * share
        for i in range(len(names) - 1):
            before = unit(ends[i + 1] - ends[i])
            after = unit((ends[i + 2] if i + 2 < len(ends) else 2 * ends[i + 1] - ends[i]) - ends[i + 1])
            on = smooth(-zones[i], zones[i], (self.q[who] - ends[i + 1]) @ unit(before + after))
            self.give(who, names[i], left * (1 - on))
            left = left * on
        self.give(who, names[-1], left)

    def head(self, *stiff):
        """The face goes over into the neck, and all that is `stiff` is fastened to the head."""
        who = self.group('face', 'breast')
        on = smooth(-1.5, .35, (self.q[who] - self.joint('head')) @ self.rest['head'][1][:, 2])
        self.give(who, 'head', on), self.give(who, 'chest', 1 - on)
        self.give(self.group(*stiff), 'head', 1.0), self.give(self.group('glad'), 'glad', 1.0), self.give(self.group('shut'), 'shut', 1.0)

    def sleeves(self, who, far=2.5, wide=(2.0, 1.25)):
        """What of a jacket goes with both arms. Gives what is left for the spine. `far`: where a sleeve has left the body, and `wide`: how thick it is at most before that."""
        left = np.ones(len(who))
        for s in (-1, 1):
            e = SIDE[s]
            shoulder, elbow = self.joint('cap' + e), self.joint('fore' + e)
            way = unit(elbow - shoulder)
            along = (self.q[who] - shoulder) @ way
            beside = np.linalg.norm(self.q[who] - shoulder - along[:, None] * way, axis=1)
            on = smooth(-.85, .95, along) * np.where(along > far, 1, smooth(*wide, beside)) * (beside < wide[0] + .5) * (((self.q[who] - self.joint('chest')) @ self.rest['chest'][1][:, 0]) * s > .9)
            turns = smooth(.50, 2.9, along)
            self.give(who, 'cap' + e, on * (1 - turns))
            self.limb(who, ['arm' + e, 'fore' + e], on * turns, (.45,))
            left = left - on
        return left.clip(0)

    def arms(self):
        for s in (-1, 1):
            who, e = self.group(f'arm{s}'), SIDE[s]
            first, second, thumb = hands.shares(hands.BARE, (self.q[who] - self.rest['palm' + e][0]) @ self.rest['hand' + e][1] / self.rest['palm' + e][1])
            self.give(who, 'finger' + e, first), self.give(who, 'tip' + e, second), self.give(who, 'thumb' + e, thumb)
            self.limb(who, ['arm' + e, 'fore' + e, 'hand' + e], 1 - first - second - thumb, (.60, .40))

    def boots(self):
        for s in (-1, 1):
            who, e = self.group(f'boot{s}'), SIDE[s]
            high = (self.q[who] - self.joint('foot' + e)) @ self.rest['foot' + e][1][:, 2]
            on, over = smooth(.30, 1.35, high), smooth(-.6, .6, (self.q[who] - self.joint('shin' + e))[:, 2])
            self.give(who, 'foot' + e, 1 - on), self.give(who, 'shin' + e, on * (1 - over)), self.give(who, 'leg' + e, on * over)

    def whole(self):
        """Three bones for a corner at most, and all of it together is 1."""
        least = np.sort(self.out, axis=1)[:, -3][:, None]
        out = np.where(self.out >= least, self.out, 0).clip(0)
        lost = np.flatnonzero((out.sum(axis=1) < 1e-6) & (self.of >= 0))
        assert not len(lost), f'{len(lost)} corners without a bone, in {sorted({self.light.names[i] for i in self.of[lost]})}'
        out[self.of < 0, 0] = 1
        return out / np.maximum(out.sum(axis=1, keepdims=True), 1e-9)
