# The storyboard

On 2 January 2027 the owner asked that "the story in itself is described in visual storyboards". The pictures can "maybe convey something that is not describable as text in itself". On the same night they sent six boards from games and film: "This is how storyboards should look like. So keep your skill aligned to such a design order process and direction." This page follows those six, and [the research](../../../../docs/research/storyboards.md#the-six-boards-of-the-owner) says what each of them shows.

A storyboard is a scene in shots, as a film would show it, drawn quickly in greys. It is another craft than our [concept pictures](../../../../docs/CONCEPTS.md), which show a place in colour.

## In which order

1. **Words first.** The [page of the scene](scene.md) says who wants what. Then write the shots down. Each one gets its camera, what one sees, and one plain sentence. Nobody draws before that.
2. **Look at three boards by others** and at the thing itself: who kneels, how a hand holds a bottle. [Find-references](../../find-references/SKILL.md) brings them, with `animation storyboard` and `drawings storyboard`.
3. **Thumbnails.** Draw every shot small, in black and grey, in a few minutes. The important ones get two or three ways that are really different. The lead chooses, and what nobody chose goes into the bin.
4. **The board.** Draw the chosen ones properly and number them.
5. **Show it without the sentences** to somebody who knows nothing, and ask: "What happened?" What they miss is drawn again. It is not explained below the picture instead.
6. **The owner sees it,** with the sentences. Of a long story they see one short scene first, and the others wait for their word. Our first board was drawn three times because we did not wait.
7. **Take every line out of the script** that a picture says already, and build the scene. If the game shows that something does not work, the game is right, and the board changes.
8. **Pictures from the game take the place of the drawings,** in the request that brings the scene in.

## The shots

- **The distance changes.** Far shows where we are. From the middle one sees what somebody does. Near are the hands, a thing or an eye, and there one sees what it means to them. A board with only one distance is a row of paintings.
- **One thing happens in each.** If the sentence below needs "and then", make two pictures.
- **A movement gets two pictures from the same camera,** before and after.
- **The camera stays on one side of the people.** Whoever stands on the left stays on the left.
- **Arrows show what moves.** They stand in the picture for a person or the wind, and in the four corners when the camera comes nearer.
- **Below it stand its number and one plain sentence,** or the line that somebody says. Thirty words are the most.
- **Say where the game has to come near.** Its camera looks down from the south, and people are small in it. Where a shot is nearer or lower than that, write **Camera:** below it. Then somebody builds it or finds another way.

## How it is drawn

- **Black, white and three greys.** One colour at the most, and with us only water has one.
- **Each distance has its own grey.** Whoever is near is almost black and has a sharp edge. Further away it gets paler and softer.
- **One bright spot leads the eye.** With us it is Taper's hat, as light as paper above a dark coat. So one finds her in every picture.
- **One sees the strokes.** They are thick and thin, and they break off. Lines belong to whoever matters, and the place has none.
- **The place is three or four large soft shapes.**
- **The edge cuts people off** at the knee or at the hip, or so that only a hand is left.
- **Bodies are natural.** Begin with one line for the movement, from the head to the foot that carries the weight. Then comes one closed outline for body and clothes, and only then a few lines inside. Filled with black, the outline still shows who it is and what they do.
- **Nobody is put together from parts.** People out of balls and tubes looked "like Playmobil figures", and our 3D models in a pose were "still really bad". A model may lie underneath for measures and perspective, as long as nobody sees anything of it.
- **Rough is right.** If a picture can be beautiful or clear, it has to be clear.

## What it has to tell

- **Somebody wants something in each picture.** Say what it is before you draw.
- **Taper does something.** In our first board she only watched in the middle of the story, and there two strangers stopped caring.
- **What she is after stays in sight,** if only far away. In the same board they no longer knew what she wanted. Since then the water from home falls past in the background of each place, and it gets thinner.
- **Nobody dies in a picture.** One sees who walks away, or who is missing afterwards.

## Two kinds

| | What it is for | How many pictures | What stands below each |
| --- | --- | --- | --- |
| **A story,** of the whole game or of one land | The owner decides about it, and whoever is new understands it in two minutes | 12 to 20 | One or two sentences |
| **A scene** | Everybody who builds it sees the same thing | 4 to 9 | What happens. **The player:** what they do. **If not:** what happens when they do nothing |

`story` writes the shots, and `concepts` draws them. Where the place is in the game already, a picture from the game with the people in it will do.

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
