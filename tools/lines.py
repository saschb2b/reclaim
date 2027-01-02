"""Pack the named passages of the yard into the game. Only the build reads Markdown."""
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / 'docs/AT-GRANS-HOUSE.md'
FONT = ROOT / 'game/interface/text.bin'
SCENES = {1, 3, 4, 5}
DIRECTIONS = {'Table', 'EmptyBench', 'Prints', 'Well', 'TakeGran', 'Edge', 'What it needs'}
CALLS = 'Jam Still Noise Feet Run BehindWood Idle'.split()
TALKS = 'AtTheGate DidYouLook Looked Broom GotYou Hat TooBig Basket'.split()
CALLS += 'Wood Gate HomeAgain'.split()
TALKS += 'MyTurn Tree Moved Sways Shoulder NeverLooked Horse Uncle StoneInHand WoodBack Rain Ashes Slippery Hens'.split()
TALKS += ['HalfBarrel', 'HarmsBottle']
SPEAKERS = {'Imke': 'Talk::kThem', 'Taper': 'Talk::kTaper', 'Gran': 'Person::kHer', 'Harm': 'Talk::kThem',
            **{name: 'Person::k' + name for name in ('Okka', 'Fenna', 'Tjark', 'Jelle')}}
# As in talks.cpp. Only a silence gets its length from the script.
DEEDS = {'Down', 'Knock', 'Stool', 'Around', 'NoBarn', 'Spark', 'AtHat', 'TieBottle'}


def widths():
    return {(a, b): size for a, b, size in struct.iter_unpack('<HHh', FONT.read_bytes())}


def rows(words, font):
    """As in Ink::line and split. Each width is in 64ths at height 40. Voices fits 176 at height 8.8."""
    def width(text):
        before = total = 0
        for c in map(ord, text):
            if (0, c) not in font:
                raise ValueError(f'no letter for {chr(c)!r}')
            total += font[0, c] + (font.get((before, c), 0) if before else 0)
            before = c
        return total

    line, count = '', 1
    for word in words.split(' '):
        more = line + ' ' + word if line else word
        if width(more) > 800 * 64:
            if width(word) > 800 * 64:
                raise ValueError(f'word wider than one row: {word}')
            line, count = word, count + 1
        else:
            line = more
    return count


def step(line, call, font):
    if said := re.fullmatch(r'> \*\*(\w+):\*\* (\S.*)', line):
        who, words = said.groups()
        if who not in SPEAKERS:
            raise ValueError(f'unknown speaker {who}')
        count = rows(words, font)
        if count > 4:
            raise ValueError(f'needs {count} rows, only four fit')
        return 'Step{Step::kSays, %s, 0, %s}' % (SPEAKERS[who], json.dumps(words, ensure_ascii=False))
    if not call and (cue := re.fullmatch(r'> \*([^*]+)\*', line)):
        deed = cue[1]
        if deed in DEEDS:
            return 'k' + deed
        if wait := re.fullmatch(r'Silence ([0-9]+(?:\.[0-9]+)?) s', deed):
            seconds = float(wait[1])
            if 0 < seconds < float('inf'):
                return 'Step{Step::kSilent, Talk::kThem, %s, nullptr}' % seconds
        raise ValueError(f'unknown action or silence {deed}')
    raise ValueError('expected > **Name:** words')


def pack(text, font):
    parts, starts = {}, {}
    reading, name, number = False, '', 1
    try:
        for number, line in enumerate(text.splitlines(), 1):
            line = line.strip()
            if line.startswith('## '):
                scene = re.match(r'## (\d+)\.', line)
                reading, name = bool(scene and int(scene[1]) in SCENES), ''
            elif reading and line.startswith('### '):
                name = line[4:]
                if name in DIRECTIONS:
                    continue
                if name not in CALLS + TALKS:
                    raise ValueError(f'unknown passage {name}')
                if name in parts:
                    raise ValueError(f'second {name}, first at line {starts[name]}')
                parts[name], starts[name] = [], number
            elif reading and name not in DIRECTIONS and line.startswith('>'):
                if not name:
                    raise ValueError('put a ### Name before the first line')
                if name in CALLS and parts[name]:
                    raise ValueError(f'{name} is a single call')
                if len(parts[name]) == 127:
                    raise ValueError(f'{name} has more steps than a save can count')
                parts[name].append(step(line, name in CALLS, font))

        out = ['// From the yard script. Edit the Markdown, then build again.']
        for name in CALLS + TALKS:
            if not parts.get(name):
                number = starts.get(name, number)
                raise ValueError(f'missing or empty passage {name}')
            if name in CALLS:
                out.append(f'inline constexpr Step k{name} = {parts[name][0]};')
            else:
                out.append('inline constexpr Step k%s[] = {\n    %s\n};' % (name, ',\n    '.join(parts[name])))
        return '\n'.join(out) + '\n'
    except ValueError as error:
        raise ValueError(f'{SCRIPT.name}:{number}: {error}') from None


if __name__ == '__main__':
    try:
        Path(sys.argv[1]).write_bytes(pack(SCRIPT.read_text(encoding='utf-8'), widths()).encode())
    except ValueError as error:
        sys.exit(str(error))
