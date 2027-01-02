"""What of Okka belongs together in the model that the game draws, and how many triangles it gets there (light.py)."""
from functools import lru_cache

import numpy as np

import okka
from body import settle
from cut import Cut
from faces import FACES
from her_light import GLAD, SHUT, mask_of, net

POSE = 'neutral'


@lru_cache
def person():
    return okka.person(okka.POSES[POSE])


def feels(feeling):
    """Her head alone with one feeling."""
    p, cut = dict(okka.POSES[POSE], feel=feeling), Cut(okka.MATTERS)
    okka.her_head(cut, person(), p)
    cut.later = [(part, job) for part, job in cut.later if part in (cut.parts['head'], cut.parts['marks'])]
    settle(cut)
    return cut


def mask(area, feeling):
    w = person()
    return mask_of(okka.Okka(**dict(FACES['okka'], **okka.FELT[feeling], neck_form=w.neck_in_head())), w, area)


def skirt_net():
    return net(okka.skirt_as(person()), .24, 12, 40, closed=True)


def apron_net():
    return net(okka.apron_as(person())[0], .16, 9, 22)


LEAST = {'wood': .6, 'stocking': .75, 'boots': .45, 'skirt hem': .45, 'apron hem': .3, 'apron': .3, 'apron worn': .3, 'hair': .6}

GROUPS = [
    dict(name='face', parts=['head'], bake=['marks'], how='plain', faces=1300, small=330, sharp=1.9, out=.10, below='scarf'),
    dict(name='hair', parts=['hair'], how='skin', fine=.055, faces=260, out=.2),
    dict(name='scarf', parts=['scarf'], how='skin', fine=.055, faces=620, sharp=1.2, out=.2), dict(name='knot', parts=['knot'], how='plain', faces=110, out=.2), *[dict(name=f'end{s}', parts=[f'end{s}'], how='plain', faces=150, out=.2) for s in (-1, 1)],
    dict(name='breast', parts=['chest'], how='plain', faces=240, out=.15),
    dict(name='dress', parts=['jacket', 'collar', 'roll*', 'band'], how='skin', fine=.08, faces=1150, sharp=1.1, out=.25), dict(name='bow', parts=['bow'], how='plain', faces=220, out=.2),
    *[dict(name=f'arm{s}', parts=[f'arm{s}'], how='plain', faces=720, out=.10) for s in (-1, 1)],
    *[dict(name=f'boot{s}', parts=[f'boot{s}', f'sole{s}', f'welt{s}', f'lace{s}', f'leg{s}'], how='skin', fine=.075, faces=380) for s in (1, -1)],
    dict(name='skirt', parts=['skirt'], form=skirt_net, how='given', small=420, out=.14), dict(name='apron', parts=['apron'], form=apron_net, how='given', small=160, out=.14),
    dict(name='spoon', parts=['spoon'], how='plain', faces=90, out=.2),
    dict(name='glad', of='glad', parts=['head'], bake=['marks'], form=lambda: mask(GLAD, 'glad'), how='given', sharp=1.9, out=.30),
    dict(name='shut', of='shut', parts=['head'], bake=['marks'], form=lambda: mask(SHUT, 'shut'), how='given', sharp=1.9, out=.30)]


def things():
    return {name: feels(name) for name in ('glad', 'shut')}
