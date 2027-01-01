# Reclaim

One hero, a jar of ashes at her belt, and lands that have lost their water. An action role-playing game in a modelled world full of light, wind and water,
seen from above and played with a controller. *Reclaim* is a working title.

You carry the ashes of the woman who raised you from land to land. Every land has a law of its own. At first it works against you, then you learn to use
it, and in the end you take a piece of it along. That piece changes what you can do everywhere else. Where a part of her has found its place the water comes
back, the land turns green, and a second game begins in it.

**It is at its very beginning.** What is there and what is not is listed in [the design](docs/GAME.md#what-is-there).

## Try the game

1. [Sign in to GitHub](https://github.com/login) first. You need to be signed in to download the game.
2. [Open the list of builds that passed](https://github.com/saschb2b/reclaim/actions/workflows/ci.yml?query=branch%3Amain+event%3Apush+is%3Asuccess).
   This takes you to **Actions**. Click the title beside the first green check mark. The newest build is at the top.
3. Scroll down to **Artifacts**. Click the name that starts with **Reclaim-Windows** or **Reclaim-Linux**.
   The long number tells us which version you have. The file called **pictures** shows Taper's first steps.
4. Open your **Downloads** folder. Unpack the zip into a new folder. On Windows, right-click the zip and choose **Extract All**.

- **Windows** — Open the new folder and double-click `reclaim.exe`. Windows may show the name as **reclaim**.
- **Linux** — Open a terminal in the folder and run `chmod +x reclaim && ./reclaim`. Use a recent distribution such as Ubuntu 24.04.

Taper starts at home. See [how to play](docs/GAME.md#playing) for the buttons and keys.

## Read on

| | |
| --- | --- |
| [The game](docs/GAME.md) | What it is, how a land works, how the pieces combine, the first land |
| [The direction](docs/DIRECTION.md) | What the owner loves, what they refused and what is decided |
| [Concepts](docs/CONCEPTS.md) | The good ideas in pictures, from the first paint to the game |
| [The niche](docs/research/niche.md) | What is out there already, and why this game and not another |
| [How a land becomes believable](docs/research/maps.md) | What others know about maps, what real heaths do, and what our camera shows |
| [One land](docs/research/one-land.md) | The plan of the new heath: its ways, the first water, the old channel |
| [AGENTS.md](AGENTS.md) | How we work here, people and agents alike |
| [Taking part](CONTRIBUTING.md) | What is welcome, and what needs a word before |

## Where it comes from

Nothing here begins from scratch.

- **The engine** and its picture are those of [Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond):
  the light and its shadows, the water, the rain and the mud, the wind, the forest and every blade of grass. The same owner wrote it. Nothing of the game that
  it was made for comes along.
- **The rules of camps**, how a pack guards, chases, calls for help and sleeps, are those of [Open Work Work](https://github.com/saschb2b/open-work-work).
- **The hero is Taper.** She was made for Beyond, too, and she is ours.

## Licence

[GPL-3.0](LICENSE), like the engine. The owner may also publish it under other terms.

The [fonts Grenze and Fira Sans Condensed](game/interface/OFL.txt) have their own licence. The [button signs by Kenney](game/interface/buttons/LICENSE.txt) are CC0.
