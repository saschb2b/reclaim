"""Draw the clean pages over pictures of the game: python tools/pages/clean.py FOLDER FONTS

FOLDER holds what the engine has drawn (map_shot and shot), FONTS the open fonts. The pictures of the pages go into FOLDER, too. All numbers here are for a page of
400 x 300 in the middle of the screen, as in game/play/pages.h, but edges count from the edges of the screen. The game itself draws the pages from these numbers.
"""
import math
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
WHITE, GOLD, GREY = (244, 240, 230), (255, 191, 104), (176, 172, 162)
EDGE, FOOT = 27, 17  # from the left and right edge, and from the lower one to the middle of the buttons
WORD, PITCH = 8.4, 17.5  # how high the H of a word is, and from line to line
SMALL = 7.9  # the same H in a sentence and beside a button: at 640 x 480 its x is 9 pixels high, the least that Valve allows on a screen of that kind
PAIRS = {  # headings, sentences: file, weight, how much wider than usual the letters stand
    '1-voltaire': (('Voltaire', 400, 0.02), ('CabinCond', 500, 0.01)),
    '2-grenze': (('Grenze', 480, 0.015), ('FiraCond', 400, 0.01)),
    '3-alegreya': (('AlegreyaSansSC', 500, 0.03), ('AlegreyaSans', 500, 0.01)),
}


class Page:
    def __init__(self, picture, pair, fonts):
        self.image = picture.convert('RGB')
        self.w, self.h = picture.size
        self.s = min(self.w / 400, self.h / 300)
        self.pair, self.fonts, self.known, self.seen = PAIRS[pair], fonts, {}, []

    def font(self, which, high):
        """A letter of which the H is so many pixels high."""
        key = which, round(high * 8)
        if key not in self.known:
            name, weight, _ = self.pair[which]
            def opened(size):
                font = ImageFont.truetype(str(self.fonts / f'{name}.ttf'), size)
                try:
                    font.set_variation_by_axes([weight if b'eight' in axis['name'] else axis['default'] for axis in font.get_variation_axes()])
                except OSError:
                    pass
                return font
            box = opened(400).getbbox('H', anchor='ls')
            self.known[key] = opened(high * 400 / -box[1])
        return self.known[key]

    def wide(self, text, which, high):
        font = self.font(which, high)
        return sum(font.getlength(text[:i + 1]) - font.getlength(text[:i]) + self.pair[which][2] * high * 2 for i in range(len(text)))

    def text(self, text, x, y, which=0, high=None, colour=WHITE, shade=0.75):
        """At its left edge, with the middle of its H at y. All in pixels."""
        high = high or WORD * self.s
        font, more = self.font(which, high), self.pair[which][2] * high * 2
        mask = Image.new('L', self.image.size)
        draw = ImageDraw.Draw(mask)
        for i, sign in enumerate(text):
            draw.text((x + font.getlength(text[:i + 1]) - font.getlength(sign) + more * i, y + high / 2), sign, 255, font, anchor='ls')
        self.put(mask, colour, shade, high * 0.22)
        self.measure(text, mask, colour, font, high)

    def measure(self, text, mask, colour, font, high):
        """How well one can read it: the contrast to the lightest part of what is right around the letters, and how high its x is."""
        ink = np.asarray(mask)
        around = (np.asarray(mask.filter(ImageFilter.MaxFilter(2 * max(2, round(high * 0.15)) + 1))) > 128) & (ink == 0)
        behind = np.percentile(brightness(np.asarray(self.image)[around]), 95)
        x = font.getbbox('x', anchor='ls')
        self.seen.append(((brightness(np.array([colour]))[0] + 0.05) / (behind + 0.05), x[3] - x[1], text))

    def put(self, mask, colour, shade=0.75, soft=2.0):
        dark = mask.filter(ImageFilter.GaussianBlur(max(soft, 1)))
        self.image.paste((8, 7, 6), None, dark.point(lambda v: min(255, int(v * 1.5 * shade))))
        self.image.paste(colour, None, mask)

    def darken(self, much):
        """`much` is a picture of numbers from 0 to 1."""
        land = np.asarray(self.image, np.float32)
        self.image = Image.fromarray((land * (1 - much[..., None]) + np.array([9, 8, 8]) * much[..., None] + 0.5).astype(np.uint8))

    def aside(self):
        """Dark comes in from the left, and a little from below. The rest of the picture stays as it is."""
        x, y = np.linspace(0, 1, self.w)[None], np.linspace(0, 1, self.h)[:, None]
        side = 0.86 * (1 - smooth(0.0, 0.52 if self.w > self.h * 1.5 else 0.66, x))
        self.darken(1 - (1 - side * (0.55 + 0.45 * smooth(0.0, 0.6, y))) * (1 - 0.6 * smooth(0.84, 1.0, y)))

    def below(self):
        y = np.linspace(0, 1, self.h)[:, None] * np.ones((1, self.w))
        self.darken(0.88 * smooth(0.85, 0.97, y))

    def line(self, x, y, wide):
        """It runs out to the right."""
        thick = max(1, round(0.42 * self.s))
        mask = np.zeros((self.h, self.w), np.uint8)
        x, y, wide = round(x), round(y), round(wide)
        mask[y:y + thick, x:x + wide] = (255 * (1 - smooth(0.45, 1, np.linspace(0, 1, wide)))).astype(np.uint8)
        self.put(Image.fromarray(mask), GOLD, 0.4)

    def button(self, name, x, middle):
        """A sign of the controller. Gives how wide it is: words come after that, so every family of signs fits."""
        high = 12.5 * self.s
        if name == 'stick':
            side = 8 * 64
            sign = Image.new('L', (side, side))
            draw = ImageDraw.Draw(sign)
            draw.ellipse((40, 40, side - 40, side - 40), outline=255, width=36)
            draw.ellipse((150, 150, side - 150, side - 150), fill=255)
            sign = sign.resize((round(high), round(high)), Image.Resampling.BOX)
        else:
            sign = Image.open(ROOT / 'game/interface/buttons' / f'{name}.png').convert('RGBA')
            sign = Image.fromarray((np.asarray(sign, np.float32)[..., 3] * np.asarray(sign, np.float32)[..., :3].mean(2) / 255).astype(np.uint8))
            sign = sign.crop(sign.getbbox())
            wide = high * (0.92 if sign.width < sign.height * 1.2 else 0.8)
            sign = sign.resize((round(wide * sign.width / sign.height), round(wide)), Image.Resampling.BOX)
        mask = Image.new('L', self.image.size)
        mask.paste(sign, (round(x), round(middle - sign.height / 2)))
        self.put(mask, WHITE, 0.6)
        return sign.width

    def foot(self, left, right):
        """Going back stands on the left, below the words. What else one can do stands on the right."""
        s, y = self.s, self.h - FOOT * self.s
        high, gap = SMALL * s, 3.6 * s
        sign, word = left
        self.text(word, EDGE * s + self.button(sign, EDGE * s, y) + gap, y, 1, high)
        x = self.w - EDGE * s
        for signs, word in reversed(right):
            x -= self.wide(word, 1, high)
            self.text(word, x, y, 1, high)
            for sign in reversed(signs):
                measured = Page.__new__(Page)
                measured.__dict__ = {**self.__dict__, 'image': Image.new('RGB', self.image.size)}
                x -= measured.button(sign, 0, y) + gap
                self.button(sign, x, y)
            x -= 15 * s


def brightness(colours):
    """As WCAG has it, from 0 to 1."""
    c = np.asarray(colours, np.float64) / 255
    return np.where(c <= 0.03928, c / 12.92, ((c + 0.055) / 1.055) ** 2.4) @ np.array([0.2126, 0.7152, 0.0722])


def tell(name, page):
    least, low = min(page.seen), min(page.seen, key=lambda one: one[1])
    print(f'{name}: the least contrast is {least[0]:.1f} ({least[2]}), the lowest x {low[1]:.1f} pixels ({low[2]})')
    return page.image


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def pause(picture, pair, fonts, chosen=0):
    page = Page(picture, pair, fonts)
    page.aside()
    s, words = page.s, ['Resume', 'Map', 'Options', 'Controls', 'Back to title', 'Quit']
    last = page.h - (FOOT + 26) * s
    for i, word in enumerate(words):
        y = last - PITCH * s * (len(words) - 1 - i)
        page.text(word, EDGE * s, y, colour=GOLD if i == chosen else WHITE)
        if i == chosen:
            page.line(EDGE * s, y + 7.6 * s, 118 * s)
    page.foot(('switch_button_b', 'Back'), [(['switch_button_a'], 'Choose')])
    return tell(f'pause {pair} {page.w}', page)


# --- The signs of the map: flat, white, one size. Drawn here on a field of 100 x 100, on which each fills about 80. ------------------------------------------------

def sign_house(draw):
    draw.polygon([(50, 10), (94, 48), (86, 57), (50, 27), (14, 57), (6, 48)], fill=255)
    draw.polygon([(50, 36), (80, 61), (80, 88), (60, 88), (60, 64), (40, 64), (40, 88), (20, 88), (20, 61)], fill=255)


def sign_fire(draw):
    def flame(size, foot):
        side = [(0, -78), (7, -62), (22, -46), (29, -26), (24, -9), (10, 0)]
        turned = [(-10, 0), (-25, -10), (-28, -28), (-17, -44), (-13, -30), (-4, -52)]
        return [(50 + x * size, foot + y * size) for x, y in curve(side + turned)]
    draw.polygon(flame(1, 80), fill=255)
    draw.polygon(flame(0.45, 78), fill=0)
    draw.rounded_rectangle((16, 85, 84, 93), 4, fill=255)


def sign_stone(draw):
    draw.polygon(curve([(20, 92), (15, 60), (22, 24), (38, 8), (62, 8), (78, 24), (85, 60), (80, 92)]), fill=255)
    turns = [(50 + (2 + 2.5 * a) * math.cos(a + 0.6), 49 + (2 + 2.5 * a) * math.sin(a + 0.6)) for a in np.linspace(0, 9.2, 80)]
    draw.line(turns, fill=0, width=6, joint='curve')


def sign_seed(draw):
    for turn in (-52, 0, 52):
        a = math.radians(turn - 90)
        place = [(12, 0), (34, 13), (62, 7), (78, 0), (62, -7), (34, -13)]
        draw.polygon(curve([(50 + x * math.cos(a) - y * math.sin(a), 88 + x * math.sin(a) + y * math.cos(a)) for x, y in place]), fill=255)
    draw.ellipse((42, 80, 58, 96), fill=255)


def curve(points):
    """A round line through the points, all around."""
    n, out = len(points), []
    for i in range(n):
        a, b, c, d = (np.array(points[(i + j) % n], float) for j in (-1, 0, 1, 2))
        for t in np.linspace(0, 1, 10, endpoint=False):
            out.append(tuple(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)))
    return out


SIGNS = {'house': sign_house, 'fire': sign_fire, 'stone': sign_stone, 'seed': sign_seed}


def sign(name, side):
    large = Image.new('L', (800, 800))
    class Larger:
        def __init__(self, draw): self.draw = draw
        def __getattr__(self, what):
            def do(points, *others, width=None, **more):
                points = [tuple(8 * v for v in p) for p in points] if isinstance(points[0], tuple) else tuple(8 * v for v in points)
                if width: more['width'] = 8 * width
                getattr(self.draw, what)(points, *(8 * o for o in others), **more)
            return do
    SIGNS[name](Larger(ImageDraw.Draw(large)))
    return large.resize((side, side), Image.Resampling.BOX)


def land_map(picture, pair, fonts, view, places, her, name=None):
    page = Page(picture, pair, fonts)
    x, y, near = view
    s = page.s
    at = lambda place: (page.w / 2 + (place[0] - x) * near, page.h / 2 + (place[1] - y) * near)
    side = round(max(12.5 * s, 22))
    for kind, *place in places:
        px, py = at(place)
        if not (EDGE * s / 2 < px < page.w and 0 < py < page.h - 30 * s):
            continue
        mask = Image.new('L', page.image.size)
        mask.paste(sign(kind, side), (round(px - side / 2), round(py - side / 2)))
        page.put(mask, WHITE, 1.3, side * 0.10)
        page.measure(kind, mask, WHITE, page.font(0, side), side * 0.5)
        if name and tuple(place) == name[0]:
            page.text(name[1], px + side * 0.72, py, 0, SMALL * s, shade=1.6)
    # Taper: the only colour. The point says where she looks.
    px, py = at(her[:2])
    turn, r = math.radians(her[2]), side * 0.42
    large = Image.new('L', (page.w, page.h))
    k = 6
    field = Image.new('L', (side * 2 * k, side * 2 * k))
    shape = [(1.55, 0), (0.55, 0.78), (-0.35, 0.92), (-0.95, 0), (-0.35, -0.92), (0.55, -0.78)]
    ends = [(side * k + r * k * (a * math.cos(turn) - b * math.sin(turn)), side * k + r * k * (a * math.sin(turn) + b * math.cos(turn))) for a, b in shape]
    tip, rest = ends[0], ends[1:]
    draw = ImageDraw.Draw(field)
    draw.ellipse([side * k - r * k * 0.86, side * k - r * k * 0.86, side * k + r * k * 0.86, side * k + r * k * 0.86], fill=255)
    draw.polygon([tip] + [(side * k + r * k * 0.86 * math.cos(turn + b), side * k + r * k * 0.86 * math.sin(turn + b)) for b in (0.98, -0.98)], fill=255)
    large.paste(field.resize((side * 2, side * 2), Image.Resampling.BOX), (round(px - side), round(py - side)))
    page.put(large, GOLD, 1.0, side * 0.1)
    page.below()
    page.foot(('switch_button_b', 'Back'), [(['stick'], 'Move'), (['xbox_lb', 'xbox_rb'], 'Zoom')])
    return tell(f'map {pair} {page.w}', page)


def main():
    folder, fonts = Path(sys.argv[1]), Path(sys.argv[2])
    dry = [('house', 40, 612), ('fire', 300, 822), ('fire', 668, 600), ('stone', 1230, 326), ('seed', 1052, 764)]
    for size in ('1920', '640'):
        for state, scene in (('dry', 'scene-dry'), ('awake', 'scene-awake')):
            for pair in PAIRS:
                if (folder / f'{scene}-{size}.png').exists():
                    pause(Image.open(folder / f'{scene}-{size}.png'), pair, fonts).save(folder / f'pause-{state}-{pair}-{size}.png')
            her = (770, 640, 25) if state == 'dry' else (770, 640, 200)
            for pair in PAIRS:
                land_map(Image.open(folder / f'land-{state}-{size}.png'), pair, fonts, (770, 640, 1.2 if size == '1920' else 0.56), dry, her).save(folder / f'map-{state}-{pair}-{size}.png')
    for pair in PAIRS:
        for state in ('dry', 'awake'):
            land_map(Image.open(folder / f'land-{state}-near.png'), pair, fonts, (640, 760, 2.2), dry, (560, 800, 170), ((300, 822), 'The village')).save(folder / f'map-{state}-{pair}-near.png')


if __name__ == '__main__':
    main()
