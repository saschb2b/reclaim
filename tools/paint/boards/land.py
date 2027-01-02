"""What stands around the people on a storyboard: sky, dry lake, wind, earth, the camp, the old boat."""
from scipy.spatial import Voronoi

from ink import *


def sky(b, hz=420, lo=.80, hi=.58, n=8, glow=None):
    g = b.g
    yy, xx = np.mgrid[0:H*S, 0:W*S]/S
    t = np.clip(yy/max(hz, 1), 0, 1)
    q = gaussian_filter(g.normal(size=(H*S//4, W*S//4)), (7, 46))
    q = np.asarray(Image.fromarray((q/q.std()).astype(np.float32)).resize((W*S, H*S), Image.BICUBIC))
    b.p.im[:] = (hi+(lo-hi)*t+.045*np.tanh(q*1.3))[..., None]
    if glow:
        b.p.im[:] += (.13*np.exp(-(((xx-glow[0])/glow[2])**2+((yy-glow[1])/glow[3])**2)))[..., None]
    for _ in range(n):
        y = g.uniform(-10, hz*.9)
        x = g.uniform(300, 1100)
        l = g.uniform(300, 800)
        w = g.uniform(14, 40)
        b.brush([(x+l*.4, y-18), (x, y), (x-l*.6, y+14)], w, hi+(lo-hi)*y/hz+g.normal()*.05, dry=.95, tooth=.55, press=(1, 1, .3))


def ground(b, hz, near=.28, far=.44, n=30, hills=True, fire=None):
    g = b.g
    yy = np.mgrid[0:H*S, 0:W*S][0]/S
    if hills:
        m = b.mask([(-9,hz+6),(-9,hz-15),(90,hz-22),(190,hz-10),(300,hz-17),(430,hz-7),(560,hz-12),(690,hz-25),(800,hz-20),(880,hz-9),(975,hz-14),
                (975,hz+6)])
        b.fill(gaussian_filter(m, 2), .20)
    m = b.mask([(-9,hz),(300,hz+2),(700,hz-1),(969,hz+1),(969,549),(-9,549)], straight=True)
    t = np.clip((yy-hz)/(H-hz+1), 0, 1)
    b.fill(m, 0)
    b.p.im[:] += (m*(far+(near-far)*t))[..., None]
    for _ in range(n):
        y = hz+(H-hz)*g.random()**1.3
        x = g.uniform(-60, 900)
        l = 60+260*(y-hz)/(H-hz+1)
        b.brush([(x+l, y-2), (x, y), (x-l*.6, y+2)], 2+12*(y-hz)/(H-hz+1), far+(near-far)*(y-hz)/(H-hz+1)+g.normal()*.04, clip=m, dry=.9, tooth=.55)
    if fire:
        x, y = fire
        yy, xx = np.mgrid[0:H*S, 0:W*S]/S
        b.p.im[:] += (.35*np.exp(-((xx-x)**2+(yy-y)**2)/190))[..., None]
        b.brush([(x-1.5, y), (x+1.5, y-2)], 5, 1., dry=0, tooth=0)
    return m


def cracks(b, hz, eye=60, cx=480, cell=46, seed=1, v=.10, clip=None, far=900, w=3.4, near=60):
    """The dry floor of the lake in perspective: eye is how high we stand above it"""
    g = np.random.default_rng(seed)
    f = 620
    P = np.array([(x*cell+g.uniform(-.42, .42)*cell, near*.4+z*cell+g.uniform(-.42, .42)*cell) for x in range(-26, 27) for z in range(int(far/cell))])
    V = Voronoi(P)
    on = lambda q: (cx+q[0]/q[1]*f, hz+eye/q[1]*f)
    for i, j in V.ridge_vertices:
        if i < 0 or j < 0:
            continue
        p, q = V.vertices[i], V.vertices[j]
        if min(p[1], q[1]) < near or max(p[1], q[1]) > far:
            continue
        A, B = on(p), on(q)
        if max(A[0], B[0]) < -40 or min(A[0], B[0]) > W+40 or min(A[1], B[1]) > H+30:
            continue
        z = (p[1]+q[1])/2
        k = min(near*2.2/z, 1.4)
        mid = ((A[0]+B[0])/2+g.normal()*5*k, (A[1]+B[1])/2+g.normal()*2*k)
        t = np.clip(z/far, 0, 1)
        b.pen([A, mid, B], max(w*k*g.uniform(.6, 1.5), .7), v+.24*t, (.6, 1, .5), shake=.5, clip=clip)
        k > .25 and b.pen([(A[0], A[1]+w*k*.9), (mid[0], mid[1]+w*k*.9), (B[0], B[1]+w*k*.9)], max(w*k*.4, .5), .55-.1*t, (.3, 1, .2), clip=clip)


def brim4(b, y0=0):
    """The brim above them, and the sky behind"""
    mass(b, [(-20,-20),(980,-20),(980,120+y0),(860,96+y0,1),(800,106+y0),(770,84+y0,1),(640,62+y0),(440,58+y0),(240,82+y0),(80,124+y0),(-20,166+y0)],
            .88, -4, 20, 22, .05)
    b.pen([(-20,166+y0),(80,124+y0),(240,82+y0),(440,58+y0),(640,62+y0),(770,84+y0)], 12, .46, (1, 1))
    b.pen([(800,106+y0),(860,96+y0),(980,122+y0)], 15, .07, (1, 1))
    [b.pen([(-20,y+q),(440,y-46),(980,y+10)], 3, .64, (.5, 1, .5)) for y, q in ((60+y0, 40), (10+y0, 40))]


def heap(b, x, y, k, n=26, seed=6, v=(.2, .62, .8)):
    """What has fallen off them already and lies about"""
    g = np.random.default_rng(seed)
    for j in range(n):
        X, Y = x+g.normal()*k, y+abs(g.normal())*k*.10
        b.brush([(X, Y), (X-k*.03, Y+1)], k*g.uniform(.015, .05), v[j % len(v)], dry=.2)


def dust(b, x, y, k, n=30, way=(-1, -.10), seed=7, v=(.95, .14, .55), veil=2):
    """What the wind takes off them: crumbs, thick at the lump and thinner further on, in a thin veil of dust"""
    g = np.random.default_rng(seed)
    d = np.array(way, float)
    for j in range(veil):
        q = np.array((x+g.normal()*k*.2, y-k*g.uniform(.3, .9)))
        L = k*g.uniform(.8, 1.9)
        b.brush([tuple(q), tuple(q+d*L*.5+(0, -k*.05)), tuple(q+d*L)], k*g.uniform(.05, .12), .66, dry=1.1, tooth=.8, press=(.3, 1, .1), ragged=1.3)
    for j in range(n):
        t = g.exponential(.8)
        q = np.array((x+g.normal()*k*.15, y-k*g.uniform(.05, 1.))) + d*k*t*1.1+(0, g.normal()*k*.10*t)
        l = k*g.uniform(.04, .13)
        b.brush([tuple(q), tuple(q+d*l)], k*g.uniform(.018, .05)/(1+.4*t), v[j % len(v)], dry=.2)


def backdrop(b, k=46):
    ground(b, 410, .30, .46, fire=(122, 402))


def wind(b, n, box, l=(10, 40), ry=.03):
    crumbs(b, n, box, l, (-1, ry))


def jar(b, x, y, k):
    """Gran's jar: a belly of clay, and her cloth with spots tied over its mouth"""
    P = lambda *q: [(x+p[0]*k, y+p[1]*k)+tuple(p[2:]) for p in q]
    L = 2.*k**.5
    form(b, P((-9,-32),(-17,-24),(-19,-13),(-12,0,1),(12,0,1),(19,-13),(17,-24),(9,-32)), .34, 85, 7, 5*k, .04, L*1.2, 1,
            hi=[(P((-13,-24),(-15,-13),(-10,-3)), 3*k, .66)])
    cl = P((-11,-33),(-14,-27,1),(-7,-29),(-3,-25,1),(3,-29),(9,-25,1),(13,-28,1),(11,-33),(8,-39),(0,-41),(-8,-39))
    cm = form(b, cl, .88, 10, 4, 3*k, .03, L, .6)
    b.pen(P((-10.5,-33),(0,-31),(10.5,-33)), 1.4*k, .12, (1, 1))
    [b.brush(P(q, (q[0]+.4, q[1])), 1.9*k, .45, clip=cm, dry=0) for q in ((-6,-36),(0,-38),(6,-36),(-9,-30),(8,-29),(2,-34.5))]


def stool(b, x, y, k):
    P = lambda *q: [(x+p[0]*k, y+p[1]*k)+tuple(p[2:]) for p in q]
    L = 2.*k**.5
    [b.pen(P(a, c), 3*k, .10, (1, .8)) for a, c in (((-9,-16),(-12,0)), ((9,-16),(12,0)), ((1,-15),(2,3)))]
    form(b, P((-14,-18),(0,-22),(14,-18),(0,-13.5)), .62, 0, 4, 3*k, .04, L, .6)


def lowland(b, hz=250, fire_=(96, 244), lo=.74, hi=.62, seed=5):
    sky(b, hz+50, lo, hi, 4)
    ground(b, hz, .36, .48, 26, fire=fire_)
    cracks(b, hz, 70, 420, 60, seed, .12, near=110)


def brim_end(b):
    """The left end of the brim from below, where the roof stops"""
    P = [(1000,118),(900,88),(780,64),(620,58),(470,72),(330,106),(232,142),(186,146),(164,120),(166,84),(198,40),(262,-8),(330,-44),(1000,-40)]
    m = mass(b, P, .88, -6, 14, 30, .04)
    b.fill(m*gaussian_filter(b.mask([(1000,-40),(520,-40),(560,40),(800,40),(1000,90)]), 50)*.35, .74)
    [b.pen(Q, 2.4, .60, (.3, 1, .6), clip=m) for Q in ([(226,118),(330,78),(480,42),(640,30),(800,38),(980,82)],
            [(262,78),(360,34),(500,2),(660,-10)], [(226,118),(212,96),(222,66),(262,32),(320,0)])]
    b.brush([(560,8),(720,4),(900,30)], 12, .97, clip=m, dry=.8)
    ink(b, [(1000,118),(900,88),(780,64),(620,58),(470,72),(330,106),(232,142),(186,148)], 12, .46, closed=False, over=0, holes=0, thin=.8)
    b.pen([(240,140),(200,149),(172,134),(163,102),(176,64),(214,24),(300,-30)], 6, INK, (.4, 1, 1, .7, .5))
    b.pen([(560,62),(500,68),(440,79),(392,90)], 12, .06, (.1, 1, .8, .1))


def house(b, door=True, ridge=False):
    """The end of Fenna's house: clay, a door, and a roof of reed that hangs low"""
    w = [(-20,96,1),(268,96,1),(262,300),(270,470,1),(-20,474,1)]
    m = mass(b, w, .48, 85, 16, 26, .05, hi=[([(240,150),(244,300),(250,460)], 40, .80)])
    ink(b, [(268,96),(262,300),(270,470)], 5, closed=False, side=1.)
    [b.pen(P, 3, .26, (.3, 1, .2)) for P in ([(214,300),(228,330),(222,372)], [(20,250),(34,290),(26,330)])]
    d = [(58,462,1),(62,210,1),(78,178),(128,166),(180,178),(194,210,1),(196,464,1)]
    mass(b, d, .07, 90, 6, 20, .02)
    ink(b, d[:-1]+[d[-1]], 6, over=2, seed=4)
    b.brush([(186,216),(188,330),(190,456)], 9, .86, dry=.3)
    b.brush([(70,466),(128,470),(198,466)], 12, .62, dry=.4)
    rf = ([(-60,-40),(20,-62),(140,-60),(232,-44,1)] if ridge else [(-20,-20,1),(250,-20,1)])+[(300,60),(326,128,1),(304,132),(290,118,1),(268,138),
            (240,122,1),(214,142),(180,126,1),(146,146),(110,128,1),(70,146),(30,130,1),(-20,142,1)]
    rm = mass(b, rf, .24, 78, 26, 26, .07)
    g = GR(3)
    for _ in range(90):
        x = g.uniform(-20, 300)
        y = g.uniform(-60 if ridge else -10, 100)
        b.pen([(x, y), (x+8+x*.03, y+24), (x+14+x*.06, y+50)], g.uniform(2, 4.5), g.choice((.10, .36, .50, .62), p=(.4, .3, .2, .1)), (.5, 1, .1),
                clip=rm)
    ridge and ink(b, [(-60,-40),(20,-62),(140,-60),(232,-44,1)], 5, closed=False, side=1.)
    ink(b, [(232,-44) if ridge else (250,-20),(300,60),(326,128,1),(304,132),(290,118,1),(268,138),(240,122,1),(214,142),(180,126,1),(146,146),
            (110,128,1),(70,146),(30,130,1),(-20,142)], 5, closed=False, side=1., over=2)


def blaze(b, x, y, k, big=1.):
    yy, xx = np.mgrid[0:H*S, 0:W*S]/S
    b.p.im[:] += (.50*big*np.exp(-(((xx-x)/(150*k))**2+((yy-y-10*k)/(52*k))**2))+.22*big*np.exp(-(((xx-x)/(120*k))**2+((yy-y+40*k)/(110*k))**2)))[...,
            None]
    b.p.im[:] = np.minimum(b.p.im, 1.)
    g = GR(2)
    [b.brush([(x+np.cos(t)*38*k-5*k, y+np.sin(t)*12*k), (x+np.cos(t)*38*k+6*k, y+np.sin(t)*12*k)], 13*k, .12+.08*(j % 2), dry=.1) for j,
            t in enumerate(np.linspace(3.3, 6.1, 7))]
    [tube(b, [(x-32*k*s, y+4*k), (x+20*k*s, y-16*k)], [11*k, 9*k], .10, 3, .5, .04, .6) for s in (-1, 1)]
    old = STIFF[0]
    STIFF[0] = .1
    for P, v in (([(-26,2),(-30,-26),(-18,-50,1),(-12,-34),(-6,-78),(-16,-116,1),(10,-86),(14,-54),(24,-72,1),(30,-34),(24,2)], .84),
            ([(-16,2),(-18,-22),(-8,-36,1),(-2,-28),(0,-60),(-4,-84,1),(10,-54),(12,-32),(19,-42,1),(20,-18),(14,2)], 1.)):
        mass(b, [(x+p[0]*k*big, y+p[1]*k*big)+tuple(p[2:]) for p in P], v, 90, 3, 8*k, .02)
    [b.brush([(x+np.cos(t)*40*k-5*k, y+6*k+np.sin(t)*12*k), (x+np.cos(t)*40*k+6*k, y+6*k+np.sin(t)*12*k)], 15*k, .08+.10*(j % 2), dry=.1) for j,
            t in enumerate(np.linspace(.2, 2.95, 7))]
    [b.pen([(x+dx*k, y-dy*k), (x+(dx-5)*k, y-(dy+7)*k)], 2.6*k, .98, (.4, 1)) for dx, dy in ((-34, 120), (12, 138), (-8, 160), (30, 104))]
    STIFF[0] = old


def lake(b, hz=330, lo=.84, hi=.50, glow_=(470, 320, 330, 120), fire_=None, n=6, near=.24, far=.46, seed=7, eye=60, hills=True):
    sky(b, hz, lo, hi, n, glow_)
    ground(b, hz, near, far, 26, hills=hills, fire=fire_)
    cracks(b, hz, eye, 480, 50, seed, .13, near=75)


def clods(b, x, y, n, k, way=(1, -1), seed=3, v=(.05, .16, .30, .80)):
    """Earth that is thrown: thick where it leaves, single crumbs further on"""
    g = GR(seed)
    d = np.array(way, float)
    d /= np.hypot(*d)
    nn = np.array((-d[1], d[0]))
    for j in range(n):
        t = g.random()**.8
        q = np.array((x, y))+d*t*190*k+nn*g.normal()*(8+44*t)*k+(0, 120*k*t*t)
        r = k*g.uniform(4, 15)*(1.15-.8*t)
        P = [(q[0]+np.cos(a)*r*g.uniform(.7, 1.2), q[1]+np.sin(a)*r*g.uniform(.6, 1.1), 1) for a in np.linspace(0, 5.2, 6)]
        mass(b, P, v[j % len(v)], 0, 1, 4, .03)


def drops_to(b, p0, p1, c, n, r, seed=3):
    """Single drops on their way up into a hollow, each with its tail behind it"""
    g = GR(seed)
    p0, p1, c = a3(*p0), a3(*p1), a3(*c)
    for j in range(n):
        t = (j+.4)/n
        q = lambda t: (1-t)**2*p0+2*t*(1-t)*c+t*t*p1
        A, B = q(t), q(t+.03)
        d = (B-A)/np.hypot(*(B-A))
        k = r*(1.2-.5*t)*g.uniform(.85, 1.15)
        b.pen([tuple(A-d*k*2.4), tuple(A-d*k*.8), tuple(A)], k*1.3, WATER, (.1, .7, 1), shake=.1)
        b.brush([tuple(A+(-k*.25, -k*.1)), tuple(A+(-k*.15, -k*.1))], k*.36, .97, dry=0, tooth=0)


def spray(b, x, y, n, vx, vy, k=1., fall=1.3, seed=3, v=(.04, .08, .14, .30), wide=.22):
    """Loose earth that is thrown: every crumb has its own arc, and the large ones come down first"""
    g = GR(seed)
    for j in range(n):
        t = g.random()**.75*1.5
        q = 1+g.normal()*wide
        X = x+vx*q*t+g.normal()*5*k
        Y = y+vy*(1+g.normal()*wide)*t+fall*abs(vy)*t*t*.5+g.normal()*5*k
        r = k*(2.2+9*g.random()**3.5)
        n_ = 8
        P = [(X+np.cos(a)*r*g.uniform(.75, 1.15), Y+np.sin(a)*r*g.uniform(.6, .95)) for a in np.linspace(0, 5.5, n_)]
        b.fill(b.mask(P), v[j % len(v)])


def oldboat(b):
    """On its side, grey and dry, with ribs that show where the planks are gone"""
    P = [(-40,560,1),(-30,470),(40,404,1),(150,384),(270,392),(366,414),(452,372,1),(440,420),(412,480),(392,560,1)]
    m = mass(b, P, .17, 8, 16, 22, .04)
    [b.pen([(-34,500-j*6+j*36),(120,410+j*34),(260,414+j*32),(420-j*8,436+j*34)], 4, .06 if j else .44, (.5, 1, .8), clip=m) for j in range(4)]
    b.brush([(40,410),(150,392),(270,400),(366,420),(444,380)], 10, .52, clip=m, dry=.5)
    ink(b, P, 7, over=5)
    g = GR(4)
    [b.brush([(x, y), (x+70, y+6)], 8, .30, clip=m, dry=.9, tooth=.7) for x, y in zip(g.uniform(0, 320, 9), g.uniform(430, 540, 9))]
    q = [(190,452,1),(250,446),(300,458,1),(292,488,1),(240,494),(184,488,1)]
    mass(b, q, .03, 0, 3, 8, .01)
    ink(b, q, 4)
    [b.pen([(x,448),(x+8,470),(x+4,494)], 7, .34, (1, 1)) for x in (214, 262)]


def turf(b, P, n, l, v=.13, way=(-.8, .5), seed=6, w=5):
    mass(b, P, v, 60, 16, 24, .03)
    blades(b, P, n, l, w, v+.20, lambda x, y: way, seed, .2, dark=.16)


def shore(b, n=40):
    lake(b, 292, .86, .54, (360, 280, 360, 110), near=.26)
    crumbs(b, n, (0, 960, 6, 300), (18, 60), (-1, .05))
