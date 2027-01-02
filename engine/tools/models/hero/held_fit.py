"""How a thing lies in the hand that holds it: python held_fit.py prints the lines of `kGrips` in game/look/evening.cpp. Run it again after a change of the poses in table_moves.py or bed_moves.py.

Of each thing it takes one moment in which its place is known, and measures it from the bone of that hand."""
import importlib

import numpy as np

import bed_moves as bed
import table_moves as table
from her_bones import Skeleton
from pack import Y_UP
from ways import quaternion, unit, vec


def along(a, b):
    """A pod that lies from a to b, its open side up."""
    y = -unit(np.subtract(b, a))
    x = unit(np.cross(y, (0, 0, 1)))
    return np.column_stack([x, y, np.cross(x, y)])



LEVEL = np.eye(3)
FITS = [
    ('her', 'pod', 'hand_l', table.STILL, lambda p, s: (table.POD[0], along(*table.POD))),
    ('her', 'full pod', 'hand_r', table.BRINGS, lambda p, s: (np.array(p['right'][0]) + (1.6, 1.3, .1), along((0, 0, 0), (-.76, -.64, -.06)))),
    ('her', 'pot', 'hand_r', table.REACHES, lambda p, s: (np.array(table.HANDLE), LEVEL)),
    ('her', 'log', 'hand_l', bed.DOWN, lambda p, s: ((np.array(p['left'][0]) + p['right'][0]) / 2, LEVEL)),
    ('young', 'cup', 'hand_l', table.WAITS, lambda p, s: ((np.array(p['left'][0]) + p['right'][0]) / 2, LEVEL)),
]


def main():
    for hero, thing, hand, pose, known in FITS:
        skeleton = Skeleton(of=importlib.import_module(hero))
        turns, places, _ = skeleton.pose(pose)
        i = skeleton.names.index(hand)
        at, turned = known(pose, skeleton)
        q = quaternion((Y_UP @ turns[i].T @ turned @ Y_UP.T)[None])[0]
        off = Y_UP @ (turns[i].T @ (np.asarray(at) - places[i]))
        show = lambda v: ', '.join(f'{x:.3f}f' for x in v)
        print(f'    {{"{thing}", "{hand}", {{{show(q)}}}, {{{show(off)}}}}},')


if __name__ == '__main__':
    main()
