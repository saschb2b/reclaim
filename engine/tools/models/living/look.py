"""One of them as the game's camera sees it, without the game: python look.py OUT.png NAME POSE[@PART],POSE,... [turned,turned,...] [LARGE] [black]
A row for each way that it is turned (0 looks to us, 90 to the right), a column for each pose. LARGE: pixels for one of the land, 5 is true size in a picture of 1280x960."""
import sys

import numpy as np
from PIL import Image

import clay
from rig import turn, LEFT, UP

STEEP = 56


def bent_to(rig, body, pose):
    """Where all places of its skin go in a pose."""
    places, quads, normal, much, colour = body
    _, _, size, joint, world = pose
    rest = np.array(list(rig.at.values()))
    moved = np.einsum('bij,nbj->nbi', world, places[:, None] - rest[None]) + joint[None]
    turned = np.einsum('bij,nj->nbi', world, normal)
    return (moved * much[..., None]).sum(axis=1) * size, (turned * much[..., None]).sum(axis=1)


def picture(places, quads, normal, colour, turned=0, large=5, size=(60, 52), feet=.72, black=False, back=(236, 232, 222), palette=None):
    view = turn(LEFT, STEEP) @ turn(UP, turned)
    p, n = places @ view.T, normal @ view.T
    wide, high = int(size[0] * large), int(size[1] * large)
    x, y, z = p[:, 0] * large + wide / 2, -p[:, 1] * large / np.cos(np.radians(STEEP)) * np.cos(np.radians(STEEP)) + high * feet, p[:, 2]
    deep, out = np.full((high, wide), -1e9), np.zeros((high, wide, 3))
    out[:] = back
    light = np.array((-.4, .75, .55)) / np.linalg.norm((-.4, .75, .55))
    tones = np.interp(n @ light, (-.1, 0, .45, .5), (.55, .74, .78, 1))
    palette = np.array([clay.COLOURS[i] for i in range(len(clay.COLOURS))], float) if palette is None else palette
    # So many points on each quad that none of the pixels below it stays empty, and the nearest one wins.
    found, needs = [], np.ceil(np.ptp(np.stack([x[quads], y[quads]]), axis=2).max(axis=0) * 1.3).astype(int) + 1
    for least, many in ((0, 6), (6, 14), (14, 30), (30, max(31, needs.max()))):
        some = quads[(needs > least) & (needs <= many)]
        s, t = (v.reshape(-1) for v in np.meshgrid(np.linspace(0, 1, many), np.linspace(0, 1, many)))
        share = np.stack([(1 - s) * (1 - t), s * (1 - t), s * t, (1 - s) * t])
        found.append([*((values[some] @ share).reshape(-1) for values in (x, y, z, tones)), np.repeat(colour[some[:, 0]], many * many)])
    u, v, d, tone, ink = (np.concatenate(all_) for all_ in zip(*found))
    u, v = np.floor(u).astype(int), np.floor(v).astype(int)
    order = np.flatnonzero((u >= 0) & (v >= 0) & (u < wide) & (v < high))
    order = order[np.argsort(d[order], kind='stable')]
    u, v = u[order], v[order]
    deep[v, u] = d[order]
    out[v, u] = 20 if black else palette[ink[order]] * tone[order][:, None]
    if not black:
        nearest = deep.copy()
        reach = max(1, round(.3 * large))
        for i, j in ((0, reach), (reach, 0), (0, -reach), (-reach, 0)):
            nearest = np.maximum(nearest, np.roll(deep, (i, j), (0, 1)))
        out[nearest - deep > .9] = (18, 14, 18)
    return out.astype(np.uint8)


if __name__ == '__main__':
    to, name, poses = sys.argv[1:4]
    ways = [float(v) for v in (sys.argv[4] if len(sys.argv) > 4 else '0,60,120,180').split(',')]
    large, black = float(sys.argv[5]) if len(sys.argv) > 5 else 6, 'black' in sys.argv
    rig = getattr(clay, name)()
    old = name == 'old'
    body = rig.body(k=3.5, each=2.4, soft=2.4) if old else rig.body()
    rows = []
    for way in ways:
        row = []
        for one in poses.split(','):
            what, _, part = one.partition('@')
            all_ = next(m['poses'] for m in rig.moves if m['name'] == what)
            places, normal = bent_to(rig, body, all_[round(float(part or 0) * (len(all_) - 1))])
            row.append(picture(places, body[1], normal, body[4], way, large, (130, 110) if old else (54, 46), black=black))
        rows.append(np.hstack(row))
    Image.fromarray(np.vstack(rows)).save(to)
