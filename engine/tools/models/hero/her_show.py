"""The woman who raised Taper, beside Taper. python her_show.py OUT.png [shape|clay] [rough] [hat] [beside|opens], or face [rest] [glad]
shape: in black from the game's camera, from four sides, at true size and three times as large. clay: larger.
beside: Taper stands in the lee of her. opens: Taper is under the wrap. OUT.npz: for clay.py, which has real light
(`head`: her head alone, for `clay.py … close colour`)."""
import sys
import time

import cv2
import numpy as np

import her
import sculpt
from cut import Cut, Openness, Seen
from finished import Finished
from her_outlines import BACK, INK, TAPER, hat_on, line_up, stack, taper
from sculpt import smoothed
from show import KEY, smaller, tones
from ways import turn, vec


def joined(cut, others):
    """Her with others in one scene: each (places, triangles)."""
    for i, (places, triangles) in enumerate(others):
        cut.begin(f'other{i}')
        cut.mesh(places, triangles, smoothed(places, triangles), 'dress')
    return cut


def turned(cut, degrees):
    """The whole scene turned, so that one camera sees it from all sides."""
    r = turn((0, 0, 1), degrees)
    out = Cut(cut.matters)
    out.parts = cut.parts
    corners, triangles, _, matters, parts, _ = cut.arrays()
    out.corners, out.triangles, out.of = [np.asarray(q) @ r.T for q in cut.corners], cut.triangles, cut.of
    out.planes, out.normals, out.bends = cut.planes, [np.asarray(q) @ r.T for q in cut.normals], {k: np.asarray(n) @ r.T for k, n in cut.bends.items()}
    out.sculpted = [(places @ r.T, t, m, part, normals @ r.T) for places, t, m, part, normals in cut.sculpted]
    return out


def black(cut, degrees, fine, down=56, over=4):
    s = Seen(turned(cut, degrees), 0, down, fine, over, 1.206 if down == 56 else 1.0)
    tone = np.where(s.there[..., None], INK, BACK)
    high, wide = tone.shape[0] // over, tone.shape[1] // over
    return tone[:high * over, :wide * over].reshape(high, over, wide, over, 3).mean(axis=(1, 3)), int(round(-s.top / over)), int(round(-s.left / over))


def clay(cut, degrees, fine, down=56, how='clay', over=2):
    """The figure stays as it is, camera and light go round it, so how open its places are is worked out once."""
    if not hasattr(cut, 'open_to'):
        cut.open_to = Openness(cut)
    s = Seen(cut, -degrees, down, fine, over, 1.206 if down in (37, 56) else 1.0)
    p = smaller(tones(s, cut.open_to, how, True, turn((0, 0, 1), -degrees) @ KEY), over)
    return p[..., :3] + np.array(BACK) * (1 - p[..., 3:]), int(round(-s.top / over)), int(round(-s.left / over))


GREYS = {'skin': 176, 'fold': 128, 'lip': 132, 'lip line': 62, 'teeth': 236, 'mouth': 44, 'tongue in mouth': 128, 'white': 244, 'iris': 112, 'iris dark': 62, 'iris light': 158, 'pupil': 16, 'glint': 255, 'spark': 255, 'line': 40, 'brow': 104, 'hair': 226, 'hair2': 212}


def faces(out, feelings):
    """Her head alone, in clay with the values that a face needs: from the front, the game's camera, half turned and in profile. Below: as small as in the game."""
    her.LESS, rows, small = 2.0, [], []
    her.MATTERS.update({k: (v,) * 3 + tuple(her.MATTERS[k][3:]) for k, v in GREYS.items()})
    for feeling in feelings:
        cut, w = her.build('stand', feel=feeling), her.person(her.POSES['stand'])
        cut.flush = None
        yaw = np.degrees(np.arctan2(w.head_ways[0, 1], w.head_ways[1, 1]))
        print(feeling, 'looks up', round(float(np.degrees(np.arcsin(-w.head_ways[2, 1])))), 'degrees')
        near = [clay(cut, yaw + a, fine, down, 'colour') for a, down, fine in ((0, 8, 40), (0, 56, 40), (38, 20, 40), (90, 4, 40))]
        rows.append(line_up([(p[:int(40 * h)], 0, 0) for (p, *_), h in zip(near, (8.6, 10.2, 9.4, 8.6))], 20))
        small += [clay(cut, yaw + a, 5, 56, 'colour', 4) for a in (0, 40, -40)] + [clay(cut, yaw, 15, 56, 'colour', 2)]
    p = stack(*rows, line_up(small, 16))
    p = (p @ (.3, .59, .11))[..., None] * np.array(BACK) / (np.array(BACK) @ (.3, .59, .11))
    cv2.imwrite(out, np.round(np.clip(p[..., ::-1], 0, 1) * 255).astype(np.uint8))


def friend(hat):
    """Taper as finished, with eyes and a mouth."""
    a, b = taper(hat=hat), TAPER.at('stand', 0, ['right eye open', 'left eye open', 'mouth smile'])
    return np.vstack([a[0], b[0]]), np.vstack([a[1], b[1] + len(a[0])])


def kept(cut, path, low=None):
    """For clay.py, which has real light. `low`: only what of her head and breast is above it, in the greys that a face needs."""
    corners, triangles, _, matters, of, _ = cut.arrays()
    normals, names = smoothed(corners, triangles), list(cut.names)
    if low is None:
        use, matters = np.ones(len(triangles), bool), np.zeros(len(triangles), int)
    else:
        use = np.isin(of, [cut.parts[p] for p in ('head', 'marks', 'hair', 'chest', 'dress', 'wrap', 'wrap edge', 'wrap fist', 'wrap knot')]) & (corners[triangles][..., 2].min(axis=1) > low)
    used, triangles = np.unique(triangles[use], return_inverse=True)
    places = corners[used]
    places[:, 0] -= (places[:, 0].min() + places[:, 0].max()) / 2
    colours = [(185, 180, 172)] if low is None else [(GREYS.get(n, 128),) * 3 for n in names]
    np.savez(path, places=places, triangles=triangles.reshape(-1, 3), normals=normals[used], matter=matters[use], names=np.array(['clay'] if low is None else names), colours=np.array(colours))


def main(out, words):
    started = time.time()
    if 'rough' in words:
        sculpt.ROUGH = 1.9
    if 'face' in words:
        return faces(out, [word for word in words if word in her.FELT] or ('rest', 'glad'))
    pose = 'opens' if 'opens' in words else 'stand'
    cut, w = her.build(pose, feel='glad' if 'opens' in words or 'glad' in words else 'rest'), her.person(her.POSES[pose])
    if 'opens' in words:  # and Taper under it, as she stands in the game, before the hat is hers
        places, triangles = friend(False)
        joined(cut, [(places @ turn((0, 0, 1), 12).T + vec(6.7, -3.7, 0), triangles)])
    if 'beside' in words:  # Taper out of the wind, finished, with the hat
        places, triangles = friend(True)
        joined(cut, [(places + vec(-14, 0, 0), triangles)])
    if 'hat' in words:
        joined(cut, [hat_on(w, ('hat',))])
    print('built', round(time.time() - started), 's')
    if out.endswith('.npz'):
        return kept(cut, out, w.head_at[2] - .32 * w.b['head'] if 'head' in words else None)
    if 'clay' in words:
        rows = [line_up([clay(cut, a, 14) for a in (0, 180)] + [clay(cut, 90, 14, 4)], 30), line_up([clay(cut, a, 11, 8) for a in (0, 35, 180, -90)], 24)]
    else:
        rows = [line_up([black(cut, a, 5) for a in (0, 45, 90, 135, 180, -135, -90, -45)], 20), line_up([black(cut, a, 15, over=2) for a in ((0, 180) if 'beside' in words else (0, 90, 180, -90))], 20)]
    p = stack(*rows)
    cv2.imwrite(out, np.round(np.clip(p[..., ::-1], 0, 1) * 255).astype(np.uint8))
    print(p.shape, round(time.time() - started), 's')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2:])
