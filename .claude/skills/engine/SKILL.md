---
name: engine
description: Work on the engine in engine/, C++, or bring a newer state of it over from Beyond. Use it for drawing, light, water, weather, sound, controllers, files, crashes and speed, before you write anything that the engine might have already, and when Beyond has something new that we want.
---

# The engine

[docs/ENGINE.md](../../../docs/ENGINE.md) says what is where, how a new state comes over from Beyond, what we change in it and how it is built.

1. **Clean room.** The engine was written from recordings, GameMaker's manual and own tests. Read no source of another player or editor for GameMaker games, and do not write down what you remember of one.
2. **It is there already.** Search `engine/docs/VIEW.md` for the thing in plain words before you write a line: `grep -n "puddle" engine/docs/VIEW.md`. Then read the header of the class that it names. Headers say what a thing is for and in which units.
3. **Where does it belong?** What every land needs belongs to the engine, in a new file or as a setting with Beyond's value. What only one land needs belongs to `game/`.
4. **A test that fails first,** then the smallest change in the file of its subject. Tests are `engine/tests/FOLDER_NAME.cpp`, each a program of its own, and `python3 tools/reclaim.py check FOLDER_NAME` runs one. Style is in [ARCHITECTURE.md](../../../engine/docs/ARCHITECTURE.md): short functions, no global variables, no exceptions, no warnings, files below 600 lines.
5. **It runs elsewhere, too:** 32 bits, Windows, OpenGL ES 2, a processor that is 15 times slower. Each quality has its own share of the work, so whatever is new says what it costs in the lightest one.
6. **Look at it.** A change of the picture is judged in pictures at full size, by day and night, in the qualities 0 and 3.
7. **The document says it in the same commit.** For our own changes that is a line in ENGINE.md. `engine/docs/` stays as Beyond wrote it.
