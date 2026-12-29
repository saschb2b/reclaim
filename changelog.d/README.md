# Entries of the next release

Whatever a player notices gets an entry, in the pull request that brings it. Each pull request writes a file of its own here and never into `CHANGELOG.md`: if all wrote there, each merge would put every other open pull request into a conflict.

- **Name:** `changelog.d/AREA/TOPIC.md`, for example `heath/lee.md`.
- **Area:** one of these folders. A release lists them in this order, each with its heading (`AREAS` in `tools/changelog.py`).

  | Folder | Heading | For |
  | --- | --- | --- |
  | `story` | The story | What one hears, reads and finds out, and home, where it begins |
  | `hero` | Taper and what she can do | Her skills, the pieces, how she moves |
  | `heath` | The heath | The first land, dry and green: who lives there, its law, its places |
  | `looks` | Looks and sound | Light, water, weather, plants, effects, sounds |
  | `controls` | Controls and screen | Buttons, controllers, everything that is written on the screen |
  | `platforms` | Computers and handhelds | One system alone, speed, windows, installing |
  | `fixes` | Fixes | Something broken that works again, with nothing new to see |

  A new land gets a folder of its own.
- **Content:** `- **A sentence in bold that stands for itself.** One or two more for players.` Further lines of an entry begin with two spaces, a file may hold several entries and no empty line. Links begin at the root of the repository (`docs/GAME.md`).
- **Words:** for somebody who plays the game. No names of functions, and nothing that gives away what one should find out. What only we see (tests, tools, documents) has no entry.
- **Check:** `python3 tools/changelog.py check`, which the tests run as well. `python3 tools/changelog.py` prints what the next release holds.
- **Release:** `python3 tools/changelog.py release VERSION` moves all of it into `CHANGELOG.md` and deletes the files.
