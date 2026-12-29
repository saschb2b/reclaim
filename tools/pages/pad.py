"""The controller of the Controls page: our own drawing, like no maker's, with the six buttons left out. The game puts the signs of the family there that one holds.

tools/letters.py packs it. The numbers for the places of the buttons are in game/play/page_view.cpp, too. It is drawn on a field of 512 x 300. The first cell has its body, the second what lies on it if the left stick is above the cross, and the third if it is below.
"""
import math

from PIL import Image, ImageDraw

from pages.signs import curve

WIDE, HIGH = 512, 300
FACE, APART = (364, 128), 31          # the middle of the four buttons, and how far each is from there
SHOULDER, TRIGGER = (364, 53), (364, 20)
HALF = [(256, 80), (300, 80), (330, 76), (372, 72), (412, 82), (442, 112), (460, 162), (472, 214), (474, 258), (458, 284), (430, 280), (404, 252), (372, 224), (330, 216), (256, 216)]


def body(draw, much):
    right = HALF
    left = [(WIDE - x, y) for x, y in reversed(HALF[1:-1])]
    draw.polygon([(x * much, y * much) for x, y in curve(right + left)], fill=255)
    for middle in (SHOULDER[0], WIDE - SHOULDER[0]):
        side = 1 if middle > WIDE / 2 else -1
        for y, high, inside, outside in ((SHOULDER[1], 25, 56, 50), (TRIGGER[1], 29, 34, 36)):
            x0, x1 = sorted((middle - side * inside, middle + side * outside))
            draw.rounded_rectangle([x0 * much, (y - high / 2) * much, x1 * much, (y + high / 2) * much], high * 0.42 * much, fill=255)


def details(draw, much, is_even):
    def ring(x, y, r, wide):
        draw.ellipse([(x - r) * much, (y - r) * much, (x + r) * much, (y + r) * much], outline=255, width=round(wide * much))

    def cross(x, y, size, thick):
        points = []
        for turn in range(4):
            a = turn * math.pi / 2
            for px, py in ((-thick, -thick), (-thick, -size), (thick, -size)):
                points.append((x + px * math.cos(a) - py * math.sin(a), y + px * math.sin(a) + py * math.cos(a)))
        draw.line([(px * much, py * much) for px, py in points + points[:2]], fill=255, width=round(3 * much), joint='curve')

    above, below = (WIDE - FACE[0], FACE[1]), (212, 184)
    left, plus = (below, above) if is_even else (above, below)
    for x, y in (left, (WIDE - below[0], below[1])):
        ring(x, y, 27, 3)
        ring(x, y, 18, 3)
    cross(*plus, 23, 8)
    for x in (232, 280):
        ring(x, 118, 6, 3)


def pictures(finer):
    out = []
    for which in range(3):
        large = Image.new('L', (WIDE * finer, HIGH * finer))
        draw = ImageDraw.Draw(large)
        if which == 0:
            body(draw, finer)
        else:
            details(draw, finer, which == 2)
        out.append(large)
    return out

