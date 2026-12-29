# Can she roll under a bite and still have to watch where she lands?

29 December 2026. After playing with a controller [the owner](../DIRECTION.md) called the roll a dash. They want a dodge like the one in Path of Exile 2, with a separate button each for running, dodging and attacking.

**Mine.** Let her break out of a sweep on the press, win ground early and risk the landing. The instant her feet take her weight again is the instant a bite can reach her. A fire burns the ground all the way across.

## What others found

The links are findings. A player's account tells us what happened to that player. The last two columns are mine.

| Who | What they did | Why it works | What went wrong | What I would take | What I would leave |
| --- | --- | --- | --- | --- | --- |
| Path of Exile 2, [the move](https://mobalytics.gg/poe-2/guides/dodge-roll-mechanic) and [the opening](https://exiletr.com/wiki/dodge-roll?lang=en) | The first part avoids strikes and shots. Ground and area hits still count. It can interrupt most actions except another roll. No extra wait follows. | She moves most at the start. Across the whole move she covers about the distance she would walk. | [A boss guide](https://antewise.com/path-of-exile-2/how-to-dodge-boss-attacks/) warns that rolling into a slam still gets you hit. | Try protection until the feet come down. Let the last part of the roll be its cost. | Making the ground safe just because the button is down. |
| Path of Exile 2, [the makers on getting trapped](https://www.pathofexile.com/forum/view-thread/3611705) | They reduced the rolling player's size from one to zero. A narrow gap works. A closed ring still holds. Some small enemies can be pushed. | Players were cornered more often than intended. | [Players found ways off the map](https://www.reddit.com/r/PathOfExile2/comments/1hch6tb) after the change. | Let her tuck between two bodies. Check the whole way against each body. | Shrinking her against a wall or a bank. Keep the standing footprint there. |
| Path of Exile 2, [sprinting](https://www.pathofexile.com/forum/view-thread/3851277) | The start of a sprint gained protection from a heavy stun for the shortest possible sprint. [A later patch](https://www.pathofexile.com/forum/view-thread/3932540) added an optional dodge key that never starts a sprint. | An accidental sprint could no longer put you on the floor at once. | [Players still describe dying](https://www.reddit.com/r/PathOfExile2/comments/1tt0bvv) while stunned on a run they felt they had to make. | A bite can trip her only at full speed. Give her control back before she can be hurt again. | A second wound for stumbling. Holding dodge to run. |
| Enter the Gungeon, [Dave Crooks](https://blog.playstation.com/?p=172163) | Safe in the air for the first half. Vulnerable on touching down. | [A reviewer](https://www.pushsquare.com/reviews/ps4/enter_the_gungeon) liked how one move dodges fire and puts you in a new place. | [Players](https://www.reddit.com/r/EnterTheGungeon/comments/1jys1yh) describe clearing one bullet and landing on the next. Sometimes a sidestep is enough. | Give the eye one clear landing. Keep a reason to walk between attacks. | Immunity to every kind of damage in the air. |
| Hades II, [the first patch](https://steamdb.info/patchnotes/14382112/) | Made turning on a sprint quicker and letting go of an attack into a dash more reliable. | [Players liked](https://www.reddit.com/r/HadesTheGame/comments/1cu5tmr) getting control back during recovery. | [Some felt a delay](https://www.reddit.com/r/TwoBestFriendsPlay/comments/1ctrtcb) and a missed dodge could lead to several hits. | Try the press on every step of a sweep, including the last. A blow already dealt stays dealt. | Requiring an upgrade for an immediate response. |
| Elden Ring, [the controls](https://en.bandainamcoent.eu/elden-ring/news/elden-ring-starter-guide-tips-know-playing-the-game) | The stick aims a roll. The same button does a backstep and a run. | [Players](https://www.reddit.com/r/Eldenring/comments/1gkxm8s) describe the pleasure of waiting out a delayed attack and moving at the right instant. | [Players report](https://www.reddit.com/r/Eldenring/comments/tz1oi2) dodging on release. Holding a little too long feels late. | Take the aim on the press. Without a direction go where she looks. | Asking the player to judge a bite and the length of a tap together. |
| [NRG Foundation Gymnastics, first page](https://www.nrgq.co.uk/wp-content/uploads/2018/12/Foundation_Teaching-Progressions-FORWARD-ROLL-_-VARIATIONS.pdf#page=1) | A tucked body rocks forward. Feet draw close and press down. The arms reach forward to stand. | The feet take the load before the body is upright. | Learners can finish the turn and still struggle to stand. | Show the feet planted while her back is still round. | Taking the time of a game dodge from a teaching exercise. |

## Mine, first try

Before the trial [the roll](https://github.com/saschb2b/reclaim/blob/8cab16a/game/rules/skills.cpp#L141) asks for 0.27 seconds at 250 pixels a second. [The step](https://github.com/saschb2b/reclaim/blob/8cab16a/game/rules/hero.cpp#L83) protects her from all harm through the roll. There is a further 0.3 seconds to wait. Try these changes separately.

- **A bite.** Try 72 pixels in half a second, three times her height. Give her three quarters of the ground in the first half and the last quarter as she rises. Test a bite just before and just after her feet come down. Try another press during the roll and on the first free step. A second roll must never cut the first short.
- **A long road.** Chaining those rolls would give about 144 pixels a second against a walk at 98 and the proposed run at 150. That is a real danger. Time a road on foot, on a run and rolling over and over. If the fastest way to travel is to roll, shorten the distance or spend longer getting up.
- **The pack.** Try an open gap, two touching bodies, a single body and a wall behind them. Keep the wind glide and the root's path on water. Check the landing too. An occupied place must remain occupied.
- **The fire.** Compare crossing the same line of flames with and without protection. Try a bare gap and the black strip behind it. I expect the plain roll to cost a heart in live fire. Time the crossing so the grass is still smoking and she should get through. Test the glide separately. Compare the old one's tongue with the whole patch struck when it lands.
- **Running.** Try footsteps that carry twice as far as a walk. Start the stumble only once she is at full speed. A stumble spends part of her existing second of safety. No extra hurt, no exhaustion. At noon and at night give the same forty beginnings to a walker, a runner and a runner who dodges on the leap. Count who gives the alarm, who takes a bite and who gets out. I expect more alarms on a run and fewer bites with a well timed dodge. Also try spending every dodge as soon as it is ready.
- **Contact.** Pause only the two who meet. Check that a third hunter and the fire keep moving. The length waits for the study of hits.

## What happened on the heath

[The crossing](../../game/tests/rules_dodge.cpp) is 480 pixels of level grass. In each of forty beginnings the same three hunters are already after her. They come from ahead, at different distances and from different sides of her path. She goes straight east and has seven seconds. The wind goes east by day and west at night. Everyone gets across. This counts who got across **without a bite**.

| What she does | Day | Night |
| --- | ---: | ---: |
| Walk | 8/40 | 9/40 |
| Run | 31/40 | 31/40 |
| Run and dodge when a hunter leaps | 38/40 | 38/40 |
| Dodge as soon as she can, over and over | 19/40 | 19/40 |

The program sees the first step of a leap. A person needs time to see it and move a finger. This measures the reward for getting it right. It says little about how easy that is. The chase has already begun, so this test says nothing about getting past sleepers. A full running step carries 76 pixels against 38 for walking.

**The landing.** Her feet come down after 54 pixels in 0.25 seconds. From that step a bite can reach her. The last 18 pixels take 0.35 seconds. Over 3.6 seconds from rest the walk covers 98 pixels a second, the run 147.6 and six rolls 120. The next press works as soon as the last roll ends. She loses one heart in flame and none crossing the same grass while it smokes.

**The ring.** At 15 pixels between centres a closed ring holds. At 18 she can pass between two. In another forty beginnings at each hour she stands still for up to ten seconds with all six looking in from 62 to 78 pixels away. The earliest bite comes 2.23 seconds after the first head goes up. The ring never closes. Even counting overlapping bodies twice, they leave at least 55 degrees open by day and 51 at night. These are all the open directions added together. The gap may move before she gets there.

**Mine.** Keep the slower rise. A player who spends the whole crossing rolling loses both time and a good chance to come through clean. Whether the feet make the dangerous moment clear enough still needs a player.

## What the picture can ask

Take the direction kept in `Input::dodge_dir` on a queued press. If it is empty, take the stick or her facing. `Hero::run` goes from 0 to 1 as she gets up to speed. `Hero::roll_phase` goes from 0 on launch to 1 when free. It stays at 1 at rest. `Hero::roll_safe_until` gives the end of protection in those same units. It is 0.5. At equality the feet have landed. The glide still has `Hero::flies`. `Hero::hit_stop` and `Beast::hit_stop` each count down in seconds.

## What I could not verify

I could not open the requested wiki page or the PCGamesN article. The studio confirms the gaps and the sprint change. Two guides place the end of protection at about half. I found no studio timing precise enough to choose our frame. A film and a controller have to settle that here.
