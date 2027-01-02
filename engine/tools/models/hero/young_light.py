"""What of Taper at six belongs together in the model that the game draws (light.py), in the way of her_light.py."""
from functools import lru_cache

import numpy as np

import hats
import young
from body import settle
from cut import Cut
from faces import FACES
from head import Head
from her_light import mask_of, net

POSE = 'stand'
GLAD, SHUT = (72, .060, .680, 16, 16), (64, .300, .520, 14, 6)  # as in her_light.py


@lru_cache
def person():
    return young.person(young.POSES[POSE])


def feels(feeling):
    p, cut = dict(young.POSES[POSE], feel=feeling), Cut(young.MATTERS)
    young.her_head(cut, person(), p)
    cut.later = [(part, job) for part, job in cut.later if part in (cut.parts['head'], cut.parts['marks'])]
    settle(cut)
    return cut


def mask(area, feeling):
    return mask_of(Head(**dict(FACES['young'], **young.FELT[feeling], neck_form=person().neck_in_head())), person(), area)


def skirt_net():
    grid = young.skirt_as(person(), young.POSES[POSE])
    r = np.linspace(0, 1, grid.shape[0])[:, None]
    return net(grid, young.her.thin(r, np.linspace(0, 1, grid.shape[1])[None], .24, .16, True), 9, 32, closed=True)


LEAST = {'smock': .40, 'smock2': .40, 'hair': .50, 'hair2': .50}
GROUPS = [
    dict(name='face', parts=['head'], bake=['marks'], how='plain', faces=1200, small=330, sharp=2.0, out=.10, below='hair'),
    dict(name='hair', parts=['hair'], how='skin', fine=.055, faces=640, sharp=1.3, out=.2),
    *[dict(name=f'plait{s}', parts=[f'plait{s}'], how='skin', fine=.045, faces=260, small=90, sharp=1.3, out=.15) for s in (1, -1)],
    dict(name='breast', parts=['chest'], how='plain', faces=220, out=.15),
    dict(name='dress', parts=['dress', 'collar', 'roll*'], how='skin', fine=.06, faces=700, sharp=1.2, out=.20),
    *[dict(name=f'arm{s}', parts=[f'arm{s}'], how='plain', faces=560, out=.10) for s in (-1, 1)],
    *[dict(name=f'boot{s}', parts=[f'boot{s}', f'sole{s}', f'leg{s}'], how='skin', fine=.07, faces=340, out=.15) for s in (1, -1)],
    dict(name='skirt', parts=['skirt'], form=skirt_net, how='given', small=300, out=.14, sharp=1.1),
    dict(name='glad', of='glad', parts=['head'], bake=['marks'], form=lambda: mask(GLAD, 'glad'), how='given', sharp=2.0, out=.30),
    dict(name='shut', of='shut', parts=['head'], bake=['marks'], form=lambda: mask(SHUT, 'shut'), how='given', sharp=1.6, out=.30), hats.GROUP]


def things():
    return {**{name: feels(name) for name in ('glad', 'shut')}, 'hat': hats.alone(person(), 0, 0)}
