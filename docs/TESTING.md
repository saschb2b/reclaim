# What proves what

`python3 tools/reclaim.py check` runs everything here that this checkout has and this computer can.

| What | How | Where it runs |
| --- | --- | --- |
| The tools, the documents and their links, the entries for players, the text of a request | `python3 -m unittest discover` | Everywhere, and on GitHub for every push |
| The engine: numbers, sound, controllers, files, drawing, water, wind, plants, light | `python3 tools/reclaim.py check`, or with the beginning of a name only some: `check view_wind` | Linux and Windows, and on GitHub before a merge |

| The rules: her house, the heath, both of its faces | `python3 tools/reclaim.py check rules`. What begins with `rules_` in `game/tests/` is a program that plays | Everywhere, and on GitHub before a merge |

**Two states of the rules** can be compared line by line: `.build/check/game/trace SEED home|dry|green SECONDS` prints what happens in a play. If a change should have changed nothing, both print the same.

The tests of the engine are those of Beyond that need nothing of its game. On Windows 34 of the 199 are left out: they ask Linux for a picture without a window or for its language, or take an American keyboard for granted. GitHub runs every test, and builds nothing if a request changes neither the engine nor the game.

What a program cannot prove: whether it is fun, whether one understands it without words, and how it feels in the hand. Only somebody who plays says that. As long as nobody has, a request says so under **Open**.

## Releases

There has been none. A release needs the word of the owner, and so does everything else that is published outside of this repository's requests.
