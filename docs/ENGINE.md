# The engine

It is that of [Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond), "Beyond" for short, and it goes on growing there. The same owner wrote it from its first line, in C++17 on SDL2 and OpenGL ES 2, for everything from a handheld without a 3D card worth the name up to a PC with HDR.

**Look there first.** Whatever one wants to do, it very probably does it already, and [VIEW.md](../engine/docs/VIEW.md) says how: more than 1,700 lines about light, water, plants, weather and bodies. Its line `Where is what` names the file.

## What is where

| Folder | What it does |
| --- | --- |
| `engine/core` | Numbers, files in memory, pictures, chance |
| `engine/system` | Window, controllers, keys, touch, sound device, files on the disk, HDR |
| `engine/draw` | The graphics chip: textures, surfaces, shaders, meshes |
| `engine/sound` | Decoder and mixer |
| `engine/view` | The picture: ground, plants, water, weather, light and shadow, bodies, effects, one after the other in `hd_view` |
| `engine/data`, `engine/script`, `engine/world` | What reads and runs a GameMaker game. We have none. They come along because the picture asks them about sizes and places |

How a folder is built up, and the style of the code, is in [ARCHITECTURE.md](../engine/docs/ARCHITECTURE.md), how the body of a thing is made in [BODIES.md](../engine/docs/BODIES.md), and that of somebody who lives in the skill `characters`. The documents in `engine/docs/` and the pages of that skill come from Beyond as they are. They name files, floors and commands of that project which are not here.

**What came along and is not ours to use:** in `engine/view` there are bodies that were made for the Zelda game, such as its pots, statues and furniture. The whole folder is one piece, so they are here in code, and nothing of our game shows them. They go when somebody has cut them out.

## New things from Beyond

The branch `beyond` holds the engine as it is there and nothing else. Nobody changes it by hand. A new state is one commit on it, and then an ordinary merge:

```sh
git fetch origin
python3 tools/engine.py take          # or: take COMMIT, the whole number of one of Beyond's
git push origin beyond
git merge beyond                      # in a branch of your own, for a pull request
python3 tools/engine.py ours --stat   # what we have changed in it
```

Take it when it has something that we want, and at least before a land is finished. After the merge look at the pictures of a land by day and night, in all qualities: what is better for a dungeon can be wrong for a heath.

## What we change in it

**If the game stops.** The engine can send just its crash line to a file of its own.
During play that is `stopped.txt` in the game's save folder. Ordinary errors go there too.
Each line gives the start time in UTC, the version, what the game was doing and the exit code.
A clean end removes an empty file and keeps earlier errors. Nothing leaves the computer.
For [a recording](TESTING.md) another process waits for the game, since a forced stop can leave no time to write.

**Before fire and water first appear.** The engine records how each shader draws in `engine/view/first_uses.cpp`.
We added the line of fire with the same blend as the other particles.
`LandView::prepare` links the programs for the next land and tries one draw at a time on a small surface.
The two lists in Beyond say where its game first uses each program. Our yard and heath each need some from both lists.

**Before the roof opens.** The title needs only the yard. When the player leaves the title for home,
the grass moves again while the game prepares the woman, the window light, the indoor walls and the first reflections.
`LivingPage::ask_for` names the programs that draw her at this quality. Each link and each first draw gets a turn of its own.

**Threads of rain.** On our land the threads between puddles reflect the same patch of sky as the puddles.
The light runs down the thread. Its banks stay put. We round the bends when we find the way between puddles.

| Who | What they saw | What we use |
| --- | --- | --- |
| [Lagarde in the rain](https://seblagarde.wordpress.com/2012/12/10/observe-rainy-world/) | One sees the surface of water and the ground underneath together. | Let the mud show through at the edge. |
| [Lagarde on puddles](https://seblagarde.wordpress.com/2013/01/03/water-drop-2b-dynamic-rain-and-its-effects/) | Water gathers in low places first. A hard threshold gives a sudden edge. | Thin the thread and fade it into the puddle. |
| [Valve on flowing water](https://advances.realtimerendering.com/s2010/index.html) | A map gives the direction and speed at every point. | Our path already has a direction. Send the glint along it. |
| [Chaikin in PostGIS](https://postgis.net/docs/ST_ChaikinSmoothing.html) | Cutting corners doubles the points on each pass. | Stop after two passes. Keep both ends in the water. |

`python3 tools/reclaim.py check view_rills` checks that the bends are soft and that both ends still lie in water.

**Rain on open ground.** The water canvas reaches a whole row if the brook comes near one end of it.
In `relief_shaders.h` the ground above the water still takes rain. Only the water itself keeps the mud and puddles off.

**Grass in Smallest and Light.** The page of grass pictures is made once. Leave `Wake` out of its shader (`BLADE_PAGE`).
The shader that places each picture on the land still grows it as the water comes back.
The [change in Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond/pull/192) left the page without wind and walkers. It has no clock for growth either.

**Time on the chip.** `Graphics::on_draw` tells the measuring run which shader is about to draw. It is empty in play.
The test in `draw_graphics.cpp` checks that the name comes when the command goes out.

As little as possible, and so that it could go back to Beyond:

- **New things go into new files,** or into `game/`, which only we have. In a file of theirs we add a few lines, a setting or a door, and we do not tidy it up.
- **A setting has the value of Beyond** if nobody says anything. So its own tests go on being right.
- **What is good for Beyond, too, is offered there** as a pull request of its own, if the owner says so.

**The first picture.** `while_loading` lends the game's OpenGL context to a worker.
It prepares the land and draws the title background off screen. Only the window takes events and shows pictures.
If the driver refuses the second context, load on the window thread as before.

The wind asks only the shaders that can take it. Asking the driver about every shader made the yard wait for 91 programs.
Now 32 are ready by the time the title appears. A shader that comes later can still cost time on its first draw.

Even a second context can wait for the first one. On Windows the Radeon driver stopped both for over a second at a time.
So the processor moves the grass on a small patch. `LoadingPanel` shows it through Windows, without asking OpenGL.
The game's own letters are drawn once before that. On Linux the window shows the same patch through OpenGL.

The line about the first start appears only if drawing the first view takes over a second.
Loading the land does not count. We saw 0.22 seconds for a warm draw and over nine seconds in a new folder.
We cannot ask the driver what it kept. A very slow repeat can show the line too.
Run `python3 tools/reclaim.py cost fresh` to [check both starts](COST.md#two-new-downloads).

The [wave that bends the grass](../engine/core/gust.h) takes the wind direction and the number of steps from the game. The pack, the picture and the sound use that wave together. The shaders keep the same numbers in `kGusts`.

**A land of our own.** Beyond's picture knows the rooms of its game: one wind, a weather by itself, water where a map has it. Ours is an open land that a game makes of pieces, 64 tiles wide each, and it changes while one is there. Its floor is `kOwnLand` in the tables of looks, and `engine/tests/view_own_land.cpp` holds what we rely on:

| What | Where |
| --- | --- |
| The land begins, a piece comes, its water has risen, something in it has changed | `RoomModels::settle`, `show`, `change_water`, `renew` in `view/rooms.h` |
| The wind turns, and grass, leaves, rain, fog, sparks and the shadows of clouds with it | `Wind::across`, `Wind::down` and `Clouds::own` in `view/wind.h`, sent by `ShaderSet::turn_wind` |
| Single clouds with a soft torn rim, which take nearly all of the sun. Nothing else throws a shadow below one, and whoever hunts there gets more light from the sky. With `clouds_single` at 0 all is as in Beyond | `Mood::clouds_wide` to `in_shade` in `view/mood.h`, `cover_at` in `view/hour_shaders.h`, `OnBody` in `view/meadow_shaders.h` |
| A bare tree throws its boughs and not a blot | `RoomShadeBuilder::sweep` in `view/room_shade.h` |
| How far the water has come. What grows says when it comes or goes | `Wake::at` in `view/wind.h`, `Meadow::Growing` in `view/meadow.h` |
| What time it is and how wet, and light and shadows follow | `Lighting::set_land` in `view/lighting.h`, `Shower` in `view/hours.h` |
| A sun that stands higher than usual, as in June: shorter shadows with firmer edges. At 1 all is as in Beyond | `Hour::high` in `view/hours.h` |
| Dust that turns to mud, and prints that fill first | `Mud` in `view/relief_shaders.h` |
| The lighter qualities show pictures of all that grows there, dead wood as well, and their cards come and go with the water | `all_trees`, `dead_tree`, `dead_bush` in `view/plants.h`, `Meadow::growing` with a picture |
| One thing of a large mesh is changed | `Graphics::add_loose_mesh`, `change_mesh` in `draw/graphics.h` |
| Things that belong to no piece of the land and to nobody: a stone in the air, leaves on a path, a hedge that grows for a while | `LooseBodies` in `view/loose_bodies.h`, handed over as `Scene::Contents::loose`. Hundreds of small ones that lie go into its block `many`: one that comes or goes sends only its own quads (`Block::parts`). They are lighter in the dark, so that one finds them. What belongs to the land says `is_land` and gets as dark as that |
| One fire along a line, and not many flames side by side: the front of one in the grass | `FireLine` in `view/fire_line.h`, handed over with `OwnEffects::fire`. In the game `Fires` in `game/look/fires.h` makes it of the cells that burn, with its light and its smoke. `Fires::hearth` is a small one with a number for how high it burns |
| Grass that burns, tuft by tuft, from brown over black to nothing | `Meadow::kBurns` in `view/meadow.h`. In the game `game/look/land_burnt.cpp` says how far each tuft is, and paints the soot |
| Sparks, dust, drops, flames and lamps that our rules ask for | `OwnEffects` in `view/own_effects.h`, a door to the engine's own effects |
| The ground has hills. What grows on one asks for the shade up there | `GroundForm::heights` in `view/ground_form.h`, `rooted` in `view/meadow_shaders.h` |
| One place of the heath is laid in layers by the wind: bare stony earth before whatever stands in its way, sand behind it, moss, heather and grass where it is calm. Ground, height and plants all ask the same map what covers a spot. Why it is so stands in [ground.md](research/ground.md) | `Cover::at` in `game/look/cover.h`. Its place is given at the head of `cover.cpp` |
| No plant stands on a stone: such cards are taken out, not hidden | `Meadow::take_out` in `view/meadow.h`, `Cover::is_stone` |
| An old stone channel that the ground has nearly closed, with water in it later. Only a trial: `shot OUT.png channel=1` lays it, the heath of the game has none | `lay_channel` in `game/rules/waterworks.h`, `OldWorks` in `game/look/old_works.h` |
| A second set of shadows for the same rooms, in another light: the map has its own | `ShadeMaps::change_places` in `view/shade_maps.h` |
| A fire on the ground does not stand in its own shade: a hole for the light of lamps | `HeightMap::let_through` in `view/height_map.h` |
| In a land of our own the sky of the night lies softly on the heads and shoulders of all who live there, but not beside a fire | `Edge` in `view/figure_shaders.h`, `Figures::night_around` |
| Whoever lives in our land has no black lines and no steps of light. The place lights one side softly, and by that one finds them | `Own` in `view/figure_shaders.h`, `kHeroPaintFragment` in `view/hero_shaders.h` |
| Trees turn in the tones of our land and not in those of a village, and none is bare | `Tree::turns` in `view/plants.h`, `turns_in_our_land` in `view/season_leaves.h` |
| A land of any number of pieces keeps the rills of all of them, and only those of pieces that are gone make room. Before, more than 16 pushed each other out and loading never ended | `Rills::forget` in `view/rills.cpp` |
| The camera stands higher where the land does, and what lies up there is as large as the floor is below | `TiltedCamera::rise` in `view/camera.h`, asked for by `LandView::draw` |
| For a scene of the story [the eye comes down to the ground](research/near-camera.md) and goes up again | `LandView::low_eye`. Ask for it before `open`, and then set `part` in every picture, from 0 to 1. `game/look/low_eye.cpp` draws the sky and the hills behind the land. In Simple, which has no dust, the land ends before its first trees. |
| Taper can see [further ahead on a run](research/running-camera.md) | `RunView` measures her steps. `LandView::follow` aims a little further along the way and keeps the same height and borders. |
| All of the land is ground on which something can fall | `RoomModels::has_floor` in `view/rooms.h` |

## Build

A compiler for C++17, Python 3, CMake, Ninja and SDL2 are needed:

```sh
sudo apt-get install g++ python3 cmake ninja-build libsdl2-dev libegl-dev libgles-dev               # Debian and Ubuntu
pacman -S mingw-w64-x86_64-{gcc,python,cmake,ninja} && sh tools/sdl2.sh                            # Windows, in the MSYS2 shell MINGW64
python3 tools/reclaim.py build reclaim
```

On Windows only the [three tests of virtual controllers](TESTING.md) hide the real ones. A connected pad can otherwise take the first seat.

What MSYS2 calls SDL2 imitates it on top of SDL3 and has other ideas about controllers, so on Windows `tools/sdl2.sh` makes the real one, the same that Beyond ships.

The first build takes some minutes. After that only what has changed is compiled. See [working together](TESTING.md#working-together) for smaller builds and the shared cache.

## Taper's feet

The rules count how far she walked after a wall or a corner had its say. Her longest stride is 28.8 pixels from one left foot to the next, as in the model. At a light push it is 20. Both her feet and the distance between sounds use the same share of a full stride. The hearing radius stays the same.

When `HeroMoment::reach` is set, `HeroMotion` takes the walk from the game. It brings the legs closer to rest for a short stride and lets her lean from the waist. With no reach given the engine keeps its usual walk, including the minimum pace for running against a wall.

## The play screen

The hand, its scripted presses, the signs and Controls read `game/play/buttons.h`. The places count from the bottom face button in the engine's order. Use `python3 tools/buttons.py` after changing the rows. It writes the table in [Playing](GAME.md#playing). The host test checks it.

Run is a hold. Its short build-up belongs to that press and starts again on a fresh hold after loading. Both a run and a walk take their phase from the ground she covered. The dodge keeps the direction of the press, even if she turns while waiting for it.

The [Nova scripts and shaders](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond/tree/91aa952c4653c72767c3cff2f238ce879ad25df3/game) are the reference. The port lives in `game/play` in C++. The rules give it words and times. The land gives it places in the picture.

| Here | What came from Beyond |
| --- | --- |
| `stick` in `hand.cpp` | [NovaThird](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond/blob/e5ba464f1f2b7f5802b1841b13215bcfabd5b4fe/game/scripts/NovaThird.gml#L271-L286) reads both axes before the engine cuts off half of each. We use its limits for looking, 18% and 96%, on the reach of the thumb. Walking and pages share one straight rise between them. |
| `ink.cpp`, `shaders.h` | NovaUI, NovaUIText, NovaUIKerning and the shaders NovaSerif, NovaHeart and NovaGlyph. The waiting light and line follow NovaLoading. |
| `Ink::hint` | NovaGlyphs and NovaButtons for the signs on the controller. [Kenney's Input Prompts](../game/interface/buttons/LICENSE.txt) are CC0. We keep only the buttons we use. |
| `Screen::draw` and `hearts` | NovaLayout and NovaHints. The hearts keep to the window corner while hurt and for two seconds after healing. We draw our own heart in `tools/letters.py` from two round lobes and their tangents. The three channels of `heart.png` give the shader distance, shine and depth. No picture from Beyond went into it. |
| `Screen::step` and `prompt` | NovaKnown, NovaThing and NovaPrompt. After two uses a hint rests. Wait still and it comes back. The count lasts until the game closes. Run and Dodge each get one chance per journey. |
| `voices.cpp`, `speech.cpp` | The queue of voices is that of NovaMessage: one at a time, and the rules set the reading time. Where they stand is our own, from [the words](research/words.md). `Speech` asks for no picture, so `play_speech` can test it. |
| `Screen::panel`, `Meadow` | The rows and choices come from Reclaim's rules. Each new press starts a copy of the same moment. Only the picture follows the copy. A fire there cannot burn the real grass. |
| `page_way.cpp` | Beyond's [PageWay](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond/blob/91aa952c4653c72767c3cff2f238ce879ad25df3/engine/library/page_way.cpp) reads the stick and cross for NovaWay. A sideways press waits up to four steps in a list. A turn up or down cancels it. |
| `pages.cpp` | NovaPageButton, NovaList, NovaLost and NovaClose. Each page keeps its row. Losing the controller pauses play. Leaving a game takes a second press. |
| `map_page.cpp`, `page_parts.cpp` | Our own, from [the pages](research/pages.md). The map stays on its sheet from one opening to the next. The land of now follows two tiles a picture, those in the middle first. |
| `page_view.cpp` | Our own, too. The last view of the land stays sharp behind the title and pause. Pages and the game fade into one another over seven steps, as in Beyond. A new setting is one more `Row` in `pages.h` with its name, value and sentence. `controllers_drawn.cpp` has the twelve controllers as lines, from Beyond's NovaPadShapes, NovaPad and NovaPen, and the names around them. `Ink::pen` draws them at the size of the screen. |

The game has two kinds of letters, [Grenze](https://github.com/google/fonts/tree/main/ofl/grenze) for what one chooses and [Fira Sans Condensed](https://github.com/google/fonts/tree/main/ofl/firasanscondensed) for what one reads. The [SIL Open Font License](../game/interface/OFL.txt) stays with both. To change them, change the line of `head` or `text` in `tools/letters.py` and run `python3 tools/letters.py head text` with Pillow, its text layout support and NumPy. The signs of the map come from `tools/pages/signs.py` in the same way. As in Beyond's [letter maker](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond/blob/91aa952c4653c72767c3cff2f238ce879ad25df3/engine/tools/letters.py), each pixel gives a distance to the edge. For each sign the sheet has one cell. Each record in `head.bin` and `text.bin` has two character numbers and a signed width, all 16 bits, little end first. A zero first number gives the width of one sign. Otherwise the width adjusts a pair. The unit is a sixty-fourth of a pixel. The build packs the finished sheets, widths and signs into the program.

## One journey

As in Beyond's `app_folder.cpp`, SDL picks a folder for the player. Here it is Reclaim under AppData/Roaming on Windows or XDG_DATA_HOME on Linux (usually ~/.local/share). Starting a new download finds the same journey. A script stays out of that folder.

`game/play/save.cpp` uses the engine's `write_file` and `keep_names`. As for the players in Beyond's `Files::settle`, the contents reach the disk before the name changes. If writing fails the game keeps running and shows the problem on pause and before leaving. An unreadable file stays untouched for this run. For a new journey `Save::set_aside` renames `journey` to `journey.old`. Then the new one is written at once. If the old one cannot be renamed, nothing begins and the title says so.

Each file starts with four letters and a version byte. It ends with the engine's CRC-32 of everything before it. All numbers are little endian. `options` (RCLO, version 1) has a byte each for full screen, vertical sync, vibration and button family. `journey` (RCLJ, version 8) follows `game/play/record.cpp` in order. Numbers keep their stated widths, with four bytes for an int or count. A flag takes one byte. Text is UTF-8 with a byte count. Lists begin with a count. Cell arrays take their size from the land.

The rules build the fixed ground again. The file keeps the changed ground, grass, water, fire, people, animals, pieces, the hour and weather, the tale and the seed for the next roll. A search, a sound or a button press from the last step has no place there. The rules find what is near again on the next step.

Journey 2 adds the weather seed after the notes. A journey from version 1 keeps its wind and uses the old single seed for future weather.

Journey 3 adds the time left to stand up for each wolf, sleeper and old one, then the time left to run for each sheep. The counts come from their lists. The new timers start at zero on older journeys.

Journey 4 adds one bit per cell of the current land, in row order. The first cell takes the low bit of the first byte. What Taper has seen stays known when the water comes. Older journeys know only the view around her saved position. The yard and the heath start separately.

Journey 5 adds the phase of the last evening, how far the wrap has opened and how long it has been open. An older save at the fire starts with her arms closed. It keeps the time already spent there.

Journey 6 adds the smoking cells and the embers in flight. Both lists are empty on older journeys.

Journey 7 keeps the phase of a dodge, the stumble and pause after a bite and the step she will be pushed. Each beast keeps its pause and whether a blade pushed it. A straight roll in an older journey resumes at the same share of the distance. Running starts from a walk after loading.

Journey 8 keeps the time left for the first Run and Dodge signs, in seconds. A negative one means the chance has yet to come. Zero means the sign is gone for good. Older journeys wait for the first chance after loading.

Journey 9 keeps the start of the sweep, how much of the pause it has spent and which blows have yet to land. Journeys 1 to 8 already dealt every blow at the press. None of those hits plays twice.

Journey 10 keeps where each of the pack heard a step or a knock and how long it will listen there. Earlier journeys start with a free ear.

Journey 12 keeps the last mud and how much of it the two of the first night have left. Journey 13 keeps how far each talk has come, the step and its time, and where the jar stands. In older ones nobody has spoken about Gran yet. A row of talks may become shorter or longer later: the file counts them, and a number that is too high means the end.

Journey 14 counts the days since the stone was lifted, up to 3.9. Earlier journeys counted to 1.5 in half a minute, so one with its water back loads with all of it there, and one from the middle of that film gets the wind at once.

Journey 15 adds one byte for the part of the opening. The ordinary journey has zero there. The yard extends beyond the gate. Continue starts each summer again. At six it keeps the straw she swept away. In the autumn it keeps her place, broom, knife, gate and the print, foot and time of each turn. The river bed is already on the heath. The value for the tea table is reserved. For now it opens the late summer instead. Older journeys keep their own yard and carry on where they were.

Journey 16 adds one byte for how far the lake has sunk. In older ones it is full.

**Rows of words** use [the idea behind balanced lines in Chrome](https://developer.chrome.com/docs/css-ui/css-text-wrap-balance). Keep the number of rows. The longest row must lose a word before the block can be any narrower. Try just below that width until a row would be added. A deliberate break stays where it is.

**The morning at six** comes from [the script at Gran's house](AT-GRANS-HOUSE.md). Write each line once there. Keep its passage name, for example `### Jam`. Move the whole passage where you like in that scene. Write `> **Gran:** words` or `> **Taper:** words` on a line of its own. In a conversation, `> *Silence 1.5 s*` waits a second and a half. Plain sentences are for the reader alone.

At build time [the reader](../tools/lines.py) checks each line against the widths and letter pairs that the game uses. Four rows fit. It names the line on the page when it cannot read it. The game needs neither the file nor Python. A new passage belongs in `CALLS` for one line or in `TALKS` for a row of steps. A deed such as `> *Knock*` names a step in the rules. Its length stays there. The names follow the idea of [named passages in Yarn Spinner](https://docs.yarnspinner.dev/write-yarn-scripts/scripting-fundamentals/lines-nodes-and-options). Only the names connect the two, so no change of order on the page changes the numbers in a save.

**A talk in turn** is a row of steps in `game/rules/talks.cpp`: a line, a silence, or something that one of them does. Each step has its time there. `Talk::now()` says which one it is and `t` how long it has been going. `figures.cpp`, `taper.cpp` and `voices.cpp` draw only that. A new movement needs a kind of step, a place in `shown_of` and nothing else.

| A talk needs | Where |
| --- | --- |
| A number | The end of `Talk::Which`, never between two others: saves count them. `kMany` stays last |
| Its steps | A row of `says`, `taper`, `silence(seconds)` and what somebody does, and an entry in `kRows` with the person it is with |
| Who speaks a line | `kThem` is the person it is with, `kTaper` is Taper, and a `Person::Kind` is any third one who is there |
| How long a line stands | Nothing to write: 1.6 s and 0.055 s for each letter, then 0.3 s until the next |
| How it begins | `begin_talk(which, who)`, by Use (`talk_with`) or from the story. It begins where `talked[which]` says |

| What happens | `kOneBegins` | `kRuns` |
| --- | --- | --- |
| Taper walks, sweeps or throws within a step | It goes on | It goes on |
| She goes more than a step away, or something hits her | The line stands to its end, a silence breaks off, a movement ends. Then it waits for Use | It goes on |
| Use | Shows the next line at once | Brings the next reply in the yard |
| They turn to each other | Yes | No, the story turns them |
| A fade, a fall, or the water comes | It ends, and what is over stays over | The same |

`kAcross` is a talk like `kRuns` that starts across the yard. The picture stays wide. The stick stays free, even while Taper reads a reply. A call such as the one about jam comes with what happened and fades on its own.

The jar and the stool are plain shapes in `small_things.cpp` (`add_jar`, `add_stool`), and `Deeds::show_talk` puts them where the rules have them.

Keep each reader when the format changes. Add a new version and convert the old one in memory before writing. Changing what a number means, including the order of skills or how the ground is built, needs the same care as adding a field. Check the version, size, checksum and contents in a fresh game first. Never overwrite an unknown journey with a fresh start.
