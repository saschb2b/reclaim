# The pages and the map

The owner wants them clean, "clean overall in the gaming sense", with Horizon Forbidden West as the measure. Three maps made of stuff (sewn cloth, soot on glass, clay) came first and were refused: stitches and fabric are extra fluff. What we take from Horizon is the way and not a letter, a sign or a picture.

## The rules

- On a page there is the land, words, signs and buttons, and nothing else. No box, no frame, no title that says what everybody knows.
- One colour besides white: `#ffbf68`. It is the chosen word with its line, and Taper on the map.
- The pause is the game. Its picture stays sharp, and dark comes in only from the side of the words.
- The map never says where to go, what is missing or how much of it.

## The map

It is the land from straight above, drawn by the engine with the same models as the game (`game/look/land_above.cpp`, `land_map.cpp`). So whatever the land gets, the map has too: the lake is there when the water is.

- **Light:** always an early afternoon, without rain. So one can read it at night, and what is high throws a shadow.
- **Colour:** darker and paler than the game. Green gives up most, bright things give way to the signs, paths are pale, and water keeps its colour.
- **Where nobody has been:** black, with one rough edge.
- **Cost:** 30 tiles for the whole heath, on one sheet, when the page opens. After that a picture of the map is a single quad. A larger land needs a coarse sheet for all of it and fine tiles for the part that one sees.
- **Signs:** 12.5 high, at least 22 pixels. The name stands beside a sign only when that lies in the middle of the page.

## The numbers

For a page of 400 x 300, as in `game/play/pages.h`. `tools/pages/clean.py` draws from them.

| What | How much |
| --- | --- |
| Left and right edge of every page | 27 from the edge of the screen |
| Middle of the buttons | 17 from the lower edge. Back on the left, the rest on the right |
| A word: the height of its H, and from line to line | 8.4 and 17.5 |
| Last word of a list | 43 from the lower edge |
| The same H in a sentence and beside a button | 6.6 |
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
