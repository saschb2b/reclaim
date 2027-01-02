"""What of the woman who raised Taper belongs together in the model that the game draws, and how many triangles it gets there (light.py). She is taken as she stands in the wind, for so one sees her nearly
always: what bends for that is bent for all other movements. Her wrap and her skirt are cloth: they stay the nets that they are made of, with fewer places in them."""
from functools import lru_cache

import numpy as np

import hats
import her
from body import settle
from cut import Cut
from faces import FACES
from sculpt import first
from ways import smooth, vec

POSE = 'stand'
AXIS = .02  # so far behind the middle of the head stands the line that the masks go around
# A second face lies over the first one, for as long as she shows it (her_moves.py): how far it goes round the head to each side in degrees, from which height to which, and in how many cells
GLAD, SHUT = (72, .095, .700, 16, 15), (64, .345, .520, 14, 5)


@lru_cache
def person():
    return her.person(her.POSES[POSE])


def feels(feeling):
    """Her head alone with one feeling."""
    p, cut = dict(her.POSES[POSE], feel=feeling), Cut(her.MATTERS)
    her.her_head(cut, person(), p)
    cut.later = [(part, job) for part, job in cut.later if part in (cut.parts['head'], cut.parts['marks'])]
    settle(cut)
    return cut


def mask(area, feeling):
    return mask_of(her.Old(**dict(FACES['her'], **her.FELT[feeling], neck_form=person().neck_in_head())), person(), area)


def mask_of(face, w, area):
    """The front of this face as a net of places and triangles, so little before the other one that nobody sees it."""
    wide, low, high, across, up = area
    round_, z = np.meshgrid(np.radians(np.linspace(-1, 1, across + 1)), np.linspace(low, high, up + 1))
    round_ = round_ * np.interp(z, (.05, .11, .20, .30), (26, 42, 60, wide)).clip(0, wide)  # narrow at the chin, or it would go on along her neck
    out = np.column_stack([np.sin(round_.ravel()), -np.cos(round_.ravel()), np.zeros(round_.size)])
    q = first(face.face, vec(0, AXIS, 0) + np.outer(z.ravel(), vec(0, 0, 1)) + out * .62, -out, .60)
    row, column = np.divmod(np.arange(len(q)), across + 1)  # Its rim goes in below the face: lying on it, it would be seen as a line
    q += out * np.where((row == 0) | (row == up) | (column == across) | (column == 0), -.012, .013)[:, None]
    corners = np.array([(i * (across + 1) + j, i * (across + 1) + j + 1, (i + 1) * (across + 1) + j + 1, (i + 1) * (across + 1) + j) for i in range(up) for j in range(across)])
    return w.head_at + (q * w.b['head']) @ w.head_ways.T, np.vstack([corners[:, [0, 1, 2]], corners[:, [0, 2, 3]]])


def net(grid, thick, rows, columns, closed=False, lining=True, off=0):
    """Cloth with fewer places: both of its sides, and the edge between them. `off`: so far further out than it is, for with few places it cuts its corners. Places, triangles, and where each corner lies on the picture, for it can be laid out flat."""
    count = grid.shape[1]
    across = np.roll(grid, -1, axis=1) - np.roll(grid, 1, axis=1) if closed else np.gradient(grid, axis=1)
    normal = np.cross(np.gradient(grid, axis=0), across)
    normal /= np.maximum(np.linalg.norm(normal, axis=2, keepdims=True), 1e-9)
    r = np.round(np.linspace(0, len(grid) - 1, rows)).astype(int)
    c = np.round(np.linspace(0, count, columns + 1)).astype(int) if closed else np.round(np.linspace(0, count - 1, columns)).astype(int)
    pick = lambda q: q[r][:, c % count]
    thick, grid = np.broadcast_to(thick, (*grid.shape[:2], 1)), grid + normal * off
    out, inside = pick(grid + normal * thick / 2), pick(grid - normal * thick / 2)
    wide = np.linalg.norm(np.diff(pick(grid), axis=1), axis=2).mean(axis=0)
    high = np.linalg.norm(np.diff(pick(grid), axis=0), axis=2).mean(axis=1)
    x, y = np.meshgrid(np.concatenate([[0], np.cumsum(wide)]), np.concatenate([[0], np.cumsum(high)]))
    many = x.shape[1]
    i, j = (a.ravel() for a in np.meshgrid(np.arange(rows - 1), np.arange(many - 1), indexing='ij'))
    at = lambda a, b: a * many + b
    quads = np.column_stack([at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)])
    three = lambda q: np.vstack([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    places, on, triangles, flat = [out.reshape(-1, 3)], [np.column_stack([x.ravel(), y.ravel()])], [three(quads)], x.max() + 2
    if lining:
        places.append(inside.reshape(-1, 3))
        on.append(np.column_stack([flat * 2 - x.ravel(), y.ravel()]))
        triangles.append(three(quads[:, ::-1]) + rows * many)
        sides = [at(rows - 1, np.arange(many))] + ([] if closed else [at(0, np.arange(many))[::-1], at(np.arange(rows), 0), at(np.arange(rows), many - 1)[::-1]])
        for k, line in enumerate(sides):
            start, n = sum(map(len, places)), len(line)
            places.append(np.vstack([places[0][line], places[1][line]]))
            far = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(places[0][line], axis=0), axis=1))])
            on.append(np.vstack([np.column_stack([far, np.full(n, y.max() + 2 + k)]), np.column_stack([far, np.full(n, y.max() + 2.3 + k)])]))
            a = np.arange(n - 1)
            triangles.append(three(np.column_stack([a, n + a, n + a + 1, a + 1])) + start)
    places, on, triangles = np.vstack(places), np.vstack(on), np.vstack(triangles)
    return places, triangles, on[triangles]


def wrap_net():
    grid = her.wrap_as(person(), her.POSES[POSE])
    r, c = np.linspace(0, 1, grid.shape[0])[:, None], np.linspace(0, 1, grid.shape[1])[None]
    return net(grid, her.thin(r, c, .40, .14), 15, 40, off=(.42 * smooth(.66, .40, r) * smooth(.02, .12, c) * smooth(.80, .66, c))[..., None])  # over her sleeve


def skirt_net():
    grid = her.skirt_as(person(), her.POSES[POSE])
    r = np.linspace(0, 1, grid.shape[0])[:, None]
    return net(grid, her.thin(r, np.linspace(0, 1, grid.shape[1])[None], .26, .12, True), 9, 34, closed=True)


# So light these are at least, for one sees them in the open as soon as she lifts her arm
LEAST = {'wrap inside': .60, 'dress': .45, 'sash': .45, 'hair2': .60}

GROUPS = [
    dict(name='face', parts=['head'], bake=['marks'], how='plain', faces=1240, small=330, sharp=1.9, out=.10, below='hair'),
    dict(name='hair', parts=['hair'], how='skin', fine=.055, faces=700, sharp=1.2, out=.2),
    dict(name='breast', parts=['chest'], how='plain', faces=300, out=.15),
    dict(name='dress', parts=['dress', 'sash', 'roll*'], how='skin', fine=.08, faces=950, sharp=1.1, out=.25),
    dict(name='arm-1', parts=['arm-1'], how='plain', faces=700, out=.10), dict(name='arm1', parts=['arm1'], how='plain', faces=480, out=.10),
    *[dict(name=f'boot{s}', parts=[f'boot{s}', f'sole{s}', f'leg{s}'], how='skin', fine=.09, faces=230) for s in (1, -1)],
    dict(name='skirt', parts=['skirt'], form=skirt_net, how='given', small=400, out=.14),
    dict(name='wrap', parts=['wrap'], form=wrap_net, how='given', small=560, out=.26, sharp=.9),
    dict(name='wrap edge', parts=['wrap edge'], how='plain', faces=300, out=.2), dict(name='wrap fist', parts=['wrap fist'], how='plain', faces=90, out=.2),
    dict(name='wrap knot', parts=['wrap knot'], how='plain', faces=220, out=.2),
    dict(name='glad', of='glad', parts=['head'], bake=['marks'], form=lambda: mask(GLAD, 'glad'), how='given', sharp=1.9, out=.30),
    dict(name='shut', of='shut', parts=['head'], bake=['marks'], form=lambda: mask(SHUT, 'shut'), how='given', sharp=1.9, out=.30), {**hats.GROUP, 'faces': 880}]


def things():
    return {**{name: feels(name) for name in ('glad', 'shut')}, 'hat': hats.alone(person(), 0, 0)}
