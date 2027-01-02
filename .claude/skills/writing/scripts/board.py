"""Reads the page of a storyboard, says what is missing on it, and puts its pictures on one sheet for a message.

python3 board.py PAGE                             only look whether everything is there
python3 board.py PAGE OUT.png [FIRST LAST]        and make the sheet, if you like only from one number to another

On the page each picture is one cell of a table: <img src="NAME/01.png" width="420" alt="What one sees"><br>**1.** What happens.
"""
import re
import struct
import sys
from collections import Counter
from pathlib import Path

CELL = re.compile(r'<img src="([^"]+)"[^>]*?alt="([^"]*)"[^>]*><br>\*\*(\d+)\.\*\* (.*?)(?= \|(?: |$))')
MOST = 30
STATES = 'proposal', 'decided', 'in the game'
WIDE, GAP, EDGE, LETTERS, LINE = 700, 28, 40, 30, 38
PAPER, INK, MARK = '#F7F4EC', '#2E2620', '#C4571C'


def read(page):
    """The title, the state and the cells: (chapter, picture, what one sees, number, what stands below)"""
    title, state, chapter, cells = '', '', '', []
    for line in page.splitlines():
        if line.startswith('# '):
            title = line[2:].strip()
        elif line.startswith('## '):
            chapter = line[3:].strip()
        elif line.startswith('**State:**'):
            state = line[10:].split('.')[0].strip()
        cells += [(chapter, picture, sees, int(number), below.strip()) for picture, sees, number, below in CELL.findall(line)]
    return title, state, cells


def size(picture):
    """Width and height of a PNG, without any library"""
    head = picture.read_bytes()[:24]
    return struct.unpack('>II', head[16:24]) if head[:8] == b'\x89PNG\r\n\x1a\n' else None


def remarks(page, state, cells):
    if state not in STATES:
        yield f'The page needs a line "**State:** ...", with one of: {", ".join(STATES)}'
    if not cells:
        yield 'There is no picture on this page'
    for at, (_, picture, sees, number, below) in enumerate(cells, 1):
        if number != at:
            yield f'Picture {number} stands where {at} belongs'
        if not sees:
            yield f'{number}: say in alt="..." what one sees, for somebody who cannot see it'
        words = len(re.sub(r'<br>|\*\*[^*]+:\*\*', ' ', below).split())
        if words > MOST:
            yield f'{number}: {words} words stand below it, and {MOST} are the most'
        if re.search(r'\band then\b', below):
            yield f'{number}: "and then" belongs into a picture of its own'
        file = page.parent / picture
        if not file.is_file():
            yield f'{number}: {picture} is not there'
        elif file.suffix == '.png' and (shape := size(file)) and shape[0] * 9 != shape[1] * 16:
            yield f'{number}: {picture} is {shape[0]} x {shape[1]}, and not 16 to 9'


def fold(text, font, wide):
    """Lines of words that fit, each word with its colour. What stands between ** has the colour of a mark"""
    lines, x = [[]], 0
    for part in re.split(r'(<br>|\*\*[^*]+\*\*)', text):
        if part == '<br>':
            lines.append([])
            x = 0
            continue
        colour = MARK if part.startswith('**') else INK
        for word in part.strip('*').split():
            need = font.getlength(word + ' ')
            if x + font.getlength(word) > wide and lines[-1]:
                lines.append([])
                x = 0
            lines[-1].append((x, word, colour))
            x += need
    return [line for line in lines if line]


def columns_for(cells):
    """Three pictures in a row, or two if that leaves fewer gaps at the ends of the chapters"""
    chapters = Counter(cell[0] for cell in cells).values()
    return min(3, 2, key=lambda wide: sum(-many % wide for many in chapters))


def sheet(page, title, cells, out):
    from PIL import Image, ImageDraw, ImageFont, ImageOps
    fonts = Path(__file__).resolve().parents[4] / 'game/interface'
    small = ImageFont.truetype(str(fonts / 'FiraSansCondensed.ttf'), LETTERS)

    def head(high):
        font = ImageFont.truetype(str(fonts / 'Grenze.ttf'), high)
        font.set_variation_by_axes([600])
        return font

    tall, columns = WIDE * 9 // 16, columns_for(cells)
    rows, last = [], None
    for cell in cells:
        if cell[0] != last or len(rows[-1][1]) == columns:
            rows.append((cell[0] if cell[0] != last else '', []))
            last = cell[0]
        rows[-1][1].append((cell, fold(cell[4], small, WIDE - 62)))
    high = [(66 if chapter else 0) + tall + 18 + LINE * max(len(lines) for _, lines in row) + 34 for chapter, row in rows]
    image = Image.new('RGB', (EDGE * 2 + WIDE * columns + GAP * (columns - 1), 120 + sum(high) + 10), PAPER)
    draw = ImageDraw.Draw(image)
    draw.text((EDGE, 64), title, font=head(64), fill=INK, anchor='lm')
    y = 120
    for (chapter, row), step in zip(rows, high):
        if chapter:
            draw.text((EDGE, y + 30), chapter, font=head(42), fill=MARK, anchor='lm')
        top = y + (66 if chapter else 0)
        for column, ((_, picture, _, number, _), lines) in enumerate(row):
            x = EDGE + column * (WIDE + GAP)
            drawn = ImageOps.fit(Image.open(page.parent / picture).convert('RGB'), (WIDE, tall), Image.LANCZOS)
            image.paste(drawn, (x, top))
            draw.text((x, top + tall + 18 + LINE // 2), str(number), font=head(46), fill=MARK, anchor='lm')
            for at, line in enumerate(lines):
                for dx, word, colour in line:
                    draw.text((x + 62 + dx, top + tall + 18 + LINE // 2 + at * LINE), word, font=small, fill=colour, anchor='lm')
        y += step
    image.save(out)
    return image.size


def main(given):
    page = Path(given[0])
    title, state, cells = read(page.read_text(encoding='utf-8'))
    wrong = list(remarks(page, state, cells))
    print('\n'.join(wrong) if wrong else f'{page.name}: {len(cells)} pictures, all there')
    if len(given) > 1:
        first, last = (int(number) for number in given[2:4]) if len(given) > 3 else (0, max(cell[3] for cell in cells))
        wide, high = sheet(page, title, [cell for cell in cells if first <= cell[3] <= last], given[1])
        print(f'{given[1]}: {wide} x {high}')
    return bool(wrong)


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    sys.exit(main(sys.argv[1:]))
