"""The first night, part 3: back to the fire. docs/boards/first-night.md"""
from figures import *


def d1():
    """It pushes the long one with its head, from below its chin"""
    b = Board(seed=31)
    lowland(b)
    brim4(b)
    holds(b, (836, 62))
    glow(b, [(60,380),(800,380),(860,530),(20,530)], .76)
    knee(b)
    put(b, kit_dry, 168, 390, .58)
    put(b, badger_dry, 384, 492, 1.06)
    under(b, 690, 498, 190)
    put(b, round_up, 668, 494, 1.3, a=-.62, legs=((-10, 0), (48, 2)), shoot=(.15, -1), dirt=8)
    heap(b, 600, 502, 190, 44)
    heap(b, 190, 392, 100, 14, seed=9)
    return b


def d2():
    """It has the grass in its beak, leans back with its whole body and comes out from under the hat, into the wind"""
    b = Board(seed=31)
    lowland(b, fire_=(286, 244))
    brim_end(b)
    holds(b, (812, 36))
    glow(b, [(-80,392),(900,380),(960,600),(-80,600)], .74)
    crumbs(b, 26, (0, 250, 40, 330), (14, 44), (-1, .05))
    put(b, kit_dry, 384, 386, .56)
    # the track it has left in the dust
    m = b.mask([(690,484),(760,478),(850,480),(884,486,1),(880,506),(800,512),(700,510)])
    b.fill(gaussian_filter(m, 3)*.8, .34)
    [b.pen([(884-j*3, 486+j*5), (800, 484+j*6), (700, 486+j*5)], 4, .16+.05*(j % 2), (.3, 1, .8), clip=m) for j in range(5)]
    b.brush([(886,480),(800,475),(716,480)], 7, .90, dry=.7, tooth=.5)
    b.brush([(896,514),(800,519),(716,514)], 7, .86, dry=.8, tooth=.5)
    put(b, badger_dry, 556, 494, 1.06)
    heap(b, 820, 508, 90, 24)
    under(b, 226, 498, 230)
    with mirror(b):
        put(b, round_up, 960-160, 494, 1.3, a=-.20, legs=((-92, 0), (-44, 2)), shoot=(1, -.55), dirt=7)
    b.v = (1., 0., 0.)
    g = GR(5)
    old = STIFF[0]
    STIFF[0] = 0.
    B = (270, 408)
    # one thick tuft, taut like a rope: it comes out of the back of the long one, and its ends hang out on the other side of the beak
    for j in range(9):
        o = j/8-.5
        b.pen([(B[0]-4, B[1]+2), (B[0]-16+o*16, B[1]+18), (B[0]-16+o*44, B[1]+40+g.uniform(-6, 12))], 6.5, (.80, .62, .30)[j % 3], (1, .9, .1),
                shake=.2)
    T = [(B[0]-4,B[1]-7),(B[0]+60,B[1]-7),(420,404),(500,396),(560,402,1),(540,446),(470,442),(390,432),(B[0]+60,B[1]+13),(B[0]-4,B[1]+9)]
    tm = mass(b, T, .46, 6, 8, 8, .05)
    for j in range(20):
        o = j/19-.5
        b.pen([(B[0]-4, B[1]+1+o*12), (B[0]+62, B[1]+3+o*20), (400, 418+o*30), (486+g.normal()*16, 420+o*42), (548+g.normal()*14, 428+o*40)],
                g.uniform(4, 7), (.82, .70, .88, .34)[j % 4], (.9, 1, 1, .9, .1), shake=.15)
    for s_ in (0, 5):
        Q = T[:5] if not s_ else T[5:]
        ink(b, Q, 4.4, closed=False, side=-1. if not s_ else 1., over=2, holes=0, thin=.6)
    STIFF[0] = old
    up = [(226,392,1),(252,394),(282,404),(296,414,1),(270,411),(232,409)]
    lo = [(232,411),(262,416),(284,420,1),(258,428),(234,426)]
    [(mass(b, q, v, 10, 2, 4, .03), ink(b, q, 3.4, over=2, holes=0)) for q, v in ((lo, .13), (up, .24))]
    return b


def d3():
    """From the ground: the small one is large, and above it she gets up with both of them in her arms"""
    b = Board(seed=33)
    sky(b, 430, .84, .50, n=3, glow=(470, 400, 330, 150))
    ground(b, 436, .24, .46, 22, fire=(70, 430))
    cracks(b, 436, 46, 480, 46, 7, .12, near=70)
    crumbs(b, 44, (0, 960, 10, 410), (14, 46), (-1, .05))
    old = STIFF[0]
    under(b, 640, 506, 330, .08)
    # her coat: the wind has it and blows it ahead on both sides of her
    for P, v in (([(700,304,1),(640,326),(580,330),(520,316),(462,326,1),(492,338),(470,352,1),(540,356),(610,372),(680,372)], COAT-.05),
            ([(710,312,1),(660,350),(610,366),(560,366),(500,384,1),(532,392),(516,412,1),(580,404),(640,410),(700,386)], COAT-.02)):
        form(b, P, v, 8, 8, 10, .04, 4)
    b.pen([(516,321),(466,328),(493,338),(476,350)], 2.4, .40, (.2, 1, .6, .8))
    b.pen([(560,370),(506,385),(533,393),(520,409)], 2.4, .40, (.2, 1, .6, .8))
    # the leg behind pushes, the one in front carries
    tube(b, [(690,318),(730,384),(722,414),(742,446),(766,488)], [72, 68, 58, 42, 44, 38, 29], TROU, 5, .20, .04, 2)
    form(b, [(742,462,1),(776,470),(796,492),(800,512,1),(764,514),(730,500,1),(736,480)], BOOT, 20, 5, 10, .03, 4.5)
    b.pen([(700,398),(714,410),(736,412)], 3, INK, (.1, 1, .3))
    b.pen([(706,386),(722,398),(740,400)], 2.4, .34, (.1, 1, .2))
    tube(b, [(676,314),(610,352),(566,384),(574,430),(584,474)], [74, 68, 58, 52, 46, 38, 33], TROU+.05, 5, .30, .05, 2)
    form(b, [(558,442,1),(608,442,1),(612,486),(616,514,1),(500,514,1),(512,492),(548,478)], BOOT+.02, 95, 6, 11, .04, 4.5,
            hi=[([(566,452),(562,484),(530,500)], 6, .28)])
    b.brush([(558,446),(584,452),(610,446)], 8, .24, dry=.3)
    [b.pen([(552-j*5, 462+j*12), (574-j*4, 468+j*12)], 2.8, .60, (.6, 1, .6)) for j in range(3)]
    kn = [(548,372),(576,358),(594,378),(578,404),(552,402)]
    mass(b, kn, .24, 10, 3, 8, .04)
    [b.pen(P, 2.2, .5, (1, 1)) for P in ([(544,382),(554,384)], [(556,404),(561,396)], [(572,354),(575,364)], [(590,372),(598,370)])]
    sk = [(720,300,1),(680,292),(636,306),(604,308,1),(612,328),(590,342,1),(618,354),(614,378,1),(660,378),(706,360),(730,334)]
    form(b, sk, COAT+.05, 8, 8, 11, .04, 4)
    b.pen([(606,314),(616,328),(598,342),(622,354),(618,374)], 2.6, .42, (.5, 1, .6, .5))
    STIFF[0] = .1
    # the far arm and its hand, which holds them from the front
    arm(b, (596,186), (516,240), (494,290), 34, SKIN-.05, line=4)
    mass(b, [(556,150),(566,172),(592,192),(634,176),(634,146),(606,128)], SKIN-.14, 80, 4, 12, .03)
    STIFF[0] = old
    to = [(576,166),(604,190),(638,148,1),(672,170),(700,214),(716,262),(722,312,1),(680,328),(624,318,1),(616,272),(592,236),(566,206,1)]
    form(b, to, COAT, 62, 16, 14, .04, 5.2, hi=[([(578,188),(606,232),(624,284)], 6, .32)], lo=[([(684,220),(702,264),(708,306)], 20, .06)])
    b.brush([(620,300),(668,306),(722,290)], 10, .34, dry=.3)
    b.pen([(618,308),(668,314),(724,299)], 3.2, INK, (.3, 1, 1))
    b.brush([(574,168),(604,190),(636,154)], 6, .42, dry=.3)
    [b.pen(P, 3.2, INK, (1, .8, .1)) for P in ([(648,292),(658,266),(690,248)], [(700,286),(684,262),(676,244)])]
    face34(b, .235, (588,158), -.42, hat=True)
    plait(b, [(628,142),(640,180),(600,196),(530,176),(478,190),(420,178)], 21)
    STIFF[0] = .1
    hat3(b, (566,86), -.36, .84, .15, (0, 6), 4.2)
    # both of them in front of her chest, out of the wind
    with mirror(b):
        put(b, badger_dry, 960-556, 264, .50)
    b.v = (1., 0., 0.)
    b.fill(gaussian_filter(b.mask([(480,240),(640,240),(640,262),(480,262)]), 8)*.5, .08)
    put(b, kit_dry, 552, 336, .52, tail=False)
    b.v = (1., 0., 0.)
    arm(b, (652,196), (684,318), (572,336), 42, SKIN, line=4.8)
    form(b, [(608,318,1),(614,350,1),(566,360),(512,350),(488,324),(520,318)], GLOVE, 5, 4, 9, .03, 4)
    R = lambda P: rot(P, 1., 0, (0, 0))
    [fing(b, R, [(516, 330+j*8), (484-j*2, 312+j*8), (480+j*4, 282+j*10)], 12.5, GLOVE+.02, 2.8, 5+j, .48) for j in (2, 1, 0)]
    STIFF[0] = old
    # the far hand lies over the back of the long one and holds it to her
    arm(b, (604,196), (540,212), (560,228), 30, SKIN-.05, line=3.6) if 0 else None
    form(b, [(632,206),(606,204),(588,214),(588,232),(612,238),(636,228)], SKIN-.02, 0, 3, 7, .03, 3.4, .8)
    [fing(b, lambda P: P, [(600, 210+j*8), (574-j, 210+j*9), (556+j*3, 222+j*9)], 11, SKIN+.01, 2.6, 3+j) for j in range(3)]
    # the small one in front of her boots looks up at her
    under(b, 250, 520, 230, .07)
    with mirror(b):
        put(b, round_up, 960-232, 516, 1.5, a=.42, legs=((-34, 0), (18, 2)), shoot=(.9, -.7), dirt=3)
    b.v = (1., 0., 0.)
    crumbs(b, 6, (0, 420, 20, 480), (18, 50), (-1, .05))
    return b


def d4():
    """Nothing but lake and sky, and how far it still is"""
    b = Board(seed=34)
    sky(b, 330, .86, .50, n=9, glow=(190, 318, 420, 90))
    ground(b, 330, .26, .50, 30, fire=(84, 322))
    cracks(b, 330, 58, 480, 50, 7, .14, near=70)
    yy, xx = np.mgrid[0:H*S, 0:W*S]/S
    b.p.im[:] += (.30*np.exp(-(((xx-84)/46)**2+((yy-322)/17)**2)))[..., None]
    b.p.im[:] = np.minimum(b.p.im, 1)
    [mass(b, [(x-w,326,1),(x-w*.9,317,1),(x,309),(x+w*.9,317,1),(x+w,326,1)], .12, 0, 2, 3, .02) for x, w in ((46, 17), (122, 20))]
    b.brush([(81,321),(87,319)], 7, 1., dry=0, tooth=0)
    crumbs(b, 90, (0, 960, 6, 500), (20, 74), (-1, .045))
    [(b.brush([(744+j*28, 404+j*9+(j % 2)*7), (754+j*29, 405+j*9+(j % 2)*7)], 5+j*.5, .14, dry=.1),
            b.brush([(744+j*28, 408+j*9+(j % 2)*7), (754+j*29, 409+j*9+(j % 2)*7)], 1.6, .62, dry=.3)) for j in range(8)]
    x, y, k = 690, 398, 1.72
    under(b, x-4, y+2, 130, .07)
    her(b, x, y, k, hip=(4, -45), neck=(-9, -72), arms=(((-8, -58), (-20, -54)), None), legs=(((6, -26), (20, -7)), ((-10, -26), (-15, 0))),
            foot=(-1, -1), bow=-.34, hat=.06, tails=1.5, plaits=1.25)
    put(b, kit_dry, x-20*k, y-45*k, .10*k, tail=False)
    with mirror(b):
        put(b, badger_dry, 960-(x-20*k), y-57*k, .105*k)
    b.v = (1., 0., 0.)
    tube(b, [(x-3*k, y-66*k), (x+2*k, y-51*k), (x-10*k, y-44*k), (x-24*k, y-46*k)], [8*k, 7*k, 6*k, 4.5*k], SKIN, 2.4)
    form(b, [(x-31*k, y-51*k), (x-24*k, y-50*k), (x-18*k, y-46*k), (x-24*k, y-42*k), (x-31*k, y-45*k)], GLOVE, 80, 2, 2*k, .03, 2, .6)
    under(b, 610, 403, 50, .08)
    put(b, round_up, 612, 401, .29, a=-.12, legs=((-40, -8), (22, 0)), shoot=(-1, -.35))
    return b


def camp(b, hz=330, lo=.66, hi=.40):
    """The land behind the camp at night: the sky is still the brighter part"""
    sky(b, hz+20, lo, hi, 5)
    ground(b, hz, .30, .36, 26, hills=True)
    cracks(b, hz, 90, 480, 60, 5, .16, near=110)


def d5():
    """She holds the empty bottle upside down. In the door stands Fenna with her cup"""
    b = Board(seed=36)
    camp(b)
    house(b)
    blaze(b, 356, 440, .86)
    glow(b, [(300,470),(640,470),(640,540),(300,540)], .80, .5, 30)
    fenna2(b, 128, 462, 3.25, look=1.2)
    under(b, 800, 522, 300, .07)
    under(b, 540, 512, 200, .10)
    put(b, kit_dry, 462, 486, .52)
    put(b, badger_dry, 566, 512, .56)
    with scaled(b, .80, 210, 102):
        kneeling(b, ((590,322),(508,286)), ((540,330),(462,398)), bow=-.30, tails=.1)
        cuff(b, (590,322), (508,286))
        STIFF[0] = .3
        bottle(b, (462,310), 2.75, 1.22)
        fist(b, (474,280), -.35, 25, GLOVE+.03, 3)
        STIFF[0] = .5
    with scaled(b, .80, 210, 102):
        form(b, [(480,384),(464,382),(446,396),(434,412),(450,420),(474,410)], SKIN, 30, 3, 6, .03, 3, .6)
    b.v = (1., 0., 0.)
    return b


def fireside(b, hz=300):
    """Down beside the fire. Its light comes from the left"""
    sky(b, hz+30, .56, .34, 5)
    ground(b, hz, .36, .30, 24, hills=True)
    cracks(b, hz, 90, 480, 60, 5, .16, near=110)
    glow(b, [(-80,-40),(190,-40),(260,300),(240,620),(-80,620)], .97, .95, 95)
    glow(b, [(0,420),(800,430),(820,560),(0,560)], .74, .6, 50)


def d6():
    b = Board(seed=37)
    sky(b, 560, .44, .32, 4)
    glow(b, [(-80,-60),(330,-60),(300,620),(-80,620)], .95, .95, 110)
    K = 2.35
    put(b, kit_dry, 668, 556, K, hands='open', v=.46, tip=.10)
    bw = (668-12*K, 556-40*K)
    b.fill(b.mask([(bw[0]+np.cos(t)*140*K/2.55, bw[1]+10+np.sin(t)*25*K/2.55) for t in np.linspace(0, 6.28, 24)[:-1]]), WATER)
    [b.pen([(bw[0]-50+np.cos(t)*r, bw[1]+8+np.sin(t)*r*.2) for t in np.linspace(a0, a0+2.2, 8)], 3, .97, (.1, 1, .1)) for r,
            a0 in ((34, 2.4), (60, 2.9), (52, 5.9))]
    fenna2(b, 92, 634, 8.6, look=1.5, down_=.55, cup=False, v=.52)
    c, A, k = (404, 312), 2.02, .94
    R = lambda P: rot(P, k, A, c)
    lp = R([(46,-64)])[0]
    X = bw[0]-56
    Y = bw[1]+6
    b.pen([(lp[0]-16, lp[1]-8), (lp[0]+14, lp[1]+3), (X-6, lp[1]+42), (X, Y)], 17, WATER, (1, 1, .8, .9))
    b.pen([(lp[0]+2, lp[1]), (lp[0]+20, lp[1]+9), (X-4, lp[1]+52), (X-2, Y-8)], 4, .97, (.3, 1, .3))
    [b.pen([(X+dx, Y), (X+dx*1.8, Y-22+abs(dx)*.3)], 4, .95, (1, .3)) for dx in (-22, -11, 12, 26)]
    [b.brush([(X+dx, Y-dy), (X+dx+1, Y-dy+4)], 6, WATER, dry=0) for dx, dy in ((34, 34), (52, 22))]
    cup_hands(b, c, A, k, rise=.34)
    return b


def d7():
    b = Board(seed=38)
    fireside(b)
    under(b, 620, 504, 330, .08)
    # Fenna stands there in her blanket, and the cup hangs empty in her hands
    fenna2(b, 104, 502, 6.1, look=1.4, down_=.5, cup=False, v=.56)
    bl = [] if 1 else [(-20,-20,1),(150,-20,1),(176,120),(196,300),(216,478,1),(150,500),(100,482,1),(40,500),(-20,486,1)]
    put(b, kit_, 716, 492, 1.14, look=-9, v=.36, tip=-.10)
    put(b, badger, 396, 506, 1.0, head=(-70,-92), ha=.16, green=.30, grass=.82, tail=(158,-112))
    with mirror(b):
        pass
    b.v = (1., 0., 0.)
    put(b, round_up, 524, 356, .78, a=-.10, legs=((-34, -8), (10, 2)), wing=-1.0, shoot=(.6, -1), open_=True)
    cup_hands(b, (240, 272), 2.05, .58, empty=True, line=3.6, rise=.30)
    b.brush([(279, 312), (279, 319)], 6, WATER, dry=0)
    return b


def d8():
    b = Board(seed=39)
    fireside(b, 330)
    under(b, 640, 512, 420, .08)
    stool(b, 806, 486, 8)
    jar(b, 596, 510, 6.2)
    under(b, 320, 506, 190, .10)
    g = GR(4)
    with mirror(b):
        put(b, round_up, 960-332, 500-72, 1.62, a=-.66, legs=((-26, 42), (14, 44)), shoot=(-.9, -.55), v=.48)
    # the hollow on its crown, tipped until it runs over
    b.v = (1., 0., 0.)
    D = (411, 200)
    E = lambda rx, ry: rot([(np.cos(t)*rx, np.sin(t)*ry) for t in np.linspace(0, 6.28, 18)[:-1]], 1., .50, D)
    mass(b, E(31, 13), .70, 30, 3, 6, .04)
    ink(b, E(31, 13), 3, over=0)
    b.fill(b.mask(E(24, 9)), .06)
    b.fill(b.mask(E(23, 8)), WATER)
    down(b, rot([(-34,4),(34,4),(30,18),(-30,18)], 1., .5, D), 26, .62, lambda x, y: (.5, 1), l=(14, 26), w=(3, 5), seed=3, out=1.)
    b.pen([(438,216),(456,222),(478,214),(498,222),(508,240)], 6, WATER, (.8, 1, .8, .6, .2)) if 0 else b.pen([(430,214),(447,222),(456,240)], 7,
            WATER, (1, 1, .5))
    [b.pen([(x, y), (x+2, y+h)], w, WATER, (.35, 1, .8)) for x, y, w,
            h in ((520, 196, 9, 16), (538, 224, 8, 13), (508, 232, 7, 12), (556, 206, 7, 12))]
    [b.brush([(x-7, y), (x+9, y+1)], 13, (.34, .60, .78), dry=.2) for x, y in ((540, 272), (572, 262), (556, 286))]
    return b


def d9():
    """Small, side by side and from behind. All the rest is dark"""
    b = Board(seed=41)
    yy, xx = np.mgrid[0:H*S, 0:W*S]/S
    b.p.im[:] = (.035+.17*np.clip(yy/430, 0, 1)**2.2)[..., None]
    g = b.g
    [b.brush([(x+l*.4, y-8), (x, y), (x-l*.6, y+6)], w, .05+.13*(y/430)**2+g.normal()*.012, dry=.95, tooth=.55, press=(1, 1, .3)) for x, y, l,
            w in zip(g.uniform(0, 960, 16), g.uniform(0, 400, 16), g.uniform(300, 800, 16), g.uniform(14, 40, 16))]
    ground(b, 424, .58, .07, 30, hills=False)
    glow(b, [(250,500),(760,500),(900,640),(100,640)], .96, .9, 36)
    cracks(b, 424, 50, 480, 46, 7, .10, near=66)
    m = b.mask([(-9,430),(-9,418),(200,414),(470,419),(700,413),(970,418),(970,430)])
    b.fill(gaussian_filter(m, 1.5), .03)
    # the fire is behind us: their shadows go out into the dark
    for x0, x1, w in ((384, 398, 30), (472, 474, 40), (584, 572, 26)):
        b.fill(gaussian_filter(b.mask([(x0-w,494),(x0+w,494),(x1+w*.5,428),(x1-w*.5,428)]), 4)*.75, .04)
    jar(b, 384, 496, 1.75)
    stool(b, 473, 496, 2.5)
    her(b, 473, 530, 2.15, hip=(0, -38), neck=(-1, -66), look='back', back=True, arms=(((-12, -50), (-7, -38)), ((12, -50), (8, -38))), legs=None,
            wind=-1, sit=True, plaits=0, bow=.05)
    put(b, round_back, 584, 496, .40, shoot=(.35, -1))
    [b.brush([(x, y), (x-l, y+2)], 2, .30, dry=.3) for x, y, l in zip(g.uniform(200, 940, 12), g.uniform(60, 400, 12), g.uniform(14, 40, 12))]
    return b
