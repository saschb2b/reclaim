import sys; sys.path.insert(0, 'tools/sketch')
import sketch as s
from lands import LANDS
from multiprocessing import Pool
from PIL import Image, ImageDraw
JOBS = [(n, at, w) for n, at in (('a', (3560, 3300)), ('b', (560, 3800)), ('c', (2520, 6350))) for w in (1, 2, 4)]
def one(j):
    n, at, w = j; land = LANDS[n]; z, lake = s.build(land); return s.camera(n, land, z, lake, at, (.73, -.44, .52), 2, w)
if __name__ == '__main__':
    with Pool(5) as pool: pics = pool.map(one, JOBS)
    out = Image.new('RGB', (3*640, 3*392), (247, 244, 238)); d = ImageDraw.Draw(out)
    for i, (p, j) in enumerate(zip(pics, JOBS)):
        a, b = i % 3*640, i//3*392; out.paste(p.resize((632, 356)), (a, b+30)); d.text((a+6, b+3), f"{j[0].upper()}: {'as the game shows it now' if j[2] == 1 else f'{j[2]} times as wide'}", font=s.font(18), fill=(30, 26, 34))
    out.save(s.OUT + 'wide.png')
