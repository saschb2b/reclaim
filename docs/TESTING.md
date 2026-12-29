# What proves what

`python3 tools/reclaim.py check` runs everything here that this checkout has and this computer can.

| What | How | Where it runs |
| --- | --- | --- |
| The tools, the documents and their links, the entries for players, the text of a request | `python3 -m unittest discover` | Everywhere, and on GitHub for every push |
| The engine: numbers, sound, controllers, files, drawing, water, wind, plants, light | `python3 tools/reclaim.py check`, or with the beginning of a name only some: `check view_wind` | Linux and Windows, and on GitHub before a merge |
| The rules: her house, the heath, both of its faces | `python3 tools/reclaim.py check rules`. What begins with `rules_` in `game/tests/` is a program that plays | Everywhere, and on GitHub before a merge |

## Plays without a picture

Run `ctest --test-dir .build/check -V -R rules` after the build to see the counts and where each play got to.

- `rules_any_play` presses anything for a whole day, at home and on the dry and green heath.
- `rules_wind` tries each approach 40 times. The walker knows the ground but ignores the wolves. A hunt ends the try. With fire the walker throws one ember, waits for the flames to pass and goes on even if hunted. Only laying the ashes counts. The fire that measures spread starts on grass, clear of the southern sand.
- `rules_people` turns the wind at night on both faces of the heath. The people must stay until morning.
- `rules_routes` sends six hunters each way past a rock, a house and a deep brook. A stall means closing less than one cell in any 31 steps at 60 steps a second. It counts each hunter once per chase and stops at circling distance. It times the whole first second of each chase eleven times after a warm-up. The first step includes choosing the way for all six. Time is for comparison on the same machine and cannot fail the test.
- `rules_water` waits through the first rain on dust. It crosses the lake by leaf, glide and bridge. It tries each skill with neither piece, with each alone and with both, on dry and green ground.
- `rules_story` starts at her house with seeds 1, 2 and 3. It reads the land and uses the controls all the way. It waits for the wind, takes both pieces, puts the old one back to sleep and stays in the garden. It must be able to play on after the end.

**Two states of the rules** can be compared line by line: `.build/check/game/trace SEED home|dry|green SECONDS` prints what happens in a play. If a change should have changed nothing, both print the same.

The tests of the engine are those of Beyond that need nothing of its game. On Windows 34 of the 199 are left out: they ask Linux for a picture without a window or for its language, or take an American keyboard for granted. GitHub runs them all on Linux. A request that changes only documents needs no build.

## The first steps at home

After [building](ENGINE.md#build), start `.build/check/game/reclaim` to play. Its models travel inside it. The [buttons](GAME.md#playing) are a proposal.

A hidden window takes the same steps with a controller or keys. Each run checks the walk, a leaf swept off the path, a second stroke from an early tap and a stone thrown. It writes four pictures and returns 0 if all went well.

```sh
mkdir -p .build/shots/pad .build/shots/keys
.build/check/game/reclaim --pad .build/shots/pad
.build/check/game/reclaim --keys .build/shots/keys
```

## To the green garden

The longer run uses the same hidden window. It steers by the ground, the wind and what the beasts do. It presses the buttons on the device. It never sets a position, the wind or the hour. Every step counts. To save time it draws every twelfth step and every step of a panel. It saves the daytime view twice, once before the screen draws the words and once after. It must choose Stay and get back to play. The test `journey` runs both hands without drawing.

```sh
mkdir -p .build/shots/pad-story .build/shots/pad-small .build/shots/keys-story
.build/check/game/reclaim --story-pad .build/shots/pad-story
.build/check/game/reclaim --story-pad .build/shots/pad-small small
.build/check/game/reclaim --story-keys .build/shots/keys-story small
```

## Pictures of the game

`shot` makes them without a window that anybody sees, of any place at any moment. `python3 tools/reclaim.py check` builds it into `.build/check/game/`.

```sh
export RECLAIM_FILES=$PWD/game
.build/check/game/shot OUT.png q=3 land=dry x=1190 y=360 clock=0.72                    # the stone at night
.build/check/game/shot OUT.png q=1 land=awake x=300 y=985 clock=0.35 rain=1 wet=1 wide=640 high=480
.build/check/game/shot OUT.png land=home x=330 y=262 steps=200 walk=0 more=8 every=6   # Taper walks to the east, nine pictures
```

```sh
.build/check/game/shot OUT.png land=dry x=700 y=640 clock=0.3 steps=45 pack=2,0,3,1,9,5 face=20   # six wolves beside her: asleep, at rest, and so on
.build/check/game/shot OUT.png land=dry x=1300 y=520 clock=0.72 steps=660 look_x=1330 look_y=345   # the pack at the stone, which has gone to sleep and does not know that she is there
```

**Set `RECLAIM_KEPT` to a file in `.build/`,** and a picture takes ten seconds instead of forty: the driver's work on the shaders stays there. One file for each quality.

`q` is the quality from 0 to 3, `land` is `dry`, `awake` or `home`, `clock` the time of the day from 0 to 1 (at home how dark it is), `walk` a direction in degrees, `act` one of `sweep`, `stone`, `ember` and `roll`. `do=20:stone,60:sweep` does several, each in its step, and `wind_on=sweep` or `root_on=stone` puts a piece on a skill. All other words stand at the head of `game/shot.cpp`. It also says how long the land took to load and how long a picture takes.

## What only a person can say

What a program cannot prove: whether it is fun, whether one understands it without words, and how it feels in the hand. Only somebody who plays says that. As long as nobody has, a request says so under **Open**.

## Downloads

Each merge and each run by hand makes the [two downloads](../README.md#try-the-game). GitHub keeps them for 14 days. The checks run on the same files before upload.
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
