"""The skeleton of the woman who raised Taper, and of Taper at six (young.py): a body, a second and a third face, a hat, and the bones of the cloth. Her wrap and her skirt are worked out for every moment (her.wrap_as, her.skirt_as), and each
of their bones lies then where its piece of the cloth has gone. At rest no bone is turned: that is how she stands in the wind.

Places are as in body.Person: x to her left, y behind her, z up. She is not turned over, so what a pose calls `right` is her right."""
import math

import numpy as np

import hands
import her
import hats
from bones import about, shortest
from ways import frame, smooth, unit, vec

SIDE = {-1: '_r', 1: '_l'}
ACROSS, DOWN, ROUND = (0, .30, .60, 1), (.02, .36, .68, 1), 4  # where the bones of the wrap lie on it, and how many the hem of the skirt has
HIDDEN, GROWN = .80, ('glad', 'shut', 'hat')  # a face that she does not show lies inside her head, and a hat that she does not wear is as small as a seed in there


def bones_of(fingers=(-1,), cloth='wrap'):
    """Name and parent of each. `fingers`: which hands open and close. `cloth`: 'wrap', or 'plaits' for somebody who has those and no wrap, or 'tied' for somebody with a tuft and with
    nothing else that hangs."""
    arm = lambda e: [(n + e, o if o == 'chest' else o + e) for n, o in (('cap', 'chest'), ('arm', 'cap'), ('fore', 'arm'), ('hand', 'fore'), ('finger', 'hand'), ('tip', 'finger'), ('thumb', 'hand'))]
    return [('root', None), ('hips', 'root'), ('waist', 'hips'), ('chest', 'waist'), ('head', 'chest'), ('glad', 'head'), ('shut', 'head'), *arm('_r')[:7 if -1 in fingers else 4], *arm('_l')[:7 if 1 in fingers else 4],
            *[(n + e, o + e if o != 'hips' else o) for e in ('_r', '_l') for n, o in (('leg', 'hips'), ('shin', 'leg'), ('foot', 'shin'))],
            *[(f'skirt{i}', 'hips') for i in range(ROUND if cloth != 'tied' else 0)],
            *([(f'wrap{i}{j}', 'chest' if i < 2 else f'wrap{i - 1}{j}') for i in range(4) for j in range(4)] if cloth == 'wrap' else [('tuft', 'head')] if cloth == 'tied' else [(n + e, o if o == 'head' else o + e) for e in ('_r', '_l') for n, o in (('plait', 'head'), ('tail', 'plait'))]),
            ('hat', 'head')]


def on_net(r, c):
    """How much of each place on the wrap every one of its bones has: three at most, and nowhere a jump."""
    out = np.zeros((len(r), 16))
    y, x = np.interp(r, DOWN, range(4)), np.interp(c, ACROSS, range(4))
    i, j = np.minimum(y.astype(int), 2), np.minimum(x.astype(int), 2)
    s, t = y - i, x - j
    first = s + t < 1  # each field in two triangles
    rows = np.arange(len(r))
    for who, corners in ((first, ((0, 0, 1 - s - t), (1, 0, s), (0, 1, t))), (~first, ((1, 1, s + t - 1), (1, 0, 1 - t), (0, 1, 1 - s)))):
        for a, b, much in corners:
            np.add.at(out, (rows[who], ((i + a) * 4 + j + b)[who]), much[who])
    return out


def on_ring(r, a):
    """The same for the skirt: how much of it hangs on the hips, on her right and her left thigh, and on each bone round its hem. `a`: from 0 to 1 round her, beginning in front."""
    down = smooth(.10, .85, r)
    x = (a * ROUND) % ROUND
    i, t = x.astype(int) % ROUND, x % 1
    out = np.zeros((len(r), ROUND))
    np.add.at(out, (np.arange(len(r)), i), down * (1 - t))
    np.add.at(out, (np.arange(len(r)), (i + 1) % ROUND), down * t)
    thighs, left = (1 - down) * smooth(0, .24, r), (1 + np.clip(1.5 * np.sin(2 * math.pi * a), -1, 1)) / 2
    return 1 - down - thighs, thighs[:, None] * np.column_stack([1 - left, left]), out


def grid_of(q):
    r, c = np.meshgrid(np.linspace(0, 1, q.shape[0]), np.linspace(0, 1, q.shape[1]), indexing='ij')
    return r.ravel(), c.ravel()


def gone(before, now, much):
    """The turn and the way that take a piece of cloth nearest to where it is now (Kabsch)."""
    much = much / much.sum()
    a, b = much @ before, much @ now
    u, _, v = np.linalg.svd((before - a).T @ ((now - b) * much[:, None]))
    fix = np.diag([1, 1, np.sign(np.linalg.det(v.T @ u.T))])
    turn = v.T @ fix @ u.T
    return turn, b - turn @ a


def carried(before, now, shares, still, rounds=6):
    """How each bone of a cloth has to turn and go, so that all of them together lay it nearest to where it is now. First each for its own piece, then one after the other for what the others leave
    (as Le and Deng, Smooth Skinning Decomposition with Rigid Bones, 2012). `still`: what of it hangs on the body."""
    ways = [gone(before, now, much) for much in shares.T]
    lies = np.array([much[:, None] * (before @ turned.T + way) for much, (turned, way) in zip(shares.T, ways)])
    whole = lies.sum(axis=0) + still
    for _ in range(rounds):
        for i, much in enumerate(shares.T):
            on = much > .05
            left = now[on] - (whole[on] - lies[i][on])
            ways[i] = gone(before[on], left / much[on][:, None], much[on] ** 2)
            fresh = much[:, None] * (before @ ways[i][0].T + ways[i][1])
            whole += fresh - lies[i]
            lies[i] = fresh
    return ways


class Skeleton:
    def __init__(self, pose='stand', of=her):
        """`of`: the module that builds her."""
        self.rest, self.of = None, of
        self.fingers = getattr(of, 'FINGERS', (-1,))
        bones = bones_of(self.fingers, 'wrap' if hasattr(of, 'wrap_as') else 'plaits' if hasattr(of, 'skirt_as') else 'tied')
        self.names = [n for n, _ in bones]
        self.parents = [self.names.index(p) if p else -1 for _, p in bones]
        p = dict(of.POSES[pose])
        w = of.person(p)
        if hasattr(of, 'wrap_as'):
            self.wrap = of.wrap_as(w, p)
            self.on_wrap = on_net(*grid_of(self.wrap))
        if hasattr(of, 'skirt_as'):
            self.skirt = of.skirt_as(w, p)
            r, c = np.meshgrid(np.linspace(0, 1, self.skirt.shape[0]), np.arange(self.skirt.shape[1]) / self.skirt.shape[1], indexing='ij')
            _, self.on_thighs, self.on_skirt = on_ring(r.ravel(), c.ravel())
        self.rest = self.joints(p)
        self.at_rest = np.array([self.rest[n][0] for n in self.names])

    def joints(self, p):
        """Of every bone its joint and its directions."""
        w, first = self.of.person(p), self.rest is None
        out = {'root': (vec(0, 0, 0), np.eye(3)), 'hips': (w.places[0], w.frames[0]), 'waist': (w.places[12], w.frames[12]), 'chest': (w.places[24], w.frames[24]), 'head': (w.head_at, w.head_ways)}
        middle = w.head_at + w.head_ways @ vec(0, .05, .42) * w.b['head']
        out['glad'] = out['shut'] = middle, w.head_ways
        for s in (-1, 1):
            a, l, e = w.arms[s], w.legs[s], SIDE[s]
            u, f = unit(a['elbow'] - a['shoulder']), unit(a['wrist'] - a['elbow'])
            hinge = unit(np.cross(u, f))
            upper, fore = (np.stack([hinge, np.cross(way, hinge), way], axis=1) for way in (u, f))
            chest = w.ways(19.75)
            if first:
                out['cap' + e] = a['shoulder'], np.eye(3)
            else:  # the cap of the shoulder goes where the arm goes, but does not turn around the arm with it
                held = chest @ self.rest['chest at' + e].T
                out['cap' + e] = a['shoulder'], shortest(held @ self.rest['arm' + e][1][:, 2], u) @ held
            out['chest at' + e] = chest
            b = a['ways'][:, 1]
            twist = math.atan2(b @ -fore[:, 0], b @ fore[:, 1])
            if not first:  # the wrist turns the forearm
                twist = (twist - self.rest['twist' + e] + math.pi) % (2 * math.pi) - math.pi
                fore = fore @ about((0, 0, 1), twist / 2)
            out['twist' + e] = twist
            out['arm' + e], out['fore' + e], out['hand' + e] = (a['shoulder'], upper), (a['elbow'], fore), (a['wrist'], a['ways'])
            out['palm' + e] = a['at'], a['big']
            if s in self.fingers:
                for name, (at, turned) in zip(('finger', 'tip', 'thumb'), hands.joints(hands.BARE, a['closed'])):
                    out[name + e] = a['at'] + a['ways'] @ at * a['big'], a['ways'] @ turned
            # To where the knee really points. With a thigh that is as high as her hips the pole itself is on the wrong side of it.
            line = unit(l['ankle'] - l['hip'])
            bends = l['pole'] - line * (l['pole'] @ line)
            out['leg' + e], out['shin' + e] = (l['hip'], frame(l['knee'] - l['hip'], bends)), (l['knee'], frame(l['ankle'] - l['knee'], bends))
            out['foot' + e] = l['ankle'], np.stack([np.cross(l['way'], l['up']), l['way'], l['up']], axis=1)
        cloth = [('skirt', self.skirt, self.of.skirt_as(w, p), self.on_skirt)] if hasattr(self.of, 'skirt_as') else []
        if hasattr(self.of, 'wrap_as'):
            cloth.append(('wrap', self.wrap, self.of.wrap_as(w, p), self.on_wrap))
        else:
            out.update(self.of.plaits(w, p))
        # A hat that nobody wears hides in her head, and one that she wears sits as the pose has it
        sits = p.get('hat')
        out['hat'] = hats.on_head(w, *(sits or (0, 0, 0))) if first or sits else (middle, w.head_ways)
        for name, before, now, shares in cloth:
            before, now = before.reshape(-1, 3), now.reshape(-1, 3)
            if not first:
                goes = lambda bone: (before - self.rest[bone][0]) @ (out[bone][1] @ self.rest[bone][1].T).T + out[bone][0]
                thighs = self.on_thighs if name == 'skirt' else np.zeros((len(before), 2))
                still = (1 - shares.sum(axis=1) - thighs.sum(axis=1))[:, None] * goes('hips') + thighs[:, :1] * goes('leg_r') + thighs[:, 1:] * goes('leg_l')
                ways = carried(before, now, shares, still)
            for i in range(shares.shape[1]):
                bone = f'wrap{i // 4}{i % 4}' if name == 'wrap' else f'skirt{i}'
                if first:
                    out[bone] = shares[:, i] ** 2 @ before / (shares[:, i] ** 2).sum(), np.eye(3)
                else:
                    turned, way = ways[i]
                    out[bone] = turned @ self.rest[bone][0] + way, turned
        out['cloth'] = {name: now for name, _, now, _ in cloth}
        return out

    def pose(self, p):
        """Turns and places of all bones in space, and how large both of her other faces are."""
        now = self.joints(p)
        turns = np.array([now[n][1] @ self.rest[n][1].T for n in self.names])
        shows = p.get('shows', {})
        return turns, np.array([now[n][0] for n in self.names]), [*[HIDDEN + (1 - HIDDEN) * shows.get(n, 0) for n in ('glad', 'shut')], 1.0 if p.get('hat') else .02]

    def local(self, turns, places):
        r, t = turns.copy(), places.copy()
        for i, parent in enumerate(self.parents):
            if parent >= 0:
                r[i], t[i] = turns[parent].T @ turns[i], turns[parent].T @ (places[i] - places[parent])
        return r, t


def nearest(q, net):
    """Where on a net of cloth each of these places lies, and how far from it."""
    places = net.reshape(-1, 3)
    far = np.linalg.norm(q[:, None] - places[None], axis=2)
    at = far.argmin(axis=1)
    return at // net.shape[1], at % net.shape[1], far.min(axis=1)


def weights(skeleton, light):
    """Of each corner how much every bone has of it. `light`: light_show.Light."""
    q, rest, NAMES, k = light.places, skeleton.rest, skeleton.names, skeleton.of.BUILD['arm'][0] / her.BUILD['arm'][0]  # what follows was measured on her, and a child is smaller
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
    who = group('face', 'breast')  # her neck goes with both
    on = smooth(-1.5, .35, (q[who] - joint('head')) @ up)
    give(who, 'head', on), give(who, 'chest', 1 - on)
    give(group('hair'), 'head', 1.0), give(group('glad'), 'glad', 1.0), give(group('shut'), 'shut', 1.0), give(group('hat'), 'hat', 1.0)
    who = group('dress')
    left = np.ones(len(who))
    for s in (-1, 1):
        e = SIDE[s]
        shoulder, elbow = joint('cap' + e), joint('fore' + e)
        way = unit(elbow - shoulder)
        along = (q[who] - shoulder) @ way / k
        beside = np.linalg.norm(q[who] - shoulder - along[:, None] * way * k, axis=1) / k
        on = smooth(-.65, .85, along) * np.where(along > 2.4, 1, smooth(1.75, 1.05, beside)) * (beside < 2.3) * (((q[who] - joint('chest')) @ rest['chest'][1][:, 0]) * s > .6 * k)
        turns = smooth(.50, 2.9, along)
        give(who, 'cap' + e, on * (1 - turns))
        limb(who, ['arm' + e, 'fore' + e], on * turns, (.60 * k,))
        left = left - on
    low = smooth(-.2, 2.4, (joint('hips') - q[who]) @ rest['hips'][1][:, 2]) if not hasattr(skeleton, 'skirt') else np.zeros(len(who))  # a short jacket goes along with her thighs, each side with its own
    aside = smooth(-.75, .75, (q[who] - joint('hips')) @ rest['hips'][1][:, 0])
    give(who, 'leg_l', left.clip(0) * .7 * low * aside), give(who, 'leg_r', left.clip(0) * .7 * low * (1 - aside))
    spine(who, left.clip(0) * (1 - .7 * low))
    give(group('pouch'), 'hips', 1.0), give(group('scarf'), 'chest', 1.0)
    who = group('tuft')
    if len(who):
        on = smooth(-.2, .9, (q[who] - joint('tuft')) @ up)
        give(who, 'tuft', on), give(who, 'head', 1 - on)
    for s, name in ((-1, 'arm-1'), (1, 'arm1')):
        who, e, rests = group(name), SIDE[s], 1.0
        if s in skeleton.fingers:
            first, second, thumb = hands.shares(hands.BARE, (q[who] - rest['palm' + e][0]) @ rest['hand' + e][1] / rest['palm' + e][1])
            give(who, 'finger' + e, first), give(who, 'tip' + e, second), give(who, 'thumb' + e, thumb)
            rests = 1 - first - second - thumb
        limb(who, ['arm' + e, 'fore' + e, 'hand' + e], rests, (.60 * k, .40 * k))
        who, e = group(f'boot{s}'), SIDE[s]
        on = smooth(.30, 1.35, (q[who] - joint('foot' + e)) @ rest['foot' + e][1][:, 2])
        give(who, 'shin' + e, on), give(who, 'foot' + e, 1 - on)
        limb(group(f'leg{s}'), ['leg' + e, 'shin' + e, 'foot' + e], 1.0, (.45, .30))
        who = group(f'plait{s}')
        if len(who):
            on = smooth(-.5, .5, (q[who] - joint('tail' + e)) @ unit(joint('tail' + e) - joint('plait' + e)))
            give(who, 'plait' + e, 1 - on), give(who, 'tail' + e, on)
    who = group('skirt')
    if len(who):
        row, column, _ = nearest(q[who], skeleton.skirt)
    if not len(who):
        pass
    elif getattr(skeleton.of, 'SHORT', False):  # It ends above the knees, so her thighs carry it along, each on its side
        hips_at, hips_ways = rest['hips']
        much = .85 * smooth(.10, .95, row / (skeleton.skirt.shape[0] - 1))
        left = smooth(-.75, .75, (q[who] - hips_at) @ hips_ways[:, 0])
        give(who, 'hips', 1 - much), give(who, 'leg_l', much * left), give(who, 'leg_r', much * (1 - left))
    else:
        high, thighs, ring = on_ring(row / (skeleton.skirt.shape[0] - 1), column / skeleton.skirt.shape[1])
        give(who, 'hips', high), give(who, 'leg_r', thighs[:, 0]), give(who, 'leg_l', thighs[:, 1])
        out[np.ix_(who, [NAMES.index(f'skirt{i}') for i in range(ROUND)])] = ring
    if hasattr(skeleton, 'wrap'):
        give(group('wrap fist'), 'hand_l', 1.0), give(group('wrap knot'), 'chest', 1.0)
        who = group('wrap', 'wrap edge')
        row, column, _ = nearest(q[who], skeleton.wrap)
        net = on_net(row / (skeleton.wrap.shape[0] - 1), column / (skeleton.wrap.shape[1] - 1))
        out[np.ix_(who, [NAMES.index(f'wrap{i}{j}') for i in range(4) for j in range(4)])] = net
    least = np.sort(out, axis=1)[:, -3][:, None]
    out = np.where(out >= least, out, 0).clip(0)
    lost = np.flatnonzero((out.sum(axis=1) < 1e-6) & (of >= 0))
    assert not len(lost), f'{len(lost)} corners without a bone'
    out[of < 0, 0] = 1  # corners that nothing uses
    return out / np.maximum(out.sum(axis=1, keepdims=True), 1e-9)
