"""The faces and the hair of our heroes."""
import math

import numpy as np

import ears
from hair import cap, lock, on, plait, surface
from sculpt import ball, both, chain
from ways import between, unit, vec

LOW, HIGH = (-0.62, -0.60, -0.50), (0.62, 0.80, 1.14)
HIGH_UP = (0.62, 0.80, 1.36)


def earring():
    """A drop of brass in the ear that one sees: the lobe holds it and it hangs straight down."""
    held = ears.place(.046, -.116, .014, fine=1)
    return [surface(both(.008, ball(held, (.013, .013, .013)), ball(held - vec(0, 0, .046), (.017, .017, .027))), (.2, -.05, .1), (.5, .20, .4), .005, 'brass')]


# Of each strand: how far beside the middle of her head it begins, how wide it is, and its tone. No two of them are alike.
STRANDS = ((-.90, .052, ''), (-.73, .062, '2'), (-.53, .066, ''), (-.36, .050, '3'), (-.20, .062, '2'), (-.01, .058, ''), (.17, .066, '2'), (.37, .058, '3'), (.54, .060, ''), (.72, .058, '2'), (.89, .050, ''))


def combed(beside, wide, above):
    """One long strand from her brow over her head to her tail, and of it what lies under her hat (`above`) or what comes out below. Where the hat sits it has pressed them flat."""
    rest = math.sqrt(1 - beside * beside)
    found = []
    for along in np.linspace(48, 196, 75):  # degrees from her face over the top to her neck
        a = math.radians(along)
        near = float(np.interp(along, (48, 100, 135, 160, 180, 196), (1, 1, .93, .74, .48, .28)))  # they draw together behind
        x = beside * near
        y, z = -math.cos(a) * math.sqrt(1 - x * x), math.sin(a) * math.sqrt(1 - x * x)
        found.append((math.degrees(math.atan2(x, -y)), math.degrees(math.asin(z)), along))
    there = [(around, high) for around, high, along in found if (high > 37 if above else high < 42 and along > 74)]
    if len(there) < 4:
        return None
    lift = lambda high: float(np.interp(high, (-20, 8, 30, 41, 52, 90), (.040, .044, .034, .014, .030, .040)))
    way = [on(around, high, lift(high)) for around, high in there[::max(len(there) // 9, 1)]]
    if not above:
        way.append(vec(.03 * beside, .436, .19))
    middle, wide = wide, [wide] * len(way)
    if above:
        wide[0] = .020
    else:
        wide[0], wide[-2:] = (middle if rest > .62 else .012), (.040, .026)
    return lock(way, wide, .62, 26, k=.012)


def over_the_top():
    """Her hair where the hat lies on it: long strands, combed back from her brow to the tail and as smooth as the fringe. One sees them only when the hat is off."""
    strands = [(combed(beside, wide, True), tone) for beside, wide, tone in STRANDS]
    low = cap(((0, .87), (30, .82), (56, .70), (76, .54), (92, .44), (108, .36), (180, .22)), .022)
    return [surface(low, LOW, HIGH, .012, 'hair3'), *[surface(one, LOW, HIGH, .010, 'hair' + tone) for one, tone in strands if one]]


def taper_hair(blow=(0, 0, 0), braid=None):
    """Black, in many pointed locks. It falls to her right from under the hat. On her left it was burnt: there it grows white and short, and her ear is free. The rest is combed
    back into a plait."""
    p, blow = 'hair', vec(*blow)
    # From the parting over her brow to her right: each lock lies on the one behind it and ends in a point of its own
    swoop = [lock([on(19, 64, .015), on(-8, 48, .050), on(-38, 28, .062), on(-62, 6, .056), on(-78, -18, .046), on(-86, -40, .050)], (.060, .092, .100, .088, .058, .006), .5, 20),
             lock([on(20, 63, .030), on(-2, 44, .068), on(-28, 24, .078), on(-50, 3, .066), on(-62, -15, .054), on(-67, -27, .060)], (.054, .078, .080, .062, .034, .003), .5, 20),
             lock([on(21, 62, .040), on(3, 41, .080), on(-18, 21, .086), on(-36, 4, .068), on(-47, -9, .060)], (.046, .064, .062, .040, .003), .5, 18),
             lock([on(21, 61, .048), on(8, 40, .086), on(-8, 21, .086), on(-22, 7, .066), on(-31, -3, .060)], (.036, .050, .046, .028, .003), .55, 16),
             lock([on(22, 60, .052), on(13, 40, .086), on(3, 24, .080), on(-7, 12, .064), on(-14, 4, .062)], (.026, .036, .032, .018, .003), .6, 14)]
    # The long ones beside her face
    ear = (0, .05, .2)
    long = [lock([on(-80, 20, .030), on(-86, -8, .058), vec(-.392, -.060, .30), vec(-.408, -.135, .08), vec(-.372, -.200, -.14) + blow * .6, vec(-.300, -.215, -.33) + blow], (.074, .094, .096, .080, .050, .004), .55, 20, ear),
            lock([on(-74, 14, .050), on(-80, -14, .072), vec(-.372, -.150, .24), vec(-.372, -.215, .05), vec(-.330, -.262, -.09) + blow * .5], (.040, .058, .060, .042, .004), .55, 18, ear),
            lock([on(-92, 10, .040), on(-98, -18, .060), vec(-.408, .040, .16), vec(-.424, -.020, -.06) + blow * .3, vec(-.405, -.075, -.24) + blow * .8], (.050, .066, .064, .044, .004), .55, 18, ear)]
    tucked = lock([on(30, 60, .02), on(60, 34, .050), on(88, 12, .052), on(112, -10, .046), on(138, -36, .030)], (.070, .098, .092, .076, .040), .42, 16)  # behind her ear
    rows = [(combed(beside, wide, False), tone) for beside, wide, tone in STRANDS]
    white = [lock([on(24, 63, .045), on(36, 40, .078), on(44, 22, .098), on(50, 4, .092), on(50, -12, .084)], (.034, .048, .052, .036, .003), .65, 16),
             lock([on(26, 62, .040), on(44, 40, .072), on(57, 20, .094), on(66, 0, .090), on(69, -18, .082), on(64, -31, .098)], (.030, .046, .054, .046, .028, .004), .65, 18),
             lock([on(27, 61, .036), on(50, 43, .062), on(66, 27, .060), on(76, 12, .066)], (.026, .036, .028, .004), .6, 12)]
    strand = lock([on(20, 58, .06), on(16, 36, .092), on(9, 18, .084), on(3, 5, .058), on(2, -5, .056)], (.014, .019, .016, .009, .003), .8, 14)  # one that never stays where it should
    shine = [lock([on(4, 50, .098), on(-20, 32, .118), on(-42, 13, .108), on(-54, -4, .088)], (.003, .010, .010, .002), .7, 14), lock([on(8, 46, .108), on(-8, 28, .124), on(-24, 12, .104)], (.003, .009, .002), .7, 12),
             lock([on(-10, 55, .082), on(-38, 36, .098), on(-62, 14, .096), on(-78, -8, .084)], (.002, .010, .011, .002), .7, 14), lock([on(-83, 12, .098), on(-88, -12, .122), vec(-.478, -.085, .22)], (.002, .011, .002), .7, 12)]
    whole = both(.002, cap(((0, .87), (30, .82), (56, .70), (76, .54), (92, .44), (108, .36), (180, .22)), .030), tucked)
    out = [surface(whole, LOW, HIGH, .010, p), *[surface(one, LOW, HIGH, .010, p + tone) for one, tone in rows if one], *[surface(l, LOW, HIGH, .009, p + tone) for l, tone in zip(swoop + long, ('', '2', '', '2', '3', '2', '', '3'))], surface(both(.004, *white), LOW, HIGH, .009, 'streak'), surface(strand, LOW, HIGH, .008, p), surface(both(.002, *shine), LOW, HIGH, .009, 'hair light')]
    # The plait. The same wick that is wound round her hat runs along in it, holds its end together and glows there.
    way = [vec(0, .43, .20), vec(.03, .52, .02), vec(.08, .56, -.22), vec(.02, .55, -.48), vec(.10, .60, -.74), vec(.24, .72, -.92)] if braid is None else braid
    end = unit(way[-1] - way[-2])
    low, high = np.min(way, axis=0) - .3, np.max(way, axis=0) + .3
    thick = (.112, .118, .110, .098, .084, .066)
    out.append(surface(plait(way, thick, 18), low, high, .013, p))
    line, path, around = between(way, 121), [], 2.6
    for i in range(6, 121):  # wound as one does it in passing: a few turns, a long stretch along the hair, a few turns again
        k = i / 120
        around += (2 * np.pi * (2.3 * bump(k, .19, .030) + 1.5 * bump(k, .47, .022) + 3.4 * bump(k, .83, .045)) + 1.9) / 120
        ahead = unit(line[min(i + 1, 120)] - line[i - 1])
        up = unit(vec(0, 1, 0) - ahead * ahead[1])
        r = np.interp(k, np.linspace(0, 1, len(thick)), thick)
        path.append(line[i] + (up * np.cos(around) + np.cross(ahead, up) * np.sin(around)) * r * 1.02)
    path = between(np.array(path), 220)
    out.append(surface(chain(path, np.full(len(path), .021), .002), low, high, .010, 'band'))
    out += [surface(both(.003, *[ball(way[-1] + end * (.000 + .032 * i), (.062 - .003 * i,) * 3) for i in range(4)]), low, high, .010, 'band'),
            surface(lock([way[-1] + end * .10, way[-1] + end * .19, way[-1] + end * .32], (.046, .062, .006), .8, 8), low, high, .011, p),
            surface(chain([way[-1] + end * .08 + vec(.03, .03, 0), way[-1] + end * .22 + vec(.07, .05, -.01), way[-1] + end * .34 + vec(.08, .03, -.03)], (.020, .021, .020), .003), low, high, .010, 'band'),
            surface(ball(way[-1] + end * .36 + vec(.08, .025, -.035), (.026,) * 3), low, high, .009, 'ember')]
    return out + earring()


def bump(x, at, wide):
    """A hill whose area is 1."""
    return np.exp(-((x - at) / wide) ** 2) / (wide * np.pi ** .5)


HAIR = dict(taper=taper_hair)
