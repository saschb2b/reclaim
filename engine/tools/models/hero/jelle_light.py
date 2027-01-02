"""What of Jelle belongs together in the model that the game draws, and how many triangles it gets there (light.py)."""
from functools import lru_cache

import jelle
from body import settle
from cut import Cut
from faces import FACES
from her_light import GLAD, SHUT, mask_of

POSE = 'neutral'


@lru_cache
def person():
    return jelle.person(jelle.POSES[POSE])


def feels(feeling):
    """His head alone with one feeling."""
    p, cut = dict(jelle.POSES[POSE], feel=feeling), Cut(jelle.MATTERS)
    jelle.his_head(cut, person(), p)
    cut.later = [(part, job) for part, job in cut.later if part in (cut.parts['head'], cut.parts['marks'])]
    settle(cut)
    return cut


def mask(area, feeling):
    w = person()
    return mask_of(jelle.Jelle(**dict(FACES['jelle'], **jelle.FELT[feeling], neck_form=w.neck_in_head())), w, area)


LEAST = {'boots': .45, 'hair': .6, 'belt': .4, 'buckle': .4}

GROUPS = [
    dict(name='face', parts=['head'], bake=['marks'], how='plain', faces=1300, small=330, sharp=1.9, out=.10, below='cap'),
    dict(name='hair', parts=['hair'], how='skin', fine=.055, faces=420, out=.2),
    dict(name='cap', parts=['cap', 'peak'], how='skin', fine=.05, faces=620, sharp=1.3, out=.2),
    dict(name='breast', parts=['chest'], how='plain', faces=240, out=.15),
    dict(name='shirt', parts=['shirt', 'placket'], how='skin', fine=.09, faces=420, out=.2), dict(name='belt', parts=['belt', 'buckle'], how='skin', fine=.09, faces=220, out=.2),
    dict(name='jacket', parts=['jacket', 'collar', 'roll*'], how='skin', fine=.08, faces=1700, small=460, sharp=1.2, out=.25),
    *[dict(name=f'arm{s}', parts=[f'arm{s}'], how='plain', faces=720, out=.10) for s in (-1, 1)],
    dict(name='trousers', parts=['trousers'], how='skin', fine=.09, faces=1100, small=300, out=.2),
    *[dict(name=f'boot{s}', parts=[f'boot{s}', f'sole{s}', f'welt{s}', f'lace{s}'], how='skin', fine=.07, faces=480, sharp=1.2) for s in (1, -1)],
    dict(name='glad', of='glad', parts=['head'], bake=['marks'], form=lambda: mask(GLAD, 'glad'), how='given', sharp=1.9, out=.30),
    dict(name='shut', of='shut', parts=['head'], bake=['marks'], form=lambda: mask(SHUT, 'shut'), how='given', sharp=1.9, out=.30)]


def things():
    return {name: feels(name) for name in ('glad', 'shut')}
