"""Tjark's skeleton: the one that all at the camp share (camp_bones.py), a cloak on two rings of bones as Okka's skirt has them, and his crook. His shoulders and both arms carry the cloak. Below his elbows it
hangs, and where his thighs go it goes along. The crook stands on the ground by itself: his hand only holds it."""
import numpy as np

import camp_bones
import tjark
from bones import shortest
from camp_bones import BODY, RINGS, Shares, on_skirt
from her_bones import SIDE, nearest
from ways import smooth, unit, vec

BONES = [*BODY, *RINGS, ('crook', 'root')]
NAMES = [n for n, _ in BONES]
SEAT = dict(leg=(3.9, 4.2), shin=(.5, 5.2))  # when he sits, how high both rings are at least, and how far from his middle
LAP, KNEE = .58, .80  # so far down the cloak it goes with his thighs, and there with his shins
ROUND = (2 * np.pi + .06) / (2 * np.pi)  # both edges lie over one another


def column(a):
    """The place in a row of his cloak for 0 to 1 round him, beginning in front, then to his left."""
    return round(((a * 2 * np.pi - tjark.OPEN - .10) % (2 * np.pi)) / (2 * np.pi * ROUND) * (tjark.COLUMNS - 1))


class Skeleton(camp_bones.Skeleton):
    bones = BONES

    def __init__(self, of=tjark):
        self.cloak = tjark.cloak_as(tjark.person(tjark.POSES['neutral']))
        super().__init__(of)

    def joints(self, p):
        out = self.body(tjark.person(p))
        self.rings(out, self.cloak, (.62, .97), column, SEAT, .08)
        out['crook'] = out['palm_r'][0], np.eye(3) if self.rest is None else shortest(unit(tjark.LEANS), unit(vec(*p.get('leans', tjark.LEANS))))
        return out

    def weights(self, light):
        of = Shares(self, light)
        q, joint, give = of.q, of.joint, of.give
        of.head('hair')
        of.arms(), of.boots()
        for name in ('hood', 'cloth'):
            give(of.group(name), 'chest', 1.0)
        for s in (-1, 1):
            who, e = of.group(f'sleeve{s}'), SIDE[s]
            of.limb(who, ['arm' + e, 'fore' + e], 1.0, (.45,))
            who = of.group(f'leg{s}')
            of.limb(who, ['leg' + e, 'shin' + e], 1.0, (.7,))
        of.spine(of.group('body'))
        give(of.group('crook'), 'crook', 1.0)
        who = of.group('cloak')
        row, place, _ = nearest(q[who], self.cloak)
        down = row / (len(self.cloak) - 1)
        a = ((place / (tjark.COLUMNS - 1) * 2 * np.pi * ROUND + tjark.OPEN + .10) / (2 * np.pi)) % 1
        hangs = on_skirt(down, a, LAP - .10, KNEE)
        on = smooth(.24, .46, down)  # above that it lies on his shoulders
        of.out[np.ix_(who, [NAMES.index(n) for n, _ in RINGS])] = hangs[:, 1:] * on[:, None]
        left = 1 - hangs[:, 1:].sum(axis=1) * on
        for s in (-1, 1):  # what an elbow pushes out goes with it
            e = SIDE[s]
            elbow, wrist = joint('fore' + e), joint('hand' + e)
            middle = elbow + (wrist - elbow) * (.25 if s < 0 else .10)
            much = .80 * smooth(3.6, .9, np.linalg.norm((q[who] - middle) * (1, 1, .75), axis=1)) * (((q[who] - self.rest['chest'][0])[:, 0] * s) > .6)
            mine = left * much
            give(who, 'fore' + e, mine)
            left = left - mine
        of.spine(who, left)
        return of.whole()
