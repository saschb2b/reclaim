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

As little as possible, and so that it could go back to Beyond:

- **New things go into new files,** or into `game/`, which only we have. In a file of theirs we add a few lines, a setting or a door, and we do not tidy it up.
- **A setting has the value of Beyond** if nobody says anything. So its own tests go on being right.
- **What is good for Beyond, too, is offered there** as a pull request of its own, if the owner says so.

## Build

A compiler for C++17, CMake, Ninja and SDL2 are needed:

```sh
sudo apt-get install g++ cmake ninja-build libsdl2-dev libegl-dev libgles-dev               # Debian and Ubuntu
pacman -S mingw-w64-x86_64-{gcc,cmake,ninja} && sh tools/sdl2.sh                            # Windows, in the MSYS2 shell MINGW64
cmake -S . -B .build/check -G Ninja && ninja -C .build/check
```

What MSYS2 calls SDL2 imitates it on top of SDL3 and has other ideas about controllers, so on Windows `tools/sdl2.sh` makes the real one, the same that Beyond ships.

All of it has about 1,300 files, so the first time takes some minutes. After that only what has changed is built.
