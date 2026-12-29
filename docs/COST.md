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
| `soak` | Ten minutes at 1080p in her yard. The game keeps running at 60 steps a second. |
| `--program FILE` | Use a downloaded game that knows `--cost`. This works with any row. |

The controller plays from her yard to the ending and back. The game takes every step even in the short run.
It draws at full quality in a hidden window. The clock starts when the view receives the step. It stops after the swap when the chip is done.
That includes waiting for the chip. It leaves out the rules, controller, monitor refresh and the time we take to write the readings.
We count the first picture of each land. Its preparation has its own clock.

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

### A handheld is a separate test

We have no handheld here. For planning, take the [Steam Deck OLED](https://www.steamdeck.com/en/tech) at 1280 by 720.
Its four 32-bit memory channels at 6400 MT/s give 102.4 GB/s. The [RX 7900 XTX](https://www.amd.com/en/products/graphics/desktops/radeon/7000-series/amd-radeon-rx-7900xtx.html) has 960 GB/s.
If memory alone limits the same work, multiply by 9.38. If it scales with the number and speed of compute units, use 96 × 2.3 / (8 × 1.6), or 17.25.
Both assumptions could miss the real time in either direction. They omit the different processors, drivers, shared power and memory, and the work a chip can do per clock.
Even the faster case needs less than 1.78 ms on this card for 60 pictures a second on the handheld. The other needs less than 0.97 ms.
