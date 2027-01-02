"""How Taper moves. One hand lies on her knife whenever it can, the gloved one does the work; the hat stays level, the plait, the coat and the wick come after.
In poses `right` is the gloved hand that strikes (her left one in the game, bones.py)."""
import math

import numpy as np
from scipy.spatial.transform import Rotation

import taper
from body import Person
from bones import hero_pose
from moves import keys as through, mix, path, soft, worn
from taper import POSES
from ways import turn, unit, vec

REST, SWING, STAND = POSES['rest'], POSES['swing'], POSES['stand']
two = 2 * math.pi


def keys(rows, how=soft):
    return through(rows, how, lambda p: hero_pose(taper, worn(taper, p)))


def bump(t, start, end):
    """0, up to 1 and 0 again between two moments."""
    return math.sin(math.pi * min(max((t - start) / (end - start), 0), 1))


def leaves(t, start, end, back, home):
    """0, from `start` to `end` up to 1, and from `back` to `home` down to 0."""
    return soft(min(max((t - start) / (end - start), 0), 1)) - soft(min(max((t - back) / (home - back), 0), 1))


# Her weight on the other leg, and both hands at her tool: she looks after her things
CARES = dict(REST, hips=(.85, .1, -.18), below=(-4, -2, 9), above=(8, -2, -8), head=(8, -11, 9), feet=((1.2, .35, 0), (-1.55, -1.0, 0)), toes=((.25, -1, 0), (-.50, -1, 0)), knees=((.12, -1, 0), (-.30, -1, 0)), wind=(-1.2, 1.5, .7),
             right=((1.6, -3.2, 9.0), (.7, -.6, .35), (.1, -.9, .3), (-1, .2, -.3)), fingers={-1: .55})


def idle(t):
    """She breathes six times, changes the leg that she stands on, lays both hands on her tool and looks it over, looks round once, and settles again. Nobody stands still for ten seconds."""
    b, late = math.sin(two * t * 6), math.sin(two * t * 6 - .9)
    there = leaves(t, .30, .37, .78, .86)
    p = mix(REST, CARES, there)
    x, y, z = p['hips']
    step, home = bump(t, .295, .365), bump(t, .775, .85)  # the foot that is free lifts and is set down elsewhere, and the hips dip between the two
    p['hips'] = (x, y, z - .05 + .07 * b - .30 * (step + home))
    (lx, ly, lz), (rx, ry, rz) = p['feet']
    p['feet'] = (lx, ly, lz + .75 * step), (rx, ry, rz + .75 * home)
    checks, looks = leaves(t, .36, .42, .50, .55), leaves(t, .55, .60, .68, .74)
    p['above'] = (p['above'][0] - 6 * looks, p['above'][1] - 3.2 * b + 3 * checks, p['above'][2])
    p['head'] = (p['head'][0] + 4 * checks - 24 * looks, p['head'][1] + 2.0 * late + 14 * checks, p['head'][2] + 3 * looks)
    # Her fist leaves the hip, goes round her belly and not through it, and comes back
    at = leaves(t, .31, .39, .77, .85)
    (here, *ways), (tool, *others) = taper.on_hip(p), CARES['right']
    out = vec(.0, -1.5, .1) * 4 * at * (1 - at) + vec(0, .06 * b, .10 * b) * at + vec(.35, -.10, .12) * checks * math.sin(two * t * 9)
    p['right'] = (tuple(np.asarray(mix(tuple(here), tool, at)) + out), *mix(tuple(map(tuple, ways)), tuple(others), at))
    p['shrug'] = {-1: (5.0 * b - .6, 2.6 * b), 1: (5.4 * b - .4, 2.6 * b)}
    p['wind'] = tuple(w * .16 + q for w, q in zip(p['wind'], (.9 * (step - home), .25 + .25 * late, .1 * late)))
    p['wick'] = (1.4 * (step - home) - 1.6 * bump(t, .56, .70), .3 * late, .2 * late)
    return p


def palm(s, at, faces, points, elbow):
    """An open hand (`s`: -1 the gloved one): where its palm looks, where its fingers point."""
    back = -unit(vec(*faces))
    out = unit(vec(*points) - back * (vec(*points) @ back))
    return at, tuple(np.cross(out, back) * s), tuple(out), elbow


# Moment, ahead (-) and behind, height of the heel, how far the toes point down
STEP = ((0, -4.3, .10, -.22), (.10, -2.2, 0, 0), (.22, .9, 0, 0), (.33, 3.6, .75, .42), (.45, 5.6, 2.7, 1.25), (.58, 4.3, 3.8, 1.45), (.72, .2, 2.9, .85), (.86, -4.0, 1.8, .05), (1, -4.3, .10, -.22))  # A foot that passes too near the hip makes the knee snap (audit.py: jumps)


# Moment, place of the gloved hand as the chest has it, and where its elbow points: up in front of her, down past the hip, elbow high behind, and closer to the body on its way to the front
SWINGS = ((0, -2.0, -5.0, 19.2, -.75, .15, -1), (.24, -4.4, -2.2, 15.6, -.75, .7, -.35), (.5, -4.3, 1.7, 15.2, -.45, 1, .25), (.76, -3.9, -1.6, 15.9, -.55, 1, -.35), (1, -2.0, -5.0, 19.2, -.75, .15, -1))


def run(t, high=1.0):
    p = dict(REST)
    feet, toes, knees = [], [], []
    for s in (1, -1):  # as a pose has them: left, right
        y, z, down = path(STEP, (t + (0 if s > 0 else .5)) % 1)
        feet.append((s * 1.05, y * high, max(z, 0) * high))
        toes.append((s * .10, -math.cos(down), -math.sin(down)))
        knees.append((s * .16, -1, .1))
    bounce = math.cos(two * 2 * (t - .16))  # 1: lowest, on one leg
    turn = math.cos(two * t)  # 1: the left leg is ahead
    p.update(feet=tuple(feet), toes=tuple(toes), knees=tuple(knees), hips=(.25 * math.cos(two * (t - .16)), -.3, -1.15 - .55 * bounce), below=(-9 * turn, 13, 3.5 * math.cos(two * (t - .16))),
             above=(18 * math.cos(two * (t - .04)), 21 + 1.5 * bounce, -4 * math.cos(two * (t - .16))), head=(-9 * turn, -37 - 1.5 * bounce, 2 * math.cos(two * (t - .16))))
    x, y, z, *elbow = path(SWINGS, (t + .03) % 1)  # the gloved hand is ahead with the other leg
    p['right'] = 'worn', (x, y, z), (.10, .3, .9), (.2, -.9, .1), tuple(elbow)
    p['loose'], p['fingers'] = dict(right=1.0, left=0.0), {-1: .62}
    p['shrug'] = {-1: (2 - 6 * bounce, 12 * math.cos(two * (t + .08))), 1: (1 - 6 * bounce, -11 * math.cos(two * (t + .08)))}
    p['left'] = 'grip'
    p['wind'] = (0, 3.3 - .5 * bounce, 1.5 + 1.0 * math.sin(two * 2 * (t - .10)))
    p['wick'] = (0, 7.5, 5.5 + 1.8 * math.sin(two * 2 * (t - .05)))
    return p


# The run, the walk's sister: the same clock and the same foot at the same moment, but every step carries her half as far again (`Hero::reach`), so her legs go no quicker. A foot is down for a quarter of the time
# and not for a third, and after each push she flies. Both arms work, her hand leaves the grip.
# `against`: how hard the air meets her, 1 against a strong wind and 0 with it. The game has both and goes between them (`HeroMoment::lee`).
FAST = 43.2  # pixels from one left foot to the next
LEAP = ((0, -4.9, .10, -.10), (.08, -1.45, 0, 0), (.16, 2.0, 0, .10), (.25, 5.7, 1.0, .75), (.35, 6.4, 4.2, 1.55), (.47, 5.1, 4.4, 1.60), (.60, .2, 3.3, 1.30), (.73, -4.4, 3.2, .45), (.88, -6.3, 1.9, -.15), (1, -4.9, .10, -.10))
PUMPS = ((0, -1.7, -5.9, 20.6, -.7, .2, -1), (.24, -4.4, -2.4, 15.6, -.8, .7, -.3), (.5, -6.4, 3.6, 17.4, -.9, 1, .4), (.76, -4.9, -1.9, 15.4, -.6, 1, -.3), (1, -1.7, -5.9, 20.6, -.7, .2, -1))


def flies(t, against=1):
    p = dict(REST)
    feet, toes, knees = [], [], []
    for s in (1, -1):
        y, z, down = path(LEAP, (t + (0 if s > 0 else .5)) % 1)
        feet.append((s * .85, y, max(z, 0)))
        toes.append((s * .08, -math.cos(down), -math.sin(down)))
        knees.append((s * .14, -1, .1))
    bounce = math.cos(two * 2 * (t - .13))  # 1: lowest, on one leg. -1: in the air
    turn = math.cos(two * t)
    p.update(feet=tuple(feet), toes=tuple(toes), knees=tuple(knees), hips=(.2 * math.cos(two * (t - .13)), -.2, -.35 - 1.30 * bounce), below=(-12 * turn, 25 + 2 * bounce, 4 * math.cos(two * (t - .13))),
             above=(24 * math.cos(two * (t - .03)), 36 + 2 * bounce, -9 * math.cos(two * (t - .13))), head=(-12 * turn, -52 - 3 * bounce, 9 * math.cos(two * (t - .13))))
    for name, s, at in (('right', -1, t + .03), ('left', 1, t + .53)):
        x, y, z, *elbow = path(PUMPS, at % 1)
        p[name] = 'worn', (-s * x, y, z), (-s * .10, .3, .9), (-s * .2, -.9, .1), (-s * elbow[0], *elbow[1:])
    # From behind one sees a hat and a coat. So she rocks, and the heel that flies up takes its side of the coat along and shows its sole.
    p['coat'] = {}
    for s in (1, -1):
        kicks = max(math.cos(two * (t + (0 if s > 0 else .5) - .44)), 0) ** 1.5
        p['coat'][s] = (s * (1.2 + 4.2 * kicks), 0, 1.6 * kicks)
    p['loose'], p['fingers'] = dict(right=.3, left=.3), {-1: .8, 1: .8}
    p['shrug'] = {-1: (4 - 7 * bounce, 15 * math.cos(two * (t + .08))), 1: (4 - 7 * bounce, -15 * math.cos(two * (t + .08)))}
    p['hat'] = 13 + 17 * against + (1 + 2 * against) * math.sin(two * 2 * (t - .10))  # the air lifts it in front, and her neck stops it behind
    p['wind'] = (0, 7 + 7 * against - .8 * bounce, 6 + 6 * against + 2.2 * math.sin(two * 2 * (t - .10)))
    p['wick'] = (0, 7 + 7 * against, 4 + 5 * against + 2.4 * math.sin(two * 2 * (t - .05)))
    return p


# Out of the run into standing. The rules stop her in one step, so her feet stand at once, and all that is loose goes on: she throws a foot ahead and leans back over the other one, her weight comes after it,
# coat and hat pass her, and she stands up out of that. The first pose is one that every moment of the run can fall into.
def thrown(s, x, y, z):
    return 'worn', (s * x, y, z), (-s * .3, -.5, .8), (s * .5, -.8, .3), (s * .9, .5, -.6)


BRAKES = dict(REST, feet=((1.6, -4.9, 0), (-1.5, 3.4, 1.0)), toes=((.15, -1, .10), (-.15, -.85, -.55)), knees=((.2, -1, .1), (-.2, -1, .1)), hips=(0, .7, -1.7), below=(-6, -5, 2), above=(6, 6, -2), head=(-4, -12, 0),
              right=thrown(-1, 5.7, -4.2, 18.0), left=thrown(1, 5.7, -4.2, 17.4), fingers={-1: .3, 1: .3}, loose=dict(right=.4, left=.4), shrug={-1: (8, 8), 1: (8, 8)}, hat=8, wind=(0, 1.0, 1.5), wick=(0, 2, 2))
SINKS = dict(BRAKES, feet=((1.6, -4.9, 0), (-1.5, 3.4, .8)), hips=(.3, -1.3, -2.5), below=(-3, 9, 2), above=(3, 19, -2), head=(-2, -24, 0), right=thrown(-1, 5.9, -2.6, 15.0), left=thrown(1, 5.9, -2.6, 14.4), shrug={-1: (-2, 4), 1: (-2, 4)}, hat=-7,
             wind=(0, -6.5, 1.6), wick=(0, -7, 2))
RISES = dict(REST, feet=((1.7, -2.4, 0), (-1.6, 1.6, .7)), hips=(.2, -.7, -.6), below=(0, 3, 0), above=(0, 5, 0), head=(0, -8, 0), right=thrown(-1, 5.6, .2, 12.6), left='grip', fingers={-1: .5}, loose=dict(right=.6, left=0), hat=0, wind=(0, 1.6, .2), wick=(0, 2, 0))
brakes = keys(((0, BRAKES), (.32, SINKS), (.66, RISES), (1, idle(0))))


# The blow. In the game the blade points to her right in the first picture, straight ahead from the sixth to the ninth and to her left from the twelfth on; it hits from the third to the tenth.
# As the poses have it (turned over) it goes from the left hip across the front to the right. `edge`: her knuckles lead, so the sharp side does, too.

def blade(turned, down=0.0):
    """Which way it points: 0 to the side where it hung, 90 ahead, 180 to the other side."""
    a = math.radians(turned)
    return math.cos(a), -math.sin(a), -down


def leads(turned, lift=0.0):
    """Which way it moves there."""
    a = math.radians(turned)
    return -math.sin(a), -math.cos(a), lift


AWAY = ((.74, .56, -.37), (-.56, .74, 0))  # the sheath, pulled out of the way
# She winds up over her hip, hand on the grip
WOUND = dict(SWING, shrug={-1: (4, 14), 1: (0, -6)}, hips=(.9, .3, -1.7), below=(34, 8, 3), above=(66, 16, -10), head=(-62, -32, 6), feet=((2.6, 2.6, 0), (-1.9, -3.0, 0)), toes=((.75, -.8, 0), (-.12, -1, 0)), knees=((.6, -.8, 0), (-.05, -1, .1)),
             right=((2.6, -5.0, 9.6), (.52, .80, -.24), (.75, -.62, -.10), (-.75, -.55, .35)), left='sheath', sheath=((.42, .80, -.42), (-.80, .42, 0)), knife='hand', large=1.0, wind=(-1.0, 1.6, .4), wick=(0, 1.5, .5))
DRAWN = dict(SWING, shrug={-1: (5, 12), 1: (0, -8)}, right=((4.6, -6.6, 8.9), (*blade(22, .04),), (*leads(22),), (-.7, -.6, -.2)), sheath=AWAY, large=1.10, wick=(-3, 3, 2))
FRONT = dict(SWING, shrug={-1: (6, 14), 1: (0, -8)}, hips=(-.4, -2.0, -1.9), below=(4, 13, 0), above=(8, 22, -2), head=(-6, -40, 2), feet=((2.7, 4.7, 1.2), (-1.5, -4.9, 0)), toes=((.45, -.72, -.55), (-.05, -1, 0)), knees=((.45, -.85, 0), (-.05, -1, .2)),
             right=((-1.4, -9.0, 9.6), (*blade(84, .06),), (*leads(84),), (-1, -.1, -.5)), sheath=AWAY, large=1.14, wind=(3.4, 3.6, 2.4), wick=(3, 4, 3))
THROUGH = dict(SWING, shrug={-1: (5, -4), 1: (2, 4)}, hips=(-1.0, -1.7, -1.7), below=(-12, 11, -3), above=(-38, 17, 8), head=(34, -34, -6), feet=((2.4, 4.9, 1.0), (-2.0, -4.5, 0)), toes=((.35, -.78, -.5), (-.25, -1, 0)), knees=((.35, -.9, 0), (-.15, -1, .2)),
               right=((-7.2, -4.9, 9.6), (*blade(150, .02),), (*leads(150, .1),), (-.5, .8, -.6)), sheath=((.52, .76, -.40), (-.76, .52, 0)), large=1.12, wind=(5.0, 2.6, 2.8), wick=(5, 2, 3))
PAST = dict(THROUGH, shrug={-1: (7, -14), 1: (3, 8)}, hips=(-1.1, -1.4, -1.5), below=(-15, 9, -4), above=(-50, 13, 9), head=(46, -30, -7), right=((-7.9, -2.6, 9.4), (*blade(182, .05),), (*leads(182, .15),), (-.2, 1, -.5)), large=1.08, wind=(3.0, 2.0, 1.6), wick=(3, 2, 2))
straight = lambda k: k
fast_in = lambda k: k * k
fast_out = lambda k: 1 - (1 - k) ** 2
n = 14.0  # pictures of the game, one step each
blow = keys(((0, WOUND), (2 / n, DRAWN, straight), (5 / n, FRONT, fast_out), (8 / n, mix(FRONT, THROUGH, .14), straight), (11 / n, THROUGH, straight), (1, PAST, fast_out)))


# Facing right the game shows him from the other side, so there it goes the other way round: out from her striking side, across to her knife's own.
def off(turned, lift=0.0):
    x, y, z = leads(turned)
    return -x, -y, lift


WOUND_R = dict(SWING, shrug={-1: (7, -16), 1: (2, 6)}, hips=(-.9, .2, -1.6), below=(-26, 8, -3), above=(-62, 14, 8), head=(56, -32, -4), feet=((1.9, -3.0, 0), (-2.6, 2.6, 0)), toes=((.12, -1, 0), (-.75, -.8, 0)), knees=((.05, -1, .1), (-.6, -.8, 0)),
               right=((-6.8, 2.0, 11.2), (*blade(190, -.10),), (*off(190),), (-.4, .9, -.6)), left='grip', knife='hand', large=1.0, wind=(1.0, 1.4, .4), wick=(0, 1.5, .5))
DRAWN_R = dict(WOUND_R, shrug={-1: (7, -6), 1: (2, 4)}, hips=(-.6, -.6, -1.7), above=(-40, 17, 6), head=(34, -35, -2), right=((-7.0, -2.2, 10.4), (*blade(158, .02),), (*off(158),), (-.6, .8, -.6)), large=1.10, wick=(3, 3, 2))
FRONT_R = dict(SWING, shrug={-1: (6, 14), 1: (0, -6)}, hips=(.4, -2.0, -1.9), below=(-4, 13, 0), above=(2, 22, 2), head=(-2, -40, -2), feet=((1.5, -4.9, 0), (-2.7, 4.7, 1.2)), toes=((.05, -1, 0), (-.45, -.72, -.55)), knees=((.05, -1, .2), (-.45, -.85, 0)),
               right=((-2.2, -8.9, 9.7), (*blade(94, .06),), (*off(94),), (-1, .2, -.5)), left='grip', knife='hand', large=1.14, wind=(-3.4, 3.6, 2.4), wick=(-3, 4, 3))
THROUGH_R = dict(FRONT_R, shrug={-1: (4, 18), 1: (0, -8)}, hips=(1.0, -1.7, -1.7), below=(12, 11, 3), above=(40, 18, -8), head=(-36, -35, 5), feet=((2.0, -4.5, 0), (-2.4, 4.9, 1.0)), toes=((.25, -1, 0), (-.35, -.78, -.5)),
                 right=((3.0, -7.6, 9.9), (*blade(32, .02),), (*off(32, .1),), (-.9, -.5, -.3)), large=1.12, wind=(-5.0, 2.6, 2.8), wick=(-5, 2, 3))
PAST_R = dict(THROUGH_R, shrug={-1: (3, 22), 1: (0, -10)}, hips=(1.1, -1.4, -1.5), below=(15, 9, 4), above=(50, 14, -9), head=(-46, -31, 6), right=((4.4, -5.8, 9.9), (*blade(2, .04),), (*off(2, .15),), (-.8, -.6, -.2)), large=1.08, wind=(-3.0, 2.0, 1.6), wick=(-3, 2, 2))
blow_right = keys(((0, WOUND_R), (2 / n, DRAWN_R, straight), (5 / n, FRONT_R, fast_out), (8 / n, mix(FRONT_R, THROUGH_R, .10), straight), (11 / n, THROUGH_R, straight), (1, PAST_R, fast_out)))

# After the blow. The game is done with it at once, and she is not: she holds how it ended, shakes the blade off to her side and puts it home. Whatever the player does next breaks that off, so
# all of it may take its time (`NAME_after`, hero_motion.cpp). The hand, the sheath and the blade in numbers, so that nothing jumps where one word follows another.
def numbers(p):
    return hero_pose(taper, p)


def led(move, steps, hips=2, chest=1):
    """The same with hips that are two steps ahead and a chest that is one: strength comes out of the ground, and the hand comes last. Only where the sheath is given in words, for it hangs from the hips."""
    def at(t):
        p, low, high = move(t), move(min(t + hips / steps, 1)), move(min(t + chest / steps, 1))
        return dict(p, hips=low['hips'], below=low['below'], above=high['above'])
    return at


def at_home(p, out, along, back, elbow=(-.9, -.3, .2)):
    """Her hand on the knife that is so far out of its sheath."""
    large = taper.STOWED + (1 - taper.STOWED) * min(out / 5, 1)  # It grows while it comes out, and that no one sees
    p = dict(p, left='sheath', sheath=(along, back), knife='hand', large=large)
    mouth, along, back = numbers(p)['sheath']
    return numbers(dict(p, right=(tuple(mouth - along * (2.9 * large + out)), tuple(along), tuple(-back), elbow)))


FLICK = dict(REST, shrug={-1: (-4, -8), 1: (0, 4)}, hips=(-.5, .3, -.9), below=(-6, 2, -3), above=(-32, 2, 5), head=(30, -20, -6), feet=((2.3, -2.9, 0), (-2.4, 2.0, 0)), toes=((.35, -1, 0), (-.6, -1, 0)), knees=((.3, -1, 0), (-.4, -1, 0)),
             right=((-7.6, -2.0, 7.6), (-.52, -.50, -.69), (-.30, -.52, -.80), (-.6, 1, -.2)), left='grip', knife='hand', large=1.06, wind=(1.2, -.8, .6), wick=(1, -1, 1))
SEEKS = dict(REST, shrug={-1: (3, 12), 1: (0, -4)}, hips=(.3, .2, -.9), below=(12, 3, 2), above=(40, 7, -3), head=(-26, -24, 4), feet=FLICK['feet'], toes=FLICK['toes'], knees=FLICK['knees'], wind=(-1.2, .8, .4), wick=(-.8, .8, .4))
LAID = ((.36, .84, -.40), (-.88, .42, 0))  # how she turns the sheath towards it
HANGING = numbers(REST)['sheath'][1:]
IN = at_home(SEEKS, 0, *LAID)
CALM = numbers(dict(REST, wind=(.4, .5, .2)))


def puts_away(start, first, second):
    """From where a blow ends: first she shakes it off, `second`: the moment when its tip is at the sheath, both as parts of the whole."""
    quick = lambda k: 1 - (1 - k) ** 3
    return ((first, numbers(FLICK), quick), (first + .10, numbers(dict(FLICK, wind=(-.3, .3, .1), large=1.0)), straight), (second, at_home(SEEKS, 6.4, *LAID), soft), (second + .16, IN, fast_in),
            (second + .20, IN), (second + .201, dict(IN, knife='hip')), (1, CALM, soft))


HOLDS = dict(PAST, shrug={-1: (9, -16), 1: (3, 8)}, hips=(-1.3, -1.2, -1.7), above=(-56, 14, 10), head=(50, -30, -8), right=((-8.0, -1.8, 9.2), (*blade(191, .06),), (*leads(191, .1),), (-.2, 1, -.5)), wind=(-1.4, .6, .4), wick=(-1, 1, .5))
HOLDS_R = dict(PAST_R, shrug={-1: (4, 24), 1: (0, -10)}, hips=(1.3, -1.2, -1.7), above=(56, 15, -10), head=(-50, -31, 7), right=((4.8, -5.2, 9.7), (*blade(-7, .05),), (*off(-7, .1),), (-.8, -.6, -.2)), wind=(1.4, .6, .4), wick=(1, 1, .5))
blow_after = keys(((0, numbers(PAST)), (.09, numbers(HOLDS), fast_out), (.24, numbers(mix(HOLDS, PAST, .5)), soft), *puts_away(PAST, .36, .64)))
blow_after_right = keys(((0, numbers(PAST_R)), (.09, numbers(HOLDS_R), fast_out), (.24, numbers(mix(HOLDS_R, PAST_R, .5)), soft), *puts_away(PAST_R, .40, .66)))

# All the way round, once for all that she has saved up, and with the star again and again. The blade lies out to her striking side, and she turns with it: from the fourth picture on by an eighth for each.
ROUND = dict(SWING, shrug={-1: (8, -12), 1: (2, 4)}, hips=(0, -.6, -2.2), below=(-10, 10, -2), above=(-26, 14, 4), head=(20, -34, -2), feet=((2.6, -1.9, 0), (-2.3, 2.6, .6)), toes=((.5, -1, 0), (-.4, -1, -.2)), knees=((.5, -.8, 0), (-.5, -.8, 0)),
             right=((-7.3, -1.4, 9.9), (*blade(176, .03),), (*off(176),), (-.4, .8, -.6)), left='grip', knife='hand', large=1.14, wind=(-3.0, 2.6, 2.6), wick=(-5, 3, 4), coat={1: (2.6, .6, 1.8), -1: (-2.6, .6, 1.8)})
COILED = dict(ROUND, shrug={-1: (4, -18), 1: (2, 10)}, hips=(-.3, .3, -2.8), below=(-24, 12, -3), above=(-56, 20, 6), head=(50, -38, -3), right=((-5.8, 3.0, 9.2), (*blade(214, .02),), (*off(214),), (-.5, .9, -.5)), large=1.06, wind=(1.5, 1.0, .6), wick=(0, 1.5, .5), coat={})


def spin(t):
    k = t * 13
    p = mix(COILED, ROUND, soft(min(max((k - 2.4) / 1.6, 0), 1)))
    if k > 11:
        p = mix(p, dict(ROUND, hips=(0, -.4, -1.4), wind=(-1.2, 1.4, 1), coat={}), soft((k - 11) / 2))
    return dict(p, turned=26 - 45 * max(k - 4, 0) + (k - 4) * 4 * (k < 4))


# It has carried her off her feet: she catches herself, and the room goes on turning round her for a while.
def spin_after(t):
    n = t * 78  # steps
    low = dict(ROUND, hips=(-.6, .6, -2.9), below=(-14, 12, 4), above=(-34, 18, 9), head=(30, -30, -8), feet=((3.4, -2.6, 0), (-2.8, 3.0, 0)), wind=(3.2, .6, .8), wick=(3, 1, 1), coat={})
    if n < 12:
        return dict(mix(numbers(dict(ROUND, hips=(0, -.4, -1.4), wind=(-1.2, 1.4, 1), coat={})), numbers(low), fast_out(min(n / 6, 1))), turned=-19 - 14 * fast_out(n / 12))
    a, fades = two * (n - 12) / 26, 1 - .55 * soft(min((n - 12) / 38, 1))
    x, y = math.sin(a) * fades, math.cos(a) * fades
    reels = dict(REST, hips=(1.5 * x, .5 * y, -1.2), below=(7 * x, 4 + 2 * y, -9 * x), above=(-16 + 8 * x, 3 - 5 * y, 11 * x), head=(9 * x, -14 + 9 * y, 15 * x), feet=((2.5, -1.4 - .8 * max(x, 0), .7 * max(-x, 0)), (-2.5, 1.0 + .8 * min(x, 0), .7 * max(x, 0))),
                 toes=((.35, -1, 0), (-.5, -1, 0)), knees=((.6, -1, 0), (-.6, -1, 0)), right=((-7.2 + 1.2 * x, -1.6 - 1.0 * y, 7.6 + .5 * y), (-.50 + .1 * x, -.42, -.75), (-.4, -.55, -.7), (-.8, 1, -.2)), left='grip', knife='hand', large=1.0,
                 wind=(-1.6 * y, .5, .4), wick=(-2 * y, .8, .6))
    p = mix(dict(numbers(low)), numbers(reels), soft(min((n - 12) / 9, 1)))
    if n > 50:
        p = keys(((0, p), (.30, at_home(SEEKS, 6.4, *LAID), soft), (.54, IN, fast_in), (.60, IN), (.601, dict(IN, knife='hip')), (1, CALM, soft)))((n - 50) / 28)
    return dict(p, turned=-33 * (1 - soft(min((n - 12) / 20, 1))))


def star(t):
    return dict(ROUND, turned=26 - 360 * t, hips=(0, -.6, -2.2 + .5 * math.sin(two * 2 * t)))


# Held out while she saves up for that: low on her striking side, the edge down
HELD = dict(REST, hips=(.35, -.5, -1.1), below=(-10, 6, 0), above=(-14, 9, 1), head=(12, -28, 1), feet=((1.6, -1.6, 0), (-1.9, 1.9, 0)), toes=((.2, -1, 0), (-.55, -1, 0)), knees=((.2, -1, 0), (-.4, -1, 0)),
            right=((-3.7, -5.0, 8.3), (*blade(70, .04),), (-.12, 0, -1), (-1, .7, -.3)), left='grip', knife='hand', large=1.0)


def held(t):
    b = math.sin(two * t)
    at, *how = HELD['right']
    return dict(HELD, hips=(HELD['hips'][0], -.5, -1.1 + .06 * b), right=((at[0], at[1], at[2] + .12 * b), *how), wind=(0, .4 + .2 * b, .1))


def held_walk(t):
    p = run(t, .86)
    at, *how = HELD['right']
    return dict(p, above=(p['above'][0] * .4 - 12, 14, p['above'][2]), head=(12, -32, p['head'][2]), below=(p['below'][0] * .7 - 6, 10, p['below'][2]),
                right=((at[0], at[1] - .5, at[2] - .2 + .35 * math.cos(two * 2 * (t - .1))), *how), left='grip', knife='hand', large=1.0, wind=(0, 2.4, 1.0))


def poke(t):
    out = dict(HELD, hips=(-.2, -2.0, -1.6), below=(8, 14, 0), above=(24, 22, -3), head=(-20, -38, 2), feet=((1.9, 3.9, 1.0), (-1.4, -4.4, 0)), toes=((.4, -.8, -.5), (-.05, -1, 0)), knees=((.4, -.9, 0), (-.05, -1, .2)),
               right=((-1.5, -9.0, 10.0), (*blade(88, .0),), (-.10, 0, -1), (-1, .3, -.6)), large=1.10, wind=(0, 3.4, 1.6), wick=(0, 4, 2))
    return keys(((0, mix(HELD, out, .35)), (.4, out, fast_out), (1, mix(HELD, out, .5))))(t)


# Leaning on something heavy with both hands, small steps
def push(t):
    p = run(t, .62)
    sway = math.cos(two * t)
    return dict(p, hips=(0, .9, -2.0 - .25 * math.cos(two * 2 * (t - .16))), below=(-5 * sway, 22, 0), above=(6 * sway, 33, 0), head=(-3 * sway, -42, 0),
                right=palm(-1, (-2.9, -7.9, 11.4), (0, -1, 0), (-.25, 0, 1), (-1, .5, -.5)), left=palm(1, (2.9, -7.9, 11.4), (0, -1, 0), (.25, 0, 1), (1, .5, -.5)), fingers={-1: .03, 1: .03}, shrug={-1: (9 + 4 * sway, 12 - 5 * sway), 1: (9 - 4 * sway, 12 + 5 * sway)}, loose=dict(right=0.0, left=0.0), wind=(0, .7, .1), wick=(0, .8, 0))


# A load stands on the crown of her hat, as porters and water carriers have it. She sets it down there with both hands at the rim (LOADED), lets go and balances it: below it all is upright and calm,
# and her arms are out at her sides, palms down, to set right what tips.
LOADED = dict(REST, load=1, fingers={-1: .55, 1: .55}, shrug={-1: (4, 0), 1: (4, 0)}, hips=(0, 0, -.45), below=(0, 0, 0), above=(0, -1, 0), head=(0, 6, 2), feet=((1.7, -.4, 0), (-1.7, .4, 0)), toes=((.25, -1, 0), (-.25, -1, 0)), knees=((.2, -1, 0), (-.2, -1, 0)),
              right='rim', left='rim', knife='hip')


def out(s, aside=6.3, ahead=.9, high=9.9):
    """An open hand beside her, its palm to the floor, which weighs against the load."""
    return palm(s, (s * aside, -ahead, high), (s * .12, 0, -1), (s * .8, -.55, .18), (s, .7, -.25))


BALANCES = dict(LOADED, right=out(-1), left=out(1, 6.1, .5, 10.5), fingers={-1: .06, 1: .06}, shrug={-1: (1, -3), 1: (2, -3)}, hips=(0, 0, -.35), above=(0, -3, 0))


def carry(t):
    """She stands under it as still as she can. It tips a little, she sets that right with her hips and her arms, and once she looks with one hand whether it is still there."""
    b, tips = math.sin(two * t * 3), .30 * math.sin(two * t * 2) + .9 * bump(t, .22, .34) - .6 * bump(t, .32, .42)
    p = dict(BALANCES, hips=(.42 * tips, 0, -.35 + .04 * b), below=(0, 0, -2.2 * tips), above=(0, -3 - .8 * b, 2.6 * tips), head=(0, 7 + .4 * b, 2), right=out(-1, 6.3, .9, 9.9 + 1.15 * tips), left=out(1, 6.1, .5, 10.5 - 1.15 * tips), wind=(-.5 * tips, .3 + .15 * b, 0))
    feels = leaves(t, .56, .64, .74, .83)
    if feels > 0:
        there = taper.on_rim(p, 1)
        p['left'] = tuple(tuple(q) for q in mix(p['left'], tuple(map(tuple, there)), feels))
        p['fingers'] = {-1: .06, 1: .06 + .49 * feels}
    return p


def carry_walk(t):
    """Quick feet, hips that give way under it, and all above her waist glides: whoever carries on the head keeps the load level. Her arms swing a little and hold the balance."""
    p = run(t, .80)
    bounce, turn, sway = math.cos(two * 2 * (t - .16)), math.cos(two * t), math.cos(two * (t - .16))
    late = math.cos(two * (t - .24))
    return dict(p, load=1, hips=(p['hips'][0] * 1.5, -.1, -.80 - .22 * bounce), below=(-7 * turn, 4, 4.5 * sway), above=(5 * turn, 1 + .5 * bounce, -4.0 * sway), head=(-1.5 * turn, 3 - .5 * bounce, 2 + .4 * sway),
                right=out(-1, 6.2, 1.0 + 1.3 * turn, 10.0 - .75 * late), left=out(1, 6.0, .7 - 1.3 * turn, 10.5 + .75 * late), fingers={-1: .08, 1: .08}, shrug={-1: (1 + 2 * bounce, -3 + 3 * turn), 1: (2 + 2 * bounce, -3 - 3 * turn)},
                loose=dict(right=0.0, left=0.0), wind=(0, 2.2, .8), wick=(0, 5, 3))


# Home with Gran, who walks 13 pixels to her left. The gloved hand lies below Gran's elbow and carries a part of her, so all above Taper's waist is still, and she looks where Gran will set her foot.
LENDS = palm(-1, (-6.1, -1.9, 10.5), (-.1, .1, 1), (-.75, -1, .1), (-.5, 1, -.5))


def leads_walk(t):
    p = run(t, .62)
    bounce, turn, sway = math.cos(two * 2 * (t - .16)), math.cos(two * t), math.cos(two * (t - .16))
    return dict(p, hips=(p['hips'][0] - .25, -.1, -.62 - .16 * bounce), below=(-4 * turn, 5, -2 + 2.0 * sway), above=(-4 + 3 * turn, 9 + .6 * bounce, -3 - 1.5 * sway), head=(-10 - turn, -24 - .6 * bounce, 1 + .4 * sway), right=LENDS, fingers={-1: .30},
                shrug={-1: (4, 8), 1: (1, 0)}, loose=dict(right=0.0, left=0.0), wind=(0, 1.2, .5), wick=(0, 3, 2))


def leads(t):
    """Both stand, and she waits for her."""
    b, late = math.sin(two * t * 2), math.sin(two * t * 2 - .9)
    return dict(REST, hips=(-.35, .1, -.2 + .03 * b), below=(0, 2, -2), above=(-5, 6 - 1.2 * b, -4), head=(-26, -20 + late, 3), right=LENDS, fingers={-1: .30}, shrug={-1: (4 + 1.5 * b, 8), 1: (1 + 1.5 * b, 0)}, loose=dict(right=0, left=0), wind=(0, .4, .2), wick=(0, 1, .5))


# Up from the floor, and backwards down again
GRASPS = dict(REST, load=0, shrug={-1: (-3, 16), 1: (-3, 16)}, hips=(0, 1.0, -3.4), below=(0, 34, 0), above=(0, 50, 0), head=(0, -44, 0), feet=((2.1, .6, 0), (-2.0, -1.4, 0)), toes=((.4, -1, 0), (-.3, -1, 0)), knees=((.7, -1, 0), (-.6, -1, 0)),
              right=palm(-1, (-3.9, -7.6, 4.3), (1, 0, .1), (.2, -1, -.3), (-1, .2, .4)), left=palm(1, (3.9, -7.6, 4.3), (-1, 0, .1), (-.2, -1, -.3), (1, .2, .4)), fingers={-1: .2, 1: .2}, knife='hip', wind=(0, .8, .4), wick=(0, 1.5, .5))
RAISES = dict(LOADED, load=0, shrug={-1: (8, 8), 1: (8, 8)}, hips=(0, -.2, -1.4), below=(0, 10, 0), above=(0, 14, 0), head=(0, -24, 0), feet=GRASPS['feet'], right=palm(-1, (-3.9, -6.8, 12.4), (.8, 0, .6), (.1, -.8, .6), (-1, .5, -.5)), left=palm(1, (3.9, -6.8, 12.4), (-.8, 0, .6), (-.1, -.8, .6), (1, .5, -.5)), fingers={-1: .2, 1: .2})
# The game shows five of its six pictures, so it ends at .83. She heaves the pot up in six steps (tossing.cpp) and brings it across the brim. Then it lands on her: she sinks in her knees, and
# stands up under it (`carry_first`).
SINKS = dict(mix(GRASPS, RAISES, .55), hips=(0, .6, -2.7), below=(0, 20, 0), above=(0, 30, 0), head=(0, -34, 0))
HEAVES = dict(RAISES, load=.20, shrug={-1: (10, 8), 1: (10, 8)}, hips=(0, -.3, -.7), below=(0, 4, 0), above=(0, 4, 0), head=(0, -20, 0),
              right=palm(-1, (-4.4, -6.6, 13.8), (.7, .1, .7), (-.1, -.7, .7), (-1, .5, -.6)), left=palm(1, (4.4, -6.6, 13.8), (-.7, .1, .7), (.1, -.7, .7), (1, .5, -.6)), fingers={-1: .15, 1: .15})
LANDS = dict(LOADED, hips=(0, .3, -1.9), below=(0, 4, 0), above=(0, 3, 0), head=(0, 2, 2))
lift = keys(((0, GRASPS), (.17, GRASPS), (.27, mix(GRASPS, RAISES, .35), fast_out), (.44, SINKS), (.55, HEAVES, fast_in), (.71, dict(LOADED, hips=(0, 0, .1), above=(0, -4, 0), head=(0, 9, 2)), straight), (.83, LANDS), (1, LANDS)))
STANDS_UP = dict(LOADED, hips=(0, 0, -.2), above=(0, -3, 0))
carry_first = keys(((0, LANDS), (.24, STANDS_UP), (.44, STANDS_UP), (.72, dict(STANDS_UP, right=out(-1, 6.5, .9, 10.8), fingers={-1: 0, 1: .3}, shrug=BALANCES['shrug'])), (1, BALANCES)))
FLINGS = dict(REST, load=0, shrug={-1: (10, 14), 1: (10, 14)}, loose=dict(right=.6, left=.6), hips=(0, -1.8, -1.5), below=(0, 14, 0), above=(0, 28, 0), head=(0, -44, 0), feet=((1.8, 3.6, 1.0), (-1.6, -3.8, 0)), toes=((.3, -.8, -.5), (-.1, -1, 0)), knees=((.3, -.9, 0), (-.1, -1, .1)),
              right=palm(-1, (-4.2, -8.7, 17.0), (.3, -.9, .3), (-.1, -.3, 1), (-1, .5, -.5)), left=palm(1, (4.2, -8.7, 17.0), (-.3, -.9, .3), (.1, -.3, 1), (1, .5, -.5)), fingers={-1: -.1, 1: -.1}, knife='hip', wind=(0, 3.4, 1.8), wick=(0, 5, 3))
# It leaves her hands in the first picture, so all her strength is in what comes after: she snaps through, and goes on over her front foot until she catches herself.
FOLLOWS = dict(FLINGS, fingers={-1: .15, 1: .15}, shrug={-1: (-3, 20), 1: (-3, 18)}, loose=dict(right=1.0, left=1.0), hips=(.2, -2.6, -2.1), below=(4, 24, 2), above=(10, 44, 4), head=(-6, -56, -2), feet=((1.9, -3.9, 0), (-1.5, 4.6, 2.9)), toes=((.2, -1, 0), (-.1, -.75, -.9)), knees=((.3, -1, 0), (-.15, -1, .1)),
               right=((-3.4, -7.8, 7.6), (-.1, -.6, -.6), (-.5, -.6, .4), (-1, .4, .2)), left=((3.8, -6.6, 8.2), (.1, -.6, -.6), (.5, -.6, .4), (1, .4, .2)), wind=(0, 1.8, 3.4), wick=(0, 2, 5))
# Her hands come up to it from her sides while it already goes: the game lets it fly at once.
SHOVES = dict(LOADED, hips=(0, .2, -.9), below=(0, -4, 0), above=(0, -4, 0), head=(0, 6, 1), shrug={-1: (16, 8), 1: (16, 8)}, fingers={-1: 0, 1: 0},
              right=palm(-1, (-7.5, -2.8, 18.4), (.25, -.8, .5), (-.15, -.2, 1), (-1, .4, -.6)), left=palm(1, (7.5, -2.8, 18.4), (-.25, -.8, .5), (.15, -.2, 1), (1, .4, -.6)))
throw_arms = keys(((0, SHOVES), (.065, SHOVES), (.23, FLINGS, fast_out), (.45, mix(FLINGS, FOLLOWS, .25), straight), (1, FOLLOWS, fast_out)))


def throw(t):
    # The clay leaves at once. The folded crown takes another few pictures to draw in.
    return dict(throw_arms(t), fold=1 - soft(min(t / .42, 1)))


CATCHES = dict(REST, fingers={-1: .3, 1: .3}, shrug={-1: (6, -10), 1: (6, -8)}, loose=dict(right=1.0, left=1.0), hips=(.3, -1.5, -2.2), below=(0, 12, 0), above=(-6, 16, 0), head=(4, -36, 0), feet=((2.0, -3.8, 0), (-2.0, 1.2, 0)), toes=((.3, -1, 0), (-.4, -1, 0)), knees=((.4, -1, 0), (-.4, -1, 0)),
               right=((-6.6, 1.8, 9.0), (-.2, .3, -.9), (-.8, .4, 0), (-.6, 1, .2)), left=((6.4, 1.6, 9.4), (.2, .3, -.9), (.8, .4, 0), (.6, 1, .2)), knife='hip', wind=(0, -1.6, .8), wick=(0, -1.5, 1))
TALL = dict(REST, shrug={-1: (-4, -8), 1: (-3, -6)}, hips=(0, .1, -.3), below=(0, -2, 0), above=(-8, -7, 3), head=(6, -14, -5), wind=(0, .8, .2))
throw_after = keys(((0, FOLLOWS), (.32, CATCHES, fast_out), (.45, mix(CATCHES, REST, .12)), (.78, TALL), (1, REST)))

# From the hand, without the knife
ARM = dict(REST, left='grip', knife='hip')
BACK = dict(ARM, fingers={-1: 1}, shrug={-1: (8, -14), 1: (0, 4)}, hips=(-.6, .5, -1.0), below=(-16, 3, -2), above=(-46, 2, 6), head=(42, -24, -3), feet=((1.6, -2.4, 0), (-2.0, 2.2, 0)), toes=((.1, -1, 0), (-.7, -1, 0)), knees=((.1, -1, 0), (-.5, -.9, 0)),
            right=((-6.4, 2.6, 13.8), (-.2, .3, .9), (-.9, .5, 0), (-.6, .6, -.9)), wind=(.8, .8, .2))
AHEAD = dict(ARM, fingers={-1: 0}, shrug={-1: (5, 16), 1: (0, -6)}, loose=dict(right=1.0, left=0.0), hips=(.2, -1.6, -1.3), below=(8, 11, 1), above=(26, 20, -3), head=(-22, -36, 2), feet=((1.6, -3.9, 0), (-1.9, 3.7, 1.0)), toes=((.05, -1, 0), (-.35, -.8, -.5)), knees=((.05, -1, .1), (-.35, -.9, 0)),
             right=((-1.2, -8.2, 12.6), (.3, -.6, .7), (-.6, -.8, .1), (-1, .3, -.6)), wind=(-1.6, 3.0, 1.6), wick=(-1, 4, 2))
# The game holds a boomerang, a hookshot and a rod elsewhere for each way that he faces, and draws them there: the hand goes to them (grips.py)
def hand(at, grip, out=(-1, 0, -.1), elbow=(-1, .3, -.6)):
    return dict(right=(at, grip, out, elbow))


def fling(at):
    """She winds up as long as the game has it in the hand, and only then lets it fly."""
    back = dict(BACK, **hand(at, (-.2, .3, .9), (-.9, .5, 0), (-.6, .6, -.9)))
    return keys(((0, back), (.30, dict(back, hips=(-.7, .8, -1.1), above=(-50, 0, 7), head=(46, -22, -3)), straight), (.46, AHEAD, fast_out), (1, mix(AHEAD, REST, .55))))


FLINGS_TO = dict(fling_down=(-7.6, .2, 14.0), fling_right=(-2.6, 4.6, 14.0), fling_left=(-2.0, 4.8, 14.6), fling_up=(-7.0, -1.8, 14.6))
hook = lambda at: lambda t: dict(AHEAD, fingers={-1: 1}, hips=(.1, -.9, -1.3), above=(18, 14, -2), head=(-14, -30, 1), wind=(-.4, 1.2, .4), **hand(at, (0, .1, 1), (0, -1, 0), (-1, .4, -.6)))
HOOKS_TO = dict(hook_down=(-4.8, -7.0, 10.6), hook_right=(-.2, -8.0, 9.0), hook_left=(-1.0, -8.0, 9.0), hook_up=(-4.8, -7.2, 15.0))
OVER_HEAD = dict(BACK, below=(-6, -4, 0), above=(-20, -10, 2), head=(16, -14, 0))


def rod(first, second, third):
    """Up over her head, and down before her"""
    low = dict(AHEAD, fingers={-1: 1}, hips=(.2, -1.6, -1.6), above=(20, 20, -3))
    return keys(((0, dict(OVER_HEAD, **hand(first, (.1, .3, .95), (-.9, .3, -.2), (-1, .4, -.4)))), (.40, dict(low, **hand(second, (.05, -.8, .55))), fast_out), (.70, dict(low, **hand(third, (.05, -.98, .1))), straight),
                 (1, dict(low, **hand(third, (.05, -.98, .1))))))


RODS_TO = dict(rod_down=((-7.8, -1.4, 16.4), (-7.6, -3.4, 13.0), (-6.0, -6.0, 10.6)), rod_right=((-2.0, -2.6, 16.6), (-.6, -8.0, 10.4), (-.2, -7.4, 8.8)),
               rod_left=((-1.0, -2.8, 17.4), (-1.0, -8.0, 10.4), (-2.4, -7.2, 9.0)), rod_up=((-7.0, -.2, 16.4), (-6.6, -5.8, 13.6), (-6.4, -6.6, 13.6)))
powder = keys(((0, dict(ARM, fingers={-1: .9}, right=((-3.4, -2.4, 8.4), (0, -.6, .7), (-1, 0, 0), (-1, .7, -.3)), above=(-16, 12, 0), head=(12, -30, 0))), (.35, dict(AHEAD, loose=dict(right=.6, left=0.0), right=((-3.0, -7.4, 14.4), (.3, -.5, .8), (-.5, -.7, .5), (-1, .4, -.4))), fast_out),
               (.7, dict(AHEAD, loose=dict(right=.6, left=0.0), right=((-.2, -8.0, 12.4), (.5, -.7, .4), (-.4, -.8, .4), (-1, .2, -.5))), straight), (1, mix(AHEAD, REST, .5))))

# With the bow in her bare hand she stands sideways, the gloved one draws
AIMS = dict(REST, fingers={-1: .95, 1: 1}, hips=(0, -.2, -1.1), below=(-28, 3, 0), above=(-62, 3, 0), head=(58, -24, 0), feet=((1.4, -3.2, 0), (-1.6, 2.6, 0)), toes=((-.1, -1, 0), (-1, -.5, 0)), knees=((.05, -1, 0), (-.7, -.7, 0)),
            left=((1.9, -7.0, 12.6), (.05, 0, 1), (.2, -1, 0), (1, .3, -.6)), right=((-1.7, -1.6, 13.6), (0, .2, 1), (-.4, -.9, 0), (-1, .5, .1)), knife='hip', wind=(0, .5, .1))
bow = keys(((0, dict(AIMS, string='hand')), (.30, dict(AIMS, string='hand', right=((-2.4, -.3, 13.6), (0, .2, 1), (-.4, -.9, 0), (-1, .5, .1))), straight), (.31, AIMS), (.55, dict(AIMS, right=((-4.4, 2.2, 13.9), (-.2, .1, 1), (-.8, .5, 0), (-1, .5, .2)), fingers={-1: .05, 1: 1}, above=(-70, 1, 0), head=(65, -23, 0)), fast_out),
            (1, dict(AIMS, right=((-4.2, 1.6, 13.2), (-.2, .1, 1), (-.8, .5, 0), (-1, .5, 0)), fingers={-1: .3, 1: 1}))))

# Things that happen to her
hurt = lambda t: dict(REST, hips=(0, 1.8, -.9), below=(6, -14, 3), above=(10, -20, 5), head=(-10, -16, -8), feet=((2.4, -2.6, .7), (-1.6, 1.0, 0)), toes=((.4, -1, .5), (-.3, -1, 0)), knees=((.4, -1, .2), (-.3, -1, 0)),
                      right=((-7.0, 1.0, 16.2), (-.4, -.4, .8), (-.8, .4, .2), (-.3, .2, -1)), left=((6.8, .4, 14.6), (.4, -.5, .7), (.8, .4, .2), (.3, .2, -1)), knife='hip', wind=(0, -2.2, 2.0), wick=(0, -3, 3),
                      shrug={-1: (13, 10), 1: (11, 10)}, loose=dict(right=1.0, left=1.0), fingers={-1: -.3, 1: -.3})
STRUCK = dict(hurt(0), fingers={-1: .55, 1: .55}, shrug={-1: (12, 20), 1: (12, 20)}, loose=dict(right=1.0, left=1.0), hips=(0, .6, -2.2), below=(-10, 18, -4), above=(-22, 26, -8), head=(30, -50, 14), feet=((2.2, -1.0, 0), (-2.0, 1.6, 0)), right=((-5.2, -4.6, 9.4), (-.2, -.7, .3), (-.9, .2, .1), (-1, .6, -.2)), left=((4.4, -5.0, 8.8), (.2, -.7, .3), (.9, .2, .1), (1, .6, -.2)),
              wind=(1.6, 1.4, .4), wick=(1, 2, 0))
FLUNG = dict(hurt(0), shrug={-1: (16, 8), 1: (16, 8)}, loose=dict(right=1.0, left=1.0), hips=(0, 2.2, -.4), below=(8, -20, 4), above=(13, -28, 7), head=(-12, -8, -11), feet=((2.5, -4.2, 2.2), (-1.8, -2.4, 1.0)), toes=((.4, -.7, .8), (-.3, -.8, .6)), wind=(0, -3.4, 2.6), wick=(0, -5, 3))
hurt_first = keys(((0, STRUCK), (.22, STRUCK), (.60, FLUNG, fast_out), (1, hurt(0))))
# She comes down on one knee and a hand, shakes it off, and gets up again.
LANDS = dict(REST, fingers={-1: 0, 1: .5}, shrug={-1: (12, 6), 1: (9, 10)}, loose=dict(right=0.0, left=1.0), hips=(.4, 1.2, -4.3), below=(-8, 26, 4), above=(-16, 42, 6), head=(12, -40, -6), feet=((2.7, -3.4, 0), (-2.2, 3.4, 1.2)), toes=((.4, -1, 0), (-.2, -.7, -.7)), knees=((.6, -1, .3), (-.4, -1, -.4)),
             right=palm(-1, (-4.6, -6.4, .85), (0, 0, -1), (-.3, -1, 0), (-1, .5, .3)), left=((3.6, -4.2, 6.6), (.1, -.5, -.8), (.9, -.1, -.2), (1, .4, .1)), knife='hip', wind=(0, .8, 2.2), wick=(0, 1.5, 2.5))


# She kneels behind three small ones that have dried out, in the middle and with her face to us. They lie in a row before her, each 10 from the next. Her hat is a wall at the end of it where the wind comes from:
# its rim stands on the ground there, and her glove holds it. Out of her bare hand comes the water. Her arms are short, so for the ones at the ends she goes over on her knees, and the hat leans over with her.
# (Kneeling as in the drawings that we looked at: the thigh ahead lies level, the knee behind is right below her hips, and the toes behind it are bent.)
ROW, NEXT, STANDS_AT = -9.0, 10.0, -15.6  # before her the row, from one to the next, and where the rim stands beyond the last one


def wall(leans, grip=46, rim=7.75):
    """Her hat off her head, and how it is turned. It stands on its rim and leans so far over the row, in degrees. `grip`: so far from its highest place towards her is the side that she has in her glove."""
    k, g = math.radians(leans), math.radians(grip)
    high, up = vec(math.sin(k), 0, math.cos(k)), vec(-math.cos(k), 0, math.sin(k))
    at = vec(STANDS_AT, ROW + 2.6, -.1) + high * rim
    near = high * math.cos(g) + vec(0, 1, 0) * math.sin(g)
    return at, np.column_stack([-near, np.cross(up, -near), up])


def at_brim(off, far=7.75):
    """Her glove at its edge: fingers outside, thumb inside."""
    at, ways = off
    return at - ways[:, 0] * far + ways[:, 2] * .2, ways[:, 1], unit(ways[:, 0] * .75 + ways[:, 2] * .55), (-1, .2, .35)


def beside(leans, goes, **more):
    """Down on one knee, and so far along the row."""
    feet = tuple((x + goes, y, z) for x, y, z in ((2.5, -2.9, 0), (-1.5, 4.6, 1.3)))
    return dict(REST, fingers={-1: .8, 1: .78}, shrug={-1: (10, 0), 1: (4, 4)}, loose=dict(right=0, left=0), feet=feet, toes=((.20, -1, 0), (-.05, -.55, -.85)), knees=((.30, -1, .30), (-.25, -1, -.45)), hat_off=wall(leans), right=at_brim(wall(leans)),
                knife='hip', wind=(0, -.5, .2), wick=(0, 0, -1), **more)


UPRIGHT = (.30, -.10, .95), (-.55, -.80, 0), (1, .2, -.4)
TIPPED = (-.58, -.34, -.74), (-.45, -.85, .25), (1, .1, -.1)
# At the far end from the hat, in the middle, and at the hat: waiting with the bottle upright, and pouring. A search has found how she has to lean for both hands to be where they belong.
# Her face is up more than that of somebody who looks at her knees: from above a level face looks angry, whatever its brows do.
def leaning(leans, goes, waits, pours):
    return tuple(beside(leans, goes, hips=hips, below=below, above=above, head=head, left=(at, *held)) for (hips, below, above, head, at), held in ((waits, UPRIGHT), (pours, TIPPED if goes < 2 else ((-.10, -.72, -.68), (-.45, -.60, .62), (1, .1, -.1)))))


DOWN_THERE, POURING = zip(leaning(52.5, 3.0, ((3.3, 0, -4.75), (-5, 20, 6.5), (-10.5, 29.5, -2), (30, -52, -2), (9.2, -6.7, 11.0)), ((3.3, 0, -4.75), (-3.5, 19, 6), (-9.5, 30, -.5), (30, -56, -2), (10.2, -6.5, 11.0))),
                          leaning(35.5, 0, ((-.2, 1.0, -4.75), (.5, 14.5, 0), (0, 28, -.4), (4, -50, 2), (.8, -7.0, 11.0)), ((-.2, 1.0, -4.75), (0, 14, -.4), (0, 28, -.3), (4, -54, 2), (1.6, -7.4, 11.0))),
                          leaning(16.5, -4.8, ((-4.7, .6, -4.75), (1.5, 16.5, -13.6), (-1.5, 28.5, -13.4), (-15, -52, 8), (-7.8, -7.0, 11.2)), ((-5.2, .6, -4.75), (2.4, 17.6, -13.6), (-4, 30, -13.6), (-14, -56, 8), (-7.8, -7.5, 11.2))))
BESIDE = DOWN_THERE[1]
TAKES_HAT = dict(REST, fingers={-1: .5, 1: .6}, shrug={-1: (22, 0), 1: (2, 0)}, loose=dict(right=0, left=.2), hips=(.1, .2, -.5), below=(0, 4, 0), above=(0, 8, 0), head=(4, -6, 4), feet=((1.9, -.9, 0), (-1.5, .6, 0)), toes=((.30, -1, 0), (-.25, -1, 0)),
             knees=((.25, -1, 0), (-.15, -1, 0)), left=((3.0, -.5, 9.6), (.2, -.3, 1), (-.3, -.3, -.9), (1, .6, -.1)), knife='hip')
GOES_DOWN = dict(BESIDE, hips=(.3, .8, -2.9), below=(2, 12, -1), above=(4, 20, 1), head=(6, -27, 4), feet=((2.5, -2.9, 0), (-1.5, 4.0, .6)), toes=((.20, -1, 0), (-.10, -.8, -.5)), knees=((.30, -1, .15), (-.20, -1, -.1)), left=((2.4, -4.0, 9.4), (.3, 0, 1), (-.5, -.7, -.2), (1, .4, -.3)))


def kneels(t):
    """Down beside somebody small: her glove takes the brim, the hat goes over to where the wind comes from, and her knee is on the ground before the hat is. `t`: 1 is down."""
    free = (-5, 0, 8), (0, -1, 0), (0, 0, -1), (-1, 1, 0)
    body = lambda p: {**{k: v for k, v in p.items() if k != 'hat_off'}, 'right': free}
    rows = ((0, body(dict(REST, left=TAKES_HAT['left'], knife='hip'))), (.28, body(TAKES_HAT)), (.66, body(GOES_DOWN)), (1, body(BESIDE)))
    p = through(rows, soft, lambda q: q)(t)
    goes = soft(min(max((t - .28) / .62, 0), 1))
    w = Person(p, taper.BUILD)
    (on, ways), (off, turned) = taper.hat_at(w), BESIDE['hat_off']
    # Her hand leads, and the hat hangs on it: off her head to the front, for a moment before her breast as one holds a hat, and down at her side. Straight to the side it would go through her neck
    before = unit(vec(.35, -.80, -.48))
    crown = unit(vec(0, -.50, .87) - before * (vec(0, -.50, .87) @ before))
    before = np.column_stack([before, np.cross(crown, before), crown])
    between_ = lambda a, b, k: a @ Rotation.from_rotvec(Rotation.from_matrix(a.T @ b).as_rotvec() * k).as_matrix()
    now = between_(between_(ways, before, goes), between_(before, turned, goes), goes)
    far = 6.5 + 1.25 * goes
    first, last = (np.asarray(at_brim(q, much)[0]) for q, much in (((on, ways), 6.5), ((off, turned), 7.75)))
    here = (1 - goes) ** 2 * first + 2 * goes * (1 - goes) * vec(-5.4, -6.4, 14.6) + goes ** 2 * last
    hat = here + now[:, 0] * far - now[:, 2] * .2, now
    at = at_brim(hat, far)
    rises = soft(min(t / .26, 1))
    if rises < 1:
        here = tuple(np.asarray(q, float) for q in taper.on_hip(REST))
        arc = vec(-2.4, -1.4, 0) * 4 * rises * (1 - rises)
        # A hand turns over and is never for one moment without a way
        held = lambda grip, out: np.column_stack([unit(grip), unit(out - unit(grip) * (out @ unit(grip))), np.cross(unit(grip), unit(out - unit(grip) * (out @ unit(grip))))])
        now = between_(held(*here[1:3]), held(*at[1:3]), rises)
        at = here[0] * (1 - rises) + np.asarray(at[0]) * rises + arc, now[:, 0], now[:, 1], here[3] * (1 - rises) + np.asarray(at[3], float) * rises
    return dict(p, right=at, hat_off=hat, wind=(0, -.5 * goes, .2), wick=(0, 0, -1.0 * goes))


def pours(there):
    """As long as somebody wants it: she breathes, looks, and what comes out of the bottle gets a little more and a little less."""
    def at_time(t):
        b, late, p = math.sin(two * t), math.sin(two * t - .9), POURING[there]
        at, grip, *rest = p['left']
        return dict(p, above=(p['above'][0], p['above'][1] + 1.2 * b, p['above'][2]), head=(p['head'][0] + 2 * late, p['head'][1] + 1.5 * b, p['head'][2]),
                    left=(tuple(np.add(at, (.10 * late, .05 * b, .12 * b))), (grip[0], grip[1], grip[2] - .07 * late), *rest), wind=(.1 * b, -.5, .2), wick=(0, 0, -1))
    return at_time


def stays(there):
    """Down there with the bottle upright, before it and between two times."""
    def at_time(t):
        b, p = math.sin(two * t), DOWN_THERE[there]
        return dict(p, above=(p['above'][0], p['above'][1] + 1.0 * b, p['above'][2]), head=(p['head'][0], p['head'][1] + 1.2 * math.sin(two * t - .9), p['head'][2]), wind=(.1 * b, -.5, .2))
    return at_time


def begins_to_pour(t):
    return mix(BESIDE, POURING[1], soft(t))


# She sits with Gran's jar: on her heels, her back upright, her hands in her lap, her hat on. First she looks down at it, and then far ahead, and so she stays for as long as it takes.
LAP = dict(right=((-1.0, -3.3, 5.3), (.75, -.62, -.10), (-.10, -.25, -1), (-1, .4, -.1)), left=((1.0, -3.5, 5.9), (-.78, -.60, -.05), (.05, -.25, -1), (1, .4, -.1)))
ON_HEELS = dict(REST, fingers={-1: .45, 1: .45}, shrug={-1: (-4, 2), 1: (-4, 2)}, loose=dict(right=0, left=0), hips=(0, 1.5, -5.1), below=(0, -2, 0), above=(0, 3, 0), head=(0, 6, 0), feet=((1.35, 1.45, 2.5), (-1.35, 1.45, 2.5)),
                toes=((-.10, 1, -.05), (.10, 1, -.05)), tops=((0, 0, -1), (0, 0, -1)), knees=((.22, -1, -.10), (-.22, -1, -.10)), knife='hip', wind=(0, .2, .1), wick=(0, 0, 0), **LAP)
AT_THE_JAR = dict(ON_HEELS, above=(0, 8, 0), head=(0, 14, 2))
FAR_AHEAD = dict(ON_HEELS, head=(0, -10, 0))
ON_ONE_KNEE = dict(REST, fingers={-1: .4, 1: .4}, hips=(.3, .6, -2.9), below=(0, 8, 0), above=(0, 12, 0), head=(0, -8, 2), feet=((2.2, -2.2, 0), (-1.5, 3.6, .7)), toes=((.15, -1, 0), (-.08, -.75, -.6)), tops=((0, 0, 1), (0, -.6, .75)), knees=((.30, -1, .15), (-.25, -1, -.15)), knife='hip',
                   right=((-3.0, -3.2, 6.6), (.45, -.85, -.25), (-.2, -.2, -1), (-1, .5, 0)), left=((2.9, -4.0, 7.2), (-.45, -.85, -.25), (.2, -.2, -1), (1, .5, 0)))
# Both knees are on the ground, and her toes are still bent
ON_TOES = dict(ON_ONE_KNEE, hips=(.05, 1.0, -4.2), below=(0, 4, 0), above=(0, 9, 0), head=(0, 4, 2), feet=((1.5, 2.55, 1.3), (-1.5, 2.55, 1.3)), toes=((.05, -.55, -.85), (-.05, -.55, -.85)), tops=((0, -.85, .55), (0, -.85, .55)), knees=((.25, -1, -.2), (-.25, -1, -.2)),
               right=((-1.9, -3.2, 5.9), (.60, -.74, -.18), (-.15, -.22, -1), (-1, .45, 0)), left=((1.9, -3.7, 6.5), (-.62, -.72, -.15), (.12, -.22, -1), (1, .45, 0)))
UNTUCKS = mix(ON_TOES, AT_THE_JAR, .5)  # her toes go out behind her, and her knees stay where they are
UNTUCKS = dict(UNTUCKS, feet=tuple((x, y + .45, z) for x, y, z in UNTUCKS['feet']))
SITS_DOWN = 1.4  # seconds. Whether she then looks at a jar or ahead, the game says (HeroMoment::aside and nods).
sits_first = keys(((0, dict(REST, tops=((0, 0, 1), (0, 0, 1)))), (.28, ON_ONE_KNEE), (.50, ON_TOES), (.64, UNTUCKS), (.80, dict(FAR_AHEAD, hips=(0, 1.5, -5.25), above=(0, 6, 0), head=(0, -6, 0))), (1, FAR_AHEAD)))


def sits(t):
    """She breathes, six times in a round, and once in it her head moves a little, as one does who looks at something far away."""
    b, late = math.sin(two * t * 6), math.sin(two * t * 6 - .9)
    far = bump(t, .30, .80)
    p = dict(FAR_AHEAD, hips=(0, 1.5, -5.1 + .03 * b), above=(0, 3 - 1.6 * b, 0), head=(5 * far, -10 + 1.2 * late, 1.5 * far), shrug={-1: (-4 + 2.2 * b, 2), 1: (-4 + 2.2 * b, 2)}, wind=(.15 * late, .2 + .1 * b, .1))
    for name, lift in (('right', .05), ('left', .07)):
        (x, y, z), *rest = LAP[name]
        p[name] = (x, y, z + lift * b), *rest
    return p


# She sits on the bench beside Gran, and both look the same way. Her feet stand on the ground, one of them further out, and her back is slack. The gloved hand lies on her thigh. The bare one lies on the wood
# between them. (Three photos of two people on a bench say how: the legs stay as they are, and only a head turns to the other one.) The seat is 5.2 high.
SEAT = 5.2
ON_BENCH = dict(REST, fingers={-1: .40, 1: .12}, shrug={-1: (-5, 6), 1: (3, 0)}, loose=dict(right=0, left=0), hips=(.15, .9, -2.35), below=(0, -9, 0), above=(3, 19, 2), head=(-2, -14, 0), feet=((1.7, -4.3, 0), (-1.9, -3.0, 0)), toes=((.18, -1, 0), (-.34, -1, 0)),
                knees=((.16, -1, .5), (-.28, -1, .5)), knife='hip', wind=(0, .2, .1), wick=(0, 0, 0), right=palm(-1, (-2.0, -2.7, 7.5), (.10, .10, -1), (.30, -1, -.15), (-1, .6, .1)), left=palm(1, (5.9, -.5, SEAT + .55), (0, 0, -1), (.35, -1, 0), (.9, .7, .3)))


# Down she goes from where she stands, close before it: her hand looks for the wood, her weight falls the last bit, and then she settles
BEFORE_IT = dict(ON_BENCH, hips=(.1, -3.4, 0), below=(0, -2, 0), above=(2, 8, 0), head=(0, -20, 0), right=REST['right'], left=REST['left'], wind=(0, 0, 0))
LOWERS = dict(ON_BENCH, hips=(.2, -1.0, -1.35), below=(0, -14, 2), above=(8, 38, 8), head=(14, -18, 0), left=palm(1, (5.6, -.9, SEAT + 1.6), (0, -.1, -1), (.35, -1, 0), (.9, .8, .4)), wind=(0, -.5, .2))
LANDS = dict(ON_BENCH, hips=(.15, .95, -2.6), above=(3, 30, 2), head=(-2, -8, 0), wind=(0, .6, .3))
sits_on_bench = keys(((0, BEFORE_IT), (.42, LOWERS), (.68, LANDS), (1, ON_BENCH)))


def on_bench(t):
    """She breathes, slowly, and now and then her foot moves."""
    b, late, taps = math.sin(two * t * 4), math.sin(two * t * 4 - .9), bump(t, .55, .60) + .7 * bump(t, .61, .66)
    p = dict(ON_BENCH, above=(3, 19 - 1.5 * b, 2), head=(-2, -14 + 1.3 * late, 0), shrug={-1: (-5 + 2.0 * b, 6), 1: (3 + 1.4 * b, 0)}, wind=(.12 * late, .2 + .1 * b, .1))
    (x, y, z), toes = ON_BENCH['feet'][1], ON_BENCH['toes']
    p['toes'] = toes[0], (toes[1][0], toes[1][1], .30 * taps)
    return p


def hurt_after(t):
    p = keys(((0, hurt(0)), (.24, LANDS, fast_in), (.36, dict(LANDS, hips=(.4, 1.3, -4.7), above=(-16, 47, 6), wind=(0, .3, -.6))), (.62, dict(LANDS, hips=(.3, .9, -4.1), above=(-12, 36, 5))), (1, REST)))(t)
    k = (t - .36) / .34  # her head goes from side to side
    if 0 < k < 1:
        p['head'] = (p['head'][0] + 26 * math.sin(two * 1.5 * k) * (1 - .5 * k), *p['head'][1:])
    return p


# The last blow. For almost a second nothing else moves, and she understands: thrown back, then bent over the place where it hit, a hand on it, trembling.
CLUTCHES = dict(REST, fingers={-1: .45, 1: .1}, shrug={-1: (8, 18), 1: (6, 12)}, loose=dict(right=.3, left=1.0), hips=(-.3, .5, -2.3), below=(3, 12, -4), above=(8, 22, -7), head=(-8, -44, -9), feet=((2.2, -2.2, 0), (-2.0, 1.3, 0)), toes=((.3, -1, 0), (.05, -1, 0)), knees=((.05, -1, 0), (.15, -1, 0)),
                right=('worn', (-.7, -3.2, 17.6), (-.3, 0, .9), (.9, -.1, .4), (-1, .3, -.7)), left=((6.0, -2.4, 9.4), (.3, -.7, .5), (.8, .4, .2), (.9, .8, -.4)), knife='hip', wind=(0, .4, .3), wick=(0, .8, .4))


def doomed(t):
    p = keys(((0, STRUCK), (.05, STRUCK), (.13, FLUNG, fast_out), (.24, FLUNG), (.46, CLUTCHES), (1, dict(CLUTCHES, hips=(-.5, .7, -2.9), above=(8, 26, -9)))))(t)
    shakes = math.sin(two * 7.5 * t) * soft(min(max((t - .4) / .2, 0), 1))
    x, y, z = p['hips']
    return dict(p, hips=(x + .13 * shakes, y, z), above=(p['above'][0], p['above'][1], p['above'][2] + .8 * shakes))


# Then the world turns round her, or she in it. Nothing holds her up but habit, and her head falls back.
def swoon(t):
    a, b = math.sin(two * t), math.cos(two * t)
    return dict(REST, hips=(.8 * a, .3 * b, -1.6), below=(4 * a, 6, -7 * a), above=(6 * a, -12 + 4 * b, 9 * a), head=(6 * b, -14 + 5 * a, 13 * b), feet=((1.9, -1.2, 0), (-1.8, 1.1, 0)), toes=((-.1, -1, 0), (.1, -1, 0)), knees=((-.25, -1, 0), (.25, -1, 0)),
                right=((-5.8 + .7 * a, 1.0 - .6 * b, 6.6), (-.2, -.4, -.9), (-.6, .3, -.3), (-.6, 1, .1)), left=((5.8 + .7 * a, 1.2 + .6 * b, 6.6), (.2, -.4, -.9), (.6, .3, -.3), (.6, 1, .1)), knife='hip', shrug={-1: (-7 + 3 * a, 6), 1: (-7 - 3 * a, 6)}, loose=dict(right=1.0, left=1.0), wind=(-1.4 * b, .9, .8), wick=(-2 * b, 1, 1))


# She goes down on her knees, stays there for a moment, and falls back, the hat under her head like a plate, so that one sees her face
TURNED = -75  # across the picture, her face to us
SITS = dict(REST, fingers={-1: .3, 1: .3}, shrug={-1: (8, -6), 1: (8, -6)}, loose=dict(right=1.0, left=1.0), turned=TURNED * .45, hips=(0, 1.6, -6.4), below=(4, -16, 2), above=(8, -10, 6), head=(-8, 16, -10), feet=((2.6, -5.4, .9), (-2.4, -4.6, .8)), toes=((.5, -.5, .8), (-.5, -.5, .8)), knees=((.4, -.8, .8), (-.4, -.8, .8)),
            right=((-4.8, 2.4, 3.6), (.1, -.9, -.2), (-.5, .5, -.6), (-1, .6, .2)), left=((4.8, 2.6, 3.4), (-.1, -.9, -.2), (.5, .5, -.6), (1, .6, .2)), knife='hip', wind=(0, -1.0, .8), wick=(0, .5, .5))
LIES = dict(REST, fingers={-1: .28, 1: .25}, shrug={-1: (6, -8), 1: (6, -8)}, loose=dict(right=1.0, left=1.0), hips=(0, -1.8, -7.1), below=(6, -74, 2), above=(8, -70, 4), turned=TURNED, head=(-16, 14, 10), feet=((2.6, -10.2, 1.8), (-1.9, -9.2, 2.9)), toes=((.8, -.3, .9), (-.7, -.3, .9)), knees=((.5, -.4, 1), (-.4, -.3, 1)),
            right=((-6.6, 3.2, 3.5), (-.2, .9, .1), (-.9, .1, -.1), (-1, .1, .3)), left=((6.0, 6.0, 1.7), (.4, .9, 0), (.6, -.2, -.3), (1, .2, .4)), knife='hip', wind=(0, .2, .1), wick=(0, .4, 0))
KNEELS = dict(REST, fingers={-1: .35, 1: .35}, shrug={-1: (-6, 8), 1: (-6, 8)}, loose=dict(right=1.0, left=1.0), turned=TURNED * .2, hips=(0, .6, -5.1), below=(0, 0, 0), above=(4, -4, 3), head=(-6, -34, -9), feet=((2.0, 4.0, .9), (-2.0, 4.2, .9)), toes=((.1, -.2, -1), (-.1, -.2, -1)), knees=((.35, -1, -.5), (-.35, -1, -.5)),
              right=((-5.0, -1.4, 4.0), (.0, -.6, -.8), (-.7, .2, -.2), (-.8, .9, .1)), left=((5.0, -1.2, 4.0), (0, -.6, -.8), (.7, .2, -.2), (.8, .9, .1)), knife='hip', wind=(0, .4, 2.0), wick=(0, .6, 2.6))
BOUNCES = dict(LIES, shrug={-1: (8, -4), 1: (8, -4)}, loose=dict(right=1.0, left=1.0), hips=(0, -1.6, -6.2), above=(8, -64, 4), head=(-12, 4, 6), right=((-6.4, 2.8, 4.7), (-.2, .9, .1), (-.9, .1, -.1), (-1, .1, .3)), left=((5.8, 5.2, 3.6), (.4, .9, 0), (.6, -.2, -.3), (1, .2, .4)), feet=((2.6, -10.0, 2.0), (-1.9, -9.0, 3.6)))
TIPS = dict(mix(KNEELS, SITS, .45), hips=(0, 1.0, -4.6), feet=((3.5, .4, .6), (-3.4, .6, .6)), toes=((.6, -.8, -.1), (-.6, -.8, -.1)), knees=((.8, -1, .5), (-.8, -1, .5)))  # the feet come out from under her at her sides
REACHES = dict(LIES, fingers={-1: 0, 1: .3}, shrug={-1: (8, 16), 1: (6, -8)}, loose=dict(right=1.0, left=1.0), right=((-3.4, -3.6, 6.4), (.1, -.6, .8), (-.8, .1, .3), (-1, .1, .3)), head=(-10, 4, 6))  # once more, and then the hand falls
# The game has three pictures for it, and the last one stays from two thirds on: from there the time goes on by itself (kSettles, forty steps).
falls = keys(((0, dict(swoon(0), turned=0)), (.26, mix(swoon(0), KNEELS, .5), straight), (.56, KNEELS, fast_in), (.74, dict(KNEELS, hips=(0, .9, -5.3), above=(8, -12, 8), head=(-10, -30, -14))), (.775, TIPS), (.81, SITS), (.845, LIES, fast_in), (.875, BOUNCES, fast_out), (.905, LIES, fast_in),
             (.945, REACHES), (.965, REACHES), (1, LIES, fast_in)))


def dead(t):
    """She falls on her coat and her hat, not into the floor: both have to lie under her."""
    p, under = falls(t), 1.0 * leaves(t, .72, .77, 2, 3)
    x, y, z = p['hips']
    return dict(p, hips=(x, y, z + under), head=(p['head'][0], p['head'][1] + 5 * leaves(t, .84, .87, 2, 3), p['head'][2]))



def fall(t):
    """Down a hole: she flails and gets smaller."""
    a, b = math.sin(two * 3 * t), math.cos(two * 3 * t)
    return dict(REST, hips=(0, 0, .8), below=(0, 14, 5 * a), above=(8 * b, 22, -6 * a), head=(0, -30, 6 * b), feet=((2.4 + .5 * a, 2.2 - 2 * b, 2.6 + a), (-2.4 - .5 * b, 1.2 + 2 * b, 2.4 - a)), toes=((.4, -.6, -.7), (-.4, -.6, -.7)), knees=((.7, -1, .2), (-.7, -1, .2)),
                right=((-6.0, -2.6 + 1.4 * a, 15.4 + 1.6 * b), (-.5, -.3, .8), (-.8, .3, .3), (-.9, .8, -.4)), left=((6.0, -2.6 - 1.4 * a, 15.4 - 1.6 * b), (.5, -.3, .8), (.8, .3, .3), (.9, .8, -.4)), knife='hip', fingers={-1: -.3, 1: -.3}, shrug={-1: (12, 4 * a), 1: (12, -4 * a)}, loose=dict(right=1.0, left=1.0),
                wind=(0, 1.0, 5.5), wick=(0, 1, 7), turned=200 * t, small=max(1 - .94 * t ** 1.2, .04))


def shock(t):
    """Two pictures that change places as quickly as the game's."""
    s = 1 if int(t * 4) % 2 else -1
    return dict(REST, hips=(.25 * s, 0, .3), below=(6 * s, -4, 3 * s), above=(-9 * s, -7, -5 * s), head=(8 * s, -24, 6 * s), feet=((2.7, .3, .5), (-2.7, -.3, .5)), toes=((.7, -1, 0), (-.7, -1, 0)), knees=((.8, -.8, 0), (-.8, -.8, 0)),
                right=((-6.6, -1.0, 14.8 + .7 * s), (-.6, -.3, .7), (-.7, .3, .5), (-.6, .9, -.6)), left=((6.6, -1.0, 14.8 - .7 * s), (.6, -.3, .7), (.7, .3, .5), (.6, .9, -.6)), knife='hip', fingers={-1: -.3, 1: -.3}, shrug={-1: (16, 6), 1: (16, 6)}, loose=dict(right=1.0, left=1.0), wind=(2.2 * s, 1.5, 4.5), wick=(3 * s, 1, 7),
                coat={1: (2.5, 0, 2), -1: (-2.5, 0, 2)})


# What she has found, up in front of her so that the hat does not hide it, and she looks at it
# What she has found the game shows 6 to her side and 19 up in the picture. Before her a hand would be seen low, however high it is: it goes up beside the brim
def find(t, both_hands=False):
    b = math.sin(two * t)
    p = dict(REST, hips=(0, .4, -.4 + .05 * b), below=(0, -4, 0), above=(4, -7, 0), head=(0, -34 + b, 3), feet=((1.7, -.9, 0), (-1.7, .7, 0)), toes=((.3, -1, 0), (-.35, -1, 0)), knees=((.2, -1, 0), (-.3, -1, 0)),
             right=((-7.4, -1.6, 17.0 + .1 * b), (.85, -.3, .35), (-.35, -.1, .93), (-1, .3, -.6)), left='grip', knife='hip', fingers={-1: .22}, wind=(0, .4, .1), shrug={-1: (9 + b, 4), 1: (-4, -4)}, loose=dict(right=0.0, left=0.0))
    if both_hands:
        p.update(fingers={-1: .22, 1: .22}, above=(0, -8, 0), shrug={-1: (9 + b, 4), 1: (9 + b, 4)}, left=((7.4, -1.6, 17.0 + .1 * b), (-.85, -.3, .35), (.35, -.1, .93), (1, .3, -.6)))
    return p


# A spring in the knees when it goes up, and her heels leave the floor. The hand is where the game has the thing, from the first step on.
def find_first(t, both_hands=False):
    p, up = find(0, both_hands), math.sin(math.pi * min(max((t - .34) / .40, 0), 1))
    low = math.sin(math.pi * min(t / .34, 1)) + .5 * math.sin(math.pi * min(max((t - .74) / .26, 0), 1))
    x, y, z = p['hips']
    return dict(p, hips=(x, y, z - 2.0 * low + 1.1 * up), above=(p['above'][0], p['above'][1] + 12 * low - 5 * up, 0), head=(0, p['head'][1] - 8 * low + 5 * up, 3), feet=tuple((a, b, .9 * up) for a, b, _ in p['feet']),
                toes=tuple((a, b, -.75 * up) for a, b, _ in p['toes']), wind=(0, .4, 1.8 * low - 1.2 * up), wick=(0, .5, 2.4 * low - 1.5 * up))


# She stops: the heel goes in, and all that is loose goes on
HALTS = dict(REST, fingers={-1: .05}, shrug={-1: (4, 8), 1: (0, 0)}, hips=(0, .7, -1.3), below=(4, -7, 0), above=(-4, -9, 0), head=(2, -12, 0), feet=((1.4, -3.9, .5), (-1.7, 1.6, 0)), toes=((.1, -.85, .5), (-.3, -1, 0)), knees=((.2, -1, 0), (-.2, -1, 0)),
             right=((-5.8, -3.6, 9.2), (-.1, -.8, .3), (-.6, .1, -.7), (-1, .7, -.2)), left='grip', wind=(0, -2.6, 1.0), wick=(0, -5, 2))
walk_after = keys(((0, HALTS), (.35, dict(HALTS, wind=(0, -3.2, .8))), (.7, mix(HALTS, REST, .7)), (1, REST)))


# Stairs: she looks where she steps
def stairs(t):
    p = run(t, .55)
    return dict(p, hips=(p['hips'][0], .1, -.7 - .3 * math.cos(two * 2 * (t - .16))), below=(p['below'][0] * .6, 7, 0), above=(p['above'][0] * .5, 9, 0), head=(0, -8, 0), wind=(0, 1.0, .5), wick=(0, 1.5, .5))


steps = lambda rounds: lambda t: stairs(t * rounds % 1)


# Small habits for when nobody gives her anything to do: hero_motion.cpp plays one now and then, and whatever happens breaks it off. Each of them is hers and nobody else's. `faces`: from which moment on her
# right eye, her left one and her mouth show what (hero_face.h), as the game has her.

# Her light hangs behind her hat, so she has never seen it. She turns after it like a dog after its tail, one way, the other way, quickly once more, and gives up.
def looks_behind(s, much=1.0):
    return dict(REST, hips=(-.6 + .5 * s, .1, -.8), below=(14 + 18 * s * much, 0, -6), above=(50 * s * much, 2, 5 * s), head=(47 * s * much, -12, -9 * s), right=('worn', (-5.0, -.9 + .8 * s, 14.9), (.10, -1, -.10), (-.35, .02, -1), (-1, .9, -.1)),
                shrug={-1: (3, 6 * s), 1: (0, -4 * s)}, loose=dict(right=1.0, left=0.0), wind=(-2.2 * s * much, .6, .5))


NOTICES = dict(REST, hips=(-.9, .1, -.5), above=(-10, -9, 10), head=(4, -22, 12), shrug={-1: (4, 0), 1: (4, 0)})
GIVES_UP = dict(REST, hips=(-.6, .1, -.6), below=(8, -2, -8), above=(-4, -8, 6), head=(-6, -16, 15), shrug={-1: (17, 4), 1: (17, 4)}, right=((-6.6, -2.4, 9.6), (.3, -.8, .4), (-.9, -.2, .1), (-.8, 1, -.5)), fingers={-1: -.2}, loose=dict(right=.4, left=0.0))
seeks_light = keys(((0, REST), (.09, NOTICES), (.13, NOTICES), (.25, looks_behind(-1)), (.29, looks_behind(-1, 1.10)), (.37, looks_behind(-1, .92)), (.49, looks_behind(1)), (.53, looks_behind(1, 1.10)), (.60, looks_behind(1, .92)),
                    (.69, looks_behind(-1, 1.12)), (.78, looks_behind(1, 1.0)), (.86, GIVES_UP), (.92, GIVES_UP), (1, REST)))


def after_light(t):
    p, before = seeks_light(t), seeks_light(max(t - .02, 0))
    whole = lambda q: q['above'][0] + q['head'][0]
    quick = whole(p) - whole(before)  # what hangs on the hat comes after it
    x, y, z = p['hips']
    return dict(p, hips=(x, y, z - .035 * abs(quick)), wick=(-.16 * quick, .05 * abs(quick), .06 * abs(quick)))


# She holds her blade up beside her face, one eye shut, and looks along it, as who grinds knives does, and turns it so that the light runs over it.
def upright(turned, high=0.0, near=0.0):
    a = math.radians(turned)
    return dict(REST, hips=(-.9, .1, -.75), below=(6, -2, -12), above=(-9, -5, 10), head=(-3 - near * .6, -15 + near / 2, 9 + near), shrug={-1: (4, 12), 1: (0, -4)}, right=((-4.3, -5.3, 12.6 + high), (-.16, -.24, .96), (math.sin(a), -math.cos(a), 0), (-1, .5, -.6)),
                left='grip', knife='hand', fingers={-1: 1}, wind=(.4, .8, .3))


HALF_OUT = at_home(SEEKS, 6.4, *LAID)
tries_edge = keys(((0, numbers(REST)), (.09, dict(IN, knife='hip')), (.091, IN), (.13, IN), (.20, HALF_OUT, fast_out), (.29, numbers(upright(20))), (.35, numbers(upright(26, .1, 4))), (.44, numbers(upright(-42, .3, 8))), (.54, numbers(upright(66, .5, 10))), (.62, numbers(upright(30, .4, 4))),
                   (.68, numbers(upright(24, .1))), (.79, HALF_OUT), (.87, IN, fast_in), (.91, IN), (.911, dict(IN, knife='hip')), (1, CALM)))

# A yawn from her heels to her finger tips, then all of it drops, and she shakes her head awake
GATHERS = dict(REST, hips=(-.2, .3, -1.7), below=(4, 9, -3), above=(-2, 17, 3), head=(2, -6, 0), shrug={-1: (8, 16), 1: (8, 16)}, fingers={-1: .8, 1: .8}, loose=dict(right=0.0, left=0.0), right=((-3.0, -4.8, 12.6), (.2, -.3, .9), (.7, -.7, .1), (-1, .5, -.8)), left=((3.0, -4.8, 12.6), (-.2, -.3, .9), (-.7, -.7, .1), (1, .5, -.8)))
REACHES_UP = dict(REST, hips=(.2, -.8, .55), below=(0, -7, 2), above=(3, -20, -3), head=(-3, -5, 6), feet=((1.9, -.9, 1.1), (-1.9, .7, 1.1)), toes=((.3, -1, -.75), (-.3, -1, -.75)), knees=((.2, -1, 0), (-.2, -1, 0)), shrug={-1: (17, -4), 1: (17, -4)}, fingers={-1: -.2, 1: .9}, loose=dict(right=0.0, left=0.0),
                  right=((-6.7, .2, 18.0), (.3, -.7, .5), (-.5, .1, .85), (-1, .4, -.5)), left=((6.5, .5, 17.4), (-.3, -.7, .5), (.5, .1, .85), (1, .4, -.5)), wind=(0, -.8, .4), wick=(0, -.8, .4))
DROPS = dict(REST, hips=(-.2, .3, -2.1), below=(4, 13, -4), above=(-4, 27, 5), head=(2, -14, -5), shrug={-1: (-9, 14), 1: (-9, 14)}, fingers={-1: .1, 1: .1}, loose=dict(right=1.0, left=1.0), right=((-4.7, -3.4, 6.2), (.2, -1, 0), (-.1, 0, -1), (-1, .8, .1)), left=((4.7, -3.4, 6.2), (-.2, -1, 0), (.1, 0, -1), (1, .8, .1)),
             wind=(0, 1.6, .8), wick=(0, 1.6, 1.2))
yawns_so = keys(((0, REST), (.13, GATHERS), (.28, REACHES_UP, soft), (.40, dict(REACHES_UP, hips=(-.1, -1.0, .7), above=(-3, -24, 3), head=(3, -7, -4))), (.55, REACHES_UP), (.655, DROPS, fast_in), (.75, dict(DROPS, hips=(-.3, .3, -1.7), above=(-5, 21, 5))), (1, REST)))


def yawns(t):
    p, k = yawns_so(t), min(max((t - .70) / .22, 0), 1)
    shakes = 24 * math.sin(two * 2 * k) * (1 - .45 * k) * (0 < k < 1)
    trembles = .10 * math.sin(two * 26 * t) * leaves(t, .28, .33, .52, .56)
    x, y, z = p['hips']
    return dict(p, hips=(x + trembles, y, z), head=(p['head'][0] + shakes, *p['head'][1:]), wick=(p.get('wick', (0, 0, 0))[0] - .09 * shakes, *p.get('wick', (0, 0, 0))[1:]))


# Well? A fist on her hip, all her weight on one leg, and the toes of the other boot say what she thinks of waiting.
WAITS = dict(CARES, hips=(1.7, .3, -1.0), below=(-16, -5, 18), above=(-4, -11, -15), head=(8, -15, 14), feet=((1.9, .7, 0), (-3.5, -4.1, 0)), toes=((.62, -1, 0), (-.55, -1, 0)), knees=((.35, -1, 0), (-.25, -1, .1)), shrug={-1: (8, -12), 1: (0, 0)}, fingers={-1: .72}, loose=dict(right=0.0, left=0.0),
             right=palm(-1, (-3.3, -.7, 10.6), (1, .2, .1), (.45, -.8, -.4), (-1, .25, .25)))
SIGHS = dict(WAITS, hips=(1.2, .1, -.5), above=(2, -15, -10), head=(-10, -10, -10), shrug={-1: (13, -4), 1: (11, -2)})
SINKS = dict(REST, hips=(-.6, .1, -1.1), above=(-8, 1, 9), head=(6, -9, -6), shrug={-1: (-8, 6), 1: (-7, 4)})
waits_so = keys(((0, REST), (.13, WAITS), (.42, dict(WAITS, above=(4, -7, -12), head=(-20, -13, 6))), (.52, dict(WAITS, above=(4, -7, -12), head=(-22, -13, 6))), (.62, WAITS), (.76, WAITS), (.84, SIGHS), (.92, SINKS), (1, REST)))


def waits(t):
    p, k = waits_so(t), min(max((t - .20) / .54, 0), .9999) * 7
    part = k % 1 if .20 < t < .74 and int(k) != 3 else 0  # after the third one she gives him a last chance
    up = soft(min(part / .5, 1)) if part < .62 else max(1 - (part - .62) / .2, 0)
    left, (x, y, z) = p['toes']
    return dict(p, toes=(left, (x, y, z + 1.05 * up)), head=(p['head'][0], p['head'][1] - 3.0 * up, p['head'][2]), wick=(0, .6 * up, .5 * up))


# Somebody is near who means her harm: low, sideways, her hand already on the grip and the blade a thumb's width out. Her blow begins from there.
def wary(t):
    a, b = math.sin(two * t), math.sin(two * 2 * t)
    p = dict(REST, hips=(.5 + .45 * a, -.2, -2.0 + .12 * b), below=(27, 9, 2 + 1.5 * a), above=(47, 17, -5 + 1.5 * a), head=(-43, -29, 3 - 1.5 * a), feet=((2.6, 2.9, 0), (-1.8, -3.5, 0)), toes=((.75, -.8, 0), (-.12, -1, 0)), knees=((.6, -.8, 0), (-.15, -1, .1)),
             shrug={-1: (3 + 1.5 * b, 14), 1: (0, -6)}, wind=(-.8, 1.2 + .3 * b, .4), wick=(-.5 * a, .8, .3))
    return at_home(p, .55, (.40, .82, -.41), (-.82, .40, 0), (-.8, -.5, .3))


# Hardly a heart left: bent, a hand on each knee, and her breath goes hard. She still looks up.
def weary(t):
    b, late = math.sin(two * t * 2), math.sin(two * t * 2 - 1.0)
    return dict(REST, hips=(-.5 + .15 * math.sin(two * t), .9, -2.1 + .16 * b), below=(5, 17, -4), above=(-4, 31 - 4.5 * b, 5), head=(2, -37 + 4.0 * late, -5), feet=((2.5, -1.5, 0), (-2.4, .5, 0)), toes=((.5, -1, 0), (-.5, -1, 0)), knees=((.5, -1, 0), (-.5, -1, 0)),
                shrug={-1: (7 + 6 * b, 8), 1: (7 + 6 * b, 8)}, loose=dict(right=0.0, left=0.0), fingers={-1: .35, 1: .35}, right=palm(-1, (-3.0, -4.0, 6.0), (.2, .5, -1), (.5, -.7, -.5), (-1, .4, .1)), left=palm(1, (3.0, -5.2, 6.0), (-.2, .5, -1), (-.5, -.7, -.5), (1, .4, .1)), wind=(0, .9 + .3 * late, .4), wick=(0, .8 + .4 * late, .5))


# How the arm with her shield is held: the game takes only that arm from these two. Ahead of her, and to her side while the blade is out
# The back of her hand looks where the shield does, so her fist stays behind it.
GUARD = dict(REST, fingers={1: .95}, left=('worn', (1.5, -4.3, 17.0), (-.43, .57, .70), (-.80, -.60, 0), (1, .6, -.5)))
GUARD_SIDE = dict(REST, fingers={1: .95}, left=('worn', (4.4, -2.6, 17.2), (-.69, .14, .71), (-.20, -.98, 0), (1, .9, -.3)))

# ahead: pixels in a second that she goes in it. look: how far she may turn her face to who plays (0 to 1; the hat would hide it from the side).
# The dodge: a roll over one shoulder. It goes by its phase, 0 when she leaves the ground and 1 when she walks again (`Hero::roll_phase`), so seconds and pixels stay with the rules. Until TOUCHES she is
# over and nothing hurts her; there her feet are down again, and from there on she already walks, only low.
# She goes over the shoulder on her knife's side and comes down on the other hip: so the knife never lies below her. It trails level behind her, and she turns beside it like a wheel beside its shaft.
# The hand that works holds the hat by its brim. If it still has the knife from a blow, it holds that out on its side in the same way, the other hand takes the hat, and the knife goes home while she is low.
TOUCHES, OVER, AFTER = .5, 54.0, 18.0  # and so many pixels she goes before and after that
# Phase, how far over, how far on one side (her knife's shoulder lower, then the other hip), and where the middle of her back is: behind, and high
OVERS = ((-.07, 8, 0, -.4, 11.0), (0, 24, 2, -1.4, 10.0), (.07, 52, 8, -2.6, 8.8), (.14, 84, 18, -2.6, 7.0), (.20, 118, 30, -1.6, 5.8), (.27, 166, 34, -.4, 5.1), (.34, 216, 12, .2, 4.5), (.41, 264, -14, .5, 4.4), (.47, 308, -14, .7, 5.1), (.52, 334, -8, .6, 6.2),
         (.60, 352, -3, .2, 7.4), (.70, 360, 0, 0, 8.6), (.85, 360, 0, 0, 9), (1, 360, 0, 0, 9), (1.1, 360, 0, 0, 9))
# Phase, and how much higher all of that is, so that neither the brim nor a hand goes into the ground. She keeps the brim wide and flies over it.
LIFTS = ((-.07, 0), (0, 0), (.06, .4), (.11, 1.6), (.16, 3.8), (.21, 6.1), (.26, 6.4), (.31, 5.0), (.36, 3.0), (.42, 2.6), (.48, 1.8), (.54, .6), (1, 0), (1.1, 0))
# Phase, how far hips, chest and head are bent, and how small her legs are: 0 stretched, 1 her knees at her chest
CURLS = ((-.07, 8, 16, -24, .2), (0, 6, 14, -30, .15), (.07, 0, 2, -30, 0), (.14, 2, 8, -8, .05), (.20, 12, 46, 26, .35), (.27, 20, 74, 34, .8), (.34, 22, 80, 32, 1), (.41, 22, 74, 22, 1), (.47, 30, 72, -20, .9), (.53, 40, 78, -66, .8), (.62, 44, 80, -88, .5), (.70, 42, 78, -88, .3),
         (.86, 24, 44, -60, .1), (1, 13, 21, -37, 0), (1.1, 13, 21, -37, 0))
LOW, LEANS, PULLED = (0, 2.4, -5.4), 22, 30  # where her hips are while she is low, and how far she leans on the hand that is on the ground: from behind, her hat hides all the rest


def ramp(t, start, end):
    return soft(min(max((t - start) / (end - start), 0), 1))


def dodge(t, drawn=False):
    fi, cant, y, z = path(OVERS, t, False)
    z += path(LIFTS, t, False)[0]
    bends, high, chin, small = path(CURLS, t, False)
    at = (TOUCHES * 28.8 + AFTER * (t - TOUCHES) / (1 - TOUCHES)) / 28.8  # of the walk
    walks = run(at)
    up = ramp(t, .70, 1)  # out of the crouch
    low = ramp(t, .42, .54) * (1 - up)
    p = dict(walks, below=(walks['below'][0] * up, bends, walks['below'][2] * up + LEANS * .4 * low), above=(-14 * (1 - up) + walks['above'][0] * up, high, walks['above'][2] * up + LEANS * low), head=(12 * (1 - up) + walks['head'][0] * up, chin, walks['head'][2] * up + LEANS * low),
             hips=tuple(a * up + b * (1 - up) for a, b in zip(walks['hips'], LOW)))
    stands = ramp(t, .54, .66)
    over = turn((0, 1, 0), cant) @ turn((1, 0, 0), fi) if stands < 1 else np.eye(3)
    free = {n: ((s * 5, 0, 8), (0, -1, 0), (0, 0, -1), (s, 1, 0)) for n, s in (('right', -1), ('left', 1))}
    w = Person(dict(p, tumble=(over, vec(0, 0, 0)), **free), taper.BUILD)
    middle = (w.places[0] + w.places[-1]) / 2
    there = (vec(0, y, z) - over @ middle) * (1 - stands)
    inside = lambda q: over.T @ (vec(*q) - there)  # from the ground to her own measures
    # Her legs: she pushes off, they fly after her, and the one she has tucked under comes down first
    feet, toes, knees = [], [], []
    for i, s in enumerate((1, -1)):
        tucked = vec(s * 1.5, -2.4 - .5 * s, 4.0 + .4 * s) + p['hips']
        long = vec(s * 1.1, 1.3 + .5 * s, 1.0) + p['hips']
        air = long + (tucked - long) * small
        way = unit(vec(s * .1, -.35 - .5 * small, -1 + .6 * small))
        push = 1 - ramp(t, .02, .08)
        down = ramp(t, .42 if s < 0 else .45, .50 if s < 0 else .53)
        onto = inside(walks['feet'][i])
        start = inside((s * 1.2, (-1.5 if s > 0 else 3.0) + OVER / TOUCHES * max(t, 0), 2.0 if s > 0 else 2.6))
        foot = air + (onto - air) * down + (start - air) * push
        feet.append(tuple(foot))
        toes.append(tuple(unit(way * (1 - down) * (1 - push) + over.T @ unit(vec(*walks['toes'][i])) * down + over.T @ vec(0, -.8, -.6) * push)))
        # A knee points to what is before its leg, wherever that leg goes, or it would turn round where both are one line
        goes = foot + vec(0, 0, 1.55) - (w.places[0] + w.frames[0] @ vec(s * taper.BUILD['joint'], .10, -.35))
        knees.append(tuple(unit(np.cross(goes, (1, 0, 0))) + vec(s * (.35 - .2 * up), 0, 0)))
    p['hat'] = PULLED * low
    p.update(tumble=(over, there), feet=tuple(feet), toes=tuple(toes), knees=tuple(knees))
    # The sheath
    trails = ramp(t, 0, .12) * (1 - ramp(t, .74, .98))
    _, hangs, back = taper.sheath_of(dict(p, **free))
    p['sheath'] = tuple(unit(hangs * (1 - trails) + over.T @ unit(vec(.42, .88, .16)) * trails)), tuple(unit(back * (1 - trails) + over.T @ vec(.1, -.15, -1) * trails))
    # The hand at her hat, and the other one: down before her, folded in below her, and back to her knife
    numbers_ = worn(taper, dict(walks, tumble=(np.eye(3), vec(0, 0, 0)), below=p['below'], above=p['above'], hips=p['hips']))
    grip = hero_pose(taper, dict(p, right=free['right'], left='grip'))['left']
    between_ = lambda a, b, k: [np.asarray(u, float) * (1 - k) + np.asarray(v, float) * k for u, v in zip(a, b)]
    if drawn:
        holds = ramp(t, 0, .09) * (1 - ramp(t, .60, .80))
        p['left'] = tuple(map(tuple, between_(grip, taper.on_rim(dict(p, **free), 1), holds)))
        p.update(draws(p, t, over, w))
        p['fingers'], p['loose'], p['shrug'] = {-1: .9, 1: .62}, dict(right=0, left=1 - holds), {-1: (4, 0), 1: (8 * holds, 6 * holds)}
    else:
        holds = ramp(t, -.02, .05) * (1 - ramp(t, .74, .97))
        p['right'] = tuple(map(tuple, between_(numbers_['right'], taper.on_rim(dict(p, **free), -1), holds)))
        fold = (vec(1.6, -4.4, 13.6), unit(vec(-1, -.2, .3)), unit(vec(-.6, -.3, -.8)), vec(1, -.3, -.4))
        floor = (inside((3.4, -8.6 + OVER / TOUCHES * (t - .10), 1.8)), over.T @ vec(-1, 0, 0), over.T @ unit(vec(0, -.8, -.5)), over.T @ vec(1, .1, .5))
        lean = (inside((9.4, -4.5 + AFTER / (1 - TOUCHES) * (t - .50), 1.2)), over.T @ vec(-1, -.2, 0), over.T @ unit(vec(0, -.8, -.5)), over.T @ vec(1, .3, .5))  # and it stays there while she goes on
        reaches, folds, lands, home = ramp(t, 0, .09), ramp(t, .15, .22), ramp(t, .40, .48), ramp(t, .62, .84)
        p['left'] = tuple(map(tuple, between_(between_(between_(between_(grip, floor, reaches), fold, folds), lean, lands), grip, home)))
        p['fingers'], p['loose'] = {-1: .62, 1: .3 + .3 * home}, dict(right=1 - holds, left=folds * (1 - lands))
        p['shrug'] = {-1: (8 * holds, 6 * holds), 1: (6 * folds * (1 - home), 14 * folds * (1 - home))}
    p['lays'] = low
    p['wind'] = tuple(over.T @ vec(0, 3.0, 1.2))
    p['wick'] = tuple(over.T @ vec(0, 6.0, 2.5))
    if stands >= 1:  # The floor is below her again.
        del p['tumble']
    return p


def draws(p, t, over, w):
    """The knife in her hand while she rolls: held out on that side, level and behind her. Then its point goes round her in front, and it slides home."""
    HOME, IN_IT = .84, .94
    if t >= IN_IT:
        k = ramp(t, IN_IT, 1)
        out = worn(taper, dict(p, right=run(1.125)['right']))['right']
        mouth, along, back = hero_pose(taper, dict(p, right=((-5, 0, 8), (0, -1, 0), (0, 0, -1), (-1, 1, 0))))['sheath']
        at = mouth - along * 2.9 * taper.STOWED
        return dict(right=tuple(tuple(np.asarray(a, float) * (1 - k) + np.asarray(b, float) * k) for a, b in zip((at, along, -back, (-.9, -.3, .2)), out)), knife='hip')
    mouth, along, back = hero_pose(taper, dict(p, right=((-5, 0, 8), (0, -1, 0), (0, 0, -1), (-1, 1, 0))))['sheath']
    pulled = 8.5 * (1 - ramp(t, HOME, IN_IT))
    large = taper.STOWED + (1.06 - taper.STOWED) * min(pulled / 5, 1)
    side = w.arms[-1]['shoulder'] + over.T @ vec(-4.0, -1.0 + 2.0 * ramp(t, 0, .2), -1.2)
    before = w.places[0] + vec(-1.0, -6.6, 4.4)
    home = mouth - along * (2.9 * large + pulled)
    a, b = ramp(t, .54, .70), ramp(t, .66, HOME)
    at = (side * (1 - a) + before * a) * (1 - b) + home * b
    # Its point, as an angle round her: behind on its side, ahead, and behind on the side of the sheath
    ends = over @ along
    to = math.degrees(math.atan2(ends[0], -ends[1])) % 360
    angle = -150 + (to + 150) * ramp(t, .54, HOME)
    r, down = math.radians(angle), float(ends[2]) * b + .10 * (1 - b)
    way = over.T @ (vec(math.sin(r), -math.cos(r), 0) * math.sqrt(1 - down * down) + vec(0, 0, down))
    flat = unit(np.asarray(over.T @ vec(0, 0, 1)) * (1 - b) + -back * b)
    return dict(right=(tuple(at), tuple(way), tuple(flat), tuple(over.T @ vec(-1, .2, -.4) * (1 - b) + vec(-.9, -.3, .2) * b)), knife='hand', large=large)


MOVES = {
    'stand': dict(pose=idle, seconds=9.6, loop=True),
    'habit_light': dict(pose=after_light, seconds=3.7, look=.15, faces=((0, 'open', 'open', 'small'), (.08, 'raised', 'open', 'oh'), (.20, 'right', 'right', 'oh'), (.40, 'left', 'left', 'oh'), (.62, 'firm', 'firm', 'pressed'), (.83, 'half', 'half', 'small'), (.93, 'open', 'glad', 'smirk'))),
    'habit_edge': dict(pose=tries_edge, seconds=4.4, look=.5, faces=((0, 'open', 'open', 'smile'), (.10, 'half', 'half', 'small'), (.29, 'shut', 'left', 'pressed'), (.40, 'shut', 'squint', 'tongue'), (.60, 'open', 'raised', 'small'), (.68, 'open', 'open', 'smirk'))),
    'habit_yawn': dict(pose=yawns, seconds=3.6, look=.7, faces=((0, 'half', 'half', 'small'), (.13, 'shut', 'half', 'oh'), (.24, 'shut', 'shut', 'shout'), (.52, 'hurt', 'shut', 'oh'), (.64, 'half', 'half', 'small'), (.72, 'shut', 'shut', 'pressed'), (.90, 'wide', 'wide', 'small'), (.97, 'open', 'open', 'smile'))),
    'habit_wait': dict(pose=waits, seconds=3.9, look=1, faces=((0, 'open', 'open', 'small'), (.10, 'squint', 'raised', 'pressed'), (.36, 'right', 'right', 'pressed'), (.56, 'raised', 'squint', 'small'), (.77, 'half', 'half', 'oh'), (.90, 'half', 'open', 'smirk'))),
    'wary': dict(pose=wary, seconds=1.7, loop=True, look=.8),
    'weary': dict(pose=weary, seconds=2.6, loop=True),
    'walk': dict(pose=run, seconds=.32, loop=True, ahead=90),
    'run': dict(pose=flies, seconds=.288, loop=True, ahead=150),
    'run_after': dict(pose=brakes, seconds=26 / 60, faces=((0, 'wide', 'raised', 'pressed'), (.6, 'open', 'open', 'small'))),
    'run_lee': dict(pose=lambda t: flies(t, 0), seconds=.288, loop=True, ahead=150),
    **{name: dict(pose=lambda t, drawn=drawn: dodge(t, drawn), seconds=.6, cloth=True, air=lambda t: 110 if t < TOUCHES else 40, look=0, faces=((0, 'squint', 'firm', 'pressed'), (.45, 'firm', 'firm', 'pressed'), (.86, 'open', 'raised', 'smirk')))
       for name, drawn in (('dodge', False), ('dodge_drawn', True))},
    'blow': dict(pose=led(blow, 14), seconds=14 / 60),
    'blow_right': dict(pose=led(blow_right, 14), seconds=14 / 60),
    'blow_after': dict(pose=blow_after, seconds=42 / 60),
    'blow_after_right': dict(pose=blow_after_right, seconds=42 / 60),
    'spin': dict(pose=spin, seconds=13 / 32),
    'spin_after': dict(pose=spin_after, seconds=78 / 60),
    'star': dict(pose=star, seconds=8 / 32, loop=True),
    'held': dict(pose=held, seconds=1.6, loop=True),
    'held_walk': dict(pose=held_walk, seconds=.36, loop=True, ahead=75),
    'poke': dict(pose=led(poke, 11), seconds=3 / 16),
    'push': dict(pose=push, seconds=.72, loop=True, ahead=0),
    'walk_after': dict(pose=walk_after, seconds=12 / 60),
    'carry': dict(pose=carry, seconds=6.4, loop=True, holds=1),
    'carry_first': dict(pose=carry_first, seconds=.95, holds=1),
    'leads': dict(pose=leads, seconds=6.0, loop=True, look=.3, faces=((0, 'worried', 'worried', 'small'),)),
    'leads_walk': dict(pose=leads_walk, seconds=.36, loop=True, ahead=60, look=.3, faces=((0, 'worried', 'worried', 'small'),)),
    'carry_walk': dict(pose=carry_walk, seconds=.36, loop=True, ahead=75, holds=1),
    'lift': dict(pose=led(lift, 11), seconds=3 / 16, holds=1),
    'throw': dict(pose=led(throw, 15), seconds=3 / 12),
    'throw_after': dict(pose=throw_after, seconds=28 / 60),
    **{name: dict(pose=led(fling(at), 22), seconds=3 / 8) for name, at in FLINGS_TO.items()},
    'bow': dict(pose=bow, seconds=4 / 32),
    **{name: dict(pose=hook(at), seconds=.5, loop=True) for name, at in HOOKS_TO.items()},
    **{name: dict(pose=led(rod(*at), 15), seconds=4 / 16) for name, at in RODS_TO.items()},
    'powder': dict(pose=led(powder, 25), seconds=5 / 12),
    'kneels_first': dict(pose=kneels, seconds=1.4, look=.3, faces=((0, 'open', 'open', 'small'), (.4, 'worried', 'worried', 'small'))),
    # In the picture west and east of the middle one. The game mixes them (HeroMoment::along).
    **{'kneels' + where: dict(pose=stays(i), seconds=2.6, loop=True, look=0, faces=((0, 'worried', 'worried', 'small'),)) for i, where in enumerate(('_west', '', '_east'))},
    **{'pours' + where: dict(pose=pours(i), seconds=2.6, loop=True, look=0, faces=((0, 'worried', 'worried', 'small'),)) for i, where in enumerate(('_west', '', '_east'))},
    'pours_first': dict(pose=begins_to_pour, seconds=.4, look=0, faces=((0, 'worried', 'worried', 'small'),)),
    'pours_glad': dict(pose=pours(1), seconds=2.6, loop=True, look=0, faces=((0, 'open', 'open', 'smirk'), (.35, 'glad', 'glad', 'smirk'), (.75, 'open', 'open', 'smirk'))),
    **{name: dict(pose=lambda t: kneels(1 - t), seconds=1.2, look=.3, faces=((0, *face), (.7, 'open', 'open', 'smile')))
       for name, face in (('kneels_after', ('worried', 'worried', 'small')), ('pours_after', ('open', 'open', 'small')), ('pours_glad_after', ('open', 'open', 'smirk')))},
    'on_bench_first': dict(pose=sits_on_bench, seconds=1.3, look=.5),
    'on_bench': dict(pose=on_bench, seconds=14.0, loop=True, look=1),
    'sits_first': dict(pose=sits_first, seconds=SITS_DOWN, look=0),
    'sits': dict(pose=sits, seconds=22.0, loop=True, look=0),
    'hurt_first': dict(pose=hurt_first, seconds=9 / 60),
    'hurt': dict(pose=hurt, seconds=.2, loop=True),
    'hurt_after': dict(pose=hurt_after, seconds=38 / 60),
    'doomed': dict(pose=doomed, seconds=70 / 60),
    'swoon': dict(pose=swoon, seconds=.9, loop=True),
    'dead': dict(pose=dead, seconds=2.0),
    'fall': dict(pose=fall, seconds=1.0),
    'shock': dict(pose=shock, seconds=4 / 12, loop=True),
    'find_first': dict(pose=find_first, seconds=16 / 60),
    'find_both_first': dict(pose=lambda t: find_first(t, True), seconds=16 / 60),
    'find': dict(pose=lambda t: find(t), seconds=1.6, loop=True),
    'find_both': dict(pose=lambda t: find(t, True), seconds=1.6, loop=True),
    'down_1': dict(pose=steps(4), seconds=22 / 12),
    'down_2': dict(pose=steps(2), seconds=11 / 12),
    'down_3': dict(pose=steps(4), seconds=22 / 12),
    'down_4': dict(pose=steps(2), seconds=12 / 12),
    'guard': dict(pose=lambda t: GUARD, seconds=1 / 60),
    'guard_side': dict(pose=lambda t: GUARD_SIDE, seconds=1 / 60),
    'aside': dict(pose=lambda t: dict(POSES['neutral'], aside=t), seconds=.1),  # no movement: her face as it is seen from the side
}
for name, much in dict(blow=.6, blow_right=.6, poke=.6, spin=0, spin_after=.4, star=0, doomed=1, swoon=0, dead=0, fall=0, shock=0, down_1=0, down_2=0, down_3=0, down_4=0, guard=0, guard_side=0).items():
    MOVES[name]['look'] = much
