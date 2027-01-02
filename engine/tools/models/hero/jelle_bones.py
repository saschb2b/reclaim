"""Jelle's skeleton: the one that all at the camp share (camp_bones.py), and how his clothes go with it. His jacket hangs from his shoulders, and its hem goes a little with his thighs."""
import numpy as np

import camp_bones
import jelle
from camp_bones import Shares
from her_bones import SIDE
from ways import smooth, unit


class Skeleton(camp_bones.Skeleton):
    def __init__(self, of=jelle):
        super().__init__(of)

    def weights(self, light):
        of = Shares(self, light)
        q, joint, give = of.q, of.joint, of.give
        of.head('hair', 'cap')
        of.spine(of.group('shirt', 'belt'))
        who = of.group('jacket')
        left = of.sleeves(who, 3.3, (2.7, 1.9))
        below = smooth(.2, -2.2, (q[who] - joint('hips'))[:, 2]) * .42  # when he sits his lap lifts it
        of.spine(who, left * (1 - below))
        x = q[who][:, 0]
        for s in (-1, 1):
            give(who, 'leg' + SIDE[s], left * below * smooth(-1.2, 1.2, s * x))
        of.arms(), of.boots()
        who = of.group('trousers')
        x, z = q[who][:, 0], q[who][:, 2]
        for s in (-1, 1):
            e = SIDE[s]
            hip, knee, ankle = joint('leg' + e), joint('shin' + e), joint('foot' + e)
            mine = smooth(-.45, .45, s * x)
            on = smooth(1.1, -1.3, (q[who] - hip) @ unit(hip - knee))
            over = smooth(-.9, .9, (q[who] - knee) @ unit(ankle - hip))
            give(who, 'hips', mine * (1 - on)), give(who, 'leg' + e, mine * on * (1 - over)), give(who, 'shin' + e, mine * on * over)
        return of.whole()
