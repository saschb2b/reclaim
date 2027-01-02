---
name: find-references
description: Find good pictures of anything on the web, choose the few that help, and look at them before you draw, model, light or judge something. Use it whenever you are about to make a thing that you have not seen, for storyboards, concept pictures, figures, animals, plants, ground, houses, tools, clothes, menus, maps and movements, when somebody says that something looks wrong or fake, and whenever you only have texts about a thing. It has one command with fifteen sources and says which one is good for what, how one chooses, and what never happens with these pictures.
---

# Find references

The owner had to send six storyboards by hand and asked why: "I had to supply you with a handpicked selection that I found online. And I'm wondering why you weren't able to pick them yourself." The answer was that nobody had looked. We had read texts about storyboards and drawn from them. Three versions were refused.

**A text about a thing does not show you the thing.** If you have only read about it, write that in your report.

The skill [look-first](../look-first/SKILL.md) asks why others solved something in their way. This one finds what you can see.

## The command

```
python3 tools/reclaim.py find                                            # names all sources
python3 tools/reclaim.py find land peat bog                              # up to thirty pictures on one numbered sheet
python3 tools/reclaim.py find land peat bog --take 8 16                  # brings these two in full size
python3 tools/reclaim.py find trailer Hades --film 2 --from 41 --to 43   # thirty stills of two seconds
```

It takes ten seconds, needs no key, and prints where the sheet is. You open that file. What one of us has found stays for everybody on this computer, so the same words cost nothing the second time.

## Where to look

| You need | Ask | What came when we tried it |
| --- | --- | --- |
| A game: its light, land, figures | `games` and its name | 19 official pictures of *Kena* |
| **A movement:** a dodge, a hit, water, a cut | `trailer` and the name of the game, then `--film`, `--from`, `--to` | 15 stills for each second. It shows what no single picture can |
| Menus, maps, signs on the screen | `menus` and the name of the game | 21 pages of *Horizon Zero Dawn*, its map, too |
| Light, colour and frame of a scene | `films` and the name of the film | Stills from the whole film |
| **Storyboards,** colour scripts, backgrounds | `animation` with `storyboard`, `color script`, `background`, or a film | The boards of *ParaNorman* in three greys |
| How people draw one thing | `drawings`. With `tutorial` or `study` at the end it brings lessons | Thirty lessons on heads |
| Land and weather as a mood | `paintings` with one word: `heath`, `drought`, `storm` | Few, but good ones |
| A plant or an animal | `nature` and its name. The Latin one is exact. A last word asks for more: `young`, `egg`, `track`, `feather`, `flower`, `seed`, `autumn`, `bare` | `pluvialis apricaria young` brings chicks. Without `young` all thirty were grown birds |
| **Land, farms, mills, weirs, walls, ways** | `land` | Thirty peat bogs. This is what our heath is made of |
| Old tools, clothes, pots, furniture | `things` | Museums. Much of it was made for the rich, so look for what people used every day |
| Ground, bark, stone, a roof from near | `ground` | On the sheet a ball shows how deep it is. `--take` brings the flat picture |
| How others model a figure or a thing | `shapes` | Turn it on its page and look at the shape from all sides |
| How something works, old engravings | `wiki`, in the plural: `Buckets`, `Windpumps` | It opens the collections with this name |
| Anything else | `photos` with one or two words | New photographs, mixed |
| **Pictures in an article that you have found** | `page` and its address | Search the web for words first, then ask for the page. It also reads an open Pinterest board |

**Not open to us:** ArtStation has the best pictures of games and refuses programs. A search over the whole web needs a key. Only the owner can decide about the browser or a key. Work with the sources above, and ask the lead if they are not enough.

## How one chooses

1. **Write down what you want to learn, as one question.** "What holds the staves of a bucket together?" is a question. "Bucket" is none. You have found enough when you can answer it.
2. **Ask at least two sources that are far apart:** the thing itself, and somebody who has drawn, built or filmed it well. For something in the game, add one that is seen from above.
3. **Use other words before you use more pictures.** Take the word of the people who work with it, a narrower one, the Latin one, or another language. "Trug" finds what "basket" never finds.
4. **Open the sheet and choose three to seven.** They should differ from each other. Five that show the same thing are one. Keep one that shows how it goes wrong.
5. **Bring these in full size and open each one.** Only then you see how it is made.
6. **Write down what you see, in words that one can build from:** numbers, order, proportions, what touches what. "Two iron hoops, the lower one wider. Two staves stand higher and have a hole for the handle." If you cannot write five such lines, you have not looked long enough.
7. **Put your own work beside them at the same size.** Do that before you show it to anybody, and say in your report which one is still better and why.

**What the owner has sent comes before everything that you find.** It lies beside the finds, in `references/` of the team's folder. New pictures from them come into `references/inbox/`.

## What to be careful with

- **Generated pictures.** They look right and are wrong: the rods of a basket end in the air. `drawings` and `shapes` only bring what is from 2021 or older, from before there were many. Everywhere else you have to look for it yourself.
- **Posed pictures.** What a game shows in its shop is chosen and often made more beautiful. For how it really looks take `trailer`.
- **One beautiful picture.** It pulls everything towards itself. So there are always several.

## What never happens

- **No picture of others goes into this repository,** into a request, into a changelog or onto a public page. It stays in the team's folder on this computer. In the repository stand your words and the address of the page.
- **Nothing is traced, cut out or put into the game.** We take how something is made, and never the strokes, the figure or the texture. This also holds for pictures that are free.
- **Nobody works around a refusal.** If a source says no, take another one. Ask one thing after the other, ten at once shut a source for all of us. The command never pretends to be a browser.
- **No name of this project or its owner** goes into a search.

## What belongs into your report

Say how many you have looked at, and where. Give the addresses of the three best. Name one thing that you build differently because of them. If you found nothing, say that first. Then the lead can ask the owner, as they did with the storyboards.
