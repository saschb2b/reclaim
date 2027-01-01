# How the water comes back to the heath

How the game does it, with [what is known about it](water.md) as its reason. The times of every place are in [coming.h](../../game/rules/coming.h), what follows from them in `step_water` ([tale.cpp](../../game/rules/tale.cpp)). `shot OUT.png days=0.4 clock=0.8` makes a picture of any moment, and `small_walk OUT.mp4 lift=1` a film of it that is played.

**Still a plan:** the green waits for a fixed time, not for the first dawn.

## Two clocks for every place

In the first version one number went from 0 to 1.5 in 15 seconds, and water, green, trees, beasts and people all started by it. Slowed down it would only have been a slow fairy. So every place has two times of its own:

- **When the water is there.** It runs, stops at hollows and fills, at its true speed.
- **When something begins to grow.** That is never before the first dawn after the rain has had a night to soak in.

Both count days of ours (`kDay`) since the stone was lifted. That clock goes on while one walks, fights and sleeps, so whoever sleeps finds what whoever waits has seen. One day of ours stands for about a week of theirs.

**Two things have to be kept in a save:** how long ago the stone was lifted, and when the first dawn came. A dawn less than a third of a day after the stone does not count, or whoever lifts it before sunrise would see it get green at once.

## The line of time

For a stone that is lifted in the afternoon. The first number is in days of ours, then in seconds.

| When | At the upper brook | At the shore of the lake | What one can do then |
| --- | --- | --- | --- |
| Before | Cracked bed, straw, bare willows | A dry basin with salt on it | Walk on the bed, burn the straw, hide in it |
| 0 to 4 s | Thunder, and the first drops make dark spots in the dust. After 2 s the spring runs over. The camera shows it and gives her back after 4 s, with the gift of the wind and without a panel: the button for it is her choice at the next rest | The same rain | Fires go out, nobody hears a step |
| 4 to 24 s | A dark tongue with leaves and sticks before it, 24 pixels a second. That is a quarter of her pace. It stops for 3 s and for 4 s, and two lines of leaves stay at the banks | It comes out of the mouth | Go beside it, run ahead, wait at a hollow. The upper ford stays one |
| 24 to 62 s | Brown and quick, up to both banks. All the ground is dark from the rain. It stays so until the evening, and then dries from its high places down | A thread looks for the old way over the bed, fills the deepest place and finds the way out | Walk before it on the dry bed |
| 62 to 93 s, **the camp** | | **The lower brook begins.** At 78 s the wheel turns | Whoever ran ahead stands there with the people of the camp, who came down to the mill when the rain began |
| From 93 s, evening | | It rises, in the lowest lines first, with a wide dark rim of wet clay. Full at 0.44 | **No task** |
| 0.49, evening | | **The ditch beside the camp runs,** 16 s from the full lake below the boards to the house by the mill | Walk beside it once more, or over the boards |
| 0.36 to 0.7, night | The first shoots, too dark to see | Full since 0.44. The large leaves come up from 0.36 on | What sleeps in the mud hears. At 0.5 the isle is an isle, and the pod opens |
| 0.6, **first morning** | Cold low light and mist over the water, so one sees at once that a night has passed. Shoots on the bare wet earth between the straw and along the two lines of leaves, none in the water | Still and brown, a thin green rim | |
| 0.85 to 1, second morning hours | The spring runs clear | | |
| 1 to 1.6, second day | Young grass overtakes the straw, clover and ferns come | Green goes up the shore. The water begins to clear | |
| 1.9, **third day** | Grass nearly as high as today with the last straw in it, the trees in leaf, the first flowers | Clear at the shore, one sees the bed | |
| 2.5 to 3.5 | Flowers, all leaves, no straw | As today | As today |

## What hung on the old number

Everything that asks for `awake` or `wake`, and when one can see why it starts. **Early** says that it starts before one can see a reason.

### Rules

| What | Started in the first version | When one can see why | So |
| --- | --- | --- | --- |
| **Is it wet there?** `is_wet`, and by it all depth | When the green comes to a cell, up to 500 pixels from any water | It means two things: there is water, and the ground is fresh. They part now | Two questions: `is_wet` asks the clock of the water, `is_green` the other one |
| Wading, falling in, swimming on leaves, thorns that need dry ground, tracks | With the depth of a cell | At once, it is the water itself. But the depth jumps from 0 to all of it | The depth rises as the picture shows it, or she falls into water that looks ankle deep |
| Nothing burns, fires go out (`fire.cpp`) | `is_wet`, so all over the green land in 15 s. **Early** | First because of the rain, which has its own rule. Then beside water. Later where fresh grass is higher than the straw | In between straw can burn again. **New:** on the evening after the rain, when it has dried, there is one last fire to be had |
| Burnt grass grows in 14 s instead of 60 | `is_wet`. **Early** | When something grows there | `is_green` |
| Hiding: dry grass hides, fresh grass does not, reed at the water does | `is_wet`. **Early** | Dry grass hides as long as it stands. Reed hides once it stands in water | Straw until `is_green` and one day more, reed by water |
| The pack goes home and lives on the ridge | With the stone, at once | At once: thunder and rain, and she stands there | Stays |
| The pack no longer guards the stone or turns with the wind there | `awake` | At once, nothing is left to guard | Stays |
| **The pack drinks at the lake**, clock 0.4 to 0.6 | `awake`. **Early:** in the first evening they would drink from a dry shore, their places lie at the north shore, which is wet last | When water is at the place of each, on the second evening. Before that they can drink at the upper brook | Each looks whether there is water at its place, or goes to the brook |
| The pack paces at the bank when she is across deep water or on the isle | `awake` and depth. On the isle also without water. **Early** | When there is deep water between them. Until then they walk to the isle | Only by depth |
| **What sleeps in the mud** (eight) | All are made at 0.6, each acts 0.1 after its place | When there is water over it. The three at the upper brook on the first evening, three in the lake in the first night, two in the lower brook after that has come | Made with the stone, wakes 0.1 of a day after its own water, and not while a camera is away from her |
| **Big leaves on the lake** (eight), `let_water_come` | All at 0.6. **Early:** they would lie on dry ground | They come up when there is water below them: from 0.15 to 0.33 | Each by its own place |
| Sheep on the grass | At 0.6. **Early** | When there is grass to eat: second day, by the shelter | `is_green` at their place, and they walk in from the camp |
| The place to rest at the spring | At 0.6 | At once, she has made it. But her garden cannot stand there before anything grows | The place at once, the garden `garden = 1` on the first morning |
| **The gift of the wind**, `have[kWind]` and the panel | At the end of the film | At once: "a part of the land came with me" is about the stone, not about the green | When the camera gives her back, after the first tongue. Otherwise she would wait a day for it |
| **The pod**: "Knock" becomes "Reach in", with `awake` | At once. **Early:** she could take the root on the same evening, on foot over a dry bed | When water stands around the isle. Then one needs a leaf and the wind to get there, and that is the point of it | Opens in the first night, when the isle is one (0.45). If she stands there then, she sees it open |
| The old one wakes 1.2 s after the root | By the pod | Its bed is wet at 0.17, so always after that | Stays, by the pod |
| Talk of the camp, second set of lines | `awake`. **Early:** "Do you hear that? It turns!", "There is something in the water", "My sheep have never seen so much green" | The second set when the wheel turns | Words for the evening itself by `story` |
| The daily shower, clock 0.285 to 0.345 | `awake` | From the day after | Not on the day of the first rain |
| The wind goes along a dry bed (`channel`) | Until the bed is wet | By itself | Stays |
| Sleeping: `begin_until` moves the clock by the hours and `time` by 60 s, and `wake` not at all | | Whoever sleeps must find the shoots | It adds the hours that were slept to the new clock |
| Bodies in deep water are put on land | Only while the film runs | Now it rises while she fights | For as long as anything rises. She walks out by herself, only who sleeps, talks or is caught is put aside |
| Dying: `remember` and the safe place | Where she stood last on dry ground | That may be under water by then | Look again when she comes back |
| Notes `green` and `dry` count the time | `awake` | | Stays: before and after the stone |
| The film stops the wind, the clock and her | For the whole 23 s | Only the first few seconds are one | The clock of the day runs again when she has the stick |

### Picture and sound

| What | Starts today | So |
| --- | --- | --- |
| The wheel of the mill | 0.72 | When the water is there, after 78 s |
| Jelle sits at a wheel that stands still (`figures.cpp`) | Gets up with `awake`. **Early** | When it turns |
| The pack bends to drink (`figures.cpp`) | `awake` and the clock. **Early** | When there is water before it |
| Cut grass flies fresh or as straw (`deeds.cpp`) | `awake`. **Early** | By what stands there |
| Light and haze of the green land (`sky.cpp`) | 0.1 to 1.3 | Damp mist from the first evening, the light with the green |
| Butterflies and birds (`life.cpp`, own land) | 0.6 | Birds at the water on the first morning, butterflies with the first flowers |
| The map | By `when` of each cell | Right by itself. The green on it by the other clock |
| Trees, bushes, moss, the roof of the houses | 0.22 after their place | Leaves from 0.5 to 1.5 days after the green begins there. **Some of the trees are dead and stay dead**, white in the green land: the large one at the old bridge, and about four in ten of those that stand neither by the water nor around her garden. No moss, ferns or leaves lie below them. **The others only sleep**, and one sees that before the water comes: they have their bark and a few leaves of the last year |
| Which cards burn (`land_burnt.cpp`) | By `when` | By the clock of the green |
| Shores, brook and wheel in the ear | By the water around her | The front needs a voice of its own: where it is, and how strong. For `sound` |

### Seen by a stranger

Somebody who did not know the land looked at pictures of the first rain. Two things to mend with the rules:

- **A full-grown leaf lies on the mud** at 700, 640 while the first rain falls. It is one of the big leaves above: each comes up when there is water below it.
- **The old channel does not lead water.** At 640, 655 the puddles lie alike inside and outside of its bed. What the rain leaves has to stand in the bed first and run along it, and least of it beside the channel.

### Saves and tests

- **Saves** hold `awake` and `wake`, version 5. The new clock needs a new version. An old save with `awake` gets "long ago", so everything stands as it did.
- **A save in the middle of it** has to come back in the middle. Everything above is worked out from the clock, and nothing is done once and forgotten, except the gift, the pod and what has been killed.
- These tests know the old number: `rules_water`, `rules_camp`, `rules_channel`, `rules_corners`, `rules_fire`, `rules_hours`, `rules_shove`, `rules_wind`, `play_save` and `journey`.

## What changes for the one who plays

Decided:

1. **The first evening is a feast and has no task.** She stands at the first water of her land, and the people of the camp come to it, too.
2. **The root comes later.** The pod opens when the isle is an isle, in the first night. Then one needs a leaf and the wind to get there. Today it can be taken a minute after the stone, on foot.
3. **She can cross the dry lower brook once more** until the water is there, and watch it arrive at the mill. Sleep is not needed for it, and that is why it does not wait for the second day. Both fords stay fords, so nobody is ever shut in.
