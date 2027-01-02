# Our numbers and commands

## The sheet

```sh
python3 tools/reclaim.py build --github shot                                                   # of what you have pushed. It prints FILE
python3 tools/reclaim.py sheet --program FILE .build/sheets/stone.png x=1190 y=360          # everything, through the shared queue
python3 tools/reclaim.py sheet --program FILE --quick .build/sheets/stone.png x=1190 y=360  # one picture by day of each state, in the short lane
python3 tools/reclaim.py sheet --pictures .build/sheets/both.png ours.png "theirs.png@0,0,1,0.8"
```

- `x` and `y` say where Taper stands. All other words go to [`shot`](../../../../docs/TESTING.md#pictures-of-the-game) as they are.
- The full sheet has morning, day, dusk and night, dry, on the day when the water comes and long after it, and each state at 640x480. The last row shows three of the pack, asleep and hunting. By day there are two pictures, one under an empty sky and one with clouds. That makes 31 pictures and takes about six minutes once it has its turn. Beside each stands a small grey copy with its numbers and its picture time. The single pictures lie in a folder with the name of the sheet.
- For the state before your change, [bring that program too](../../../../docs/TESTING.md#working-together). Its models and words come with it, and the sheet finds them there.
- Without `--program` it takes the `shot` that you have built here.
- `--pictures` takes files. After `@` come left, top, right and bottom as shares, so that signs, bars and panels stay out. Pictures of other games stay on your own computer and never come into this repository.
- What lies outside of a limit by day is red, and the command ends with 1.
- It needs Pillow and NumPy.

**On the day when the water comes** is `land=dry days=0.1 rain=1 wet=0.36`: 48 seconds after the stone is lifted, in the first rain, which the dry ground drinks.

## The limits

Measured on 29 December 2026. The pictures of play are ten that the owner has shown: three of Path of Exile 2, two of Kena and five of Horizon Forbidden West, without their signs and bars.

| By day | What it says | Under the sky of the land | Under an empty sky |
| --- | --- | --- | --- |
| **dark** | Share that is less than half as light as the light parts | at least 0.30 | at least 0.15 |
| **light** | Share that is at least three quarters as light as the light parts | at most 0.40 | at most 0.55 |

The light parts are the lightest tenth. For this the picture is made 64 by 36 large.

**A cloud does not decide.** The sheet counts by day twice. Under an empty sky one sees what the place gives by itself. Under the sky of the land it takes five moments of one passage of the clouds, and the middle one counts. The bare stone passes at one of its five moments and fails at the four others.

| Dark / light | Empty sky | Five moments, the middle one | |
| --- | --- | --- | --- |
| Open heath, dry | 0.03 / 0.71 | 0.09 / 0.61 | fails |
| Open heath, green | 0.11 / 0.57 | 0.24 / 0.42 | fails |
| Stone, dry | 0.04 / 0.80 | 0.19 / 0.61 | fails |
| Fire of the people, dry | 0.07 / 0.76 | 0.20 / 0.60 | fails |
| Old channel, dry | 0.09 / 0.55 | 0.15 / 0.46 | fails |
| Old channel, green | 0.19 / 0.53 | 0.37 / 0.38 | passes |

- **Where the limits under the sky come from:** the ten pictures of play have 0.32 to 0.77 dark and 0.15 to 0.39 light, and all pass. Fifteen older pictures of our heath, at six spots and without these clouds, have 0.03 to 0.23 and 0.43 to 0.77, and all fail.
- **Where the limits under an empty sky come from:** they lie between our bare spots and the green channel, the only place that passes. That is one place, so correct them when a second one is good.
- **The clouds are part of [#118](https://github.com/saschb2b/reclaim/pull/118).** Until it is in `main`, take the pictures with `--program` from there. An older `shot` does not know the words for the clouds and makes the same picture six times.
- **They are guards and no aim.** A black blot would pass. So one always looks at the grey copy as well.
- **Speckles count as well.** Wet ground full of small puddles gets darker by the number and stays an even mush for the eye.
- **By day only.** At night and at dusk the numbers stand on the sheet and judge nothing.
- **`bare` is a hint and has no limit:** the share of the lit part on which nothing is. Path of Exile 2 has 0.00 to 0.03. In Kena and Horizon sky and mist count too, and it goes up to 0.46.

## Who is in sight

The sheet puts three of the pack south of Taper, by day, dry and long after the water. **All three that hunt have to be in sight.** One of them counts when at least 0.009 of the picture is theirs. In four pictures of the open heath and the old channel each had 0.013 to 0.023. Among the trees of the green heath, where leaves hide all three, it was 0.006 at most. The shadow of a wolf counts as well, so one of them behind a wall can still pass. A stranger missed one of three at the old channel where the program found all.

**Whether one asleep passes for a hill, you have to see yourself.** On the green heath they lie there as straw in a green meadow, and one knows them at once. No number that we tried has found that.

## What cannot be counted

Tried on the same pictures, and thrown away. Somebody has to look.

| Idea | Why not |
| --- | --- |
| How busy the ground is | Theirs 4.9 to 11.9, ours 5.4 to 6.7. It does not tell them apart |
| Calm in the middle, rich at the edge | In Path of Exile 2 the middle is busier, because its edge is black |
| Strong lines that are straight | Ours 0.03 to 0.09, theirs 0.04 to 0.17: their paving is straight, too |
| Patterns that come again | Ours 0.04 to 0.10, theirs 0.05 to 0.22 |
| How far somebody stands out from the ground, by light or by colour | By light, a yellow wolf on green ground did not count. By colour, one that hunts on the dry heath had less than one asleep on the green one |
| Things without anything at their foot | A picture does not know what a thing is |
