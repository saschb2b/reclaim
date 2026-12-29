"""The third way: nobody draws it. The small one who goes with her cannot speak. It lays a lump of the ground before her feet and presses the land into it, as it feels it now: dry while the land is dry, wet when the land is wet."""
from common import *
from cloth import cracks

SIN, COS, G = .83, .56, 6.
SUN = np.array([-.60, -.46, .60])
DUST, WET, SAND, ROCK, MOSS, FIRE = rgb(196, 152, 104), rgb(104, 72, 54), rgb(228, 186, 116), rgb(138, 104, 84), rgb(98, 132, 58), rgb(255, 122, 30)


def shine(high, grid, sun=SUN, far=900):
    """How a surface lies in the light: its slope, its shadows and its hollows. `grid`: the size of a cell."""
    gy, gx = np.gradient(high, grid); k = 1/np.sqrt(gx*gx+gy*gy+1); s = sun/np.linalg.norm(sun); dot = np.clip((-gx*s[0]-gy*s[1]+s[2])*k, 0, 1); lit = np.ones(high.shape, F); up = s[2]/np.hypot(s[0], s[1]); d = s[:2]/np.hypot(s[0], s[1])
    for t in np.geomspace(1.5, far/grid, 26):
        q = np.roll(high, (-int(round(d[1]*t)), -int(round(d[0]*t))), (0, 1)); lit = np.minimum(lit, np.clip((high + t*grid*up - q)/(t*grid*.10+3) + .55, 0, 1))
    hollow = np.ones(high.shape, F)
    for r, much in ((5, .012), (22, .0042)): hollow -= np.clip((haze(high, r)-high)*much*6/grid, -.10, .42)
    return dot*lit, np.clip(hollow, .25, 1.15), gx, gy


def prints(shape, grid, spots, r, deep, seed=2):
    """Dents of a small soft hand without fingers, with its lines."""
    out = np.zeros(shape, F); rng = np.random.default_rng(seed)
    for x, y, a in spots:
        q = int(r*1.6/grid); c, l = int(x/grid), int(y/grid); y0, y1, x0, x1 = max(l-q, 0), min(l+q, shape[0]), max(c-q, 0), min(c+q, shape[1])
        if y1 <= y0 or x1 <= x0: continue
        yy, xx = np.mgrid[y0:y1, x0:x1]*grid; u, v = (xx-x)*np.cos(a)+(yy-y)*np.sin(a), -(xx-x)*np.sin(a)+(yy-y)*np.cos(a); d = np.hypot(u/r, v/(r*.78)); line = np.sin(np.hypot(u+r*.5, v)*2*np.pi/(r*.17)); p = -deep*np.clip(1-d*d, 0, 1)**.7*(1+.07*line) + deep*.22*np.exp(-((d-1.12)/.14)**2)
        m = out[y0:y1, x0:x1]; out[y0:y1, x0:x1] = np.where(np.abs(p) > np.abs(m), p, m)
    return out


def map_page(land, st, W, H, over, scene):
    small = H < 700; w, h = W*over, H*over; k = (.160 if not small else .0765)*over; X0, X1, Y0, Y1 = -2700, 9100, -500, 7000; rng = np.random.default_rng(6); wet = st['wet']; big = 1. if not small else 1.3
    ny, nx = int((Y1-Y0)/G), int((X1-X0)/G); y, x = np.mgrid[0:ny, 0:nx].astype(F); x, y = X0+x*G, Y0+y*G; see = seen(land, st); known = land.at(see, x, y); rough = cloud((ny, nx), 900/G, 3, 4)
    # the lump, with an edge as a hand leaves it; before it the one of home, behind it one that nobody has touched
    bx, by = np.maximum(np.abs(x-3200)-2350, 0), np.maximum(np.abs(y-3200)-2350, 0); d = 930-np.hypot(bx, by) + 110*rough; d2 = 640-np.hypot(x+1650, (y-3700)*1.1) + 90*rough; d3 = 720-np.hypot((x-8050)*1.05, y-2200) + 120*rough
    slab = lambda q, t: t*np.sqrt(np.clip(1-(1-np.clip(q/230, 0, 1))**2, 0, 1)); base = slab(d, 230); on = d > 0
    raw = nd.gaussian_filter(land.z, 26)*.55 + 28*cloud((ny, nx), 1100/G, 8, 3)[::1, ::1][:400, :400].mean(); z = nd.gaussian_filter(land.z, .6); z = np.where(z < 230, z*1.9, 437+(z-230)*.45); inside = (x > 0) & (x < 6400) & (y > 0) & (y < 6400); fade = smooth(0, 420, d)
    ground = mix(np.clip(land.at(raw, x, y), -40, 260), np.clip(land.at(z, x, y), -90, 640), known)*fade; shore = np.where(inside, land.at(land.shore, x, y), 9999.)
    lump = 24*cloud((ny, nx), 620/G, 17, 3) + 6*cloud((ny, nx), 90/G, 18, 3); high = base + ground + lump*(1-known)*fade
    spots = [(rng.uniform(150, 6200), rng.uniform(150, 6200), rng.uniform(0, 3)) for _ in range(56)]; high += prints((ny, nx), G, [(a-X0, b-Y0, c) for a, b, c in spots if land.at(see, a, b) < .25 and land.at(land.shore, a, b) > 200], 150, 24)*np.where(d > 150, 1, 0)
    high += slab(d2, 210) + slab(d3, 330) + 40*cloud((ny, nx), 400/G, 4, 3)*np.clip(d3/300, 0, 1); high += known*5*cloud((ny, nx), 60/G, 19, 3)
    col = mix(WET*(1+.10*rough[..., None]), DUST*(1+.10*cloud((ny, nx), 300/G, 20, 4)[..., None]), np.maximum(known, smooth(0, 60, d2))[..., None])
    gy, gx = np.gradient(haze(high, 2), G); steep = smooth(.45, 1.1, np.hypot(gx, gy)); col = mix(col, ROCK, (steep*known*.75)[..., None]); col = mix(col, SAND, (np.where(inside, land.at(nd.gaussian_filter(land.sand, 3), x, y), 0)*known*(1-steep*.5))[..., None])
    dist = lambda lines: nd.distance_transform_edt(~(strokes((ny, nx), [np.stack([(np.asarray(l)[:, 0]-X0)/G, (np.asarray(l)[:, 1]-Y0)/G], 1) for l in lines], 1) > .3))*G
    # water, or where it was
    brook = dist([s[(land.at(land.shore, s[:, 0], s[:, 1]) > -30) & (s[:, 1] < 6300)] for s in land.streams]); water = np.zeros((ny, nx), bool); wide = 46*big
    high -= 44*np.exp(-(brook/(wide*1.05))**2)*known
    if wet:
        water = ((shore < 0) | (brook < wide*.8)) & (known > .3) | (shore < -60); bed = high.copy(); lake = shore < 0; high = np.where(lake & water, base.max()+34, high); high = np.where(water & ~lake, haze(high, 5)+16, high)
        near = np.minimum(shore, brook); green = np.exp(-np.clip(near-20, 0, None)/520)*known*(1-water)*(1-.6*steep); tuft = cloud((ny, nx), 70/G, 22, 3); green = np.clip(green*1.5 + .35*tuft*green, 0, 1); col = mix(col, MOSS*(1+.30*tuft[..., None]), green[..., None]); high += green*(9*tuft+10*np.abs(cloud((ny, nx), 34/G, 23, 2)))
        bloom = (cloud((ny, nx), 30/G, 29, 1) > .93) & (green > .45); col = np.where(bloom[..., None], np.where((cloud((ny, nx), 300/G, 30, 1) > 0)[..., None], rgb(250, 236, 206), rgb(236, 150, 160)), col)
    else:
        col = mix(col, rgb(214, 186, 150), (smooth(30, -50, shore)*known*.8)[..., None])
        if st['rested']:
            f, t = cracks(np.stack([rng.uniform(2100, 4300, 260), rng.uniform(1900, 4700, 260)], 1)); c = dist([np.stack([a, b]) for a, b in zip(f, t) if land.at(land.shore, *((a+b)/2)) < -10 and max(abs(a-b)) < 900]); m = np.exp(-(c/(11*big))**2)*(shore < 10)*known; high -= 26*m; col = col*(1-.62*m)[..., None]
        col = mix(col, rgb(122, 92, 74), (np.exp(-(brook/(wide*.6))**2)*known*.7)[..., None])
    # her steps, pressed one by one
    step = [even(l, 62*big) for l in st['walked']]; feet = np.concatenate(step); feet = feet[~((land.at(land.shore, feet[:, 0], feet[:, 1]) < 0) & wet)]; home = even(swing([(-1500, 3820), (-1050, 3900), (-700, 3830)]), 62*big); allfeet = np.concatenate([feet, home]); r = 25*big
    m = np.full((ny, nx), 9.9, F)
    for a, b in allfeet:
        q = int(r*1.5/G)+1; c, l = int((a-X0)/G), int((b-Y0)/G); s = (slice(max(l-q, 0), l+q), slice(max(c-q, 0), c+q)); m[s] = np.minimum(m[s], np.hypot(x[s]-a, y[s]-b)/r)
    high += -13*np.clip(1-m*m, 0, 1)**.6 + 5*np.exp(-((m-1.2)/.2)**2); col = mix(col, rgb(255, 238, 200), (.95*np.clip(1.25-m, 0, 1)**.5)[..., None])
    # houses, stones
    flat = high.copy()
    def box(cx, cy, a, b, tall, roof, tone, top):
        nonlocal high, col
        m = (np.abs(x-cx) < a) & (np.abs(y-cy) < b); eave = (np.abs(x-cx) < a*1.12) & (np.abs(y-cy) < b*1.12); g = np.median(flat[m]); v = np.abs(y-cy)/b
        if roof: high = np.where(eave, np.maximum(high, g + tall + roof*np.clip(1.12-v, 0, 1)**.85), high); col = np.where(eave[..., None], top*(1+.10*np.sin(x/9)[..., None]), col); col = np.where((eave & (y-cy > b*1.12-1.6*G))[..., None], np.where((np.abs(x-cx-a*.15) < a*.2)[..., None], rgb(58, 34, 34), rgb(240, 218, 176)), col)
        else: high = np.where(m, np.maximum(high, g+tall), high); col = np.where(m[..., None], tone, col)
    s_ = 1.25*big
    if known[int((3650-Y0)/G), int((1500-X0)/G)] > .5:
        for a, b, t in CAMP[:3]: box(1500+(a-1510)*2.5*big, 3620+(b-3580)*2.7*big, 105*s_, 74*s_, 62, 95, DUST, rgb(232, 170, 84))
    box(-1650, 3560, 170*s_, 115*s_, 85, 110, DUST, rgb(232, 170, 84))
    if known[int((MOUND[1]-Y0)/G), int((MOUND[0]-X0)/G)] > .5:
        for i in (-1, 0, 1): box(MOUND[0]+i*85, MOUND[1]-20, 21, 16, 105-20*abs(i), 0, rgb(168, 160, 158), 0)
    if known[int((STONE[1]-Y0)/G), int((STONE[0]-X0)/G)] > .5: box(STONE[0]+90, STONE[1]+20, 42, 26, 190, 0, rgb(176, 168, 164), 0)
    fires = []
    for a, b in st['rested']:                                 # where she has rested: a thumb of soot with something that still glows
        q = np.hypot(x-a, y-b)/(58*big); high += -34*np.clip(1-q*q, 0, 1)**.5 + 12*np.exp(-((q-1.12)/.16)**2); col = mix(col, rgb(34, 24, 26), np.clip(1.5-q*1.3, 0, 1)[..., None]); fires.append(np.exp(-(q/.42)**2)*(1+.6*cloud((ny, nx), 26/G, 33, 1)))
    a, b = st['at']; way = np.array(st['look'])/np.hypot(*st['look']); t, s = (x-a)*way[0]+(y-b)*way[1], -(x-a)*way[1]+(y-b)*way[0]   # three strokes before her: she looks there
    look = np.zeros((ny, nx), F)
    for lean in (-.45, 0, .45):
        q = np.hypot(np.clip(np.abs(t-390*big)-160*big, 0, None), s-lean*t)/(27*big); look = np.maximum(look, np.where(t > 0, np.clip(1.5-q*1.2, 0, 1), 0))
    high += 14*np.clip(look, 0, 1)**.5; col = mix(col, FIRE*1.1, look[..., None])
    lit, hollow, gx, gy = shine(high, G); fresh = rgb(255, 236, 206)*1.12; cool = rgb(120, 142, 190)*.62; pic = col*(fresh*lit[..., None] + cool*hollow[..., None]*.9)*1.0
    damp = np.clip(1-known, 0, 1)*(d > 0) + .9*(d3 > 0) + (.35 if wet else 0)*known; half = np.array([SUN[0], SUN[1]+.75, SUN[2]+.9]); half /= np.linalg.norm(half); n = 1/np.sqrt(gx*gx+gy*gy+1); spec = np.clip((-gx*half[0]-gy*half[1]+half[2])*n, 0, 1)**38; pic += (spec*damp*.20*np.clip(lit+.2, 0, 1))[..., None]*rgb(220, 228, 255)
    if wet:
        ripple = .5*cloud((ny, nx), 150/G, 51, 3)+.5*np.sin(y/46+2.5*cloud((ny, nx), 500/G, 52, 2)); deep = smooth(0, -420, shore); sky = mix(rgb(120, 188, 206), rgb(28, 92, 134), deep[..., None])*(1+.09*ripple[..., None]); sky += (np.clip(ripple-.62, 0, 1)*1.1)[..., None]*rgb(255, 246, 226)*(.4+.6*deep)[..., None]; foam = np.exp(-((shore+22)/16)**2); sky = mix(sky, rgb(226, 238, 230), (foam*.6)[..., None]); shade = np.clip(.45+.62*lit/ (SUN[2]/np.linalg.norm(SUN)), 0, 1.05)
        pic = np.where(water[..., None], sky*shade[..., None], pic)
    pic = mix(pic, FIRE*np.array([1.05, 1.0, .9], F), (look*.55)[..., None])
    for f in fires: pic += (f*1.5)[..., None]*rgb(255, 110, 26)
    # seen as in the game: tilted
    top = (176 if not small else 80)*over; full = lambda a, b: nd.map_coordinates(high, [np.clip((b-Y0)/G, 0, ny-1), np.clip((a-X0)/G, 0, nx-1)], order=1); x0 = 3200-w/2/k; xs, gy_ = tilt(full, x0, x0+w/k, Y0, Y1-20, (h, w), SIN, COS, k, top)
    g = np.nan_to_num(gy_, nan=Y0); c = [np.clip((g-Y0)/G, 0, ny-1), np.clip((np.broadcast_to(xs, g.shape)-X0)/G, 0, nx-1)]; out = np.stack([nd.map_coordinates(pic[..., i], c, order=1) for i in range(3)], -1)
    body = nd.map_coordinates((np.maximum(np.maximum(d, d2), d3) > 0).astype(F), c, order=1)*np.isfinite(gy_)
    earth = np.asarray(scene.resize((w, h), Image.LANCZOS), F)/255; earth = haze(earth, 26*h/1080)*rgb(150, 138, 150)*.80; fall = haze(np.roll(body, (int(12*h/1080), int(16*h/1080)), (0, 1)), 15*h/1080); yy, xx = np.mgrid[0:h, 0:w].astype(F); earth *= (1-.35*np.hypot(xx/w-.5, yy/h-.5))[..., None]; out = mix(earth*(1-.78*fall)[..., None], out, body[..., None])
    p = np.array([(a-x0)*k, b*SIN*k - float(full(np.array([a]), np.array([b]))[0])*COS*k + top]); figure(out, *p, 50*h/1080*(1 if not small else 1.25)); return out


def figure(out, x, y, r):
    """Taper as the small one makes her: a cone, and the hat above all."""
    h, w = out.shape[:2]; yy, xx = np.mgrid[0:h, 0:w].astype(F); q = (slice(max(int(y-2.2*r), 0), min(int(y+r), h)), slice(max(int(x-2*r), 0), min(int(x+2*r), w))); u, v = (xx[q]-x)/r, (yy[q]-y)/r; p = out[q]
    p *= (1-.62*np.exp(-((u-.30)/.62)**2*1.4-((v-.06)/.24)**2*1.4))[..., None]
    t = np.clip((v+.95)/1.0, 0, 1); half = .13+.27*t; m = np.clip((half-np.abs(u))*r+.5, 0, 1)*np.clip((v+.95)*r, 0, 1)*np.clip((.02+.10*np.sqrt(np.clip(1-(u/.4)**2, 0, 1))-v)*r+.5, 0, 1); s = u/half; body = rgb(44, 134, 108)*np.clip(.92-.55*s-.18*s*s, .25, 1.3)[..., None]; p[:] = mix(p, body, m[..., None])
    d = np.hypot(u/.66, (v+.98)/.36); m = np.clip((1-d)*r*.4+.5, 0, 1); brim = rgb(250, 132, 40)*np.clip(1.0-.28*u-.35*(v+.98)-.20*np.exp(-((d-.55)/.16)**2), .3, 1.25)[..., None]; under = np.hypot(u/.66, (v+.93)/.38) < 1; p[:] = np.where((under & (m < .5))[..., None], p*.45, p); p[:] = mix(p, brim, m[..., None])
    d = np.hypot(u/.32, (v+1.16)/.30); m = np.clip((1-d)*r*.3+.5, 0, 1); dome = rgb(255, 176, 84)*np.clip(1.02-.42*u/.32-.35*(v+1.16)/.3, .35, 1.25)[..., None]; p[:] = mix(p, dome, m[..., None]); out[q] = p


def pause(scene, W, H, over, words, title, below, chosen=0):
    small = H < 700; w, h = W*over, H*over; k = h/1080; z = 1 if not small else 1.45; y, x = np.mgrid[0:h, 0:w].astype(F); g = 1/k
    right = (.40*w if not small else .66*w); cx, cy, rx, ry = (.055*w+right)/2, h*.5, (right-.055*w)/2, h*.455; q = 90*k; d = q-np.hypot(np.maximum(np.abs(x-cx)-rx+q, 0), np.maximum(np.abs(y-cy)-ry+q, 0)) + 13*k*cloud((h, w), 260*k, 3, 4)
    high = 34*np.sqrt(np.clip(1-(1-np.clip(d/(34*k), 0, 1))**2, 0, 1)) + 2.6*cloud((h, w), 170*k, 5, 3) + .7*cloud((h, w), 12*k, 6, 2); spots = [(cx+rx*a, cy+ry*b, c) for a, b, c in ((.62, -.80, .4), (.78, -.70, 1.9), (.70, .84, 1.0), (.84, .22, 2.4), (.80, .52, .2), (-.86, .72, 1.4))]; high += prints((h, w), 1, spots, 46*k, 7)
    col = np.ones((h, w, 3), F)*DUST*(1+.07*cloud((h, w), 200*k, 8, 4)[..., None]); x0 = w*.10; dent = np.zeros((h, w), F); paint = np.zeros((h, w), F)
    def press(lines, wide, deep, fill=False):
        nonlocal dent, paint
        m = strokes((h, w), lines, wide) > .5; e = nd.distance_transform_edt(m); o = nd.distance_transform_edt(~m); dent = np.maximum(dent, deep*np.clip(e/(wide*.42), 0, 1)**.6) - deep*.16*np.exp(-((o-2.2*k)/(2.4*k))**2)*(~m)
        if fill: paint = np.maximum(paint, nd.gaussian_filter(m.astype(F), .8*k))
    press(write(title, x0, h*.19, 72*k*z, 4)[0], 13*k*z, 15); press(write(below, x0+3*k, h*(.19+.068*z**.5), 29*k*z, 5)[0], 5*k*z, 8)
    for i, text in enumerate(words):
        yb = h*(.42+.095*i); lines, end = write(text, x0, yb, 42*k*z, 9+i); press(lines, 7.6*k*z, 11, i == chosen)
        if i == chosen: press([np.array([[x0-2*k, yb+20*k*z], [end+4*k, yb+18*k*z]])], 7*k*z, 9, True)
    for i, (sign, text) in enumerate((('A', 'Choose'), ('B', 'Back'))):
        r = 18*k*z; bx = x0 + r*.4 + i*w*(.125 if not small else .27); q_ = np.hypot(x-bx, y-h*.925)/r; high += 9*np.sqrt(np.clip(1-q_*q_, 0, 1)) - 3*np.exp(-((q_-1.12)/.1)**2); col = mix(col, rgb(236, 206, 158), np.clip((1.05-q_)*8, 0, 1)[..., None]); press(write(sign, bx-L[sign][0]*r*.95/7.4/2, h*.925+r*.48, r*.95, 3, .03)[0], 4.2*k*z, 5); press(write(text, bx+r*1.6, h*.925+10*k*z, 26*k*z, 12+i)[0], 4.8*k*z, 7)
    high -= dent; lit, hollow, gx, gy = shine(high, g, np.array([-.55, -.60, .62]), 120); soot = np.clip(dent/9, 0, 1); col = col*(1-.58*soot)[..., None]; col = mix(col, FIRE, paint[..., None]); cool = rgb(120, 142, 190)*.62; pic = col*(rgb(255, 236, 206)*1.12*lit[..., None] + cool*hollow[..., None]*.9)
    n = 1/np.sqrt(gx*gx+gy*gy+1); spec = np.clip((-gx*-.3-gy*-.1+.95)*n, 0, 1)**40; pic += (paint*spec*.35)[..., None]; pic += (paint*.16)[..., None]*FIRE; body = np.clip(d/k+.5, 0, 1); behind = np.asarray(scene.resize((w, h), Image.LANCZOS), F)/255; fall = haze(np.roll(body, (int(16*k), int(20*k)), (0, 1)), 18*k); behind = haze(behind, 3.5*k)*.80*(1-.70*fall)[..., None]; return mix(behind, pic, body[..., None])
