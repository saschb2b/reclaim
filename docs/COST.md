# What a picture costs

Run `python3 tools/reclaim.py cost` before and after a change, on the same PC. Let other work on the graphics chip finish first.
The command builds the game and takes a place in the [queue](TESTING.md#working-together). Keep the first table before running it again.
It prints Markdown and leaves the tables and readings under `.build/cost`.

| Add to the command | What it measures |
| --- | --- |
| Nothing | Every 37th picture and each arrival, at three sizes. A separate walk measures the parts at 1080p. |
| `full` | Every picture at each size. Use this to find the worst hitch. |
| `parts` | Only the walk that times the parts of the picture. |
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

The full file made this run slower. The engine compares the two ways and gives up when the file keeps losing.
Do not turn this file on by default for this chip.
