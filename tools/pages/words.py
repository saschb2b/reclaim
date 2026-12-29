"""Rough pictures of the words that stand in the game while one plays: python tools/pages/words.py FOLDER

FOLDER holds bare pictures from `shot`. The words go over them in three ways, and the pictures of that go into FOLDER, too. For every line it says the contrast to the
lightest part right around the letters and how high its x is. Numbers are for a page of 400 x 300, as in clean.py. Nothing of this is in the game yet.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

import clean
from clean import EDGE, GOLD, ROOT, WHITE, Page

clean.PAIRS['game'] = (('Grenze', 480, 0.015), ('FiraSansCondensed', 400, 0.01))
SAID = 8.8                 # how high the H of a spoken line is: the whole letters are 46 pixels at 1080p, what the guidelines for games ask for
HEAD, TEXT = 0, 1


class Words(Page):
    def __init__(self, path):
        super().__init__(Image.open(path), 'game', ROOT / 'game/interface')

    def breath(self, x, y, wide, high, much):
        """Dark around words that nobody sees as a shape."""
        across, down = np.arange(self.w)[None], np.arange(self.h)[:, None]
        out = np.maximum(np.abs(across - x) - max(0, wide / 2 - high / 2), 0)
        self.darken(much * np.exp(-3.2 * (out ** 2 + (down - y) ** 2) / (high / 2) ** 2))

    def thin(self, x, y0, y1, colour=WHITE):
        mask = np.zeros((self.h, self.w), np.uint8)
        thick = max(1, round(0.5 * self.s))
        mask[round(y0):round(y1), round(x):round(x) + thick] = 235
        self.put(Image.fromarray(mask), colour, 0.9)

    def said(self, line, middle, y, colour=WHITE, name=''):
        """One line around its middle, but never nearer to the side than the edge of a page."""
        s, high = self.s, SAID * self.s
        first = self.wide(name + '  ', TEXT, high) if name else 0
        wide = first + self.wide(line, TEXT, high)
        left = min(max(middle - wide / 2, EDGE * s), self.w - EDGE * s - wide)
        self.breath(left + wide / 2, y, wide + 3 * high, 4 * high, 0.55)
        if name:
            self.text(name, left, y, TEXT, high, GOLD)
        self.text(line, left + first, y, TEXT, high, colour)
        return left, wide

    # The three ways. `head` is the middle of the upper edge of a head.
    def at_her_head(self, line, head, _):
        """It stands above whoever speaks, and a thin line leads down to them, as on the page of the controls."""
        s = self.s
        y = head[1] - 17 * s
        self.said(line, head[0], y)
        self.thin(head[0], y + 7.5 * s, head[1] - 2 * s)

    def low(self, line, _, name):
        """It always stands at the same place, with the name before it, as in a film."""
        self.said(line, self.w / 2, self.h - 30 * self.s, name=name)

    def low_and_a_mark(self, line, head, _):
        """The same place, but without a name. Above whoever speaks stands a short line of our one colour."""
        s = self.s
        self.said(line, self.w / 2, self.h - 30 * s)
        half, thick = 7 * s, max(2, round(1.1 * s))
        mask = np.zeros((self.h, self.w), np.uint8)
        x, y = round(head[0] - half), round(head[1] - 6 * s)
        self.breath(head[0], head[1] - 5 * s, 30 * s, 16 * s, 0.45)
        mask[y:y + thick, x:x + round(2 * half)] = 255
        self.put(Image.fromarray(mask), GOLD, 0.8)

    def deed(self, sign, word, x, y):
        """What a button does here, around its middle."""
        s = self.s
        high, gap = clean.SMALL * s, 3.6 * s
        wide = 13 * s + gap + self.wide(word, TEXT, high)
        self.breath(x, y, wide + 3 * high, 4.4 * high, 0.5)
        left = x - wide / 2
        self.text(word, left + self.button(sign, left, y) + gap, y, TEXT, high)

    def place(self, name):
        """Low on the left, where the words of the pause stand."""
        s = self.s
        y = self.h - 43 * s
        self.breath(EDGE * s + 40 * s, y, 130 * s, 44 * s, 0.6)
        self.text(name, EDGE * s, y, HEAD, 1.35 * clean.WORD * s)
        self.line(EDGE * s, y + 10.5 * s, 118 * s)

    def noticed(self, line):
        """The same edge, in the letters that one reads."""
        s = self.s
        y, high = self.h - 30 * s, SAID * s
        self.breath(EDGE * s + self.wide(line, TEXT, high) / 2, y, self.wide(line, TEXT, high) + 3 * high, 4 * high, 0.55)
        self.text(line, EDGE * s, y, TEXT, high)


WAYS = {'a-head': Words.at_her_head, 'b-low': Words.low, 'c-mark': Words.low_and_a_mark}
# Where the heads of Gran and Taper are in the bare pictures, and Taper's feet, from 0 to 1
AT = {
    'jam-l': ((0.339, 0.333), (0.669, 0.460), (0.669, 0.567)), 'near-l': ((0.397, 0.321), (0.488, 0.356), (0.488, 0.463)),
    'jam-s': ((0.283, 0.333), (0.728, 0.460), (0.728, 0.567)), 'near-s': ((0.363, 0.319), (0.486, 0.356), (0.486, 0.463)),
}
GRAN, TAPER, FEET = 0, 1, 2
# Who says what in which picture
SAYS = (('jam', 'jam', 'Jam.', 'Gran', GRAN), ('goat', 'near', 'That goat has small feet.', 'Gran', GRAN), ('got', 'near', 'Got you!', 'Taper', TAPER))


def tell(page, what):
    contrast, x, text = min(page.seen)
    print(f'{what:18} {page.w}x{page.h}  least contrast {contrast:.1f} ("{text}"), the lowest x is {min(one[1] for one in page.seen)} pixels')


def main(folder, sizes='ls'):
    for size in sizes:
        for name, bare, line, who, where in SAYS:
            for way, draw in WAYS.items():
                page = Words(folder / f'{bare}-{size}.png')
                x, y = AT[f'{bare}-{size}'][where]
                draw(page, line, (x * page.w, y * page.h), who)
                tell(page, f'{name}-{size}-{way}')
                page.image.save(folder / f'{name}-{size}-{way}.png')
        # The other two kinds, together with a line of the first way
        page = Words(folder / f'near-{size}.png')
        spots = [(x * page.w, y * page.h) for x, y in AT[f'near-{size}']]
        page.at_her_head('That goat has small feet.', spots[GRAN], '')
        page.deed('xbox_rt', 'Run', spots[FEET][0], spots[FEET][1] + 15 * page.s)
        tell(page, f'deed-{size}')
        page.image.save(folder / f'deed-{size}.png')
        for name, draw in (('place', lambda page: page.place('The heath')), ('noticed', lambda page: page.noticed('The smoke goes straight up.'))):
            page = Words(folder / f'jam-{size}.png')
            draw(page)
            tell(page, f'{name}-{size}')
            page.image.save(folder / f'{name}-{size}.png')


if __name__ == '__main__':
    main(Path(sys.argv[1]), *sys.argv[2:])
