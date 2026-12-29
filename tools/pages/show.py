"""Three ways to draw the map, and the pause out of the same stuff: every state, large and small, and all of them beside each other.

    python tools/pages/show.py DRY.png GREEN.png            # pictures of the game for what lies behind the pages (`reclaim.py build shot` makes them)
    python tools/pages/show.py DRY.png GREEN.png glass      # one way alone
Into .build/shots/map-study/. About a minute and a half with eight programs at once, and half a minute for one way.
"""
import sys
from multiprocessing import Pool
from common import *
import clay, cloth, glass

OUT = '.build/shots/map-study/'
WAYS = dict(cloth='Her wrap', glass='Taper and her soot', clay='The small one and its clay')
STATES = ('first-minute', 'after-hours', 'water-is-back', 'pause')
WORDS = (['Resume', 'Map', 'Options', 'Back to title', 'Quit'], 'Paused', 'The heath, evening')   # placeholders


def one(job):
    way, i, (W, H), dry, green = job; over = 2; scene = Image.open(green if i == 2 else dry).convert('RGB'); name = f'{OUT}{way}-{i+1}-{STATES[i]}-{W}x{H}.png'
    if i == 3:
        behind = np.asarray(scene.resize((W*over, H*over), Image.LANCZOS), F)/255 if way == 'cloth' else scene; a = dict(cloth=cloth, glass=glass, clay=clay)[way].pause(behind, W, H, over, *WORDS)
    else:
        land = Land(); st = state(land, i)
        a = cloth.map_page(land, st, W, H, over).finish() if way == 'cloth' else dict(glass=glass, clay=clay)[way].map_page(land, st, W, H, over, scene)
    save(a, name, over); return name


def beside(ways, size, name, wide):
    """A column for each way, a row for each state."""
    W, H = size; tall = wide*H//W; gap = 24; head = 96; sheet = np.ones(((tall+gap)*4+head, (wide+gap)*len(ways)+gap, 3), F)*rgb(246, 242, 234); im = Image.fromarray((sheet*255).astype(np.uint8))
    for c, way in enumerate(ways):
        for r, st in enumerate(STATES): im.paste(Image.open(f'{OUT}{way}-{r+1}-{st}-{W}x{H}.png').resize((wide, tall), Image.LANCZOS), (gap+c*(wide+gap), head+r*(tall+gap)))
        lines, _ = write(WAYS[way], gap+4+c*(wide+gap), 66, 40, c+1, .06); m = strokes((im.height, im.width), lines, 5); im = Image.composite(Image.new('RGB', im.size, (44, 32, 36)), im, Image.fromarray((m*255).astype(np.uint8)))
    im.save(OUT + name); return OUT + name


if __name__ == '__main__':
    dry, green, *only = sys.argv[1:]; ways = only or list(WAYS); os.makedirs(OUT, exist_ok=True)
    jobs = [(w, i, s, dry, green) for s in ((1920, 1080), (640, 480)) for w in ways for i in (2, 1, 0, 3)]
    with Pool(8) as pool:
        for name in pool.imap_unordered(one, jobs, 1): print(name, flush=True)
    if not only: print(beside(ways, (1920, 1080), 'all-1920x1080.png', 960)); print(beside(ways, (640, 480), 'all-640x480.png', 640))
