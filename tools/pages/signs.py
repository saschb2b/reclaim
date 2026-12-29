"""The signs of the map: flat, white, one size. Each is drawn on a field of 100 x 100, of which it fills about 80. tools/letters.py packs them for the game."""
import math
from PIL import Image, ImageDraw

FINER = 8


def curve(points):
    """A round line through the points, all around."""
    n, out = len(points), []
    for i in range(n):
        a, b, c, d = (points[(i + j) % n] for j in (-1, 0, 1, 2))
        for step in range(10):
            t = step / 10
            out.append(tuple(0.5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t ** 3) for k in (0, 1)))
    return out


def house(area, line, ring):
    area([(50, 10), (94, 48), (86, 57), (50, 27), (14, 57), (6, 48)])
    area([(50, 36), (80, 61), (80, 88), (60, 88), (60, 64), (40, 64), (40, 88), (20, 88), (20, 61)])


def fire(area, line, ring):
    def flame(size, foot):
        side = [(0, -78), (7, -62), (22, -46), (29, -26), (24, -9), (10, 0)]
        turned = [(-10, 0), (-25, -10), (-28, -28), (-17, -44), (-13, -30), (-4, -52)]
        return [(50 + x * size, foot + y * size) for x, y in curve(side + turned)]
    area(flame(1, 80))
    area(flame(0.45, 78), 0)
    line([(20, 89), (80, 89)], 8)


def stone(area, line, ring):
    area(curve([(20, 92), (15, 60), (22, 24), (38, 8), (62, 8), (78, 24), (85, 60), (80, 92)]))
    turns = [i * 9.2 / 79 for i in range(80)]
    line([(50 + (2 + 2.5 * a) * math.cos(a + 0.6), 49 + (2 + 2.5 * a) * math.sin(a + 0.6)) for a in turns], 6, 0)


def seed(area, line, ring):
    for turn in (-52, 0, 52):
        a = math.radians(turn - 90)
        place = [(11, 0), (31, 12), (57, 6.5), (71, 0), (57, -6.5), (31, -12)]
        area(curve([(50 + x * math.cos(a) - y * math.sin(a), 84 + x * math.sin(a) + y * math.cos(a)) for x, y in place]))
    ring(50, 84, 8)


def her(area, line, ring):
    """Taper. The point says where she looks: to the right, before the game turns it."""
    r = 36
    ring(50, 50, r)
    area([(50 + 1.68 * r, 50)] + [(50 + r * math.cos(b), 50 + r * math.sin(b)) for b in (0.98, -0.98)])


def stick(area, line, ring):
    ring(50, 50, 44)
    ring(50, 50, 34, 0)
    ring(50, 50, 21)


def key(area, line, ring):
    """A key of the keyboard. The game makes it as wide as its name, so its middle is straight."""
    area([(14, 28), (86, 28), (86, 72), (14, 72)])
    area([(28, 14), (72, 14), (72, 86), (28, 86)])
    for x, y in ((28, 28), (72, 28), (72, 72), (28, 72)):
        ring(x, y, 14)


SIGNS = (house, fire, stone, seed, her, stick, key)  # in the order of Sign in game/play/ink.h


def sign(draws, side, edge=0):
    """A picture in white on black, FINER times as large, with so many dark pixels around the field."""
    all_of_it = (side + 2 * edge) * FINER
    large = Image.new('L', (all_of_it, all_of_it))
    draw = ImageDraw.Draw(large)
    much = side * FINER / 100
    at = lambda points: [(edge * FINER + x * much, edge * FINER + y * much) for x, y in points]

    def area(points, light=255):
        draw.polygon(at(points), fill=light)

    def ring(x, y, r, light=255):
        draw.ellipse([*at([(x - r, y - r)])[0], *at([(x + r, y + r)])[0]], fill=light)

    def line(points, wide, light=255):
        draw.line(at(points), fill=light, width=round(wide * much), joint='curve')
        for x, y in (points[0], points[-1]):
            ring(x, y, wide / 2, light)

    draws(area, line, ring)
    return large
