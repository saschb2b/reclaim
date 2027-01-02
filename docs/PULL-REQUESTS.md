# Pull requests

Every change comes in as one, whether the owner makes it, an agent or somebody who has never been here before, and all have the same shape. Whoever reads it sees within a minute what a player gets from it and what shows that it works. The shape and the way are those of [Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond/blob/main/docs/PULL-REQUESTS.md).

On GitHub [the template](../.github/PULL_REQUEST_TEMPLATE.md) is there as soon as you open one. Before that a small program can read your text. It says what is still missing, with lines to copy, and tells nobody but you:

```sh
python3 .claude/skills/pr-description/scripts/check_pr_description.py DRAFT.md --title "What a player notices"
```

## The shape

**One topic, finished.** A stranger understands it in two minutes. Large work goes in portions that each leave the game better and whole.

1. **The title** says what a player notices, in at most 80 letters.
2. **Before the first heading** stand one or two sentences, 10 to 50 words: what was wrong or missing, and what one sees now. `Fixes #17, fixes #18` closes both issues. "Fixes #17 and #18" closes only the first.
3. **`## What changed`** has two to six points, one if it is something small. Each begins in bold with what a player notices. No list of files.
4. **`## Proof`** shows it:

   | What has changed | What belongs there |
   | --- | --- |
   | Something one sees | Whole [pictures](#pictures) of the game, before and after. Include the [cost](TESTING.md#picture-time) of both in ms |
   | Something that moves | A film |
   | An idea from [the collection](CONCEPTS.md) that is there now | Its picture [in its row](#a-concept-that-becomes-real) |
   | A rule of the game | What a play without a player says: three to five lines of a test, or how often something worked in how many tries |
   | Speed or memory | A table with the numbers before and after, on which PC, and the command that measures them |
   | A file of the picture, but nothing looks different | `**Looks the same:**` and why, with numbers or the lines of a test |
   | Only words in documents | The heading can go |

5. **`## Checked`** has a ticked line for everything that really ran, with what came out.
6. **`**Saves:**`** unchanged, or what happens to those of older versions.
7. **`**Open:**`** what is left or could not be tried.
8. **`## Decision for the owner`** if there is a new rule, or if balance, controls or the story change: one question, what is proposed, and what the other way would be.
9. **The two last lines** are promises, and you tick both: it is your own work, and we may publish it under these terms. Leave their words as they are. Why we ask is in [CONTRIBUTING.md](../CONTRIBUTING.md#what-never-goes-in).

80 to 220 words read well, and 300 are the limit. Pictures, addresses and code do not count. How it works inside belongs into the commits and into the documents: link to them.

## From the first commit to the merge

**A request is there as soon as the work has begun, not when it is done.** So [the list](https://github.com/saschb2b/reclaim/pulls) says at any moment what is worked on, what waits for whom, and what has a problem.

| What the list shows | What it means |
| --- | --- |
| Draft | Somebody works on it. The title and the first sentences say what one will notice, `**Open:**` what is still missing. GitHub only runs quick checks |
| Ready for review | It is finished: the pictures are there, and what ran is ticked. All checks run |
| Armed | It merges by itself as soon as `CI gate` is green. Whoever opened it mends a red check |
| Label `owner` | It waits for a word of the owner. The question stands under `## Decision for the owner` |
| Label `stuck` | It cannot go on. `**Open:**` begins with the reason |

One branch for one topic, called `AREA/topic`, from the newest `main`. Push after every step. What takes longer than a day goes in piece by piece. What nobody wants any more is closed with one sentence why, and its branch is deleted.

## An example

It is made up. The program above finds nothing missing in it.

```markdown
Whoever lit a fire on the heath stood in it as soon as the wind turned, without a warning. The wind now falls asleep for five seconds before it turns. Fixes #99.

## What changed

- **The wind falls asleep before it turns:** grass, smoke and coat tails hang down for five seconds.
- **Its front crosses the land:** one sees where it comes from before it arrives.

## Proof

The heath by day, 1280x720. Look at the grass to the left of her.
On a Radeon RX 7900 XTX at 1080p, median 8.1 to 8.3 ms, P99 12.1 to 12.4 ms.

| Before | After |
| --- | --- |
| ![Grass that bends to the east](https://github.com/user-attachments/assets/11111111-2222-3333-4444-555555555555) | ![The same grass, upright](https://github.com/user-attachments/assets/66666666-7777-8888-9999-000000000000) |

## Checked

- [x] `python3 tools/reclaim.py check`: all right, 0 wrong
- [x] Lit ten fires and waited for the wind beside each of them

**Saves:** unchanged.

**Open:** Nobody has played it with a controller yet.

## Decision for the owner

Five seconds without wind before each turn: is that long enough to notice? The other way would be a sound.

- [x] This is my own work. Nothing in it is generated art, comes from another player or editor for GameMaker games, from a decompiled game, or from somebody else's game.
- [x] It comes under this project's licence, the GPL-3.0, so everybody may use and change it. The owner of the project may also publish it under other terms, for example to use a library that does not allow the GPL.
```

## Pictures

- **Whole pictures as a player sees them,** 1280x720 and larger, and 640x480 where it is about reading. Two or three that say it, with the command that makes them.
- **Where they go:** open the text on GitHub and drag the file into it. GitHub keeps pictures and films and writes their address for you.
- **Never** a picture of somebody else's game.

**Whoever can write to this repository** puts them on the branch `pr-media`, which has nothing else, and links them by commit, so that they never change:

```sh
python3 tools/reclaim.py media AREA/topic PICTURE.png …   # makes small JPEGs of them, pushes them and prints the lines for the text
```

### A concept that becomes real

[The collection](CONCEPTS.md) shows how each good idea went from paint to the game. Whoever takes one a step further adds one picture to its row in the same request, with the date below it.

- **It lies in `docs/concepts/`** as `NAME-1-painted.jpg`, `NAME-2-model.jpg` or `NAME-3-game.jpg`. No picture is ever written over. If the game shows it better one day, that is `NAME-4-game.jpg`, beside the one before.
- **A JPEG, at most 1600 pixels wide and high.** About 300 KB are enough, and 600 KB are the limit.
- **Only what is in the game with this request.** What is not there yet stays empty.
- **Copy a cell that has a picture.** If yours is the first in its column, copy the heading with its `&numsp;` too: they keep the column wide, or GitHub makes the picture tiny.

## Commits

One line of plain English says what is better now, and below it, if needed, why. A commit names its author and no tools.

## Merging

- **`CI gate` builds and tests,** and nothing gets into `main` without it. A draft has only the quick checks. The others begin when you mark it as ready, or [when you ask for them](TESTING.md#the-whole-check).
- **Look again after ten minutes** whether it is in. Once GitHub had switched the arming off although everything was green.
- **You do not have to keep up with `main`.** Only if GitHub names a conflict, merge `main` into your branch once and solve it there. Never rebase and never force: whoever has read your commits finds them again.
- **It goes in with a merge commit,** so your commits keep your name.
- **Who can write to this repository** arms the request when everything is there: [AGENTS.md](../AGENTS.md#pull-requests-and-merging). From a fork that is not possible, and you do not need it. We do it.
- **A person reads the request of a stranger,** and that can take a few days. No program answers you here.
