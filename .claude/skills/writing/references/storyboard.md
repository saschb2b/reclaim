# The storyboard

On 2 January 2027 the owner asked that "the story in itself is described in visual storyboards". The pictures can "maybe convey something that is not describable as text in itself". So a story is shown in pictures with a sentence below each, and nobody has to decide from text alone. What others do stands [in the research](../../../../docs/research/storyboards.md).

## Two kinds

| | What it is for | Who draws it | How many pictures | What stands below each |
| --- | --- | --- | --- | --- |
| **A story,** of the whole game or of one land | The owner decides about it, and whoever is new understands it in two minutes | `concepts` | 12 to 20 | One or two sentences |
| **A scene** | Everybody who builds it sees the same thing | `story` says what is in each picture, and `concepts` paints it. Where the place is in the game already, a picture from the game with the people in it will do | 4 to 8 | What happens. **The player:** what they do. **If not:** what happens when they do nothing |

Thirty words below a picture are the most. When the order of the scenes is fixed, `light` can lay one small picture in colour for each of them in a row. Then one sees the mood of the whole game at once.

## In which order

1. **Words first.** The [page of the scene](scene.md) says who wants what. Nobody draws before that is clear.
2. **Draw it.** Then take every line out of the script that a picture says already.
3. **Show the pictures without the sentences** to somebody who knows nothing, and ask: "What happened?" What they miss is drawn again. It is not explained below the picture instead.
4. **The owner sees it,** with the sentences.
5. **Build it.** If the game shows that something does not work, the game is right, and the board changes.
6. **Pictures from the game take the place of the drawings,** in the request that brings the scene in.

## One picture

- **One thing happens in it.** If the sentence below needs "and then", make two pictures.
- **Somebody in it wants something.** Say what it is before you draw.
- **Taper does something in it.** In our first board she only watched in the middle of the story, and there two strangers stopped caring.
- **What she is after can be seen,** if only far away. In the same board they no longer knew what she wanted. Since then the water from home falls past in the background of each place, and it gets thinner.
- **It works in black.** Fill all figures with black, and one still sees who does what.
- **It comes from the same hand as [our concept pictures](../../../../docs/CONCEPTS.md),** only reduced. The brush, the strokes, the light and the figures are the same, with large shapes, few strokes and three or four colours. The first board was drawn in flat grey, as film studios do it, and the owner refused that.
- **The place is reduced, and never the people.** Ground, walls and trees get few strokes. A face and a hand get as many as they need, so that one sees what somebody feels. In the second board everybody had a ball for a head and two dots for a face, and the owner said: "We are building here an actual game with a heartbreaking story." So `concepts` paints over [our real bodies](../../characters/SKILL.md).
- **Water is the strongest blue, and Taper's hat is orange.** So one follows both from picture to picture.
- **No writing in it.** An arrow is allowed where a movement cannot be seen otherwise.
- **Draw a scene as the camera of the game sees it,** from the south and steeply from above. The story of a land may be drawn from wherever one understands it best.
- **Rough is right.** If a picture can be beautiful or clear, it has to be clear. Most first drawings are thrown away.
- **Nobody dies in a picture.** One sees who walks away, or who is missing afterwards.

## The page

Each board is a page `docs/boards/NAME.md`, with its pictures in `docs/boards/NAME/` as `01.png` and so on, 960 x 540. Below its title stands where it is:

```markdown
**State:** proposal. It belongs to [the script](../AT-GRANS-HOUSE.md).

## The bench

| | |
| --- | --- |
| <img src="bench/01.png" width="420" alt="What one sees"><br>**1.** What happens. | <img src="bench/02.png" width="420" alt="What one sees"><br>**2.** What happens.<br>**The player:** creeps.<br>**If not:** Gran waits. |
```

The state is *proposal*, *decided* or *in the game*. This looks whether everything is there, and makes one sheet for a message:

```
python3 .claude/skills/writing/scripts/board.py docs/boards/NAME.md SHEET.png
```

A board that gives away the story says so on top, like every other page that does.
