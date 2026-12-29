"""Taper as a rough shape, to stand beside things and to say how large they are. Her body is made elsewhere: skill `characters`."""
import numpy as np

SKIN, HAIR, COAT, LINING, CREAM, TROUSERS, BOOTS, BRIM = (0xE6AC7E, 0xCB8C62, 0x9C624C), 0x352F55, 0x2F9079, 0xEE6A22, 0xF0E2C2, 0x43406F, 0x6E4A34, 0xD9742E


def taper(b, x=0, y=0, looks=0, wind=(1, 0), z=0, blow=1., lean=4, arm=None, tip=26):
    """looks: degrees, 0 towards the eye, 90 to the right. wind: where it blows to, on the ground"""
    a = np.radians(looks); f = np.array([np.sin(a), -np.cos(a), 0]); l = np.array([np.cos(a), np.sin(a), 0]); u = np.array([0, 0, 1.]); w = np.array([wind[0], wind[1], 0.])*blow; b.put(x, y, z); P = lambda s, d, h: l*s+f*d+u*h+w*h*lean/220
    for s, d in ((-2.1, .9), (2.1, -.7)):
        b.limb(P(s, d-.2, .9), P(s, d+1.5, .7), 1.35, 1.1, BOOTS); b.limb(P(s, d-.2, 1.2), P(s*.95, d-.2, 4.6), 1.35, 1.5, BOOTS); b.limb(P(s*.95, d-.2, 5), P(s*.75, 0, 8.6), 1.5, 1.8, TROUSERS)
    b.limb(P(0, 0, 11.2), P(0, 0, 8.6), 1.5, 3., COAT, flow=-u); b.ball(P(0, 0, 13), (2.4, 1.8, 2.2), COAT, rot=(looks, 0, 0), flow=l); b.limb(P(0, 0, 10.9), P(0, 0, 11.2), 1.8, 1.8, BOOTS, flow=l)
    for s in (-1, 1):                                                                # the two tails, with the wind in them
        t = [P(s*2.2, -2.2, 11)+w*0, P(s*2.9, -3.4, 7.6)+w*2.4, P(s*3.4, -3.4, 5.2)+w*5.4+u*.5, P(s*3.2, -3., 4.4)+w*8+u*1.6]; e = [P(s*.3, -2.3, 11), P(s*.4, -3.8, 7.4)+w*2.4, P(s*.8, -4., 4.8)+w*5.2, P(s*1.6, -3.4, 4.)+w*7.6+u*1.2]; b.sheet((t, e), COAT, LINING)
    b.limb(P(0, 0, 14.4), P(0, .2, 16), .95, .95, SKIN)
    for s in (-1, 1):
        hand = P(s*3.9, 1.5, 9.2) if arm is None or s < 0 else P(6.8, .6, 20) if arm == 'hat' else np.asarray(arm, float)-np.array([x, y, z]); el = (P(s*2.9, -.8, 12.6)+hand)/2+l*s*1.2-f*.6; b.limb(P(s*2.6, -.5, 13.1), el, .9, .8, SKIN); b.limb(el, hand, .95, 1., CREAM if s < 0 else SKIN)
    H = P(0, .5, 18.); b.ball(H, (3.1, 3., 3.5), SKIN, rot=(looks, 0, 0)); b.ball(H-f*1.1+u*.5, (3.4, 3.1, 3.6), HAIR, rot=(looks, 0, 0)); b.limb(H+l*2.6+f*1.3+u*1, H+l*2.7+f*1.1-u*3.8, .8, .5, HAIR); b.limb(H-l*2.5+f*1.7+u*1.2, H-l*2.7+f*1.4-u*2., .55, .3, CREAM)
    q = H-f*3.6-u*1; b.tube([q, q-u*2.5-f*1+w*1.6, q-u*3.6-f*.8+w*5, q-u*3.4+w*8.6], (1.1, 1., .75, .35), HAIR, n=8)
    # The hat sits on the back of her head, so that the face is seen from above
    c, n = np.cos(np.radians(tip)), np.sin(np.radians(tip)); U = u*c-f*n; G = f*c+u*n; T = H+U*1.9-f*.4; r = (looks, -tip, 0)
    b.ball(T, (8., 7.4, .6), BRIM, rot=r); b.ball(T-U*.35, (7.9, 7.3, .7), 0x35272C, rot=r); b.limb(T+U*.7, T+U*1.3, 3.5, 3.3, LINING, flow=l); b.limb(T+U*2, T+U*2.6, 3.2, 2.9, CREAM, flow=l)
    for i in range(3): b.limb(T-l*(2.6+i*.4)-G*1.+U*1.1, T-l*(7.2+i*.3)-G*(2.4-i*1.3)+U*(2.4+i*.3), .36, .3, CREAM)
    b.limb(P(-3.2, -.4, 9.6), P(-4.4, -3.4, 3.2), .8, .65, BOOTS)
    for s in (-1, 1): b.dab(H+l*s*1.35+f*3.05-u*.15, .95, 0x2B1D1E, f, .1)
    b.dab(H+f*3.1-u*1.7, .35, 0x9A4B3E, f, 1.4); b.back(); return H
