"""The controller of the Controls page: our own drawing, like no maker's, with the six buttons left out. The game puts the signs of the family there that one holds.

tools/letters.py packs it. The numbers for the places of the buttons are in game/play/page_view.cpp, too. It is drawn on a field of 512 x 300. The first cell has its body, the second what lies on it if the left stick is above the cross, and the third if it is below.
"""
import math

from PIL import Image, ImageDraw


WIDE, HIGH = 512, 300
FACE, APART = (364, 128), 31          # the middle of the four buttons, and how far each is from there
SHOULDER, TRIGGER = (364, 57), (364, 23)
GAP = 4
HALF = [(256, 80), (300, 80), (330, 76), (372, 72), (412, 82), (442, 112), (460, 162), (472, 214), (474, 258), (458, 284), (430, 280), (404, 252), (372, 224), (330, 216), (256, 216)]


def smooth(points):
    """A line without a kink that goes past the points, not through them."""
    n, out = len(points), []
    for i in range(n):
        a, b, c, d = (points[(i + j) % n] for j in range(4))
        for step in range(12):
            t = step / 12
            out.append(tuple(((1 - t) ** 3 * a[k] + (3 * t ** 3 - 6 * t * t + 4) * b[k] + (-3 * t ** 3 + 3 * t * t + 3 * t + 1) * c[k] + t ** 3 * d[k]) / 6 for k in (0, 1)))
    return out


def body(draw, much):
    """From the back to the front: the triggers, the shoulder buttons, the body. Each cuts a gap of one width out of what lies behind it."""
    whole = [(x * much, y * much) for x, y in smooth(HALF + [(WIDE - x, y) for x, y in reversed(HALF[1:-1])])]
    for y, high, low, inside, outside in ((TRIGGER[1], 30, 30, 34, 38), (SHOULDER[1], 25, 40, 58, 54)):
        for side in (1, -1):
            middle = WIDE / 2 + side * (SHOULDER[0] - WIDE / 2)
            x0, x1 = sorted((middle - side * inside, middle + side * outside))
            for more, light in ((GAP, 0), (0, 255)):
                draw.rounded_rectangle([(x0 - more) * much, (y - high / 2 - more) * much, (x1 + more) * much, (y - high / 2 + low + 14 + more) * much], (12 + more) * much, fill=light)
    draw.line(whole + whole[:2], fill=0, width=round(2 * GAP * much), joint='curve')
    draw.polygon(whole, fill=255)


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

