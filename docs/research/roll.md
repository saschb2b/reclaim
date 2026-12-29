# How does a roll look like a roll on twenty-four pixels?

Written on 29 December 2026. The question: how do others draw a dodge that is seen from above and small, what makes one read it, and what becomes of hair, cloth and a wide hat? What it protects from, how far it goes and how long it takes is a question of the rules and has a page of its own there.

Whatever has a link is a finding. "Seen" means that I went through the film picture by picture. **Mine** marks what I think, and so are the last two columns.

**The decision:** long, then small, then low. She dives over the shoulder on her knife's side, her working hand keeps the hat on by its brim, and from the moment her feet touch the ground she already walks, only bent low.

## What others did

| Who | What they did | Why | What went wrong | What we take | What does not fit |
| --- | --- | --- | --- | --- | --- |
| Path of Exile 2. Seen in [its official trailer](https://store.steampowered.com/app/2694490/Path_of_Exile_2/), "Conquerors of Wraeclast", at 1:09 and 1:19 | The body goes long first, head ahead. Then it gets small, the legs come over last, and it stays crouched for a long time. The weapon stays beside it. About 0.8 seconds | It came about [so that one can break out of a skill](https://www.pcgamer.com/path-of-exile-2-is-building-on-a-decade-of-action-rpg-depth-but-its-the-no-cooldown-dodge-roll-im-really-psyched-about/): "skills feel really terrible if you start them and then you can't get out of them" | Players were [walled in by small enemies and died](https://theouterhaven.net/2024/12/ggg-to-address-concerns-with-dodging-path-of-exile-2/). Holding the button ran by accident and [ended in a heavy stun](https://www.pcgamesn.com/path-of-exile-2/patch-notes-sprinting-grace-period) | Three shapes one after the other: long, small, low. The weapon beside the body | Large, dark figures with a lot of armour. The turn itself is hard to see on them |
| Enter the Gungeon. Seen in its trailer "A Farewell to Arms" at 0:45. The nearest to us in size, with a wide hat | The hat stays on and tells the turn: a line, a full disc, the hat below the body, a line again. A third of the time in the air she is stretched. Boots leave the ground, the shadow stays there. 0.6 to 0.7 seconds | It borrowed from Dark Souls, [so that one can "dodge-roll straight through the bullets"](https://www.windowscentral.com/enter-gungeon-interview) | I found no complaint about how it looks | The hat is the largest thing on her, so the hat has to show the turn. The same length | It is drawn for a few directions. Ours has to turn to any |
| Hades | A dash and no roll. I know that from descriptions only: in the trailer I found none that is clear enough to look at | I found nobody from the studio who talks about it | With two players it ["feels sticky"](https://steamcommunity.com/app/1145350/discussions/0/4358998752030693113/) | Nothing for the body | It is what we have now, and what the owner calls "just a dash" |
| Hyper Light Drifter. Seen in its trailer at 1:10 | A stretched streak in colour in place of a body that turns. Its maker calls the effect ["a really neat cyan and fuchsia flicker"](https://medium.com/subpixelfilms-com/big-stakes-and-small-details-beau-blyth-on-samurai-gunn-hyper-light-drifter-and-the-joys-and-7c6f51cbb8fa) | *Mine:* a body of so few pixels is hard to turn, and a streak needs no body | *Mine:* one reads speed and not a roll | Stretching at the start | The streak is magic. She has none |
| Tears of the Kingdom | [No roll](https://www.shacknews.com/article/135458/dodge-zelda-tears-of-the-kingdom): a hop to the side and a somersault backwards while one looks at an enemy | *Mine:* each way has a movement of its own, so one sees which one was pressed | It only works while one holds an enemy in view | Nothing | It needs a camera behind the hero |
| ["Tumbling: The Forward Roll"](https://archive.org/details/tumbling-the-forward-roll-1966), a school film of 1966. Seen from 2:46 | Hands, chin in, over in about a second, the heels last. Getting up takes as long again. The hair flies up after the body has stopped | It teaches the roll to pupils | Nothing about it in the part that I saw | The heels come last, getting up is the slow part, and hair is late | A straight roll over both shoulders. Four times slower than ours |
| [The shoulder roll of parkour](https://breakingmuscle.com/fitness/how-do-you-roll-gymnastics-vs-parkour), and [a study of it](https://www.jssm.org/jssm-12-122.xml-Fulltext) | On a slant, from one shoulder to the other hip. "Your feet strike the ground one at a time" | The largest force was 43 % lower than in a usual landing | A straight roll puts head, neck and spine in danger on hard ground | The slant, one foot after the other, and which side lies below | |
| [Jonathan Cooper](https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games), who animates for games | Keep the start as short as it can be, and hold a strong pose at the end: it helps to "read the action better than the earlier fast movements" | A long start feels as if the button did not work | A long blend from one movement into the next [hides the start](https://www.gamedeveloper.com/programming/common-mistakes-in-game-animation) | No blend at the start. The crouch is the pose that one reads | |

## What it changed

1. **The hat is the clock.** The question was what her hand does with it so that it is not lost. In the only example of our size it does more than stay on: it shows the turn. So her hand holds it wide open, and one sees its top, its edge, its inside, its edge and its top again.
2. **The knife decided on the shoulder.** Whoever rolls on a slant lies on one shoulder and then on the other hip. If she goes over the shoulder on her knife's side, the knife never lies below her. It trails behind her, and she turns beside it like a wheel beside its shaft.
3. **The first pictures are long and not small.** Two of the games stretch the body before they roll it up. *Mine:* a ball of twenty pixels that moves is a ball. A stretched body that becomes one is somebody who throws herself.
4. **More than half of the time belongs to getting up.** The first plan had her turn over until 0.6. Now it is over at 0.5, a quarter of a second after the start. The low steps afterwards take longer than that. They are the pose that one reads: where she is, and that she can walk again.
5. **The feet and the danger are one moment.** Her first foot is down when the protection ends, at half of the way (`Hero::roll_safe_until`). What one sees is what counts.

## What the first pictures got wrong

I drew it, and the lead looked at it before it went into the game.

- **Low was not low.** Her knees were bent, but from above a wide hat hides the knees, so she looked as if she walked. It is the hat that has to come down. Now she is a quarter lower until 0.7: she leans on one hand, the hat is pulled back to her neck, and the coat lies on the ground around her.
- **A dark hole in the middle of the turn.** Soles, trousers, the inside of the hat and the lining all came round in the same quarter of a second, and all of them were dark. On those pictures one could not see which way up she was. The soles are worn leather now, the inside of the hat is straw in shadow, the lining is lighter, and none of them may go darker than the line around her.
- **She sank into the ground.** A turning body needs height. Now all of her rises over the brim and comes down again, up to six pixels. Her shadow stays on the ground and tells how high she is.
- **She may start with the knife in her hand.** After a sweep it stays out and level beside her while she turns. Then its point goes round in front of her and slides into the sheath before she stands. In that case no hand is free for the ground.

## The parts

By phase, 0 when she leaves the ground and 1 when she is free. Seconds and pixels belong to the rules.

| Phase | What she does |
| --- | --- |
| 0 to 0.15 | Her working hand is at the brim before anything else. She pushes off and goes long, the other hand to the ground |
| 0.15 to 0.4 | Over the shoulder. Her knees come to her chest, the lining of the coat opens |
| 0.4 to 0.5 | One foot comes down, then the other one |
| 0.5 to 0.7 | She is low, on one hand, the hat at her neck and the coat on the ground |
| 0.7 to 1 | She gets up, and her hand lets go of the hat. The next step is the one that the walk would take |

## What we expect

*Mine.* Somebody who sees it once at 640x480, away from the camera, says "she rolled". If they say "she slid" or "she fell", it is wrong. Towards the camera it will be the hardest, because there the hat covers her while she is long.

## Not found

- An animator from Hades who talks about the dash, and a film in which one sees it well.
- Anybody who writes about a hat or long hair in a roll.
- A film of a shoulder roll that one may look at picture by picture. The one from 1966 goes straight.
- What the makers of Path of Exile 2 think about how their roll looks. They talk about what it is for.
