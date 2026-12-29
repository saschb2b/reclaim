# Can she see a fire coming and still use it?

29 December 2026. A trial on the dry heath. The first count comes from the sixty throws in the fire study. The rest are my runs of [the throws and hunts](../../game/tests/rules_fire.cpp) and [the way to the stone](../../game/tests/rules_wind.cpp).

| What passes heat | Downwind after 14 seconds | Hurt in 60 throws | Hunters turned in 40 tries |
| --- | ---: | ---: | ---: |
| Flame alone, without a warning | 1,231 | 41 | 40 |
| Wait for every patch of grass to catch | 400 | 0 | 40 |
| Smoke and flame, stop spreading half a second before it goes out | 809 | 2 | 40 |
| Smoke and flame, until it goes out | 1,694 | 2 | 40 |

Run with the wind 0.8 seconds after the first sign. It used to be flame. Now it is smoke. Wait for flame now and 30 of 60 get hurt. Every new burning cell had thirty steps of warning in the five seconds watched after each throw. The wind sent 4,387 embers ahead. Some landed where nothing could burn.

To try the other choice, leave smoke out of the search for the nearest fire. Only 30 of 40 hunters turn before the first wound. At the stone itself the same 120 of 240 turn or fall in both trials. The walker lays down the ashes in 20 of 40, as before.

**Mine.** One fire makes the change look larger than it is. Repeat the spread trial at (700, 480) for seeds 1 through 20. The mean downwind fell from 1,631 cells to 1,377. Upwind it rose from 151 to 198. The first seed passed 1,000 downwind, as did 16 others. The two shapes differ. A coal has to travel before it can start another fire.

On green grass a direct ember still burns. Wet ground passes no heat to the next patch. In the water trial the wind piece still burns 42 cells against 6 without it.

The programs count time in the rules. Only a player can tell whether the picture gives enough warning.
