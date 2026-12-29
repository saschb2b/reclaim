# What a picture costs

Run `python3 tools/reclaim.py cost` before and after a change, on the same PC. Let other work on the graphics chip finish first.
The command builds the game and takes a place in the [queue](TESTING.md#working-together). Keep the first table before running it again.
It prints Markdown and leaves the tables and readings under `.build/cost`.

| Add to the command | What it measures |
| --- | --- |
| Nothing | Every 37th picture and each arrival, at three sizes. A separate walk measures the parts at 1080p. |
| `full` | Every picture at each size. Use this to find the worst hitch. |
| `parts` | Only the walk that times the parts of the picture. |
| `start` | The first loading picture, then the first view of the yard. Repeat with an empty file for shaders, then with what the first run saved. |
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
