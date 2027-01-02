"""Moments of her movements, drawn from the light model as the game draws it: python her_play.py OUT.png [NAME=T,T…]… [who=her|young] [fine=8] [from=0,180] [down=56]
After `python light.py her`."""
import importlib
import sys

import cv2
import numpy as np

import her_bones
from light_show import BACK, Light
from bones import product
from ways import quaternion


def carried(much, turns, places, at_rest, parents):
    """How each corner is turned and moved by its bones, as the shader does it (bones.carried)."""
    q = quaternion(turns)
    for i, parent in enumerate(parents):
        if parent >= 0 and q[i] @ q[parent] < 0:
            q[i] = -q[i]
    gone = places - np.einsum('bij,bj->bi', turns, at_rest)
    d = product(np.column_stack([gone, np.zeros(len(gone))]), q) / 2
    b, e = much @ q, much @ d
    size = np.linalg.norm(b, axis=1, keepdims=True)
    b, e = b / size, e / size
    v, w = b[:, :3], b[:, 3:]
    x, y, z = v.T
    k = w[:, 0]
    turned = np.stack([np.stack([1 - 2 * (y * y + z * z), 2 * (x * y - z * k), 2 * (x * z + y * k)], axis=1), np.stack([2 * (x * y + z * k), 1 - 2 * (x * x + z * z), 2 * (y * z - x * k)], axis=1),
                       np.stack([2 * (x * z - y * k), 2 * (y * z + x * k), 1 - 2 * (x * x + y * y)], axis=1)], axis=1)
    return turned, 2 * (w * e[:, :3] - e[:, 3:] * v + np.cross(v, e[:, :3]))


def at(light, much, skeleton, pose):
    turns, places, sizes = skeleton.pose(pose)
    turned, moved = carried(much, turns, places, skeleton.at_rest, skeleton.parents)
    q = np.einsum('nij,nj->ni', turned, light.places) + moved
    for name, size in zip(her_bones.GROWN, sizes):
        bone = skeleton.names.index(name)
        who = much[:, bone] > .5
        q[who] = places[bone] + (q[who] - places[bone]) * size
    return q, turned


def main(out, words):
    given = dict(word.split('=') for word in words if '=' in word)
    fine, down = float(given.pop('fine', 8)), float(given.pop('down', 56))
    sides = [float(v) for v in given.pop('from', '0').split(',')]
    hero = given.pop('who', 'her')
    light, skeleton, moves = Light(hero), her_bones.Skeleton(of=importlib.import_module(hero)), importlib.import_module(f'{hero}_moves').MOVES
    much, rows = her_bones.weights(skeleton, light), []
    for name, moments in given.items():
        row = []
        for t in moments.split(','):
            q, turned = at(light, much, skeleton, moves[name]['pose'](float(t)))
            row += [light.seen((side, down), fine, q, turned) for side in sides]
        rows.append(row)
    high = [max(p.shape[0] for p in row) for row in rows]
    lines = [np.concatenate([np.pad(p, ((h - p.shape[0], 0), (6, 6), (0, 0))) for p in row], axis=1) for row, h in zip(rows, high)]
    wide = max(p.shape[1] for p in lines)
    p = np.concatenate([np.pad(q, ((8, 8), (0, wide - q.shape[1]), (0, 0))) for q in lines])
    cv2.imwrite(out, np.round(np.clip(p[..., :3] + BACK * (1 - p[..., 3:]), 0, 1)[..., ::-1] * 255).astype(np.uint8))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2:])
