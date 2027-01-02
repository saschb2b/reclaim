# What a picture costs

Run `python3 tools/reclaim.py cost` before and after a change, on the same PC. Let other work on the graphics chip finish first.
The command builds the game and takes a place in the [queue](TESTING.md#working-together). Keep the first table before running it again.
It prints Markdown and leaves the tables and readings under `.build/cost`.

| Add to the command | What it measures |
| --- | --- |
| Nothing | Every 37th picture and each arrival, at three sizes. A separate walk measures the parts at 1080p. |
| `full` | Every picture at each size. Use this to find the worst hitch. |
| `parts` | Only the walk that times the parts of the picture. |
| `qualities` | A short walk at 1280 by 720 at each quality, once for the processor and once for the chip. |
| `start` | Opens the normal window three times. Measures the first loading picture and the yard on the title screen. Tries the ordinary start, then an empty file for shaders, then what the second run saved. |
| `fresh` | Copies the game into two new folders in turn. Starts each copy twice. Leaves the driver's cache alone. |
| `soak` | Ten minutes at 1080p in her yard. The game keeps running at 60 steps a second. |
| `--program FILE` | Use a downloaded game that knows `--cost`. This works with any row. |

## Is a change slower?

Run `python3 tools/reclaim.py cost --compare BEFORE AFTER yard` with the paths of two programs built with the moving clock.
Leave out `yard` for the whole walk. Choose `heath` for both states of the land, `dry` before the spring opens or `awake` afterwards.
Use `lake` for the bowl and its rim after the spring opens. The rim extends 60 land pixels on the short axis.

Both programs play every step. They draw at Full, 1920 by 1080, only where asked and only when she moves or arrives.
For a hitch while she stands still, use `full`. The two programs take turns of 30 steps and swap the lead each turn.
The clock starts after the handoff. After two minutes the next handoff gives the card back to anyone waiting.
Even if a program stalls we stop it within three minutes. Run the command directly so it can give up its place.
The two CSV files keep arrivals. The report in `.build/cost/paired.md` leaves those out. Different routes stop the comparison.

We count late pictures over 1/60 s. Positive differences mean more time or more late pictures after the change.
Neighbours can share one interruption. We keep each 60-step section together and [resample blocks](https://otexts.com/fpp3/advanced.html#bootstrapping-and-bagging)
2,000 times. The middle 95% of the differences gives a range. If it crosses zero, try again before calling it a win or a loss.
Choose the widest useful range for the mean difference before starting. The default is 0.5 ms. Use `--limit 0.1` for a smaller change.
If the range is wider or fewer than ten sections have pictures, the report says it cannot tell and gives no table.
A load that lasts several sections or favours one program can still fool this check. It measures play with the menus closed.

## What the walk measures

The controller plays from her yard to the ending and back. The game takes every step even in the short run.
It draws at full quality in a hidden window. The clock starts when the view receives the step. It stops after the swap when the chip is done.
That includes waiting for the chip. It leaves out the rules, controller, monitor refresh and the time we take to write the readings.
We count the first picture of each land. Its preparation has its own clock.

A `late` row names a shader first prepared while drawing that picture. The report lists these away from arrivals.
In the quick walk a name can appear later because the walk skips pictures. Use `full` for the step.
The driver can also hold up the first draw of a program that was already linked. Look at the time even when the list is empty.

The median is the middle picture. P99 is the time that covers 99 in 100 pictures, rounded up to a whole rank.
Look at the worst picture too. A single long stop can disappear even in P99. The place is where she stood, in game coordinates.
The short run can miss a stop. Its pictures also have more steps of movement to catch up with.

**Proposed limit.** At 60 pictures a second we have 16.67 ms for the whole step. Aim for at most 12 ms for the picture at P99.
Leave the rest for the rules, input and other work. Look into any one picture over 33 ms and any pause over 100 ms while loading.
Use steady play for automatic quality. The first draw can include work that happens only once.

## What we can measure

The loading clock starts just before asking the system to start the program. It includes opening the window.
The file for shaders lives only for that test. The count of shaders taken back says whether it worked.
The graphics driver can keep its own copies. We never erase them.

The parts use timestamps on the chip between changes of shader. The game repeats the route for these so the clocks do not slow the other runs.
Each interval includes any wait for more work. One shader can do several things. In particular a tree can cast a shadow, appear in water and receive light.
Count that work with the shader that did it. So these times tell us where to look. Taking one thing away need not save that many milliseconds.
The memory column is the middle amount of physical memory that the process used, in MiB. It leaves out the chip's own memory.

## On the team PC

Windows, Ryzen 9 5900X, 32 GiB of RAM, Radeon RX 7900 XTX, driver 32.0.32029.2010. Others were working on the PC too.
There was no second physical chip to test. We have no numbers for a weak chip.
The early runs used the SATA drive C for the program. The game used Full, the third of the four qualities.
The driver managed its own cache. We could not verify its location or contents.

### The pause menu while she walks

We compared `e4dd909` with `f4dcd0b` (the pause menu). Both had the same paired clock added.
The programs ran from NVMe on a busy PC at Full, 1920 by 1080. The menu stayed closed.
We left out steps 0 and 4,040 when she entered the yard and the heath. The worst picture in both came at step 1,650 in the yard.

| Walk | Pictures | Median ms | P99 ms | Worst ms | Over 1/60 s |
| --- | ---: | ---: | ---: | ---: | ---: |
| Before | 14,847 | 8.29 | 20.39 | 470.35 | 600 |
| After | 14,847 | 8.15 | 20.55 | 430.87 | 543 |

Across 42 sections the mean changed by -0.101 ms per picture. The 95% range went from -0.277 to +0.050 ms.
Late pictures per thousand changed by -3.84, with a range from -10.19 to +1.95. Neither showed a clear change.

### Ten minutes in the yard

We left her standing where the game begins. The rules, wind and picture kept moving for 36,300 steps.
The run used the game at `b75f0a6` with the clock added, before the title screen came in. Full quality, 1920 by 1080.

| Minute | Median ms | P99 ms | Worst ms | Median MiB |
| --- | ---: | ---: | ---: | ---: |
| First | 9.22 | 17.42 | 636.56 | 239.7 |
| Last | 6.63 | 9.86 | 70.03 | 208.9 |

The first picture was the slowest. Memory peaked at 297.7 MiB. Neither the usual time nor memory rose over ten minutes.
This tests staying in one place. It cannot say what happens if one loads the land again and again.

### Waiting for the first picture

The [Windows download at a602f93](https://github.com/saschb2b/reclaim/actions/runs/52534518716) opened at 1920 by 1044.
On two starts we saw a black window, then a small gold dot on a nearly black ground after 1.39 and 1.15 seconds.
The line and the word *Loading* fade in after a second of preparation. The window can freeze on that picture.

In the first local 1080p run at `b75f0a6`, the dot appeared at 1.48 s and the yard at 33.20 s.
Of that wait, 30.45 s went into the first draw **after** the land was ready. The loading picture could not move then.
On the next launch the dot appeared at 0.55 s and the yard at 2.52 s. The first draw took 0.64 s.
We do not know what the driver already had on either start.

The title test at `a602f93` with the clock added used the same window and Full quality.
The times begin at launch. The last column counts what the engine could reuse from its own file.

| Program / shader file | Test | Loading s | Yard s | Longest pause s | Reused |
| --- | --- | ---: | ---: | ---: | ---: |
| SATA / none | Normal start | 0.92 | 2.25 | 0.57 | 0 of 91 |
| SATA / SATA | Empty | 0.43 | 1.79 | 0.66 | 0 of 91 |
| SATA / SATA | Repeat | 0.59 | 5.51 | 3.93 | 7 of 91 |
| NVMe / none | Normal start | 1.46 | 26.75 | 24.47 | 0 of 91 |
| NVMe / NVMe | Empty | 0.54 | 1.79 | 0.60 | 0 of 91 |
| NVMe / NVMe | Repeat | 0.65 | 5.51 | 4.01 | 7 of 91 |

The full file made this run slower. The engine compares the two ways and gives up when the file keeps losing.
Do not turn this file on by default for this chip.
The NVMe test used the identical executable after moving it to drive D. The first draw stalled again.
We changed the location and could not control the driver's cache. The difference cannot tell us which disk is faster.

### Two new downloads

We wanted the player to see movement within two seconds and no gap longer than 100 ms after that.
The first draw includes work the driver puts off until it actually needs the program.
On the Radeon even a separate OpenGL context stopped for 1,228 ms. On Windows we now move the grass without calling OpenGL.

We copied the release build to two new folders on NVMe and started each twice at 1920 by 1044.
The old build used `57d0102` with the clock added. The new one used `9640880`.
Neither used an extra shader file. We did not empty the driver's cache. A new folder was enough to reproduce the long wait here.

| Start | Loading s | Yard s | Longest gap ms | Extra line |
| --- | ---: | ---: | ---: | --- |
| Before, first | 1.24 / 1.23 | 25.85 / 21.57 | 23509 / 19421 | No |
| Before, repeat | 0.64 / 0.56 | 2.04 / 1.93 | 672 / 668 | No |
| Now, first | 1.57 / 1.20 | 12.84 / 11.81 | 57.6 / 54.1 | Yes |
| Now, repeat | 0.63 / 0.67 | 1.99 / 2.01 | 40.4 / 39.8 | No |

The first column of times ends when the program sends the first loading picture. The screen may show it a little later.
The command also reports time from launch to the second loading picture. In these two folders the grass moved again
13.26 and 15.13 ms after the first picture, about 1.58 and 1.22 seconds after launch.
The gaps include the handover to the title. The yard used to prepare 91 shaders and now prepares 32.
The driver can still stop when something else first appears in play. These figures say nothing about that.

| Who | Why | What we take | What costs too much here |
| --- | --- | --- | --- |
| [Guerrilla and players](https://www.reddit.com/r/horizon/comments/jnuv1q/) | Horizon Zero Dawn let the menu open while shaders compiled. | Let the player see movement. Some who skipped the wait reported stutters. | Some players also disliked waiting again at each start. Tell them when we see a long draw. |
| [Epic](https://www.unrealengine.com/tech-blog/game-engines-and-shader-stuttering-unreal-engines-solution-to-the-problem) | Recording a playthrough finds pipelines before they can interrupt play. | Draw the real title view before showing it. | A list can miss new content. The game changes daily. |
| [Microsoft](https://devblogs.microsoft.com/directx/advanced-shader-delivery-whats-new-at-gdc-2026/) | Delivering shaders compiled for the device saves work at launch. | Let the driver keep what it can use again. | We ship one file for many cards and drivers. This delivery system is for DirectX. |
| [Khronos](https://registry.khronos.org/OpenGL/extensions/OES/OES_get_program_binary.txt) | An optional extension lets OpenGL ES 2 load a program again. | Keep the source in the game. | A driver change can invalidate a binary. Our test file also made repeats slower here. |

### Beyond at 24e09752

We compared `f2be5db` with `1bd3df7` on the same PC. Both include the last evening. Full quality, programs on NVMe.
We left the driver's cache alone. Each copy started in a new folder, without a shader file.

| From launch | Before, two copies | After, two copies |
| --- | ---: | ---: |
| Second moving picture, s | 1.24 / 1.19 | 1.38 / 1.21 |
| Title, s | 12.26 / 11.48 | 11.54 / 11.82 |
| Longest gap, ms | 58.2 / 65.7 | 53.2 / 56.4 |
| Title on the next launch, s | 1.81 / 2.07 | 1.87 / 2.12 |

Both prepared 32 programs. For a separate trial we summed wall time inside `Shader::prepare` through the first title.
The first draw ran from setting `drawing` in `Play::first_picture` through reading back one pixel. These times overlap.
We ran old, new, new, old, each in another fresh folder. A separate set of still pictures was drawing too.

| Work | Before, s | After, s |
| --- | ---: | ---: |
| Shader preparation | 5.65 / 6.10 | 5.60 / 6.11 |
| First draw | 9.60 / 10.51 | 10.30 / 10.54 |

There is no clear gain for Full. [Beyond's shorter shader texts](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond/pull/192) mainly help the lower qualities.
[Beyond tested this Radeon](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond/pull/171). Its OpenGL ES context did not offer parallel compilation. A second context made the longest pauses worse.

The walk below drew every step at 1920 by 1080 (`reclaim --cost walk.csv 1080 1 frames`). The lake is steps 10,000 through 12,999.
The separate walk starts without drawing the title first. Its first yard picture was the slowest in both runs.

| Part | Frames | Median ms | P99 ms | Worst ms | Over 16.67 ms | Median MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Walk before | 15,382 | 5.09 | 18.05 | 7858.58 | 309 | 676.0 |
| Walk after | 15,382 | 5.43 | 16.95 | 9191.47 | 192 | 690.5 |
| Lake before | 3,000 | 5.37 | 17.98 | 21.83 | 49 | 673.5 |
| Lake after | 3,000 | 6.20 | 16.42 | 25.05 | 21 | 689.4 |

Both lake runs were slowest at step 11,617 near 879,582. Fewer pictures missed their turn, but the median and memory rose.
These are single walks on a shared machine. We cannot assign that difference to the new engine alone.

### When a shore grows

How can one plant change without making the whole shore wait?

| Who | What they tried and what got in the way | What we take |
| --- | --- | --- |
| [Guerrilla, Horizon Zero Dawn](https://www.guerrilla-games.com/read/gpu-based-procedural-placement-in-horizon-zero-dawn) | Independent placement layers still waited on one another. They reordered work to cut needless waits, even at the cost of extra density maps. | Separate the plants that change independently. |
| [Sucker Punch, Ghost of Tsushima](https://videodb.org/procedural-grass-in-ghost-of-tsushima/Ibe1JBF5i5Y) | Keeping every grass tile in flight cost too much memory. Eight tiles fit in the buffer. Four draw while four more are prepared. | Keep only living plants. Reuse space when one goes. |
| [Factorio](https://factorio.com/blog/post/fff-333) | Moving the terrain by copying it all took up to 5 ms on an integrated chip. They kept the old pixels and updated exposed strips. | Keep the parts that have not changed. |
| [Unreal Engine](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-console-variables-reference) | Registering everything together can stall play. The default limit for registering actors is 5 ms per picture. | Measure a burst as well as a walk. Five ms would spend much of our spare time. |
| [Voxel Tools](https://voxel-tools.readthedocs.io/en/latest/performance/) | An initial OpenGL call could take 15 ms and eat the entire 8 ms allowance. | Time building the shape separately from sending it and waiting for the chip. |

One growing plant used to make us build all of them again. Now each keeps its corners until its size, height or appearance changes.
They still go into one block in the same order. Leaves that land can change the block without growing the plants again.

A test on this PC built 27 rafts together in 25.28 ms. Changing one of them then took 1.29 ms, including the copy.
Eight rafts took 7.12 ms and eight thorn patches took 14.10 ms. These are times on the processor alone.
Up to nine shapes change together on a roll. Nine new rafts took 11.20 ms on the busy PC.
When more than nine need work together we take five per picture until we catch up. A thorn counts twice.
We start the next picture with the first that did not fit.
The rules keep running. Each plant takes its size at that moment.
Run `python3 tools/reclaim.py check look_growing` to check the work and the order. The test prints times and never fails because the PC was busy.

On the new walk the root goes on her roll at step 22,022. Count the next 3,000 pictures after three seconds of settling.
The old range now misses the lake. At Full, 2560 by 1440, with the program on D, the scripted controller took the same steps on both runs.
We compared the plant code of `6be524b2` and `0c64a543` in turns of 180 steps. A local probe timed the call to `show_growth`.
It drew every picture after binding the root and skipped the autumn morning.

| Steps 22,202 to 25,201 | Middle ms | P99 ms | Worst ms | Over 16.67 ms | Late with plants over 5 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Whole picture before | 20.12 | 41.80 | 84.90 | 2,650 | 477 |
| Whole picture after | 19.84 | 37.03 | 66.45 | 2,611 | 17 |
| Growing plants before | <0.01 | 11.49 | 18.09 | | |
| Growing plants after | <0.01 | 4.35 | 11.87 | | |

The PC was busy. Even after the change the whole picture missed 60 a second most of the time.
The worst picture on both walks was step 23,138. Plants took 0.16 ms of it after the change.
Up to 17 plants were there. None waited a turn. The two pictures at steps 22,303 and 24,077 matched byte for byte.
To repeat the route, run `python3 tools/reclaim.py cost full` and take the 1440p rows from `.build/cost/full-frames-1440.csv`.
That draws the whole story and counts growing plants under figures and effects. The separate plant clock was only in the probe.

### At the mill on 2 January 2027

The lake runs above shared the processor with a Linux VM. We did not record its share then.
Here we counted it in busy threads out of 24. We sampled two seconds before the walk, during it and two seconds after.
We held all three build places and the card for 39 seconds for the two runs without builds. The VM used less than a fifth of a thread then.
Other work continued. At 1440p the processor was busier without our builds. These runs cannot tell us what the builds alone cost.

Local build of `30d893a5` on NVMe, Full. The driver kept its cache. A local probe began on the heath at 378,894 with the clock at 0.25.
The water had been back for 0.20 days. Let 720 steps pass, draw 120 standing pictures, then walk east and west in turn for one second each at stick 0.67.
Time 600 pictures. The mill, brook, two people and plants are in view. Time the chip on the next 120 pictures of the same walk.
The main thread and chip clocks overlap. Do not add them. The thread clock includes the driver.

| Size | Other build places in use | Median ms | P99 ms | Worst ms | Over 16.7 ms | Mean thread ms | Mean chip ms | PC load | Linux threads before / during / after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 2560 by 1440 | 0 | 9.70 | 16.95 | 32.61 | 7 | 6.35 | 3.75 | 59% | 0.01 / 0.14 / 0.01 |
| 2560 by 1440 | 3 | 8.49 | 15.01 | 65.94 | 2 | 5.44 | 3.45 | 50% | 0.46 / 0.94 / 1.14 |
| 1920 by 1080 | 0 | 7.01 | 11.05 | 14.64 | 0 | 4.58 | 2.34 | 31% | 0.19 / 0.18 / 0.16 |
| 1920 by 1080 | 1 | 7.86 | 12.36 | 14.57 | 0 | 5.55 | 2.39 | 32% | 3.00 / 2.08 / 1.02 |

At 1440p both medians leave room, but neither P99 meets our 12 ms target. The ground and walls cost the chip 1.88 ms on average without builds.
The 65.94 ms picture first asked for the footprints shader. The usual walk prepares it in the yard. This probe went straight to the heath.
The worst picture without builds came at 372,894. No new shader appeared there.

### Why the controller waits

With the pad and seed 7 we measured 12,554 steps at `e1a40ba9` and 33,270 after [the slow return of the water](https://github.com/saschb2b/reclaim/pull/102) at `89e3efa7`.
Both tests played to the end without drawing. On `30d893a5` the same test takes 33,273 steps. The controller now rests until the pod opens and it is day.
It reaches the east bank at 1300,781 in an east wind. It waits there for a strong west wind for 14,904 steps.
During the fight it pushes north against the bank at 826,694 for another 5,842 steps. The old one goes back under the mud.
The fight retries after 150 seconds. The check still plays the whole route. A comparison can leave the stopped pictures out.

### The whole walk

The local release build at `fd399cc` with the clock added ran from NVMe. No extra shader file.
`python3 tools/reclaim.py cost full` took 356 seconds. Each row has all 13,709 pictures.
The slowest was always the first picture of her yard at 372,292. The next worst was always step 2,754 at the hearth at 372,262.

| Size | Median ms | P99 ms | First ms | Worst in play ms | Over 16.67 ms | Median MiB | Yard load s | Heath load s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1280x720 | 5.77 | 25.21 | 473.45 | 81.38 | 791 | 571 | 1.08 | 6.82 |
| 1920x1080 | 6.50 | 27.42 | 385.76 | 67.47 | 999 | 570 | 1.03 | 5.24 |
| 2560x1440 | 6.53 | 23.63 | 481.05 | 75.26 | 765 | 572 | 1.06 | 6.22 |

At 1080p only **one** of 999 late pictures was an arrival. There were 21 at the hearth, two on the dry heath and 975 after the spring woke.
943 came between steps 10,000 and 12,999 around the lake. There is room for 5.50 ms at the median before 12 ms, **none at P99**.
The same places slow down at all three sizes. A smaller window alone did not fix that.

The earlier short run at `a602f93` on SATA took 43 seconds. It caught 35 late pictures in 372 at 1080p.
Only one was an arrival. The short walk is useful for comparisons. It cannot replace a full walk for counting stalls.

### Where eight milliseconds go

A second full walk at 1080p on `5a0fe14` with the clocks added took 7.94 ms on average between arrivals.
The three biggest jobs on the main thread were figures and effects, drawing the scene, then light and shadows.

| Work | Mean elapsed ms | Mean CPU ms on the main thread |
| --- | ---: | ---: |
| Figures and effects | 1.69 | 1.28 |
| Scene | 1.27 | 1.19 |
| Light and shadows | 0.81 | 0.77 |
| Sending the picture | 0.33 | 0.30 |
| View, land, camera, lens, interface and swap | 0.47 | 0.35 |
| Waiting for the chip and driver after the swap | 3.36 | 1.59 |

The clocks overlap. The wait includes work on the chip. Part of that wait also kept the processor busy.
Windows counts CPU time in large steps, so only use averages over many pictures. This test finishes each picture before starting the next.
Figures and effects alone took 38.03 ms per picture at the hearth over steps 2,754 to 2,774 and 4.69 ms around the lake over steps 10,000 to 12,999.

### A handheld is a separate test

We have no handheld here. For planning, take the [Steam Deck OLED](https://www.steamdeck.com/en/tech) at 1280 by 720.
Its four 32-bit memory channels at 6400 MT/s give 102.4 GB/s. The [RX 7900 XTX](https://www.amd.com/en/products/graphics/desktops/radeon/7000-series/amd-radeon-rx-7900xtx.html) has 960 GB/s.
If memory alone limits the same work, multiply by 9.38. If it scales with the number and speed of compute units, use 96 × 2.3 / (8 × 1.6), or 17.25.
Both assumptions could miss the real time in either direction. They omit the different processors, drivers, shared power and memory, and the work a chip can do per clock.
Even the faster case needs less than 1.78 ms on this card for 60 pictures a second on the handheld. The other needs less than 0.97 ms.

The same build on D ran `python3 tools/reclaim.py cost qualities`. Each row sums the chip's times for each picture before taking P99.
We sampled 370 pictures between arrivals per quality. A few waits can move P99 a long way.

| 720p quality | Measured median ms | Measured P99 ms | Deck P99 if limited by memory, ms | Deck P99 if limited by compute, ms |
| --- | ---: | ---: | ---: | ---: |
| Smallest | 0.422 | 0.650 | 6.1 | 11.2 |
| Light | 0.487 | 0.852 | 8.0 | 14.7 |
| Full | 1.719 | 4.028 | 37.8 | 69.5 |
| Best | 2.574 | 3.423 | 32.1 | 59.1 |

Smallest and Light could fit 16.67 ms on the chip in both cases. Only Smallest fits 12 ms in both.
That leaves just 0.8 ms there, or 0.046 ms on this card at the larger multiplier.
No quality has proved 60 pictures a second on a handheld. Even this PC missed that deadline in play.
Measure on the player's own machine before choosing a quality.

Here is the mean over the 372 samples at Full, including arrivals and dry pictures. All times are in ms.

| Part | RX 7900 XTX at 720p | Deck if limited by memory | Deck if limited by compute |
| --- | ---: | ---: | ---: |
| Ground and walls | 0.558 | 5.23 | 9.62 |
| Plants | 0.427 | 4.00 | 7.37 |
| Figures | 0.324 | 3.03 | 5.58 |
| Trees and bushes | 0.097 | 0.91 | 1.68 |
| Water | 0.089 | 0.83 | 1.53 |
| Shadows | 0.022 | 0.21 | 0.39 |
| Air and fog | 0.013 | 0.12 | 0.22 |
| Light | 0.007 | 0.07 | 0.12 |
| Rain | 0.001 | 0.01 | 0.01 |
| Words | 0.001 | 0.01 | 0.03 |
| Other | 0.192 | 1.80 | 3.31 |

Water took 0.117 ms when present. Rain took 0.003 ms when present.
The separate light and shadow passes are small. Ground and plant shaders also do lighting.
At the two lighter qualities a single mesh can contain both grass and trees.
