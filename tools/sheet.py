"""One sheet of a place: its hours in three states, small grey copies, and what can be counted. Needs Pillow and NumPy.

What the numbers mean, and where the limits come from: .claude/skills/environments/references/numbers.md"""
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STATES = {'dry': ['land=dry'], 'the water comes': ['land=awake', 'wake=0.3', 'rain=1', 'wet=1'], 'long after': ['land=awake', 'wake=1.5']}
HOURS = {'morning': 0.02, 'day': 0.3, 'dusk': 0.55, 'night': 0.75}
# name: (which way is good, the limit, what it says). The limits lie between the owner's pictures and our bare heath
LIMITS = {'dark': ('at least', 0.30, 'less than half as light as the light parts'), 'light': ('at most', 0.40, 'three quarters as light as the light parts, or more')}
HINT = 'bare: lit, and nothing on it. No limit, because sky and mist count, too. Path of Exile 2 has 0.00 to 0.03'
# The same for how much of somebody stands out. One of the pack asleep is a hill, awake one sees it at once
FIGURES = {'Taper': ('at least', 0.30, 1), 'asleep': ('at most', 0.25, 3), 'awake': ('at least', 0.35, 3)}
ASLEEP, AWAKE = 2, 4  # Beast::kSleep and Beast::kChase


def lightness(picture):
    """How light each pixel looks, from 0 to 100."""
    import numpy as np
    part = np.asarray(picture.convert('RGB')).astype(np.float32) / 255
    part = np.where(part <= .04045, part / 12.92, ((part + .055) / 1.055) ** 2.4)
    light = (part * np.array([.2126, .7152, .0722], np.float32)).sum(2)
    return np.where(light <= .008856, 903.3 * light, 116 * np.cbrt(light) - 16)


def count(picture):
    """The shares of a picture that are dark, light and bare."""
    import numpy as np
    from PIL import Image
    small = lightness(picture.resize((64, 36), Image.BOX))
    top = np.percentile(small, 90)
    high, wide = 45, max(8, round(45 * picture.width / picture.height))
    cells = lightness(picture.resize((wide * 8, high * 8), Image.BOX)).reshape(high, 8, wide, 8)
    mean, spread = cells.mean((1, 3)), cells.std((1, 3))
    lit = mean > np.percentile(mean, 90) / 2
    return {'dark': float((small < top / 2).mean()), 'light': float((small > top * .75).mean()), 'bare': float((lit & (spread < 3)).sum() / max(1, lit.sum()))}


def is_good(name, share):
    if name not in LIMITS | FIGURES:
        return True
    way, limit, _ = (LIMITS | FIGURES)[name]
    return share >= limit if way == 'at least' else share <= limit


def spots(changed, cell=8):
    """The places where two pictures differ, each as a mask, the largest first."""
    import numpy as np
    high, wide = changed.shape[0] // cell, changed.shape[1] // cell
    filled = changed[:high * cell, :wide * cell].reshape(high, cell, wide, cell).mean((1, 3)) > .25
    left, found = set(zip(*(axis.tolist() for axis in np.nonzero(filled)))), []
    while left:
        waiting, spot = [left.pop()], []
        while waiting:
            row, column = waiting.pop()
            spot.append((row, column))
            near = {(row + down, column + right) for down in (-1, 0, 1) for right in (-1, 0, 1)} & left
            left -= near
            waiting += near
        if len(spot) >= 6:
            mask = np.zeros(changed.shape, bool)
            for row, column in spot:
                mask[row * cell:row * cell + cell, column * cell:column * cell + cell] = True
            found.append(mask)
    return sorted(found, key=lambda mask: -mask.sum())


def stands_out(with_it, without, most=3, turned=False, but=None):
    """How much of a thing is lighter or darker than nine tenths of the ground around it, one number for each thing. The second picture is the same place without them.
    If somebody has only turned round in it, all of the spot is theirs and not just what differs. A spot on the mask `but` is somebody else."""
    import numpy as np
    seen, ground = lightness(with_it), lightness(without)
    shares = []
    others = [mask for mask in spots(np.abs(seen - ground) > 6) if but is None or not (mask & but).any()]
    for mask in others[:most]:
        rows, columns = np.nonzero(mask)
        part = slice(max(rows.min() - 40, 0), rows.max() + 40), slice(max(columns.min() - 40, 0), columns.max() + 40)
        around = seen[part][~mask[part]]
        low, high = np.percentile(around, [5, 95])
        own = seen[part][mask[part] & (turned | (np.abs(seen - ground)[part] > 6))]
        shares.append(float(((own < low) | (own > high)).mean()))
    return shares


def figures(opened, key):
    """How much of Taper and of three of the pack stands out in one state, as a line each. Whoever is behind something is not found, and awake that is a fault."""
    import numpy as np
    alone, turned = opened[f'{key}-alone'], opened[f'{key}-turned']
    hers = spots(np.abs(lightness(alone) - lightness(turned)) > 6)[:1]
    found = {'Taper': stands_out(alone, turned, most=1, turned=True)}
    found |= {name: stands_out(opened[f'{key}-{name}'], alone, but=hers[0] if hers else None) for name in ('asleep', 'awake')}
    lines = []
    for name, shares in found.items():
        way, limit, many = FIGURES[name]
        hidden = many - len(shares)
        is_fine = all(is_good(name, share) for share in shares) and not (hidden and way == 'at least')
        said = ' '.join(f'{share:.2f}' for share in shares) + (f' and {hidden} of {many} not found' if hidden else '')
        lines.append((f'{name} stands out {said.strip().removeprefix("and ")}, {way} {limit:.2f}', is_fine))
    return lines


def words_of(rest):
    """The words for shot as a dict. The place itself has to be among them."""
    given = dict(word.split('=', 1) for word in rest if '=' in word)
    if len(given) != len(rest) or not {'x', 'y'} <= given.keys():
        sys.exit('Say where: x=1190 y=360. Everything after it goes to shot as it is.')
    return given


def pictures_of_place(folder, given, quick):
    """What shot has to make: file name and words. A quick look is one picture by day of each state, and nothing else."""
    where = {'q': '3', 'look_x': given['x'], 'look_y': given['y'], **given}
    made_of = []
    for state, words in STATES.items():
        hours = {'day': HOURS['day']} if quick else HOURS
        made = [(f'{state}-{hour}', where, [*words, f'clock={clock}']) for hour, clock in hours.items()]
        day = [*words, f'clock={HOURS["day"]}']
        if not quick:
            made.append((f'{state}-small', where, [*day, 'wide=640', 'high=480']))
        if not quick and state != 'the water comes':
            made += [(f'{state}-{name}', where, [*day, 'alone=1', f'looks={way}']) for name, way in (('alone', 90), ('turned', -90))]
            made += [(f'{state}-{name}', where, [*day, 'looks=90', f'pack={beast},{beast},{beast}', 'apart=70']) for name, beast in (('asleep', ASLEEP), ('awake', AWAKE))]
        made_of += [(folder / f'{name.replace(" ", "-")}.png', [f'{key}={value}' for key, value in whose.items() if not any(word.startswith(key + '=') for word in own)] + own) for name, whose, own in made]
    return made_of


def take(program, wanted, home, folder, quick):
    """Makes the pictures in the shared queue, a quick look in the short lane. Gives what one picture costs for each file, in words."""
    import places
    env = {'RECLAIM_FILES': str(ROOT / 'game'), 'RECLAIM_KEPT': str(folder.parent / 'kept.bin'), **os.environ}
    cost = {}
    with places.heavy(home, quick):
        for path, words in wanted:
            path.unlink(missing_ok=True)
            for is_last in (False, True):  # another program that takes the graphics card can stop one, and that is no reason to lose all the others
                done = subprocess.run([str(program), str(path), *words], capture_output=True, text=True, encoding='utf-8', errors='replace', env=env, timeout=400)
                if not done.returncode and path.is_file():
                    break
                print(f'shot ended with {done.returncode} at {path.name}. {(done.stdout + done.stderr).strip()[-300:]}', file=sys.stderr, flush=True)
                if is_last:
                    sys.exit(f'shot did not make {path.name} twice, so there is no sheet. Its words: {" ".join(words)}')
            found = re.search(r'half of them below ([\d.]+)', done.stdout)
            cost[path.stem] = f', {float(found[1]):.1f} ms' if found else ''
            print(path.stem, flush=True)
    return cost


def from_file(word):
    """A picture of somebody else's: FILE or FILE@left,top,right,bottom, in shares, so that signs and bars stay out."""
    from PIL import Image
    path, _, cut = word.partition('@')
    picture = Image.open(path).convert('RGB')
    if cut:
        left, top, right, bottom = (float(share) for share in cut.split(','))
        picture = picture.crop((round(left * picture.width), round(top * picture.height), round(right * picture.width), round(bottom * picture.height)))
    return picture


class Sheet:
    """Cells beside and below each other, with a line of words under each."""

    def __init__(self, columns, wide=480):
        from PIL import ImageFont
        self.columns, self.wide, self.cells = columns, wide, []
        self.font = ImageFont.load_default(15)

    def add(self, title, picture, lines=()):
        self.cells.append((title, picture, lines))

    def save(self, path, foot):
        from PIL import Image, ImageDraw
        high = [round(self.wide * picture.height / picture.width) if picture else 0 for _, picture, _ in self.cells]
        rows = [range(at, min(at + self.columns, len(self.cells))) for at in range(0, len(self.cells), self.columns)]
        gap, words, grey = 12, 24, self.wide // 3
        tall = [max(high[at] for at in row) + max(round(high[at] / 3) for at in row) + words + 3 * gap for row in rows]
        page = Image.new('RGB', (self.columns * (self.wide + gap) + gap, sum(tall) + gap + 22 * len(foot) + gap), (244, 241, 234))
        draw, top = ImageDraw.Draw(page), gap
        for row, room in zip(rows, tall):
            for place, at in enumerate(row):
                title, picture, lines = self.cells[at]
                left = gap + place * (self.wide + gap)
                draw.text((left, top), title, (40, 36, 30), self.font)
                if picture:
                    page.paste(picture.resize((self.wide, high[at]), Image.LANCZOS), (left, top + words))
                    under = top + words + high[at] + 6
                    page.paste(picture.convert('L').convert('RGB').resize((grey, round(high[at] / 3)), Image.LANCZOS), (left, under))
                    for number, (line, is_fine) in enumerate(lines):
                        draw.text((left + grey + 10, under + 20 * number), line, (40, 36, 30) if is_fine else (184, 40, 24), self.font)
            top += room
        for number, (line, is_fine) in enumerate(foot):
            draw.text((gap, top + 22 * number), line, (40, 36, 30) if is_fine else (184, 40, 24), self.font)
        page.save(path)


def lines_of(shares, by_day=True):
    lines = []
    for name, share in shares.items():
        is_fine = not by_day or is_good(name, share)
        lines.append((f'{name} {share:.2f}' + ('' if is_fine else f', {LIMITS[name][0]} {LIMITS[name][1]:.2f}'), is_fine))
    return lines


def main(out, rest, home, pictures=False, quick=False, program=None):
    """Makes the sheet and prints what was counted. Gives 1 if something by day lies outside of its limit."""
    try:
        from PIL import Image
        import numpy  # noqa: F401
    except ImportError:
        sys.exit('The sheet needs Pillow and NumPy: python3 -m pip install pillow numpy')
    out = Path(out)
    wrong, foot = 0, [(f'{name}: {limit[2]}, {limit[0]} {limit[1]:.2f} by day', True) for name, limit in LIMITS.items()] + [(HINT, True)]
    if pictures:
        sheet = Sheet(min(4, len(rest)))
        for word in rest:
            picture = from_file(word)
            shares = count(picture)
            name = Path(word.partition('@')[0]).stem
            sheet.add(name, picture, lines_of(shares))
            wrong += sum(not is_good(*share) for share in shares.items())
            print(name, *(f'{key} {share:.2f}' for key, share in shares.items()))
    else:
        program = program or ROOT / '.build/check/game' / ('shot.exe' if os.name == 'nt' else 'shot')
        if not program.is_file():
            sys.exit('First build the program that makes pictures: python3 tools/reclaim.py build shot')
        folder = out.parent / out.stem
        folder.mkdir(parents=True, exist_ok=True)
        wanted = pictures_of_place(folder, words_of(rest), quick)
        cost = take(program, wanted, home, folder, quick)
        opened = {path.stem: Image.open(path).convert('RGB') for path, _ in wanted}
        sheet = Sheet(3 if quick else 5)
        for state in STATES:
            key = state.replace(' ', '-')
            for hour in ['day'] if quick else [*HOURS, 'small']:
                name = f'{key}-{hour}'
                shares = count(opened[name])
                by_day = hour in ('day', 'small')
                sheet.add(f'{state}, {"640x480" if hour == "small" else hour}{cost[name]}', opened[name], lines_of(shares, by_day))
                if hour == 'day':
                    wrong += sum(not is_good(*share) for share in shares.items())
                print(name, *(f'{what} {share:.2f}' for what, share in shares.items()), cost[name].strip(' ,'))
            if f'{key}-alone' in opened:
                for line, is_fine in figures(opened, key):
                    foot.append((f'{state}, by day: {line}', is_fine))
                    wrong += not is_fine
                    print(f'{state}: {line}', '' if is_fine else 'OUTSIDE')
    sheet.save(out, foot)
    print(out)
    return min(wrong, 1)
