"""Writes one of our people with the skeleton and all movements as one file that Blender and the game open: python her_pack.py [her|young|hats|okka]
Whoever is built otherwise than the woman who raised Taper has a `Skeleton` of their own in HERO.py or HERO_bones.py, with `names`, `parents`, `at_rest`, `pose`, `local`, `grown` and `weights`, as hats.py has it.
game/models/living/her.glb, and beside it her-colour.png and her-shape.png. After `python light.py her`. Everything in it is ours."""
import importlib.util
import sys
from functools import lru_cache
from multiprocessing import Pool

import numpy as np

import bed_moves
import table_moves
from her_bones import GROWN, Skeleton, weights
from light_show import Light
from pack import TO, Y_UP, bound, fewer, finished, movement
from ways import quaternion

EACH = 20  # moments in a second that are worked out: nobody here is quick


@lru_cache
def moves(hero):
    """Also those of the evening, which both have together."""
    own = importlib.import_module(f'{hero}_moves').MOVES
    return {**own, **table_moves.AT_TABLE.get(hero, {}), **bed_moves.AT_BED.get(hero, {})}


@lru_cache
def skeleton(hero):
    of, own = importlib.import_module(hero), f'{hero}_bones'
    return getattr(importlib.import_module(own) if importlib.util.find_spec(own) else of, 'Skeleton', Skeleton)(of=of)


def moment(job):
    """One moment of one movement, from each bone's parent on, as the file has it."""
    hero, name, t = job
    turns, places, large = skeleton(hero).pose(moves(hero)[name]['pose'](t))
    return *skeleton(hero).local(turns, places), large


def sampled(hero):
    """Of every movement how each bone lies on the one before it, at all its moments."""
    jobs, names, MOVES = [], tuple(moves(hero)), moves(hero)
    for name in names:
        move = MOVES[name]
        count = round(move['seconds'] * EACH * (2 if move.get('ahead') or not move.get('loop') else 1))
        jobs += [(hero, name, i / count) for i in range(count if move.get('loop') else count + 1)]
    with Pool(6) as pool:  # Everything that they need is imported, so this works on Windows, too
        found = pool.map(moment, jobs, chunksize=4)
    out = {}
    for name in names:
        rows = [f for (_, one, _), f in zip(jobs, found) if one == name]
        out[name] = [np.array(q) for q in zip(*(rows + rows[:1] if MOVES[name].get('loop') else rows))]
    return out


def main(hero):
    light, small, bones = Light(hero), Light(hero, True), skeleton(hero)
    much = np.vstack([bones.weights(one) if hasattr(bones, 'weights') else weights(bones, one) for one in (light, small)])
    file, *count = bound(hero, light, small, much, bones.names, bones.parents, bones.at_rest, {})
    for name, (r, t, large) in sampled(hero).items():
        q = quaternion(Y_UP @ r @ Y_UP.T)
        for i in range(1, len(q)):
            q[i] *= np.where((q[i] * q[i - 1]).sum(axis=1) < 0, -1, 1)[:, None]
        movement(file, name, moves(hero)[name], len(q), *fewer(q, t @ Y_UP.T, large, parents=bones.parents), bones.names, getattr(bones, 'grown', GROWN))
    finished(file, hero, TO.parent / 'living', *count, len(bones.names))


if __name__ == '__main__':
    main(*(sys.argv[1:] or ['her']))
