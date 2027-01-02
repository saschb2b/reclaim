# AGENTS.md

Reclaim is an action role-playing game about one hero who carries ashes through lands that have lost their water. Each land has a law of its own that changes how one has to play, and gives a piece of itself that changes what one can do anywhere. It is played with a controller. Its picture is that of the engine that was made for [Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond), here "Beyond" for short. There it shows drawn pixel figures in a modelled world. Here **everything is modelled, the figures as well**.

What the game is stands in [docs/GAME.md](docs/GAME.md). What the owner loves, what they refused and what they have decided stands in [docs/DIRECTION.md](docs/DIRECTION.md). Decide by these two, and by their examples when they are silent.

## How to work

1. Work from this repository's root. Check `git status` before editing and preserve unrelated changes.
2. **Everything that somebody has to know stands in this repository.** Not in the memory of an agent, not in a chat, not on one computer. Whoever comes next has a fresh clone and nothing else. A wish of the owner goes into DIRECTION.md, the game into GAME.md, how something works into the document beside it, a way of working into a skill in `.claude/skills/`. It goes there in the change that follows from it.
3. **Never from scratch.** Light, shadow, water, rain, mud, wind, plants, steps in the sand, sound, controllers, files: [the engine](docs/ENGINE.md) very probably has it, polished for weeks. Look there first, and use as much of it as you can. For camps, ways, skills and levels look into Open Work Work.
4. **Never out of one's own head.** Before a direction, a rule, a land, a body, a page or a number that a player feels, see how others have solved it, why, and where it went wrong for them. Take their reasons, and never clone. The skill `look-first` says how, and [`docs/research/`](docs/research/) has what is known already.
5. Whoever changes what one sees takes stock first, judges pictures at full size as a strict art director, and goes on after the first version that works.
6. `python3 tools/reclaim.py check NAME …` runs the tests that your change touches. [GitHub runs all of them](docs/TESTING.md#the-whole-check), also for a draft. Show a number or a picture as proof, and say what could not be tried.
7. Work through to the merge without asking. Every change is a [pull request](#pull-requests-and-merging) from its first commit on.
8. **The main thread leads and does not build.** It works through a team whose members have a domain each, in `.claude/agents/`: `concepts`, `story`, `rules`, `maps`, `land`, `light`, `water`, `rooms`, `figures`, `sidekick`, `play`, `pages`, `sound`, `keeper` and `moments`.

**Skills:** `characters` for everybody who lives in this world, `environments` for whoever makes or judges a part of a place, `engine` for its C++ and for new states of it, `find-references` for whoever is about to draw, model or judge something and has not seen a picture of it, `look-first` for whoever is about to decide or build something new, `moments` for calling the agent who fills a place with joy, `orchestrate` for whoever leads the team, `parts` for whoever is one of it, `pr-description` for the text of a request, `review-pr` for the request of somebody else, `writing` for every sentence that somebody will read.

Correct a document in the change that makes it wrong, and write everything in one place only. How a sentence is written, in the game and outside of it, stands in the skill [writing](.claude/skills/writing/SKILL.md).

## What always holds

- **From look to rule.** In Beyond the view never changes the game. Here wind, water, light, tracks and rain are rules, and that is the point of it. The rules decide and the view only shows: nothing in the rules knows of a picture, so a program can play the whole game by itself.
- **Nothing of the other game.** The engine, the hints and menus that were written for Beyond, and Taper are the owner's own and come along. The scripts, rooms, figures, sounds, music, words and names of the Zelda game do not, and neither does anything of Blizzard's: no names, no data, no numbers of theirs.
- **Clean room.** The engine is our own from the first line. Whoever works on it does not read the source of other players or editors for GameMaker games, not here, not on the web and not from memory.
- **No new dependencies.** SDL2 and one small decoder for sound are the only ones.
- **Whoever lives here is modelled in the way of Taper:** people, animals, and the others, who have [got up out of the ground of their land](docs/GAME.md#what-lives-here), with her line, her tones and her care, made by our own scripts (skill `characters`). What they live in is the engine's. Nothing is pixel art, neither figures nor things nor letters, and not for a while either: until somebody has their body they are plain clay, and [the design](docs/GAME.md#what-is-there) says so.
- **Pictures and sounds are our own.** Nothing generated, nothing of others.
- **Others' work keeps its notice.** What is adapted from Open Work Work (MIT) says so at the head of its file, with the copyright line.
- **The story is the owner's.** What an agent proposes is marked as a proposal until the owner has taken it. Texts in the game are placeholders until `story` has written them by the skill `writing` and the owner has read them.
- **Never in a commit:** programs, saves, credentials, device logs, addresses and paths of somebody's computer. This repository is public.

## Pull requests and merging

This section is standing permission to commit, push, open a pull request and arm it. Do all four unasked:

```sh
gh pr merge NUMBER --auto --merge --match-head-commit SHA
```

GitHub then merges it as soon as `CI gate` passes, and deletes the branch. No commit reaches `main` without that check.

- Ask first only before you reverse one of the owner's decisions, before a risky change, or before a public action outside this workflow. A release is one: its tag waits until the owner has said yes. A new rule of the game goes in and is named under `## Decision for the owner`, as long as they have not decided otherwise.
- **One topic, one branch, one pull request, from the first commit on.** Branch `AREA/topic` from `origin/main`, push, and open it as a draft at once. The list of requests says what is worked on, what waits and what is stuck.
- **Nothing lives only on a PC.** Push after every step. Two branches live beside `main` and are never merged by hand into anything else: `pr-media` holds the pictures of the requests, and `beyond` the engine as it is in Beyond.
- **Whoever opens it brings it in.** A draft only while work remains, then ready and armed in the same step. A red check is yours until it has merged.
- Commits name only their author, without `Co-Authored-By` lines.
- Every description has the one shape of [docs/PULL-REQUESTS.md](docs/PULL-REQUESTS.md), with pictures from the branch `pr-media`. The skill `pr-description` writes and checks it.
- **Whoever builds an idea from [the collection](docs/CONCEPTS.md)** adds its picture to its row [in the same request](docs/PULL-REQUESTS.md#a-concept-that-becomes-real).
- What a player notices gets an entry of its own in [changelog.d/](changelog.d/README.md), never in `CHANGELOG.md`.
- Bring in `main` for a conflict and before the last proof. Never rebase or force-push.
- After the merge delete the local branch. If it breaks `main`, fix it forward at once.

The flow is that of Beyond, as the owner wishes.

**In a fork** [CONTRIBUTING.md](CONTRIBUTING.md) comes first: it says what needs a word before. Open the pull request and stop there, only we arm it. Requests of others: skill `review-pr`.

When handing off, link the pull request and say what changed, what ran and what is unverified.
