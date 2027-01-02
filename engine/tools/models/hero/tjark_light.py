"""What of Tjark belongs together in the model that the game draws, and how many triangles it gets there (light.py)."""
from functools import lru_cache

import tjark
from body import settle
from cut import Cut
from faces import FACES
from her_light import GLAD, SHUT, mask_of, net

POSE = 'neutral'


@lru_cache
def person():
    return tjark.person(tjark.POSES[POSE])


def feels(feeling):
    """His head alone with one feeling."""
    p, cut = dict(tjark.POSES[POSE], feel=feeling), Cut(tjark.MATTERS)
    tjark.his_head(cut, person(), p)
    cut.later = [(part, job) for part, job in cut.later if part in (cut.parts['head'], cut.parts['marks'])]
    settle(cut)
    return cut


def mask(area, feeling):
    w = person()
    return mask_of(tjark.Tjark(**dict(FACES['tjark'], **tjark.FELT[feeling], neck_form=w.neck_in_head())), w, area)


LEAST = {'boots': .45, 'hair': .6, 'sleeve': .5, 'cloak edge': .5}

GROUPS = [
    dict(name='face', parts=['head'], bake=['marks'], how='plain', faces=1300, small=330, sharp=1.9, out=.10),
    dict(name='hair', parts=['hair'], how='skin', fine=.050, faces=860, sharp=1.2, out=.15),
    dict(name='breast', parts=['chest'], how='plain', faces=160, out=.15),
    dict(name='cloak', parts=['cloak'], form=lambda: net(tjark.cloak_as(person()), .30, 16, 40), how='given', small=480, out=.16),
    dict(name='hood', parts=['hood'], how='skin', fine=.08, faces=420, sharp=1.1, out=.2), dict(name='cloth', parts=['neckerchief'], how='skin', fine=.06, faces=340, out=.2),
    dict(name='body', parts=['body'], how='skin', fine=.12, faces=120, out=.25),
    # His left arm is below the cloak and has nothing to do there, so the game does not get it
    dict(name='arm-1', parts=['arm-1'], how='plain', faces=720, out=.10), dict(name='sleeve-1', parts=['sleeve-1'], how='skin', fine=.10, faces=160, out=.2),
    *[dict(name=f'leg{s}', parts=[f'leg{s}'], how='skin', fine=.10, faces=100, out=.2) for s in (-1, 1)],
    *[dict(name=f'boot{s}', parts=[f'boot{s}', f'sole{s}', f'welt{s}', f'lace{s}'], how='skin', fine=.07, faces=480, sharp=1.2) for s in (1, -1)],
    dict(name='crook', parts=['crook'], how='plain', faces=300, out=.15),
    dict(name='glad', of='glad', parts=['head'], bake=['marks'], form=lambda: mask(GLAD, 'glad'), how='given', sharp=1.9, out=.30),
    dict(name='shut', of='shut', parts=['head'], bake=['marks'], form=lambda: mask(SHUT, 'shut'), how='given', sharp=1.9, out=.30)]


def things():
    return {name: feels(name) for name in ('glad', 'shut')}
