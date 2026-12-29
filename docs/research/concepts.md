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

**The rule of the page, mine:** first decide what is still alive, then draw what is dead round it. After the water only the first part changes, so the shape that the wind made stays.

**Not opened, only read about in a search:** the junipers that lie on the ground on El Hierro, and swollen roots with sleeping buds. 1 and 5 come from there.

**Not found:** a maker who says in their own words how they choose between twenty sketches. Not opened, because their pages refuse programs: Muddy Colors and Proko on thumbnails.
