"""Moments of the movements of somebody at the camp, drawn from the light model: python camp_play.py OUT.png HERO [NAME=T,T…]… [fine=8] [from=0,180] [down=56] [black=1]
After `python light.py HERO`."""
import importlib
import sys

import cv2
import numpy as np

from her_play import carried
from light_show import BACK, Light


def at(light, much, skeleton, pose):
    turns, places, sizes = skeleton.pose(pose)
    turned, moved = carried(much, turns, places, skeleton.at_rest, skeleton.parents)
    q = np.einsum('nij,nj->ni', turned, light.places) + moved
    for name, size in zip(skeleton.grown, sizes):
        bone = skeleton.names.index(name)
        who = much[:, bone] > .5
        q[who] = places[bone] + (q[who] - places[bone]) * size
    return q, turned


def main(out, hero, words):
    given = dict(word.split('=') for word in words if '=' in word)
    fine, down, black = float(given.pop('fine', 8)), float(given.pop('down', 56)), given.pop('black', '0') != '0'
    sides = [float(v) for v in given.pop('from', '0').split(',')]
    light, skeleton, moves = Light(hero), importlib.import_module(f'{hero}_bones').Skeleton(), importlib.import_module(f'{hero}_moves').MOVES
    much, rows = skeleton.weights(light), []
    for name, moments in given.items():
        row = []
        for t in moments.split(','):
            q, turned = at(light, much, skeleton, moves[name]['pose'](float(t)))
            row += [light.seen((side, down), fine, q, turned) for side in sides]
        rows.append(row)
    lines = []
    for row in rows:
        high = max(p.shape[0] for p in row)
        lines.append(np.concatenate([np.pad(p, ((high - p.shape[0], 0), (6, 6), (0, 0))) for p in row], axis=1))
    wide = max(p.shape[1] for p in lines)
    p = np.concatenate([np.pad(q, ((8, 8), (0, wide - q.shape[1]), (0, 0))) for q in lines])
    colour = p[..., :3] * (not black)
    cv2.imwrite(out, np.round(np.clip(colour + BACK * (1.6 if black else 1) * (1 - p[..., 3:]), 0, 1)[..., ::-1] * 255).astype(np.uint8))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2], sys.argv[3:])
