# What others found out about light on a land seen from above

Written on 29 December 2026 by `light`. The question: how does a land that one sees from above get depth, so that the eye knows where to go, and one still reads the fight? Nothing here is kept up to date.

Whatever has a link is a finding from a page that was opened. **Measured** is what a program of mine read in pictures or in our own code. **Mine** is what I think myself.

## How others do it

| Who | What they did | Why | What went wrong | What we take | What does not fit us |
| --- | --- | --- | --- | --- | --- |
| Path of Exile 2 | **Measured** in three pictures of play: two to four fifths of the ground is less than half as light as its bright part, and the light lies on the open ground in the middle | I found no maker who says why | Players ask for [brighter maps](https://pathofexile.com/forum/view-thread/3727360), because it gets tiring in the long run. More of them complain about [things they could not see](https://www.pathofexile.com/forum/view-thread/3664967): effects behind walls, clutter | Shade in large, quiet pieces, and light where one walks | Shade that is nearly black, for hours |
| [Diablo IV](https://news.blizzard.com/en-us/article/23788294/diablo-iv-quarterly-updatemarch-2022), its lighting director | Fog, soft shadows and light that comes back make it soft. In the dark "we focus a lot on silhouetting the player space" | It "helps navigation and visibility". They look at old masters, who used detail and light sparingly | The first pictures were ["so dark you'll need to squint"](https://www.techradar.com/au/news/diablo-4-looks-gritty-and-dark-so-dark-youll-need-to-squint-to-see-anything) | The ground where one fights is the light shape, and the rest frames it | Gothic gloom. Our heath is dry and wide |
| The same game, [its programmers](https://news.blizzard.com/en-us/article/23964183/iv) | Shadows of what stands still are kept, and only who moves is laid over them. The dust in the air is lit as well | "As many as we could coax out of the hardware", at a high rate. The air was "one of the unplanned surprises" | | Our engine keeps them, too. The air is worth more than one thinks | |
| [Kena](https://80.lv/articles/visual-identity-development-of-kena-bridge-of-spirits) | "Crafted lighting", which changes in caves and houses where nobody sees it change | Light shapes what one feels at each step of the story | It needs a way that goes one way | A place is lit on purpose, and not only by the clock | We have no caves to hide a change in. Our light has to be right from every side and at every hour |
| [Ghost of Tsushima](https://advances.realtimerendering.com/s2021/jpatry_advances2021/index.html) and [Yōtei](https://blog.playstation.com/?p=411201) | A real sky, and artists may push it. The contrast of large shapes is lowered and that of small ones kept. In the second game artists place spots "so that they are more frequently lit by a hole in the clouds" | "Dramatic lighting, wind, clouds, haze, and fog", as in old films | Where the ground was painted too dark the camera made all of it brighter, and that made them paint darker again | **Clouds that open where something is worth looking at.** One sees weather and not a lamp | Their sun is low before a wide horizon. We never see one |
| [Tunic](https://www.gamedeveloper.com/business/how-tunic-weaves-wondrous-unknowable-worlds-inspired-by-inscrutable-nes-manuals), seen from above | Light that comes back from things, richer colour in the shade, a soft glow over the picture | It looks "simultaneously dreamy and more physically real". The whole game began with it | | Shade has more colour than light, not less | Their ground is one plain colour. Ours has much on it |
| [League of Legends](https://www.pcgamesn.com/how-riots-summoners-rift-update-is-improving-clarity-in-league-of-legends), seen from above | Simpler shapes and fewer steps of light on the ground | The map has "to sit behind and frame" who fights | | What fights has more contrast than any shadow on the ground | A ground with so little on it. Ours shall be rich |
| V Rising, seen from above | [Shade is a rule](https://blog.stunlock.com/v-rising-dev-update-4-v-rising-engine-and-cutting-edge-technology/): the sun burns, and one runs from shadow to shadow. In some fights they later made [the clouds denser](https://blog.stunlock.com/v-rising-1-1-patch-notes/) | Vampires | ["You never overcome it"](https://www.thegamer.com/v-risings-sunlight-mechanic/), and the hour hardly changes the shadows. One can take it for [tedious](https://pcgamer.com/v-rising-doesnt-make-me-feel-much-like-a-vampire) | If shade is ever a rule, it has to give something and not only take | Sun as a punishment |
| [Sable](https://www.gamedeveloper.com/marketing/how-shedworks-refined-the-art-of-sable-in-pursuit-of-readability) | Gave the moon a shadow, too. Haze far away, another one for each land | Shadows show where one stands, and haze "had the biggest impact overall" | Without them one could not read depth | At night everybody has a shadow | A camera behind the hero |
| A real sky with small clouds, [measured on the ground](https://acp.copernicus.org/articles/24/11391/2024/acp-24-11391-2024.html) | Light comes in two steps and hardly between them: about 1000 W/m² in the sun and 500 in the shade of a cloud. Close beside a shadow it is lighter than under a clear sky | Clouds throw light aside | | **Two steps and not a slow wave, and the rim is the lightest place** | Half is too little to be seen in a picture. All games above take more |

Constable painted a heath with few trees again and again. For that he first made [more than fifty studies of its sky alone](https://www.ngv.vic.gov.au/explore/collection/work/3862/). A heath gets its shade from there.

**One can check it without an opinion.** [Take the colour out](https://www.gamedeveloper.com/design/how-to-reduce-visual-confusion-in-your-game): "Removing the color reveals the values." I made each picture 64 x 36 and grey, and counted how much of it is less than half as light as its bright part:

| | Less than half as light | From dark to light, of 100 |
| --- | --- | --- |
| Three pictures of Path of Exile 2 | 0.40, 0.77, 0.52 | 44, 35, 57 |
| Two of Kena | 0.49, 0.51 | 41, 49 |
| Three of Horizon while one plays | 0.36, 0.49, 0.34 | 40, 47, 37 |
| **Ours, dry** | **0.07** | 34 |
| **Ours, with water** | **0.15** | 36 |

## What sleeps in our engine

It knows all of this. But much of it was made for walls or for one stormy night in a forest, and asks for these before it does anything. The costs are what I expect from reading the code. They get measured when it is awake.

| What | Why it sleeps in an open land | To wake it | Cost |
| --- | --- | --- | --- |
| Shadows of clouds (`Clouds`, `let_through`) | Awake, but they take only 0.24 of the sun, in one slow wave of 720 pixels. A picture shows 398, so one sees no edge | Deeper, with an edge, more of them, and an opening where the ground is open | None: every pixel reads them already |
| How dark shade is (`kShade`) | One number for all of Beyond: ground in the shade keeps 0.54 of its light, so that one reads pots | A setting for an open land, about 0.3. Figures keep more | None |
| Thin shadows of boughs (`RoomShadeBuilder::sweep`) | A ray remembers one dark stretch. All that is free between two boughs is filled | Leave free what is between them | A little while the light turns, none in the picture |
| Boughs of trees outside of the picture (`boughs`) | Only drawn in the storm of the forest. Ours is 0 | Draw them on a dry day, too, bare ones, and only near trees that are there | One small mesh. In the best two qualities more, if they lie on plants as well |
| Mist on the ground (`ground_fog`) | Asks for that storm. **`game/look/sky.cpp` has asked for morning mist since the first day, and it never came** | Let it lie where the ground is low, in the first light and over water | The dearest one here. Not in the two lighter qualities |
| Beams (`beams`) | Awake at 0.08, as stripes that know nothing of the clouds | They begin at a gap in the clouds, or they stay off | Little |
| Light that comes back from the ground (`returned_light`) | Between walls only. Outside there is one colour for all of it (`Mood::ground`) | Leave it. A hedge or a wall in the open gets it from that colour | None |
| Something large that passes (`passing_shade`) | Awake, and nobody uses it | A bird of prey over the heath. A joy for later, not a part of the light | One soft shape |
| Air between near and far (`haze`, `low_air`) | Haze lies only in the far third of the picture, at 0.09. `low_air` needs heights | More of it, in the colour of the hour, and in the light only | None. The lens draws it already |

## What we do

**Mine: the heath is lit by its sky, because it has few trees.** We do it as Yōtei does, with clouds that open over open ground, because a player believes weather and would not believe a lamp. We differ in one thing: ours come with the wind that is the law of the land. So whoever watches the shade knows the wind.

1. **Clouds in two steps.** Large pieces of shade with an edge, a third of the picture, and a lighter rim. They go with the wind, slowly.
2. **What stands throws what it is,** boughs as boughs, and it is dark enough to be a shape.
3. **Each hour has its own order and not only its own tint.** Noon: short, hard shadows below everything, and clouds do the work. Late afternoon: shadows three times as long, side by side, and a cool channel. Dusk: no sun, a light sky, dark things before pale ground. Night: a pool of moonlight in the dark.
4. **Who lives here is never as dark as the ground on which they stand.**

What I expect of a dry noon: 0.30 of the picture less than half as light, instead of 0.07, and Taper still the first thing at 640x480. What I am afraid of: a cloud that lies on her for a whole fight, and edges that crawl while she stands still.

**A proposal for the rules, not ours to decide:** an eye that stands in the sun sees less into the shade. A cloud that comes with the wind would then be an ally that one waits for. It would give something and take nothing, unlike the sun of V Rising.

## Who stands in it

Written on 2 January 2027. The question: how is somebody seen from above lit so that one believes that she stands there, and still finds her at once?

| Who | What they did | What went wrong | What we take |
| --- | --- | --- | --- |
| [No Rest for the Wicked](https://80.lv/articles/interview-inside-the-tech-and-artistic-inspirations-of-no-rest-for-the-wicked-from-moon-studios) | "Pronounced rim lighting", used "quite extensively", after the cutscenes of Vagrant Story. Large hands, "so movements would read clearly from a distance" | Players could not see in the dark. A mend shortly after the start [improved the rim light in the shade](https://gamingbolt.com/?p=585764) "to improve game readability in dark areas". In 2026 one still writes that it is [too dark away from any light](https://forum.norestforthewicked.com/t/should-the-game-be-this-dark/21885) | In the shade and at night a figure needs light of its own |
| Diablo IV | A light only for figures: a rim around them, and a pool around the hero | One player found them ["much too bright"](https://us.forums.blizzard.com/en/d3/t/an-element-of-the-d4-lighting-doesnt-look-right-and-a-menu-option-request/6270) and the rim "really artificial", and asked for a switch | No rim. The same light lies wide and soft on one side |
| The same game, [its programmers](https://news.blizzard.com/en-us/article/23964183/iv) | Light goes a little way through skin | Without that "a face would look like plastic" | What lies in a fold is darker and keeps its colour |
| Path of Exile 2 | | The land [covers the figures](https://www.pathofexile.com/forum/view-thread/3598854) | Light does not help behind a wall |

**Measured** in six figures of three pictures of No Rest for the Wicked, a few spots each, as L* from 0 to 100: the bright side is about 12 lighter than the ground beside it, the dark side about 13 darker. Most of them also have a colour that the ground has not.

**Measured** in our own picture as one plays it (the lightest third of Taper, and the ground beside her): noon 70 and 56, moon 59 and 34, fire 60 and 64. Her side away from the sun has 37. At the fire she is found by her colours and by the blue on her other side.

**What went wrong with us.** The sun stands so high that everything one sees of a figure has the same light: for her it stands lower. The curve that keeps bright things from burning out presses both sides together: the sides come after it. And the mean of some far points around each point put small copies of every edge onto her skin.

**Not found:** a maker who says how much lighter a figure has to be than its ground, or anything about how Kena is lit.

## An evening

**Measured** on 2 January 2027 in [a photo of a path over a heath in the last sun](https://www.geograph.org.uk/photo/8360821), as L* from 0 to 100: the path has 48 in the sun and 33 to 40 in the shade, and its shade is a grey blue. Grass has 57 in the sun and 21 in the shade. So the sun makes things golden, and nothing becomes orange.

| Ours at the camp, in the sun and in the shade of a house | An hour before sunset | At sunset | At dusk |
| --- | --- | --- | --- |
| Before | 58 and 17 | 58 and 25 | 53 and 35 |
| Now | 66 and 38 | 55 and 37 | 51 and 34 |

**What went wrong with us.** The engine has an orange evening for walls and water, and brown ground under it loses every other colour. Green was the least of the three between sunset and night, so that everything was violet for a while. And the fire went on at its full strength in one moment.

## Not found

- A maker of Path of Exile 2 on why its light lies as it does. Their talk on how it is drawn is only a film.
- Anything by Guerrilla on how they keep a machine readable in the shade.
- Pages on Constable's heath by the museums in Cambridge, Washington and New York. They did not open.
- A number by anybody for how dark shade may be before one loses an enemy. We have to measure our own.
