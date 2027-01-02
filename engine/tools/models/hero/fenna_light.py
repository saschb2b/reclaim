"""What of Fenna belongs together in the model that the game draws (light.py), in the way of young_light.py."""
from functools import lru_cache

import fenna
from body import settle
from cut import Cut
from faces import FACES
from head import Head
from her_light import mask_of

POSE = 'stand'
GLAD, SHUT = (72, .060, .680, 16, 16), (64, .300, .520, 14, 6)  # as in her_light.py


@lru_cache
def person():
    return fenna.person(fenna.POSES[POSE])


def feels(feeling):
    p, cut = dict(fenna.POSES[POSE], feel=feeling), Cut(fenna.MATTERS)
    fenna.her_head(cut, person(), p)
    cut.later = [(part, job) for part, job in cut.later if part in (cut.parts['head'], cut.parts['marks'])]
    settle(cut)
    return cut


def mask(area, feeling):
    return mask_of(Head(**dict(FACES['fenna'], **fenna.FELT[feeling], neck_form=person().neck_in_head())), person(), area)


LEAST = {name: .44 for name in ('jacket', 'cloth', 'cloth2', 'hair', 'hair2', 'linen')}
GROUPS = [
    dict(name='face', parts=['head'], bake=['marks'], how='plain', faces=1100, small=330, sharp=2.0, out=.10, below='hair'),
    dict(name='hair', parts=['hair', 'cloth', 'ends'], how='skin', fine=.055, faces=1100, sharp=1.3, out=.2),
    dict(name='tuft', parts=['tuft'], how='skin', fine=.045, faces=420, small=120, sharp=1.3, out=.15),
    dict(name='breast', parts=['chest'], how='plain', faces=140, out=.15),
    dict(name='scarf', parts=['scarf'], how='skin', fine=.06, faces=220, out=.15),
    dict(name='dress', parts=['jacket', 'overlap', 'collar', 'cuff*', 'jacket hem', 'patch', 'rope', 'knot', 'strips*'], bake=['stitches'], how='skin', fine=.06, faces=1300, sharp=1.2, out=.20),
    dict(name='pouch', parts=['pouch', 'pebbles'], how='skin', fine=.05, faces=160, out=.15),
    *[dict(name=f'arm{s}', parts=[f'arm{s}'], how='plain', faces=560, out=.10) for s in (-1, 1)],
    *[dict(name=f'boot{s}', parts=[f'boot{s}', f'sole{s}', f'leg{s}', f'wound{s}'], how='skin', fine=.07, faces=460, out=.15) for s in (1, -1)],
    dict(name='glad', of='glad', parts=['head'], bake=['marks'], form=lambda: mask(GLAD, 'glad'), how='given', sharp=2.0, out=.30),
    dict(name='shut', of='shut', parts=['head'], bake=['marks'], form=lambda: mask(SHUT, 'shut'), how='given', sharp=1.6, out=.30)]


def things():
    return {name: feels(name) for name in ('glad', 'shut')}
