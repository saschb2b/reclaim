"""Finds borders of tiles and of pieces that one sees on the sheet of the map.

    map_shot FOLDER/dry- land=dry passes=8 view=sheet:3840:2400:960:600:2
    python tools/pages/seams.py FOLDER/dry-sheet.png [crops=PICTURE]

At every border it takes the step between the columns, or the rows, on both sides of it, over 32 pixels along it, and divides that by the steps of the ground around it.
Of all places on the sheet that are no border one in a thousand is over the limit. A border that nobody sees has no more of them than that. The crops show the largest:
the wall of a house may stand on a border, so somebody has to look.
"""
import sys

import numpy as np
from PIL import Image

FINE = 2                   # pixels of the sheet for one of the land
TILE = (224 * 16 / 9, 224)  # of the land, for a window of 16 to 9 (LandView::above)
PIECE = 512                # LandModel::kSide cells
LONG, AROUND = 32, 24


def steps(light):
    """How much larger the step before each column is than those around it, for each part of the picture that is LONG rows high."""
    at = [np.roll(light, -k, 1) for k in range(-4, 4)]
    pairs = [(at[i] + at[i + 1]) / 2 for i in range(0, 8, 2)]
    jump = pairs[2] - pairs[1] - (pairs[3] - pairs[2] + pairs[1] - pairs[0]) / 2  # less than what goes on there anyway
    parts = jump.shape[0] // LONG
    mean = np.abs(jump[:parts * LONG].reshape(parts, LONG, -1).mean(1))
    kernel = np.ones(2 * AROUND + 1)
    kernel[AROUND - 3:AROUND + 4] = 0
    near = np.stack([np.convolve(row, kernel / kernel.sum(), "same") for row in mean])
    size = mean / (near + 0.6)
    size[:, :30] = size[:, -30:] = 0
    return size


def look(path):
    light = np.asarray(Image.open(path).convert("RGB"), np.float32) @ np.float32([0.3, 0.59, 0.11])
    found = []
    for is_column, picture in ((True, light), (False, light.T)):
        size = steps(picture)
        for name, part in (("tile", TILE[0 if is_column else 1]), ("piece", PIECE)):
            borders = [round(i * part * FINE) for i in range(1, 99) if i * part * FINE < picture.shape[1] - 30]
            is_border = np.zeros(size.shape[1], bool)
            for at in borders:
                is_border[at - 1:at + 2] = True
            limit = np.quantile(size[:, ~is_border], 0.999)
            most = np.maximum(np.maximum(size[:, :-2], size[:, 1:-1]), size[:, 2:])  # a border may be a pixel aside
            here = most[:, [at - 1 for at in borders]]
            over = np.argwhere(here > limit)
            found += [(here[part_, i] / limit, is_column, borders[i], part_ * LONG, path) for part_, i in over]
            print(f"{path}: {name} {'columns' if is_column else 'rows'}: {len(over)} of {here.size} over the limit, {np.mean(most > limit) * here.size:.1f} by chance, the largest {here.max() / limit:.1f} times", flush=True)
    return found


def main():
    paths = [arg for arg in sys.argv[1:] if "=" not in arg]
    crops = [arg[6:] for arg in sys.argv[1:] if arg.startswith("crops=")]
    if not paths:
        sys.exit(__doc__)
    found = sorted((one for path in paths for one in look(path)), key=lambda one: -one[0])
    for much, is_column, at, along, path in found[:12]:
        print(f"{much:.1f} times at {'x' if is_column else 'y'} = {at / FINE:.0f} of the land, from {along // FINE} on, {path}")
    if crops:
        sheet = Image.new("RGB", (4 * 480, 3 * 360))
        for i, (_, is_column, at, along, path) in enumerate(found[:12]):
            x, y = (at, along + LONG // 2) if is_column else (along + LONG // 2, at)
            part = Image.open(path).convert("RGB").crop((x - 80, y - 60, x + 80, y + 60)).resize((476, 356), Image.Resampling.NEAREST)
            sheet.paste(part, (i % 4 * 480, i // 4 * 360))
        sheet.save(crops[0])


if __name__ == "__main__":
    main()
