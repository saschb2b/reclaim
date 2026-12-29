"""Write the models into a C++ file for a download. Use strings so the compiler has few expressions to read."""
import json
import sys
from pathlib import Path

GAME = Path(__file__).resolve().parents[1] / 'game'
BYTE = [f'\\{i:03o}' for i in range(256)]


def write(out, models):
    out.write("""#include <cstdint>
#include <string>
#include <vector>

bool packed_model(const std::string& path, std::vector<uint8_t>& to) {
""")
    for model in models:
        name = json.dumps(model.relative_to(GAME).as_posix())
        out.write(f'    if (path == {name}) {{\n        static const char bytes[] =\n')
        data = model.read_bytes()
        for at in range(0, len(data), 256):
            out.write('            "' + ''.join(BYTE[b] for b in data[at:at + 256]) + '"\n')
        out.write("""        ;
        to.assign(bytes, bytes + sizeof(bytes) - 1);
        return true;
    }
""")
    out.write('    return false;\n}\n')


if __name__ == '__main__':
    with Path(sys.argv[1]).open('w', encoding='utf-8') as output:
        write(output, map(Path, sys.argv[2:]))
