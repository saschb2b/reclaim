# The pages and the map

Written on 29 December 2026. The question: how does one show somebody the land and a few words, so that they look at the land and not at the page? The first half is what we do, the second is [what others did](#what-others-did).

The owner wants them clean, "clean overall in the gaming sense", with Horizon Forbidden West as the measure. Three maps made of stuff (sewn cloth, soot on glass, clay) came first and were refused: stitches and fabric are extra fluff. What we take from Horizon is the way and not a letter, a sign or a picture.

## The rules

- On a page there is the land, words, signs and buttons, and nothing else. No box, no frame, no title that says what everybody knows.
- One colour besides white: `#ffbf68`. It is the chosen word with its line, and Taper on the map.
- The pause is the game. Its picture stays sharp, and dark comes in only from the side of the words.
- The map never says where to go, what is missing or how much of it.

## The map

It is the land from straight above, drawn by the engine with the same models as the game (`game/look/land_above.cpp`, `land_map.cpp`). So whatever the land gets, the map has too: the lake is there when the water is.

- **Light:** by day that of now, without rain, for the shadows are those of now. The engine makes them long before one sees them. Early, late and at night it is the light of the afternoon, so one can always read it.
- **Colour:** darker and paler than the game. Green gives up most, bright things give way to the signs, the way is the palest line there is, and water keeps its colour.
- **Trees:** grown once more for an eye straight above, because those of the game are made for an eye in the south. A living one is a crown and its shadow. A dead one is some thin boughs around one place. Water mirrors nothing there.
- **Where nobody has been:** black, with one rough edge.
- **Cost:** 30 tiles for the whole heath, on one sheet. They are made once while the land loads, in 0.2 seconds on a large graphics card. So the page opens in 0.01. The tiles of now follow while one looks, two in a picture. Only after the water has come or gone all of them are made before the page opens, in 0.1. The lighter qualities still show the trees of the game. After that a picture of the map is a single quad. A larger land needs a coarse sheet for all of it and fine tiles for the part that one sees.
- **On it one can** move with the stick or WASD and go nearer with the shoulder buttons or Q and R. It opens with Taper in the middle. The view or select button, or M, opens it and closes it, and B or Esc closes it as well. It comes to rest on a place by itself when one lets go beside it.
- **Signs:** 12.5 high, at least 22 pixels, and only where she has been. The name stands beside a sign only when that lies in the middle of the page.

## Options and controls

- **Ground:** nearly black, the same on both, and nothing on it but rows hardly lighter than it.
- **Options:** one list, no tabs. The chosen row says on the right what it does, in one sentence. The signs of the buttons show themselves there.
- **Controls:** the controller that one holds, large, as fine lines. There are twelve, true in their outlines and in the place of every button, and without the signs of their makers. They are our own, from Beyond. Each of the six deeds has its name, and so have the stick that walks, the map and the pause. Nothing else: a button without a deed is faint. The line of each name ends at its button and crosses no other. What one presses turns to gold. Somebody with keys sees the keyboard and where the keys lie on it. All of it comes from the one table of the buttons, `game/play/buttons.h`.

## The numbers

For a page of 400 x 300, as in `game/play/page_parts.h`. `tools/pages/clean.py` draws from them.

| What | How much |
| --- | --- |
| Left and right edge of every page | 27 from the edge of the screen |
| Middle of the buttons | 17 from the lower edge. Back on the left, the rest on the right |
| A word: the height of its H, and from line to line | 8.4 and 17.5 |
| Last word of a list | 43 from the lower edge |
| The same H in a sentence and beside a button | 7.9. At 640 x 480 its x is 9 pixels high or more |
| Contrast to the lightest part right around it | 4.5 for words, 3 for signs. `clean.py` measures it and says the least |
| Line below the chosen word | 7.6 under its middle, 118 long, 0.42 thick, fades from 45% on |
| Dark from the left | 86% at the edge, none at 52% of the width, or at 66% on a narrow screen |
| From a button to its word, and to the next button | 3.6 and 15. Measure from the edge, so that wide signs fit, as those of the Steam Deck and the space key |

## Letters to choose from

All are under the SIL Open Font License and have every letter that `tools/letters.py` packs, but for `ŉ` and `ſ`, which nobody writes any more.

| Headings | Sentences | How it feels |
| --- | --- | --- |
| Voltaire | Cabin Condensed | Tall, narrow and calm. Thin at 640 x 480 |
| Grenze | Fira Sans Condensed | Cut with a broad pen, old and warm. The clearest at 640 x 480 |
| Alegreya Sans SC | Alegreya Sans | Written, light and wide |

## What others did

Whatever has a link is a finding. ° marks a page that only a helper has read. **Measured** is what I have measured in a picture of that game. **Mine** marks what I think myself.

**We do the map as Horizon does it,** the land itself, dark, with flat signs, because one knows a place again that one has walked through. We differ in what stands on it: only what Taper has seen, and no line and no list, because two of the others marked places that one had not seen, and both took that back. **We do the pause as Abzû and Horizon do it,** sharp, with words and nothing round them, because the game is what one comes back to. We differ from Abzû in the size of the letters.

### The map

| Who | What they did | Why | What went wrong | What we take | What does not fit us |
| --- | --- | --- | --- | --- | --- |
| [Horizon Forbidden West](https://gameinformer.com/2022/05/05/new-horizon-forbidden-west-patch-tackles-progression-blocks-visual-shimmering-and-more)° | The land from above, dark, with pale ways, flat signs, black where nobody has been | Not found in their own words | In May 2022 they mended "multiple seams on the World Map", and signs that stayed on it after one had taken what they stood for | The look. A sign goes in the same moment as what it stands for. Our tiles are cut out of one land, so there is no seam to mend | A list with 14 kinds of signs, and an orange line to the goal |
| [Pillars of Eternity](https://gameranx.com/updates/id/27489/article/pillars-of-eternity-patch-1-03-includes-new-features-tons-of-bug-fixes/)°, like us seen from above | The painted place itself as the map, darker where one is not | Not said | In April 2015 they "reduced the intensity of the explored fog of war on the area map", and its shadows had made it "darker than it should be" | Darker than the game, but never twice. The shadows are in it already, so nothing else is laid over it | |
| [The Witcher 3](https://nintendolife.com/news/2022/07/witcher-3-dev-admits-he-overcrowded-one-map-with-too-many-points-of-interest)°, one of its designers | Question marks for chests in the sea | "There was not a lot of time". They were meant to be found by the gulls above them: "it wasn't planned to actually have an icon on the map" | He calls it a mistake. In December 2022 [a new filter](https://www.videogameschronicle.com/news/the-witcher-3-next-gen-update-full-patch-notes/)° hides them "in order to reduce icon clutter" | No sign for what she has not seen. The land has to say it: our gulls are the wind and what grows | |
| [Breath of the Wild](https://stamen.com/cartographers-play-video-games-a-review-of-the-map-in-the-legend-of-zelda-breath-of-the-wild/)°, looked at by two makers of maps | Lines of height, light brown on top and dark below. Names of small places "don't render until you zoom in" | "To prevent information overload" | They found only trifles, such as a tree that stays on the map after one has felled it | Names and small signs come with nearness. Ours cannot show a felled tree, because it is the land of now | Lines of height: our heath is nearly flat. Its 100 stamps, for now |
| [Elden Ring](https://stamen.com/cartographers-play-video-games-a-review-of-the-map-in-elden-ring/)°, the same two houses of maps | Drawn by hand, with hints and few signs | | Lights that point the way "don't get removed", and later "it's not clear what the isolines represent" | What looks like a height has to be one. Ours is, for the sun draws it | A drawn map |
| [No Rest for the Wicked](https://forum.norestforthewicked.com/t/poor-map-readability/8793)°, a player | A flat map for towns with many floors | | One cannot tell high from low there. Another player likes that | One floor at a time, if a land of ours ever gets a second one | Our heath has one floor |
| **The thing itself:** [Eduard Imhof's maps of mountains](https://www.nationalgeographic.com/culture/article/mountain-elevation-maps-illustration)° | Light from the northwest. The highest has "the highest contrast", the lowest the least | From elsewhere we are "easily fooled into confusing ridges and valleys". In a study with 27 people light a little more from the north was best, at 337 degrees | In Switzerland the sun never stands there | Our afternoon light comes from the upper left, so it stays there on the map at every hour of the game | |

### More map than land

The question: where did people look more at the map than at the land, and what did the makers do?

| Who | What they saw | What they did | What we take |
| --- | --- | --- | --- |
| [Nintendo, with Breath of the Wild](https://gmtk.substack.com/p/how-nintendo-solved-zeldas-open-world)°, told by somebody who writes about a talk of theirs | About 80 of 100 who tried it went from tower to tower along the line, the others got lost. It "worked too well", and felt like one long corridor | Took the line away, and let hills hide things and high places call | No line and no goal, also not as a help. What calls has to stand in the land |
| [A designer at Ubisoft](https://gamedeveloper.com/design/my-personal-crusade-against-mini-maps-and-other-corner-based-hud-elements-in-immersive-games-)° | One film of where somebody looks: the eye goes to the small map in the corner "all the time back and forth" | Asks for the important things near the middle. "It's not a silver bullet" | No map in a corner, ever. Ours is a page that one opens and closes |
| [Far Cry 5 and Assassin's Creed Origins](https://www.pcgamer.com/far-cry-5-and-assassins-creed-origins-are-both-dumping-the-mini-map)° | | Dropped the small map. A writer who played both looked more at the land. The signs came back in the air instead | Nothing of the map floats in the game |
| [Outer Wilds](https://www.mobiusdigitalgames.com/blog/from-design-to-art-with-love)°, one of its designers | People must not "feel like they need to check every corner" | No marks at all. For each important thing they write down from where one has to see it | `maps` could do the same: each place worth a sign is seen from the way before it is on the map |

*Mine:* the map answers "where was that?" and never "where to?". I expect that somebody on the heath has it open for less than a tenth of the time. If it is more, the land says too little, and the map must not say more.

### The pause

| Who | What they did | What one can measure | What we take | What does not fit us |
| --- | --- | --- | --- | --- |
| [Abzû](https://interfaceingame.com/games/abzu/) | Five lines low on the left over the running sea, sharp, no box and no title | **Measured:** the contrast is 11.8, because the sea is dark. The letters are about 15 pixels high at 1080p | Sharp, low, left, nothing around the words | Letters that small. And our heath is two to three times as bright as that sea, so we need the dark from the side |
| Horizon Forbidden West, the picture that the owner gave | Seven words at the lower left, one of them in colour with a thin line, a dark side | **Measured:** contrast 17.5 where the words are | All of the way | |
| [The Last of Us Part II](https://interfaceingame.com/games/the-last-of-us-part-ii/) | The game sharp behind the words, but nearly black | **Measured:** the whole picture has a brightness of 0.007, and the words that are not chosen a contrast of 3.6 | One size, one edge | One loses the place. And what is not chosen is too grey: ours stay white |
| [Hellblade](https://interfaceingame.com/games/hellblade-senuas-sacrifice/) | The game blurred, a dark box, all controls beside it | **Measured:** contrast 17.7, in white bars and boxes | | The way we come from |
| [God of War Ragnarök](https://80.lv/articles/a-deep-dive-into-god-of-war-ragnar-k-s-user-interface)°, a designer of its pages | "Redesigned to be consistent across every aspect" | The letters of the game before were "unreadable while sitting on a couch". Now they can be made larger | The same edges on all pages, and a size that one can choose | |
| **The thing itself:** [words over photographs](https://www.nngroup.com/articles/text-over-images/)° | Dark that comes in from an edge, or blur, or a box | A box that is black to 30% was "still too low" over light pictures. Judge by the "worst-case" picture | Dark from the edge does it alone. We measure over the light dry land and not over a dark wood | |

### How large, how clear, and what a page must do

| Who asks | For what | Ours |
| --- | --- | --- |
| [Valve, for the Steam Deck](https://partner.steamgames.com/doc/steamdeck/compat)° | No letter lower than 9 pixels at 1280 x 800, better 12, read from 30 cm | A screen of 640 x 480 with 3.5 inches has about as many pixels to an inch (*mine:* 229 and 216), so the same numbers hold. The first try had 7.6. Now 9 to 10 |
| [Microsoft, for handhelds](https://learn.microsoft.com/en-us/gaming/gdk/docs/gdk-dev/pc-dev/handheld/handheld-guidelines-and-testcases)° | 14 at 1080p, better 18, from 30 cm | 21 |
| [Microsoft, for a television](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)° | 26 at 1080p from the lowest to the highest point of the letters. [Others say 28](https://gameaccessibilityguidelines.com/?p=3285)° or [32](https://igda-gasig.org/?p=1387)° | The H alone has 28, the whole letters 40 |
| [Microsoft, contrast](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)° | 4.5 to 1 against the lightest part behind the word, 3 for large ones | On the pause 8.4 at the least. Signs on the dry land 3.5, and 3.3 before the ground got darker |
| [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/full-list/)°, the first level | All settings are remembered. Pages work with what one plays with. The game begins without many pages. Buttons can be changed. Effects and music have their own volume. Nothing is said by colour alone | We take all of it. The chosen word has its line, and Taper her shape, so neither is colour alone |
| The same, the second and third level | Reminders of the controls, contrast and letters that one can change, no movement behind the page | Controls are one press away from the pause. The game stands still behind it. *Mine:* one option for larger letters, later |
| [Microsoft, moving on a page](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/112)° and [what is chosen](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/113)° | After the last line comes the first one again. What is on many pages stands in the same order. One always sees what is chosen | We take all three |
| | A voice that reads the pages, several profiles, moving the parts of a page around | We leave these, for now |

None of them asks for a second press before one leaves the game. That stays our own idea.

### Not found

- How Horizon's map is made, in the words of its makers. Neither how they chose the signs nor when these disappear.
- Praise for a clean pause with a reason. Abzû is in the table for its picture, not for a review.
- Why the map of Hollow Knight begins empty: the page with its makers opened without its text.
- A number for how long people look at a map. All there is are single films and opinions.
- These did not open: two pages about soft edges around words on photographs, the players of Pillars of Eternity about its dark map, and the making of Outer Wilds.
