# What can a hill change?

29 December 2026. Can a player choose a different side of one hill by watching the land, before the pack notices?

The links are findings. **Mine** covers the last two columns, the trial and the recommendation.

| Who | What they did | Why | What went wrong or limits it | What I would take | What I would leave |
| --- | --- | --- | --- | --- | --- |
| [Field & Stream](https://fieldandstream.com/stories/hunting/downwind-vs-upwind) | Follow the rise and fall of air on a wooded slope. | A nose above the walker can get the scent in the morning. | A steady wind can take over. | Ask for local wind first. | A hill that always wins against the wind. |
| [American Hunter](https://www.americanhunter.org/content/beat-thermals-and-tag-more-deer/) | Check which face has actually warmed. | The ground has to warm the air. | Cold air may still drain downhill for the first hours of light. Shade can turn an afternoon slope early. | Let the change lag behind dawn. | One fixed minute for every real hill. |
| [Bowhunter](https://www.bowhunter.com/editorial/understanding-thermals-predict-wind/395932) | Follow the air to a bench on the hillside. | A crossing wind can carry scent along the bench. | Rising air can also win. The direction is hard to predict. | A level place can break the drift. | Modelling eddies at a ledge. |
| [Nadeau and colleagues, Val Ferret](https://link.springer.com/article/10.1007/s10652-018-9582-z) | Two towers on a steep west slope measured nine clear summer days. | Find out how the morning reversal reaches the ground. | The average change came about five hours after astronomical sunrise. The lull after local sunrise lasted 1 to 40 minutes. | At two metres they found about 1 m/s downhill and 2 m/s uphill. Try a weaker night drift. | Applying the delay of a shaded Alpine valley to an open heath. |
| [Radical Fish, CrossCode](https://www.radicalfishgames.com/?p=1168) | Make changes of level part of a puzzle. Jump automatically. | A player can think about where to go. | Readers struggled to tell layers apart. The maker agreed that one level pushed too far. | One clear crest between two bodies. | Asking the player to judge a small height difference from above. |
| [Divinity: Original Sin 2 players](https://steamcommunity.com/app/435150/discussions/0/2248929785824773725/) | Climb to reach farther with ranged attacks. | A player valued reach more than damage. | [Players reported one-way sight](https://steamcommunity.com/app/435150/discussions/0/1519260397799617345/) on platforms. | Check the same ray from both ends. | An unseen shot over a lip. |
| [Larian, Baldur's Gate 3](https://baldursgate3.game/news/community-update-14-forging-the-arcane_44) | Replaced the high ground advantage rule with an attack bonus. | Part of a balance pass. | [Early players](https://forums.larian.com/ubbthreads.php?Number=753183&ubb=showflat) objected that sitting high in the open already gave too much. | Make the shape of the hill matter. | Both kinds of bonus. |
| [Total War: Rome II manual](https://r2encv2.totalwar.com/en/manual/single-player/0078a_enc_page_battle_play_phase_conflict_visibility/index.html) | Terrain can hide troops. An eye shows when a unit is hidden. | Tell a player what the other side can see. | A unit can disappear during a fight. | A crest hides both ways. A nose still works. | A new sign above every head. |
| [Butler, Anderson and Catchpole](https://www.fs.usda.gov/rm/pubs/rmrs_p046/rmrs_p046_075_082.pdf) | Tested fire spread on sloping beds of fuel. | Separate the effect of slope from fuel. | The trend was roughly linear on moderate slopes. Steep slopes and different fuel beds behaved differently. | Compare equal grass above and below one spark. | A universal multiplier for every hillside. |
| [Wildfire Command '98](https://store.steampowered.com/app/5284390) | The makers describe faster spread uphill and downwind. | A turn of the wind can undo the player's plan. | Their description gives no timings or player test. | Ask which way the fire reaches first. | Balancing a whole firefighting game. |
| [Sucker Punch, Ghost of Tsushima](https://blog.playstation.com/2021/01/12/how-stunning-visual-effects-bring-ghost-of-tsushima-to-life/) | Tuned pollen, leaves, grass, cloth and smoke together. | Several things must agree for a player to read the wind. | Their first particles followed the ground into cliff models and vanished. | Require at least one moving sign on the slope itself. | Assuming the air is readable because a number changed. |

## Mine, before the trial

Try the crest first in a picture if it works both ways. It can change a route without asking anybody to read invisible air.

One test land has a bare crest, a grassy slope and a hollow. Try each change alone against the current rules. Use the same forty beginnings in the morning, at noon, at dusk and at night. Give each a five second lull. Keep the pack's warnings and the strength of the real wind.

- **Air.** Expect the upper nose to win by day and the lower at night in at least 30 of 40 tries. Repeat with a steady wind the other way. Keep the old lingering scent as the control.
- **Sight.** Expect at least 30 of 40 approaches behind the crest to escape the eye. Both directions must agree. Check an exposed approach too.
- **Fire.** In equal grass expect fire to reach a line uphill more often and earlier than the same distance downhill. The hour alone should make no difference.

## What I could not find

I found no measured delay for this heath or player test of reading a local reversal from above. The full Val Ferret paper was not available to me. Its published abstract gives the measurements. The [leaves](../../game/look/blown.cpp) use local wind but new leaves only come in the yard. [Fire smoke](../../game/look/deeds_fire.cpp) and [mist](../../game/look/sky.cpp) give no reliable direction on a dry slope. Until a player can see the change, leave slope air out of play.

## A pinch of dust

The lead suggested using the dust of her own steps. It starts exactly where the scent starts. [Each dry step](../../game/look/deeds.cpp) calls [stir_up](../../engine/view/effects_dust.cpp). [One puff](../../engine/view/effects_pieces.cpp) gets a random kick and a wind weight of 0.4. [The next steps](../../engine/view/particles.cpp) move it with [the direction for the whole land](../../game/look/land_view.cpp). [Her scent](../../game/rules/wind.cpp) follows the local wind instead.

My test for a second try would be to stand in shelter while the grass beyond it bends. The puff must stay by her foot there. On a slope it must drift with the scent. Until that is visible, the air trial waits. In a calm the scent still hangs twice as long.
