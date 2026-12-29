"""Writes the woman who raised Taper with her skeleton and all movements as one file that Blender and the game open: python her_pack.py
game/models/living/her.glb, and beside it her-colour.png and her-shape.png. After `python light.py her`. Everything in it is ours."""
from functools import lru_cache
from multiprocessing import Pool

import numpy as np

from her_bones import NAMES, PARENTS, Skeleton, weights
from her_moves import MOVES
from light_show import Light
from pack import TO, Y_UP, bound, fewer, finished, movement
from ways import quaternion

EACH = 20  # moments in a second that are worked out: she is never quick


@lru_cache
def skeleton():
    return Skeleton()


def moment(job):
    """One moment of one movement, from each bone's parent on, as the file has it."""
    name, t = job
    turns, places, large = skeleton().pose(MOVES[name]['pose'](t))
    return *skeleton().local(turns, places), large


def sampled(names=tuple(MOVES)):
    """Of every movement how each bone lies on the one before it, at all its moments."""
    jobs = []
    for name in names:
        move = MOVES[name]
        count = round(move['seconds'] * EACH * (2 if move.get('ahead') or not move.get('loop') else 1))
        jobs += [(name, i / count) for i in range(count if move.get('loop') else count + 1)]
    with Pool(6) as pool:  # Everything that they need is imported, so this works on Windows, too
        found = pool.map(moment, jobs, chunksize=4)
    out = {}
    for name in names:
        rows = [f for (one, _), f in zip(jobs, found) if one == name]
        out[name] = [np.array(q) for q in zip(*(rows + rows[:1] if MOVES[name].get('loop') else rows))]
    return out


def main():
    light, small = Light('her'), Light('her', True)
    much = np.vstack([weights(skeleton(), one) for one in (light, small)])
    file, *count = bound('her', light, small, much, NAMES, PARENTS, skeleton().at_rest, {})
    for name, (r, t, large) in sampled().items():
        q = quaternion(Y_UP @ r @ Y_UP.T)
        for i in range(1, len(q)):
            q[i] *= np.where((q[i] * q[i - 1]).sum(axis=1) < 0, -1, 1)[:, None]
        movement(file, name, MOVES[name], len(q), *fewer(q, t @ Y_UP.T, large, parents=PARENTS), NAMES, ('glad', 'shut'))
    finished(file, 'her', TO.parent / 'living', *count, len(NAMES))


if __name__ == '__main__':
    main()
