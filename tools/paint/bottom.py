"""The bottom of the deep. It gives away the story, see docs/THE-CIRCLE.md.

python tools/paint/bottom.py OUT.png wide|foot|boat|near [small]

`wide` is the white basin from above, `foot` is its wall from the huts beside it, `boat` is what stands in the middle, as the game sees it, and `near` is the same from closer.
Nothing here is generated or traced. Large pictures are painted in turns: call it again until OUT.png is there."""
import os, sys, time
import numpy as np
from scipy.ndimage import gaussian_filter
what, out = sys.argv[2], sys.argv[1]; sys.argv = [sys.argv[0], out, what]+sys.argv[3:]
import deep, below
from brush import Paper, rgb
from cut import Scene, smooth
from far import Eye, Land
from hand import mixed
from deep import View, level
from shape import Bodies
W, H, U = below.W, below.H, below.U


def wide(path, low=False):
    """The oldest basin from the ground beside it, as a relief: the same lime, rims and folds as on the second shore"""
    from PIL import Image, ImageDraw
    from brush import curve
    from far import fog, lay
    from cut import lime
    W_, H_ = (800, 448) if below.SMALL else (1600, 896); K_ = W_/800
    R, TOP = (650, 362) if low else (560, 330); n, cell, cy_ = (1240, 1.65, -420) if low else (940, 2.3, 60); xx, yy, sp = below.grid(n, cell, 41, cy_); o = (-n*cell/2, -n*cell/2+cy_); g = np.random.default_rng(14); d = np.hypot(xx, yy); t = np.arctan2(yy, xx); w = lambda k, s_, a=1.: a*np.sin(k*t+s_)
    Z = -8+(5 if low else 14)*sp(160, 1)+(2 if low else 5)*sp(40, 2); rough, mid = sp(14, 3), sp(60, 4); own = np.zeros((n, n), np.int8); body_ = R*(1+.028*np.sin(2*t+.6)+.022*np.sin(3*t+2)+.010*np.sin(7*t))
    LAY = ((1., 0, 0), (.91, 16, 6), (.80, 36, 10), (.64, 64, 18), (.53, 92, 20), (.35, 128, 26), (.18, 176, 30)); N = len(LAY)
    if low: body_ = body_+5.5*np.abs(np.sin(31*t+2*np.sin(7*t)))+3.4*np.sin(74*t+3*np.sin(11*t))+2.2*np.sin(163*t+2*np.sin(19*t))
    if low: LAY = ((1., 0, 0), (.87, 9, 5), (.73, 20, 8), (.52, 38, 12), (.37, 56, 13), (.17, 84, 16)); N = len(LAY)
    for i, (h, out_, wild) in enumerate(LAY):
        Ri = body_+out_+wild*(.55*np.sin(5*t+i*1.9)+.45*np.sin(11*t+i*2.7)+.35*np.sin(19*t+i*.8))+4.5*np.sin(38*t+3*np.sin(9*t+i)+i)+1.6*np.sin(97*t+2*i+2*np.sin(13*t)); hi = TOP*(h+(.0 if i == 0 else .020*np.sin(7*t+i*2.1)+.022*np.sin(17*t+i*1.3)+.016*np.abs(np.sin(31*t+i)) if low else .050*np.sin(4*t+i*2.3)+.035*np.sin(9*t+i*1.1)+.018*np.sin(23*t+i)))+(3*np.sin(13*t) if i == 0 else 0); e = d-Ri; lip = (5+1.2*i)*np.exp(-((e+6)/5.)**2); z = np.where(e < 0, hi+lip-3*np.exp(-((e+17)/9)**2), hi+lip-np.clip(e, 0, None)*(10. if low else 5.6)-9*np.clip(e/3, 0, 1)); m = z > Z; Z = np.where(m, z, Z); own = np.where(m, i+1, own)
    CUPS = []
    if low: Z, own, body_, CUPS = wax(xx, yy, d, t, R, TOP, sp, own)
    rim0 = body_; inner = d < rim0-15-5*np.sin(6*t); Z = np.where(inner, TOP-9, Z); POOL = []
    for x, y, r_, h, age in ((-610, -520, 62, 54, .9), (-760, -400, 50, 70, .2), (-800, -560, 54, 30, .5), (-500, -640, 38, 24, .05), (640, -500, 66, 58, .25), (770, -400, 48, 80, .85), (560, -630, 40, 26, .7), (800, -560, 58, 30, .05), (430, -690, 26, 14, .1)):
        q = np.hypot(xx-x, yy-y)/(1+.07*np.sin(2*np.arctan2(yy-y, xx-x)+x)+.05*np.sin(3*np.arctan2(yy-y, xx-x)+y)); wr = r_*(.12+.2*age); z = np.where(q < r_-wr, h-4, np.where(q < r_, h+2, h-(q-r_)*2.2)); m = z > Z; Z = np.where(m, z, Z); own = np.where(m, np.where(q < r_-wr, 101, 20+int(age*10)), own)
    col = np.zeros((n, n, 3))+np.array((.34, .37, .41))*(.75+.4*mid+.2*rough)[..., None]
    if low: col = np.where((own == 1)[..., None], np.array((.97, .93, .84))*(.93+.07*rough)[..., None], col); col = np.where((own == 2)[..., None], np.array((.62, .80, .78)), col)
    for i in range(0 if low else N): col = np.where((own == i+1)[..., None], lime(.05+.5*i/N)*(.90+.10*rough)[..., None], col)
    for k in range(20, 31): col = np.where((own == k)[..., None], lime((k-20)/10)*(.88+.12*rough)[..., None], col)
    grn = (own >= 27) & (own < 31) & (mid+.3*rough > .72); col = np.where(grn[..., None], np.array((.42, .52, .30)), col); deep_ = np.clip((rim0-d)/170, 0, 1)[..., None]**.7; col = np.where((own == 101)[..., None], np.array((.44, .66, .67)), col); col = np.where(inner[..., None], np.array((.86, .95, .92))*(1-deep_)+np.array((.62, .82, .82))*deep_, col)
    def side(x, y, z):
        x, y, z = (np.asarray(a, float) for a in (x, y, z)); a = np.arctan2(y, x); f = np.clip(z/TOP, 0, 1); k = .5+.5*np.sin(a*190+4*np.sin(a*33)+.02*z); k2 = .5+.5*np.sin(a*43+2*np.sin(a*17)+z*.012); c = np.array((.95, .935, .88))*f[..., None]+np.array((.74, .74, .73))*(1-f[..., None]); return c*(.90+.06*k+.06*k2)[..., None]*(1-.15*(np.clip(.35-k2, 0, 1)*3*(1-f))[..., None]*np.array((.3, .6, 1.)))
        if low: side = lime_wall(R, TOP)
    th_ = np.radians(9.); F = np.array((0, np.cos(th_), -np.sin(th_))); e = Eye(np.array((0, 0, 178.))-F*2500, 9, 0, 1290*K_, (W_, H_))
    if low: e = Eye(np.array((20, -1290, 64.)), -7.6, 0, 690*K_, (W_, H_))
    c, way, P, K, _ = Land(Z, np.clip(col, 0, 1), cell, o, side).seen(e, (-.66, -.58, .48) if low else (-.50, -.52, .69), (.60, .54, .42) if low else (.40, .39, .34), (.47, .50, .54) if low else (.42, .48, .56), far=4600)
    hollow = gaussian_filter(Z, 6)-Z; from scipy.ndimage import map_coordinates; ao = map_coordinates(hollow, [(P[..., 1]-o[1])/cell, (P[..., 0]-o[0])/cell], order=1, mode='nearest')*(K > 0)*(np.hypot(P[..., 0], P[..., 1]) > R-60); c = c*(1-np.clip(ao/(40 if low else 26), 0, .30 if low else .52)[..., None]*np.array((1, .9, .75)))+np.clip(-ao/20, 0, .30)[..., None]*np.array((.95, .95, .9))*.7
    yy2, xx2 = np.mgrid[0:H_, 0:W_]/K_; s = Scene(W_, H_, 0x45566A, 0x586C80, 8, (.55, -.8)); g = s.r; base = s.C.copy()
    for x, w_, k in ((30, 54, .45), (128, 30, .66), (214, 22, .80), (742, 46, .46), (664, 26, .72), (590, 17, .84), (322, 15, .87), (498, 14, .87)): s.rock(s.poly([((x-w_*.5)*K_, -9), ((x+w_*.5)*K_, -9), ((x+w_*.56)*K_, 200*K_), ((x+w_*.8)*K_, 300*K_), ((x-w_*.8)*K_, 300*K_), ((x-w_*.56)*K_, 200*K_)], 3*K_), 0x626B78, 26*K_, 3, .8, np.clip(k+np.clip((70-yy2)/240, 0, .25), 0, .96), 0x54677C, beds=15*K_)
    if low: return foot(s, e, c, way, P, K, K_, lambda x, y: level(Z, o, cell, x, y), path, CUPS)
    dist = np.hypot(P[..., 0], P[..., 1]+60-F[1]*0); c = fog(c, P, K, lambda x, y, z: np.clip((y+250)/2300, 0, .62)+np.where(np.hypot(x, y) > R+190, np.clip((y+500)/900, 0, .55), 0), 0x667B8E); ground = gaussian_filter((K > 0).astype(np.float32), .7*K_)[..., None]; C = s.C*(1-ground)+c*ground; far_ = np.clip((P[..., 1]-250)/900, 0, 1)*(K > 0)*(np.hypot(P[..., 0], P[..., 1]) > R+60)
    C = C*(1-far_[..., None])+(base*.6+rgb(0x667B8E)*.4)*far_[..., None]; s.C = C.astype(np.float32); cx, cy = e.on((0, 0, TOP))[:2]; cx, cy = cx/K_, cy/K_
    over = np.exp(-(((xx2-cx)/270)**2+((yy2-cy+22)/46)**2))*(1-.75*ground[..., 0]); s.veil(over, 0xC4D2D3, .62); s.veil(np.clip(np.abs(xx2-400)/560, 0, 1)**2*.5, 0x33445A)
    # the wind goes in over the rim, and the mist bends with it
    for side_ in (-1, 1):
        for hi, a0, much, big in ((150, 1.25, .55, 30), (96, 1.72, .62, 26), (190, .78, .42, 24)):
            gx, gy = side_*np.sin(a0), np.cos(a0); Q = [(gx*(R+700), gy*(R+500)+200, TOP+hi*1.5), (gx*(R+380), gy*(R+260)+80, TOP+hi*1.15), (gx*(R+150), gy*(R+90), TOP+hi*.72), (gx*(R+20), gy*(R+10), TOP+hi*.30), (gx*(R-80), gy*(R-60), TOP+16), (gx*(R-200), gy*(R-140), TOP+2)]
            T = curve([e.on(q)[:2] for q in Q], 4.*K_)[:, :2]; m_ = len(T); nr = np.gradient(T, axis=0); nr = np.c_[-nr[:, 1], nr[:, 0]]/(np.hypot(*nr.T)[:, None]+1e-6)
            for st in range(7):
                im = Image.new('L', (W_, H_)); dr = ImageDraw.Draw(im); off = g.normal()*.9; w0 = g.uniform(3, 11)*K_; f0 = g.uniform(0, 6.3); u0, u1 = g.uniform(0, .35), g.uniform(.8, 1)
                for i in range(m_):
                    u = i/m_
                    if not u0 < u < u1: continue
                    k = np.sin(np.pi*(u-u0)/(u1-u0))**.7; ww = max(w0*k*(1+.35*np.sin(u*13+f0)), 1.2*K_); q = T[i]+nr[i]*(off*big*K_*(1.15-u)**1.2+2.5*K_*np.sin(u*10+f0)); dr.ellipse([*(q-ww/2), *(q+ww/2)], fill=int(255*k))
                m = gaussian_filter(np.asarray(im).astype(np.float32)/255, 1.6*K_); s.veil(m*(.45+.9*s.n(30*K_, .6)), (0xDCE5E4, 0xB9C8CE, 0xEAEFEB)[st % 3], .50*much)
    FW = way.copy(); FW[K == 0] = (1, .05); s.F = FW.astype(np.float32); p = s.paint(path, 0x5E7184, sizes=tuple((a*K_**.7, b*K_**.6, .5) for a, b in ((40, 6), (14, 2.3), (4.4, 1.2))), miss=(.045, .028)); s.r = g = np.random.default_rng(5); lev = lambda x, y: level(Z, o, cell, x, y); px = lambda q: e.on(q)[:2]
    for a0 in np.radians((-141, -134, -127, -119, -117, -106, -98, -95, -84, -79, -66, -63, -52, -46, -38)):      # thin lines of water, which follow the wall
        q = []; a1 = a0; rr = np.interp(0, [0], [R-30])
        while rr < R+330:
            x, y = np.cos(a1)*rr, np.sin(a1)*rr; z = lev(x, y); q.append((x, y, z+2)); rr += 4; a1 += g.normal()*.0022
            if z < 14: break
        Q = np.array(q)
        if len(Q) < 6: continue
        T = np.array([px(v_) for v_ in Q]); T[:, 0] = gaussian_filter(T[:, 0], 7, mode='nearest'); T = list(np.maximum.accumulate(gaussian_filter(T, (1.5, 0), mode='nearest'), 0)*(0, 1)+T*(1, 0)); wid = g.uniform(.7, 1.3)*K_; s.p.stroke(T, wid*1.8, 0xB2C8CE, load=.6, dry=.1, tooth=.15, step=2, pick=0); s.p.stroke(T, wid, 0xFBFFFD, dry=.1, tooth=.1, step=2, pick=0)
        x, y, _ = Q[-1]; R2 = [(x+(k**1.2)*16*np.cos(a1)+10*np.sin(k*1.3+a0*9), y+(k**1.2)*16*np.sin(a1), 6) for k in range(9)]; s.p.stroke([px(v_) for v_ in R2], 1.3*K_, 0x8FA7B2, dry=.1, tooth=.1, step=2, pick=0)
    def scale(x, y): return e.on((x, y, 4))
    def man(x, y, c, sit=False):
        X0, Y0, k = scale(x, y); h = 13*k; h_ = h*(.62 if sit else 1); s.p.stroke([(X0+h*.1, Y0), (X0+h*.9, Y0+h*.16)], h*.24, 0x2E3844, dry=.1, tooth=.1, step=1, pick=0, load=.8); s.p.stroke([(X0, Y0), (X0, Y0-h_*.66)], h*.42, c, press=(1.15, 1, .7), dry=.1, tooth=.1, step=1, pick=0); s.p.stroke([(X0-.1*h, Y0-h_*.86), (X0+.1*h, Y0-h_*.86)], h*.28, 0xC99A78 if g.random() < .5 else 0x4A3A3C, dry=.1, tooth=.1, step=1, pick=0)
    def hut(x, y, flip=1, l0=66):
        X0, Y0, k = scale(x, y); l = l0*.62*k; L_ = lambda q, w_, c_, **kw: s.p.stroke(q, max(w_, 1), c_, **{**dict(dry=.1, tooth=.1, step=1, pick=0), **kw}); L_([(X0-l*.4, Y0+l*.03), (X0+l*.66, Y0+l*.05)], l*.10, 0x2E3844); [L_([(X0+q*l, Y0-l*.02), (X0+q*l+l*.05, Y0-l*.02)], l*.08, 0x8E8C8A) for q in (-.42, -.25, .28, .42)]
        for q in range(5): f = q/4; L_([(X0-l*(.50-.10*f), Y0-l*(.07+.24*f)), (X0, Y0-l*(.11+.26*f)), (X0+l*(.50-.10*f), Y0-l*(.07+.24*f))], l*.10, mixed(0x65503F, 0xB79B7E, f), press=(.5, 1, .5))
        L_([(X0-l*.52, Y0-l*.30), (X0, Y0-l*.38), (X0+l*.52, Y0-l*.30)], l*.03, 0xD3BD9C); L_([(X0+flip*l*.1, Y0), (X0+flip*l*.1, Y0-l*.18)], l*.12, 0x2E2C34, press=(1, 1, 1))
    for h_ in ((-62, -856, 1, 60), (-118, -866, 1, 70), (4, -858, -1, 52), (-160, -890, 1, 64), (54, -880, -1, 62)): hut(*h_)
    fx, fy = -40, -925; X0, Y0, k = scale(fx, fy); m = np.exp(-(((xx2*K_-X0)/(46*k))**2+((yy2*K_-Y0)/(15*k))**2))[..., None]*.55; s.p.im[:] = s.p.im*(1-m)+np.clip(s.p.im*np.array((1.95, 1.4, .95)), 0, 1)*m
    COATS = (0x7C5A4A, 0x4F6470, 0x8A7350, 0x5E5668, 0x9A6A48, 0x58705F)
    for i, (x, y, sit) in enumerate(((-47, -909, 1), (-62, -915, 1), (-27, -910, 1), (-14, -918, 1), (86, -900, 0), (94, -902, 0), (-98, -895, 0), (-17, -932, 1), (-66, -930, 1), (-56, -944, 1), (-32, -946, 1), (26, -915, 0))): man(x, y, COATS[i % 6], sit)
    for o_, h, w_, c_ in ((-2.5, 8, 5.4, 0xE0702A), (2.5, 9, 5.4, 0xE8862E), (0, 13, 4.6, 0xF6B548), (0, 7, 3.4, 0xFFE7A0)): s.p.stroke([(X0+o_*k, Y0), (X0+o_*k*.5, Y0-h*k)], w_*k, c_, press=(1, .8, .3), dry=.1, tooth=.1, step=1, pick=0)
    for q in range(7): s.p.stroke([(X0+q*2*k, Y0-(24+q*19)*k), (X0+(6+q*5+g.normal()*3)*k, Y0-(44+q*20)*k)], (8+3*q)*k, 0xA9B3B9, load=.30-.035*q, dry=.3, tooth=.3, step=2, pick=0)
    return p


def drops(x): x = np.abs((x % 1)*2-1); return np.sqrt(np.clip(1-x*x, 0, 1))


def wax(xx, yy, d, t, R, TOP, sp, own):
    """The wall as the real ones are: folds like wax that has run down, cups with round lips on its ledges, and a broad foot"""
    g = np.random.default_rng(77); Z = -8+4*sp(160, 1)+2*sp(40, 2); own = np.zeros_like(own); w = t+.030*np.sin(9*t+1)+.012*np.sin(23*t+2)+.006*np.sin(51*t); H_ = 10*np.sin(3*t+1)+7*np.sin(7*t)
    body_ = R+H_+15*drops(w*9.1)+9*drops(w*21.7+.3)+5*drops(w*47.3+.1)+2.2*drops(w*103.)
    E, D = (-26, -16, -9, -4, 0, 5, 12, 20, 30, 44, 62, 86, 110), (0, 1.5, 5, 11, 20, 62, 130, 200, 255, 300, 335, 360, 380); hi = TOP+4*np.sin(11*t)+3*np.sin(29*t); e = d-body_; z = hi-np.interp(e, E, D, right=900); m = z > Z; Z = np.where(m, z, Z); own = np.where(m, 1, own); cups = []
    bands = (300, 246, 196, 150, 104, 64, 34); k = 0
    for n_, b in enumerate(bands):
        a = -168+g.uniform(0, 5)
        while a < -12:
            r_ = g.uniform(13, 30)*(1.0+.16*n_); gap = g.uniform(.9, 2.6)*r_; a += np.degrees((r_+gap)/(R+40))
            if g.random() < .34: continue
            h = b+g.normal()*13+14*np.sin(np.radians(a)*5+n_); e0 = np.interp(TOP-h, D, E); ar = np.radians(a); Rw = R+18+e0; cx, cy = np.cos(ar)*(Rw+r_*.05), np.sin(ar)*(Rw+r_*.05); q_ = (np.abs(xx-cx) < r_*3.4) & (np.abs(yy-cy) < r_*3.4); i0, i1 = np.nonzero(q_.any(1))[0][[0, -1]]; j0, j1 = np.nonzero(q_.any(0))[0][[0, -1]]; c = np.s_[i0:i1+1, j0:j1+1]; x, y = xx[c]-cx, yy[c]-cy; th = np.arctan2(y, x); f0 = g.uniform(0, 6.3, 3)
            q = np.hypot(x, y)/(1+.07*np.sin(2*th+f0[0])+.05*np.sin(3*th+f0[1])+.045*drops(th*2.1+f0[2])+.025*drops(th*5.3)); wr = 6+.14*r_; ee = q-r_
            hw = h+2.6*np.sin(3*th+f0[1])+2.2*np.sin(5*th+f0[2])+1.8*np.sin(11*th+f0[0])-3.2*(1-drops(th*2.1+f0[2])); z = np.where(q < r_-wr, h-9, hw-np.interp(ee, (-wr, -wr*.7, -wr*.3, 0, 3, 7, 12, 19, 28, 42, 62), (3.5, .6, 0, 3, 9, 20, 40, 76, 122, 205, 420), right=900)); m = z > Z[c]; wet = g.random() < .8; Z[c] = np.where(m, z, Z[c]); own[c] = np.where(m, np.where((q < r_-wr) & wet, 2, 1), own[c]); cups.append((cx, cy, h, r_, ar, wet))
    for cx, cy, r_, h in ((-150, -842, 34, 15), (-205, -800, 27, 30), (168, -828, 30, 20), (222, -842, 26, 10), (196, -788, 32, 38)):           # young ones on the ground, whose water one sees
        x, y = xx-cx, yy-cy; th = np.arctan2(y, x); q = np.hypot(x, y)/(1+.08*np.sin(2*th+cx)+.05*np.sin(3*th+cy)+.03*drops(th*3.1)); wr = 5; z = np.where(q < r_-wr, h-2.5, h-np.interp(q-r_, (-wr, -2.5, -.5, 2, 6, 14, 26), (1.5, 0, 1.5, 6, 15, 27, 60), right=900)); m = z > Z; Z = np.where(m, z, Z); own = np.where(m, np.where(q < r_-wr, 2, 1), own); cups.append((cx, cy, h, r_, -1.57, True))
    return gaussian_filter(Z, .55), own, body_, cups


def lime_wall(R, TOP):
    """Warm white, with cream and ochre where water has run"""
    def n1(k, seed): q = np.random.default_rng(seed).random(k); return lambda a: np.interp((a+np.pi)/(2*np.pi)*k, np.arange(k), q)
    A, B, C, D_ = n1(620, 1), n1(190, 2), n1(1500, 3), n1(260, 4)
    def side(x, y, z):
        x, y, z = (np.asarray(a, float) for a in (x, y, z)); a = np.arctan2(y, x); f = np.clip(z/TOP, 0, 1); c = np.array((1.0, .955, .865))*np.ones(z.shape+(1,)); run = np.clip((.55*A(a+.00002*z)+.45*B(a)-.50)*5, 0, 1)*(.45+.55*np.clip(np.sin(z*.021+9*D_(a)), -.4, 1)); rust = np.clip((.6*C(a)+.4*B(a+.3)-.60)*7, 0, 1)*np.clip(1.15-f, 0, 1); grey = np.clip((D_(a)-.68)*4, 0, 1)*(1-f)
        for m, k, v_ in ((run, (.90, .745, .50), .72), (rust, (.72, .50, .31), .55), (grey, (.74, .76, .76), .5)): m = np.clip(m, 0, 1)[..., None]*v_; c = c*(1-m)+np.array(k)*m
        return c*(.97+.03*np.sin(z*.55+3*np.sin(a*60)))[..., None]
    return side


def foot(s, e, c, way, P, K, K_, lev, path, CUPS):
    """We stand beside the huts, and the wall goes up out of the picture. Nobody sees what is behind it"""
    from far import fog
    W_, H_ = s.W, s.H; g = s.r; X, Y = s.x/K_, s.y/K_; R, TOP = 650, 362; ground = gaussian_filter((K > 0).astype(np.float32), .7*K_)[..., None]; r_ = np.hypot(P[..., 0], P[..., 1]); on_wall = (K > 0) & (r_ < R+215) & (P[..., 2] > 2)
    s.veil(np.clip((Y-20)/300, 0, 1), 0x6C8093, .6); s.veil(np.exp(-(((X-400)/430)**2+((Y-70)/110)**2)), 0xB9C8CC, .60)          # the air is a little lighter up there
    c = fog(c, P, K, lambda x, y, z: np.where(r_ < R+215, np.clip((y+700)/1500, 0, .6)+.05*np.clip(z/TOP, 0, 1), np.clip((y+900)/700, 0, .8)), 0x98A2A8)
    deep_ = np.clip(1-P[..., 2]/150, 0, 1)*on_wall; c = c*(1-(.06*deep_)[..., None]*np.array((1, .85, .7))); s.C = (s.C*(1-ground)+c*ground).astype(np.float32); way = way.copy(); way[K == 0] = (1, .05); way[on_wall] = (.07, 1); s.F = way.astype(np.float32)
    # low fog comes from our side, climbs the wall and creeps in over its edge
    top_ = np.where(on_wall.any(0), on_wall.argmax(0), H_*.3).astype(float)/K_; edge = gaussian_filter(top_, 5*K_)[None]; n1, n2 = s.n(120*K_, .22), s.n(34*K_, .35); q = Y-edge+16*(n1-.5)
    for lo, hi, much, col in ((34, 7, .50, 0xB9C7CD), (20, 9, .55, 0xD3DDDD), (9, 11, .60, 0xEBEFEB)): s.veil(np.where(q > 0, np.exp(-(q/lo)**2), np.exp(-(q/hi)**2))*np.clip(.15+1.5*(.6*n1+.4*n2), 0, 1), col, much)
    near = np.abs(q) < 30; s.F[near] = (1, .04)
    for x, y, w, h, m in ((40, 342, 200, 12, .5), (770, 340, 200, 12, .5)): s.cloud(x*K_, y*K_, w*K_, h*K_, 0xC4D0D5, 0x8C9EAC, 24, flat=False, much=m)
    s.veil(np.clip((Y-400)/70, 0, 1)**1.3, 0x2F3C4C, .5); k_ = (.84-.30*np.clip(np.abs(X-410)/430, 0, 1)**1.8)[..., None]; s.C = (s.C*(k_+(1-k_)*np.array((.10, .22, .36)))).astype(np.float32)
    p = s.paint(path, 0x6C7F92, sizes=tuple((a*K_**.7, b*K_**.6, .5) for a, b in ((40, 6), (14, 2.3), (4.4, 1.2))), miss=(.045, .028)); s.r = g = np.random.default_rng(5); px = lambda q: e.on(q)[:2]; L_ = lambda q, w_, c_, **kw: s.p.stroke(q, max(w_, 1), c_, **{**dict(dry=.1, tooth=.1, step=1, pick=0), **kw})
    # a wet shine here and there, and a few thin lines of water
    def down(a1, r0, r1=R+150):
        """Pieces of one thin line: it falls where the wall is steep, and is lost where it is not"""
        out_, q, rr = [], [], r0; last = None
        while rr < r1:
            x, y = np.cos(a1)*rr, np.sin(a1)*rr; z = lev(x, y); rr += 1.2; a1 += g.normal()*.0006
            if last is not None and last-z > 5: q.append((x, y, z+1))
            elif last is not None:
                if len(q) > 2: out_.append(np.array([px(a) for a in q]))
                q = []
            last = z
            if z < 10: break
        if len(q) > 2: out_.append(np.array([px(a) for a in q]))
        return [np.c_[gaussian_filter(T[:, 0], 2, mode='nearest')+np.linspace(0, g.normal()*2, len(T)), np.maximum.accumulate(T[:, 1])] for T in out_]
    for a0 in np.radians((-131, -122, -113, -111, -104, -96, -94, -87, -77, -75, -66, -58, -50)):
        for T in down(a0, R-4):
            if T[-1, 1]-T[0, 1] < 9*K_: continue
            w_ = g.uniform(.7, 1.5)*K_; L_(T, w_*2.6, 0xB9CDD3, load=.45, step=2); L_(T, w_, 0xFBFFFD, step=2, press=(.4, 1, .7))
    for cx, cy, h, r_, ar, wet in CUPS:                           # they run over, each at the lowest place of its lip
        if not wet: continue
        for _ in range(1+(g.random() < .5)):
            a2 = ar+g.uniform(-.75, .75); q = []
            for k in np.linspace(.86, 2.6, 30):
                x, y = cx+np.cos(a2)*r_*k, cy+np.sin(a2)*r_*k; z = lev(x, y)
                if q and (z > q[-1][2]+2 or z < 9): break
                q.append((x, y, min(z, h)+.6))
            if len(q) > 12 and not -70 < cx < 120: T = np.array([px(a) for a in q[:int(g.integers(13, 31))]]); T = gaussian_filter(T, (2.2, 0), mode='nearest'); T[:, 1] = np.maximum.accumulate(T[:, 1]); w_ = g.uniform(.7, 1.3)*K_; L_(T, w_*2.4, 0xCFD9D6, load=.35, step=2); L_(T, w_*.8, 0xF4F6F0, load=.7, step=2, press=(1, 1, .4))
    # the fire lights the foot of the wall, and the one who knocks throws a shadow that is much larger
    Xf, Yf, kf = e.on((20, -740, 0)); yy, xx = np.mgrid[0:H_, 0:W_]; u, w = (xx-Xf)/kf, (Yf-yy)/kf; wall_ = gaussian_filter(on_wall.astype(np.float32), .8*K_); m = 1.1*np.exp(-((u/96)**2+((w-16)/66)**2))*(w > -6)*wall_; m = (m*(.9+.2*s.n(20*K_)))[..., None]
    from PIL import Image, ImageDraw
    im = Image.new('L', (W_, H_)); dr = ImageDraw.Draw(im); S = 5.8; sx, sy = Xf+9*kf, Yf+3*kf; P2 = lambda a, b: (sx+a*S*kf, sy-b*S*kf); ln = lambda q, w_: (dr.line([P2(*a) for a in q], fill=255, width=int(w_*S*kf), joint='curve'), [dr.ellipse([P2(*a)[0]-w_*S*kf/2, P2(*a)[1]-w_*S*kf/2, P2(*a)[0]+w_*S*kf/2, P2(*a)[1]+w_*S*kf/2], fill=255) for a in q])
    ln([(-.85, -.2), (-.55, 3.6)], 1.25); ln([(.75, -.2), (.5, 3.6)], 1.25); ln([(0, 3.4), (0, 6.5)], 2.5); ln([(-.75, 6.9), (.75, 6.9)], 1.5); ln([(0, 7.0), (0, 8.2)], .8); ln([(-.05, 8.75), (.05, 9.15)], 1.75); ln([(-.55, 9.25), (.5, 9.5)], 1.1); ln([(-1.0, 6.7), (-1.75, 4.6), (-1.5, 3.3)], .8); ln([(1.0, 6.9), (2.35, 8.3), (2.2, 10.6)], .85); ln([(2.1, 10.75), (2.35, 10.8)], .95)
    sh = gaussian_filter(np.asarray(im).astype(np.float32)/255, .40*kf)[..., None]*np.clip(wall_, 0, 1)[..., None]; I = s.p.im; lit = np.clip(I*np.array((1.34, 1.08, .78))+np.array((.10, .045, 0)), 0, 1); dark = gaussian_filter(I, (5*K_, 5*K_, 0))*np.array((.42, .41, .47)); s.p.im[:] = I*(1-m)+lit*m; s.p.im[:] = s.p.im*(1-sh*.93)+dark*sh*.93
    M = 8/22.                                                     # how large people are beside this wall
    def man(x, y, col, sit=False, knock=None, h0=8.4):
        X0, Y0, k = e.on((x, y, max(lev(x, y), -6))); h = h0*k; h_ = h*(.64 if sit else 1); L_([(X0, Y0), (X0+h*.7, Y0+h*.07)], h*.16, 0x2B3644, load=.8); sk = 0xC99A78 if g.random() < .6 else 0x8D6248
        if not sit: [L_([(X0+q*h, Y0), (X0+q*h, Y0-h*.3)], h*.13, 0x3B3440, press=(1, 1, 1)) for q in (-.08, .09)]
        L_([(X0, Y0-h_*(.1 if sit else .22)), (X0, Y0-h_*.70)], h*(.40 if sit else .32), col, press=(1.2, 1, .8)); knock and (L_([(X0+h*.08, Y0-h*.64), (X0+h*.22, Y0-h*.84), (X0+h*.20, Y0-h*1.06)], h*.12, col, press=(1, 1, .9)), L_([(X0+h*.20, Y0-h*1.05), (X0+h*.20, Y0-h*1.13)], h*.13, sk)); L_([(X0-h*.02, Y0-h_*.88), (X0+h*.03, Y0-h_*.88)], h*.24, sk if not knock else 0x3A2C2E); L_([(X0-h*.06, Y0-h_*.96), (X0+h*.08, Y0-h_*.96)], h*.15, 0x3A2C2E)
    def hut(x, y, flip=1, l0=28):
        X0, Y0, k = e.on((x, y, max(lev(x, y), -6))); l = l0*k; L_([(X0-l*.45, Y0+l*.02), (X0+l*.7, Y0+l*.035)], l*.07, 0x2B3644); L_([(X0-l*.40, Y0-l*.05), (X0+l*.40, Y0-l*.05)], l*.13, 0x34303A, press=(1, 1, 1)); [L_([(X0+q*l, Y0-l*.03), (X0+q*l+l*.05, Y0-l*.03)], l*.08, 0x8E8C8A) for q in (-.42, -.30, -.18, .24, .34, .43)]
        for q in range(7): f = q/6; L_([(X0-l*(.52-.13*f), Y0-l*(.12+.20*f)), (X0-l*.2, Y0-l*(.11+.24*f)), (X0+l*.2, Y0-l*(.11+.24*f)), (X0+l*(.52-.13*f), Y0-l*(.12+.20*f))], l*.052, mixed(mixed(0x594639, 0xA58A6E, f), 0x8B98A0, .25*(q % 2)), press=(.6, 1, .6))
        L_([(X0-l*.56, Y0-l*.33), (X0-l*.2, Y0-l*.372), (X0+l*.2, Y0-l*.372), (X0+l*.56, Y0-l*.33)], l*.03, 0xD3BD9C); L_([(X0+flip*l*.1, Y0), (X0+flip*l*.1, Y0-l*.17)], l*.12, 0x1F1D26, press=(1, 1, 1)); L_([(X0+flip*l*.17, Y0-l*.19), (X0+flip*l*.19, Y0-l*.02)], l*.035, 0x8A6B58)
    for h_ in ((-84, -842, 1, 27), (-122, -868, 1, 31), (-46, -822, 1, 23), (98, -846, -1, 29), (128, -876, -1, 31)): hut(*h_)
    fx, fy = 22, -872; X0, Y0, k = e.on((fx, fy, lev(fx, fy))); yy, xx = np.mgrid[0:H_, 0:W_]; m = np.exp(-(((xx-X0)/(46*k))**2+((yy-Y0)/(9*k))**2))[..., None]*.62; s.p.im[:] = s.p.im*(1-m)+np.clip(s.p.im*np.array((2.2, 1.5, .95))+.03, 0, 1)*m
    COATS = (0x7C5A4A, 0x4F6470, 0x8A7350, 0x5E5668, 0x9A6A48, 0x58705F); C_ = [(8, -862, 1), (36, -860, 1), (14, -856, 1), (29, -855, 1), (-30, -838, 0), (74, -850, 0), (79, -851, 0), (5, -874, 1), (40, -872, 1), (11, -885, 1), (33, -886, 1)]
    for i, (x, y, sit) in enumerate(C_[:7]): man(x, y, COATS[i % 6], sit)
    a1 = np.radians(-88.6); rr = R+30
    while lev(np.cos(a1)*rr, np.sin(a1)*rr) > 3: rr += 1
    x, y = np.cos(a1)*(rr+2), np.sin(a1)*(rr+2); man(x, y, 0x5E3A34, knock=True, h0=9.)
    for o_, h, w_, c_ in ((-1.4, 5, 3.0, 0xE0702A), (1.4, 5.6, 3.0, 0xE8862E), (0, 8, 2.6, 0xF6B548), (0, 4.2, 1.9, 0xFFE7A0)): L_([(X0+o_*k, Y0), (X0+o_*k*.5, Y0-h*k)], w_*k, c_, press=(1, .8, .3))
    for i, (x, y, sit) in enumerate(C_[7:]): man(x, y, COATS[(i+3) % 6], sit)
    return p


CALM = dict(sun=(-.40, -.38, .84), warm=(.34, .32, .27), cool=(.50, .56, .62)); deep.LIGHT[id(CALM)] = (-.40, -.38, .84)
LIME = (0xFFFFFA, 0xE4E8E6, 0xA3B1BC)


def scene(p, e):
    n, cell, up = 900, .62, 20; xx, yy, s = below.grid(n, cell, 31, up); o = (-n*cell/2, -n*cell/2+up); g = np.random.default_rng(3); t = np.arctan2(yy-2, (xx-2)*.62); fine, mid = s(5, 2), s(20, 3)
    d = np.hypot((xx-2)*.60, yy-2)/(1+.07*np.sin(2*t+1)+.06*np.sin(3*t+.4)+.035*np.sin(7*t)+.02*np.sin(13*t+2))-41      # how far outside of the bank
    step = lambda d, at, h, soft=1.6: h*np.clip((d-at)/soft, 0, 1)**.7
    Z = 3.2+.7*(mid-.5)-step(d, -12+3*np.sin(t*5), 1.3)-step(d, 0, 4.2, 2.2)-step(d, 7+2*np.sin(t*4+1), 9, 3)-step(d, 17+3*np.sin(t*3), 22, 5)-step(d, 31+4*np.sin(t*5+2), 46, 9)-np.clip(d-38, 0, None)*2.6; Z = np.maximum(Z, -235.)
    for a_, w in ((-12, 1.5), (0, 2.)): Z = Z+1.0*np.exp(-((d-a_-3*np.sin(t*5)*(a_ < 0)+w)/1.5)**2)            # each step has a little rim, as on the second shore
    hull = np.hypot((xx-2)/43, (yy+1)/17); Z = Z+3.4*np.exp(-np.clip(hull-.80, 0, None)**2*16)*(hull > .55)      # the lime has climbed up along the boat
    wall = np.hypot(xx-20, yy+300)-424+7*np.sin(xx*.05)+4*np.sin(xx*.13+1); flute = 3.4*np.sin(xx*.21+2*np.sin(xx*.045))+1.2*np.sin(xx*.47+1); ww = wall+flute*np.clip((wall+30)/30, 0, 1); far = np.where(ww > -4, 1.6+np.clip(ww+1, 0, None)*2.6+4*np.sin(np.clip(ww, 0, None)*.55), -3-np.clip(-ww-4, 0, None)*2.4); Z = np.maximum(Z, far); Z = np.minimum(Z, 130)
    white = np.array((.80, .815, .81))*(.90+.10*fine+.05*mid)[..., None]; depth = np.clip(-Z, 0, None)[..., None]; C = white.copy(); thin = (Z < 1.9) & (Z > 0) & (d < -2); C = np.where(thin[..., None], C*np.array((.86, .96, .97)), C)
    k1, k2, k3 = (np.clip(depth/q, 0, 1)**.8 for q in (16, 60, 130)); w = np.array((.60, .84, .84))*(1-k2)+np.array((.25, .55, .64))*k2; w = w*(1-k3)+np.array((.13, .30, .42))*k3; C = np.where(depth > 0, C*(1-np.clip(.25+.75*k1, 0, 1))+w*np.clip(.25+.75*k1, 0, 1)*(.93+.1*mid[..., None]), C)
    def side(x, y, z):
        x, y, z = (np.asarray(a, float) for a in (x, y, z)); q = np.clip(-z, 0, None)[..., None]; c = np.array((.95, .94, .90))*(.92+.07*np.sin(z*.5+2*np.sin(x*.08)))[..., None]; a1, a2 = np.clip(.2+q/42, 0, 1)*(q > 0), np.clip(q/130, 0, 1)**.8; w = np.array((.50, .78, .80))*(1-a2)+np.array((.13, .30, .42))*a2; return c*(1-a1)+w*a1
    v = View(p, Land(Z, np.clip(C, 0, 1), cell, o, side), e, CALM, 9000, 0x33566C, above=900, sizes=below.FINE); return v, Z, o, cell, g, d, t


def boat(b, g):
    """Old planks, and lime that has grown over them"""
    n = 19; u = np.linspace(-1, 1, n); half = lambda q: 12.5*np.clip(1-abs(q)**2.7, 0, 1)**.72+.15; sheer = lambda q: 8.6+5.2*abs(q)**3.2+(1.6*(q < 0)*abs(q)**4); L = 35.; wood = ((0xA48C72, 0x85705C, 0x56494A), (0x97806A, 0x786453, 0x4C4245), (0xAC967C, 0x8E7962, 0x5D4E4C))
    P = lambda q, a, s: (q*L*(1+.03*a), s*half(q)*np.sin(a*np.pi/2)**.8, .6+(sheer(q)-.6)*(1-np.cos(a*np.pi/2)))
    for s in (-1, 1):
        for k in range(4):
            a, c = k/4, (k+1)/4+.02; b.sheet(([P(q, a, s) for q in u], [P(q, c, s) for q in u]), wood[(k+(s > 0)) % 3], (0x7C6857, 0x62524A, 0x40383E), group=f'plank{s}{k}')
        b.tube([P(q, 1., s) for q in u], (.9, 1.0, .9), (0xBCA68A, 0x9A846C, 0x66564F), n=18, group=f'gunwale{s}')
        for q in np.linspace(-.72, .72, 7): b.tube([P(q, a, s*.94) for a in (.25, .5, .75, .98)], .55, (0x8C7662, 0x6C5B4E, 0x463D42), n=5, group=f'rib{s}{q:.1f}')
    for q in (-1, 1): b.tube([(q*L*.93, 0, 1), (q*L*1.0, 0, 7), (q*L*1.05, 0, sheer(q)+2.4)], (1.2, 1.1, .9), (0xA48C72, 0x85705C, 0x56494A), n=6, group=f'stem{q}')
    b.sheet(([(q*L*.9, half(q)*.62, 2.4) for q in u[2:-2]], [(q*L*.9, -half(q)*.62, 2.4) for q in u[2:-2]]), (0x7E6A58, 0x66564C, 0x453C40), group='floor')
    b.sheet(([(21, y, 7.4) for y in np.linspace(-9.4, 9.4, 5)], [(25, y, 7.4) for y in np.linspace(-8, 8, 5)]), wood[0], group='seat'); b.sheet(([(21, y, 7.4) for y in np.linspace(-9.4, 9.4, 5)], [(21, y, 6.) for y in np.linspace(-9.4, 9.4, 5)]), wood[1], group='seat2')
    for s in (-1, 1):                                             # the crust: thick along the top, and it hangs down in folds
        for q in g.uniform(-.98, .98, 64): w = .5+.5*np.sin(q*9+s*2); g.random() < .35+.6*w and b.ball(np.add(P(q, 1., s), (0, 0, .5)), (g.uniform(1.2, 2.6), g.uniform(.8, 1.3), g.uniform(.5, .9)), LIME, group='crust')
        for q in g.uniform(-.9, .9, 40): w = .5+.5*np.sin(q*9+s*2); a = g.uniform(.45, .9); w > .45 and b.limb(np.add(P(q, 1., s*1.03), (0, 0, .2)), np.add(P(q, a, s*1.05), (0, 0, 0)), g.uniform(.6, 1.1), .35, LIME, group='crust')


LINES = []


def sleeper(b, g):
    """An old woman who sleeps on her side, her face to us. Lime lies on her like a second blanket"""
    S, SH, H_ = (0xFFFEF6, 0xE6E8E5, 0x93A2B1), (0xF4F2EA, 0xD3D8D9, 0x8494A4), (0xFAF8F0, 0xC9D1D5, 0x7B8C9D); z = 3.0; INK = 0x54677A
    b.ball((-16.2, .9, z+1.5), (7.0, 5.9, 2.0), SH, rot=(10, 0, 0), group='pillow')
    for x, y in ((-22, 5.2), (-21.6, -3.9), (-10.8, 5.6)): b.ball((x, y, z+1.5), (1.5, 1.3, .8), SH, group='pillow')
    h = np.array((-15.4, .2, z+5.2)); r = 3.7; F = np.array((.16, -.56, .81)); F /= np.linalg.norm(F); Up = np.array((-.84, .46, .22)); Up -= F*(Up@F); Up /= np.linalg.norm(Up); Rt = np.cross(F, Up); at_ = lambda f, u, q: h+r*(F*f+Up*u+Rt*q)
    b.ball(at_(-.30, .30, 0), (r*1.06,)*3, H_, group='hair'); b.ball(at_(-.1, 1.30, .05), (r*.46,)*3, H_, group='bun'); b.ball(h, (r*.95,)*3, S, group='head'); b.ball(at_(.93, -.16, 0), (.50,)*3, S, group='head')
    for s in (-1, 1):
        b.ball(at_(.60, -.30, s*.42), (1.25,)*3, S, group='head'); LINES.append(([at_(.90, .10, s*.17), at_(.86, .00, s*.36), at_(.76, .06, s*.56)], .34, INK)); LINES.append(([at_(.86, .30, s*.20), at_(.80, .34, s*.38), at_(.72, .28, s*.54)], .2, 0xA6B3BE))
    LINES.append(([at_(.90, -.50, -.16), at_(.90, -.54, 0), at_(.88, -.49, .17)], .26, INK))
    for q in (-.62, -.25, .15, .52): LINES.append(([at_(.55, .78, q), at_(.15, 1.12, q*.8), at_(-.1, 1.22, q*.4)], .2, 0xB4C0C9))
    LINES.append(([at_(.62, .70, -.50), at_(.70, .76, 0), at_(.62, .70, .50)], .2, 0xA3B1BC)); LINES.append(([(-27.2, 1.2, z+3.2), (-24.4, 1.2, z+3.2)], 1.5, 0x51636F)); LINES.append(([(-24.2, .6, z+2.6), (-23.0, .2, z+1.9), (-24.2, .4, z+.9)], .5, 0xF2F1EA))
    X = np.linspace(-10.8, 19.5, 34); top = np.interp(X, (-10.8, -7.5, -3, 3, 9, 14, 19.5), (4.6, 7.6, 5.7, 8.4, 5.6, 4.2, 2.4)); mid_ = np.interp(X, (-10.8, -8, -2, 3, 9, 14, 19.5), (.4, .9, 1.4, 1.2, -.6, .8, 1.6)); front = np.interp(X, (-10.8, -7, -2, 3, 8, 12, 19.5), (3.8, 5.0, 4.9, 6.6, 8.2, 5.4, 3.4)); back = np.interp(X, (-10.8, -7, 3, 10, 19.5), (3.6, 4.8, 5.4, 4.4, 2.6)); A = np.linspace(0, np.pi, 11)
    def at(x, a, up=0.):
        f = lambda q: np.interp(x, X, q); r_ = np.sin(a) if 0 < a < np.pi else 0.; y = f(mid_)+(f(back) if np.cos(a) > 0 else f(front))*np.cos(a); return (x, y, z+f(top)*r_**.72+.28*np.sin(x*.7+2*np.cos(a)*2)*r_**.5+up)
    for j in range(len(A)-1): b.sheet(([at(x, A[j]) for x in X], [at(x, A[j+1]) for x in X]), S, SH, group='blanket')
    b.tube([at(X[0], a) for a in A], (1.0, 1.25, 1.0), S, n=14, group='hem')
    for a in (.75, 1.35, 1.95, 2.5): LINES.append(([at(x, a+.05*np.sin(x*.6), .22) for x in np.linspace(-9, 18.6, 16)], .2, 0xA9B7C2))                  # the seams of the quilt are still there under the lime
    for x in (-6, -1, 4, 9, 14): LINES.append(([at(x+.5*np.sin(a*3), a, .22) for a in np.linspace(.35, 2.9, 9)], .2, 0xA9B7C2))
    for x0, a0, x1, a1 in ((-8, 1.5, -3, 2.3), (-7, 1.9, 0, 2.6), (3, 1.5, 9, 2.1), (3.5, 1.9, 8.5, 2.6), (9, 2.2, 15, 1.8)): LINES.append(([at(x0+(x1-x0)*q, a0+(a1-a0)*q, .3) for q in np.linspace(0, 1, 6)], .42, 0x8194A6))
    b.tube([(-9.2, -3.4, z+4.2), (-10.4, -5.0, z+2.6), (-12.0, -4.9, z+2.9)], (1.25, 1.05, .95), S, n=6, group='arm'); b.ball((-12.8, -4.6, z+3.0), (1.5, 1.0, .9), S, group='hand'); [LINES.append(([(-13.0+k*.1, -5.5, z+3.2-k*.5), (-14.1+k*.1, -5.2, z+3.3-k*.5)], .18, INK)) for k in (0, 1, 2)]
    for x in np.linspace(-9, 18, 12): q = at(x, 3.1); b.ball((x, q[1]-.5, z+.2), (g.uniform(1.3, 2.3), g.uniform(.7, 1.2), .5), S, group='spill')
    b.limb((-25.8, 1.2, z), (-25.8, 1.2, z+3.0), 1.3, 1.75, S, group='cup'); b.ball((-25.8, 1.2, z+3.1), (1.35, 1.35, .25), 0x4E6473, group='incup'); b.tube([(-25.3, -.4, z+2.5), (-25.1, -1.7, z+1.8), (-25.4, -.3, z+.9)], .4, S, n=5, group='ear')


def kneels(b, x, y, hand):
    """Taper on her knees beside the boat. Her hat lies next to her, so one sees her face and her dark hair"""
    from people import SKIN, HAIR, COAT, LINING, CREAM, TROUSERS, BOOTS
    b.put(x, y, 0); hand = np.array(hand, float)-(x, y, 0); DARK = (0x4A4374, 0x352F55, 0x241F3C)
    for q in (-2.3, 2.3): b.limb((q, 2.2, 5.6), (q*1.1, -1.4, 2.2), 2., 1.7, TROUSERS); b.limb((q*1.1, -1.2, 1.8), (q*1.1, 5.2, 1.6), 1.6, 1.4, BOOTS); b.ball((q*1.1, 6.2, 1.8), (1.4, 1.6, 1.4), BOOTS)
    b.limb((0, 2.0, 6.2), (0, -1.2, 11.6), 3.1, 2.7, COAT); b.ball((0, -1.6, 12.6), (3.3, 2.1, 2.2), COAT)
    for q in (-1, 1): b.sheet(([(q*1.0, 3.9, 7.5), (q*1.6, 6.8, 4.4), (q*2.6, 9.4, 2.6)], [(q*3.3, 3.2, 7.5), (q*4.6, 6.0, 4.2), (q*5.0, 8.2, 2.5)]), COAT, LINING)
    b.limb((0, -2.0, 13.8), (0, -2.9, 15.3), 1.2, 1.1, SKIN); b.tube([(-2.0, -2.7, 13.9), (0, -4.0, 13.4), (2.0, -2.7, 13.9)], .62, CREAM, n=6)
    sh = np.array((-2.9, -2.0, 13.0)); el = (sh+hand)/2+(-1.5, .4, 1.6); b.limb(sh, el, 1.15, 1.0, COAT); b.limb(el, hand+(0, .8, .5), .95, .85, SKIN); b.ball(hand, (1.35, 1.25, .75), SKIN); [b.limb(hand+(k*.62, -.7, .1), hand+(k*.85, -2.3+.25*abs(k), -.55), .42, .34, SKIN) for k in (-1.5, -.5, .5, 1.5)]
    sh = np.array((2.9, -2.0, 13.0)); h2 = np.array((4.6, -3.4, 9.9)); b.limb(sh, (4.8, -1.6, 11.8), 1.15, 1.0, COAT); b.limb((4.8, -1.6, 11.8), h2, .95, .85, CREAM); b.ball(h2, (1.1, 1.1, .8), CREAM)
    H = np.array((-.5, -3.7, 18.0)); F = np.array((-.36, -.80, .44)); F /= np.linalg.norm(F); Up = np.array((.10, .50, .86)); Up -= F*(Up@F); Up /= np.linalg.norm(Up); Rt = np.cross(F, Up); at = lambda f, u, q: H+3.25*(F*f+Up*u+Rt*q)
    b.ball(at(-.42, .22, 0), (3.75, 3.5, 3.6), DARK); b.ball(H, (3.15,)*3, SKIN)
    for q in np.linspace(-1, 1, 7): b.limb(at(.10, 1.06, q*.5), at(.80-.30*abs(q), .50-.12*abs(q), q*.92), .92, .42, DARK)
    for q in (-1, 1): b.limb(at(.18, .45, q*1.0), at(.25, -.85, q*1.02), .92, .5, DARK)
    b.limb(at(.42, .35, 1.02), at(.48, -.95, 1.04), .5, .3, CREAM); b.ball(at(-.9, -.9, .1), (1.5, 1.5, 2.2), DARK); b.ball(at(1.0, -.12, 0), (.42,)*3, SKIN)
    b.back(); return at


FACE = []


def hat(v, x, y, z):
    """Her hat lies on the lime: one wide flat brim, the orange band, and a low light crown"""
    from PIL import Image, ImageDraw
    from far import lay
    def disc(r, h, dx=0, dy=0, ry=None): return [tuple(4*q for q in v.e.on((x+dx+np.cos(a)*r, y+dy+np.sin(a)*(ry or r), z+h))[:2]) for a in np.linspace(0, 6.283, 60)]
    def mask(*polys):
        im = Image.new('L', (W*4, H*4)); d = ImageDraw.Draw(im); [d.polygon(q, fill=255) for q in polys]; return np.asarray(im.resize((W, H), Image.LANCZOS)).astype(np.float32)/255
    def hull(a, b): from scipy.spatial import ConvexHull; q = np.array(a+b); return [tuple(k) for k in q[ConvexHull(q).vertices]]
    im = v.p.im; yy, xx = np.mgrid[0:H, 0:W]; X0, Y0, k = v.e.on((x, y, z+1)); u, w = (xx-X0)/k, (yy-Y0)/k; want = im.copy(); all_ = np.zeros((H, W), np.float32)
    def put(m, c): nonlocal want, all_; want = want*(1-m[..., None])+c*m[..., None]; all_ = np.maximum(all_, m)
    rgb_ = lambda c: rgb(c)[None, None]; t = np.clip(.5+u/15-w/13, 0, 1)[..., None]
    sh = gaussian_filter(mask(disc(8.6, 0, 3.2, 1.6)), .35*k); v.p.im[:] = im*(1-.42*sh[..., None]*np.array((1., .85, .6))); want = v.p.im.copy()
    put(mask(hull(disc(8.6, .5), disc(8.6, 1.1))), rgb_(0xA9501F)); put(mask(disc(8.6, 1.1)), rgb_(0xD9661F)*(1-t)+rgb_(0xF58A33)*t); put(mask(disc(5.6, 1.2, 1.0, .5)), rgb_(0xB9531C))            # the brim, and the crown's shade on it
    put(mask(hull(disc(4.6, 1.2), disc(4.45, 3.5))), rgb_(0xB2391A)*(1-t)+rgb_(0xDB4A1C)*t); put(mask(hull(disc(4.35, 3.5), disc(3.5, 5.6))), rgb_(0xCDB994)*(1-t)+rgb_(0xF0E2C2)*t); put(mask(disc(3.5, 5.6)), rgb_(0xF8EED6)*(1-.5*(1-t))+rgb_(0xE4D3AE)*.5*(1-t)); put(mask(disc(1.9, 5.5, .2, .1, .8)), rgb_(0xE2D1AC))
    way = np.stack([np.ones((H, W)), np.zeros((H, W))], -1); a = np.arctan2(w/.8, u); ring = np.hypot(u, w/.83) > 4.6; way[ring] = np.stack([-np.sin(a), np.cos(a)*.83], -1)[ring]; lay(v.p, want.astype(np.float32), way, mask=all_ > .35, sizes=((3.2*k, .8*k, .1), (1.1*k, .30*k, .1), (.5*k, .13*k, .1)), miss=(.04, .03), jitter=.02)
    q = [v.e.on((x+a_, y+b_, z+c_))[:2] for a_, b_, c_ in ((3.6, -2.8, 2.2), (6.5, -4.4, 3.4), (9.6, -5.0, 3.0))]; v.p.stroke(q, 1.5*k, 0xFFF8E8, press=(.6, 1, .2), dry=.1, tooth=.1, step=1, pick=0); v.p.stroke(q, .25*k, 0xC9B994, dry=.1, tooth=.1, step=1, pick=0)


def people(v, g, Z, o, cell):
    from small_ones import cup
    from people import LINING, CREAM, BRIM
    z = lambda x, y: level(Z, o, cell, x, y); O = np.array((2, -1, 1.2)); hat(v, -27, 20, z(-27, 20))
    b = Bodies(); b.put(0, 0, 0, -14); cup(b, 'game', np.random.default_rng(4)); b.back(); v.put(b, (11, 18.5, z(11, 18.5)), shadow=(7, 5), hide=False, least=1.)
    v.p.stroke([v.e.on((-2, 18, z(-2, 19)))[:2], v.e.on((9, 24, z(9, 24)))[:2]], 9*U, 0x8FA0B8, multiply=True, dry=.1, tooth=.08, step=2)
    b = Bodies(); b.put(0, 0, 0, -7); boat(b, g); sleeper(b, np.random.default_rng(8)); b.back(); at = kneels(b, -5.2, 15.6, (-8.0, 2.9, 11.5)); v.put(b, tuple(O), hide=False, least=1.); q_ = np.radians(-7); M = np.array(((np.cos(q_), -np.sin(q_), 0), (np.sin(q_), np.cos(q_), 0), (0, 0, 1)))
    OWN = np.array((-5.2, 15.6, 0.)); DARK = 0x2B1D1E; eyes = []
    for q in (-1, 1): eyes += [([at(.94, -.02, q*.38), at(.94, -.20, q*.40)], .98, DARK), ([at(.95, .10, q*.18), at(.95, .15, q*.38), at(.88, .06, q*.60)], .42, 0x352F55), ([at(.90, .46, q*.20), at(.85, .44, q*.54)], .28, 0x4A3A55)]        # her lids are low: she looks at the woman
    eyes += [([at(.92, -.58, -.13), at(.94, -.575, 0), at(.92, -.60, .13)], .24, 0x8A4A40)]
    for L_, f in ((LINES, lambda a: M@np.array(a, float)+O), (eyes, lambda a: np.array(a, float)+O+OWN)):
        for P, w, c in L_:
            if L_ is LINES: P = [a for a in P if np.hypot(*(f(a)-O-(-8.0, 1.6, 11))[:2]) > 3.4 or a[0] < -9.5]
            if len(P) < 2: continue
            T = [v.e.on(f(a)) for a in P]; k = T[0][2]
            if w*k > .55: v.p.stroke([a[:2] for a in T], max(w*k*1.25, 1), c, press=(.5, 1, .5) if L_ is LINES else (1, 1, 1), dry=.1, tooth=.08, step=1, pick=0)


def water(v, Z, o, cell, g, d, t):
    """It is still: a thin light line where it ends, and hardly anything else"""
    for a in (0, 1):
        for q in np.linspace(0, 6.283, 90):
            P = []
            for w in np.linspace(q, q+.05, 4):
                x, y = 2+np.cos(w)*120/.6, 2+np.sin(w)*120; f = np.linspace(.62, .1, 160); k = next((k for k in f if level(Z, o, cell, 2+(x-2)*k, 2+(y-2)*k) > .1), None)
                if k: P.append(v.e.on((2+(x-2)*k, 2+(y-2)*k, 0))[:2])
            if len(P) == 4 and a == 0 and g.random() < .75: v.p.stroke(P, max(.5*U, 1), 0xF4FFFC, dry=.1, tooth=.1, step=2, pick=0)
    for _ in range(26): x, y = g.uniform(-200, 200), g.uniform(-130, 110); l = g.uniform(3, 11); level(Z, o, cell, x, y) < -6 and v.line([(x-l, y, 0), (x+l, y, 0)], .42, 0xBFE0E2)


def boat_(p, e):
    v, *r = scene(p, e); Z, o, cell, g, d, t = r; water(v, Z, o, cell, g, d, t); people(v, g, Z, o, cell)


t0 = time.time()
if what in ('wide', 'foot'): p = wide(out, what == 'foot')
else:
    deep.KEEP = None if below.SMALL else out+'.npz'; e = Eye.game((0, 8, 0), (W, H))
    if what == 'near': e.focal *= 3.1; e.at = np.array((-3, 4, 4.))-e.F*460
    p = Paper(W, H, 0xB9C9CC, 51); boat_(p, e)
p.save(out); print(what, p.marks, round(time.time()-t0), 's')
