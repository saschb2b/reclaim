# Painting what could be

Written on 29 December 2026 for `concepts`. The question: how do people paint ideas for a game in the first ten minutes, what do those who choose look at, and how can a program put down strokes that look as if a hand had pulled them? Nothing here is kept up to date.

Whatever has a link is a finding, and somebody has opened that page. **Mine** marks what the agent that wrote this thinks.

**We do it as a painter does who always takes the largest brush that still fits, because equal strokes are what makes a program look like one. And differently in one thing: what we paint first stands there as a rough body, because our camera looks down at 56 degrees and nobody can guess what a tree looks like from there.**

| Who | What they do | Why | What goes wrong | What we take, and what not |
| --- | --- | --- | --- | --- |
| [The art department of ILM](https://www.creativebloq.com/art/digital-art/ilm-art-director-shares-his-concept-art-tips) | "You might have a page of 20 silhouettes", and that page goes to whoever decides | Many can be judged at one glance | "The majority of their work will never see the light of day" | One page, many, far apart, with numbers |
| [A guide to thumbnails](https://conceptartempire.com/intro-to-thumbnail-sketching/) | 3 to 10 minutes for each, in a few greys | Few greys leave the outline and nothing to hide behind | "Iterating on the same idea over and over" brings nothing | A picture takes minutes. Another idea each time, never another version |
| [Lucas Staniec](https://80.lv/articles/how-do-you-create-concept-art-for-video-games/), concept artist | First the composition and the light in only two values, colour comes later. Three shapes that he likes, and then a couple more | With two values "you have to make some decisions" | Most drawings that help are ugly, "but as long as they answer a specific question, it's okay" | Light and shade are two flat pieces before anything else. Each picture answers one question |
| [Diablo III](https://gamedeveloper.com/design/gdc-2012-diablo-iii-s-art-director-shows-off-design-process), seen from above like ours | Strong outlines and bold colour. 50 or 60 versions of most large enemies | One has to read them in a fight | Giants had no depth from up there, until they got more contrast. Early pictures were cluttered | Paint it from the game's camera as well, and strongly light against dark |
| [Harold Speed](https://gurneyjourney.blogspot.com/2016/05/harold-speed-talks-brushes.html), as James Gurney reads him | "Always work with the biggest brush that will do what you want." Then the next larger one | The shape is said in few strokes | | The program looks again and again for the largest stroke that fits into what is still bare |
| [Speed on edges](https://gurneyjourney.blogspot.com/2016/03/harold-speed-on-flat-and-gradated-tones.html), and [Zhaoming Wu](https://gurneyjourney.blogspot.com/2013/04/zhaoming-wu-demo.html) | Some edges are lost and found again | Lost edges are gracious, hard ones are forceful | All of them hard: cut out of paper | Our line goes out on the side of the light. A stroke runs a little over its edge, and dries out |
| [James Gurney](https://gurneyjourney.blogspot.com/2008/01/stroke-module.html) | Small strokes where one looks, broad ones everywhere else | Our eyes see like that | The same care everywhere takes the life out of it | The ground is a few broad pulls that run out into the paper |
| [Aaron Hertzmann](https://www.cs.princeton.edu/courses/archive/fall00/cs597b/papers/hertzmann98.pdf), a program that paints | Several brushes, the largest first, and long curved strokes | Strokes "of equal size and shape" look "mechanical in comparison to hand-made work" | It paints over a finished picture, so it is a filter | The order and the curved strokes. No picture below: our strokes follow the body itself, along a branch, round a belly, down a coat |
| [Tyler Hobbs](https://www.tylerxhobbs.com/words/a-guide-to-simulating-watercolor-paint-with-generative-art), thin colour by a program | Many pale layers whose edges differ, sharp in some places and soft in others | "The essence of it", not the physics | | A rim where it has dried, pools, and one side that bleeds |

## What it has made of our brush

*Mine.* A picture of 900 by 750 has 550 to 700 strokes and takes under ten seconds. Setting up the body takes a few minutes and is the real work. The tools are in `tools/paint/`:

| File | What it is |
| --- | --- |
| `brush.py` | Paper, a brush with bristles that runs dry, a wash, ink, chalk. One mark each |
| `shape.py` | Rough bodies out of balls, limbs, sheets and hairs, seen from any height, with one light |
| `hand.py` | Which strokes: `ink`, `gouache`, `chalk`, and grass and leaves in the wind |
| `trees.py`, `people.py` | Limbs that grow in the wind, and Taper as a rough shape for the size |
| `sheet.py` | The page for whoever chooses, with the letters of the game |
| `small_ones.py` | The first sheet: sixteen who could go with Taper. It takes numbers, to paint only some of them again |
| `what_grows.py` | The second sheet, on two pages: nine trees, and nine plants that close the ground. Each dry and after the water |
| `houses.py` | The third sheet: six houses, and six things that people have put between them |
| `gate.py` | The fourth sheet: eight ways in which the old gate at the spring could be shut, and how each opens |
| `evening.py` | One whole picture in coloured chalk: the six on their way to the last mud, seen from the notch in the south. The way, the heights and the place of the eye come from the plan of the land |
| `thirst.py` | How gate number 6 opens, in five moments, with its roots from the ground and its tree from far away. The wall is laid out of single stones, and the roots look for their way through its joints |
| `hunt.py` | How the three pairs hunt at night, in chalk, one strip for each |
| `boards/` | The storyboards, with pen and brush in greys. `figures.py` is the box that every board takes its people from, `land.py` has what stands around them, and `first_night.py` draws the 27 pictures of the first night |

None of them uses more than two processes, so that others can work on the same computer.

`python tools/paint/three_hands.py OUT.png` shows all three hands. It needs numpy, scipy, numba and Pillow.

**What went wrong on the way:** paper left bare for the light made a hat with spots, a toadstool. A foot full of small strokes made ruffles, so what is small gets one touch now. Strokes for the ground that followed the tree above it drew a halo. A rim drawn where a face meets its own head became a visor, and somebody sweet looked angry: a face gets no rim there, and no hair lies over an eye.

## What one wind does to a plant

For the second sheet. The question: which ways of giving in to the wind are there, and where does such a plant stay alive? Whatever has a link was opened. **Mine** is what I made of it.

| What happens | Where from | Mine |
| --- | --- | --- |
| Boughs on the wind side die or grow crooked, and the tree looks like a flag | [Krummholz](https://en.wikipedia.org/wiki/Krummholz) | 2 |
| Of a very old pine often only a narrow strip of living bark joins the root to a few boughs | [Pinus longaeva](https://en.wikipedia.org/wiki/Pinus_longaeva), [NOVA](https://www.pbs.org/wgbh/nova/methuselah/long2.html) | 2 and 5: the dead wood stays silver, and green comes only where the strip leads |
| Sand gathers round a shrub until only its tips look out. If the hill lifts it too far from the water, it dies | [Nabkha](https://en.wikipedia.org/wiki/Nabkha) | 7: water saves it, and the hill holds |
| A desert plant curls up into a ball. Its outer stems keep more than 99.7% of the sun from the inner ones, and it opens fast when it is wet | [Study of its stems](https://pmc.ncbi.nlm.nih.gov/articles/PMC4306918) | 13: the outside is a cage, the green is inside. 18 does the same on the ground |
| Heather stands in bands across the wind, and the bands wander | `ground.md` of `land` | 15: grey in front, alive behind |

**The rule of that page, mine:** first decide what is still alive, then draw what is dead round it. After the water only the first part changes, so the shape that the wind made stays.

**Not opened, only read about in a search:** the junipers that lie on the ground on El Hierro, and swollen roots with sleeping buds. 1 and 5 come from there.

## How people build where one wind never stops

For the third sheet. The question: what does a house look like where there is hardly any wood, and what did people do when the spring ran dry? Whatever has a link was opened. **Mine** is what I made of it, with the number on the sheet.

| Who | What they did | Why | Mine |
| --- | --- | --- | --- |
| Hebrides, [blackhouse](https://en.wikipedia.org/wiki/Blackhouse) and its [thatch](https://thatchinginfo.com/thatching-the-inner-outer-hebrides/) | Low roofs, "elaborately roped". Walls 1.2 to 1.9 m thick, of two skins with earth between them | The wind of the Atlantic, and short driftwood for the roof, which pushes the walls apart | 1 and 4: ropes with stones. Ours have a ridge, because only those who sleep in the land have a round back |
| The same, [Arnol](https://www.historicenvironment.scot/visit/all/blackhouse-arnol/history-and-stories/) | Animals and people under one roof | It was warmer, and fewer buildings were needed | 4: the sheep live at the end that the wind hits |
| Iceland, [turf houses](https://en.wikipedia.org/wiki/Icelandic_turf_house) | Turf on a frame of wood. The door is often the only wood outside | A hard climate, and little to build with | 3: small houses with one wall between two, and wood only round the doors |
| [Skara Brae](https://en.wikipedia.org/wiki/Skara_Brae) | Houses packed into old rubbish for warmth. One stands free, and has a porch and walls of over 2 m | Whoever stands alone pays for it | 5: a porch wall before the door |
| China, [sunken courts](https://en.wikipedia.org/wiki/Yaodong) | On flat land people dig a square pit, and rooms into its sides. A slope leads down | No hill to dig into | 2: a flat lid and a way down |
| Pantelleria, [dammuso](https://en.wikipedia.org/wiki/Dammuso) | The roof leads each drop of rain into a cistern below | No spring | 5: turned round. The whole roof falls to the middle, so one sees it from above |
| The same, [a wall for one tree](https://en.wikipedia.org/wiki/Giardini_panteschi) | A round tower without a roof, for a single citrus tree | It keeps the wind out and the damp in | 12: a wall that goes round itself. Our wind turns at night |
| Lanzarote, [vines in pits](https://www.fao.org/giahs/giahs-around-the-world/agricultural-systems-lanzarote-spain/en) | Half a ring of stones for each single vine | Strong wind | 7 |
| [Nets for fog](https://en.wikipedia.org/wiki/Fog_collection) | A net on a frame, a gutter below it | Water without a spring | 9: wool instead of a net |
| [Well with a beam](https://en.wikipedia.org/wiki/Shadoof) | A weight on the other end lifts the full pail | | 8: made longer each time the water fell |

**How games do it**

- **Foundation** ([its art director](https://gamedeveloper.com/art/deep-dive-the-art-of-i-foundation-i-)) looks for shape, outline, colour and light first, so that players "recognize them by their personality".
- **Skyrim** ([its designers](http://blog.joelburgess.com/2013/04/skyrims-modular-level-design-gdc-2013.html)) builds from kits, and says what goes wrong with that: players "are bound to notice the same rock or farmhouse or tapestry used again and again". They call it art fatigue.
- **Mine:** a kit makes houses alike because each house answers the same question. Here each one has a question of its own, so its outline comes out different. One roof seen from above has to be enough to tell which one it is.

**Not found:** where the door of a real house lies towards the wind, with a source that I could open. And no maker who says how a village is told apart from above.

## How people held water back by hand

For the fourth sheet, the old gate at the spring. The question: with stone, wood and rope only, how does one shut a spring, and how does it open again? Whatever has a link was opened. **Mine** is what I made of it, with the number on the sheet.

| What | How it works | Mine |
| --- | --- | --- |
| [Paddles and rymers](https://en.wikipedia.org/wiki/Flash_lock) on English rivers | Boards stand against upright timbers, and the water presses them on. One takes them out singly, "allowing a very fine adjustment" | 2: poles lean on a beam, and nothing ties them |
| [A needle sluice](https://en.wikipedia.org/wiki/Sluice) | Thin needles against a frame, held by the water alone | 2 |
| [A sluice below Jerusalem](https://armstronginstitute.org/744-king-hezekiahs-ingenious-sluice-gate), as its finders suppose | A wooden gate slides up between the walls on a rope of wool, pulled from a shaft above. It held the water about 1.5 m high | 4: a beam pulls the gate up. 8: a rope, and somebody pulls it |
| [Channels in New Mexico](https://en.wikipedia.org/wiki/Acequia) | Gates lead water from a common ditch to single fields, and one person says who has it on which day | 3: five mouths, one for each part of the land |
| [Channels in Oman](https://en.wikipedia.org/wiki/Aflaj_Irrigation_Systems_of_Oman) | Water from a spring runs by its own weight and is shared out among all | 3 |
| [Bridges of slabs](https://en.wikipedia.org/wiki/Clapper_bridge) | Flat stones of over 4 m on piers or on the banks | 1: the gate lies down and is one |
| [Holy wells of Sardinia](https://en.wikipedia.org/wiki/Nuragic_holy_well) | Steps lead down to the water, built with large stones | 7: turned round. The steps lead up, and the water comes down them |

**The rule of that page, mine:** the gate tells a mistake that nobody has noticed, not a riddle. So each has a line that says what nobody knows, and once one has seen it open, one wonders how one could miss it.

**From far away it is an outline and nothing else.** The six sleepers are round and low, so the gate is whatever is straight, tall or torn. That is why each one is painted small and in one tone as well.

**Mine, without a source:** 5, a gate that turns with the wind like a vane, and 6, a tree that holds a gate shut. **Not found:** how Romans shared water between pipes, because the page is gone.

**Not found:** a maker who says in their own words how they choose between twenty sketches. Not opened, because their pages refuse programs: Muddy Colors and Proko on thumbnails.

## How roots hold a wall

For the gate that has grown shut. The first picture had an octopus on a box. The question: what do real roots do on stone? Whatever has a link was opened.

| What happens | Where from | In the picture |
| --- | --- | --- |
| A temple "was built without mortar", and "trees took root in the loosened stones". Roots coil "more like reptiles than plants" | [Ta Prohm](https://en.wikipedia.org/wiki/Ta_Prohm) | Large stones without mortar. The thin roots go from joint to joint, a few thick ones straight over them |
| A strangler fig sends its roots down and wraps its host. When that has rotted, a tree with a hollow middle is left | [Strangler fig](https://en.wikipedia.org/wiki/Strangler_fig) | When they let go they keep their bend, and hang in front of the hole as a curtain that has been pulled aside |
| A birch on a rock reaches the ground "in rock cracks or down the sides" | [Yellow birches](https://www.mountaintimes.info/yellow-birches-grow-amazing-feet/) | They run on over the ground and part there |

**Not found:** a page that measures how such roots lie in the joints of a wall, or what is left when they go. That they lift the stones and hold them up at the same time I only read in a search. The rest is mine, and rough.

## Two who hunt are more than twice one

For the three pairs at night. The question: what does a pair do that one alone cannot, and how does somebody still get out? Whatever has a link was opened.

| Who | What they do | Why it works | What goes wrong | What we take |
| --- | --- | --- | --- | --- |
| [Wolves in a calculated model](https://phys.org/news/2011-10-wolf-strategy-simple.html) | Two rules are enough: go near until it is just still safe, then keep away from the others | They end up all round the prey without a leader and without a call. Sometimes one looks as if it lay in ambush | "Do not prove" that real wolves have no plan | The floor of the lake: each keeps 82 away from her and as far as it can from the other. So they always stand opposite each other, and nobody has to write that down |
| [Ornstein and Smough](https://en.wikipedia.org/wiki/Ornstein_and_Smough) in Dark Souls | One is thin and fast, the other slow and large. One hides from the large one behind a pillar and fights the fast one meanwhile | One can never look at both | To watch both alone is hard. If one dies the other gets stronger | Two different tasks, never two of the same. And the place always has something that parts them. We do not make the last one stronger |
| [The Hunters](https://www.halopedia.org/Mgalekgolo) in Halo | Two who are bound to each other, with a shield in front. If one falls, the other gets furious | One feels that they belong together | The page says little about how they work together | How the other one takes it is a question for `rules` and `figures`: ours could run to it |

**Mine, one sentence for each pair:** on the bridge one drives and one drops. On the sand one shows itself, so that she walks to the one that waits. On the lake the one she does not look at comes nearer.

**What holds for all three:** one sees one of them first and always early enough. The second has given itself away before it comes, by something that also belongs to the land: grit, a heap without a tail, a second track. And the way out is a law of the land and not a door: what has no legs gets up no stones, the wind carries her scent away, and soft mud carries only somebody light.

**What the rules can do today,** read in `wolves.cpp` and `pack.cpp` on 1 January 2027. ° marks what `hills`, who makes these rules, told us:

- **Sight at night:** 82 ahead, less if she is hidden, and 32 all around.
- **Going:** 60 a second to the mud and 80 on the hunt and home. After her 126, and only 34 once the trail is shorter than 56.
- **Leap:** it gets ready within 60 for 0.42 seconds and turns after her for the first 0.25 of them. Then it leaps straight ahead, 62 in 0.26, bites within 14, and pants for 0.7. Two at most attack at a time°, the others circle at 82.
- **Ears and nose:** a step carries 38 on plain ground, 60 in heather, straw and leaves, and 84 in water, and running doubles it°. Scent lives for 2.05 seconds in the wind and comes 410 to 690 far if nothing is in its way°, and twice as long in still air°. From the first scent to the howl she has at least 1.55. The howl carries 150, a blow 105°.
- **Pairs:** two share a way and can call each other°. They neither wait for each other nor attack together yet°.

**What the three strips would need,** and all of it is new:

- **The bridge:** a place where one can lie above and another walk below°. A leap of 62 clears no wider gap°.
- **The sand:** one that waits as a heap until the other has shown itself. Taper smells nothing, so whatever lies upwind of her has to be heard°.
- **The lake:** one that stops when it is looked at, and mud that holds the heavy ones back°.

**Not found:** how two wolves share the work, how often they succeed, and what the prey sees first. The page of the Yellowstone park and the study itself did not open.

## What makes a depth readable

For [the deep](../THE-DEEP.md). The question: by what does one see that a hole is deep, when one looks into it from above? Whatever has a link was opened.

| Where | What makes the depth readable there | In the thumbnails |
| --- | --- | --- |
| [Chand Baori](https://en.wikipedia.org/wiki/Chand_Baori), a stepwell | The same small step again and again, 3,500 on 13 floors | The same shore again and again, always narrower and paler. Real steps were too tidy and looked like a carpet |
| [Xiaozhai Tiankeng](https://en.wikipedia.org/wiki/Xiaozhai_Tiankeng), a fallen cave roof, over 500 m deep | Two bowls inside each other with "a sloping ledge" between them. The eye gets a stop halfway | Each old shore is such a ledge |
| [Sarisariñama](https://en.wikipedia.org/wiki/Sarisari%C3%B1ama), a hole with a forest at its bottom | Something whose size one knows stands above and below | Trees and boats, the same above and far down |
| [Cave of Swallows](https://en.wikipedia.org/wiki/Cave_of_Swallows), 333 m of free fall | The birds rise "in concentric circles" and take time for it | The flock of shells comes up in a turn and not straight |
| [Far air](https://en.wikipedia.org/wiki/Aerial_perspective) | What is far loses contrast and goes towards the colour of the air | Pale at the bottom and never black |
| [How we see depth](https://en.wikipedia.org/wiki/Depth_perception) | Covering only says what is in front. Known size and a pattern that gets finer say how far | A bare hole stayed flat in our first try. With trees in it, it was deep at once |

**From the game's own eye**, 56 degrees down and 460 away, as in the thumbnails 1, 2, 7, 8, 13, 16 and 18: what lies 430 below her is about half as large there, **calculated** with that eye. The wall on our side always hides itself, so a hole that opens behind her shows little of its wall. It is deepest where the ground ends **below** her in the picture and the land goes on far under it. So the ways belong to the far side of the hole, with the open edge towards us.

**Not found:** a page on how other games show a great depth to a camera from above, and how long the sun stays on the floor of such a hole.

## What holds each shore up

The owner wants each layer of the deep to be built in its own way, so that one would tell them apart without their colours. So two cuts through the land were drawn, and each shore has to answer three questions. Within one cut no answer comes twice.

**The lead has chosen A, with the white basins of B on its second shore.** In B the land above would hide the view from Gran's bench. The owner may still change this. [The collection](../CONCEPTS.md) has the cut and the second shore.

| | Built of | Held by | The way through |
| --- | --- | --- | --- |
| 1, the harbour | wood: stages, low houses, boats | beams in the old sea wall, so from the side | ladders by day, and at night the boats that rise |
| 2, the drip | nets with moss on them, and below them basins of lime | the nets hang from the rock, and the basins stand on each other | from net to net, and down from rim to rim |
| 3, the pillars | single stones, as high as hills | their own foot far below, so from below | plants lie down across the gaps as long as the sun is on them |

On the second shore the nets catch the mist. Drops fall from them into the basins, and each basin runs over into the next. Each basin is a thing of its own: a young one is thin and white, an old one is thick and grown over.

The two cuts as they were drawn first:

| | Built of | Held by | The way through |
| --- | --- | --- | --- |
| **A, open to the sky** | | | |
| 1, the harbour | wood: stages, low houses, boats | beams in the old sea wall, so from the side | ladders by day, and at night the boats that rise |
| 2, the hanging meadows | moss that has grown through old nets | ropes from the rock, so from above | from net to net, and each one sinks under a step |
| 3, the pillars | single stones, as high as hills | their own foot far below, so from below | plants lie down across the gaps as long as the sun is on them |
| **B, under the land** | | | |
| 1, the boats that got stuck | all the boats of the lake, taken down by the last water | each other, jammed between two walls | over, under and through them. At night they lift a little and other gaps open |
| 2, the roots | the roots of the bushes on the heath | the ground above, out of which they grow | along them and around them, and over nets that catch the drops |
| 3, the white basins | lime that the water has left | each basin by the rim of the one below it | down from rim to rim with the sun |

**What makes it large** in these pictures: Taper, houses and trees are crumbs, cloud lies below the edge, each wall behind the next is paler, and under the first ground one sees a second one.

## What was there and is not wanted

One line each, so that nobody paints it twice. What was chosen stands in [the collection](../CONCEPTS.md). The lead's reason for the plants and the houses: they could stand in any land.

**Plants**, on the sheets with [trees](https://raw.githubusercontent.com/saschb2b/reclaim/0b0eba0c9f7e3b84c616b7b8acb5e61c3263b1d1/prs/concepts/first-sheets/grows-trees.jpg) and with [what grows low](https://raw.githubusercontent.com/saschb2b/reclaim/0b0eba0c9f7e3b84c616b7b8acb5e61c3263b1d1/prs/concepts/first-sheets/grows-ground.jpg):

- 1, Lies down: a tree that fell over and grew on along the ground.
- 2, Flag: a tree with boughs on one side only. From above one cannot count such trees.
- 3, Ramp: a thicket that the wind has cut off like a roof.
- 5, Only the root: a dead trunk with young rods round its foot.
- 6, Ring: a shrub whose middle has died.
- 7, Up to its neck: a shrub in a hill of sand. That is a round back with green on it, and only the sleepers have one.
- 8, Went on: a fallen tree whose boughs became a row of trees. From above one cannot count them.
- 10, Shoulder: a shrub, bare towards the wind and thick behind.
- 11, Candle: one tall dry stalk with cups that rattle.
- 12, Over the stone: a mat that climbs a stone from behind.
- 15, Heather in waves: rows that die in front and grow on behind.
- 16, Cushions: hard round cushions with tails of sand.
- 17, Thatch: old grass combed flat, with green below it.

**Houses and things**, on the sheets with [houses](https://raw.githubusercontent.com/saschb2b/reclaim/aa8856fb9fb7de670e54a2c29b86b32d7fc068c5/prs/concepts/houses/houses-houses.jpg) and with [what stands between them](https://raw.githubusercontent.com/saschb2b/reclaim/aa8856fb9fb7de670e54a2c29b86b32d7fc068c5/prs/concepts/houses/houses-between.jpg):

- 3, Hand in hand: three houses wall to wall, the smallest towards the wind.
- 4, The sheep first: a bent house with the sheep at the end that has the wind.
- 7, Scales: a small wall for each single plant.
- 8, Always longer: a well whose beam and rope were made longer again and again.
- 10, Let it in: a rack without walls, for hay and peat, later for fish.

**Gates**, on [their sheet](https://raw.githubusercontent.com/saschb2b/reclaim/0003e42c9b0795d73060a6374dc460955475226a/prs/concepts/gate/gate.jpg):

- 1, It lies down: a slab between two stones that becomes a bridge.
- 2, One by one: fifteen poles that lean on a beam.
- 3, Hand: five mouths, each with a stone in it.
- 4, A stone each: a beam under a pile that everybody added to. Without the gate it may come back as a pile for luck beside a road.
- 7, Up to it: a wide stair with a lid, and the water comes down it.
- 8, The small part: a huge leaning stone with a small plug.

**The deep**, on [the sheet with twenty rough ideas](https://raw.githubusercontent.com/saschb2b/reclaim/d6642fe8db177254d25e376f4f56f311b5ada5a5/prs/concepts/the-deep/deep-sheet.jpg):

- 4, Full of morning: mist fills the hole, and five tops look out.
- 5, The river that never lands: a river falls over the edge and becomes mist.
- 8, The skins of the mud: dry pieces of mud go to the water and drink.
- 9, What the breath rolls up: balls of rope and roots along the fence.
- 10, Shores on roots: pieces of the shore with reeds walk past.

Nobody has decided yet about 6, the old lake for one night, and 7, the river goes home. 3, The shade goes down, is kept for the moment when the gate opens.

**The small ones**, on [their sheet](https://raw.githubusercontent.com/saschb2b/reclaim/0b0eba0c9f7e3b84c616b7b8acb5e61c3263b1d1/prs/concepts/first-sheets/small.jpg): three of the sixteen are still in the race, 6, 7 and 12.
