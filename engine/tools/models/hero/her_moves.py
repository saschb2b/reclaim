"""How the woman who raised Taper moves: slowly, and nothing twice. Every movement is a function that gives her pose for each moment from 0 to 1 (her.py has the words of a pose, her_bones.py makes bones of it).
Her wrap has the wind in it all the time. `shows`: which other face she has on, see her_bones.HIDDEN."""
import math

import numpy as np

import hats
from her import POSES, STANDS, person
from moves import mix, path, soft
from ways import angles, unit, vec

TAU = 2 * math.pi


def wave(t, times=1, late=0.0):
    return math.sin(TAU * (t * times - late))


def more(p, **by):
    """A pose with something added to its numbers."""
    out = dict(p)
    for name, much in by.items():
        out[name] = tuple(a + b for a, b in zip(out[name], much))
    return out


def moved(hand, *by):
    return tuple(a + b for a, b in zip(hand[0], by)), *hand[1:]


def lids(t, *when, lasts=.030):
    """Shut at these moments, for a blink."""
    return max(float(np.clip(1.6 - abs(t - at) / lasts * 1.6, 0, 1)) for at in when)


def alive(p, t, much=1.0):
    """She breathes twice in one round, and her weight goes slowly from the one leg a little towards the other one."""
    breath, sways = wave(t, 2) * much, wave(t, 1, .1) * much
    p = more(p, hips=(.13 * sways, 0, .05 * breath), above=(0, -.9 * breath, .7 * sways), head=(1.6 * wave(t, 1, .2) * much, .9 * breath, -.8 * sways))
    return dict(p, right=moved(p['right'], .10 * sways, .16 * wave(t, 2, .2) * much, .10 * breath), left=moved(p['left'], .06 * sways, 0, .12 * breath), gust=2 * t % 1)


def stands(t):
    return dict(alive(STANDS, t), shows=dict(shut=lids(t, .34, .78)))


# She rolls from one foot to the other one: whoever has walked in the wind for a lifetime goes low and never hurries
STEP, LIFT = 4.1, 1.05


def foot(t, side):
    """Where it is at this moment of the round: ahead, and back on the ground as fast as she goes, and then in the air."""
    on = .60
    if t < on:
        y, z, toes = -STEP + 2 * STEP * t / on, 0, 0
        toes = .35 * max(1 - t / .10, 0) - .55 * max((t - .46) / .14, 0)
    else:
        k = (t - on) / (1 - on)
        y, z, toes = STEP - 2 * STEP * soft(k), LIFT * math.sin(math.pi * k), -.55 * (1 - k) ** 2 + .35 * k * k
    return (side * 1.55, y * .96 + .15, z), (.14 if side > 0 else -.84, -1, toes)  # the right one turns out


def walks(t):
    left, right = foot(t % 1, 1), foot((t + .5) % 1, -1)
    beat, over = wave(t, 2, .02), wave(t, 1, .05)
    p = dict(STANDS, hips=(.55 * over, -.35, -.34 + .16 * beat), below=(7 * wave(t, 1, .25), -10, -3.5 * over), above=(-6 * wave(t, 1, .25), 27, 3.5 * over), head=(-1.5 * wave(t, 1, .25), -47, 1.5 * over),
             feet=(left[0], right[0]), toes=(left[1], right[1]), knees=((.12, -1, 0), (-.12, -1, 0)), blow=.75, gust=t)
    swing = -math.cos(TAU * (t - .04))  # the free arm goes with the other leg
    return dict(p, right=((-5.0 + .2 * over, -.9 + 2.0 * swing, 9.0 + .25 * abs(swing)), (.1, -1, -.1), (.02, -.1 - .35 * swing, -1), (-.6, 1, 0)), left=moved(STANDS['left'], .2 * over, 0, .18 * beat))


# ---- Home, with her stick ----
# It is in her left hand, for Taper has her right arm. One round are four steps and one stroke of the stick, 24.3 pixels: in the rules ten of them lead to the door (WalkHome). Her left foot comes down at 0 and at .5, her
# right one at .25 and at .75, and the stick at .25, level with it. That is the third row of holes beside two rows of prints.
ROUND, LONG_STICK, STROKE = 24.3, 10.4, .36


def stick(t):
    """Her left hand on it, and its point."""
    k = (t - .25) % 1
    if k < STROKE:
        tip, at = vec(8.2, -4.0 + ROUND * k, 0), vec(7.2, mix(-4.7, .2, k / STROKE), 0)
    else:
        q = (k - STROKE) / (1 - STROKE)
        tip, at = vec(8.2 + .5 * math.sin(math.pi * q), mix(-4.0 + ROUND * STROKE, -4.0, soft(q)), 1.7 * math.sin(math.pi * q) ** .8), vec(7.2, mix(.2, -4.7, soft(q)), 0)
    far = tip - at
    at[2] = tip[2] + math.sqrt(LONG_STICK ** 2 - far[0] ** 2 - far[1] ** 2)
    return at, tip


def walks_on_stick(t):
    """Four short steps. Her weight goes onto the stick and the right foot together, and that arm takes some of it."""
    two, much = 2 * t, ROUND / 2 / (2 * STEP * .96 / .60)
    left, right = foot(two % 1, 1), foot((two + .5) % 1, -1)
    beat, over, bears = wave(two, 2, .02), wave(two, 1, .05), math.sin(math.pi * min(((t - .22) % 1) / .30, 1))
    at, tip = stick(t)
    up = unit(at - tip)
    p = dict(STANDS, hips=(.45 * over + .35 * bears, -.35, -.34 + .14 * beat), below=(5 * wave(two, 1, .25), -10, -3.0 * over), above=(-4 * wave(two, 1, .25) + 5 * bears, 27 + 2 * bears, 3.0 * over + 2.5 * bears),
             head=(-1.2 * wave(two, 1, .25) - 4 * bears, -44, 1.2 * over - 2 * bears), feet=tuple((f[0][0], f[0][1] * much, f[0][2]) for f in (left, right)), toes=(left[1], right[1]), knees=((.12, -1, 0), (-.12, -1, 0)), blow=.75, gust=t)
    return dict(p, frees=1.0, left=(tuple(at), tuple(up), (-.25, -1, -.1), (.8, 1, .3)), fingers={1: 1.0, -1: .5}, right=((-5.6, -3.3, 10.2), (-.35, -.9, .15), (.25, -.1, -1), (-1, .6, -.1)))


def stands_on_stick(t):
    """She waits, and leans on it."""
    at, tip = stick(.38)
    up = unit(at - tip)
    p = more(alive(STANDS, t, .7), hips=(.55, -.25, 0), above=(3, 2, 3), head=(4, 4, 0))
    return dict(p, feet=((1.55, -.6, 0), (-1.9, .3, 0)), frees=1.0, left=(tuple(at), tuple(up), (-.25, -1, -.1), (.8, 1, .3)), fingers={1: 1.0, -1: .5}, right=((-5.6, -3.3, 10.2), (-.35, -.9, .15), (.25, -.1, -1), (-1, .6, -.1)),
                shows=dict(shut=lids(t, .34, .78)))


def watches(t):
    """After the smoke: it goes away with the wind, and her eyes go with it. Then she comes back a little, and the next one goes."""
    far, up = path(((0, 6, 0), (.30, -4, -5), (.62, -13, -11), (.82, -6, -5), (1, 6, 0)), t)
    p = more(alive(STANDS, t, .8), head=(far, -9 + up, 0), above=(far * .25, -5 + up * .3, 0), hips=(0, .25, 0))
    return dict(p, right=moved(p['right'], .3, .3, .2), shows=dict(shut=lids(t, .90)))


def laid(above, face, crown):
    """How her head has to be turned on this chest so that her face and the top of her head look there."""
    up = unit(vec(*crown))
    y = -unit(vec(*face) - up * (vec(*face) @ up))
    r = angles(*above).T @ np.stack([np.cross(y, up), y, up], axis=1)
    return tuple(float(math.degrees(v)) for v in (math.atan2(-r[0, 1], r[1, 1]), math.asin(np.clip(r[2, 1], -1, 1)), math.atan2(-r[2, 0], r[2, 2])))


KNEELS = dict(STANDS, hips=(.2, 2.0, -3.7), below=(0, 74, 0), above=(6, 112, 0), head=laid((6, 112, 0), (1, -.12, .10), (.10, -1, -.06)), neck=(0, -.55, .1), feet=((1.9, 4.6, 0), (-1.9, 4.9, 0)), toes=((.05, -.25, -1), (-.05, -.25, -1)),
              knees=((.25, -1, -.6), (-.25, -1, -.6)), left=((4.4, -6.2, 1.7), (.6, -.75, 0), (-.2, -.5, -.8), (1, .4, .4)), right=((-3.9, -8.4, 3.0), (.8, -.45, 0), (.25, -1, -.10), (-1, .4, .5)),
              loose=dict(right=0), fingers={1: 1.0, -1: .06}, blow=.45)


def listens(t):
    """On her knees, her ear on the step and her palm beside it. She breathes with what breathes down there: slower than any human being, once in a round."""
    p = more(KNEELS, hips=(0, .05 * wave(t), .10 * wave(t)), above=(0, -1.2 * wave(t), 0), head=(0, 0, .8 * wave(t)))
    return dict(p, gust=t, shows=dict(shut=1.0))


# ---- On her bench ----
# Her right boot turns out, 40 degrees, and the left one 8: one sees it under the hem, in every step, and later in old prints
TOES = (.14, -1, 0), (-.84, -1, 0)
DOZING, PEEKING = (46, -.10, 0), (-6, .06, .04)  # the hat over her eyes, and up on one finger
SITS = dict(STANDS, hips=(0, .9, -3.75), below=(0, -8, 0), above=(2, 30, -3), head=(-2, -12, 5), neck=(0, -1.35, -.4), feet=((1.9, -5.3, 0), (-2.4, -4.6, 0)), toes=TOES, knees=((.10, -1, .5), (-.30, -1, .5)), swivel={},
            left=((2.6, -4.6, 8.6), (.75, -.6, .05), (-.15, -.75, -.10), (.95, .45, .05)), right=((-1.9, -4.4, 8.3), (.7, -.7, 0), (-.1, -.35, -1), (-.8, .8, 0)), loose=dict(right=0), fingers={1: 1.0, -1: .30}, blow=.55, tucked=.46, snug=0.0, hat=DOZING)


def asleep(p, t, much=1.0):
    """As one pretends it: a breath that is a little too deep."""
    breath = (.5 - .5 * math.cos(TAU * t)) ** 1.4 * much
    p = more(p, hips=(0, 0, .03 * breath), above=(0, -2.6 * breath, 0), head=(0, 2.0 * breath, 1.0 * breath))
    return dict(p, right=moved(p['right'], 0, 0, .10 * breath), left=moved(p['left'], 0, 0, .12 * breath), gust=t, shows=dict(shut=1.0))


def dozes(t):
    return asleep(SITS, t)


# Awake beside Taper, who has grown up. Her hat is pushed back, her back is as straight as it still gets, and both hands lie in her lap. She looks ahead and a little to her left: in the yard that is where one
# sees her face.
AWAKE = dict(SITS, below=(0, -6, 0), above=(1, 17, -1), head=(24, -30, 0), neck=(0, -1.0, -.1), hat=(-12, .05, .25), left=((1.5, -4.5, 7.9), (-.55, -.80, .05), (.05, -.20, -1), (.95, .45, .05)),
             right=((-.9, -4.9, 8.5), (.80, -.58, .02), (-.10, -.20, -1), (-.8, .7, 0)), fingers={1: .45, -1: .40})
# Her left hand comes out from under the wrap and goes over to the one on the wood beside her
REACHING = dict(AWAKE, below=(0, -6, 3), above=(5, 18, 5), left=((7.4, -1.6, 7.6), (.55, -.85, 0), (0, 0, -1), (.95, .6, .2)), fingers={1: .15, -1: .40})
HOLDS_HER = dict(AWAKE, below=(0, -6, 4), above=(5, 19, 7), left=((8.3, -.9, 6.5), (.35, -.95, -.05), (0, .05, -1), (.95, .6, .2)), fingers={1: .42, -1: .40})


def sits_up(t, still=None):
    """She breathes, and her eyes close now and then."""
    p = more(still or AWAKE, above=(0, -1.5 * wave(t), 0), head=(0, .9 * wave(t, 1, .1), 0))
    return dict(p, gust=t, shows=dict(shut=lids(t, .5)))


def lays_hand(t):
    """On hers, and there it stays. She does not look at it."""
    p = through(((0, AWAKE), (.45, REACHING), (.80, HOLDS_HER), (1, HOLDS_HER)), t)
    return dict(p, gust=t, shows=dict(shut=lids(t, .9)))


SMELLS = dict(SITS, above=(2, 14, -3), head=(4, -52, 0), neck=(0, -1.5, -.1), hat=(-2, .02, .40))  # the brim goes up with her nose, and the hat slides back to her neck


def smells(t):
    """Her nose goes up below the brim and says twice what it has found."""
    up = soft(float(np.clip(t / .22, 0, 1)))
    sniffs = sum(math.exp(-((t - at) / .035) ** 2) for at in (.36, .50))
    p = more(mix(SITS, SMELLS, up), head=(0, -5 * sniffs, 0), above=(0, -2 * sniffs, 0))
    return dict(p, gust=t, shows=dict(shut=1.0))


HEARS = dict(SITS, above=(-10, 26, 7), head=(-34, -20, 20), snug=.8)  # From behind one sees a hat and a back. So the hat does it: it goes to the side of the sound, and one edge of it goes up


def hears(way, t):
    """`way`: -1 to her right, 1 to her left. She listens with one ear, and nothing else of her moves."""
    p = more(HEARS, head=(0, 0, 1.5 * wave(t)))
    if way > 0:
        p = dict(p, above=(12, 26, -9), head=(36, -20, -20))
    return dict(p, gust=t, shows=dict(shut=1.0))


# To her left: in the yard that is where one sees her face
PEEKS = dict(SITS, below=(10, -8, 0), above=(50, 12, -4), head=(60, -34, -4), right=((3.0, -6.0, 19.6), (.2, -.2, 1), (.3, -.9, .2), (-.9, -.2, -.6)), fingers={1: 1.0, -1: .7}, hat=PEEKING, snug=1.0)


def finger(p):
    """The finger is where the brim is, in the middle over her face."""
    at, ways = hats.on_head(person(p), *p['hat'])
    way = unit(ways @ vec(-.35, -.85, .40))
    return dict(p, right=(tuple(float(v) for v in at + ways @ vec(-.9, -2.0, .15) - (0, 0, 1.5)), tuple(float(v) for v in np.cross(way, (0, 0, 1))), tuple(float(v) for v in unit(way * .6 + vec(0, 0, .8))), p['right'][3]))


PEEKING_NOW = finger(PEEKS)


def peeks(t):
    """One finger holds the hat up. One eye would do, but she wants to see all of it."""
    return dict(more(PEEKING_NOW, head=(1.2 * wave(t), .8 * wave(t, 2), 0)), gust=t, shows=dict(shut=lids(t, .55)))


CAUGHT = finger(dict(SITS, above=(0, 20, 0), head=(0, -30, 0), right=PEEKS['right'], fingers={1: 1.0, -1: .6}, hat=PEEKING))


def drops(t):
    """And the hat is down again, as if nothing had been. Her hand finds her knee a little too late."""
    down = soft(float(np.clip((t - .10) / .22, 0, 1)))
    p = through(((0, PEEKING_NOW), (.22, CAUGHT), (.45, mix(CAUGHT, SITS, .45)), (.85, SITS), (1, SITS)), t)
    p = finger(dict(p, hat=mix(PEEKING, DOZING, down))) if t < .30 else p
    return dict(p, hat=mix(PEEKING, DOZING, down), gust=t, shows=dict(shut=float(t > .16)))


def bare(t):
    """The hat is gone. Her hand is where it was, and she looks after it."""
    p = dict(SITS, above=(-6, 14, 0), head=(-14, -26, 4), right=((-3.9, -1.6, 20.6), (.3, -.6, .5), (.5, -.3, .9), (-.9, .4, -.5)), fingers={1: 1.0, -1: .10}, hat=None, blow=.9)
    return dict(more(p, head=(6 * wave(t), 1.5 * wave(t, 2), 0)), right=moved(p['right'], .2 * wave(t, 2), 0, .25 * wave(t, 2, .2)), gust=2 * t % 1, shows=dict(shut=lids(t, .4)))


YIELDS = dict(SITS, above=(4, 31, 1), head=(6, -12, -10), shrug={1: (-10, 0)})  # below the small hand on her left shoulder


def yields(t):
    """The hand comes down at .6 of it (young_moves.touches). The shoulder gives way, and her head comes a little to that side. Nobody is awake here."""
    gives = soft(float(np.clip((t - .60) / .22, 0, 1))) + .22 * math.sin(math.pi * float(np.clip((t - .70) / .30, 0, 1)))
    return dict(mix(dict(SITS, shrug={1: (0, 0)}), YIELDS, gives), gust=t, shows=dict(shut=1.0))


def yielded(t):
    return asleep(YIELDS, t, .4)


def touched(t):
    """Got you. She laughs without opening her eyes: it does not count."""
    shakes = max(0, math.sin(TAU * 4 * t)) * (1 - t)
    p = more(SITS, above=(0, -10, 0), head=(4 * math.sin(math.pi * t), -16, 0))
    return dict(more(p, hips=(0, 0, .10 * shakes), above=(0, 3 * shakes, 0)), hat=(30, -.06, .05), gust=t, shows=dict(glad=1.0))


CHASE, FAST = 5.2, .58  # how long half a step is, and for how long a foot is on the ground


def chases(t):
    """After her hat, as fast as sixty-six years and a heavy wrap let her: her free arm is there before her, and the foot that turns out does not turn in for it."""
    def foot_(t, side):
        on = FAST
        if t < on:
            y, z, toes = -CHASE + 2 * CHASE * t / on, 0, .25 * max(1 - t / .10, 0) - .75 * max((t / on - .68) / .32, 0)
        else:
            k = (t - on) / (1 - on)
            y, z, toes = CHASE - 2 * CHASE * soft(k), 1.7 * math.sin(math.pi * k), -.75 * (1 - k) ** 2 + .25 * k * k
        way = TOES[0] if side > 0 else TOES[1]
        return (side * 1.55, y * .96 + .15, z), (*way[:2], toes)
    left, right = foot_(t % 1, 1), foot_((t + .5) % 1, -1)
    beat, over = wave(t, 2, .02), wave(t, 1, .05)
    p = dict(STANDS, hips=(.75 * over, -.5, -.55 + .24 * beat), below=(9 * wave(t, 1, .25), -6, -4 * over), above=(-8 * wave(t, 1, .25), 36, 4 * over), head=(-2 * wave(t, 1, .25), -52, 2 * over), feet=(left[0], right[0]), toes=(left[1], right[1]), knees=((.12, -1, 0), (-.30, -1, 0)), blow=1.0, gust=t, tucked=.46)
    return dict(p, right=((-3.6 + .3 * over, -6.2 + .5 * beat, 13.2 + .5 * beat), (.3, -1, .2), (.15, -1, .25), (-.9, .5, -.4)), fingers={1: 1.0, -1: .04}, loose=dict(right=0), left=moved(STANDS['left'], .2 * over, 0, .25 * beat))


# Up from there as an old woman does it: she pushes herself off the step, brings one foot ahead, and then a hand on that knee has to help. Her back is the last that comes up.
PUSHES = dict(KNEELS, hips=(.3, 1.9, -3.5), below=(0, 50, 0), above=(3, 78, -3), head=(-6, -38, 0), neck=(0, -1.2, -.1))
HALFWAY = dict(STANDS, hips=(-.2, 1.5, -3.3), below=(2, 12, -4), above=(0, 46, -4), head=(4, -36, 2), right=((-2.6, -3.3, 5.6), (.15, -.9, -.45), (.05, -.45, -.9), (-1, .5, .2)), left=((4.9, -4.2, 7.4), *STANDS['left'][1:]), loose=dict(right=0), fingers={1: 1.0, -1: .12}, blow=.6)
RISES = dict(HALFWAY, hips=(-.35, .2, -1.35), below=(1, 10, -2), above=(2, 48, -6), head=(0, -44, 4), right=((-3.0, -3.0, 7.2), *HALFWAY['right'][1:]), left=((4.8, -4.4, 9.2), *STANDS['left'][1:]))
RISING = ((0, KNEELS), (.22, PUSHES), (.52, HALFWAY), (.78, RISES), (1, STANDS))


def through(rows, t):
    """Whatever a pose says in numbers, on a smooth line through its moments."""
    first = rows[0][1]
    if isinstance(first, dict):
        return {name: through([(at, p.get(name, first[name])) for at, p in rows], t) for name in first}
    if isinstance(first, tuple):
        return tuple(through([(at, p[i]) for at, p in rows], t) for i in range(len(first)))
    if isinstance(first, str):
        return rows[0][1]
    return float(path([(-.2, first), *rows, (1.2, rows[-1][1])], t, loop=False)[0])


def gets_up(t):
    p, ahead, after = through(RISING, t), soft(float(np.clip((t - .26) / .22, 0, 1))), soft(float(np.clip((t - .62) / .26, 0, 1)))
    # A foot stands or it goes, and nothing in between.
    left, right = (tuple(mix(KNEELS['feet'][i], STANDS['feet'][i], k) for k in (much,))[0] for i, much in ((0, after), (1, ahead)))
    feet = (left[0], left[1], left[2] + .7 * math.sin(math.pi * after)), (right[0], right[1], right[2] + 1.3 * math.sin(math.pi * ahead))
    toes, knees = ((mix(KNEELS[name][0], STANDS[name][0], after), mix(KNEELS[name][1], STANDS[name][1], ahead)) for name in ('toes', 'knees'))
    high = 1.1 * math.sin(math.pi * float(np.clip((t - .12) / .60, 0, 1)))  # Her thigh is level then, and its knee has to look up, or the leg turns over.
    knees = more(dict(at=knees[0]), at=(0, 0, .4 * high))['at'], more(dict(at=knees[1]), at=(0, 0, high))['at']
    return dict(p, feet=feet, toes=toes, knees=knees, gust=t, shows=dict(shut=float(t < .10)))


# Whoever touches Taper stands behind her, or the engine shows Taper through the arm (Standing::draw_hidden). So the hand lies at the outside of her arm, below the hat, where one sees it. She
# stands 11.7 beside Taper and 2.5 further back (home.cpp): with Taper to her right the arm hangs down to Taper, and with Taper to her left it comes across her felt.
AT_RIGHT = dict(STANDS, hips=(-.10, -.35, -.20), below=(-6, -13, 2), above=(-14, 23, -1), head=(-18, -42, 6), right=((-7.2, -4.0, 10.6), (.25, -.65, .70), (-.85, -.50, -.15), (-.5, .7, -1)), loose=dict(right=0), fingers={1: 1.0, -1: .22}, blow=.8)
AT_LEFT = dict(STANDS, hips=(.10, -.45, -.25), below=(16, -13, -3), above=(38, 27, -2), head=(-14, -44, 2), right=((5.3, -5.4, 11.0), (.10, -.25, 1), (.88, -.45, -.10), (-1, -.3, -.8)), loose=dict(right=0), fingers={1: 1.0, -1: .22}, blow=.8)


def touches(at, t):
    """Her free hand lies on Taper's arm, and once in a while it says so."""
    p, pats = alive(at, t, .7), max(wave(t, 3, .02), 0) * float(soft(np.clip((.34 - abs(t - .17)) / .1, 0, 1)) if t < .34 else 0)
    return dict(p, right=moved(at['right'], .25 * pats, 0, .55 * pats), shows=dict(glad=1.0))


def to_open(k, t):
    """k: how far her arm is up."""
    p = mix(STANDS, POSES['opens'], k)
    # The arm goes out before it goes up, or it would drag the felt over her own face
    by = math.sin(math.pi * k) * (1 - k) * 1.6
    return dict(p, left=moved(p['left'], .9 * by, -1.2 * by, -.6 * by), gust=t)


def opens(t):
    """She has seen it before Taper has said a word: first her head, then the arm, and the felt comes last."""
    k, looks = soft(float(np.clip((t - .14) / .74, 0, 1))), soft(float(np.clip(t / .42, 0, 1)))
    k += .045 * math.sin(math.pi * float(np.clip((t - .70) / .30, 0, 1)))
    p = to_open(min(k, 1.0), t)
    return dict(p, head=mix(STANDS['head'], POSES['opens']['head'], looks), shows=dict(glad=soft(float(np.clip((t - .30) / .12, 0, 1)))))


def holds(t):
    p = alive(POSES['opens'], t, .8)
    return dict(p, shows=dict(glad=1.0))


def worn(pose, hat=(12, -.03, .02)):
    """The same with her hat on, which lies a little forward so that the wind does not get under it."""
    return lambda t: dict(pose(t), hat=hat)


MOVES = dict(walks_on_stick=dict(pose=worn(walks_on_stick), seconds=1.6, loop=True, ahead=ROUND / 1.6), stands_on_stick=dict(pose=worn(stands_on_stick), seconds=6.0, loop=True),
             sits_up=dict(pose=sits_up, seconds=4.8, loop=True), lays_hand=dict(pose=lays_hand, seconds=1.6), holds_hand=dict(pose=lambda t: sits_up(t, HOLDS_HER), seconds=4.8, loop=True),
             stands_in_hat=dict(pose=worn(stands), seconds=5.4, loop=True), walks_in_hat=dict(pose=worn(walks), seconds=.85, loop=True, ahead=2 * STEP * .96 / .60 / .85), stands=dict(pose=stands, seconds=5.4, loop=True), walks=dict(pose=walks, seconds=.85, loop=True, ahead=2 * STEP * .96 / .60 / .85), watches=dict(pose=watches, seconds=7.0, loop=True),
             listens=dict(pose=listens, seconds=5.0, loop=True), at_right=dict(pose=lambda t: touches(AT_RIGHT, t), seconds=5.4, loop=True), at_left=dict(pose=lambda t: touches(AT_LEFT, t), seconds=5.4, loop=True), opens=dict(pose=opens, seconds=1.3), holds=dict(pose=holds, seconds=5.4, loop=True),
             gets_up=dict(pose=gets_up, seconds=2.2),
             dozes=dict(pose=dozes, seconds=3.8, loop=True), smells=dict(pose=smells, seconds=1.8), hears_right=dict(pose=lambda t: hears(-1, t), seconds=3.0, loop=True), hears_left=dict(pose=lambda t: hears(1, t), seconds=3.0, loop=True),
             peeks=dict(pose=peeks, seconds=3.4, loop=True), drops=dict(pose=drops, seconds=1.1), yields=dict(pose=yields, seconds=.7), yielded=dict(pose=yielded, seconds=3.8, loop=True), touched=dict(pose=touched, seconds=1.6), bare=dict(pose=bare, seconds=2.4, loop=True), chases=dict(pose=chases, seconds=.62, loop=True, ahead=2 * CHASE * .96 / FAST / .62))
