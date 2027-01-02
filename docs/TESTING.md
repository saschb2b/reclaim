# What proves what

`python3 tools/reclaim.py check` checks what changed since the branch left `origin/main`. It includes local edits and new files.
Documents, skills, changelog entries and tools need only the host tests. These take no build place.
A game change adds the game build and its tests. GitHub runs the engine tests before merge.
An engine change, any `CMakeLists.txt`, `tools/sdl2.sh`, an unknown path, a clean tree on main or a missing base runs everything.
Before a handoff to the owner `python3 tools/reclaim.py check all` tries the engine on the local graphics card. Everything else is [a job for GitHub](#the-whole-check).
Each name or prefix must match here. A missing test fails the check even when all other names pass.
Without names the last line counts Linux-only tests left out of the selected groups. GitHub runs the full suite on main.

| What | How | Where it runs |
| --- | --- | --- |
| The tools, the documents and their links, the entries for players, the text of a request | `python3 -m unittest discover` | Everywhere, and on GitHub for every push |
| The engine: numbers, sound, controllers, files, drawing, water, wind, plants, light | `python3 tools/reclaim.py check all`, or with the beginning of a name only some: `check view_wind` | Linux and Windows, and on GitHub before a merge |
| The rules: her house, the heath, both of its faces | `python3 tools/reclaim.py check rules`. What begins with `rules_` in `game/tests/` is a program that plays | Everywhere, and on GitHub before a merge |

After building `shot`, run `python3 tools/reclaim.py heavy python3 tools/check_rain.py` with FFmpeg on the path.
She walks north in the village in the rain. At two joins the test looks for sky in the puddles on both sides, in the two highest qualities.

At the dry lake a crack in the mud should continue across the join at x = 1024. With FFmpeg on the path, check the normal view at night.
The test compares the change in brightness across that join with those beside it.

```sh
python3 tools/reclaim.py heavy --short .build/check/game/shot .build/join.png q=3 land=dry x=1019 y=653 clock=.9 alone=1 wide=2560 high=1440
python3 tools/check_ground.py .build/join.png
```

## The whole check

It runs on GitHub, on Linux and Windows, and takes about ten minutes. A request that is ready gets it by itself, and [goes in when it has passed](PULL-REQUESTS.md). So a draft rarely needs it. Ask for it there once, while you wait for somebody to look at your work:

```sh
gh workflow run ci.yml --ref AREA/topic
gh run list --workflow ci.yml --branch AREA/topic --limit 1
```

Twenty jobs run for us at once there, and each whole check takes two of them for ten minutes. Seven of them on drafts made everybody wait for a program on 2 January 2027.

On a PC that several share, run only the tests that your change touches, and take your pictures and measurements there. On 2 January 2027 three whole checks held all the places here while eight others waited to take one picture.

`check all` stays for two cases: a version that goes to the owner, and a test that behaves differently on a real graphics card.

## Picture time

Before changing the picture, run `python3 tools/reclaim.py cost`. Run it again after the change on the same PC.
Give the chip, size, median and P99 in ms beside the pictures of the request. If the story misses the change, measure its own scene too.
When other work makes the difference hard to see, run `python3 tools/reclaim.py cost --compare BEFORE AFTER`.
Both programs need the moving clock. Add `yard`, `heath`, `dry`, `awake` or `lake` to compare just that place.
Run it directly so others can draw between turns. It says when the range is too wide to call.
See [the measurements](COST.md) for what the numbers mean.

## Working together

From the root of your checkout, use Python 3 with Git, CMake, Ninja and the [build tools](ENGINE.md#build) on your path. On Windows you can use `python` for `python3`.

**Let GitHub compile and draw.** Commit, push, and order your pictures. Each one is a program with its words, as one argument:

```sh
python3 tools/reclaim.py draw .build/shots/hat 'shot noon.png x=300 y=760 clock=0.5' 'shot night.png x=300 y=760 clock=0.9'
python3 tools/reclaim.py draw .build/shots/before 'shot noon.png x=300 y=760 clock=0.5' --of origin/main    # as it was before your change
```

They come into that folder. GitHub draws them with the processor, so they say nothing about how fast the game is. A picture takes about 50 seconds. If nobody in it moves, add `steps=10`, and it takes half of that.

**Look here only** when you try one small thing many times, when you measure, or when it is urgent. Ask for the program then:

```sh
python3 tools/reclaim.py build --github shot                     # what you have pushed
python3 tools/reclaim.py build --github shot --of origin/main    # the one from before your change
```

It prints where the program lies, in `.build/github/` under the first eight letters of the commit. The two stay side by side, so you can take the same picture with both. Whatever somebody has built already comes at once.
`--of` takes any commit that is on GitHub, also an old one. Then it brings the models and words of that commit, too, and prints the line that the program needs to find them.
It needs `gh`, and somebody who is signed in there. Such a build runs no test, so it never counts as [the whole check](#the-whole-check).

Compile here only when you try one small thing many times and look after each change, or when you need a test program.

| What you need | Command |
| --- | --- |
| The picture tool, the film of [the small one](GAME.md#the-sidekick), the game or the trace | `python3 tools/reclaim.py build shot`, `python3 tools/reclaim.py build small_walk`, `python3 tools/reclaim.py build reclaim` or `python3 tools/reclaim.py build trace` |
| Just the rules and their tests, without running them | `python3 tools/reclaim.py build rules` |
| Build and run just the rules, all game tests or all engine tests | `python3 tools/reclaim.py check rules`, `python3 tools/reclaim.py check game` or `python3 tools/reclaim.py check engine` |
| A single test or several names that begin alike | `python3 tools/reclaim.py check view_wind` |
| One picture, trial or prebuilt test. Up to four at once, for two minutes each. | `python3 tools/reclaim.py heavy --short .build/check/game/shot .build/heath.png` |
| A picture that the owner waits for. It passes everybody in the line, so only when the lead says so. | `python3 tools/reclaim.py heavy --short --first .build/check/game/shot .build/heath.png` |
| Get the space of old engine test programs back now | `python3 tools/reclaim.py clean` |

Builds and checks here queue themselves. Use `heavy` for other work that fills the processor, `heavy --short` for a quick look. Read logs and count results outside the queue.
Draw the pictures inside the queue, then leave it and encode the film with four threads.
`cost` takes a build place only to compile. It then uses the graphics card alone and keeps its own limits.
`python3 tools/reclaim.py time COMMAND` gives a ready program the card alone for up to three minutes. It stops the command and its children after that.
Time one pair of before and after pictures per call so others get a turn in between.

**A film shows only what you have changed,** at 1280x720. A place belongs to one job for three minutes at most, so draw a long film in parts and let others through in between.
Whoever needs the whole opening films it once, at the end. One such film at 2560x1440 held a place for a quarter of an hour while eighteen jobs waited.

Three heavy jobs can run at once. The first can always start. On Windows and Linux the next two wait if less than 6 GiB of physical memory is available.
Short looks have their own places and never wait for memory. Each waiter sees its ticket number and how many jobs are ahead of it.
The oldest ticket goes first. Closing the program gives up its place or ticket. A job started by a heavy one shares its place.
Two builds of the same checkout also wait for one another.

Each build uses at most six compiler jobs unless you set `CMAKE_BUILD_PARALLEL_LEVEL`.
Heavy work runs below normal priority so the desktop stays responsive. Run `cost` directly for normal priority.
For a shared shell shortcut, use `python3 tools/reclaim.py heavy COMMAND`. Outside a checkout the same queue runs from a copy
of `tools/places.py` in the shared folder as `bin/heavy.py`.

The programs in `.build/check/game` stay. Engine tests run in groups of twenty. Each group gives up its programs when it finishes, even when a test fails.
The next build also clears any left behind. `clean` does just that, only here. It keeps objects, pictures, saves, the cache and other checkouts.
To repeat an engine test, use `check` with its name so the program is linked again.

Worktrees share the main checkout's SDL2 and a folder called `.build/team` there. It holds the queue and, if ccache is on the path, up to 3 GB of compiled work.
Each checkout keeps its own small object files. Ninja needs them to link the programs. A cache hit supplies the object without another compile.

For an existing shared folder or several clones, set `RECLAIM_HOME` to its full path. Or run `git config --local reclaim.home "FULL PATH"` once for all worktrees of a clone.
The folder may contain tools in `bin`, the cache in `ccache` and the tickets and locks in `slots`. An explicit `CCACHE_DIR` still wins.
**Is the disk small or slow?** Set `RECLAIM_BUILD` to a folder on another one, or run `git config --local reclaim.build "FULL PATH"` once for all worktrees of a clone.
Each new checkout then builds there, and a link stands where its `.build` would be. A `.build` that is already there stays where it is.
With that setting, builds, checks and heavy commands also use `tmp` in the same shared folder for temporary files.
GCC can finish its work before the assembler starts. This keeps both from needing memory at once.
Without that setting the system chooses as before.
On Windows the tool also looks for MinGW in the usual MSYS2 folder and Blender under Program Files. Use the Python that has NumPy for making models.

## Plays without a picture

Run `ctest --test-dir .build/check -V -R rules` after the build to see the counts and where each play got to.

- `rules_any_play` presses anything for a whole day, at home and on the dry and green heath.
- `play_asleep` takes four ways to the bench, forty times each with the keys and again with the pad. After every catch it takes the way round and tries again. At twelve it tries to throw early and lets Harm get ahead. On the wet evening it tries to touch from too far away and waits beside Gran. Under the hat it looks three times or never. It leaves the first line at the door for thirty seconds. One press should bring the next speaker. The first summer reads [the script](AT-GRANS-HOUSE.md). Go straight in three times. Gran should mention the jam twice. Turn to catch her looking back, once. Leave the stick alone and she calls once. Leave the stick alone, then try a short hold and a whole second of Dodge. Only the latter should leave a part. The save test opens each part again and checks the strip that was swept. In the autumn it checks the deep prints and the leaves, then opens a save beside the table and picks up the jar. Forty walks per hand start with the empty bench, some with no deep prints. A sweep without a broom must leave the leaves in place. At the gap one breath comes down the wind. The walk ends at Okka's stool.
- `play_stop` closes the pipe, fails the encoder, calls the allocation and exception handlers, reports a missing graphics context and stops the drawing process. It also tries a short film and a whole one. No real recording is needed.
- From an empty folder run `reclaim --asleep .` with FFmpeg on the path. It writes `asleep.mp4` at 2560 by 1440 and 30 pictures a second. Its sound is in `asleep.wav`. A hidden pad chooses Play. It lets go of Skip, gets caught once, goes round and runs after the hat. It throws Harm's stone, goes after him, breaks the cup and looks three times. It sweeps, goes indoors, takes the jar, blows on the hearth, takes the knife, leaves by the gate and follows the old tracks to Okka. Two seconds into a talk beside Gran the pair must be near the middle of the picture. Across the yard the view stays wide. Run `reclaim --asleep . hat` for just the end of the morning at 1280 by 720, from the gust to the beans. Run `reclaim --asleep . six` to stop when they walk behind the house. Both hands should knock the bucket once under the hat. Taper takes the basket from the path. Gran walks beside her. `yard-time.txt` gives the median and P99 with readback.
  The same hand plays once without pictures to count how many the film needs. The last line and `asleep.txt` beside the film give the number sent to FFmpeg, the number wanted and the game exit code. A stopped film keeps the name `asleep.partial.mp4`. Look for the reason and the encoder exit code if it returned. On Windows and Linux the line includes available memory and the system commit charge measured after the stop. Those numbers alone cannot tell whether the machine ran out of memory.
  A second process writes the line. If the whole process tree is killed, only the partial name can warn you. Run in an empty folder so an earlier film cannot be mistaken for this one.
- `rules_dodge` puts three hunters ahead of her on the same forty stretches of grass by day and at night. Reach the other side without a bite. Try walking, running, running with a dodge at the leap and pressing dodge all the time. It also checks the road, gaps, fire, the end of protection and who stops when a blow lands. A second trial watches forty blade contacts on both sides. A bite or a dodge can interrupt a sweep. A dodge leaves only the blows that landed.
- `rules_foot` listens at every step of two minutes on dry grass. It compares a run with the wind to one across it. It puts a listener just inside and outside earshot, awake and asleep, in calm air, a gust, rain and both together.
- `rules_fire` throws west into an eastward wind from (700, 700) on dry heath. For each of sixty seeds run east 0.8 seconds after the first smoke, then repeat from the first flame. Watch the grass for five seconds. Each new burning cell must have had thirty steps of smoke or an ember on the way. A separate forty hunts start in grass west of the lake. Throw into the path of a hunter and count it only if it turns before she is hurt.
- `rules_wind` tries each approach 40 times. The walker knows the ground but ignores the wolves. A hunt ends the try. With fire the walker throws one ember, waits for the flames to pass and goes on even if hunted. Only laying the ashes counts. The fire that measures spread starts on grass, clear of the southern sand. See [the price of the warning](research/heat.md).
- `rules_away` comes back to the heath after days. Taper may sit only where it is quiet. She is pushed after 0, 1, 90 and 200 steps, beside a second Taper who never sat, and both have to be at the same place in each of the next sixty steps. It also counts the sentences that are not written yet. `play_save` puts the date of the file back by 47 and by 49 hours.
- `rules_lee` watches four days. It builds a steep back as high as Taper and an easy slope of the same height. It tries a scent in shelter and across walls and rocks.
- `rules_waking` wakes the pack with a blow and before sunset. The rain leaves it asleep. It checks that a hunter forgets a knock when Taper falls, watches a heap until dawn and sleeps through another dawn at a fire. It lights the grass under a sheep in two winds.
- `rules_channel` turns the last stretch below the spring to face east. For twenty beginnings on two days it tries the same four hours as `rules_hours`. The walker follows the cut from the lake, takes the north flank or throws from the east. Each hour uses copies of one moment. Counts show who arrived, who lost the hold to a nose and who laid the ashes on day one, two and both. Only this test builds the waterway. It also checks both winds at the mouth, a retreat from a sentry and the ride back into the lake.
- `rules_bank` builds a bank that breaks off to the east, then one to the west. A guard stands 60 pixels below it, at eleven places. Before the edge he sees her, 24 pixels behind it he does not, and both ends of each line agree.
- `rules_hill` gives one awake guard the same forty crossings on level grass and at three places on a rise. It checks sight from both ends of each line. It tries a stone and a nose separately. In the hollow a spark has five seconds to reach two lines three cells away, uphill and downhill. A miss costs the whole five seconds. The same seeds run at four hours, with the wind dying across the slope.
- `rules_lake` tries forty evenings beside the water. It counts bites and drinks, follows the four from the fire and tries a blow and each lower shore.
- `rules_first_night` follows a stone past the last pair, waits for three laps, takes a bite, listens to the heap and waits for dawn. A place at the end of their way stands for the bowl.
- `rules_evening` follows a full evening and one with a missing hill. It counts front and rear feet at the boards, checks the gap before the last one and waits until all six are home. It also tries the first afternoon, a blow on the way and sleeping through dusk. She walks against each of the six on either side of the boards and wades beside them when the ditch fills.
- `rules_crossing` tries the stone by day and the road by night from forty starts for each of three hands. It prints arrivals, hunts, bites and mean time including waits. The careful hand tries the stone in a southerly wind. The day comparison in `rules_channel` tries the present road and a copy of the land with the old bed cut into it.
- `rules_hours` leaves the pack alone for two days from twenty beginnings. At each hour it copies the same moment for each side and walk. Taper tries straight ahead, then by a flank, then by the same flank after throwing a stone. Only laying the ashes before the hunt counts. A way is open if the same walk succeeds at least five times on each day. The last count for each side says how often it worked twice from the same beginning.
- `rules_talks` hears every talk to its end, with the time of each step. It leaves Okka's first one at each of its steps and comes back: no line may be missing, and none may come twice. It also hurries through one, and asks for the order in which they come. `play_save` stops in a silence and goes on there.
- `rules_lesson` follows both fingers, speaks to each reader and steps between them. The book waits for both readers.
- `rules_wash` follows [Okka's morning](research/camp-day.md) in both winds. Taper stands at either end of the walk and between, calls to her at five stages of the work, and sleeps until morning or night.
- `rules_people` turns the wind on both faces of the heath. On the dry heath the four are at the fire before sunset, with 24 pixels from one to the next. Over four evenings nobody sits in the smoke for longer than four seconds. They go round the fire and sit again before the first of the pack comes by, even if Taper stands in their way at any of six places. In the morning everyone walks to the sheltered side again.
- `rules_seen` checks the edges of the view, walks to the fire and follows the return of water. The camera alone must never uncover the isle. `play_save` reads the older journeys. It checks the first and last bits of the map and resumes with smoke on the ground and an ember in the air.
- `rules_shove` bites from eight directions at four distances and six gaps. Check that the shove keeps its direction and stops at a wall, deep water or the edge of the land. A clear cell across the barrier is still a failure.
- `rules_corners` holds the stick past all eight approaches to the corners of a single rock. It checks speed and clearance on each step. The same corner beside flame and water must stop her.
- `rules_routes` sends six hunters each way past a rock, a house and a deep brook. A stall means closing less than one cell in any 31 steps at 60 steps a second. It counts each hunter once per chase and stops at circling distance. It times the whole first second of each chase eleven times after a warm-up. The first step includes choosing the way for all six. Time is for comparison on the same machine and cannot fail the test.
- `rules_camp` tries both sides of the stone on twenty days and nights. It measures the mean distance to the first head that comes up and the shortest time to a howl. The night runs keep the same wind. For a diversion, throw to one side from 260 pixels out. Wait 1.3 seconds and pass on the other side. Repeat the same walk without the throw.
- `rules_hunt` starts with all six already chasing. Taper rolls alongside the house or rock and cuts back behind it. She tries each side from twenty head starts. The open run repeats the house run with its walls removed. After eleven seconds she must be unhurt and have had two seconds clear of the whole pack. Other plays watch the pack on the bank, on the scent and asleep.
- `rules_water` waits through the first rain on dust. It crosses the lake by leaf, glide and bridge. It tries each skill with neither piece, with each alone and with both, on dry and green ground.
- `rules_indoors` goes into her house and out again, turns round in the doorway, looks for the way past everything that stands in there, and feels for the wind in every corner.
- `rules_story` starts at her house with seeds 1, 2 and 3. It reads the land and uses the controls all the way. It waits for the wind, takes both pieces, puts the old one back to sleep and stays in the garden. It must be able to play on after the end.

**Two states of the rules** can be compared line by line: `.build/check/game/trace SEED home|dry|green SECONDS` prints what happens in a play. If a change should have changed nothing, both print the same.

The tests of the engine are those of Beyond that need nothing of its game. On Windows some are left out: they ask Linux for a picture without a window or for its language, or take an American keyboard for granted. GitHub runs them all on Linux. A request that changes only documents needs no build.

On Windows, CTest turns off the physical joystick drivers for `system_controller_letters`, `system_controllers` and `system_seats` alone. Leave your controller connected. Run `python3 tools/reclaim.py check system_controller system_seats` to check the virtual ones.

`play_hand` turns the stick half a degree at a time at six strengths. It measures the direction and speed of one step on dry ground in the yard. Then it pushes from rest to the rim in steps of one percent. The journey uses the same stick and buttons. Only the script knows the route and when to press.

`reclaim --walk FOLDER 20` walks east through the yard with the stick at 20%. It keeps three seconds at 60 pictures a second. Try 50 and 100 too. The test `look_walk` measures both boots at those speeds and at 35 and 75%. It follows the middle of the sole in the pose that the model shows. While the sole stays within a quarter pixel of the ground, no two places it touches may be over one pixel apart. This is a straight walk on level ground.

## Run, dodge, sweep and talk

`test_journey buttons` starts on the heath. The full journey test runs it first. A scripted controller presses Use in the open, holds Run, dodges towards Fenna, taps Sweep during recovery, stops and talks. It checks which step moves her and prints the wait for the strike. The clock starts when the pad is already in her hand. It cannot measure a monitor or a physical switch.

```sh
mkdir -p .build/shots/buttons
python3 tools/reclaim.py heavy .build/check/game/reclaim --buttons .build/shots/buttons
ffmpeg -framerate 30 -i .build/shots/buttons/buttons-%04d.png -c:v libx264 -threads 4 -pix_fmt yuv420p .build/shots/buttons/run.mp4
```

Only the film shows the presses at the top. `play_hand` checks the same turn and release on a pad and the keys. It tests a dodge during a sweep and one six steps early with a change of direction. `look_walk` follows both soles through a run as well as a walk.

## The view on a run

`reclaim --turns FOLDER` drives a hidden pad for ten seconds on the heath. Each line starting with `turn` gives the step, Taper's x and y, facing, stride, seconds left in a dodge and the picture centre in land pixels. The two dodges start on steps 132 and 314. The four short taps at rest start on step 432. Compare the first six numbers of each line before comparing the two views. Taper must take the same steps in both.

`reclaim --turn-film FOLDER` makes the same run and keeps every other picture. Read `turn-%04d.png` at 30 pictures a second. Both trials write `picture-time.csv` with the time to draw each picture, before saving it. Use an existing folder for each run.

## One last sip

`reclaim --last-sip` opens at the western shore. It uses its own journey in `Reclaim-Sip`. Walk east. When she has knelt, tilt left or right, or use the arrow keys. Each tilt moves once. Only Pour spends the sip. Holding Dodge for one second skips to the choice. Let go and hold it again to leave.

For the film, run `reclaim --sip .` in an empty folder with FFmpeg on the path. A hidden pad looks at all three, gives the sip to the round one and walks away. For the one in the middle use `reclaim --sip . tussock`. Tussock stands on its hind legs for the first look. It writes `sip.mp4` at 1280 by 720, the sound in `sip.wav` and the picture times in `sip-time.txt`. It reads and writes no journey.

`play_save` tries all three choices with a pad and with keys. It leaves once, comes back, waits seventy seconds, then reloads before the sip, on the press, after the eye has opened and after the first steps away. For Tussock it also reloads just before she gets up. It checks the first look, the two still asleep and the first step away.

## The first steps at home

Walk in and out at noon. Try Full and then Smallest (`q=0`). After the first yard picture the walk must draw with only programs that have drawn before. The check fails if Taper misses the room or never comes out. Read the longest time separately. It should stay below 100 ms.

```sh
python3 tools/reclaim.py time .build/check/game/shot .build/door.png q=2 wide=2560 high=1440 land=home x=474 y=196 wind=0 steps=240 tale=2 told=12 her_x=356 her_y=172 hour=12.2 do=40:180,99:stand,155:0,218:stand check_room=1
```

After [building](ENGINE.md#build), start `.build/check/game/reclaim` to play. Its models travel inside it. The [buttons](GAME.md#playing) are a proposal.

A hidden window starts on the title. Choose Play, walk, sweep and throw. Each run checks that a second pile still lies ahead in the picture when the first clears. A second tap four steps early must still count.

In the first two runs Taper sweeps before the woman speaks. The sign must never appear. The last two runs walk out of reach, wait for her to finish and come back. Check the pictures `away`, `near` and `sweep`. Only the middle one should have a sign. Add `small` for 640 by 480.

```sh
mkdir -p .build/shots/pad .build/shots/keys .build/shots/wait-pad .build/shots/wait-keys
python3 tools/reclaim.py heavy .build/check/game/reclaim --pad .build/shots/pad
python3 tools/reclaim.py heavy .build/check/game/reclaim --keys .build/shots/keys small
python3 tools/reclaim.py heavy .build/check/game/reclaim --wait-pad .build/shots/wait-pad
python3 tools/reclaim.py heavy .build/check/game/reclaim --wait-keys .build/shots/wait-keys small
```

## Words while one plays

`play_speech` asks where a line stands: above the head, at the edge for somebody outside of the picture, and clear of whoever stands behind. `--talk` plays two scenes for a film. In the yard Gran speaks from outside of the picture, catches Taper, and both speak in turn. On the heath stand the palest sand at noon and three people close together. `--talk-night` does the same in a wet night. `--talk-okka` plays Okka's two talks with Taper (`okka-0000.png`), then one that Taper leaves in the middle (`away-0000.png`), then those of the other three (`others-0000.png`). `--talk-rows` saves one still of lines with two, three and four rows, by day on the pale ground of the camp and at night at the fire with all four, and fails if they cover anybody. The run fails if a line leaves the page or covers whoever speaks. `contrast.py` measures the letters against the ground around them.

```sh
mkdir -p .build/shots/talk
python3 tools/reclaim.py heavy .build/check/game/reclaim --talk .build/shots/talk large
python3 tools/pages/contrast.py .build/shots/talk
python3 tools/reclaim.py heavy ffmpeg -framerate 30 -i .build/shots/talk/yard-%04d.png -c:v libx264 -pix_fmt yuv420p .build/shots/talk/yard.mp4
```

## The last evening

These three runs press Play on the title and stop in autumn. One stays for six seconds and walks off. One keeps moving by the fire. The third takes one step while the wrap opens, stops and gets a second chance. The first run writes 30 pictures a second from just before the fire.

```sh
for way in stay run twitch; do
    mkdir -p .build/shots/$way
    python3 tools/reclaim.py heavy .build/check/game/reclaim --$way .build/shots/$way
done
ffmpeg -framerate 30 -i .build/shots/stay/evening-%04d.png -c:v libx264 -threads 4 -pix_fmt yuv420p .build/shots/stay/evening.mp4
```

`rules_story` stays until the wrap closes on its own. `play_save` reloads the journey part way through the opening.

## What one hears

**A scripted run never makes a sound.** Whoever starts it may sit at the same PC, and so may ten others. Only `game/sound/speaker.h` opens the sound device, and only if the program was started without any word behind its name. `tests/host/test_sound.py` and the test `sound_wind` hold that. To hear something, write it into a file.

```sh
python3 tools/reclaim.py build hear
mkdir -p .build/sounds
python3 tools/reclaim.py heavy --short .build/check/game/hear .build/sounds                # every sound alone, and how long each took to make
python3 tools/reclaim.py heavy --short .build/check/game/hear .build/evening.wav stay      # the last evening and the morning after it, without a picture. Also run, twitch and heath, and hills for the dusk at the camp
```

The film of the last evening has its sound with it. Pictures and sound come from the same steps and begin at the same one. The pictures need about 4 GB, so delete them afterwards.

```sh
mkdir -p .build/shots/heard
python3 tools/reclaim.py heavy .build/check/game/reclaim --heard .build/shots/heard
# --heard-heath in its place walks over each ground of the heath and writes heath-%04d.png and heath.wav, and --heard-blows is a short fight in blows-%04d.png and blows.wav. --heard-snores goes along the road past the sleeping pack, up to the sixth, and --heard-dry goes from straw over bare earth into heather, and --heard-hills is the dusk at the camp
ffmpeg -framerate 30 -i .build/shots/heard/evening-%04d.png -i .build/shots/heard/evening.wav -c:v libx264 -threads 4 -pix_fmt yuv420p -c:a aac -b:a 192k -shortest .build/evening.mp4
```

`sound_wind` puts her into the yard and lets the wind of the rules rise, fall and turn. The numbers of both ears must follow, the front of the new wind must reach one ear first, and each half minute needs a quiet moment. In the calm before it turns something far away must still be there. It also checks the seam, the peak and the length of each loop, that no leaf ticks louder than in recordings, that dry leaves rustle under her, and what a step of the game costs.

None of this says whether it sounds good. Only somebody with ears does.

## The pages

These two runs start on the title. They open Options, change the signs and vibration, look at Controls and play. Then they pause, open the map from there, turn the sound down in Options and decide to stay. The clock of the rules must stand still on the title and in pause. It must move again after Resume. Each run writes the loading picture, the bare yard, every page and the middle of a fade. Add `small` for 640 by 480.

```sh
mkdir -p .build/shots/pages .build/shots/pages-keys
python3 tools/reclaim.py heavy .build/check/game/reclaim --pages .build/shots/pages
python3 tools/reclaim.py heavy .build/check/game/reclaim --pages-keys .build/shots/pages-keys small
```

This run opens Controls with each of the twelve controllers in the hands, then with small ones that have no sticks, with buttons held down, and with keys. `huge` is 2560 by 1440. `play_controllers` looks at the same twelve without a picture: every line has to lead to its button and cross no other, and the names have to keep apart and stay on the page.

```sh
mkdir -p .build/shots/controls
python3 tools/reclaim.py heavy .build/check/game/reclaim --controls .build/shots/controls small
```

## The map

These two runs begin on the dry heath, with the way to the lake behind her. They open the map, go to the village, come nearer, go away again and close it with each of its buttons. Then they open it at her home and on the heath with its water. The clock and Taper must stand still behind it. Each run says how long the map took to open. That counts until the picture is there. `large` is 1920 by 1080, `small` 640 by 480.

```sh
mkdir -p .build/shots/map .build/shots/map-keys
python3 tools/reclaim.py heavy .build/check/game/reclaim --map .build/shots/map large
python3 tools/reclaim.py heavy .build/check/game/reclaim --map-keys .build/shots/map-keys small
```

The land on the map is made of 30 tiles, and the land itself of pieces. Nobody may see where they meet. `map_shot` gives the whole sheet after some seconds of the game, and a program compares both sides of every border with the ground around it. Look at its crops, too: the wall of a house may stand on a border.

```sh
mkdir -p .build/shots/seams
python3 tools/reclaim.py heavy .build/check/game/map_shot .build/shots/seams/dry- land=dry passes=8 view=sheet:3840:2400:960:600:2
python3 tools/reclaim.py heavy .build/check/game/map_shot .build/shots/seams/awake- land=awake passes=8 view=sheet:3840:2400:960:600:2
python3 tools/pages/seams.py .build/shots/seams/dry-sheet.png .build/shots/seams/awake-sheet.png crops=.build/shots/seams/crops.png
```

## Going on later

`play_save` plays the journey with the controller and keys. At each save a second game starts from disk and takes the same presses until the next save. Both files must then be byte for byte the same. The test also changes the settings and checks that broken, short and unknown files survive a refused load and write. It begins two new journeys after one another and compares the file that was set aside byte for byte.

For a picture of Continue, give the test a new empty folder. This leaves a journey in the garden. A separate hidden run reads only from there. It chooses Continue and pauses. Then it goes back to the title and chooses New journey. It goes back once, keeps the old one once and then begins. At each of these the old file has to be there, whole. `--resume-keys` does the same with keys. Neither program touches the player's folder.

```sh
mkdir -p .build/shots/load
python3 tools/reclaim.py heavy .build/check/game/test_play_save .build/shots/load
python3 tools/reclaim.py heavy .build/check/game/reclaim --resume .build/shots/load small
python3 tools/reclaim.py heavy .build/check/game/reclaim --resume-keys .build/shots/load large
```

`reclaim --away FOLDER large X Y CLOCK STORY` makes a journey on the heath, with Taper at that place and hour and so far in the story, from 0 to 7 (`Away::Place`), and opens it as if two days had gone by. It saves the title, Taper on the ground, her sentence and her first steps (`continue`, `sits`, `says` and `walks`). GitHub can draw it, too:

```sh
python3 tools/reclaim.py draw .build/shots/back 'reclaim --away day large 852 644 0.22 1' 'reclaim --away night large 852 644 0.66 1'
```

## To the green garden

The longer run uses the same hidden window. It steers by the ground, the wind and what the beasts do. It presses the buttons on the device. It never sets a position, the wind or the hour. Every step counts. To save time it draws every twelfth step and the sixteenth step of each skill it tries. At each piece it presses all four skills and keeps Roll. Wind gives `wind`, `rider`, `sparks` and `glide`. Root gives `thicket`, `root`, `lilies` and `bridge`. It saves the daytime view twice, once before the screen draws the words and once after. After Stay, the first step must move her and the clock. She can leave without another press. The test `journey` runs both hands without drawing, from seeds 1, 3, 7, 11 and 42. For one run give `test_journey` a seed and optionally 0 for the pad or 1 for keys. To reach the root it walks round to the east bank and waits for a strong wind towards the west. Even the keys can then take her straight across below the tree. A diagonal from the north-west bank used to fall short, and the walker mistook shallows around the isle for a place to start.

```sh
mkdir -p .build/shots/pad-story .build/shots/pad-small .build/shots/keys-story
python3 tools/reclaim.py heavy .build/check/game/reclaim --story-pad .build/shots/pad-story
python3 tools/reclaim.py heavy .build/check/game/reclaim --story-pad .build/shots/pad-small small
python3 tools/reclaim.py heavy .build/check/game/reclaim --story-keys .build/shots/keys-story small
```

For films, give each skill two and a half seconds on the same controller run. Each piece gives 300 pictures at 30 a second.

```sh
mkdir -p .build/shots/pieces
python3 tools/reclaim.py heavy .build/check/game/reclaim --pieces .build/shots/pieces
for piece in wind root; do
    ffmpeg -framerate 30 -i ".build/shots/pieces/$piece-%03d.png" -c:v libx264 -threads 4 -pix_fmt yuv420p ".build/shots/pieces/$piece.mp4"
done
```

## Pictures of the game

`shot` makes them without a window that anybody sees, of any place at any moment. `python3 tools/reclaim.py build --github shot` brings it, and `python3 tools/reclaim.py build shot` builds it here into `.build/check/game/`.

```sh
export RECLAIM_FILES=$PWD/game
python3 tools/reclaim.py heavy --short .build/check/game/shot OUT.png q=3 land=dry x=1190 y=360 clock=0.72                    # the stone at night
python3 tools/reclaim.py heavy --short .build/check/game/shot OUT.png q=1 land=awake x=300 y=985 clock=0.35 rain=1 wet=1 wide=640 high=480
python3 tools/reclaim.py heavy --short .build/check/game/shot OUT.png land=home x=330 y=262 steps=200 walk=0 more=8 every=6   # Taper walks to the east, nine pictures
```

```sh
python3 tools/reclaim.py heavy --short .build/check/game/shot OUT.png land=dry x=700 y=640 clock=0.3 steps=45 pack=2,0,3,1,9,5 face=20   # six wolves beside her: asleep, at rest, and so on, apart= and rows= give them more room
python3 tools/reclaim.py heavy .build/check/game/shot OUT.png q=3 land=dry x=640 y=600 look_x=700 look_y=600 play=2:2:0:60,1.6:3:0:60:1,4:4:60 steps=1 more=200 every=2   # one of the pack as an actor: seconds, state, speed, way and what it has noticed
python3 tools/reclaim.py heavy --short .build/check/game/shot OUT.png land=dry x=1300 y=520 clock=0.72 steps=660 look_x=1330 look_y=345   # the pack at the stone, which has gone to sleep and does not know that she is there
```

**To judge a place, make a sheet.** `python3 tools/reclaim.py sheet .build/sheets/stone.png x=1190 y=360` puts its hours, dry and with water, beside small grey copies and counts what can be counted. [How one reads it](../.claude/skills/environments/references/numbers.md).

**Set `RECLAIM_KEPT` to a file in `.build/`,** and a picture takes ten seconds instead of forty: the driver's work on the shaders stays there. One file for each quality.

`q` is the quality from 0 to 3, `land` is `dry`, `awake` or `home`, `clock` the time of the day from 0 to 1 (at home how dark it is), `walk` a direction in degrees, `act` one of `sweep`, `stone`, `ember` and `roll`. `do=20:stone,60:sweep` does several, each in its step (`90:180` lets her walk to the west from then on, `120:stand` stops her), `foe=24` lays a wolf so far before her, and `wind_on=sweep` or `root_on=stone` puts a piece on a skill. All other words stand at the head of `game/shot.cpp`. It also says how long the land took to load and how long a picture takes.

## What only a person can say

What a program cannot prove: whether it is fun, whether one understands it without words, and how it feels in the hand. Only somebody who plays says that. As long as nobody has, a request says so under **Open**.

## Downloads

A successful build of main or a run by hand makes the [two downloads](../README.md#try-the-game). GitHub keeps them for 14 days.
The checks run on the same files before upload. A build of main runs to the end. If several merges wait, only the newest stays in the queue.
The others get no download. Runs by hand are separate.
A request that changes how they are made runs both builds too. The rules run on both systems. Each starts the program alone in a folder and asks for its commit with `--version`.
Before upload, Linux plays [the first steps](#the-first-steps-at-home) with Mesa and keeps the pictures separately. The Windows runner lacks the OpenGL driver for this.
Start its download with `--pad` and an empty folder on a PC with graphics and look at Taper.

To make the same file at home, get the [build tools](ENGINE.md#build). Run `sh tools/sdl2.sh` on either system, then:

```sh
cmake -S . -B .build/download -G Ninja -DRECLAIM_COMMIT="$(git rev-parse HEAD)"
cmake --build .build/download --target reclaim
```

Copy just `reclaim` or `reclaim.exe` from `.build/download/game` into an empty folder. It has SDL2 and the models inside.
The Linux sound test needs shared SDL2 as well. The same script builds it for the tests.

## Releases

There has been none. A release needs the word of the owner, and so does everything else that is published outside of this repository's requests.
