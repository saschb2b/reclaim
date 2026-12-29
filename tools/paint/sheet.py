"""One page for whoever chooses: pictures with a large number, a name, and one sentence below it."""
import numpy as np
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
    from PIL import Image, ImageDraw
    im = Image.fromarray((np.clip(p.im, 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im); c = tuple(int(q*255) for q in rgb(INK))
    for x, yy, t, s, b in words: d.text((x, yy), t, font=letters(s, b), fill=c, anchor='lm')
    im.save(path); return im.size
