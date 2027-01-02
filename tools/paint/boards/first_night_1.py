"""The first night, part 1: somebody is digging. docs/boards/first-night.md"""
from figures import *


def s1():
    """The camp at the left edge, and she stands where its light ends"""
    b = Board(seed=51)
    lake(b, 352, .72, .36, (250, 340, 300, 130), n=8)
    yy, xx = np.mgrid[0:H*S, 0:W*S]/S
    b.p.im[:] *= (1-.55*np.clip((xx-480)/480, 0, 1)**1.2)[..., None]
    with scaled(b, .62, -40, 196):
        house(b, ridge=True)
    blaze(b, 262, 462, .42, .45)
    glow(b, [(120,440),(420,440),(480,520),(80,520)], .66, .5, 30)
    dog(b, 196, 500, 1.9)
    stool(b, 344, 482, 1.9)
    jar(b, 398, 488, 1.9)
    under(b, 560, 492, 170, .05)
    with mirror(b):
        her(b, 960-556, 490, 3.0, hip=(4, -45), neck=(-10, -71), legs=(((12, -26), (22, -3)), ((-10, -27), (-9, 0))),
                arms=(((-4, -56), (-16, -50)), ((-30, -66), (-31, -88))), foot=(-1, -1), bow=-.06, hat=-.06, wind=1, tails=1.6, plaits=1.2,
                hold='hat', awake=True)
    b.v = (1., 0., 0.)
    clods(b, 872, 350, 16, .17, (-.5, -1), v=(.04, .55))
    mass(b, [(858,354,1),(864,343),(878,338),(894,344),(902,354,1)], .05, 0, 2, 4, .02)
    crumbs(b, 40, (440, 960, 10, 520), (18, 56), (-1, .05), v=(.62, .06))
    return b


def s2():
    """She sees them from behind: one digs, and the other drinks"""
    b = Board(seed=52)
    lake(b, 300, .86, .54, (620, 290, 360, 110))
    crumbs(b, 20, (0, 960, 10, 280), (16, 50), (-1, .05))
    under(b, 560, 462, 330, .06)
    under(b, 872, 392, 190, .08)
    mass(b, [(700,400),(752,390),(812,392),(850,402),(806,414),(736,415)], .07, 0, 5, 9, .03)
    b.brush([(728,402),(768,398),(806,402)], 6, .74, dry=.3)
    put(b, hill, 890, 392, .80, pose='drinks', way=(-.9, -.3))
    drops_to(b, (772, 404), (836, 352), (758, 344), 4, 6.2)
    ho = [(600,462),(650,448),(716,446),(770,456),(788,468),(730,482),(650,482)]
    mass(b, ho, .03, 0, 6, 12, .01)
    mass(b, [(764,452),(800,436),(836,448),(852,468),(810,476),(780,470)], .24, 0, 6, 9, .08)
    with mirror(b):
        put(b, hill, 960-572, 462, 1.22, pose='digs', hollow=False, way=(.9, -.35))
    b.v = (1., 0., 0.)
    b.pen([(600,464),(660,480),(730,482),(788,468)], 7, .62, (.3, 1, 1, .3))
    # the earth flies out behind it in a high arc, and the wind takes the finest of it along
    for x, y, r, m in ((452, 340, 26, .55), (418, 272, 32, .5), (376, 222, 36, .42), (326, 206, 38, .3)):
        q = gaussian_filter(b.mask([(x+np.cos(t)*r*1.2, y+np.sin(t)*r) for t in np.linspace(0, 5.6, 9)]), 20)
        b.fill(q*m, .10)
    spray(b, 474, 380, 210, -112, -262, 1.15, 1.05, 4, v=(.03, .05, .08, .20), wide=.16)
    # she is down on one knee behind the old boat, and only her hat and her eyes are above it
    with mirror(b):
        her(b, 960-126, 540, 4.9, hip=(10, -24), neck=(-9, -52), legs=(((-10, -24), (-4, 0)), ((-8, -22), (8, 0))),
                arms=(((-19, -36), (-27, -31)), ((-11, -33), (-20, -28))), bow=-.02, wind=1, plaits=.9, awake=True)
    b.v = (1., 0., 0.)
    oldboat(b)
    return b


def s3():
    """Down in the hole with them. All round us is its edge, and over the edge leans the hill"""
    b = Board(seed=54)
    sky(b, 420, .90, .62, 5, (300, 250, 300, 130))
    crumbs(b, 14, (60, 900, 60, 240), (16, 40), (-1, .05))
    bk = [(40,330),(180,296),(360,304),(520,290),(700,302),(900,288),(960,330),(960,560),(0,560)]
    mass(b, bk, .15, 80, 16, 26, .03)
    b.pen([(40,326),(180,296),(360,304),(520,290),(700,302),(920,290)], 20, .74, (1, 1, 1, 1))
    put(b, hill, 560, 318, 2.25, pose='rests', hollow=False, l=24, n=560, v=.10)
    E, _ = mouth(b, (500, 186), 92, 84, .1)
    [b.pen([(x, 322), (x+dx*.5, 350), (x+dx, 380+dy)], 8, .05, (1, .7, .1)) for x, dx,
            dy in ((330, -14, 6), (420, 12, 26), (520, -10, 10), (640, 18, 30), (730, 8, 0))]
    # the near edge: torn clay with roots, which closes the picture on all sides
    yy, xx = np.mgrid[0:H*S, 0:W*S]/S
    op = [(66,300),(70,190),(130,100),(250,44),(420,22),(600,20),(760,48),(868,120),(906,210),(900,310),(860,440),(700,560),(260,560),(110,440)]
    g = GR(5)
    op = [(x+g.normal()*9, y+g.normal()*9) for x, y in op]
    im = 1-b.mask(op)
    ri = 1-b.mask([(480+(x-480)*.965, 300+(y-300)*.945) for x, y in op])
    b.fill(ri, .60)
    b.fill(im, .055)
    [b.brush([(x, y), (x+30, y+20)], 26, .09, clip=im, dry=.9, tooth=.6) for x, y in zip(g.uniform(0, 960, 50), g.uniform(0, 540, 50))]
    ink(b, [(480+(x-480)*.965, 300+(y-300)*.945) for x, y in op], 4, over=0)
    for t in np.linspace(0, 1, 15):
        i = t*(len(op)-1)
        a_, c_ = op[int(i)], op[min(int(i)+1, len(op)-1)]
        x, y = a_[0]+(c_[0]-a_[0])*(i % 1), a_[1]+(c_[1]-a_[1])*(i % 1)
        d = np.array((480-x, 300-y))
        d = d/np.hypot(*d)*g.uniform(26, 60)
        y < 420 and b.pen([(x, y), (x+d[0]*.6+6, y+d[1]*.4+10), (x+d[0], y+d[1]*.6+26)], 7, .06, (1, .7, .1))
    fl = [(170,446),(300,430),(660,430),(800,450),(720,556),(250,556)]
    b.fill(gaussian_filter(b.mask(fl), 26)*(1-im)*.9, .46)
    under(b, 480, 524, 560, .05)
    put(b, kit_, 308, 518, .98, look=10, v=.34, tail=False)
    put(b, badger, 512, 520, .92, fright=True, head=(-72,-86), ha=.26, l=60, tail=(146,-176))
    put(b, round_up, 716, 516, 1.02, a=.42, legs=((-24, 0), (22, 2)), wing=-1.0, shoot=(.4, -1), open_=True)
    return b


def s4():
    """The hollow comes down over its lap, and the water lets go of its hands"""
    b = Board(seed=55)
    sky(b, 560, .60, .40, 4)
    glow(b, [(-60,40),(420,40),(420,560),(-60,560)], .74, .6, 90)
    K = 2.45
    put(b, kit_, 300, 566, K, look=12, v=.36, tail=False, tip=-.16, away=(-14, 0))
    tp = [(470,-40),(430,60),(420,170),(470,290),(560,372),(690,404),(840,392),(1000,330),(1000,-40)]
    turf(b, tp, 520, 62, .10, (-.7, .7), 6, 8)
    E, i = mouth(b, (654, 196), 196, 150, .42, w=26, roots=9, seed=8)
    g = GR(3)
    for j in range(13):
        t = (j+.5)/13
        p0 = np.array((292+g.normal()*40, 452.))
        p1 = np.array((640., 210.))
        c = np.array((330., 262.))
        q = lambda t: (1-t)**2*p0+2*t*(1-t)*c+t*t*p1
        A, B = q(t), q(min(t+.035, 1))
        d = (B-A)/(np.hypot(*(B-A))+1e-6)
        r = 9.5*(1.15-.5*t)*g.uniform(.8, 1.2)
        b.pen([tuple(A-d*r*2.3), tuple(A-d*r*.8), tuple(A)], r*1.3, WATER, (.1, .7, 1), shake=.1)
        b.brush([tuple(A+(-r*.25, -r*.1)), tuple(A+(-r*.15, -r*.1))], r*.36, .97, dry=0, tooth=0)
    [b.pen([(x, y), (x-20, y+34), (x-10+dx, y+70)], 11, .05, (1, .7, .1)) for x, y,
            dx in ((500, 322, -14), (580, 378, 6), (690, 408, -16), (800, 400, 8))]
    return b
SPOT = dict(flat=(112, 448), long=(372, 478), round=(614, 446))


def s5():
    b = Board(seed=56)
    shore(b)
    [under(b, x, y+6, w, .07) for (x, y), w in zip(SPOT.values(), (150, 230, 80))]
    under(b, 930, 476, 260, .05)
    put(b, hill, 1004, 472, 1.66, pose='hunts', hollow=False, way=(-.9, -.35), n=480)
    mouth(b, (828, 348), 78, 58, -.95, w=13, seed=5, roots=6)
    [b.pen([(x, y), (x-12, y+22), (x-6+dx, y+44)], 7, .05, (1, .7, .1)) for x, y, dx in ((820, 414, -10), (852, 432, 4), (886, 446, -6))]
    put(b, kit_, SPOT['flat'][0], SPOT['flat'][1]-12, .78, a=-.26, stand=34, strides=((-104, -6), (70, -14)), look=-10, v=.35, away=(-8, 0))
    put(b, badger, SPOT['long'][0]+10, SPOT['long'][1]-16, .80, a=-.07, legs=((-168, -18), (-120, -2), (128, -8), (176, -24)), head=(-92,-82), ha=.0,
            l=62, tail=(190,-104), way=(.75, .25))
    put(b, round_up, SPOT['round'][0], SPOT['round'][1]-62, .86, a=-.34, legs=((-62, 2), (56, 34)), wing=-1.15, shoot=(1, -.45), open_=True)
    # the water slops out behind it, and the dust stays where their feet have been
    [b.pen([(x+12, y-3), (x+4, y-1), (x, y)], r, WATER, (.1, .7, 1)) for x, y, r in ((172, 262, 8), (192, 250, 6), (206, 268, 5), (184, 286, 6))]
    for x0, y0 in ((206, 446), (520, 474), (676, 440)):
        for j in range(3):
            r = 11+6*j
            q = gaussian_filter(b.mask([(x0+j*15+np.cos(t)*r*1.2, y0-5-j*4+np.sin(t)*r*.6) for t in np.linspace(0, 5.6, 9)]), 7)
            b.fill(q*(.72-.2*j), .82)
    return b


def s9():
    b = Board(seed=56)
    shore(b, 64)
    [under(b, x+10, y+4, w, .07) for (x, y), w in zip(SPOT.values(), (210, 250, 130))]
    put(b, kit_dry, *SPOT['flat'], .80, v=.42)
    put(b, badger_dry, SPOT['long'][0]-6, SPOT['long'][1], .80)
    put(b, chick2, SPOT['round'][0]+10, SPOT['round'][1]+4, .72, v=.40)
    [dust(b, x, y, 110, 40, (-1, -.12), seed=x, v=(.95, .10, .7), veil=2) for x, y in ((150, 440), (390, 456), (600, 430))]
    return b


def s6():
    b = Board(seed=57)
    lake(b, 318, .88, .54, (700, 310, 340, 110), eye=64)
    with mirror(b):
        under(b, 960-214, 470, 230, .05)
        her(b, 960-208, 468, 3.75, hip=(2, -39), neck=(-21, -59), legs=(((17, -25), (38, -9)), ((-18, -27), (-18, 0))),
                arms=(((-4, -42), (12, -36)), ((-40, -57), (-57, -46))), foot=(-1, -1), bow=-.10, hat=.02, wind=1, tails=1.9, plaits=1.25, awake=True)
        under(b, 960-540, 404, 220, .06)
        put(b, hill, 960-540, 398, .98, pose='stumbles', way=(.9, -.3))
        under(b, 960-742, 358, 150, .07)
        put(b, hill, 960-742, 354, .66, pose='runs', way=(.9, -.3))
    b.v = (1., 0., 0.)
    [dust(b, x, y, 80, 20, (-1, -.14), seed=int(x), veil=2) for x, y in ((450, 400), (676, 356))]
    # the stone hits far out on the right, and the dust jumps up
    for x, y, r, m in ((846, 352, 20, .8), (862, 334, 26, .7), (846, 318, 22, .45)):
        q = gaussian_filter(b.mask([(x+np.cos(t)*r*1.3, y+np.sin(t)*r*.8) for t in np.linspace(0, 5.6, 9)]), 9)
        b.fill(q*m, .93)
    spray(b, 852, 350, 22, 10, -46, .7, 1.4, 6)
    P = [(896,280),(908,264,1),(928,262),(942,276,1),(938,294),(918,302,1),(900,296)]
    form(b, P, .22, 20, 4, 9, .04, 4, hi=[([(906,276),(924,268)], 6, .62)])
    [b.pen([(x, y), (x+18, y-20)], 4, .96, (.1, 1)) for x, y in ((866, 318), (880, 326), (872, 300))]
    crumbs(b, 22, (0, 960, 6, 300), (16, 50), (-1, .05))
    return b


def s7():
    """Past her. It has no face, only a hollow, and it stands right in front of her"""
    b = Board(seed=59)
    lake(b, 300, .88, .56, (300, 290, 320, 110))
    under(b, 660, 470, 520, .04)
    put(b, hill, 668, 458, 2.45, pose='rests', hollow=False, l=24, n=640, v=.09)
    mouth(b, (560, 262), 104, 112, .05, w=17, seed=5, roots=8)
    with mirror(b):
        under(b, 960-290, 522, 300, .05)
        her(b, 960-292, 520, 4.7, hip=(4, -42), neck=(-5, -70), look='back', back=True, legs=(((-15, -24), (-22, -2)), ((15, -22), (24, 0))),
                arms=(((12, -56), (22, -46)), ((-18, -58), (-27, -68))), foot=(-1, 1), wind=1, tails=1.7)
    b.v = (1., 0., 0.)
    h = (292+27*4.7, 520-68*4.7)
    blade(b, h, (h[0]+96, h[1]-78), 22)
    STIFF[0] = .3
    fist(b, (h[0]+4, h[1]-2), .9, 20, GLOVE+.02, 2.6)
    STIFF[0] = .5
    put(b, round_up, 62, 472, .60, shoot=(-.6, -1), wing=-.9, open_=True)
    with mirror(b):
        put(b, badger, 960-64, 536, .62, fright=True, tail=(146,-176), l=56)
    b.v = (1., 0., 0.)
    put(b, kit_, 172, 546, .60, v=.34, look=10, tail=False)
    crumbs(b, 22, (0, 960, 8, 290), (16, 50), (-1, .05))
    return b


def s8():
    b = Board(seed=60)
    lake(b, 300, .88, .52, (420, 290, 340, 120))
    with mirror(b):
        under(b, 960-832, 344, 150, .07)
        put(b, hill, 960-832, 340, .66, pose='runs', way=(.9, -.3), v=.12)
    b.v = (1., 0., 0.)
    dust(b, 770, 342, 80, 20, (-1, -.14), seed=3)
    under(b, 450, 500, 640, .05)
    g = GR(8)
    P = [(150,500,1),(206,446),(300,420,1),(380,372),(480,352,1),(570,380),(650,424,1),(742,456),(790,500,1),(600,514),(300,514)]
    mass(b, P, .13, 20, 18, 26, .04)
    for j in range(34):
        # earth breaks as it likes: a few large clods, and many small ones
        t = g.random()
        x = 170+600*t
        y = 504-118*np.sin(np.pi*t)*g.uniform(.0, .95)
        r = 9+44*g.random()**3.2
        n_ = int(g.integers(4, 9))
        A = np.sort(g.uniform(0, 2*np.pi, n_))
        A = A+np.linspace(0, 2*np.pi, n_, endpoint=False)
        A = A/2
        e = g.uniform(.45, .8)
        ro = g.uniform(-.5, .5)
        q = [(x+(np.cos(a)*np.cos(ro)-np.sin(a)*e*np.sin(ro))*r*f, y+(np.cos(a)*np.sin(ro)+np.sin(a)*e*np.cos(ro))*r*f)+((1,
                ) if g.random() < .6 else ()) for a, f in zip(A, g.uniform(.55, 1.3, n_))]
        v_ = g.choice((.15, .22, .30, .62), p=(.35, .3, .25, .1))
        form(b, q, v_, 20, 4, 9, .06, 3.4)
        r > 24 and b.brush([(x-r*.5, y-r*.3*e), (x+r*.3, y-r*.45*e)], r*.18, v_+.16, dry=.7)
    [b.brush([(x, y), (x+4, y+1)], g.uniform(3, 8), g.choice((.08, .14, .5)), dry=.2) for x,
            y in zip(g.uniform(110, 860, 46), g.uniform(486, 526, 46))]
    for c, w in (((330, 424), 130), ((520, 380), 150), ((640, 452), 120), ((240, 470), 90)):
        blades(b, [(c[0]-w*.5, c[1]), (c[0]-w*.3, c[1]-18), (c[0]+w*.3, c[1]-20), (c[0]+w*.5, c[1]+4), (c[0], c[1]+14)], 70, 46, 6, .34, lambda x,
                y: (-1, -.35), int(c[0]), .25, dark=.16)
    [b.pen([(x, y), (x+28*s_, y-30), (x+38*s_, y-74+dy)], 9, .05, (1, .7, .2)) for x, y, s_,
            dy in ((230, 452, -1, 0), (610, 420, 1, 10), (720, 470, 1, 20), (430, 380, -1, 20))]
    # it breathes: a small dark mouth is left, and out of it come short puffs of dust, which the wind takes along
    # what is left of its hollow: the pale rim has burst, and a piece of it lies further down
    o = [(404,388,1),(424,362),(446,352,1),(470,342),(500,340,1),(530,350),(548,372,1),(540,392),(508,402,1),(470,404),(430,402,1)]
    mass(b, o, .70, 0, 4, 9, .07)
    ink(b, o, 5, over=3)
    cr = [(424,386,1),(438,368),(458,362,1),(486,354),(512,360,1),(528,374),(512,388,1),(476,392),(444,392,1)]
    mass(b, cr, .015, 0, 2, 6, .01)
    b.fill(b.mask([(520,338),(542,344),(530,372),(512,366)]), .13)
    b.fill(b.mask([(428,400),(452,392),(462,410),(436,412)]), .13)
    for q, t in (([(620,452,1),(650,436),(690,440,1),(716,462),(704,470,1),(676,456),(648,458,1),(630,470)], 5),
            ([(262,470,1),(288,450),(318,452,1),(326,464,1),(296,466),(276,482,1)], 5)):
        mass(b, q, .70, 0, 3, 7, .07)
        ink(b, q, t, over=3)
    for x, y, r, m in ((470, 338, 20, .9), (440, 314, 29, .75), (392, 296, 36, .5), (330, 284, 40, .28)):
        q = gaussian_filter(b.mask([(x+np.cos(t)*r*1.5, y+np.sin(t)*r*.75) for t in np.linspace(0, 5.6, 9)]), 13)
        b.fill(q*m, .95)
    g = GR(2)
    for j in range(60):
        t = g.random()**.7
        x = 474-170*t**1.3+g.normal()*(7+14*t)
        y = 352-74*t**.55+g.normal()*(5+13*t)
        b.brush([(x, y), (x-4-9*t, y+1)], g.uniform(2, 5.5), g.choice((.10, .16, .97)), dry=.2)
    # her boots, and the knife is down
    with mirror(b):
        b.fill(b.mask([(0, 0), (1, 0), (1, 1)]), .5)
        under(b, 960-66, 526, 190, .04)
        tube(b, [(960-40,-40),(960-52,180),(960-46,330),(960-50,440)], [96, 88, 64, 52], TROU+.03, 5, .28, .05, 2)
        form(b, [(960-84,404,1),(960-14,404,1),(960-10,470),(960-6,524,1),(960-132,526,1),(960-120,494),(960-82,476)], BOOT+.02, 95, 6, 12, .04, 5,
                hi=[([(960-72,420),(960-76,470),(960-108,500)], 7, .30)])
        [b.pen([(960-88-j*6, 430+j*15), (960-58-j*5, 437+j*15)], 3.2, .6, (.6, 1, .6)) for j in range(3)]
    b.v = (1., 0., 0.)
    tube(b, [(150, -60), (146, 20), (136, 90), (126, 150)], [50, 46, 36, 28], SKIN-.05, 5, LIT, .06, 2)
    blade(b, (126, 176), (202, 326), 24)
    STIFF[0] = .3
    fist(b, (122, 168), 2.7, 27, GLOVE+.02, 3)
    STIFF[0] = .5
    crumbs(b, 14, (0, 960, 6, 290), (16, 50), (-1, .05))
    return b
