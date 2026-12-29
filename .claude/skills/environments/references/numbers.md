# Our numbers and commands

## The sheet

```sh
python3 tools/reclaim.py build shot                                          # once, and after each change
python3 tools/reclaim.py sheet .build/sheets/stone.png x=1190 y=360          # everything, through the shared queue
python3 tools/reclaim.py sheet --quick .build/sheets/stone.png x=1190 y=360  # one picture by day of each state, in the short lane
python3 tools/reclaim.py sheet --pictures .build/sheets/both.png ours.png "theirs.png@0,0,1,0.8"
```

- `x` and `y` say where Taper stands. All other words go to [`shot`](../../../../docs/TESTING.md#pictures-of-the-game) as they are.
- The full sheet has morning, day, dusk and night, dry, on the day when the water comes and long after it, and each state at 640x480. That is 23 pictures and takes about four minutes once it has its turn. Beside each stands a small grey copy with its numbers and its picture time. The single pictures lie in a folder with the name of the sheet.
- `--program FILE` takes the pictures with a `shot` of another state. Set `RECLAIM_FILES` to the folder `game` of that state.
- `--pictures` takes files. After `@` come left, top, right and bottom as shares, so that signs, bars and panels stay out. Pictures of other games stay on your own computer and never come into this repository.
- What lies outside of a limit by day is red, and the command ends with 1.
- It needs Pillow and NumPy.

**On the day when the water comes** is a guess today: `land=awake wake=0.3 rain=1 wet=1`. When `water` has its days in the game, change it in `STATES` at the head of `tools/sheet.py`.

## The limits

Measured on 29 December 2026. The pictures of play are ten that the owner has shown: three of Path of Exile 2, two of Kena and five of Horizon Forbidden West, without their signs and bars.

| By day | Limit | The ten | Our heath, dry | Our heath, green | What it says |
| --- | --- | --- | --- | --- | --- |
| **dark** | at least 0.30 | 0.32 to 0.77 | 0.03 to 0.16 | 0.15 to 0.23 | Share that is less than half as light as the light parts |
| **light** | at most 0.40 | 0.15 to 0.39 | 0.57 to 0.77 | 0.43 to 0.55 | Share that is at least three quarters as light as the light parts |

All ten pass both. Of our heath nine pictures were taken, six dry and three green, and each fails at both. The light parts are the lightest tenth. For this the picture is made 64 by 36 large.

- **They are guards and no aim.** A black blot would pass. So one always looks at the grey copy as well.
- **By day only.** At night and at dusk the numbers stand on the sheet and judge nothing.
- **`bare` is a hint and has no limit:** the share of the lit part on which nothing is. Path of Exile 2 has 0.00 to 0.03. In Kena and Horizon sky and mist count too, and it goes up to 0.46.

## Who stands out

From two pictures, with somebody and without: the share of them that is lighter or darker than nine tenths of the ground around them. Ground on ground would have 0.10. The full sheet counts it by day, dry and long after the water, with Taper where you put her and three of the pack south of her.

| Who | Limit | Open heath, dry | Open heath, green | Green, among trees | What it says |
| --- | --- | --- | --- | --- | --- |
| **Taper** | at least 0.30 | 0.40 | 0.35 | 0.33 | One finds her without looking for her |
| **Pack, asleep** | at most 0.25 | 0.13 to 0.15 | 0.18 to 0.21 | not found | It is a hill and nothing else |
| **Pack, awake** | at least 0.35, all three found | 0.38 to 0.54 | 0.45 to 0.51 | **0.01 to 0.21** | One sees at once who hunts |

- **Awake and not found, or far below the limit,** mostly means that something stands in front of them. Among the trees three hunt her, and all of them are behind leaves. The number is right there and the place is wrong.
- **Two places are few.** The limits lie between what one sees well and what one does not see. Correct them when another place says something else, and write down why.
- A way, a door and something one can take are judged by eye, at 640x480.

## What cannot be counted

Tried on the same pictures, and thrown away. Somebody has to look.

| Idea | Why not |
| --- | --- |
| How busy the ground is | Theirs 4.9 to 11.9, ours 5.4 to 6.7. It does not tell them apart |
| Calm in the middle, rich at the edge | In Path of Exile 2 the middle is busier, because its edge is black |
| Strong lines that are straight | Ours 0.03 to 0.09, theirs 0.04 to 0.17: their paving is straight, too |
| Patterns that come again | Ours 0.04 to 0.10, theirs 0.05 to 0.22 |
| Things without anything at their foot | A picture does not know what a thing is |
