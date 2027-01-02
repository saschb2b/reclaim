# The way along the edge

The first page of a place, as [the skill for places](../.claude/skills/environments/SKILL.md#first-a-page) asks for it. Written by `maps` on 2 January 2027, after [the trial](https://github.com/saschb2b/reclaim/pull/188) had shown that one stops here by oneself. All numbers are *wished for* until the pictures prove them.

**Where:** between Gran's gate and the dead river, about 1,600 long. The hole is in the south. Taper walks it in 20 to 30 seconds, on the autumn morning, with the jar.

1. **What one decides here:** nothing. One looks. What one takes along is a place to go to: water glitters at the bottom, and it is the only water in the picture.
2. **The law, and by what one sees it:** the wind goes down into the hole by day. Straw from the way blows over the edge and sinks.
3. **What was here first, and what came after:** the sea, which has left a line on the rock wherever it stood for a while. Then the river, which fell over the edge. Then people, who went down after the water. Then grass, which has grown over their way.
4. **What holds it up:** a lip of earth and roots over upright rock. Beside the nose a corner has broken off, and its pieces lie on the first shore.
5. **By what one sees its size:** a boat. Taper is 24 high, and a boat down there is about as long as she is high. On the first shore, 600 below her, it is as small as her hat.
6. **What one sees first, and where one goes from here:**

   | From where | What one sees |
   | --- | --- |
   | The gate | The ground ends below the way. There is a wall of rock, and then paler rock far below it |
   | The bushes, 5 seconds on | The edge is out of the picture. One walks as on any other way |
   | The nose, 10 to 14 seconds on | All of it: four shores inside each other, the harbour, and the glitter at the very bottom |
   | The mouth of the river | A dry bed that ends in the air, and a white stain down the rock to a dry basin on the first shore |

   From here the bed of the river leads north, and the heath begins.
7. **To be seen at once:** Taper, who stays the lightest and warmest thing. That it goes down very far. The landing stage, three boats, a few roofs and smoke. **Not to be seen:** the floor of the hole. There is only haze with the glitter in it.
8. **What stays quiet:** everybody. Nobody says a word, and nobody takes the stick out of the player's hand.
9. **Three states:**

   | | What is different | What one does there |
   | --- | --- | --- |
   | Dry | A white stain where the river fell. The basins on the shores are empty | Walks past, or stays |
   | On the day when the lake of the heath runs over | A white fall, from the mouth to the basin, and on from shore to shore. Mist stands over the first basin | Goes down after it |
   | Long after it | The boats on the first shore float | Not known. `story` and `rules` decide it with the first shore |

10. **What has only this place:** one sees the end of the whole way, and it is straight below one's feet.

**Who has to give what:** `concepts` the painting of this view. `rules` the way in from the gate, the way out to the heath, and what is saved. `sound` the wind that goes down.

**What has to stay free:** 120 by 50 right behind the gate, north of the way. Imke's cart with its horse stands there, along the way, with the horse away from the gate (`story`, [the scene at the gate](https://github.com/saschb2b/reclaim/pull/216)). Taper walks past it. So it never stands between her and the edge.

**Not decided:** whether the yard gets its real edge, which the bench looks at (the lead). How long the day is on the first shore (`rules`).

**Gates:** none yet.

## Who else does it

| Who | What they did | Why | What went wrong | What we take |
| --- | --- | --- | --- | --- |
| **Breath of the Wild** | One [sees the castle at the start](https://www.gonintendo.com/stories/275899-zelda-botw-devs-on-changing-direction-speedrunners-biggest-inf), and can go there at once | The makers wanted to "wait and see if someone actually figures out a way to do this" | An early land led along a line of points. It ["actually worked too well"](https://gmtk.substack.com/p/how-nintendo-solved-zeldas-open-world) and felt like a trap | The end stands in the first picture, and nobody points at it |
| **Nightly Dungeon,** seen from above | [An abyss below the floor](https://enjargames.itch.io/nightly-dungeon/devlog/293632/the-making-of-the-abyss-zone), made of light and fog | It should look deep | Beams of light "did next to nothing from how high up the player was going to be" | The haze does the work. No beams |
| **Diablo III,** seen from above | [What lies behind is soft and low in contrast](https://www.4gamer.net/games/008/G000817/20120309086/) | Those who fight should stand out | The page names nothing | The same for all that lies below her |
| **Black fog** | [One maker tried it alone](https://gamedeveloper.com/art/dive-into-the-depths-of-the-fog) | It hides what nobody has seen yet | It "makes the game look super dark and low quality" | Our deep gets paler, never black |
| **Journey** | [Glitter on sand](https://www.alanzucconi.com/2019/10/08/journey-sand-shader-5/), as one writer has worked it out | It "should be rare, and very bright" | | Few points, each only for a moment |
| **The thing itself** | In Glen Roy [three old shores](https://www.bgs.ac.uk/discovering-geology/maps-and-resources/office-geology/the-parallel-roads-of-glen-roy/) run along the mountains, each at one height | The water of a lake stood there | | The lines on our rock stay at one height all the way round |

**We show the bottom in the first minutes as Breath of the Wild does, because then everything else is the way there. We do it differently in one thing: ours lies below, so haze and small known things have to say how far it is.** I found nobody who has shown such a depth to a camera from above and written down how.

**What I expect:** whoever walks along here slows down before the nose. When asked afterwards what lies at the bottom, they say "water".

## How it is built

The rock is a fixed body, and its light is worked out once, when the land is made. `game/rules/rim.h` says where the ground ends, `game/look/the_deep.h` makes what lies below, and the program `edge` shows both.

- **The price:** on a Radeon RX 7900 XTX the deep takes 0.43 ms of a picture at 1920 by 1080, and 0.52 ms at 1280 by 720 in the lowest quality. The wider view itself takes 0.14 ms at 1920 by 1080, and nothing that one can measure in the lowest quality. In the trial the deep took 3.5 ms, because each pixel looked for the rock anew. The limit is 1 ms. It has 186,000 faces and is made in 0.2 to 0.6 seconds, while the land is made.
- **The shores** lie 600, 1,100, 1,700 and 2,400 below her, and the water 3,300. Before the nose all shores are narrow, so that one sees past them down to the water.
- **The rock** is built as basalt is. At [Staffa](https://www.geograph.org.uk/photo/5188559) the upper third below the turf is rough and broken, and only below it stand columns. Near [Ru Bornesketaig](https://www.geograph.org.uk/photo/541372) they are broken off at different heights, like steps. Our columns have six sides, and one sees their tops from above.
- **A slope** of grass and fallen stones lies between each wall and its shore, up to a third as high as the wall, as on [the Antrim coast](https://www.geograph.org.uk/photo/7097658). Before the harbour and the basin of the river it is low.
- **The edge itself** has bunches of grass, bare places, and seven bites where a piece has broken off. Each piece hangs a little below. `rim::kBroken` lists them, so the rules and the picture agree.
- **The houses** are low and of three kinds, and none has a roof with four equal sides. An old boat lies upside down on a wall of stones, as on [a shed in Lerwick](https://www.geograph.org.uk/photo/7967268) and in the [drafts of the harbour](https://github.com/saschb2b/reclaim/pull/210). Straw lies under ropes, with grass on the thick wall, as on [a house in Na Gearannan](https://www.geograph.org.uk/photo/3473611). Turf lies between [two gables of stone](https://www.geograph.org.uk/photo/2653152).
- **Colours differ by patches,** and hardly from stone to stone. A single bright stone looks like a tile.
- **At night** some doors below stand open, and the light of a lamp falls out of them. Nothing else down there is warm. Late at night about every second one goes dark, with the same hours as the windows of a village (`light_behind_window`).
- **In the evening** the far side of the hole keeps the low sun from it. So the deeper rock has only the light of the sky, a greyish blue: [shade is cooler than the light beside it, but not necessarily blue](https://drawpaintacademy.com/how-to-paint-under-different-light-sources/). The sun reaches only faces that look to it, and less deep with every minute.
- **The dry river** lies 17 below the meadow and comes down in uneven bends. On the outer side of each bend the water has cut a steep bank of torn earth, and on the inner side grass and stones reach into each other. Two beds in open moorland show it: [one with round stones](https://www.geograph.org.uk/photo/201976) and [one cut into a heath](https://www.geograph.org.uk/photo/219286). [A bend with both of its sides](https://www.geograph.org.uk/photo/7373370) shows why. Large stones lie together where the water was fast, and mud has dried into pieces in a few hollows. It is the same grey earth as between the gravel, with [large pieces in the middle and ever finer ones towards its edge](https://www.geograph.org.uk/photo/8353751), where stones lie on it. Where the river went over the edge, that is as low as the bed, and no grass hangs there.
- **The pillars in the haze** show the upper third of their sides, and only below that they get lost. With their tops alone they looked like slabs that float.
- **For the fall** there is a white stain down the rock below the mouth of the river, and a dry basin with a bed on each shore.
