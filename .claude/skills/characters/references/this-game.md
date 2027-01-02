# This game: who lives here, numbers, commands, limits

This page is ours. The others in this folder come from Beyond as they are there and hold for any game.

## What the player sees

| | |
| --- | --- |
| Unit | 1 is one pixel of the land. x to the figure's left, it looks to -y, z up. Taper is about 22 high, a cell of the ground 8 wide |
| The game's camera | 56 degrees down. Something 10 units high shows about 6, one that is 10 units further south about 8 |
| True size | 5 pixels for a unit in a picture of 1280x960, so Taper is about 100 pixels high. Show a figure three times as large beside it |
| Ground | Peat, dust, sand, mud, grass, shallow water, boards, by day, at night beside a fire, and in the rain |
| Light | Still in steps, and no part of a figure throws a shadow on another part. `light` makes it soft, so paint no light and no shade into a picture |
| Line | Still near-black, .34 units around and .18 inside. It goes, so a shape has to be clear without it (`kAround` and `kInside` in `engine/view/hero_figure.cpp`) |

## Taper's numbers

- About three heads high, the head seven to seven and a half units. Grown up, nobody under twenty. "Not big": rather chibi, and still a badass woman.
- Women: soft masses, sharp lines, slim neck, shoulders as wide as the head, a waist, strong thighs. Lower legs, boots, forearms and hands heavier than life. A weapon is not longer than its bearer is high.
- `HERS` and `HIS` in `engine/tools/models/hero/body.py` are bodies to begin with, never to end with. Each figure changes them with its own `BUILD`.
- She is left-handed. A blow goes from her right to her left and reaches about 25 units.

## Who lives here

What each of them does stands in the rules, and the picture has a movement for every line of it. The black shape says the state before anything else does. The names are placeholders until the story is written.

People, rabbits and fish were born. All others below have [got up out of the ground of the heath](../../../../docs/GAME.md#what-lives-here). In the code some still have the name of the animal that they were at first: `wolf` is one of the pack, `sheep` a grazer, `dog` the small one with Tjark.

| Who | What the heath has made of them | What they do |
| --- | --- | --- |
| **Her**, who has died | Lives in the first minutes only. Knows the wind without looking up | Walks with a hand on somebody's shoulder, points with her chin, listens at the step, watches the smoke from the fire |
| **Okka**, the oldest | Sits in the lee of a wall and has done so for so long that one could take her for a part of it | Sits, turns her head, moves to the other door when the wind turns |
| **Fenna**, a child | Everything on her that can fly away is tied up | Runs, hops, throws stones, stands still for exactly one second |
| **Tjark**, a shepherd | The tallest and strongest. A closed cloak of brown wool down to his shins, so that he is one dark shape from far away. Always something in his hands | Stands with his crook, looks over the land, sits with the cloak over his knees |
| **Jelle**, the miller without water | Broad, and heavy on his heels. Big hands that have had nothing to turn for years: his thumbs are behind his belt | Sits at his wheel, listens, stands up in the green land |
| **The small one with Tjark** | Knows one smell. Lies with its face in the wind | Sleeps, lifts its face, comes, goes home |
| **The grazers** | Got up where the cotton grass stands. They live with the people and take the dew from the grass, with their backs to the wind, all of them | Stand, drink, walk a few steps, turn when it turns |
| **The pack** | [A piece of the heath that is hollow](#the-pack), and thirsty. It goes on its torn rim, and has a dark hollow where others have a face. They hunt by scent, and they lie flat, in the lee, back to back | Sleep, listen, smell, watch, walk, run, circle, crouch (0.42 s), leap, pant, run from fire, drink at dusk |
| **The ones in the mud** | Out of the bed of the lake. No eyes. Skin that feels every ring on the water | A bulge that comes closer, rise (0.55 s), leap, lie stuck and helpless, dig themselves in |
| **The old one** | The first that got up here, so long ago that the land grows on it again | Bulge (0.95 s), jump, land, mouth, hop home, and lie as an island |
| **Rabbits and fish** | As in life. A burrow has two doors, too, and the fish come with the water | Not in the rules yet |

A state that hurts somebody needs a black shape of its own for as long as it lasts in the rules, and the numbers above are those times.

### The pack

![Asleep, at rest, smelling, hearing, seeing, hunting, about to leap, and beaten](https://raw.githubusercontent.com/saschb2b/reclaim/a89591299e300393e92bf69a8fc3f09b7a9fc37a/prs/figures/pack-body/hill-signs.jpg)

- **Grass means calm, dark means you.** From far away one sees its grass while nothing is the matter. When it notices something it turns its dark hollow to it.
- **One sees where it ends.** Bare, dry, torn earth runs around it and around its hollow. By day that is a light line, and at night it catches the moon. The grass of the meadow lies flat below it (`Living::presses`), or that would cover the line. Below its rim it is dark, and in a leap that shadow stays on the ground.
- **Three signs before it hunts,** each with a black shape of its own. It *smells* somebody: long and flat, and its tip goes slowly over the ground to one side and to the other, until it stops. It *sees* somebody: all of it is one opening. It *hears* something: it stands across, and its hollow is an ear on its side.
- **It has no legs.** Its rim goes in waves. Roots hang out of it in uneven bunches and never in pairs, and a few long ones trail behind.
- **No two are alike.** One body, but each is longer, higher or rounder than the others (`shape()` in `game/look/figures.cpp`), and something else grows on it: grass, heather, short, long or coarse grass, or grass with ears.
- **Asleep it is a hill.** It lies in the flat top of a mound of about 50 by 44 pixels and 20 high, grass and all (`bed()` in `hollow.py`). The turf of both is one, on bare ground and on a slope too, and no shadow of its own gives it away.
- **Its breath is the only sign.** 6.4 s for one: in until 2.3 s, out until 5.0 s, then nothing. It moves by about one pixel, so one has to stand close and wait. No two of them breathe at the same time.
- **One of them snores:** always the sixth, `kSnorer` in the rules. Its breath is counted once (`game/look/snorer.h`), for the body and for the sound. When something disturbs it, it ends this breath and holds still. In from 0.3 s to 2.3 s, with a tremble. Then it holds its breath until 2.7 s, and lets it go until 5.0 s through a lip that flaps about five times a second. The grass before it bows, but not its own (`Living::combs`). Then silence until 6.4 s.
- **The sixth has lain on its left side.** As long as it is awake the grass there is flat and the other side stands (`Living::lain`). That is the side which the camp sees when it comes past, late as ever.
- **It wakes in two steps.** First the ground cracks around it, from its lip to both sides, and the grass there falls over to the outside, or it would hide the crack. One sees the first black after 0.1 s. Only then its lid opens, after 0.25 s. So one sees that something begins before one sees what.
- **A blow comes out of one angle.** There is no movement for front, side or back (`game/look/struck.cpp`). The first picture is the strongest one, and nothing goes over into it: all of it leans away from the blade by 26 degrees, its rim is off the ground on that side and digs in on the other, and it is pressed in where the blade went. It holds that as long as the rules hold it (`Beast::hit_stop`), while its lip goes on. Everything after that is coming back, quickly at first. It does not turn to face anybody meanwhile.
- **A piece is missing afterwards.** Each blow leaves a hole with a pale torn edge where the blade went in, up to three, and one looks inside. So one sees who has been hit twice. The fourth one breaks it: its roof goes in there first, and all of it falls to the other side. The hollow is filled then: no hole, no line and no dark ground, only a low patch of broken turf. A round dark hole that stays reads as a mouth that waits.
- **Where it got up, something is missing in the ground.** A ring of torn earth stays there until it lies down on it again. Whoever finds an empty bed knows that somebody is about. Whoever comes at night finds all six of them empty.

### The line is life

A law on trial, for everybody who has got up out of the ground. Who sleeps has no line, and what grows on them is the meadow's own: as high, in the same light, moved by the same wind. The engine draws it as a part of the meadow (`HeroBody::Tuft`, `Living::line`). The line comes while they get up, and goes out when they fall apart. So one sees from far away who is awake.

### Looked up: who lies there as ground and then gets up?

The question: *a piece of the land that is somebody, without being unfair and without a face.* Looked up on 2026-12-29. Where a cell says "not found", no page that we could open says it. What nature and old stories know of it is in [life out of the ground](../../../../docs/research/life.md).

| Who | What they did | What gives it away, and why | What went wrong | We take | Does not fit our camera |
| --- | --- | --- | --- | --- | --- |
| [Stone Talus](https://zeldawiki.wiki/wiki/Stone_Talus), Breath of the Wild | A heap of boulders that puts itself together when one comes near. Slow; one is safe behind it | The ore on it, which is also the place to hit. How long it takes to get up: not found | With two arms it is a golem | Slow and heavy, and its back is the safe side | Arms. One has to climb it to see its place |
| [Evermean](https://zeldawiki.wiki/wiki/Evermean), Tears of the Kingdom | A tree that jumps out of the ground and walks on its roots. It has no eyes and no ears, and still sees and hears | It fidgets now and then | [Kotaku](https://kotaku.com/tears-of-the-kingdom-totk-horror-depths-gloom-switch-1850562373) calls it a jump scare; [a guide](https://gamerguides.com/the-legend-of-zelda-tears-of-the-kingdom/database/enemies/monsters/evermean) writes "you'd never guess" | It needs no face. It moves a little in its sleep | The jump out of the ground. Roots as legs: from above they are a spider |
| [Wood Wraith](https://diablo4.wiki.fextralife.com/Wood+Wraith), Diablo | A tree that stands still until one is near, then walks slowly and hits hard | Not found. Diablo's artists say what holds for all of theirs: [legible before anything else](https://gameranx.com/features/id/5666/article/gdc-2012-the-art-of-diablo-iii/), and [the ground dimmed, the strong contrast kept for who acts](https://gamedeveloper.com/design/gdc-2012-diablo-iii-s-art-director-shows-off-design-process) | Depth was hard to see from above, until they gave it more contrast | The hole is the strongest contrast on the body, and the only one. Large forms, little detail | Nothing: it is our camera |
| [Mimic](https://www.avclub.com/the-four-habits-of-highly-effective-mimics-1798247722), Dark Souls | A chest that is somebody | It breathes, and it lies askew | "Opening 10 is kind of a bore." [PC Gamer](https://www.pcgamer.com/games/rpg/after-playing-last-year-s-soulslikes-shadow-of-the-erdtree-reminded-me-that-no-one-knows-how-to-use-ambushes-like-fromsoftware) on ambushes: they work once, and need suspense before them | Two signs that one can learn. The pack is no trap: one can find it asleep | A chain that hangs wrong is too small for us |
| [The colossi](https://glitterberri.com/extended-developer-interview/making-of-the-colossi/), Shadow of the Colossus | Neither building nor animal, so that nobody knows which | They have fur, because plain forms with details did not look large | It looked cruel when they were too much alive | Grass everywhere, or it is a shell. No part that an animal has | |
| [Trapdoor spider](https://www.desertmuseum.org/books/nhsd_trapdoor_spider.php?print=y) | Lid of earth on a hinge. At night it waits [with the door half open](https://dlab.epfl.ch/wikispeedia/wpcd/wp/t/Trapdoor_spider.htm) and feels steps in the ground | The gap | | Its opening is its front. Awake and calm: a gap. The lid goes first, the body after it | |
| [Stonefish](https://fishesofaustralia.net.au/Home/species/3751) and [antlion](https://en.wikipedia.org/wiki/Antlion) | One shovels the sand out from under itself and piles it around its sides. The other digs a pit, and feels with hairs from which side a step comes | The ring of loose ground around them | | A ring of bare earth around who is awake, and where one lay. Roots of the rim that rise on the side of a sound | |

**So we do it** as the trapdoor spider does, because its lid is its front and shows by itself where it looks, and differently in that it is not hidden to catch anybody: one can find it asleep, by its breath.

**What we expect, before it is built.** In the game's picture the dark of the hole is nothing while it sleeps, a gap at rest, and at least three times as much for *seen* as for *smelled*. The dark shows within 0.2 s of getting up. From above less than a tenth of the body's upper side is without grass, in every pose.

**What came of it.** In the picture at 1280x720, on bare ground and turned to the eye, dark pixels with the line around it: asleep 0, at rest 1391, *smelled* 1371, *heard* 2563, *seen* 3772, hunting 2064, about to leap 3155, beaten 1368. So *seen* is 2.8 times *smelled*, a little less than we expected. *Smelled* is no darker than calm. There the long form and the slow tip tell it. When it gets up the first dark came after 0.3 s, later than we expected. So the ground cracks first now, and that shows after 0.1 s. The bare tenth is not measured. The first rough one had no pale edge. In the grass of the meadow one saw a hole and a bush, and could not tell where to strike.

**How it is built.** Turf between two rings: a torn rim on the ground, and a lip. Every state is where the lip is, how wide it opens and where it looks (`turf()` in `hollow.py`). So it has no crown that could tear, it needs no arms, and it falls open without turning over. On a slope each part of its rim lies on the ground below it.

**Not known:** how many seconds the makers let theirs get up. No page says it, and we did not measure it in films. So our 1.5 s stay a guess of our own.

### Ideas for later

**Shards** belong to the bed of the lake. In the dry land they are plates that lift off the cracked ground. After the water the same ones are soft, and they are what lives in the mud. So the second game of the land changes who lives there.

![Plates of dry mud: flat, getting up, as a bud, standing against the wind, as a wedge, drawn back, and scattered](https://raw.githubusercontent.com/saschb2b/reclaim/13afa77a793579ccf5b8fb991f503478191033f4/prs/figures/pack-outlines/idea-shards.jpg)

**The hoop** could be somebody who lives here in peace. It rolls with the wind and lies down where the lee is, so it shows both without a sign.

![A ring of heather and roots: flat, getting up, leaning, upright, rolling, drawn long, and broken open](https://raw.githubusercontent.com/saschb2b/reclaim/13afa77a793579ccf5b8fb991f503478191033f4/prs/figures/pack-outlines/idea-hoop.jpg)

## Commands

They are in `engine/tools/models/hero` and most come from Beyond. They need Python with numpy, scipy, opencv-python-headless and scikit-image, a C compiler that answers to `cc`, and Blender for the light model. On Windows parts are made by threads, which is slower: Taper from her master takes many minutes there, so stand her finished model beside somebody new.

| What for | Command |
| --- | --- |
| All sides on one sheet, with measures. **Before anybody sees a figure** | `python views.py OUT.png HERO stand` |
| One view, large | `python show.py OUT.png HERO POSE above,front colour 30` |
| Some parts alone, quick | `python part_show.py OUT.png HERO POSE boot,sole,lace front,above 40` |
| Feelings of a face side by side | `python face_show.py OUT.png HERO rest,glad front,game 40` |
| The head alone, or `bare` | `python head_show.py OUT.png HERO POSE above,front,profile 60` |
| Somebody finished, out of the file of the game, in any moment of a movement. In seconds | `Finished('taper').at('walk', .3)` in `finished.py` |
| Who the woman could be who raised Taper, in black | `python her_outlines.py FOLDER` |
| Who Okka could be, in black: at the pot, at the fire, and looking along the path | `python okka_outlines.py FOLDER` |
| Clay with real light | `python statue.py`, then `clay.py` in Blender |
| The woman who raised Taper | `python her_show.py OUT.png shape beside`, `… face rest`, or `OUT.npz opens` for `clay.py` in Blender |
| Her model for the game | `python light.py her`, then `python her_pack.py`. Her movements before that: `python her_play.py OUT.png walks=0,.3 from=0,180` |
| Okka for the game | `python light.py okka`, then `python her_pack.py okka`. Her movements from the baked model: `python camp_play.py OUT.png okka stands=0 sits=.2 from=0,180`, `black=1` for her outline |
| Jelle or Tjark for the game | `python light.py jelle`, then `python her_pack.py jelle`. Or `tjark`. Whoever lives at the camp has the skeleton of `camp_bones.py`, and `camp_play.py` shows their movements |
| The light model with its pictures. Its groups stand in `HERO_light.py` | `python light.py HERO` |
| Movements as strips, with the most stretched edge. The poses stand in `HERO_moves.py` | `python strips.py OUT.png HERO walk,blow above` |
| The one file for the game | `python pack.py HERO` |
| What is wrong in any step of any movement | `python audit.py` and `python joints.py` |

**For everybody besides the hero** there is `engine/tools/models/living`. It needs only numpy, runs on Windows as well, and knows bodies with any number of legs.

| What for | Command |
| --- | --- |
| The clay of the whole cast, or of some, right into the game | `python clay.py mud sheep` |
| The pack: its body, all of its movements and what grows on it, and the bed that it leaves, right into the game. With a folder a sheet of its states, too. `few=3 meets=330` in `shot` lets three of them hunt by the rules while she strikes back | `python hollow.py FOLDER` |
| The chick that goes with Taper, right into the game. With a name a sheet of its states, too | `python chick.py OUT.png` |
| One of them from the game's camera, without the game: a column for each pose, a row for each way that it is turned, and `black` for the shape alone | `python look.py OUT.png wolf sleeps,lifts,crouches@1 0,60,180 5 black` |
| What got up out of the ground of the heath: six rough answers, each in seven states, in its material and in black. Then `RECLAIM_FILES=FOLDER/hollow shot …` shows it in the grass of the game in the place of the pack | `python risen.py FOLDER turf,hollow` |

`game/look/figures.cpp` says which movement goes with which thing that the rules have them do. A finished body takes the place of its clay in `game/models/living` by the same name, with the same names of movements. The test `look_bodies` says if one is missing.

How a hero is made: masses as distance functions that run into each other (`sculpt.py`), their surface as triangles, cloth as sheets and hard things as lathes, tubes and slabs (`cut.py`), folds, seams and fur laid onto the surface (`sewing.py`). Everything comes from scripts that anybody can run again.

## Limits

- Two bodies in one file: about 15,000 triangles, and a small one of about 2,300 for pictures of up to 540 rows. Where six stand together, each has the small one.
- At most 44 bones, and a corner hangs on three of them at most.
- Own characters only: no figure, costume, weapon, sign or pose of another game, film or book.

## Who has which place for their things

| Figure | Place |
| --- | --- |
| Taper, who grinds her own blades | The hat: its band is her wick, behind it her tapers. Her long knife hangs in a wooden sheath at her right hip, where a blow begins. The jar with the ashes hangs at her belt |

## What went wrong

These happened to Taper. Whoever makes the next one begins with them.

| What | The view that shows it | Mended by |
| --- | --- | --- |
| Lower face a wedge, "like a triangle", though right from the front | The game's camera | Slices of the lower face broader and further back, face tilted up |
| "Very static and cold" | The game's camera | Eyes turned outwards by 8 instead of 16 degrees, front of the face flatter, inner brows up, eyes a fifth larger, blood in the cheeks, a smile |
| "The smile looks too curvy, stretched" | Large, and at true size | Narrower and flat in the middle, corners up |
| Eyes, mouth and nose only drawn | Three quarters | Balls behind lids, lips and nose as form |
| Neck a tube, no shoulders, then the neck of a giraffe | Clay, front and side | One form for the neck of head and body, sloping muscle, collarbones. The head set down by .7 |
| Things at the belt like everybody else's | Black shape | One place for each character |
| A thing on a rod, dangling | Any | Gone. What she carries is a part of her |
| Glove a lump with a hole | Near | Three fingers, thumb across, a grip that fills it |
| Boots like cushions | Side, near | Sole with heel, welt, flat cap, narrow ankle with folds |
| One foot half a unit over the floor | Measured | Hips lower, stance narrower |
| A sleeping beast like a croissant, its feet in the hollow | The game's camera, in all six ways that it can lie | Spine and neck bent by 150 degrees together, feet under the chest, the tail round to the nose |
| About to leap, and it looked like one at rest | The black shapes of all states beside each other | Chest down, rump and tail up: a shape that nobody has who rests |
| "This seems like an AI-driven thing": a lantern as what somebody is, a belt full of things | Any | Gone, and the trade that they stood for as well |
| The pack like tapirs, then like seals | The game's camera, in black | No animal as a model any more: what has got up here, and hunts by scent? |
| "They do look like Playmobil figures" | The painted board of the story, large | No people out of balls and tubes any more. In the game they get a body like Taper's. In a concept picture they are small and made of a few strokes, and [in a storyboard](../../writing/references/storyboard.md#how-it-is-drawn) each one is drawn as a whole |
| Struck with the back of the blade | The game's camera, in a blow | The blade turned over |
