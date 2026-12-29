"""One page for whoever chooses: pictures with a large number, a name, and one sentence below it."""
import numpy as np
from PIL import Image, ImageDraw

from brush import Paper, letters, rgb

INK = 0x2E2620


def fold(text, size, wide):
    f = letters(size); out = ['']
    for w in text.split():
        t = (out[-1]+' '+w).strip()
        if f.getlength(t) > wide and out[-1]: out.append(w)
        else: out[-1] = t
    return out


def sheet(path, title, line, cells, columns, tone=0xEFE4CC, gap=36, size=30, top=150, first=1):
    """cells: (picture, name, sentence). All pictures of a row have the same height"""
    rows = [cells[i:i+columns] for i in range(0, len(cells), columns)]; w = max(sum(c[0].shape[1] for c in r)+gap*(len(r)+1) for r in rows); say = int(size*1.55); texts = [[fold(c[2], size, c[0].shape[1]-20) for c in r] for r in rows]
    foot = [int(size*2.3)+say*max(len(t) for t in r)+gap for r in texts]; h = top+sum(max(c[0].shape[0] for c in r)+f for r, f in zip(rows, foot))+gap; p = Paper(w, h, tone, 9); y = top; words = [(gap, top*.36, title, int(size*1.7), True), (gap, top*.74, line, size, False)]; n = first
    for r, t, f in zip(rows, texts, foot):
        x = gap; hh = max(c[0].shape[0] for c in r)
        for (im, name, _), lines in zip(r, t):
            p.im[y:y+im.shape[0], x:x+im.shape[1]] = im; words.append((x, y+hh+size*1.25, f'{n}', int(size*2.1), True)); words.append((x+size*(1.9 if n < 10 else 3.1), y+hh+size*1.25, name, int(size*1.25), True)); words += [(x, y+hh+size*2.9+i*say, l, size, False) for i, l in enumerate(lines)]; n += 1; x += im.shape[1]+gap
        y += hh+f
    im = Image.fromarray((np.clip(p.im, 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im); c = tuple(int(q*255) for q in rgb(INK))
    for x, yy, t, s, b in words: d.text((x, yy), t, font=letters(s, b), fill=c, anchor='lm')
    im.save(path); return im.size


MARK = 0xC4571C


def page(path, title, line, cells, columns, tone, wide=930, before='afraid: '):
    """Several pictures of each: (number, (name, what it is, all day, when afraid, why I would keep it), [large, small, asleep]). They lie on one paper, without frames"""
    big = max(c[2][0].shape[0] for c in cells); say = 40; tall = big+90+say*3+66; rows = -(-len(cells)//columns); W, H = 60+columns*wide, 190+rows*tall+20; p = Paper(W, H, tone, 9); words = [(60, 74, title, 78, True, INK), (62, 142, line, 36, False, INK)]
    for i, (n, (name, what, day, fear, why), (a, b, c)) in enumerate(cells):
        x, y = 60+i % columns*wide, 190+i//columns*tall
        for r, X, Y in ((a, x, y), (b, x+a.shape[1]+6, y+20), (c, x+a.shape[1]+6, y+big-c.shape[0]-10)): p.im[Y:Y+r.shape[0], X:X+r.shape[1]] *= r
        words += [(x, y+big+40, str(n), 96, True, INK), (x+(64 if n < 10 else 104), y+big+46, name, 56, True, INK)]; words += [(x+2, y+big+104+j*say, t, 34, False, INK) for j, t in enumerate((what, day, before+fear))]
        if why: words.append((x+2, y+big+104+3*say, '\u2605'+why, 32, False, MARK))
    im = Image.fromarray((np.clip(p.im, 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im)
    for x, y, t, s, head, c in words:
        c = tuple(int(q*255) for q in rgb(c))
        if t[0] == '\u2605': r = 13; q = [(x+14+np.sin(a*np.pi/5)*(r if a % 2 == 0 else r*.45), y-np.cos(a*np.pi/5)*(r if a % 2 == 0 else r*.45)) for a in range(10)]; d.polygon(q, fill=c); t = t[1:]; x += 38
        d.text((x, y), t, font=letters(s, head), fill=c, anchor='lm')
    im.save(path); return im.size
