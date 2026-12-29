# Reclaim

One hero, a jar of ashes at her belt, and lands that have lost their water. An action role-playing game in a modelled world full of light, wind and water,
seen from above and played with a controller. *Reclaim* is a working title.

You carry the ashes of the woman who raised you from land to land. Every land has a law of its own. At first it works against you, then you learn to use
it, and in the end you take a piece of it along. That piece changes what you can do everywhere else. Where a part of her has found its place the water comes
back, the land turns green, and a second game begins in it.

**It is at its very beginning.** What is there and what is not is listed in [the design](docs/GAME.md#what-is-there).

## See the heath

You can draw a picture of the land before there is a game to play. Sign in to GitHub and open the newest green
[run on main](https://github.com/saschb2b/reclaim/actions/workflows/ci.yml?query=branch%3Amain+event%3Apush+is%3Asuccess).
Under **Artifacts**, download **Reclaim-Windows** or **Reclaim-Linux** for a 64-bit PC and unpack the zip in a fresh folder.
The number after the system is the commit. The same run has the picture that Linux drew, under **heath**.

- **Windows** — Double-click `shot.exe`.
- **Linux** — Open a terminal in the folder and run `chmod +x shot && ./shot`. Use a recent distribution such as Ubuntu 24.04.

Open `heath.png` in that folder. There is no game window yet. To make another picture, give it another name.
Try `./shot green.png land=awake rain=1` in a terminal, or `.\shot.exe green.png land=awake rain=1` in PowerShell.

## Read on

| | |
| --- | --- |
| [The game](docs/GAME.md) | What it is, how a land works, how the pieces combine, the first land |
| [The direction](docs/DIRECTION.md) | What the owner loves, what they refused and what is decided |
| [The niche](docs/research/niche.md) | What is out there already, and why this game and not another |
| [AGENTS.md](AGENTS.md) | How we work here, people and agents alike |
| [Taking part](CONTRIBUTING.md) | What is welcome, and what needs a word before |

## Where it comes from

Nothing here begins from scratch.

- **The engine** and its picture are those of [Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond):
  the light and its shadows, the water, the rain and the mud, the wind, the forest and every blade of grass. The same owner wrote it. Nothing of the game that
  it was made for comes along.
- **The rules of camps**, how a pack guards, chases, calls for help and sleeps, are those of [Open Work Work](https://github.com/saschb2b/open-work-work).
- **The hero is Taper**, a lamplighter. She was made for Beyond, too, and she is ours.

## Licence

[GPL-3.0](LICENSE), like the engine. The owner may also publish it under other terms.
