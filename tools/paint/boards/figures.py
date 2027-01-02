"""Who appears on a storyboard: Taper, Fenna, the dog, the hills, and the three small ones, awake and dried out.

Every board takes its people from here. Each one is drawn around 0, 0 and is put into the picture by put()."""
from land import *


def flag(b, P, w, v=HAIR, n=16, light=None, seed=1, end=.55):
    """Hair in the wind: strands from one root, which stay together and come apart only at their ends"""
    g = np.random.default_rng(seed)
    old = STIFF[0]
    STIFF[0] = 0.
    P = spline(np.array(P, float))[::6]
    d = np.gradient(P, axis=0)
    N = np.c_[-d[:, 1], d[:, 0]]
    N /= np.hypot(*N.T)[:, None]+1e-9
    t = np.linspace(0, 1, len(P))[:, None]
    L = np.hypot(*(P[-1]-P[0]))
    b.pen([tuple(q) for q in P[:max(len(P)*6//10, 4)]], w*.86, v, (1, 1, .9, .5, .1), shake=.1)
    for k in range(n):
        o = (k+.5)/n-.5
        l = np.clip(g.normal(.78, .18)*(1.1-.7*abs(o)), .35, 1.1)
        m = int(np.clip(l*len(P), 5, len(P)))
        bow = g.normal()*.06*L
        Q = P+N*w*o*(.9+end*1.6*t**1.5)+N*bow*t**2+N*np.sin(t*g.uniform(3, 7)+g.uniform(0, 6))*w*.10*t
        c = light if light is not None and k % 8 == 3 else v+(.07 if k % 5 == 0 else 0)
        b.pen([tuple(q) for q in Q[:m:2]], w*g.uniform(.10, .26), c, (.9, 1, .6, .06), shake=.15)
    STIFF[0] = old


def head(b, k, a, to, skin=SKIN, lit=LIT, wind=1., hat=False, lock=True, braid=True, fly=1.):
    """Her head from her left side, looking to the left. k: chin to crown. to: where the chin-to-neck joint lies. a: how far she bows"""
    R = lambda P: rot(P, k, a, to)
    u = lambda p: R([p])[0]
    neck = R([(-.15,-.08),(.20,-.34),(.30,-.10),(.32,.34),(-.08,.36),(-.03,.12)])
    face = R([(-.36,-.76),(-.405,-.62),(-.385,-.50),(-.40,-.42),(-.465,-.335,1),(-.415,-.295),(-.435,-.235),(-.405,-.20,1),(-.425,-.15),(-.385,-.10),
            (-.385,-.03),(-.31,.02),(-.12,-.05),(.04,-.18),(.08,-.40),(.0,-.70)])
    hair = R([(-.37,-.63,1),(-.40,-.78),(-.32,-.95,1),(-.10,-1.06),(.14,-1.05),(.36,-.92,1),(.47,-.66),(.43,-.40,1),(.30,-.20),(.17,-.17,1),
            (.12,-.30),(.05,-.44,1),(-.05,-.56),(-.22,-.60)])
    if braid:
        P = [u((.38,-.34)), u((.36,.02))]
        x, y = to
        P += [(x+.12*k, y+.34*k), (x-.35*k*fly, y+.50*k), (x-.85*k*fly, y+.40*k), (x-1.3*k*fly, y+.54*k), (x-1.65*k*fly, y+.44*k)]
        Q = spline(P)
    old = STIFF[0]
    STIFF[0] = .1
    mass(b, neck, skin-.14, 80, 5, k*.10, .02)
    fm = mass(b, face, skin, 70, 5, k*.10, .015, hi=[(R([(-.385,-.60),(-.38,-.48),(-.44,-.34),(-.41,-.20),(-.38,-.05)]), k*.06, lit)])
    hat and b.fill(fm*gaussian_filter(b.mask(R([(-.60,-.95),(.3,-.95),(.3,-.55),(-.60,-.50)])), 3*S/2)*.6, skin-.20)
    b.brush(R([(-.24,.0),(-.06,-.07),(.06,-.24)]), k*.06, skin-.14, clip=fm, dry=.3)
    # a large eye that looks down, a thick brow with its inner end up
    b.fill(b.mask(R([(-.365,-.46,1),(-.33,-.515),(-.24,-.515),(-.185,-.47,1),(-.24,-.405),(-.33,-.40)]))*fm, skin+.22)
    b.fill(b.mask(R([(-.318+np.cos(q)*.046, -.445+np.sin(q)*.060) for q in np.linspace(0, 5.9, 14)]))*fm, .03)
    b.pen(R([(-.385,-.44),(-.345,-.515),(-.25,-.52),(-.165,-.455)]), k*.042, .03, (.5, 1, 1, .3))
    b.pen(R([(-.395,-.43),(-.43,-.415)]), k*.022, .03, (1, .3))
    b.pen(R([(-.365,-.705),(-.29,-.665),(-.165,-.56)]), k*.055, .04, (.7, 1, .3))
    b.pen(R([(-.415,-.20),(-.37,-.197),(-.325,-.18)]), k*.024, .07, (.5, 1, .3))
    b.pen(R([(-.405,-.298),(-.385,-.315)]), k*.02, .10)
    STIFF[0] = old
    if not hat:
        mass(b, hair, HAIR, -25, 10, k*.09, .06, hi=[(R([(-.30,-.86),(-.06,-.98),(.20,-.94)]), k*.07, .24),
                (R([(-.20,-.74),(.06,-.80),(.30,-.66)]), k*.04, .16)])
    b.pen(R([(.03,-.44),(.085,-.47),(.10,-.38),(.05,-.30)]), k*.05, skin+.06, (.6, 1, .6))
    # a white strand over the brow, and locks in the wind
    s0 = u((-.34, -.80))
    flag(b, [s0, (s0[0]-k*.25*fly, s0[1]-k*.05), (s0[0]-k*.50*fly, s0[1]+k*.01), (s0[0]-k*.72*fly, s0[1]-k*.04)], k*.11, .95, 7, seed=4)
    if lock:
        o = u((-.06, -.60))
        flag(b, [o, (o[0]-k*.30*fly, o[1]+k*.10), (o[0]-k*.62*fly, o[1]+k*.04), (o[0]-k*.95*fly, o[1]+k*.13), (o[0]-k*1.2*fly, o[1]+k*.08)], k*.19,
                HAIR, 16, .26, seed=5)
    if not hat:
        o = u((-.05, -1.0))
        flag(b, [u((.2,-.98)), o, (o[0]-k*.34*fly, o[1]-k*.06), (o[0]-k*.62*fly, o[1]+k*.03), (o[0]-k*.85*fly, o[1]-k*.02)], k*.15, HAIR, 14, .24,
                seed=6)
    if braid:
        b.pen([tuple(q) for q in Q], k*.17, HAIR, (.9, 1, .9, .7, .3))
        d = np.r_[0, np.cumsum(np.hypot(*np.diff(Q, axis=0).T))]
        for t in np.arange(k*.15, d[-1]-k*.15, k*.13):
            i = int(np.searchsorted(d, t))
            c = Q[i]
            e = Q[min(i+2, len(Q)-1)]-Q[max(i-2, 0)]
            e = e/(np.hypot(*e)+1e-6)
            n = np.array((-e[1], e[0]))
            r = k*.075*(1-.5*t/d[-1])
            b.pen([tuple(c+n*r-e*r*.5), tuple(c+e*r*.6), tuple(c-n*r-e*r*.5)], k*.02, .34, (.3, 1, .3))
        for t in (.45, .82):
            i = int(np.searchsorted(d, d[-1]*t))
            b.pen([tuple(Q[i]-(2, 0)), tuple(Q[min(i+int(4), len(Q)-1)])], k*.15, .55, (1, 1))
    return u


def hat_under(b, c, ax, mi, a, v=.97, rings=3, hole=.40):
    """The hat from below: the brim with its rings, the dark hollow of the crown, the burnt edge"""
    c = np.array(c, float)
    q = np.array((np.cos(a), np.sin(a)))
    n = np.array((-q[1], q[0]))
    E = lambda f, t, o=0.: tuple(c+q*np.cos(t)*ax*f+n*(np.sin(t)*mi*f+o))
    T = np.linspace(0, 2*np.pi, 40, endpoint=False)
    g = np.random.default_rng(6)
    bite = lambda t: 1-.13*np.exp(-((t-3.9)/.16)**2)-.07*np.exp(-((t-4.25)/.08)**2)+.012*np.sin(5*t)
    P = [E(bite(t), t) for t in T]
    m = mass(b, P, v-.10, np.degrees(a), 22, mi*.22, .05)
    [b.pen([E(f*bite(t), t) for t in np.linspace(t0, t0+w, 18)], ax*.014, .62, (.2, 1, .2)) for f, t0,
            w in ((.86, .2, 2.4), (.86, 3.0, 2.6), (.70, .6, 2.9), (.70, 4.0, 1.9), (.55, 1.4, 3.0))]
    b.pen([E(bite(t)*.985, t) for t in np.linspace(0, 6.28, 50)], ax*.035, .50, (1, 1), clip=m)
    [b.pen([E(bite(t)*.97, t) for t in np.linspace(t0, t0+w, 8)], ax*.055, .06, (.2, 1, .8, .2), clip=m) for t0, w in ((3.6, .8), (1.2, .5))]
    [b.fill(b.mask([E(f+np.cos(k)*.035, t+np.sin(k)*.045) for k in np.linspace(0, 5.5, 8)]), .10) for f, t in ((.74, 4.5), (.82, 4.8))]
    H_ = [E(hole, t) for t in T]
    h = mass(b, H_, .24, np.degrees(a)+90, 8, mi*.14, .04)
    b.pen([E(hole, t) for t in np.linspace(.2, 3.3, 20)], ax*.03, .80, (.2, 1, .2))
    return E, m


def chick(b, v=.46, eye=True, seed=1):
    """The round one: its head lies under its wing, one eye shut, and the shoot has fallen over"""
    b.brush([(150, 2), (0, 8), (-190, 4)], 26, .10, dry=.4)
    # the feet, which it has pulled in
    [b.pen(P, 7, .12, (1, .9, .5)) for P in ([(20,-16),(8,2),(-14,8)], [(20,-10),(22,6),(10,12)], [(60,-14),(54,4),(36,10)],
            [(60,-10),(66,6),(58,12)])]
    tail = [(88,-60,1),(140,-96),(184,-104,1),(166,-82),(190,-72,1),(158,-58),(176,-42,1),(120,-30)]
    mass(b, tail, v-.14, -15, 6, 9, .06)
    [b.pen(P, 5, v+.12, (1, .8, .1)) for P in ([(110,-66),(150,-86),(182,-103)], [(112,-54),(150,-66),(186,-72)])]
    body = [(-118,-4,1),(-132,-46),(-108,-112),(-50,-160),(20,-176),(84,-152),(122,-102),(128,-48),(104,-4,1),(0,2)]
    mass(b, body, v-.16, 30, 10, 20, .04)
    down(b, body, 230, v-.05, lambda x, y: (-.7+.008*x, 1.), seed=seed, out=.16)
    # the head, turned back, with its face going in under the wing
    hd = [(-132,-84),(-140,-128),(-112,-172),(-62,-190),(-14,-176),(8,-136),(-10,-92),(-70,-64)]
    b.fill(gaussian_filter(b.mask([(p[0]+8, p[1]+12) for p in hd]), 5*S/2*b.v[0]+.1)*.55, .10)
    mass(b, hd, v+.02, 40, 8, 16, .04)
    down(b, hd, 130, v+.13, lambda x, y: (-(y+190)*.6-20, (x+60)*.35+40), l=(12, 28), w=(2.5, 5.5), seed=seed+3, out=.20)
    if eye:
        b.fill(gaussian_filter(b.mask([(-112,-134),(-84,-142),(-58,-132),(-60,-112),(-88,-106),(-110,-114)]), 5*S/2*b.v[0]+.1)*.5, .30)
        b.pen([(-114,-128),(-102,-114),(-84,-109),(-66,-114),(-56,-127)], 7.5, .02, (.4, 1, 1, .4))
        [b.pen(P, 4, .02, (1, .2)) for P in ([(-104,-116),(-112,-106)], [(-88,-110),(-91,-98)], [(-72,-112),(-68,-101)])]
    # the wing over it: three rows of feathers, whose ends hang down in front
    wing = [(70,-164,1),(18,-150),(-34,-112),(-84,-84),(-134,-66,1),(-150,-38),(-122,-38,1),(-126,-12),(-94,-20,1),(-88,2),(-58,-12,1),(-44,6),
            (-18,-10,1),(4,2),(24,-14,1),(64,-34),(98,-84),(100,-132)]
    b.fill(gaussian_filter(b.mask([(p[0]-4, p[1]-12) for p in wing]), 4*S/2*b.v[0]+.1)*.6*b.mask(hd), .06)
    wm = mass(b, wing, v-.13, 130, 10, 18, .04)
    for P in ([(60,-140),(-30,-92),(-146,-42)], [(66,-120),(-12,-68),(-122,-16)], [(74,-100),(6,-50),(-88,-4)], [(82,-84),(30,-38),(-44,2)],
            [(88,-70),(54,-34),(4,-2)]):
        x0, y0 = P[0]
        b.pen(P, 15, v+.03, (.3, .9, 1, .4), clip=wm)
        b.pen([(a+2, c-7) for a, c in P], 3.5, v+.30, (.1, .6, 1, .5), clip=wm)
        b.pen([(a+4, c+9) for a, c in P], 4, .07, (.2, .7, 1, .5), clip=wm)
    b.pen([(70,-164),(18,-150),(-34,-112),(-84,-84),(-134,-66),(-150,-38)], 7, v+.28, (.3, 1, .8, .3))
    down(b, [(20,-172),(90,-156),(112,-110),(60,-112)], 34, v+.08, lambda x, y: (-1, .8), seed=seed+5, out=.4)
    # the shoot, limp over its head
    b.pen([(-58,-184),(-62,-208),(-90,-214),(-126,-196),(-156,-160),(-168,-116)], 9, .10, (1, 1, .9, .8, .6))
    leaf(b, (-166,-122), (-196,-62), 30, .22, .5)
    leaf(b, (-160,-146), (-212,-116), 28, .30, .08)


def eye(b, lid, low, c, r, dark, white, hl=(.34, -.42)):
    """An open eye in the shade: the white is only a little lighter than the skin"""
    old = STIFF[0]
    STIFF[0] = 0.
    m = b.mask(lid+low[::-1])
    b.fill(m, white)
    circle = lambda q, r, e=1.: [(q[0]+np.cos(k)*r, q[1]+np.sin(k)*r*e) for k in np.linspace(0, 5.9, 18)]
    b.fill(m*b.mask(circle(c, r)), .10)
    b.fill(m*b.mask(circle((c[0]+1, c[1]+r*.34), r*.74, .70)), .34)
    b.fill(m*b.mask(circle(c, r*.56)), .02)
    b.pen([(p[0], p[1]+6) for p in lid], 9, .10, (.6, 1, .6), clip=m)
    b.fill(b.mask(circle((c[0]+r*hl[0], c[1]+r*hl[1]), r*.27)), 1.)
    b.fill(b.mask(circle((c[0]-r*.42, c[1]+r*.45), r*.11)), .85)
    STIFF[0] = old
    return m


def knee(b):
    mass(b, [(806,560),(812,452),(850,392,1),(900,372),(980,380),(980,560)], TROU, 70, 8, 20, .05)
    mass(b, [(846,420,1),(900,404),(926,444,1),(912,474),(862,478,1)], .22, 30, 4, 10, .05)
    [b.pen(P, 3, .5, (1, 1)) for P in ([(840,432),(854,438)], [(846,456),(860,458)], [(880,402),(884,416)], [(908,400),(908,414)],
            [(920,426),(934,422)])]


def clamp(b, at, a, k, v, part, line=3.4, hi=LIT, flip=False, seed=3):
    """A hand that holds the edge of a thin thing. The thing comes from the left and ends at 0: the thumb lies above it and the fingers below"""
    f = -1 if flip else 1
    R = lambda P: rot([(p[0], p[1]*f)+tuple(p[2:]) for p in P], k, a, at)
    if part == 'under':
        for j, (P, w) in enumerate((([(.95,.95),(.40,1.02),(-.18,.72)], .30), ([(.95,.72),(.28,.84),(-.48,.50)], .34),
                ([(.90,.45),(.20,.56),(-.62,.24)], .36))):
            fing(b, R, P, w*k, v-.05+.03*j, line, seed+j, hi)
    else:
        P = [(.10,.20),(.16,-.16),(.52,-.46,1),(.98,-.40),(1.34,-.02),(1.48,.52,1),(1.36,1.02),(.98,1.16,1),(.62,1.06),(.30,.78),(.20,.46)]
        old = STIFF[0]
        STIFF[0] = .25
        form(b, R(P), v, 30, 5, k*.3, .03, line*1.25, k*.04, hi=[(R([(.50,-.26),(.92,-.22),(1.20,.10)]), k*.16, hi)],
                lo=[(R([(.50,.92),(.95,.98),(1.25,.84)]), k*.24, v-.13)], seed=seed)
        STIFF[0] = old
        fing(b, R, [(.98,-.20),(.38,-.50),(-.02,-.42),(-.52,-.15)], .37*k, v+.03, line, seed+5, hi)
        [b.pen(R(Q), line*.7, INK, (.2, 1, .2)) for Q in ([(.34,.50),(.46,.40),(.60,.42)], [(.42,.80),(.54,.70),(.68,.72)],
                [(.60,-.28),(.68,-.16),(.66,-.04)])]


def over_edge(b, at, a, k, v, line=3., seed=5, n=4, hi=LIT):
    """Four fingers that come over an edge towards us, one above the other. The edge runs along y, the knuckles are at the left"""
    R = lambda P: rot(P, k, a, at)
    form(b, R([(-.52,-.95),(-.78,-.45),(-.80,.30),(-.55,.86),(-.10,.95),(.0,-.90)]), v-.07, 80, 4, k*.25, .03, line*1.2, k*.04, seed=seed)
    for j in range(n):
        y = -.72+j*.48
        L = (.58, .74, .70, .48)[j]
        fing(b, R, [(-.50, y-.03), (-.16, y-.10), (L, y+.10)], .47*k*(1, 1.04, 1., .86)[j], v, line, seed+j, hi)


def reach(b, at, a, k, v, line=2.6, seed=8, flip=False):
    """A free hand that goes towards something: a palm, one finger ahead, two that go together, a small one, the thumb away"""
    f = -1 if flip else 1
    R = lambda P: rot([(p[0], p[1]*f)+tuple(p[2:]) for p in P], k, a, at)
    fing(b, R, [(.95,.18),(1.40,.34),(1.72,.62)], .22*k, v-.05, line, seed, None)
    fing(b, R, [(1.0,.02),(1.55,.12),(2.0,.38)], .25*k, v-.03, line, seed+1)
    fing(b, R, [(1.0,-.12),(1.62,-.10),(2.14,.12)], .26*k, v-.01, line, seed+2)
    old = STIFF[0]
    STIFF[0] = .25
    form(b, R([(-.05,-.24),(.50,-.38),(1.05,-.40,1),(1.14,-.10),(1.05,.28,1),(.55,.40),(-.05,.24)]), v, 0, 4, k*.25, .03, line*1.1, k*.03,
            hi=[(R([(.1,-.16),(.6,-.24),(1.0,-.24)]), k*.14, LIT)], seed=seed)
    STIFF[0] = old
    fing(b, R, [(.98,-.28),(1.62,-.44),(2.22,-.28)], .28*k, v+.02, line, seed+3)
    fing(b, R, [(.30,.26),(.78,.68),(1.26,.74)], .31*k, v+.01, line, seed+4)


def hat3(b, c, a, k=1., mi=.17, bend=(0, 0), line=4.5):
    """The hat from the side, with its line. bend: how far the left and the right end of the brim give way"""
    R = lambda P: rot(P, k, a, c)
    g = np.random.default_rng(3)
    bite = lambda t: 1-.09*np.exp(-((t-2.55)/.16)**2)-.05*np.exp(-((t-2.9)/.08)**2)
    T = np.linspace(0, 2*np.pi, 40, endpoint=False)
    give = lambda x: bend[1]*np.clip(x-.45, 0, 1)**2*3.3+bend[0]*np.clip(-x-.45, 0, 1)**2*3.3
    E1 = lambda t, f=1., d=0.: (np.cos(t)*142*f*bite(t), np.sin(t)*142*mi*f*bite(t)+d+give(np.cos(t)*f))
    brim = lambda f=1., d=0.: R([E1(t, f, d) for t in T])
    E = lambda t0, t1, f=1.: R([E1(t, f) for t in np.linspace(t0, t1, 14)])
    way = np.degrees(a)
    old = STIFF[0]
    STIFF[0] = .1
    mass(b, brim(1., 6), .34, way, 6, 10*k, .04)
    m = mass(b, [(p[0]+1.5*k, p[1]-1*k) for p in brim(.985)], HAT-.05, way, 14, 11*k, .04)
    ink(b, brim(1., 3), line, over=3)
    b.pen(E(2.1, 3.1, .965), 9*k, .06, (.2, 1, .8, .2), clip=m)
    [b.pen(E(t0, t0+w, f), 1.8*k, .62, (.2, 1, .2)) for t0, w, f in ((.3, 1.0, .80), (1.6, 1.1, .74), (3.3, .8, .82))]
    for t, f in ((2.2, .80), (2.5, .70), (1.95, .66)):
        q = R([E1(t, f)])[0]
        b.brush([(q[0]-2*k, q[1]), (q[0]+2*k, q[1])], 7*k, .08, dry=0)
    for j in range(3):
        b.pen(R([(40+j*3, -16-j*5), (84+j*6, -38-j*9)]), 7*k, INK, (1, 1, .7))
        b.pen(R([(40+j*3, -16-j*5), (84+j*6, -38-j*9)]), 4.6*k, .84, (1, 1, .7))
        b.pen(R([(84+j*6, -38-j*9), (89+j*6, -41-j*10)]), 3.5*k, .03)
    STIFF[0] = .3
    cr = R([(-62,2),(-60,-34,1),(-54,-58),(-58,-76,1),(-63,-88),(-58,-98,1),(0,-102),(58,-98,1),(63,-88),(56,-76,1),(53,-58),(60,-34,1),(62,2,1),
            (30,12),(-30,12)])
    cm = mass(b, cr, HAT+.01, way+86, 8, 13*k, .03, lo=[(R([(44,2),(40,-50),(46,-94)]), 24*k, .70)])
    band = R([(-70,12),(-66,-34),(0,-27),(66,-34),(70,12),(0,24)])
    b.fill(b.mask(band)*cm, .40)
    b.brush(R([(-58,-12),(0,0),(40,-6)]), 9*k, .54, clip=cm, dry=.8, tooth=.5)
    ink(b, R([(62,4),(60,-34,1),(53,-58),(56,-76,1),(63,-88),(58,-98,1),(0,-102),(-58,-98,1),(-63,-88),(-58,-76,1),(-54,-58),(-60,-34,1),(-62,4)]),
            line*.95, closed=False, side=-1. if True else 1.)
    b.pen(R([(-60,-33),(0,-26),(62,-33)]), line*.5, INK, (.2, 1, .7))
    b.pen(R([(-62,3),(0,13),(64,2)]), line*.7, INK, (.3, 1, 1))
    b.pen(R([(-57,-76),(0,-71),(56,-76)]), line*.5, .25, (.2, .6, 1))
    STIFF[0] = old
    return R


def plait(b, P, w, v=HAIR, ties=(.5, .86), step=.62, mark=.34):
    """Her plait: the two sides bulge in turn"""
    old = STIFF[0]
    STIFF[0] = 0.
    Q = spline(P)
    d = np.r_[0, np.cumsum(np.hypot(*np.diff(Q, axis=0).T))]
    L = d[-1]
    at = lambda t: np.array((np.interp(t, d, Q[:, 0]), np.interp(t, d, Q[:, 1])))
    i = 0
    t = 0.
    b.pen([tuple(q) for q in Q[::4]], w*.72, v, (1, 1, .9, .7, .2), shake=.1)
    while t < L-w*.3:
        r = w*(1-.55*t/L)
        c = at(t)
        e = at(t+2)-c
        e /= np.hypot(*e)+1e-6
        n = np.array((-e[1], e[0]))*(1 if i % 2 else -1)
        b.pen([tuple(c+n*r*.42-e*r*.35), tuple(c+n*r*.40+e*r*.15), tuple(c-n*r*.08+e*r*.55)], r*.58, v, (.7, 1, .6), shake=.1)
        b.pen([tuple(c+n*r*.50-e*r*.10), tuple(c+n*r*.20+e*r*.30), tuple(c-n*r*.15+e*r*.52)], max(r*.07, .8), mark, (.2, 1, .3))
        t += r*step
        i += 1
    for q in ties:
        c = at(L*q)
        e = at(L*q+2)-c
        e /= np.hypot(*e)
        r = w*(1-.55*q)
        n = np.array((-e[1], e[0]))
        b.pen([tuple(c-n*r*.42), tuple(c+n*r*.42)], r*.42, .60, (1, 1))
        b.pen([tuple(c+n*r*.46-e*r*.2), tuple(c+n*r*.46+e*r*.25)], r*.1, INK, (.5, 1))
    c = at(L)
    e = at(L)-at(L-4)
    e /= np.hypot(*e)+1e-6
    n = np.array((-e[1], e[0]))
    [b.pen([tuple(c-e*w*.2), tuple(c+e*w*.3+n*w*o*.3), tuple(c+e*w*(.8+.2*o)+n*w*o*.6)], w*.14, v, (1, .8, .05)) for o in (-.5, 0, .6)]
    STIFF[0] = old


def strands(b, root, ends, w, v, seed=1):
    """A few single strokes that begin together and end in points"""
    old = STIFF[0]
    STIFF[0] = 0.
    [b.pen([root]+list(P), w*q, v, (.55, 1, .7, .05), shake=.2) for P, q in ends]
    STIFF[0] = old


def face34(b, k, to, a=0., hat=False, wind=1.):
    """Her head, half turned to us and looking down to the left. Drawn over the real head, so that she is the one of picture 9. to: where the jaw meets the neck"""
    save = b.v, b.turn, STIFF[0]
    b.v = (k, to[0]-340*k, to[1]-470*k)
    b.turn = (a, 340, 470)
    STIFF[0] = .08
    L = 4.2/k
    I = lambda P, w=1., pr=(.35, 1, .5), c=INK: b.pen(P, L*w, c, pr)
    if not hat:
        mass(b, [(150,215),(165,130),(240,78),(360,64),(480,100),(556,190),(560,300),(510,390),(440,420),(400,300)], HAIR, 20, 10, 50, .03)
    else:
        mass(b, [(340,150),(520,150),(540,290),(500,390),(440,420),(390,330)], HAIR, 20, 6, 40, .03)
    face = [(140,215),(146,268),(150,318),(160,358),(178,386),(176,404),(196,418),(212,440),(226,466),(258,488),(294,496),(334,484),(372,452),
            (400,400),(412,300),(400,190),(260,150)]
    fm = mass(b, face, SKIN+.07, 75, 6, 40, .02)
    hat and b.fill(fm*gaussian_filter(b.mask([(60,60),(520,60),(520,270),(300,262),(60,268)]), 24*k*S)*.6, SKIN-.12)
    b.brush([(330,486),(376,440),(404,380),(410,300)], 50, SKIN-.05, clip=fm, dry=.5, tooth=.4)
    b.brush([(150,300),(160,350),(182,392)], 20, LIT, clip=fm, dry=.3)
    b.brush([(214,446),(236,478),(280,494)], 16, LIT, clip=fm, dry=.5)
    b.brush([(214,392),(260,404),(310,392)], 26, SKIN+.12, clip=fm, dry=.6, tooth=.4)
    ink(b, [(140,215),(146,268),(150,318),(160,358),(178,386),(176,404),(196,418),(212,440),(226,466),(258,488),(294,496),(334,484),(376,448),
            (400,410)], L*.8, closed=False, side=-1.)
    # the ear, free of the hair, because the wind has it
    mass(b, [(396,300),(424,290),(440,318),(430,356),(408,380),(392,360)], SKIN-.03, 70, 3, 20, .02)
    I([(398,300),(424,290),(440,318),(430,356),(408,380)], .9)
    I([(412,312),(424,326),(414,350)], .6)
    # she looks down: the lids have come down with the eyes, and the brows come close. Few strokes
    for cr, lid, und in (([(224,318),(254,304),(292,312),(324,336)], [(218,342),(238,360),(270,370),(302,366),(330,350)],
            [(234,366),(256,378),(284,372)]), ([(150,304),(168,296),(190,312)], [(148,326),(160,344),(178,350),(198,340)],
            [(160,350),(174,357),(188,350)])):
        b.fill(b.mask(cr+lid[::-1])*fm, SKIN+.13 if not hat else SKIN+.05)
        b.fill(b.mask(lid[1:-1]+und[::-1])*fm, .16)
        I(lid, .95, (.3, 1, 1, .8))
        I(cr, .3, (.1, 1, .4))
    [I(P, .6, (1, .1)) for P in ([(326,352),(346,358)], [(310,364),(326,376)], [(150,328),(136,334)])]
    [b.brush(P, L*1.9, .05, dry=.1, press=pr) for P, pr in (([(212,262),(250,264),(294,284),(334,316)], (.9, 1, .8, .3)),
            ([(192,258),(168,266),(146,286)], (.9, 1, .4)))]
    I([(200,336),(186,372),(178,400),(190,412),(204,408)], 1., (.1, .5, 1, .8))
    b.fill(b.mask([(222,441,1),(236,434),(246,440),(266,450,1),(250,458),(234,454)])*fm, SKIN-.10)
    I([(222,441),(236,443),(248,447),(268,451)], .8, (.5, 1, .8, .2))
    # hair: the fringe, the white strand, a long lock the wind carries past her chin
    if not hat:
        mass(b, [(132,232,1),(140,160),(220,90),(360,70),(470,110),(500,220),(452,330,1),(430,270),(396,236,1),(330,232),(262,212,1),(214,196),
                (170,206)], HAIR, 15, 12, 40, .05, hi=[([(200,140),(300,100),(420,130)], 26, .22)])
        [b.pen(P, L*1.3, HAIR, (1, .8, .05)) for P in ([(200,180),(150,200),(104,196)], [(396,232),(420,262),(424,290)])]
        strands(b, (360,86), [([(230,40),(90,60),(-60,30)], 1.), ([(240,64),(110,90),(-40,84)], .8), ([(250,30),(150,20),(40,-10)], .6),
                ([(220,90),(60,120),(-90,110)], .55)], 34, HAIR)
    strands(b, (172,212), [([(120,186),(30,196),(-70,170)], 1.), ([(124,204),(50,222),(-30,212)], .8), ([(130,176),(60,164),(-10,136)], .6),
            ([(136,222),(90,246),(30,246)], .5)], 30, .95)
    strands(b, (420,300), [([(424,390),(412,450),(384,500)], .9), ([(440,390),(436,460),(410,520)], 1.), ([(414,380),(400,430),(374,466)], .5)], 40,
            HAIR)
    b.v, b.turn, STIFF[0] = save


def headback(b, k, to, a=0.):
    """Her head from behind, a little from her right: a neck, the ear with the ring, the hair parted and drawn to the plait"""
    save = b.v, b.turn, STIFF[0]
    b.v = (k, to[0]-450*k, to[1]-470*k)
    b.turn = (a, 450, 470)
    STIFF[0] = .06
    L = 4.4/k
    nk = [(392,300),(404,440),(372,540,1),(470,580),(640,540,1),(606,440),(626,300)]
    nm = mass(b, nk, SKIN-.16, 85, 6, 50, .03, hi=[([(404,400),(400,470),(384,530)], 26, SKIN+.08)])
    ink(b, [(626,360),(606,440),(640,540)], L, closed=False, side=-1.)
    ink(b, [(400,400),(404,440),(372,540)], L*.7, closed=False, side=1.)
    jaw = [(268,250),(280,330),(318,404),(376,444),(440,452),(470,360),(420,250)]
    mass(b, jaw, SKIN-.02, 70, 5, 40, .03, hi=[([(276,270),(286,332),(322,404)], 20, LIT)], lo=[([(360,436),(430,440),(460,380)], 50, SKIN-.18)])
    ink(b, [(268,250),(280,330),(318,404),(376,444),(440,452)], L*.9, closed=False, side=-1.)
    cap = [(250,300,1),(214,220),(228,130),(310,50),(430,16),(560,30),(654,96),(690,180),(668,240,1),(640,290),(618,350),(580,396,1),(476,396,1),
            (440,340),(370,300),(300,286)]
    cm = mass(b, cap, HAIR+.01, 70, 12, 50, .03)
    pale = [b.pen(P, L*w, c, (.15, 1, .8, .3), clip=cm) for P, w, c in (([(440,20),(470,120),(500,240),(520,370)], 1.3, .42),
            ([(330,52),(330,160),(400,270),(490,360)], 1.1, .25), ([(260,110),(264,210),(350,290),(480,374)], 1., .22),
            ([(240,190),(280,260),(390,320)], .8, .20), ([(560,36),(590,140),(576,260),(540,360)], 1.1, .25),
            ([(640,96),(654,190),(610,290),(556,370)], 1., .22), ([(390,30),(400,150),(450,270),(506,366)], .8, .17),
            ([(500,26),(540,140),(544,260),(530,360)], .8, .17))]
    b.brush([(262,140),(320,76),(410,44)], 26, .20, clip=cm, dry=.8, tooth=.6)
    [b.pen(P, L*.9, HAIR, (1, .7, .05)) for P in ([(450,380),(420,420),(424,462)], [(600,370),(616,410),(606,440)], [(300,290),(306,322),(330,346)])]
    # the left ear, close behind the cheek, with the ring
    ear = [(398,330,1),(402,296),(426,280),(450,294),(450,330),(432,362),(414,384,1),(400,366)]
    mass(b, ear, LIT-.06, 70, 3, 20, .02)
    ink(b, ear, L*.8, over=3)
    b.pen([(414,304),(432,302),(434,326),(418,348)], L*.6, INK, (.2, 1, .3))
    b.pen([(418,386),(432,420),(440,452)], L*.6, INK, (.2, 1, .5))
    b.pen([(414,384),(402,398),(406,420),(422,424),(432,408),(422,388)], L*1.2, .96, (.8, 1, .8))
    strands(b, (240,190), [([(150,170),(20,210),(-130,180)], 1.), ([(150,210),(30,250),(-90,250)], .8), ([(170,150),(70,140),(-50,90)], .6)], 44,
            HAIR)
    strands(b, (330,56), [([(230,20),(110,30),(-30,-10)], 1.), ([(240,50),(120,76),(-10,70)], .7)], 34, HAIR)
    R = lambda p: tuple(b.at(np.array([p], float))[0])
    q = R((528,372))
    b.v, b.turn, STIFF[0] = save
    return q


def chick2(b, v=.46, seed=1):
    """The round one as in 4, with the line on its shadow side"""
    chick(b, v=v, seed=seed)
    ink(b, [(-10,-176),(36,-174),(84,-152),(122,-102),(128,-48),(104,-2,1),(40,4),(-60,4)], 6, closed=False, side=1., over=10)
    ink(b, [(-132,-84),(-140,-128),(-112,-172),(-62,-190),(-14,-176)], 4.5, closed=False, side=1.)
    ink(b, [(-134,-66,1),(-150,-38,1),(-122,-36,1),(-126,-12,1),(-94,-18,1),(-88,4)], 5.5, closed=False, side=-1., over=4)
    ink(b, [(122,-88),(184,-104,1),(166,-82),(190,-72,1),(158,-58),(176,-42,1),(124,-32)], 4.5, closed=False, side=1., over=6)


def round_up(b, a=0., legs=((-22, 0), (24, 0)), v=.46, shoot=(-.35, -1), eye='open', wing=0., open_=False, seed=3, dirt=0):
    """The round one, awake: a ball of down on two thin legs, one large eye, and a shoot with two leaves"""
    R = lambda P: rot(P, 1., a, (0, -82))
    w = 7.
    for (x, y), h in zip(legs, R([(-14, 52), (18, 54)])):
        b.pen([h, ((h[0]+x)/2+5, (h[1]+y)/2-2), (x, y)], w, .05, (1, .9, .9))
        [b.pen([(x, y), (x+dx, y+dy)], w*.9, .05, (1, .7, .2)) for dx, dy in ((-20, 3), (-13, 9), (4, 9), (13, -2))]
    t = R([(36,2,1),(88,-14),(118,-10,1),(102,6),(116,22,1),(74,26),(34,30,1)])
    mass(b, t, v-.16, -10, 5, 8, .05)
    ink(b, t, 4, over=3)
    body = R([(-62,-4),(-54,-50),(-14,-76),(34,-68),(66,-28),(66,24),(34,58),(-16,62),(-52,38)])
    mass(b, body, v-.14, 60, 10, 18, .04)
    c = R([(0, 0)])[0]
    down(b, body, 210, v, lambda x, y: (x-c[0]+30, y-c[1]+70), l=(14, 32), w=(3, 6), seed=seed, out=.25)
    fc = R([(-64,-6),(-52,-44),(-20,-54),(4,-28),(-2,8),(-30,30),(-54,24)])
    b.fill(gaussian_filter(b.mask(fc), 4*S/2*b.v[0]+.1)*.75, .74)
    down(b, fc, 46, .74, lambda x, y: (x-c[0]-40, y-c[1]+20), l=(8, 18), w=(2, 4), seed=seed+1, out=.2, lit=.1)
    be = R([(-58,-14,1),(-88,-2,1),(-58,8,1),(-52,-2)])
    mass(b, be, .22, 0, 2, 4, .03)
    ink(b, be, 3, over=2)
    b.pen(R([(-86,-2),(-56,-3)]), 2.4, INK, (.4, 1)) if not open_ else b.fill(b.mask(R([(-86,2),(-58,-8),(-56,16)])), .05)
    ex, ey = -26, -18
    if eye == 'open':
        b.fill(b.mask(R([(ex+np.cos(k)*17, ey+np.sin(k)*18) for k in np.linspace(0, 5.9, 14)])), .02)
        b.brush(R([(ex-6, ey-7), (ex-4, ey-7)]), 8, 1., dry=0, tooth=0)
        b.brush(R([(ex+6, ey+8), (ex+7, ey+8)]), 3.5, .6, dry=0, tooth=0)
    else:
        b.pen(R([(ex-16, ey+2), (ex-4, ey+9), (ex+14, ey)]), 6, .02, (.5, 1, .5))
    q = lambda P: rot([(p[0]-12, p[1]+6) for p in P], 1., a+wing, R([(12, -6)])[0])
    wg = q([(8,-22),(46,-20),(84,6,1),(70,14),(74,30,1),(40,30),(14,14)])
    mass(b, wg, v-.18, 20, 6, 10, .05)
    ink(b, wg, 4, over=4)
    [b.pen(q(P), 3, v+.2, (.1, 1, .3)) for P in ([(20,-8),(50,-4),(74,8)], [(22,4),(48,12),(66,22)])]
    ink(b, R([(34,-68),(66,-28),(66,24),(34,58),(-16,62)]), 5, closed=False, side=1., over=6)
    if shoot:
        o = np.array(R([(2, -72)])[0])
        u = np.array(shoot, float)
        u /= np.hypot(*u)
        e = o+u*62
        b.pen([tuple(o), tuple(o+(4, -28)), tuple(e)], 7, .08, (1, .9, .7))
        n = np.array((-u[1], u[0]))
        leaf(b, tuple(e), tuple(e+u*24-n*40), 20, .30, .7)
        leaf(b, tuple(e), tuple(e+u*36+n*26), 18, .44, .1)
    g = GR(9)
    [b.brush([tuple(R([(x, y)])[0]), tuple(R([(x+9, y+4)])[0])], 9, .16, dry=.2) for x, y in zip(g.uniform(-10, 50, dirt), g.uniform(-50, 50, dirt))]


def round_back(b, v=.34, seed=6, legs=((-20, 0), (20, 0)), shoot=(.3, -1), a=0., eye=True):
    """The round one from behind. It looks to the right, and one sees only the edge of its eye"""
    R = lambda P: rot(P, 1., a, (0, -82))
    [(b.pen([h, (x, y)], 7, .05), [b.pen([(x, y), (x+dx, y+dy)], 6, .05, (1, .7, .2)) for dx, dy in ((-14, -5), (2, -8), (15, -4))]) for (x, y),
            h in zip(legs, R([(-16, 54), (18, 54)]))]
    body = R([(-66,-2),(-56,-46),(-18,-74),(24,-72),(58,-44),(68,0),(50,46),(0,66),(-50,46)])
    mass(b, body, v-.12, 90, 10, 18, .04)
    c = R([(0, 0)])[0]
    down(b, body, 240, v, lambda x, y: ((x-c[0])*.25, 1), l=(14, 32), w=(3, 6), seed=seed, out=.25)
    for s in (-1, 1):
        w = R([(s*44,-26,1),(s*70,-8),(s*76,26,1),(s*58,46,1),(s*40,20)])
        mass(b, w, v-.16, 90, 4, 9, .04)
        ink(b, w, 4)
    t = R([(-20,30,1),(20,30,1),(26,70,1),(8,62),(0,78,1),(-10,62),(-26,70,1)])
    mass(b, t, v-.18, 90, 4, 8, .04)
    ink(b, t, 4)
    if eye:
        b.fill(b.mask(R([(54,-44),(64,-36),(68,-20),(60,-14),(54,-26)])), .02)
        b.brush(R([(62,-34), (63,-32)]), 5, 1., dry=0, tooth=0)
        be = R([(66,-16,1),(88,-8,1),(66,-2,1)])
        mass(b, be, .2, 0, 1, 4, .02)
        ink(b, be, 3)
    ink(b, R([(58,-44),(68,0),(50,46),(0,66)]), 5, closed=False, side=1.)
    b.brush(R([(-58,-30),(-64,4),(-46,46),(-10,62)]), 7, .8, dry=.5)
    o = np.array(R([(2, -70)])[0])
    u = np.array(shoot, float)
    u /= np.hypot(*u)
    e = o+u*62
    b.pen([tuple(o), tuple(o+(-4, -28)), tuple(e)], 7, .08, (1, .9, .7))
    n = np.array((-u[1], u[0]))
    leaf(b, tuple(e), tuple(e+u*24-n*40), 20, .30, .7)
    leaf(b, tuple(e), tuple(e+u*36+n*26), 18, .44, .1)


def hill(b, pose='rests', v=.15, way=(-.9, -.35), n=330, seed=7, l=30, tongue=False, rim=.74, hollow=True):
    """One of the hills: a piece of the heath that is hollow. Turf on top, a torn pale rim, a dark hollow where others have a face, and roots that trail behind. 240 wide, 140 high"""
    g = GR(seed)
    T = {'rests': (0, 1, 1), 'sees': (0, .95, 1.1), 'runs': (-.06, 1.25, .78), 'digs': (-.34, 1., 1.05), 'drinks': (-.14, 1.15, .82),
            'trots': (-.10, 1.12, .9), 'stumbles': (.0, 1.2, .8), 'back': (0, 1.05, 1.02), 'hunts': (-.10, 1.12, 1.12, .62)}[pose]
    a, sx, sy, sk = (*T, 0.)[:4]
    piv = (-96, 0) if pose in ('digs', 'drinks', 'trots') else (0, 0)
    R = lambda P: rot([((p[0]-piv[0])*sx+sk*p[1], (p[1]-piv[1])*sy)+tuple(p[2:]) for p in P], 1., a, piv)
    lift = {'runs': 16, 'trots': 8, 'stumbles': 6}.get(pose, 0)
    b.brush([(150, 6), (0, 12), (-150, 6)], 30, .04, dry=.3)
    for i in range(9):
        q = g.uniform(-.2, 1)
        x0 = 60+50*q
        y0 = -18-26*g.random()
        e = R([(x0, y0), (x0+50, y0+12+g.normal()*8), (x0+92+g.normal()*18, y0+22+g.normal()*14)])
        b.pen(e, 7, .07, (1, .7, .2))
        b.pen([e[1], (e[1][0]+24, e[1][1]-16)], 4, .07, (1, .2))
    if pose == 'back':
        [b.pen([(x, -8), (x+g.normal()*14, 16), (x+g.normal()*34, 40)], 8, .06, (1, .8, .2)) for x in np.linspace(-90, 96, 11)]
    bd = R([(-118,-4-lift*.4,1),(-120,-44),(-92,-96),(-44,-132),(10,-140),(62,-122),(104,-78),(120,-30),(112,-4-lift,1),(40,2-lift),(-40,2-lift*.2)])
    m = mass(b, bd, v, 60, 16, 22, .03)
    # the turf, from the back to the front, darker below
    P = np.array([p[:2] for p in bd])
    x0, y0 = P.min(0)
    x1, y1 = P.max(0)
    old = STIFF[0]
    STIFF[0] = 0.
    k = 0
    Y_ = np.sort(g.uniform(y0, y1, n*2))
    hS, wS = b.p.im.shape[:2]
    for y in Y_:
        x = g.uniform(x0, x1)
        q = b.at(np.array([(x, y)]))[0]*S
        i, j = int(q[1]), int(q[0])
        if not (0 <= i < hS and 0 <= j < wS) or m[i, j] < .5:
            continue
        t = (y-y0)/(y1-y0)
        u = np.array(way)+g.normal(size=2)*.16
        u /= np.hypot(*u)
        L = l*g.uniform(.6, 1.2)
        c = float(np.clip(v+.30*(1-t)**1.3*g.uniform(.2, 1.3)-.06*t, .03, .7))
        b.pen([(x, y), (x+u[0]*L*.3, y-L*.45), (x+u[0]*L, y-L*.45+u[1]*L*.4)], g.uniform(3, 6), c, (1, .9, .06), shake=.1)
    STIFF[0] = old
    edge = R([(-120,-10-lift*.4,1),(-84,-4),(-52,0-lift*.3,1),(-16,4-lift*.4),(22,-2-lift*.8,1),(60,2-lift),(114,-8-lift,1),(100,10-lift),
            (58,16-lift,1),(18,12-lift*.7),(-30,18-lift*.4,1),(-76,12),(-116,6,1)])
    mass(b, edge, rim, 0, 6, 8, .08)
    ink(b, edge, 4, over=5)
    [b.pen([(q[0], q[1]), (q[0]+g.normal()*9, q[1]+18)], 4.5, .07, (1, .3)) for q in edge[7:12]]
    if pose != 'back' and hollow:
        f = {'sees': 1.5, 'rests': .62, 'digs': .7}.get(pose, .95)
        cx, cy = (-62, -52) if pose != 'sees' else (-50, -66)
        ho = R([(cx+np.cos(t)*(38 if pose != 'sees' else 34)*f*(1+.07*np.sin(5*t)), cy+np.sin(t)*36*f*(1+.08*np.cos(4*t))) for t in np.linspace(0,
                2*np.pi, 15)[:-1]])
        im = b.mask(ho)
        b.pen(ho+[ho[0]], 9, rim, (1, .7, .9, .5, 1), shake=.5)
        b.fill(im, .02)
        [b.pen(R([(cx+o*30*f, cy-34*f), (cx+o*24*f+6, cy-12*f), (cx+o*18*f, cy+6*f)]), 5, .22, (1, .8, .1), clip=im) for o in (-.5, .1, .6)]
        if tongue:
            tg = R([(cx-20, cy+14), (cx-44, cy+44), (cx-66, cy+62, 1), (cx-40, cy+66), (cx-14, cy+46), (cx+4, cy+18)])
            mass(b, tg, .44, 60, 4, 8, .04, hi=[(R([(cx-16, cy+24), (cx-42, cy+52)]), 7, .72)])
            ink(b, tg, 4)
    return R


def her(b, x, y, k, hip=(0, -46), neck=(-2, -76), legs=(((-5, -24), (-9, 0)), ((5, -24), (6, 0))),
        arms=(((-9, -62), (-12, -48)), ((4, -62), (2, -48))), look='left', bow=0., hat=0., wind=-1, tails=1., plaits=1., bare=False, back=False,
        sit=False, light=0., foot=(-1, -1), hold=None, awake=False):
    """Taper, as high as 100*k without her hat. All joints in hundredths of her: first the far limbs, then the near ones"""
    P = lambda p: (x+p[0]*k, y+p[1]*k)+tuple(p[2:])
    L = 2.*k**.5
    hip, neck = a3(*hip), a3(*neck)
    d = (hip-neck)/np.hypot(*(hip-neck))
    n = np.array((-d[1], d[0]))
    n = n if n[0] > 0 else -n
    old = STIFF[0]
    STIFF[0] = .1
    A = lambda p, s, t: P(tuple(p+n*s+d*t))
    c = light
    nk = P(neck+(0, -2))
    far, near = arms
    w = wind*plaits
    pl = [A(neck, 2, -6), (nk[0]+w*12*k, nk[1]+1*k), (nk[0]+w*24*k, nk[1]+7*k), (nk[0]+w*36*k, nk[1]+4*k),
            (nk[0]+w*46*k, nk[1]+9*k)] if plaits else [A(neck, 3, -4), A(neck, 5, 8), A(neck, 4, 20), A(neck, 6, 30)]
    back or plait(b, pl, 5.4*k, ties=(.8,), mark=.3+c)
    def limb(e, h, w0, v, hi):
        sh = tuple(neck+d*5+n*(-2 if e is far[0] else 2))
        arm(b, P(sh), P(e), P(h), w0*k, v+c, line=L, hi=hi+c)
        return P(h)
    def leg(q, v, s, fd):
        kn, f = q
        h0 = hip+n*s
        kn, f = a3(*kn), a3(*f)
        tube(b, [P(tuple(h0)), P(tuple(h0*.55+kn*.45)), P(tuple(h0*.12+kn*.88)), P(tuple(kn*.86+f*.14)),
                P(tuple(kn*.5+f*.5+(f-kn)[::-1]*(.05, -.05))), P(tuple(f))], [13*k, 12.2*k, 10.8*k, 8.6*k, 7.2*k, 8*k, 7*k, 5.4*k], v+c, L, .24+c,
                .04, .6)
        bo = [(f[0]-4.2, f[1]-9), (f[0]+4, f[1]-9), (f[0]+4.5, f[1], 1), (f[0]-3+fd*6, f[1]+.5, 1), (f[0]-4+fd*4, f[1]-4)]
        form(b, [P(q_) for q_ in bo], BOOT+c, 90, 3, 3*k, .03, L*.9, 1)
        k > 2 and [b.pen([P((f[0]-3.4, f[1]-7+j*2.2)), P((f[0]-.4, f[1]-6.4+j*2.2))], .5*k, .55, (1, 1)) for j in range(2)]
    def hand(h, glove):
        q = P(h)
        form(b, [(q[0]-2.8*k, q[1]-2*k), (q[0], q[1]-3.2*k), (q[0]+2.8*k, q[1]-1.6*k), (q[0]+2.4*k, q[1]+2.4*k), (q[0]-1.6*k, q[1]+2.8*k)],
                (GLOVE if glove else SKIN)+c, 80, 2, 2*k, .03, L*.8, .6)
    if far:
        # the bandage is a cuff of cloth below her hand, with the turns to be seen, and the hand itself is bare
        limb(*far, 6., SKIN-.06, LIT-.08)
        q_ = lambda t: a3(*far[0])*(1-t)+a3(*far[1])*t
        k > 1.5 and b.pen([P(tuple(q_(.34))), P(tuple(q_(.56))), P(tuple(q_(.78)))], 6.6*k, .70+c, (1, 1, .9), shake=.1)
        u_ = a3(*far[1])-a3(*far[0])
        u_ /= np.hypot(*u_)+1e-9
        m_ = np.array((-u_[1], u_[0]))
        k > 1.5 and [b.pen([P(tuple(q_(t)+m_*3.3)), P(tuple(q_(t+.10)-m_*3.3))], .7*k, .12, (1, 1)) for t in (.36, .48, .60)]
        hand(far[1], False)
    sit or [form(b, [A(hip, s, -2), A(hip, s+3, 1), (P(hip)[0]+wind*(14+8*j)*tails*k, P(hip)[1]+(13+6*j)*k, 1),
            (P(hip)[0]+wind*(9+5*j)*tails*k, P(hip)[1]+(14+7*j)*k), (P(hip)[0]+wind*(8+2*j)*tails*k, P(hip)[1]+(21+4*j)*k, 1), A(hip, s-5, 10)],
            COAT-.03+.04*j+c, 70, 3, 4*k, .03, L*.9, 1) for j, s in ((1, 0), (0, 2))]
    if legs:
        leg(legs[0], TROU, -2, foot[0])
        leg(legs[1], TROU+.05, 2, foot[1])
    wd = 1.45 if look in ('front', 'back') else 1.
    to = [A(neck, -3, 0), A(neck, -7*wd, 5), A(neck, -6.5*wd, 14), A(hip, -5.5, -7), A(hip, -7.5, 1), A(hip, -8, 7, ), A(hip, 0, 9), A(hip, 8.5, 7),
            A(hip, 7.5, 0), A(hip, 5.5, -8), A(neck, 6.5*wd, 13), A(neck, 6.5*wd, 4), A(neck, 3, -1)]
    form(b, to, COAT+.01+c, 80, 7, 5*k, .04, L*1.15, 1.2, hi=[([A(neck, -5.5*wd, 6), A(neck, -5*wd, 15), A(hip, -4.5, -6)], 1.6*k, .36+c)])
    b.pen([A(hip, -6, -4), A(hip, 0, -3), A(hip, 6, -4.5)], 2.2*k, .36+c, (1, 1))
    hd = P(tuple(neck+(-1, -3)))
    ca, sa = np.cos(bow), np.sin(bow)
    Q = lambda q: (hd[0]+(q[0]*ca-q[1]*sa)*k, hd[1]+(q[0]*sa+q[1]*ca)*k)+tuple(q[2:])
    form(b, [Q((-2.5,-4)), Q((-2,4)), Q((3.5,4)), Q((4,-4))], SKIN-.14+c, 80, 2, 3*k, .02, L*.6, .5)
    if look == 'back':
        form(b, [Q(q) for q in ((-8.5,-10),(-7,-18),(0,-21),(7,-18),(8.5,-10),(6.5,-2),(0,1),(-6.5,-2))], HAIR+c, 85, 4, 4*k, .03, L, .5,
                hi=[([Q((-5,-15)), Q((-5,-5))], 1.2*k, .22)])
    else:
        side_ = look == 'left'
        form(b, [Q(q) for q in ((1,-20),(8,-17),(10,-10),(7,-2),(2,-1))], HAIR+c, 85, 3, 4*k, .03, L*.8, .5)
        form(b, [Q(q) for q in (((-9,-14),(-9.6,-8.5),(-10.6,-6.4,1),(-9,-4),(-7.6,-.6),(-4,1),(1,-2),(4,-8),(3,-16),
                (-4,-19)) if side_ else ((-8.5,-13),(-8,-5),(-4,0),(0,1.2),(4,0),(8,-5),(8.5,-13),(0,-19)))], SKIN+.04+c, 80, 3, 4*k, .02, L*.8, .5,
                hi=[([Q((-8,-12)), Q((-8,-5)), Q((-5,-1))], 1.6*k, LIT+c)])
        if awake and side_:
            b.fill(b.mask([Q(q) for q in ((-8.6,-8.4),(-7.6,-10.2),(-5.2,-10.2),(-4,-8.6),(-5.4,-7.2),(-7.6,-7.1))]), SKIN+.34+c)
            b.fill(b.mask([Q((-7.1+np.cos(t)*1.1, -8.6+np.sin(t)*1.45)) for t in np.linspace(0, 5.9, 12)]), .02)
            b.pen([Q((-9,-8.9)), Q((-7.4,-10.5)), Q((-5,-10.4)), Q((-3.4,-8.8))], 1.1*k, .03, (.5, 1, .6))
            b.pen([Q((-9,-12.4)), Q((-6.6,-13)), Q((-3.6,-11.9))], 1.2*k, .05, (.6, 1, .4))
        for ex in () if awake and side_ else ((-6.4,) if side_ else (-4, 4)):
            b.pen([Q((ex-1.5,-8.6)), Q((ex,-7.8)), Q((ex+1.7,-8.8))], 1.3*k, .03, (.6, 1, .6))
            b.pen([Q((ex-2,-11.6)), Q((ex+2.2,-12.4))], 1.1*k, .05, (.6, 1))
        b.pen([Q((-7.8,-2.8)), Q((-5.4,-2.6))] if side_ else [Q((-1.6,-3)), Q((1.6,-3))], .8*k, .10, (.6, 1))
        [b.pen([Q((4,-16)), Q((1,-8)), Q((3,0)), Q((1+j*2,5))], 2.4*k, HAIR+c, (1, 1, .3)) for j in range(2)]
        bare and form(b, [Q(q) for q in ((-9,-13),(-7,-19),(0,-22),(8,-18),(9,-10),(4,-14),(-3,-15))], HAIR+c, 10, 3, 4*k, .03, L*.8, .5)
        b.pen([Q((-7,-14)), (Q((-7,-14))[0]+wind*7*k, Q((-7,-14))[1]+1*k), (Q((-7,-14))[0]+wind*14*k, Q((-7,-14))[1]-2*k)], 2*k, .95, (1, .8, .1))
    back and plait(b, [A(neck, 1, -6), A(neck, 0, 6), (A(neck, 0, 12)[0]+w*8*k, A(neck, 0, 12)[1]),
            (A(neck, 0, 14)[0]+w*20*k, A(neck, 0, 14)[1]+1*k)], 5.6*k, ties=(.8,), mark=.3+c)
    if near and hold != 'hat':
        h = limb(*near, 7., SKIN, LIT)
        hand(near[1], True)
    bare or hat3(b, Q((-.5, -15.5)), bow+hat, .165*k, .22 if look != 'back' else .2, line=max(L*.9, 1.2))
    if near and hold == 'hat':
        h = limb(*near, 7., SKIN, LIT)
        hand(near[1], True)
    STIFF[0] = old
    return P


def dog(b, x, y, k):
    """Asleep, rolled up"""
    P = lambda *q: [(x+p[0]*k, y+p[1]*k)+tuple(p[2:]) for p in q]
    L = 2.*k**.5
    form(b, P((-26,-2),(-27,-12),(-14,-20),(6,-21),(22,-14),(26,-3),(14,1),(-10,2)), .30, 10, 7, 5*k, .05, L*1.1, 1,
            hi=[(P((-20,-13),(0,-18),(18,-13)), 3*k, .5)])
    form(b, P((-31,-2),(-30,-8),(-22,-12),(-13,-9),(-12,-2),(-22,1)), .36, 10, 3, 3*k, .04, L, .6)
    form(b, P((-19,-11),(-12,-13),(-9,-5),(-15,-5)), .18, 60, 2, 2*k, .03, L*.8, .5)
    b.pen(P((-26,-5.5),(-22.5,-5)), 1*k, .03, (.6, 1))
    b.pen(P((24,-4),(14,3),(-4,4)), 4*k, .24, (1, .9, .4))


def paw(b, x, y, k, v, line, claws=True):
    form(b, [(x+9*k, y-13*k), (x-6*k, y-15*k), (x-17*k, y-7*k), (x-16*k, y+1*k, 1), (x+10*k, y+1*k, 1)], v, 10, 3, 6*k, .03, line, .8)
    if claws:
        [b.pen([(x-(4+j*5)*k, y-3*k), (x-(9+j*5)*k, y+2.5*k)], 2.6*k, .62, (1, .3)) for j in range(3)]


def badgerhead(b, at, a=0., k=1., eye='open', v=.13, dry=0., mane=True, seed=3, ears=0.):
    """A long low wedge: a pale line from the nose over the crown, a dark band with the eye in it, a pale cheek. at: where the head meets the neck"""
    R = lambda P: rot(P, k, a, at)
    L = 4.4*k**.5
    D = v+dry
    hd = R([(-108,2,1),(-112,-9),(-104,-18),(-74,-34),(-40,-58),(-6,-66),(28,-54),(40,-20),(28,22),(-6,34),(-44,28),(-78,18),(-102,12)])
    far = R([(-26,-54),(-25,-67),(-12,-72),(-2,-65),(-6,-54)])
    form(b, far, D, 80, 2, 6, .03, L*.8, 1)
    m = mass(b, hd, D+.10, 155, 9, 12*k, .04)
    b.brush(R([(-96,8),(-60,20),(-14,22),(26,8)]), 15*k, D+.02, clip=m, dry=.6, tooth=.5)
    down(b, R([(-92,-12),(-60,-32),(-20,-46),(24,-38),(38,-8),(20,20),(-20,26),(-70,12)]), 90, D+.17, lambda x, y: (1, -.25), l=(8, 20), w=(2, 4),
            lit=.07, seed=seed, out=0)
    # its only mark: one pale line from the nose over the crown to the neck
    ln = R([(-100,-17),(-76,-30),(-42,-54),(-8,-63),(26,-52),(40,-30),(30,-36),(4,-46),(-30,-40),(-62,-24),(-90,-11)])
    b.fill(b.mask(ln)*m, .88-dry*.5)
    down(b, ln, 34, .90-dry*.5, lambda x, y: (1, -.35), l=(10, 20), w=(2, 3.6), lit=.05, seed=seed+1, out=.1)
    b.pen(R([(-98,-24),(-72,-38),(-38,-61),(-6,-68),(14,-62)]), 8*k, D+.06, (.2, .9, 1, .8), clip=m)
    ink(b, hd, L, over=4, seed=2)
    form(b, R([(-118,-4),(-112,-15),(-100,-16),(-96,-6),(-104,2),(-114,2)]), .05, 0, 2, 4*k, .02, L*.5, .4)
    b.brush(R([(-110,-12),(-105,-13)]), 3*k, .72, dry=0, tooth=0)
    b.pen(R([(-102,9),(-84,10),(-62,15)]), 2.6*k, .04, (.5, 1, .2))
    if eye == 'open':
        c = R([(-44,-20)])[0]
        r = 10.5*k
        b.fill(b.mask([(c[0]+np.cos(t)*r*1.22, c[1]+np.sin(t)*r*1.18) for t in np.linspace(0, 5.9, 14)]), .36)
        b.fill(b.mask([(c[0]+np.cos(t)*r, c[1]+np.sin(t)*r) for t in np.linspace(0, 5.9, 14)]), .01)
        b.brush([(c[0]-.32*r, c[1]-.36*r), (c[0]-.2*r, c[1]-.36*r)], r*.52, 1., dry=0, tooth=0)
    else:
        b.pen(R([(-58,-20),(-46,-12),(-30,-16)]), 7*k, .36-dry*.2+(.3 if not dry else 0), (.5, 1, .5))
        b.pen(R([(-58,-19),(-46,-11),(-30,-15)]), 4.6*k, .01, (.5, 1, .5))
    near = R([(18,-44),(12,-58),(22,-71),(38,-67),(42,-52),(34,-40)])
    em = form(b, near, D-.03, 80, 3, 7*k, .03, L*.9, 1, seed=4)
    b.pen(R([(15,-58),(24,-68),(37,-65)]), 5*k, .78-dry*.3, (.4, 1, .5), clip=em)
    return m


def badger(b, legs=((-74, 0), (-44, 2), (86, 2), (118, 0)), head=(-74, -78), ha=-.08, v=.14, grass=.80, way=(.55, 1.), l=50, eye='open',
        tail=(150, -168), a=0., seed=4, green=None, fright=False, n=330):
    """Low and long on four short dark legs. Dry grass hangs from its spine down its sides, and its tail stands up"""
    R = lambda P: rot([(p[0]-20, p[1]+56)+tuple(p[2:]) for p in P], 1., a, (20, -70))
    L = 4.6
    b.brush([(150, 3), (10, 8), (-120, 4)], 18, .06, dry=.35)
    jo = R([(-52,-62),(-34,-60),(84,-62),(100,-64)])
    for i in (1, 2, 0, 3):
        (x, y), h = legs[i], jo[i]
        c = v-.05 if i in (1, 2) else v
        hind = i > 1
        kn = ((h[0]+x)/2+(10 if hind else 5), (h[1]+y)/2-4)
        tube(b, [h, kn, (x+4, y-8)], [34, 29, 24, 21], c, L*.8, c+.14, .05, 1, seed+i)
        paw(b, x, y, 1., c, L*.8)
    t = R([(112,-88)])[0]
    T = [t, ((t[0]*.5+tail[0]*.5)+12, t[1]*.5+tail[1]*.5+8), tail]
    b.pen(T, 15, v, (1, .9, .6))
    blades(b, [(T[1][0]-9, T[1][1]), (tail[0]-7, tail[1]), (tail[0]+7, tail[1]), (T[1][0]+9, T[1][1]+4)], 46, 42, 6, grass, lambda x,
            y: (tail[0]-T[1][0], tail[1]-T[1][1]-10), seed+8, .22, dark=.2)
    bd = R([(-92,-60),(-84,-100),(-40,-120),(30,-128),(96,-112),(128,-78),(126,-46),(100,-32,1),(20,-26),(-60,-30,1)])
    mass(b, bd, v, 15, 10, 18, .03)
    if fright:
        w = lambda x, y: (way[0]*.3+(x-20)*.006, -1)
    else:
        w = lambda x, y: (way[0]+(x-20)*.002, way[1]*np.clip((y+150)/62, .25, 1.2))
    rt = R([(-86,-84),(-76,-108),(-36,-124),(30,-132),(96,-116),(126,-84),(122,-58),(80,-48),(20,-46),(-40,-48),(-78,-56)])
    blades(b, rt, n, l, 6.2, grass, w, seed)
    if green:
        blades(b, R([(-76,-104),(-36,-122),(30,-130),(96,-114),(110,-96),(20,-104),(-60,-96)]), n//4, 24, 6.5, green, lambda x, y: (.3, -1), seed+2,
                dark=.1)
    badgerhead(b, R([head])[0], a+ha, 1.06, eye, v, seed=seed)
    nk = R([(head[0]+28, head[1]-50)])[0]
    blades(b, [(nk[0]-6, nk[1]), (nk[0]+30, nk[1]-4), (nk[0]+44, nk[1]+40), (nk[0]+14, nk[1]+66), (nk[0]-2, nk[1]+44)], n//7, l*.8, 5.6, grass,
            w if not fright else (lambda x, y: (-.4, -1)), seed+5)


def badger_dry(b, v=.24, grass=.72, seed=4, back=False):
    """Fallen over, its head to the right and its chin on the ground. The wind has thrown its grass over its back to the left"""
    L = 4.8
    b.brush([(150, 4), (0, 10), (-190, 6)], 24, .10, dry=.4)
    tube(b, [(-54,-34),(-96,-14),(-128,-4)], [32, 25, 20, 18], v-.06, L*.8, v+.10, .05, 1, 3)
    bd = [(-112,2,1),(-120,-36),(-92,-82),(-38,-106),(24,-102),(70,-78),(88,-40),(76,2,1),(-20,6)]
    m = mass(b, bd, v, 20, 12, 18, .05)
    with_ = lambda x, y: (-1, .30+(y+104)*.006)
    blades(b, [(-96,-60),(-70,-90),(-30,-104),(26,-100),(66,-74),(72,-44),(40,-50),(-10,-58),(-60,-44)], 250, 92, 6, grass, with_, seed, .09,
            dark=.34)
    arm_ = [(56,-26),(100,-16),(150,-6)]
    tube(b, arm_, [30, 25, 20, 18], v-.04, L*.8, v+.16, .05, 1, 5)
    with mirrorless(b):
        badgerhead(b, (72, -38), 0, 1.02, 'shut', .16, dry=.12, seed=seed)
    paw_r(b, 160, 2, 1., v-.04, L*.8)
    blades(b, [(40,-92),(66,-86),(78,-66),(60,-56),(44,-66)], 40, 66, 5.4, grass, with_, seed+6, .12)
    [b.pen(P, 4, .07, (.9, 1, .1)) for P in ([(6,-10),(20,-24),(14,-40)], [(-30,-4),(-38,-18)])]
    ink(b, [(76,2),(-20,6),(-112,2)], 5, closed=False, side=-1.)
    [b.pen(Q, 4.6, grass-.06, (1, .8, .1)) for Q in ([(20,-100),(26,-130),(8,-152),(-16,-160)], [(38,-94),(54,-118),(44,-140)],
            [(-6,-102),(-14,-132),(-44,-148)])]


def paw_r(b, x, y, k, v, line):
    form(b, [(x-9*k, y-15*k), (x+6*k, y-15*k), (x+17*k, y-7*k), (x+16*k, y+1*k, 1), (x-10*k, y+1*k, 1)], v, 10, 3, 6*k, .03, line, .8)
    [b.pen([(x+(4+j*5)*k, y-3*k), (x+(9+j*5)*k, y+2.5*k)], 2.6*k, .62, (1, .3)) for j in range(3)]


def kithands(b, c, rx, k, v, s, hi, seed=5, line=3.4, over=1.):
    """One small hand over the dent: a palm on the rim and four short fingers that lie over the water. s: -1 the left one"""
    X = lambda P: [(c[0]+s*p[0]*k, c[1]+p[1]*k)+tuple(p[2:]) for p in P]
    r = rx/k
    form(b, X([(r+14,4),(r+10,-12),(r-8,-20),(r-22,-12),(r-22,4),(r-6,12)]), v, 20, 3, 7*k, .03, line, .7, hi=[(X([(r+6,-9),(r-16,-12)]), 7*k, hi)],
            seed=seed)
    for j, (y0, y1, w, q) in enumerate(((-15,-10,10,.62), (-9,-1,11,.72), (-1,8,11,.66), (6,15,9.5,.44))):
        tube(b, X([(r-14,y0), (r-14-r*q*.4,(y0+y1)/2-5), (r-14-r*q*over*.78,y1)]), [w*k, w*k, w*.86*k, w*.7*k], v+.04, line*.8, hi, .10, .5, seed+j,
                tip=True, n=40)


def kit_(b, v=.33, eye='open', water=True, hands='over', dry=False, sunk=0., a=0., seed=5, look=0., tail=True, tip=0., hi=None, lift=0., level=1.,
        step=(0, 0), away=(0, 0), stand=0, strides=((-64, 0), (40, 0))):
    """A beaver kit of bare wet clay. It sits low and wide, with a bowl in its lap and both hands over the water in it. sunk: how far its head has fallen over the bowl. tip: how its head leans"""
    R = lambda P: rot([(p[0], p[1]+60)+tuple(p[2:]) for p in P], 1., a, (0, -60-stand))
    L = 4.8
    hi = hi or (min(v+.34, .86) if not dry else v+.16)
    sh = -.13
    hs = .88
    hc = (-16+away[0], -136+46*sunk+away[1])
    Hd = lambda P: R([(hc[0]+((p[0]+20)*np.cos(tip)-(p[1]+66)*np.sin(tip))*hs,
            hc[1]+((p[0]+20)*np.sin(tip)+(p[1]+66)*np.cos(tip))*hs)+tuple(p[2:]) for p in P])
    b.brush([(170, 4), (10, 10), (-140, 5)], 22, .07 if not dry else .10, dry=.35)
    if tail:
        t = R([(92,-26),(122,-38),(166,-36),(206,-20),(216,-5),(190,4),(140,4),(96,2)])
        tm = form(b, t, v-.14, 5, 6, 12, .03, L, 1.2)
        [b.pen(R([(120+j*19,-36+j*3),(134+j*17,-16),(128+j*19,4)]), 2.4, v+.10, (.3, 1, .3), clip=tm) for j in range(4)]
        [b.pen(R([(112,-24+j*12),(160,-24+j*13),(206,-12+j*6)]), 2.2, v+.10, (.3, 1, .3), clip=tm) for j in range(2)]
    if stand:
        for h, (x, y) in zip(R([(42,-20),(-62,-20)]), strides[::-1]):
            tube(b, [h, ((h[0]+x)/2-8, (h[1]+y)/2), (x+8, y-12)], [62, 52, 38], v-.07, L*.85, hi-.12, .1, 1, seed)
            form(b, [(x+26,y-12),(x+4,y-20),(x-26,y-12),(x-42,y+1,1),(x-26,y),(x-16,y+7,1),(x-4,y+2),(x+8,y+7,1),(x+26,y+2,1)], v-.10, 5, 3, 8, .03,
                    L*.85, .8)
    top = -112+16*sunk
    bd = R([(-98,0,1),(-122,-34),(-108,-78),(-72,top),(-16,top-8),(44,top),(86,-78),(106,-34),(96,0,1),(0,4)])
    form(b, bd, v, 70, 14, 18, .04, L*1.15, 1.6, hi=[(R([(-106,-40),(-96,-76),(-66,top+6)]), 12, hi-.1)],
            lo=[(R([(-90,-4),(10,-2),(96,-8)]), 22, v+sh), (R([(74,-84),(94,-50),(88,-10)]), 24, v+sh*.8),
            (R([(-70,top+22),(-16,top+28),(44,top+22)]), 20, v+sh)])
    # the bowl in its lap: the far rim, the hollow, the water, and the wall towards us
    B = (-12, -40)
    E = lambda rx, ry, o=0: R([(B[0]+np.cos(t)*rx*(1+.025*np.sin(3*t+1)), B[1]+o+np.sin(t)*ry*(1+.04*np.cos(5*t))) for t in np.linspace(0, 2*np.pi,
            24)[:-1]])
    wl = R([(B[0]-80,B[1]),(B[0]-70,B[1]+24),(B[0]-42,B[1]+40,1),(B[0]+42,B[1]+40,1),(B[0]+70,B[1]+24),(B[0]+80,B[1]),(B[0],B[1]+20)])
    form(b, wl, v+.07, 0, 7, 12, .04, L, 1.2, hi=[(R([(B[0]-64,B[1]+18),(B[0]-20,B[1]+28),(B[0]+20,B[1]+28)]), 9, hi)],
            lo=[(R([(B[0]+30,B[1]+34),(B[0]+66,B[1]+12)]), 12, v+sh)])
    mass(b, E(81, 23), v+.20, 0, 6, 8, .04)
    ink(b, E(81, 23), 3.6, over=0)
    b.fill(b.mask(E(68, 16, 1)), .05 if not dry else .07)
    b.pen(E(68, 16, 1)[12:22], 3, .03, (.3, 1, .3))
    if water:
        b.fill(b.mask(E(64*level, 13*level, 3)), WATER)
        b.pen(R([(B[0]-26, B[1]+4), (B[0]+4, B[1]+1), (B[0]+30, B[1]+4)]), 3, .97, (.2, 1, .2))
    for s in (-1, 1) if not stand else ():
        X = lambda P: R([(B[0]+s*p[0], p[1])+tuple(p[2:]) for p in P])
        fo = step[0] if s < 0 else step[1]
        f = X([(58,-20+fo*.4),(76,-25+fo),(104,-16+fo),(118,fo,1),(104,fo),(96,6+fo,1),(84,2+fo),(74,7+fo,1),(58,3+fo*.6,1)])
        form(b, f, v-.09, 5, 3, 8, .03, L*.85, .8, hi=[(X([(66,-18),(84,-18),(104,-9)]), 5, hi-.1)])
        [b.pen(X([(80+j*12, -12), (88+j*10, 0)]), 2, .06, (.3, 1)) for j in range(2)]
    for s in (-1, 1):
        ea = Hd([(-20+s*62,-112),(-20+s*68,-130),(-20+s*84,-128),(-20+s*90,-110),(-20+s*76,-98)])
        form(b, ea, v-.10, 60, 2, 6, .03, L*.8, .8)
        b.pen(Hd([(-20+s*69,-110),(-20+s*76,-120),(-20+s*82,-112)]), 4, .06, (.4, 1, .4))
    hd = Hd([(-112,-62),(-104,-100),(-72,-126),(-20,-134),(34,-126),(66,-100),(76,-62),(64,-28),(28,-10),(-20,-6),(-70,-10),(-104,-30)])
    b.fill(gaussian_filter(b.mask([(p[0]+2, p[1]+9) for p in hd]), 5*S/2*b.v[0]+.1)*.5, .06)
    hm = form(b, hd, v+.05, 80, 12, 16, .035, L, 1.4, hi=[(Hd([(-98,-70),(-90,-100),(-58,-120)]), 13, hi),
            (Hd([(-70,-28),(-40,-20),(0,-24)]), 10, v+.13)], lo=[(Hd([(66,-90),(68,-50),(40,-14)]), 20, v+sh)], seed=seed)
    mz = Hd([(-76,-44),(-64,-66),(-24,-76),(14,-66),(28,-44),(22,-24),(-4,-13),(-46,-13),(-70,-24)])
    mass(b, mz, v+.07, 85, 5, 9, .03, hi=[(Hd([(-56,-60),(-26,-76),(4,-64)]), 7, hi-.06)], lo=[(Hd([(-52,-22),(-20,-16),(10,-24)]), 11, v-.04)])
    b.pen(Hd([(16,-62),(28,-44),(22,-26)]), 3, v-.14, (.05, 1, .1))
    b.pen(Hd([(-76,-44),(-70,-26)]), 2.4, v-.10, (.1, 1, .1))
    ns = Hd([(-54,-58),(-44,-67),(-24,-65),(-5,-67),(5,-58),(-4,-49),(-18,-45),(-24,-40),(-31,-45),(-46,-49)])
    mass(b, ns, .09, 0, 2, 5, .02)
    b.brush(Hd([(-38,-62),(-18,-62)]), 4, .62 if not dry else v-.05, dry=.1)
    b.pen(Hd([(-24,-42),(-24,-30)]), 2.4, .06, (1, .6))
    teeth = Hd([(-32,-28,1),(-24,-30),(-16,-28,1),(-17,-13,1),(-24,-12),(-31,-13,1)])
    mass(b, teeth, .90 if not dry else .74, 90, 2, 3, .02)
    ink(b, teeth, 2.2, over=0, holes=0, thin=.5)
    b.pen(Hd([(-24,-29),(-24,-13)]), 1.8, .12, (1, 1))
    b.pen(Hd([(-46,-29),(-36,-26),(-24,-29),(-12,-26),(-2,-29)]), 2.8, .07, (.2, 1, .2))
    for x0 in (-88, 44):
        c = Hd([(x0+look*.5, -82)])[0]
        if eye == 'open':
            r = 10.
            Q = lambda f: [(c[0]+np.cos(t)*r*f, c[1]+np.sin(t)*r*f) for t in np.linspace(0, 5.9, 14)]
            b.fill(gaussian_filter(b.mask(Q(1.5)), 3*S/2*b.v[0]+.1)*.6, v-.14)
            b.fill(b.mask(Q(1.)), .01)
            b.brush([(c[0]-.34*r, c[1]-.38*r), (c[0]-.22*r, c[1]-.38*r)], r*.54, 1., dry=0, tooth=0)
            q = 1 if x0 < 0 else -1
            b.pen(Hd([(x0-15*q,-90),(x0-2*q,-98),(x0+13*q,-101)]), 3, v-.16, (.2, 1, .2))
        else:
            b.fill(gaussian_filter(b.mask(Hd([(x0-17,-84),(x0,-90),(x0+17,-84),(x0+13,-68),(x0-13,-68)])), 3*S/2*b.v[0]+.1)*.5, v-.14)
            b.pen(Hd([(x0-16,-78),(x0-4,-69),(x0+8,-70),(x0+17,-79)]), 6.5, .02, (.4, 1, 1, .4))
    for s in (-1, 1):
        X = lambda P: R([(B[0]+s*p[0], p[1])+tuple(p[2:]) for p in P])
        if hands == 'over':
            tube(b, X([(74,-88+10*sunk),(106,-70),(108,-50),(78,-46-lift)]), [34, 30, 24, 18], v+.01, L*.85, hi, .12, 1, seed+s)
            kithands(b, R([(B[0], B[1]-5-lift)])[0], 62, 1.1, v+.05, s, hi, seed+s, over=.92)
        elif hands == 'open':
            tube(b, X([(78,-88),(112,-74),(118,-50),(96,-40)]), [34, 30, 24, 18], v+.01, L*.85, hi, .12, 1, seed+s)
            kithands(b, R([(B[0], B[1]-2)])[0], 84, 1.05, v+.05, s, hi, seed+s, over=.30)
        else:
            tube(b, X([(78,-84),(118,-92),(142,-122)]), [32, 26, 20, 16], v-.01, L*.85, hi, .12, 1, seed+s)
            q = X([(142,-122)])[0]
            [tube(b, [q, (q[0]+dx*.5+s*3, q[1]+dy*.5), (q[0]+dx, q[1]+dy)], [13, 10, 8], v+.03, 2.8, hi, .1, .5, seed, tip=True, n=30) for dx,
                    dy in ((-14,-22), (0,-28), (14,-22), (s*20,-8))]
    cw = 3.9/max(b.v[0], 1)**.55
    if dry:
        [b.pen(Hd(P), cw, .07, (.9, 1, .1)) for P in ([(30,-128),(22,-108),(38,-96),(30,-84)], [(-74,-124),(-62,-108),(-70,-98)],
                [(66,-64),(54,-50),(62,-36)], [(-106,-50),(-92,-40)])]
        [b.pen(R(P), cw, .07, (.9, 1, .1)) for P in ([(B[0]+46,B[1]+17),(B[0]+34,B[1]+28),(B[0]+40,B[1]+40)], [(B[0]-52,B[1]+16),(B[0]-44,B[1]+30)],
                [(96,-60),(84,-44),(94,-28)])]
        [b.brush(Hd([(x, y), (x-7, y+1)]), 6, c, dry=.3) for x, y, c in ((-50,-100,.66), (10,-112,.62), (-4,-96,.3))]


def kit_dry(b, v=.50, **k):
    kit_(b, **{**dict(v=v, eye='shut', water=False, dry=True, sunk=1., tip=.05), **k})


def face_at(b, k, to, a=0., hat=True):
    q = b.at(np.array([to], float))[0]
    face34(b, k*b.v[0], tuple(q), a, hat=hat)


def head_hat(b, to, a, k=.285):
    """Her face under her hat. to: where the jaw meets the neck"""
    face_at(b, k, to, a)
    return lambda: hat3(b, (to[0]+(-8+a*34)*k/.285, to[1]+(-86-a*6)*k/.285), a*.85, 1.02*k/.285, .15, (0, 7), 4.4)


def kneeling(b, near, far, bow=-.36, to=(626, 180), tails=1.):
    """Both knees on the ground. She looks to the left and lies between 590 and 970. near, far: elbow and wrist of each arm"""
    old = STIFF[0]
    form(b, [(712,330,1),(770,340),(800,396),(838,430),(838+50*tails,430+46*tails,1),(826,472),(806,498,1),(770,450),(728,420),(706,380)], COAT-.03,
            60, 8, 11, .04, 4)
    b.pen([(778,352),(806,402),(842,432),(838+42*tails,430+40*tails)], 3, .40, (.3, 1, .6))
    arm(b, (610,226), *far, 38, SKIN-.05, line=4)
    tube(b, [(660,526),(760,522),(900,520)], [60, 56, 48, 44], TROU, 5, .18, .04, 2)
    tube(b, [(732,372),(714,440),(662,512)], [94, 88, 70, 62], TROU, 5, .22, .05, 2)
    form(b, [(800,498,1),(880,492),(960,500),(970,540),(800,540)], BOOT, 4, 6, 12, .03, 4, hi=[([(820,506),(890,502)], 6, .22)])
    mass(b, [(640,486),(680,478),(690,510),(664,528),(640,520)], .24, 10, 3, 8, .04)
    [b.pen(P, 2.4, .5, (1, 1)) for P in ([(636,500),(646,502)], [(656,476),(660,486)], [(684,488),(694,486)], [(686,516),(694,522)])]
    sk = [(764,352),(724,334,1),(680,350),(640,376),(596,392,1),(612,408),(592,430,1),(624,434),(640,446,1),(690,436),(758,402)]
    form(b, sk, COAT+.05, 160, 8, 12, .04, 4)
    b.pen([(604,396),(620,408),(602,428),(628,430),(644,440)], 3, .42, (.5, 1, .6, .5))
    b.pen([(740,360),(690,378),(646,402)], 3, INK, (1, .8, .1))
    STIFF[0] = .1
    mass(b, [(594,166),(590,196),(612,226),(660,212),(660,176),(640,146)], SKIN-.14, 80, 4, 12, .03)
    STIFF[0] = old
    bd = [(596,204),(626,224),(664,180,1),(704,206),(736,250),(756,310),(766,360,1),(716,382),(672,368,1),(652,324),(620,282),(596,242,1)]
    form(b, bd, COAT, 62, 18, 15, .04, 5.5, hi=[([(604,230),(632,276),(660,326)], 7, .32)], lo=[([(720,260),(734,310),(740,360)], 22, .06)])
    b.brush([(660,346),(708,342),(762,326)], 11, .34, dry=.3)
    b.pen([(664,356),(712,350),(766,334)], 3.5, INK, (.3, 1, 1))
    b.brush([(594,206),(624,226),(660,186)], 7, .42, dry=.3)
    [b.pen(P, 3.4, INK, (1, .8, .1)) for P in ([(678,338),(690,310),(724,290)], [(740,322),(716,304),(706,284)], [(626,226),(644,268),(676,312)])]
    STIFF[0] = .1
    top = head_hat(b, to, bow)
    STIFF[0] = old
    plait(b, [(668,162),(664,216),(640,262),(612,300),(604,340)] if tails < .5 else [(668,162),(660,216),(606,248),(550,238),(500,250),(452,236)], 26)
    STIFF[0] = .1
    top()
    STIFF[0] = old
    arm(b, (668,234), *near, 46, SKIN, line=5)


def cuff(b, el, wr, v=GLOVE, w=34, line=4):
    """The glove from the wrist half way to the elbow"""
    el, wr = np.array(el, float), np.array(wr, float)
    d = (el-wr)/np.hypot(*(el-wr))
    n = np.array((-d[1], d[0]))
    q = lambda s, t: tuple(wr+d*s+n*t)
    form(b, [q(w*1.5, w*.66)+(1,), q(w*.6, w*.44), q(-w*.1, w*.42), q(-w*.1, -w*.42), q(w*.6, -w*.44), q(w*1.5, -w*.66)+(1,), q(w*1.35, 0)], v,
            np.degrees(np.arctan2(d[1], d[0])), 4, 8, .03, line)


def bottle(b, at, a, k, water=0.):
    """Harm's bottle. a: 0 stands, pi hangs with its mouth down. at: its middle"""
    R = lambda P: rot(P, k, a, at)
    G = R([(-8,-56,1),(8,-56,1),(8,-36),(15,-24),(18,-12),(18,58,1),(-18,58,1),(-18,-12),(-15,-24),(-8,-36)])
    m = b.mask(G)
    b.fill(m*.66, .92)
    b.brush(R([(12,-20),(13,10),(13,40)]), 7*k, .62, clip=m, dry=.5)
    ink(b, G, 3.6*k**.5, over=2, holes=0, thin=.5)
    lip = R([(-11,-65,1),(11,-65,1),(11,-55,1),(-11,-55,1)])
    mass(b, lip, .95, 0, 1, 3, .02)
    ink(b, lip, 3*k**.5, over=1, holes=0, thin=.5)
    b.pen(R([(-13,-10),(-13,30)]), 3*k, 1., (.3, 1, .3))
    return R


def fist(b, at, a, k, v, line=3., seed=4, hi=.5):
    """A hand round something upright, from the back of its fingers: the thing lies along y, the wrist comes from the right"""
    R = lambda P: rot(P, k, a, at)
    form(b, R([(1.5,-.45),(.7,-.95),(.0,-.95),(-.25,-.3),(-.2,.6),(.2,.95),(.9,.75),(1.5,.45)]), v-.04, 10, 4, k*.3, .03, line*1.2, k*.04,
            hi=[(R([(1.2,-.5),(.6,-.75),(.1,-.7)]), k*.2, hi)], seed=seed)
    [fing(b, R, [(.25, -.66+j*.44), (-.35, -.72+j*.45), (-.82, -.50+j*.42)], .42*k*(1, 1.05, 1., .86)[j], v, line, seed+j, hi) for j in range(4)]


def shawl(b, el, k, v, line):
    """The edge of the blanket over her arm"""
    o = np.array(el)
    q = lambda P: [tuple(o+np.array(p[:2])*k)+tuple(p[2:]) for p in P]
    form(b, q([(-300,-60,1),(-60,-72),(40,-66),(62,-10),(46,46,1),(10,42),(-30,66,1),(-80,56),(-300,60,1)]), v, 20, 10, 24*k, .05, line*1.3, 2)
    [b.pen(q(P), 4*k, v-.22, (.2, 1, .2)) for P in ([(-200,-90),(-60,-40),(20,16)], [(-190,0),(-80,22),(-20,42)])]
    [b.pen(q(P), 9*k, .86, (.5, 1, .5)) for P in ([(22,-70),(42,-10),(26,38)], [(-6,-80),(16,-14),(0,40)])]


def cup_hands(b, at, a, k, skin=SKIN+.16, hi=LIT+.16, empty=False, sleeve=True, line=4., seed=3, clay=.88, rise=None):
    """A child's two hands tip a cup. The cup's mouth looks along -y of its own frame, turned by a. The near hand lies over it, of the far one only the finger tips show below it"""
    R = lambda P: rot(P, k, a, at)
    wr = R([(-76,84)])[0]
    kn = R([(-48,20)])[0]
    u = np.array(wr)-kn
    u = u/np.hypot(*u)+np.array((-.9, -.15))
    u = u/np.hypot(*u) if rise is None else np.array((-.94, rise))
    el = tuple(np.array(wr)+u*150*k)
    fa = R([(70,64),(50,22)])
    f0 = (fa[0][0]-190*k, fa[0][1]+(-62 if rise is None else 150*rise)*k)
    sleeve and shawl(b, f0, k, .40, line)
    tube(b, [f0, ((f0[0]+fa[0][0])/2, (f0[1]+fa[0][1])/2+5*k), fa[0], fa[1]], [48*k, 45*k, 36*k, 32*k], skin-.10, line, hi-.1, .1, 1, seed)
    c = R([(-50,-60,1),(50,-60,1),(46,0),(40,50,1),(0,57),(-40,50,1),(-46,0)])
    form(b, c, clay, np.degrees(a)+90, 8, 16*k, .03, line*1.3, 1.5, lo=[(R([(34,-50),(32,0),(26,44)]), 22*k, clay-.24)])
    mo = R([(np.cos(t)*50, -60+np.sin(t)*(15 if not empty else 22)) for t in np.linspace(0, 2*np.pi, 20)[:-1]])
    mass(b, mo, clay+.06, 0, 2, 6*k, .02)
    ink(b, mo, line*.8, over=0, holes=0, thin=.5)
    mi = R([(np.cos(t)*41, -60+np.sin(t)*(10 if not empty else 16)) for t in np.linspace(0, 2*np.pi, 20)[:-1]])
    b.fill(b.mask(mi), .10 if empty else .16)
    b.pen(R([(-46,-34),(0,-26),(46,-34)]), 3*k, clay-.3, (.2, 1, .2))
    [fing(b, R, [(72,-6+j*21), (58,-12+j*21), (30,-10+j*21)], 20*k, skin-.06, line*.8, seed+j, hi-.08) for j in range(3)]
    tube(b, [el, wr, kn], [56*k, 42*k, 44*k], skin-.02, line, hi, .1, 1, seed+7)
    form(b, R([(-96,36),(-70,-22),(-34,-34),(-6,-26),(2,16),(-4,46),(-36,60),(-72,74)]), skin, np.degrees(a), 5, 14*k, .03, line*1.1, 1.5,
            hi=[(R([(-78,-2),(-44,-20),(-14,-14)]), 14*k, hi)], seed=seed)
    [fing(b, R, [(-14,-22+j*21), (18,-29+j*22), (46,-16+j*20)], (23, 24, 23, 19)[j]*k, skin+.02, line*.85, seed+20+j, hi) for j in range(4)]
    fing(b, R, [(-60,-8),(-50,-46),(-22,-62)], 24*k, skin+.03, line*.85, seed+30, hi)
    sleeve and shawl(b, el, k, .48, line)
    return R


def fenna2(b, x, y, k, look=1., cup=True, v=.58, down_=0.):
    """Nine, just woken up. The blanket lies over her head and falls to the floor, and both hands come out of it with the cup"""
    P = lambda *q: [(x+p[0]*k, y+p[1]*k)+tuple(p[2:]) for p in q]
    L = 2.1*k**.5
    old = STIFF[0]
    STIFF[0] = .12
    for s in (-1, 1):
        form(b, P((s*3,-6),(s*8,-6),(s*9.5,0),(s*6,1.5),(s*2.5,1)), SKIN+.10, 0, 2, 2*k, .03, L*.8, .5)
        b.pen(P((s*6,-.6),(s*7,1)), .5*k, .1, (.3, 1))
    bl = P((0,-79),(-9,-76),(-13.5,-66),(-13,-56),(-16,-47),(-18.5,-26),(-21,-4,1),(-14,-1),(-8,-4,1),(0,-2),(9,-4,1),(15,-1),(21,-5,1),(18,-28),
            (16,-47),(13,-56),(13.5,-66),(9,-76))
    bm = form(b, bl, v, 85, 12, 5*k, .05, L*1.3, 1.4, hi=[(P((-10,-72),(-13,-58),(-15,-40),(-17,-16)), 3*k, v+.18)],
            lo=[(P((10,-50),(14,-30),(16,-8)), 6*k, v-.18)])
    [b.pen(P(*q), 1.2*k, v-.30, (.2, 1, .3)) for q in (((-8,-44),(-10,-24),(-14,-6)), ((-3,-28),(-4,-14),(-2,-5)), ((5,-40),(8,-22),(6,-7)),
            ((10,-72),(11,-62),(9,-52)))]
    [b.pen(P((-17-j*.7,-22+j*6),(-4,-19+j*6.4),(8,-19.4+j*6.4),(17.6+j*.7,-22+j*6)), 1.5*k, .86, (.5, 1, 1, .5), clip=bm) for j in range(2)]
    # the face in the opening: a round brow, a lot of cheek, a small chin. Hair looks out at the brow
    op = P((0,-73),(-7.5,-70),(-9.6,-62),(-7.5,-53.5),(0,-49),(7.5,-53.5),(9.6,-62),(7.5,-70))
    om = mass(b, op, .12, 0, 3, 3*k, .02)
    ink(b, op, L, over=0)
    u = look*1.1
    f = P((-7.2+u,-63),(-6.9+u,-57),(-4+u,-52.6),(u*1.3,-50.6),(4+u,-52.6),(6.9+u,-57),(7.2+u,-63),(5+u,-70),(-5+u,-70))
    fm = b.mask(f)*om
    b.fill(fm, SKIN+.17)
    b.brush(P((-5.6+u,-63),(-5.2+u,-56),(-1+u,-52)), 2.2*k, LIT+.16, clip=fm, dry=.3)
    b.brush(P((6+u,-62),(5.2+u,-55)), 2*k, SKIN+.06, clip=fm, dry=.4)
    mass(b, P((-8,-62),(-8,-69),(-2,-73),(6,-72),(8.6,-63),(5.5,-66.5,1),(3,-64.4),(0,-67.4,1),(-3,-65),(-5.5,-67,1)), .10, 20, 3, 2*k, .03,
            m=b.mask(P((-8,-62),(-8,-69),(-2,-73),(6,-72),(8.6,-63),(5.5,-66.5,1),(3,-64.4),(0,-67.4,1),(-3,-65),(-5.5,-67,1)))*om)
    for ex in (-3.1, 3.3):
        c = (ex+u*1.35, -60.)
        b.fill(b.mask(P(*[(c[0]+np.cos(t)*1.75, c[1]+np.sin(t)*1.85) for t in np.linspace(0, 5.9, 12)])), SKIN+.42)
        b.fill(b.mask(P(*[(c[0]+u*.35+np.cos(t)*1.25, c[1]+.15+down_+np.sin(t)*1.5) for t in np.linspace(0, 5.9, 12)])), .02)
        b.brush(P((c[0]+u*.2-.3,c[1]-.5+down_),(c[0]+u*.2-.1,c[1]-.5+down_)), .6*k, 1., dry=0, tooth=0)
        b.pen(P((c[0]-2,c[1]-.9),(c[0],c[1]-2.1),(c[0]+2,c[1]-1)), .8*k, .03, (.5, 1, .5))
        b.pen(P((c[0]-1.8,c[1]-3.6+(.5 if ex < 0 else 0)),(c[0]+1.8,c[1]-3.6+(.5 if ex > 0 else 0))), .8*k, .08, (.6, 1, .6))
    b.pen(P((u*1.7-.1,-57.4),(u*1.9+.6,-56.2),(u*1.5-.3,-55.9)), .6*k, .10, (.3, 1, .6))
    b.pen(P((u*1.4-1.5,-53.7),(u*1.4,-53.4),(u*1.4+1.5,-53.8)), .7*k, .08, (.4, 1, .4))
    if cup:
        form(b, P((-5,-43,1),(5,-43,1),(4.2,-38),(3.6,-32.5,1),(-3.6,-32.5,1),(-4.2,-38)), .92, 80, 2, 2*k, .03, L*.9, .5)
        mass(b, P(*[(np.cos(t)*4.5, -43+np.sin(t)*1.5) for t in np.linspace(0, 5.9, 12)]), WATER, 0, 0, 2)
        ink(b, P(*[(np.cos(t)*5, -43+np.sin(t)*1.8) for t in np.linspace(0, 5.9, 12)]), L*.7, over=0, holes=0, thin=.5)
        for s in (-1, 1):
            form(b, P((s*14,-42,1),(s*9,-43),(s*7,-37),(s*9,-31),(s*15,-32,1)), v-.06, 80, 3, 3*k, .04, L, .8)
            form(b, P((s*9,-41),(s*5.5,-41),(s*3.6,-38),(s*4,-33.5),(s*8.6,-33)), SKIN+.14, 20, 2, 2*k, .03, L*.8, .5)
            [tube(b, P((s*5,-39.6+j*2.1),(s*2.8,-40+j*2.1),(s*.7,-39.2+j*2.1)), [2.3*k, 2.3*k, 1.8*k], SKIN+.20, L*.55, LIT+.16, .1, .3, 3+j,
                    tip=True, n=30) for j in range(3)]
            tube(b, P((s*6.4,-40.6),(s*4.8,-43),(s*3.2,-43.8)), [2.4*k, 2.3*k, 1.8*k], SKIN+.20, L*.55, LIT+.16, .1, .3, 9, tip=True, n=30)
    STIFF[0] = old


def holds(b, at, k=40, a=.16):
    """Her glove holds the brim: from below one sees four dark fingers on the pale straw, and the arm that comes from the right"""
    old = STIFF[0]
    R = lambda P: rot(P, k, a, at)
    tube(b, R([(4.6, 2.6), (2.9, 1.5), (1.3, .45)]), [k*1.9, k*1.75, k*1.5], GLOVE-.06, 5, .40, .05, 2)
    STIFF[0] = .15
    over_edge(b, at, np.pi+a, k, GLOVE, 4., hi=.50)
    STIFF[0] = old


def mouth(b, c, rx, ry, a=0., n=26, seed=4, rim=.78, torn=.10, w=18, roots=7):
    """The hollow of a hill from near: a torn rim of pale clay, and roots that hang in the dark"""
    g = GR(seed)
    W_ = gaussian_filter(g.normal(size=n), 1.1, mode='wrap')
    W_ /= W_.std()
    E = lambda f, d=0.: rot([(np.cos(t)*rx*(f+torn*.5*k), np.sin(t)*ry*(f+torn*.5*k)) for t,
            k in zip(np.linspace(0, 2*np.pi, n, endpoint=False), np.roll(W_, int(d)))], 1., a, c)
    m = mass(b, E(1.+w/rx), rim, 0, 12, 14, .07)
    ink(b, E(1.+w/rx), 5, over=2, holes=0)
    i = b.mask(E(1., 2))
    b.fill(i, .025)
    g = GR(seed+1)
    for j in range(roots):
        t = -np.pi*(.12+.76*(j+.5)/roots)
        p, q = np.cos(t)*rx, np.sin(t)*ry
        b.pen(rot([(p, q), (p*.86+g.normal()*.04*rx, q*.55), (p*.80+g.normal()*.08*rx, q*.55+ry*g.uniform(.25, .7))], 1., a, c), rx*.045, .24,
                (1, .8, .1), clip=i)
    return E, i


def blade(b, a, c, w):
    """Her long knife: a dark back, a ground edge that catches the light, and a point"""
    a, c = a3(*a), a3(*c)
    d = (c-a)/np.hypot(*(c-a))
    n = np.array((-d[1], d[0]))
    l = np.hypot(*(c-a))
    Q = lambda t, s: tuple(a+d*l*t+n*w*s)
    P = [(*Q(.1, -.42), 1), Q(.5, -.48), Q(.8, -.34), (*Q(1, .30), 1), Q(.7, .5), (*Q(.1, .46), 1)]
    m = mass(b, P, .46, 0, 2, 4, .02)
    b.pen([Q(.1, .30), Q(.6, .34), Q(1, .28)], w*.34, .97, (1, 1, .4), clip=m)
    b.pen([Q(.1, -.1), Q(.72, -.08)], w*.07, .12, (1, .2))
    ink(b, P, 4, over=2, holes=0)
    form(b, [(*Q(.13, -.8), 1), (*Q(.18, -.8), 1), (*Q(.18, .8), 1), (*Q(.13, .8), 1)], .12, 0, 2, 3, .02, 3)
