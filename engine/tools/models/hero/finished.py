"""A finished figure as the game has it, out of its one file, in any moment of any movement. For whoever has to stand beside it: `Finished('taper').at('stand')`. Takes a second, where the master takes many minutes."""
import json
import pathlib

import numpy as np

HERE = pathlib.Path(__file__).parents[4] / 'game/models/heroes'
KINDS = {5126: np.float32, 5123: np.uint16, 5121: np.uint8}
ROWS = dict(SCALAR=1, VEC2=2, VEC3=3, VEC4=4, MAT4=16)
OURS = np.array(((1, 0, 0), (0, 0, -1), (0, 1, 0)), float)  # glTF has y up, we have z up


def turned(q):
    """Quaternions (x, y, z, w) as turns."""
    x, y, z, w = np.moveaxis(q / np.linalg.norm(q, axis=-1, keepdims=True), -1, 0)
    return np.moveaxis(np.array(((1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)), (2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)),
                                 (2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)))), (0, 1), (-2, -1))


class Finished:
    def __init__(self, name):
        data = (HERE / f'{name}.glb').read_bytes()
        long = int.from_bytes(data[12:16], 'little')
        self.doc, self.data = json.loads(data[20:20 + long]), data[28 + long:]
        self.nodes = self.doc['nodes']
        self.joints = self.doc['skins'][0]['joints']
        self.back = self.numbers(self.doc['skins'][0]['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1)
        self.over = {child: i for i, node in enumerate(self.nodes) for child in node.get('children', ())}
        self.parts = {node['name']: self.doc['meshes'][node['mesh']]['primitives'][0] for node in self.nodes if 'mesh' in node}

    def numbers(self, i):
        a = self.doc['accessors'][i]
        view, kind = self.doc['bufferViews'][a['bufferView']], KINDS[a['componentType']]
        out = np.frombuffer(self.data, kind, a['count'] * ROWS[a['type']], view.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(a['count'], -1).astype(float)
        return out / np.iinfo(kind).max if a.get('normalized') else out

    def bones(self, movement, part):
        """What each bone does to what hangs on it. `part` of the movement: 0 to 1."""
        now = {i: dict(translation=np.array(n.get('translation', (0, 0, 0)), float), rotation=np.array(n.get('rotation', (0, 0, 0, 1)), float), scale=np.array(n.get('scale', (1, 1, 1)), float)) for i, n in enumerate(self.nodes)}
        if movement:
            it = next(a for a in self.doc['animations'] if a['name'] == movement)
            for channel in it['channels']:
                sampler = it['samplers'][channel['sampler']]
                times, values = self.numbers(sampler['input'])[:, 0], self.numbers(sampler['output'])
                k = min(int(np.searchsorted(times, part * times[-1], 'right')), len(times) - 1)
                now[channel['target']['node']][channel['target']['path']] = values[max(k - 1, 0)]
        world = {}

        def of(i):
            if i not in world:
                m = np.eye(4)
                m[:3, :3], m[:3, 3] = turned(now[i]['rotation']) * now[i]['scale'], now[i]['translation']
                world[i] = of(self.over[i]) @ m if i in self.over else m
            return world[i]
        return np.array([of(j) for j in self.joints]) @ self.back

    def at(self, movement=None, part=0.0, names=None):
        """Places and triangles of these parts, by default of all that one sees while nothing is in the hands. No movement: the neutral pose."""
        names = names or [n for n in self.parts if not n.startswith(('small', 'knife', 'shield', 'bow', 'string', 'flame', 'right eye', 'left eye', 'mouth'))] + ['right eye open', 'left eye open', 'mouth smile']
        bones, out, count, triangles = self.bones(movement, part), [], 0, []
        for name in names:
            p = self.parts[name]
            t = self.numbers(p['indices']).astype(int).reshape(-1, 3)
            used, t = np.unique(t, return_inverse=True)
            places, of, much = (self.numbers(p['attributes'][a])[used] for a in ('POSITION', 'JOINTS_0', 'WEIGHTS_0'))
            each = np.einsum('njab,nb->nja', bones[of.astype(int)][..., :3, :], np.column_stack([places, np.ones(len(places))]))
            out.append(np.einsum('nja,nj->na', each, much / much.sum(axis=1, keepdims=True)) @ OURS.T)
            triangles.append(t.reshape(-1, 3) + count)
            count += len(used)
        return np.vstack(out), np.vstack(triangles)
