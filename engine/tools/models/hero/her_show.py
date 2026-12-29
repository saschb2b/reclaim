"""The woman who raised Taper, beside Taper. python her_show.py OUT.png [stand] [shape|clay] [rough] [hat] [WHICH VIEWS…]
shape: in black from the game's camera, from four sides, at true size and three times as large. clay: with light in steps, larger."""
import sys
import time

import cv2
import numpy as np

import her
import sculpt
from cut import Cut, Openness, Seen
from finished import Finished
from her_outlines import BACK, INK, hat_on, line_up, stack, taper, written
from sculpt import smoothed
from show import VIEWS, smaller, tones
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
    it = turned(cut, degrees)
    s = Seen(it, 0, down, fine, over, 1.206 if down in (37, 56) else 1.0)
    p = smaller(tones(s, Openness(it), how, True), over)
    return p[..., :3] + np.array(BACK) * (1 - p[..., 3:]), int(round(-s.top / over)), int(round(-s.left / over))


def main(out, words):
    started = time.time()
    if 'rough' in words:
        sculpt.ROUGH = 1.9
    cut, w = her.build('stand'), her.person(her.POSES['stand'])
    print('built', round(time.time() - started), 's')
    if 'hat' in words:
        joined(cut, [hat_on(w)])
    then = taper()
    beside = lambda x, y: joined(Cut(her.MATTERS), [(then[0] + vec(x, y, 0), then[1])])
    sides = (0, 90, 180, -90)
    if 'clay' in words:
        rows = [line_up([clay(cut, a, 14) for a in (0, 180)] + [clay(beside(0, 0), 0, 14)], 30), line_up([clay(cut, a, 11, 8) for a in (0, 35, 90, 180, -90)], 24)]
    else:
        rows = [line_up([black(beside(0, 0), a, 5) for a in (0,)] + [black(cut, a, 5) for a in (0, 45, 90, 135, 180, -135, -90, -45)], 20), line_up([black(cut, a, 15, over=2) for a in sides], 20)]
    p = stack(*rows)
    cv2.imwrite(out, np.round(np.clip(p[..., ::-1], 0, 1) * 255).astype(np.uint8))
    print(p.shape, round(time.time() - started), 's')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2:])
