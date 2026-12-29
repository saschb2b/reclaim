# One land: the plan of the new heath

Written on 29 December 2026 by `maps`, before it stood in the game. The lead chose it out of four drawings. What made us draw it so stands in [maps.md](maps.md). Every place is given as x, y in pixels of the land, which is 5600 wide and 3800 deep, with x to the east and y to the south. Heights are pixels over the bottom of the lake. Taper is 24 high, walks 98 pixels a second and will run about 150. One picture shows 398 x 224.

Whatever has a link is a finding, and I have read that page. ° marks what only a helper of mine has read. **Mine** marks what I thought up, **Measured** what a program read from the drawn land.

## Its story, so that everything fits together

A lake stood here, and at its highest it cut the long wall in the north. Then it broke out through the notch in the south and fell. Where it stood still it left a shore, so the hollow has five of them inside each other, and the wall is the oldest. In the dead bed of the river that ran out there, Taper comes in. Upstream leads to the spring, and she needs no sign for that.

- **Below the wall:** the last mud (2420, 2810), an isle (2790, 2440), the camp (1500, 2300), and in the east the sand that the wind has carried out of the lake (4560, 2480).
- **Above it:** the high heath with the spring and the stone (3180, 770), and the mountains behind it.
- **The wall** is one great drop of about 100. In some places a shelf is left below it, in others its lip has broken off, clefts cut into it, and what has fallen lies at its foot.
- All steps lie north of the hollow, so each of them turns its face to the camera. In the south, where they would look away from us, the ground stays nearly flat.

## The ways, walking and running

There are two ways up, and one short way that has to be opened from above.

| From the notch (2590, 3600) to the spring | Length | Walking | Running | What it has of its own |
| --- | ---: | ---: | ---: | --- |
| The old road, through the camp | 7330 | 75 s | 49 s | the camp and its smoke, the bends in the wall, the wood, the bridge over the old channel |
| The land of the pack, where the wall came down | 6930 | 71 s | 46 s | the waves of sand, the pack in the lee of its step, the field of fallen rock, the view back |
| The dry fall, once it is open | 3040 | 31 s | 20 s | the bed itself |

- **Nobody climbs the dry fall from below.** Its lowest step at (3300, 1740) is 44 high and bare. Above it leans the trunk of a tree that the last flood left there. She pushes it from above, it slides down and stays, and from then on one can climb it. The water that comes back closes this way again, and by then the boats of the camp float.
- **Measured:** whoever leaves both ways and runs straight over the heath still needs 44 seconds walking, 30 running, as long as the fall is closed.
- **Measured:** on every way each picture has an edge or something taller than her in it, but for a few short stretches. The longest is 96 pixels: 1.0 second walking, 0.6 running.

The makers of other open lands count in the same way. In Skyrim one is ["at maximum ~60 seconds away"](https://gamedeveloper.com/design/the-importance-of-content-spacing-and-level-design-in-free-roam-games-)° from something to do, and the size of a land is ["the speed players can move through it"](https://80.lv/articles/veteran-game-world-designer-explains-why-bigger-game-worlds-aren-t-always-better)° and not its pixels.

## From where one sees each place

**Measured:** our picture reaches about 140 pixels ahead of her to the north, and 190 to the sides. So whoever goes straight to a place sees it two seconds before at the most, and 1.4 from below. A way that bends gives more. Nothing in this land can call from far away by its shape alone. Whatever has to draw her on needs something that comes closer than its place: smoke, a trail, water that runs, birds, a sound, or the view from a height.

| Place | From where | Dry | Green | At night |
| --- | --- | --- | --- | --- |
| The way in | the notch (2590, 3440) | the dead bed goes on ahead, with a bank on both sides | the bed runs | the pale mud between dark banks |
| The camp | the west shore (1330, 2420), 3.4 s before | smoke that leans over the shore with the wind | the same, and boats that float | the light of its fire |
| The old road | below it (1190, 2100), 3.7 s before | the bends, light in the dark wall | the same | nothing yet: a lamp of the camp could hang there |
| The channel | the old road, at the bridge (2200, 950), 0.8 s before | its light rim | water in it | nothing yet |
| Where the wall came down | the way of the pack (4880, 1660), 2 s before | a gap in the wall, and rubble | the same | the pack sings there |
| The dry fall | the bridge (3278, 2036) and its foot (3288, 1784), 2.4 s before | a pale streak in the dark wall, and the trunk above it | white water, and one hears it | one hears it |
| The spring | from below (3160, 890), 1.3 s before | the thorn tree beside the stone | light on the water | the stone shines |

What is empty there is still to be made: "nothing yet" means that this place is not finished.

## The way of the first water

### What real water does

- **The front is a low wall.** A geologist who stood beside a flood in a dry valley saw ["an essentially vertical wall of water"](https://calteches.library.caltech.edu/990/1/Desert.pdf) about eight inches high, full of wood and mud, going five miles an hour. The clear water behind it ran faster, over the dirty one, and fell down its front.
- **It is not even.** The same man saw a tongue run ahead of the rest over ground that was still wet, and the water stood higher on one side of the bed.
- **It dries up on the way.** Another flood in that valley stopped because sand and gravel had drunk it.
- **People walk with it.** On the ditches of New Mexico the first water of the year is [walked down the ditch](https://www.dailykos.com/stories/2011/3/26/959611/-)°, with people ahead of it who fork out leaves and twigs, "with the water close on their heels".
- **Simple rules, no special cases.** The maker of From Dust built his water [out of a few rules that hold everywhere](https://gamedeveloper.com/design/the-core-of-i-from-dust-i-)°, because each exception broke another place.

### Its ten stations

It runs 2770 pixels and falls 363. The bed is cut so that a brook 28 wide and 2 deep takes **99 seconds** from the spring to the lowest place. For half of the way its front is slower than her walk, so she can go beside it, look, and overtake it at each place where it waits.

| | Station | Where | From the spring | Bed | Width | There after | What it does |
| --- | --- | --- | ---: | ---: | ---: | ---: | --- |
| 1 | The spring | 3180, 770 | 0 | 364 | 74 | 0 s | It wells up below the stone and waits 3 s behind its sill (371). |
| 2 | First bend | 3105, 1000 | 280 | 343 | 28 | 7 s | **Rushes** between banks, 65 px/s, higher on the outside of each bend. |
| 3 | Old ford | 3195, 1270 | 610 | 324 | 120 | 15 s | **Spreads** thin over gravel, 30 px/s, in threads that find each other. |
| 4 | The fallen tree | 3207, 1545 | 930 | 303, sill 315 | 66 | 31 s | **Waits** 7 s behind a tree and what hangs in it. The pool rises, the first drops come through, then it breaks. |
| 5 | The fall | 3195, 1602 | 985 | 298 to 124 | 30 | 31 s | Falls 174 in three steps, in one second. |
| 6 | The pool below it | 3198, 1705 | 1090 | 124, sill 140 | 84 | 33 s | **Waits** 7 s until the pool is full. She has time to come down. |
| 7 | The cuts in the shores | 3225, 1915 | 1330 | 113 | 27 | 44 s | **Rushes** below the bridge and through each old shore, 75 px/s. |
| 8 | The old fan | 3245, 2200 | 1680 | 54 | 120 | 49 s | **Spreads** in arms, 40 px/s. |
| 9 | The bar of sand | 3015, 2480 | 2040 | 26, sill 36 | 90 | 76 s | **Waits** 18 s, the longest. The wind has laid sand across the bed. It seeps through first, then eats a gap and runs. |
| 10 | The mud | 2420, 2810 | 2770 | 11 to 1 | 260 | 99 s | **Creeps** 25 px/s and fills the cracks before it covers the plates. |

**From where one sees it best:** the stone at the spring (3225, 720), where it begins. The top of the fall (3262, 1540), one step from the tree that holds it: this is the moment that one remembers. The bridge (3225, 1915), where it comes towards her and goes below her. The isle (2790, 2440), from where the fan, the bar and the mud lie in one round. She can walk beside it on its west bank above the fall and on its east bank below.

**Its line, every 80 pixels** (x, y, height of the bed, width):

```
{3180, 770, 364, 74}, {3207, 843, 369, 26}, {3179, 918, 355, 27}, {3125, 969, 348, 27}, {3119, 1038, 340, 28},
{3176, 1097, 334, 29}, {3236, 1157, 329, 33}, {3221, 1228, 326, 83}, {3180, 1294, 323, 123}, {3152, 1362, 321, 116},
{3195, 1430, 317, 34}, {3228, 1500, 305, 61}, {3198, 1576, 306, 31}, {3197, 1658, 174, 34}, {3205, 1739, 135, 48},
{3253, 1803, 131, 30}, {3247, 1876, 119, 27}, {3206, 1937, 109, 27}, {3177, 2002, 97, 28}, {3242, 2056, 86, 28},
{3268, 2133, 69, 67}, {3245, 2200, 54, 120}, {3203, 2264, 44, 137}, {3153, 2324, 35, 141}, {3091, 2388, 28, 99},
{3041, 2446, 32, 79}, {2994, 2512, 30, 55}, {2955, 2575, 20, 35}, {2911, 2648, 14, 38}, {2844, 2707, 10, 54},
{2778, 2740, 7, 76}, {2720, 2760, 6, 90}, {2644, 2776, 5, 139}, {2556, 2790, 3, 187}, {2464, 2803, 2, 236}
```

The banks stand 12 over the bed. The speeds come from its slope and its width with one simple rule. They say how the bed is meant, and how fast it feels is for `water` to try.

Afterwards the lake rises to the old shores at 32, 58, 84 and 108, one with each deed. At 84 the boats float. Only when it is full does it run over the sill in the notch (2590, 3440), which lies at 100. So whoever stands there on the morning after the first water still stands before a dry bed.

## The old channel

People once led the water from the spring to the camp. The channel is 48 wide and 24 deep, with a floor that never rises. It is 2910 long and drops from 380 to 87.

- **It opens in the east, beside the spring** (3150, 742), and its mouth lies 9 higher than the sill of the brook. So the first water goes past it, and the channel stays dry. **Mine:** somebody who closes the old gate at the sill lifts the spring by those 9, and the channel runs. That could be a deed of its own.
- **One comes upon it four times:** at its mouth. Where the old road goes over it on a small bridge (2200, 1030), and a narrow way to the rock above the spring on another (2715, 868). Where it goes below the sand and comes up again, between (1830, 1170) and (1600, 1480). And at the wall, where it goes down a stair into the camp (1600, 2060) and ends at the boats (1890, 2500).
- It keeps the drop at the sand almost level (301), so the wind could fill it there, and nowhere else.

```
{3150, 742, 380}, {2957, 775, 379}, {2771, 850, 370}, {2583, 916, 343}, {2391, 972, 323}, {2199, 1028, 311}, {2007, 1086, 304}, {1828, 1174, 301},
{1673, 1298, 301}, {1601, 1483, 301}, {1590, 1682, 301}, {1587, 1882, 295}, {1599, 2082, 255}, {1696, 2254, 151}, {1817, 2413, 91}
```

## Who sees her

**Measured,** with one of them each over the old road, over the fall, over the fallen wall and at the spring, with the eyes of the pack: 110 pixels at noon, 82 at night.

| Way to the spring | Seen at noon | Round their eyes | Seen at night | Round their eyes |
| --- | ---: | ---: | ---: | ---: |
| Old road | 2.3 s | 0.1 s, 2 s longer | 1.4 s | not at all |
| Dry fall, open | 2.2 s | 0.1 s | 1.5 s | not at all |
| Fallen wall | 3.5 s | 0.1 s, 1 s longer | 1.8 s | not at all |

This counts only what the ground hides. Grass, stones and houses come on top. `rules_channel` and `rules_hours` have to run on the real ground of the channel before it goes in.
