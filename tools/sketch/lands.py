import sys, numpy as np; sys.path.insert(0, 'tools/sketch')
import sketch as s
no = lambda x, y: np.zeros(np.shape(x), bool)
def edge(a, b, x): return s.smooth(a, b, x)

ridge = dict(title='A   The ridge with a gap in it', size=(7680, 4800), seed=3,
  base=lambda x, y: 70 - 60*x/7680 + 620*edge(620, 0, y)**1.3 - 260*edge(4350, 4800, y) + 420*edge(7150, 7680, x) + 60*edge(500, 0, x),
  ridges=[([(2700, 500, 210), (2850, 1200, 230), (2780, 1850, 190), (2800, 2250, 30)], 1100, 330), ([(2800, 2680, 30), (2950, 3150, 200), (2800, 3800, 180), (2900, 4400, 120)], 1000, 300),
          ([(5900, 900, 90), (6200, 1700, 120), (6100, 2500, 70)], 500, 260)],
  dunes=[(4050, 2450, 560, 420, 74, 26), (4700, 2150, 300, 230, 48, 12), (4620, 2820, 260, 200, 40, 12), (3500, 2470, 260, 200, 30, 20)],
  streams=[[(3330, 1190, 98, 130), (3700, 1330, 78, 220), (4300, 1500, 60, 260), (5000, 1850, 44, 280), (5350, 2450, 30, 300), (5250, 3100, 14, 340), (5350, 3500, 6, 300), (5900, 3950, -10, 260), (6100, 4400, -60, 200), (6150, 4800, -190, 200)],
           [(700, 3700, 66, 300), (1500, 3950, 52, 300), (2300, 4350, 30, 260), (2600, 4800, -190, 200)]],
  lakes=[(5000, 3450, 420, 620, -14, 14), (1150, 3500, 480, 330, 44, 60)], knolls=[(5060, 3400, 120, 46), (3850, 1130, 210, 44)], ends=[(6150, 4799), (2600, 4799)],
  sand=lambda x, y: (np.hypot((x-4150)/950, (y-2450)/640) < 1) | (np.hypot((x-3100)/500, (y-2470)/150) < 1),
  ways=[[(0, 2050), (700, 2150), (1500, 2350), (2300, 2480), (2850, 2470), (3300, 2900), (3560, 3300), (4100, 3950), (5050, 4230), (5700, 3750), (5650, 3000), (5420, 2150), (4700, 1500), (3900, 1330), (3400, 1190)],
        [(3400, 1190), (4200, 1020), (5200, 1250), (6000, 1300), (6800, 1750), (7680, 1900)], [(1500, 2350), (2100, 1700), (2720, 1150), (3080, 720), (3500, 850), (3400, 1190)], [(3560, 3300), (3950, 3250), (4550, 3380)]],
  trails=[[(4150, 1010), (4450, 1430), (4980, 2150), (4850, 2900)]],
  places=[(260, 2080, 'She steps over the edge. Ahead a long rise, and in it a notch with pale dust blowing out of it'), (2850, 2470, 'The gap. All the wind of the west goes through here, and so does the road'), (3560, 3300, 'The camp and the mill, close under the ridge. In a west wind nobody here has to hold their hat'), (4050, 2450, 'The sands: what the wind has carried through the gap'),
          (5060, 3400, 'The lake, longest across the wind, with its isle'), (5400, 2300, 'The ford. The dunes have pushed the brook to the east'), (3300, 1180, 'The stone at the thorn tree. Here the water comes out at the foot of the ridge'), (4000, 1080, 'The pack, behind its knoll'),
          (2720, 1150, 'The top. One sees both sides and is smelled on one of them'), (1150, 3500, 'The bog: water that cannot get through the ridge'), (7560, 1890, 'The pass into the next land')])

def shore(x, y, z, bend):
    r = np.hypot((x-3250)/2500, (y-3150)/2350) + bend[0]/2600
    out = z
    for at, high in ((.44, 34), (.62, 52), (.80, 66)): out = out + high*s.smooth(at-.012, at+.03, r)
    return out + 230*s.smooth(.94, 1.22, r) - 0*r
bowl = dict(title='B   The empty lake', size=(6400, 6400), seed=11,
  base=lambda x, y: 6 + 420*edge(700, 0, y)**1.2 + 70*edge(5300, 5900, x) - 330*edge(6000, 6400, y), ridges=[([(700, 1500, 90), (560, 3000, 120), (900, 4500, 80)], 700, 260)],
  dunes=[(5250, 2700, 330, 420, 86, 14), (5000, 3500, 300, 330, 70, 14), (5450, 3300, 260, 260, 60, 10)], after=shore,
  streams=[[(2850, 760, 210, 90), (2900, 1200, 168, 150), (3150, 1600, 116, 190), (3300, 2150, 62, 230), (3250, 2800, 8, 260)], [(3300, 3700, -6, 300), (3150, 4700, -16, 260), (3300, 5500, -34, 190), (3150, 6000, -60, 150), (3200, 6400, -260, 150)],
           [(900, 2100, 150, 120), (1500, 2500, 90, 200), (2300, 3000, 20, 220), (2900, 3200, 2, 220)]],
  lakes=[(3200, 3250, 620, 860, -14, 18)], knolls=[(3420, 3150, 170, 74), (3500, 760, 260, 60), (1950, 4450, 190, 60)], ends=[(3200, 6399)],
  sand=lambda x, y: np.hypot((x-5100)/620, (y-3100)/950) < 1,
  ways=[[(0, 3750), (560, 3800), (1150, 3950), (1500, 3650), (1750, 4300), (2500, 5000), (3130, 5150), (3900, 4900), (4650, 4150), (4550, 3200), (4250, 2300), (3500, 1750), (3060, 1250), (2940, 850)],
        [(1500, 3650), (2300, 3300), (3000, 3400), (3420, 3150), (4000, 2950), (4550, 3200)], [(1500, 3650), (1300, 2700), (1700, 1700), (2500, 1200), (2940, 850)], [(2940, 850), (3900, 900), (5000, 1300), (5700, 1900), (6400, 2050)], [(3130, 5150), (3300, 5600), (3000, 5850)]],
  trails=[[(3650, 720), (3500, 1600), (3000, 2500), (3150, 3000)]],
  places=[(220, 3760, 'She steps over the rim. The whole land lies below her like a dish, ring within ring'), (1500, 3650, 'The camp on the second old shore, close under the western rim'), (3200, 3600, 'The last mud. Where the lake was a hundred years ago one walks today'), (3420, 3150, 'The isle, a hill that one can climb while it is dry'),
          (5150, 3050, 'The sands on the eastern shore: the bed of the lake, blown out of it'), (2900, 1500, 'The stair of the brook: one fall at each old shore'), (2900, 800, 'The stone at the thorn tree on top of the spring'), (3620, 740, 'The pack, behind its knoll'), (3200, 5750, 'The gorge. Here the lake once broke out'),
          (1950, 4450, 'A mound with old graves on the third shore'), (6200, 2030, 'The pass into the next land')])

def wall(x, y, z, bend):
    mid = 2400 + 520*np.sin(y/1250) + 160*np.sin(y/520+1); wide = 760 + 520*np.sin(y/1000+2.2)**2 - 520*np.exp(-((y-6350)/330)**2) - 560*np.exp(-((y-3350)/300)**2)
    u = (x-mid)/wide; out = z + np.where(u < 0, 210*s.smooth(.7, 2.0, -u), 250*s.smooth(.75, 1.35, u)) + 200*np.exp(-((y-6350)/300)**2)*s.smooth(.8, 1.2, np.abs(u)) + 200*np.exp(-((y-3350)/280)**2)*s.smooth(.8, 1.2, np.abs(u))
    return out
def course(y): return 2400 + 520*np.sin(y/1250) + 160*np.sin(y/520+1)
ys = [900, 1300, 2000, 2700, 3350, 4000, 4700, 5400, 6000, 6350, 6900, 7600, 8300, 9000, 9600]; beds = [300, 268, 236, 214, 172, 126, 112, 98, 84, 60, 30, 16, 4, -14, -120]
stair = dict(title='C   Up the dry river', size=(4800, 9600), seed=21, base=lambda x, y: 330 - 335*np.clip(y/9000, 0, 1)**.9 + 330*edge(600, 0, y) - 120*edge(9200, 9600, y) + 260*edge(300, 0, x) + 260*edge(4500, 4800, x), ridges=[], after=wall,
  streams=[[(course(y), y, b, 200 if y in (6350, 3350) else 330) for y, b in zip(ys, beds)], [(700, 4300, 330, 130), (1300, 4500, 220, 200), (course(4700), 4700, 113, 240)], [(4100, 7000, 250, 120), (3300, 7300, 110, 200), (course(7600), 7600, 17, 240)]],
  lakes=[(course(4650)+60, 4650, 430, 560, 90, 118), (1500, 1300, 480, 330, 262, 282)], knolls=[(course(4650)+90, 4600, 110, 56), (3150, 1000, 230, 60)], dunes=[(3250, 8250, 420, 330, 70, 12), (3600, 7800, 260, 220, 50, 8)], ends=[(course(9600), 9599)],
  sand=lambda x, y: np.hypot((x-3350)/620, (y-8100)/650) < 1,
  ways=[[(0, 8350), (700, 8400), (1300, 8150), (course(7600)-260, 7600), (course(6900)-140, 6900), (course(6350)+60, 6350), (course(5700)-250, 5700), (course(4700)-640, 4800), (course(4000)-240, 4000), (course(3350)+60, 3350), (course(2600)+250, 2600), (course(1800)-160, 1800), (course(1100)+60, 1150)],
        [(1300, 8150), (820, 7300), (760, 6300), (900, 5300), (760, 4350), (850, 3300), (1000, 2300), (1500, 1750), (course(1100)-100, 1150)], [(760, 6300), (1500, 6000), (course(5700)-250, 5700)], [(850, 3300), (1500, 2900), (course(2600)+250, 2600)], [(course(1100)+60, 1150), (3500, 1450), (4200, 1800), (4800, 1850)]],
  trails=[[(3280, 1020), (2900, 1900), (course(2700), 2700), (3500, 3300), (3700, 4300), (course(4700)+300, 4700)]],
  places=[(260, 8360, 'She comes in at the bottom, where a river must have been, and no water is in it'), (3300, 8150, 'The sands, against the eastern wall'), (course(6350)+60, 6350, 'The lower narrows. The wind whistles in it, whatever way it comes'), (course(5650)-280, 5650, 'The camp and the mill below the western slope'), (course(4650)+90, 4650, 'The lake that the narrows held back, with its isle'), (course(3350)+60, 3350, 'The upper narrows, with the falls'),
          (course(2700), 2500, 'The high meadow. The pack comes down here at night'), (course(950)+20, 960, 'The stone at the thorn tree. The water starts here'), (3200, 1010, 'The pack, behind its knoll'), (1500, 1300, 'The bog on the roof of the land'), (800, 5000, 'The ridge way: quicker, dry, and always in the wind'), (4650, 1850, 'The pass into the next land')])
LANDS = dict(a=ridge, b=bowl, c=stair)
if __name__ == '__main__':
    name = sys.argv[1]; land = LANDS[name]; z, lake = s.build(land)
    if len(sys.argv) < 3: s.plan(name, land, z, lake)
    else:
        from PIL import Image
        x, y = float(sys.argv[2]), float(sys.argv[3])
        for tag, sun in (('north', (-.01, -.67, .75)), ('south', (-.45, .50, .74))): s.camera(name, land, z, lake, (x, y), sun).save(f'{s.OUT}{name}-{int(x)}-{int(y)}-sun-in-the-{tag}.png')
