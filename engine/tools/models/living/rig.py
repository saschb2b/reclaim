"""Bodies with any number of legs: lumps that run into each other, bones, poses, and the one file that the game reads (engine/view/hero_body.h).

Everything here is in the numbers of that file: x to the left of whoever it is, y up, z ahead, 0 on the ground between the feet, 1 is a pixel of the land.
It needs only numpy and runs everywhere. A lump is a function of places (N, 3) that is below 0 inside, as in ../hero/sculpt.py."""
import json
import struct

import numpy as np

FLOAT, SHORT, BYTE = 5126, 5123, 5121
UP, AHEAD, LEFT = np.array((0., 1, 0)), np.array((0., 0, 1)), np.array((1., 0, 0))


def vec(*numbers):
    return np.array(numbers, float)


def unit(v):
    return v / max(np.linalg.norm(v), 1e-9)


# --- Lumps ---------------------------------------------------------------------------------------------------------------

def ball(at, radii):
    at, r = vec(*at), np.broadcast_to(np.asarray(radii, float), 3)

    def far(p):
        q = p - at
        k = np.linalg.norm(q / r, axis=1)
        return k * (k - 1) / np.maximum(np.linalg.norm(q / r ** 2, axis=1), 1e-9)
    return far


def limb(a, b, first, last=None, flat=1, over=(1, 0, 0)):
    """From a to b, thick `first` and `last`, and `flat` times as thick along `over`."""
    a, b, last, over = vec(*a), vec(*b), first if last is None else last, unit(vec(*over))
    along = b - a

    def far(p):
        q = p - a
        t = np.clip(q @ along / max(along @ along, 1e-9), 0, 1)
        away = q - t[:, None] * along
        away = away + over * ((away @ over) * (1 / flat - 1))[:, None]
        return (np.linalg.norm(away, axis=1) - (first + (last - first) * t)) * min(flat, 1)
    return far


def together(lumps, k):
    def far(p):
        d = lumps[0](p)
        for lump in lumps[1:]:
            e = lump(p)
            h = np.maximum(k - np.abs(d - e), 0) / k
            d = np.minimum(d, e) - h * h * k / 4
        return d
    return far


def ways(shape, p, h=1e-2):
    out = np.stack([shape(p + step) - shape(p - step) for step in np.eye(3) * h], axis=1)
    return out / np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-9)


def skin(shape, low, high, each):
    """Its surface as places and quads, one place in each cell through which it goes, and how those places face."""
    low = vec(*low)
    size = np.ceil((vec(*high) - low) / each).astype(int) + 2
    axes = [low[i] + (np.arange(size[i]) - .5) * each for i in range(3)]
    # Most of the room is far from any surface. One place in each block of 6 says so, and only the others are looked at one by one.
    block = 6
    middle = [np.arange(0, n, block) for n in size]
    rough = shape(np.stack(np.meshgrid(*[low[i] + (middle[i] + (block - 1) / 2) * each for i in range(3)], indexing='ij'), axis=-1).reshape(-1, 3)).reshape([len(m) for m in middle])
    grid = rough.repeat(block, 0).repeat(block, 1).repeat(block, 2)[:size[0], :size[1], :size[2]].copy()
    near = np.argwhere(np.abs(grid) < block * each * 2.2)
    grid[tuple(near.T)] = shape(np.column_stack([axes[i][near[:, i]] for i in range(3)]))
    # Where the edges of each cell are crossed, on average
    total, count = np.zeros((*(size - 1), 3)), np.zeros(size - 1)
    corner = np.stack(np.meshgrid(*[np.arange(n - 1) for n in size], indexing='ij'), axis=-1)
    for axis in range(3):
        others = [i for i in range(3) if i != axis]
        for i in (0, 1):
            for j in (0, 1):
                here = [slice(0, n - 1) for n in size]
                here[others[0]], here[others[1]] = slice(i, size[others[0]] - 1 + i), slice(j, size[others[1]] - 1 + j)
                there = list(here)
                there[axis] = slice(1, size[axis])
                a, b = grid[tuple(here)], grid[tuple(there)]
                cut = (a < 0) != (b < 0)
                at = corner.astype(float)
                at[..., others[0]] += i
                at[..., others[1]] += j
                at[..., axis] += np.where(cut, a / np.where(cut, a - b, 1), 0)
                total += at * cut[..., None]
                count += cut
    there = count > 0
    number = np.full(there.shape, -1)
    number[there] = np.arange(there.sum())
    places = low + (total[there] / count[there][:, None] - .5) * each
    quads = []
    for axis in range(3):
        o, p = (axis + 1) % 3, (axis + 2) % 3
        inner = [slice(1, n - 1) for n in size]
        inner[axis] = slice(0, size[axis] - 1)
        after = list(inner)
        after[axis] = slice(1, size[axis])
        a, b = grid[tuple(inner)] < 0, grid[tuple(after)] < 0
        for flips, where in ((False, a & ~b), (True, ~a & b)):
            at = np.argwhere(where) + [0 if i == axis else 1 for i in range(3)]
            eo, ep = np.eye(3, dtype=int)[o], np.eye(3, dtype=int)[p]
            four = [number[tuple((at - d).T)] for d in (eo + ep, ep, 0 * eo, eo)]
            quads.append(np.column_stack(four[::-1] if flips else four))
    normal = ways(shape, places)
    places = places - normal * np.clip(shape(places), -each / 2, each / 2)[:, None]
    return places, np.vstack(quads), ways(shape, places)


# --- Turns ---------------------------------------------------------------------------------------------------------------

def turn(axis, degrees):
    x, y, z = unit(np.asarray(axis, float))
    c, s = np.cos(np.radians(degrees)), np.sin(np.radians(degrees))
    return np.array(((c + x * x * (1 - c), x * y * (1 - c) - z * s, x * z * (1 - c) + y * s), (y * x * (1 - c) + z * s, c + y * y * (1 - c), y * z * (1 - c) - x * s),
                     (z * x * (1 - c) - y * s, z * y * (1 - c) + x * s, c + z * z * (1 - c))))


def bent(down=0, left=0, tilt=0):
    """A turn of something that points ahead: its tip down, its tip to the left, and over to its left side."""
    return turn(UP, left) @ turn(LEFT, down) @ turn(AHEAD, tilt)


def frame(along, side):
    along = unit(along)
    side = unit(side - along * (side @ along))
    return np.column_stack([along, side, np.cross(along, side)])


def quaternion(m):
    w = np.sqrt(max(0, 1 + m[0, 0] + m[1, 1] + m[2, 2])) / 2
    x, y, z = (np.sqrt(max(0, 1 + s @ np.diag(m))) / 2 for s in (vec(1, -1, -1), vec(-1, 1, -1), vec(-1, -1, 1)))
    return np.array((np.copysign(x, m[2, 1] - m[1, 2]), np.copysign(y, m[0, 2] - m[2, 0]), np.copysign(z, m[1, 0] - m[0, 1]), w))


# --- A body --------------------------------------------------------------------------------------------------------------

class Rig:
    """Bones by name, each at the place of its joint, in an order in which nobody comes before the one that they hang on. Lumps hang on them and are what one sees."""

    def __init__(self, name):
        self.name, self.bones, self.parent, self.at, self.lumps, self.legs, self.moves = name, [], [], {}, [], {}, []
        self.picture = ()                      # what else on_picture has to know of its picture

    def bone(self, name, parent, at):
        self.bones.append(name)
        self.parent.append(self.bones.index(parent) if parent else -1)
        self.at[name] = vec(*at)

    def lump(self, bone, shape, colour=0):
        self.lumps.append((self.bones.index(bone), shape, colour))

    def leg(self, name, upper, lower, foot, tip, bends):
        """Three bones and where the last of them ends. `bends`: which way the joint in the middle goes, 1 ahead and -1 back."""
        self.legs[name] = (upper, lower, foot, vec(*tip), bends)

    def pose(self, at=(0, 0, 0), size=1, feet=None, **turns):
        """How each bone lies on the one before it. `at`: how far the first one is from its place. `feet`: for each leg where its tip is, and how far its heel is up from how it stands, in degrees,
        and maybe a turn to the left and which way its middle joint goes to the side."""
        count = len(self.bones)
        local, moved = [turns.get(b, np.eye(3)) for b in self.bones], [self.at[b] - (self.at[self.bones[p]] if p >= 0 else 0) for b, p in zip(self.bones, self.parent)]
        moved[0] = moved[0] + vec(*at)
        world, joint = [None] * count, [None] * count

        def follow(i):
            p = self.parent[i]
            world[i] = local[i] if p < 0 else world[p] @ local[i]
            joint[i] = moved[i] if p < 0 else joint[p] + world[p] @ moved[i]
        for i in range(count):
            follow(i)
        for name, (*three, tip, bends) in self.legs.items():
            spec = (feet or {}).get(name)
            if spec is None:
                continue
            aim, lifts, aside, out = (list(spec) + [0, 0, 0][len(spec) - 1:])[:4]
            a, b, c = (self.bones.index(one) for one in three)
            rest = [self.at[one] for one in three] + [tip]
            for i in range(a, a + 1):
                follow(i)
            foot = turn(UP, aside) @ turn(LEFT, lifts)
            ankle = vec(*aim) - foot @ (rest[3] - rest[2])
            first, second = np.linalg.norm(rest[1] - rest[0]), np.linalg.norm(rest[2] - rest[1])
            way = ankle - joint[a]
            far = np.clip(np.linalg.norm(way), abs(first - second) + .05, first + second - .02)
            way = unit(way)
            ankle = joint[a] + way * far
            along = (first ** 2 - second ** 2 + far ** 2) / (2 * far)
            pole = unit(world[self.parent[a]] @ unit(vec(out, 0, bends)))
            pole = unit(pole - way * (pole @ way))
            knee = joint[a] + way * along + pole * np.sqrt(max(first ** 2 - along ** 2, 0))
            for i, start, end, r0, r1 in ((a, joint[a], knee, rest[0], rest[1]), (b, knee, ankle, rest[1], rest[2])):
                side = LEFT if out == 0 else np.cross(pole * bends, way)
                world[i] = frame(end - start, side if side @ LEFT >= 0 or out else -side) @ frame(r1 - r0, LEFT).T
                local[i] = world[self.parent[i]].T @ world[i]
                follow(i)
            local[c] = world[b].T @ foot
            follow(c)
        for i in range(count):
            follow(i)
        return np.array([quaternion(m) for m in local]), np.array(moved), size, np.array(joint), np.array(world)

    def move(self, name, seconds, poses, loop=False, ahead=0):
        """`poses`: a function of the part from 0 to 1, and in how many steps it is looked at, or a list of poses."""
        if isinstance(poses, tuple):
            act, steps = poses
            poses = [act(i / steps) for i in range(steps + 1)]
        self.moves.append(dict(name=name, seconds=seconds, poses=poses, loop=loop, ahead=ahead))

    def body(self, k=1.2, each=.8, soft=.7):
        """One closed skin around all lumps, how much of each bone it follows, and the colour of the nearest lump."""
        shape = together([lump for _, lump, _ in self.lumps], k)
        joints = np.array(list(self.at.values()))
        reach = np.ptp(joints, axis=0).max() * .5 + 14
        places, quads, normal = skin(shape, joints.min(axis=0) - reach * .9, joints.max(axis=0) + reach * .9, each)
        far = np.stack([lump(places) for _, lump, _ in self.lumps], axis=1)
        share = np.exp(-(far - far.min(axis=1, keepdims=True)) / soft)
        much = np.zeros((len(places), len(self.bones)))
        for i, (bone, _, _) in enumerate(self.lumps):
            much[:, bone] = np.maximum(much[:, bone], share[:, i])
        much[much < .04] = 0
        colour = np.array([c for _, _, c in self.lumps])[far.argmin(axis=1)]
        return places, quads, normal, much / much.sum(axis=1, keepdims=True), colour


# --- The pictures that all clay shares -------------------------------------------------------------------------------------

TILES, TILE = 4, 64
RUN, STEPS = 100, 156                          # Inks from RUN on are places on a run of colours, in so many steps.
WAYS = 2 * TILES * TILE                        # and below the fields, each row of points has that run twice, once for each of so many ways that a hair can face


def faces():
    """Those ways, evenly around a ball."""
    i = np.arange(WAYS) + .5
    y, turn_ = 1 - 2 * i / WAYS, i * np.pi * (1 + 5 ** .5)
    return np.column_stack([np.sqrt(1 - y * y) * np.cos(turn_), y, np.sqrt(1 - y * y) * np.sin(turn_)])


def rows(inks):
    """Rows of fields that so many inks need"""
    return max(TILES, -(-inks // TILES))


def on_picture(normal, colour, inks=TILES * TILES, runs=False):
    """Clay has no picture of its own. Each colour has a round field in one that all share, with every way that a surface can face: up in its middle and down at its rim.
    A hair faces one way only, and its colour runs from one end to the other. So it lies along a row of points."""
    out, hair = on_field(normal, np.minimum(colour, RUN - 1)), colour >= RUN
    if runs:
        way = np.argmax(normal[hair] @ faces().T, axis=1)
        half, side = TILES * TILE // 2, TILES * TILE
        out[:, 1] *= TILES / (rows(inks) + TILES)
        out[hair] = np.column_stack([(way % 2 * half + .5 + (colour[hair] - RUN) / (STEPS - 1) * (half - 1)) / side, (rows(inks) * TILE + way // 2 + .5) / ((rows(inks) + TILES) * TILE)])
    return out


def on_field(normal, colour):
    down = np.arccos(np.clip(normal[:, 1], -1, 1)) / np.pi
    flat = normal[:, [0, 2]] / np.maximum(np.linalg.norm(normal[:, [0, 2]], axis=1, keepdims=True), 1e-9)
    in_tile = .5 + flat * (np.minimum(down, .96) * (.5 - 1.5 / TILE))[:, None]
    return (np.column_stack([colour % TILES, colour // TILES]) + in_tile) / TILES


def pictures(colours, run=None):
    """Red, green, blue and how open a place is, and which way it faces and that nothing of it is metal. `run`: the colours that a hair goes through, as (place from 0 to 1, colour)."""
    side, fields = TILES * TILE, rows(len(colours)) * TILE
    high = fields + (side if run else 0)
    colour, shape = np.zeros((high, side, 4), np.uint8), np.zeros((high, side, 4), np.uint8)
    v, u = np.meshgrid((np.arange(TILE) + .5) / TILE - .5, (np.arange(TILE) + .5) / TILE - .5, indexing='ij')
    far = np.hypot(u, v)
    angle = np.clip(far / (.5 - 1.5 / TILE), 0, 1) * np.pi
    x, y, z = u / np.maximum(far, 1e-9) * np.sin(angle), np.cos(angle), v / np.maximum(far, 1e-9) * np.sin(angle)
    way = np.stack([x, -z, y], axis=-1) * .5 + .5
    is_open = np.interp(y, (-.75, -.7, -.2, -.15), (.14, .36, .36, 1))
    for i, one in enumerate(colours):
        here = slice(i // TILES * TILE, (i // TILES + 1) * TILE), slice(i % TILES * TILE, (i % TILES + 1) * TILE)
        colour[here] = np.dstack([np.broadcast_to(one, (TILE, TILE, 3)), is_open * 255]).round()
        shape[here] = np.dstack([way * 255, np.zeros((TILE, TILE))]).round()
    if run:
        half, places = side // 2, [place for place, _ in run]
        along = np.column_stack([np.interp(np.linspace(0, 1, half), places, [one[k] for _, one in run]) for k in range(3)])
        for i, (x, y, z) in enumerate(faces()):
            here = fields + i // 2, slice(i % 2 * half, (i % 2 + 1) * half)
            colour[here] = np.column_stack([along, np.full(half, 255)]).round()
            shape[here] = np.round([(x * .5 + .5) * 255, (.5 - z * .5) * 255, (y * .5 + .5) * 255, 0])
    return colour, shape


# --- The file --------------------------------------------------------------------------------------------------------------

def write(rig, path, picture, **how):
    data, doc = bytearray(), dict(asset=dict(version='2.0', generator='engine/tools/models/living/rig.py'), accessors=[], bufferViews=[])

    def put(numbers, kind, of):
        numbers = np.ascontiguousarray(numbers, {FLOAT: '<f4', SHORT: '<u2', BYTE: 'u1'}[of])
        data.extend(b'\0' * (-len(data) % 4))
        doc['bufferViews'].append(dict(buffer=0, byteOffset=len(data), byteLength=numbers.nbytes))
        data.extend(numbers.tobytes())
        flat = numbers.reshape(len(numbers), -1)
        doc['accessors'].append(dict(bufferView=len(doc['bufferViews']) - 1, componentType=of, count=len(numbers), type=kind, **({'normalized': True} if of == BYTE and kind == 'VEC4' and flat.sum(axis=1).min() == 255 else {}),
                                     min=[float(v) for v in flat.min(axis=0)], max=[float(v) for v in flat.max(axis=0)]))
        return len(doc['accessors']) - 1
    places, quads, normal, much, colour = rig.body(**how)
    order = np.argsort(-much, axis=1)[:, :3]
    parts = np.take_along_axis(much, order, axis=1)
    whole = np.floor(parts / parts.sum(axis=1, keepdims=True) * 255 + .5).astype(int)
    whole[:, 0] += 255 - whole.sum(axis=1)
    order, whole = (np.column_stack([a, np.zeros((len(a), 4 - a.shape[1]), int)]) for a in (np.where(whole > 0, order, 0), whole))
    # A quad with corners of two inks is all of its first one, for which that corner is there twice. Only hairs run from one colour into another.
    ink = np.where(colour[quads[:, :1]] < RUN, colour[quads[:, :1]], colour[quads])
    corners, which = np.unique(np.column_stack([quads.reshape(-1), ink.reshape(-1)]), axis=0, return_inverse=True)
    own, quads = corners[:, 0], which.reshape(-1, 4)
    shared = dict(POSITION=put(places[own], 'VEC3', FLOAT), TEXCOORD_0=put(on_picture(normal[own], corners[:, 1], *rig.picture), 'VEC2', FLOAT), JOINTS_0=put(order[own], 'VEC4', BYTE), WEIGHTS_0=put(whole[own], 'VEC4', BYTE))
    triangles = np.vstack([quads[:, [2, 0, 1]], quads[:, [0, 2, 3]]])  # Each begins with the edge that it shares, and by that the game finds the other half (hero_body.cpp).
    doc['meshes'] = [dict(name=rig.name, primitives=[dict(attributes=shared, indices=put(triangles.reshape(-1), 'SCALAR', SHORT), material=0)])]
    count, joints = len(rig.bones), np.array(list(rig.at.values()))
    doc['nodes'] = []
    for i, (name, p) in enumerate(zip(rig.bones, rig.parent)):
        children = [j for j, q in enumerate(rig.parent) if q == i]
        doc['nodes'].append(dict(name=name, translation=[round(float(v), 5) for v in joints[i] - (joints[p] if p >= 0 else 0)], **({'children': children} if children else {})))
    doc['nodes'].append(dict(name=rig.name, mesh=0, skin=0))
    back = np.tile(np.eye(4), (count, 1, 1))
    back[:, :3, 3] = -joints
    doc['skins'] = [dict(joints=list(range(count)), skeleton=0, inverseBindMatrices=put(back.transpose(0, 2, 1).reshape(count, 16), 'MAT4', FLOAT))]
    doc['scenes'], doc['scene'] = [dict(name=rig.name, nodes=[0, count])], 0
    doc['images'], doc['textures'] = [dict(uri=f'{picture}-colour.png')], [dict(source=0)]
    doc['materials'] = [dict(name=picture, pbrMetallicRoughness=dict(baseColorTexture=dict(index=0), metallicFactor=0, roughnessFactor=1))]
    doc['animations'] = []
    for move in rig.moves:
        poses = move['poses']
        q, t = np.array([p[0] for p in poses]), np.array([p[1] for p in poses])
        for i in range(1, len(q)):
            q[i] *= np.where((q[i] * q[i - 1]).sum(axis=1) < 0, -1, 1)[:, None]
        times = put(np.linspace(0, move['seconds'], len(poses)), 'SCALAR', FLOAT)
        channels, samplers = [], []
        for i in range(count):
            for path_, numbers, kind, still in (('rotation', q[:, i], 'VEC4', (0, 0, 0, 1)), ('translation', t[:, i], 'VEC3', doc['nodes'][i]['translation'])):
                if np.abs(numbers - still).max() < 1e-3:
                    continue
                samplers.append(dict(input=times, output=put(numbers, kind, FLOAT)))
                channels.append(dict(sampler=len(samplers) - 1, target=dict(node=i, path=path_)))
        doc['animations'].append(dict(name=move['name'], channels=channels, samplers=samplers, extras=dict(loop=move['loop'], ahead=move['ahead'])))
    doc['buffers'] = [dict(byteLength=len(data))]
    text = json.dumps(doc, separators=(',', ':')).encode()
    text += b' ' * (-len(text) % 4)
    data.extend(b'\0' * (-len(data) % 4))
    path.write_bytes(struct.pack('<4sII', b'glTF', 2, 28 + len(text) + len(data)) + struct.pack('<I4s', len(text), b'JSON') + text + struct.pack('<I4s', len(data), b'BIN\0') + data)
    print(f'{rig.name}: {len(triangles)} triangles, {count} bones, {len(rig.moves)} movements, {path.stat().st_size // 1024} KB, from {places.min(axis=0).round(1)} to {places.max(axis=0).round(1)}')
