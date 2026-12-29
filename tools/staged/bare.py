"""Taper without her hat, only for the staged pictures of Moments: python tools/staged/bare.py  (from the root). It writes game/models/heroes/taper_bare.glb and its two
pictures, which stay out of git. Her hair gets a crown with a parting, and the orange cloth lies on it. Nothing else of her changes."""
import json
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image

HEROES = Path('game/models/heroes')
KINDS = {5126: np.float32, 5123: np.uint16, 5121: np.uint8, 5125: np.uint32}
WIDTHS = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
GONE = ('hat', 'tapers', 'wick end', 'flame')
HEAD = 4            # her bone
FIELD = (38, 2, 150, 118)   # where nothing lies in her texture: left, top, wide and high of the crown,
CLOTH = (38, 126, 150, 22)  # and of the cloth


def read(path):
    data = path.read_bytes()
    words = struct.unpack('<I', data[12:16])[0]
    return json.loads(data[20:20 + words]), data[20 + words + 8:]


def lists_of(doc, binary):
    lists = []
    for one in doc['accessors']:
        view = doc['bufferViews'][one['bufferView']]
        wide = WIDTHS[one['type']]
        lists.append(np.frombuffer(binary, KINDS[one['componentType']], one['count'] * wide, view.get('byteOffset', 0) + one.get('byteOffset', 0)).reshape(-1, wide))
    return lists


def write(path, doc, lists):
    binary, views = bytearray(), []
    for one, numbers in zip(doc['accessors'], lists):
        while len(binary) % 4:
            binary.append(0)
        old = doc['bufferViews'][one['bufferView']]
        view = {'buffer': 0, 'byteOffset': len(binary), 'byteLength': numbers.nbytes}
        if 'target' in old:
            view['target'] = old['target']
        one['bufferView'], one['count'] = len(views), len(numbers)
        one.pop('byteOffset', None)
        views.append(view)
        binary += numbers.tobytes()
    while len(binary) % 4:
        binary.append(0)
    doc['bufferViews'], doc['buffers'] = views, [{'byteLength': len(binary)}]
    words = json.dumps(doc, separators=(',', ':')).encode()
    words += b' ' * (-len(words) % 4)
    path.write_bytes(struct.pack('<4sII', b'glTF', 2, 20 + len(words) + 8 + len(binary)) + struct.pack('<I4s', len(words), b'JSON') + words + struct.pack('<I4s', len(binary), b'BIN\0') + binary)


def smooth(low, high, at):
    part = np.clip((at - low) / (high - low), 0, 1)
    return part * part * (3 - 2 * part)


MIDDLE, SIZE = np.array([0.05, 17.7, -0.12]), np.array([3.62, 3.85, 3.60])


def crown(across, below):
    """A place on the crown of her hair. `across` goes once round from her face over her left side, `below` from the top to its end."""
    round_ = across * 2 * np.pi
    front = np.cos(round_)
    lowest = np.where(front > 0, 18.3 + 1.9 * np.maximum(front, 0) ** 1.6, 18.3 - 2.4 * (-front))
    end = np.arccos(np.clip((lowest - MIDDLE[1]) / SIZE[1], -1, 1))
    down = below * end
    strands = 1 + 0.018 * np.sin(round_ * 17 + 5 * below) * smooth(0.1, 0.5, below)
    out = np.sin(down) * strands
    # Two halves that fall from the parting
    parting = 0.10 * np.exp(-((np.sin(round_) * np.sin(down)) / 0.07) ** 2) * smooth(-0.5, 0.3, np.cos(round_) * np.sin(down) + 0.3)
    return np.stack([MIDDLE[0] + SIZE[0] * out * np.sin(round_), MIDDLE[1] + SIZE[1] * (np.cos(down) - parting), MIDDLE[2] + SIZE[2] * out * np.cos(round_)], -1)


def cloth(across, below):
    """Round her head, higher in front. It is wound twice, so it has a fold along its middle."""
    round_ = across * 2 * np.pi
    front = np.cos(round_)
    high = 18.95 + 1.05 * front + 0.12 * np.sin(round_ * 3)
    wide = 1.55 * (1 - 0.12 * front)
    up = high + wide * (0.5 - below)
    out = np.sqrt(np.clip(1 - ((up - MIDDLE[1]) / (SIZE[1] + 0.35)) ** 2, 0.05, 1))
    thick = 0.30 * np.sqrt(np.clip(1 - (2 * below - 1) ** 2, 0, 1)) - 0.10 * np.exp(-((below - 0.52) / 0.08) ** 2)
    ahead = np.where(front > 0, 0.42 * front, 0.12)
    return np.stack([MIDDLE[0] + (SIZE[0] * out + thick) * np.sin(round_), up, MIDDLE[2] + (SIZE[2] * out + thick + ahead) * np.cos(round_)], -1)


def lay(surface, columns, rows, field):
    left, top, wide, high = field
    across, below = np.meshgrid(np.linspace(0, 1, columns + 1), np.linspace(0, 1, rows + 1))
    places = surface(across, below).reshape(-1, 3)
    on = np.stack([(left + 1.5 + across * (wide - 3)) / 1024, (top + 1.5 + below * (high - 3)) / 1024], -1).reshape(-1, 2)
    faces = []
    for row in range(rows):
        for column in range(columns):
            a = row * (columns + 1) + column
            faces += [(a, a + columns + 1, a + 1), (a + 1, a + columns + 1, a + columns + 2)]
    return places, on, np.array(faces)


def normals(surface, field):
    left, top, wide, high = field
    across, below = np.meshgrid((np.arange(wide) - 1.0) / (wide - 3), (np.arange(high) - 1.0) / (high - 3))
    across, below = np.clip(across, -0.01, 1.01), np.clip(below, 0.004, 1)
    step = 1e-3
    beside = surface(across + step, below) - surface(across - step, below)
    lower = surface(across, np.minimum(below + step, 1)) - surface(across, below - step)
    way = np.cross(lower, beside)
    return across, below, way / np.maximum(np.linalg.norm(way, axis=-1, keepdims=True), 1e-9)


def main():
    doc, binary = read(HEROES / 'taper.glb')
    lists = [numbers.copy() for numbers in lists_of(doc, binary)]
    first = doc['meshes'][0]['primitives'][0]['attributes']
    place, texture, joints, weights = (first[name] for name in ('POSITION', 'TEXCOORD_0', 'JOINTS_0', 'WEIGHTS_0'))
    colour, shape = (np.array(Image.open(HEROES / f'taper-{name}.png')) for name in ('colour', 'shape'))
    parts = {}
    for name, columns, rows, small in (('crown', 40, 14, (16, 6)), ('cloth', 40, 5, (16, 2))):
        surface, field = (crown, FIELD) if name == 'crown' else (cloth, CLOTH)
        for size, (wide, high) in (('', (columns, rows)), ('small ', small)):
            at, on, faces = lay(surface, wide, high, field)
            parts[size + name] = faces + len(lists[place])
            lists[place] = np.vstack([lists[place], at.astype(np.float32)])
            lists[texture] = np.vstack([lists[texture], on.astype(np.float32)])
            lists[joints] = np.vstack([lists[joints], np.tile(np.array([HEAD, 0, 0, 0], lists[joints].dtype), (len(at), 1))])
            lists[weights] = np.vstack([lists[weights], np.tile(np.array([255, 0, 0, 0], lists[weights].dtype), (len(at), 1))])
        across, below, way = normals(surface, field)
        left, top, wide, high = field
        # Her left is x, her back is y in the picture of the shape, and up is z.
        facing = np.stack([way[..., 0], -way[..., 2], way[..., 1]], -1)
        rows_, columns_ = slice(top, top + high), slice(left, left + wide)
        shape[rows_, columns_, :3] = np.clip(np.rint(facing * 127.5 + 127.5), 0, 255)
        shape[rows_, columns_, 3] = 0
        round_ = across * 2 * np.pi
        if name == 'crown':
            strands = 0.5 + 0.5 * np.sin(round_ * 34 + 3 * np.sin(round_ * 5) + 9 * below)
            shine = np.exp(-((below - 0.52) / 0.10) ** 2) * (0.5 + 0.5 * strands)
            tone = (np.array([46, 38, 56]) * (0.80 + 0.35 * strands[..., None]) + shine[..., None] * np.array([34, 30, 48]))
            line = np.exp(-((np.sin(round_) * np.sin(below * 1.4)) / 0.035) ** 2) * (np.cos(round_) > -0.2) * (below < 0.80)
            tone = tone * (1 - 0.55 * line[..., None])
            open_ = 235 - 60 * smooth(0.75, 1, below)
        else:
            weave = 0.5 + 0.5 * np.sin(round_ * 9 + 14 * below)
            fold = np.exp(-((below - 0.52) / 0.07) ** 2)
            tone = np.array([240, 104, 30]) * (0.90 + 0.14 * weave[..., None]) * (1 - 0.45 * fold[..., None]) * (1 - 0.25 * smooth(0.8, 1, below)[..., None])
            open_ = 245 - 90 * fold - 60 * smooth(0.85, 1, below)
        colour[rows_, columns_, :3] = np.clip(np.rint(tone), 0, 255)
        colour[rows_, columns_, 3] = np.clip(open_, 0, 255)
    for mesh in doc['meshes']:
        name = mesh['name']
        small = 'small ' if name.startswith('small ') else ''
        plain = name[len(small):]
        if plain not in GONE:
            continue
        index = mesh['primitives'][0]['indices']
        faces = {'hat': parts[small + 'crown'], 'tapers': parts[small + 'cloth']}.get(plain, np.zeros((1, 3), int))
        lists[index] = faces.astype(lists[index].dtype).reshape(-1, 1)
        assert faces.max() < 65536
    for name in ('min', 'max'):
        if name in doc['accessors'][place]:
            doc['accessors'][place][name] = getattr(lists[place], name)(0).tolist()
    doc['images'] = [{'uri': 'taper_bare-colour.png'}, {'uri': 'taper_bare-shape.png'}]
    write(HEROES / 'taper_bare.glb', doc, lists)
    Image.fromarray(colour).save(HEROES / 'taper_bare-colour.png')
    Image.fromarray(shape).save(HEROES / 'taper_bare-shape.png')
    print('written', HEROES / 'taper_bare.glb', len(lists[place]), 'corners')


if __name__ == '__main__':
    sys.exit(main())
