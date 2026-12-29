"""How steep has a rise to be before the camera shows it? 72 high, three times Taper, over so many pixels, and which way it looks."""
import sys; sys.path.insert(0, 'tools/sketch')
import numpy as np, sketch as s
from multiprocessing import Pool
from PIL import Image, ImageDraw
s.C = 8; N = 150; HIGH = 72
y, x = (np.mgrid[0:N, 0:N]+.5)*8; mid = 600
SUN = dict(north=(-.01, -.67, .75), south=(-.45, .50, .74))
def one(job):
    way, wide, sun, high, s.ROCK = (*job, 72, 1)[:5]; bend = 40*s.noise((N, N), 500, 4) ; u = dict(south=mid-y, north=y-mid, east=mid-x, west=x-mid)[way] + bend
    z = high*s.smooth(-wide/2, wide/2, u) + 5*s.noise((N, N), 160, 2)
    at = dict(south=(mid, mid+44), north=(mid, mid-max(44, wide/2+8)), east=(mid+70, mid), west=(mid-70, mid))[way]
    land = dict(sand=lambda a, b: np.zeros(np.shape(a), bool), places=[(0, 0)])
    return s.camera('x', land, z, np.zeros((N, N), bool), at, SUN[sun], scale=1.5 if False else 2)
def sheet(name, jobs, columns, words):
    with Pool(4) as pool: pics = pool.map(one, jobs)
    w, h = 398, 224; out = Image.new('RGB', (columns*(w+8), (len(jobs)//columns)*(h+34)), (247, 244, 238)); d = ImageDraw.Draw(out)
    for i, (p, t) in enumerate(zip(pics, words)):
        a, b = i % columns*(w+8), i//columns*(h+34); out.paste(p.resize((w, h)), (a, b+26)); d.text((a+4, b+2), t, font=s.font(16), fill=(30, 26, 34))
    out.save(s.OUT + name + '.png')
if __name__ == '__main__':
    wides = (900, 300, 150, 60)
    slope = lambda w: round(np.degrees(np.arctan(72*1.5/w)))
    sheet('rise-width', [('south', w, sun) for sun in SUN for w in wides], 4, [f'72 high over {w}, {slope(w)} degrees, sun in the {sun}' for sun in SUN for w in wides])
    ways = ('south', 'east', 'west', 'north')
    sheet('rise-way', [(w, 110, sun) for sun in SUN for w in ways], 4, [f'72 over 110, looks {w}, sun in the {sun}' for sun in SUN for w in ways])

    steps = [(h, round(h*1.5/np.tan(np.radians(a)))) for h in (12, 24, 48) for a in (20, 35, 50)]
    jobs = [('south', w, 'north', h, 0) for h, w in steps] + [('east', w, 'north', h, 0) for h, w in steps]
    sheet('rise-height', jobs, 9, [f'{way}: {h} high, {a} degrees' for way in ('south', 'east') for h in (12, 24, 48) for a in (20, 35, 50)])
