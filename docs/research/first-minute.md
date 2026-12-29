# The first minute

29 December 2026, by `play`. How soon can somebody try a move and know what it did without asking for help?

Links mark findings. **Mine** marks my proposals. The first four columns report what the links support. The last two are my proposals. I use moments in play, since people reach a door at different times. A guide can confirm a prompt at a chest without proving there was no earlier prompt on another route. None of these sources measures a cold launch.

| Who | First sight and first action | Why | What went wrong or changed | Mine, take | Mine, leave |
| --- | --- | --- | --- | --- | --- |
| Tunic, seen from above | [Wake on a beach and walk up the steps.](https://gamerwalkthroughs.com/tunic/starting-out-east-forest-lower-forest/) Open the first chest. [Assign its stick to an item button.](https://www.gamedaily.biz/gamedailydotreview-tunic/) | [The manual is part of discovery.](https://gamesbeat.com/tunic-creator-andrew-shouldice-on-indie-gaming-success/) | Andrew Shouldice says people could hardly test a map when the page only said a map would go there. He finished the pages late. [A reviewer found the teaching could be obscure.](https://www.gamedaily.biz/gamedailydotreview-tunic/) | Test the real sign on the real leaves. | A trip to the inventory before the first swing. |
| Mega Man X | [On a highway, try running, shooting and jumping without written instructions.](https://a-to-jconnections.com/gaming/retro-review-mega-man-x) | [A reviewer praises the way the ground gives out.](https://www.nintendolife.com/features/soapbox-mega-man-xs-tutorial-is-the-perfect-intro-to-capcoms-sublime-sub-series) The player has a reason to try jumping against a wall. | The way back up from the broken road demands a new move. I found no account of a playtest change here. | One sweep that clears real ground teaches more than a diagram. | Trapping someone until they learn the move. |
| Super Mario Bros. | [The first enemy approaches. Jumping can land Mario on it.](https://iwataasks.nintendo.com/interviews/wii/nsmb/0/3/) The level teaches by contact. | Miyamoto wanted people to recognise a useful mushroom after learning that a moving creature can hurt. | [The team made the mushroom come back off a pipe.](https://iwataasks.nintendo.com/interviews/wii/nsmb/0/3/) A low block makes it hard to jump away. This is his account of the design. | Let one pile lie within reach of the first swing. | Spending a life to learn the controls. |
| Portal | [Wake beside a countdown. See yourself through the opening. The pickup key appears by the first cube.](https://www.thonky.com/portal-walkthrough/test-chamber-00) | [Kim Swift says testers understood the connection faster when they saw themselves.](https://theportalwiki.com/wiki/Portal_developer_commentary) | Valve placed the first opening to make that sight reliable. Later, testers rushed past the device making the openings. The team added a pause, sound and particles. | Keep the hand, blade and moving leaves together in the picture. | A compulsory wait before the first step. |
| Skyward Sword | [A dream and a letter lead into a bedroom.](https://www.zeldaspalace.com/skywardsword/soluce.php?p=1) [A opens the cabinet](https://www.neoseeker.com/the-legend-of-zelda-skyward-sword/Skyward_Sword_Guide_%28Skyloft_1%29) once control returns. | [Nintendo wanted players to care about the person they would help.](https://iwataasks.nintendo.com/interviews/wii/zelda-skyward-sword/5/2/) | The team challenged the run of opening scenes. [Reviewers still complained about the long tutorial.](https://www.videogameschronicle.com/review/zelda-skyward-sword-hd/) [HD lets players skip lessons and call for help.](https://nintendoeverything.com/zelda-skyward-sword-hd-quality-of-life-improvements/) | Let her speak while the hand is free. | A second explanation after the player already succeeded. |
| A real sweeping lesson | [The Global Montessori Network](https://theglobalmontessorinetwork.org/resource/primary/sweeping-english/) scatters loose material in a small area. An adult shows one sweep. | The learner can check the work by looking at the floor. | The teacher asks if any dust was missed. The lesson gives no failure rate. | Leave bare ground where one pile lay and let the next pile be the invitation. | Tape round the task or a compulsory demonstration. |

## Our yard

**In the code.** Taper starts [facing left](../../game/rules/home.cpp). One [pile](../../game/rules/land.h) is 20 units left and 12 up, inside the reach of 40. She can clear it without walking. After 3.2 seconds of play the woman speaks if the path still needs work. [The sign](../../game/play/screen.cpp) waits for silence. [The short run](../../game/play/trial.cpp) already walks, sweeps and throws before anyone has to explain those moves. The old run skipped the title. Both runs now start there.

**Mine.** Follow Portal in keeping cause and effect together and let a bare patch teach the second sweep, as in the sweeping lesson.

**Mine, from launch.** Measure from starting the program. Show movement within two seconds, even while the driver works. On the title show only the button that chooses. Leave the first steps free. If a pile is in reach, show Sweep there when the voice ends. Let a cleared pile retire its lesson. Leave the stone available without an order to throw it. A timed button list would miss someone who took a different path.

**Mine, two trials.** Start on the title with an empty test folder. Choose Play. Take one run straight to a sweep and a throw. On another, walk out of reach, wait through her words, come back and sweep. Check when the sign appears and goes. Record the first moving picture separately from the first controllable step. Ask a new player what moved after the swing before changing the words.

## What I could not find

I could confirm where the stick is assigned in Tunic. I could not confirm the first frame with a button sign. The Neoseeker guide to Tunic and the GameFAQs guide to Skyward Sword would not open. I left them out. Portal gives direct evidence from watching testers. I found no equivalent account of the first jump in Mega Man X. None of these sources tells us whether a new player will discover throwing in the yard. A script can only check that it works.

## The last evening

29 December 2026, by `play`. How can someone stay as long as they need and still feel that their own step ended the evening?

Links mark findings. **Mine** marks my choices. A player account describes one run.

| Who | Who ends it | Why | What went wrong | Mine, take | Mine, leave |
| --- | --- | --- | --- | --- | --- |
| Spiritfarer | [The player chooses when to make the crossing.](https://clarafv.com/2021/02/16/spiritfarer-much-more-than-the-feels/) The last crossing includes a hug. | [Nicolas Guérin says the hug grew out of looking after people.](https://www.gameskinny.com/culture/thunder-lotus-on-spiritfarer-death-hugs-and-legacies/) | [One reviewer felt clicking to hug and feed people had become a chore.](https://www.rpgfan.com/review/spiritfarer/) | Let her reach for Taper as part of looking after her. | A button that asks for affection. |
| The Last of Us | [The player can linger over the herd until ready to leave.](https://www.escapistmagazine.com/the-last-of-us-most-powerful-moment-is-also-its-quietest/) | [Peter Field says the little delays on the way make the encounter a relief.](https://www.gamesradar.com/the-last-of-us-level-designer-breaks-down-emotional-giraffe-level/) | The dropped ladder frustrates on purpose. I found no report that the wait on the roof failed. | Give the player time after the last task. Once the wrap is open, walking can end the pause. | More obstacles between the fire and her. |
| A Short Hike, seen from above | [After the call this player flew home and told her aunt about the day.](https://mollaboutgames.wordpress.com/2021/03/17/a-short-hikes-long-respite/) The player takes the way down. | [Adam Robinson-Yu wanted a rest at the summit.](https://blog.playstation.com/2021/08/05/crafting-a-tiny-open-world-a-look-behind-the-scenes-at-the-creation-of-a-short-hike/) He designed for people going the other way too. | The writer sometimes forgot the reason for the climb. | Let somebody who keeps moving see an ending too. | A second trip to find the ending. |
| God of War Ragnarök, Ironwood | [The chapter keeps the pair together through a series of tasks.](https://us.millenium.gg/news/28622.html) | The critic reads the long exchanges as time for two strangers to build trust. | [Several players found it dragged on a second visit. Others liked it better once they knew its length.](https://www.reddit.com/r/GodofWarRagnarok/comments/1w36so9) | Obey the stick even as her arms start to open. | Making someone wait out the whole scene again. |
| A hug in a study | [Dueren and colleagues set the length at one, five or ten seconds.](https://research-information.bris.ac.uk/en/publications/the-influence-of-duration-arm-crossing-style-gender-and-emotional/) | They compared the effects of duration and arm position. | People rated the shortest hugs least pleasant. | Give the still player time to see the embrace settle. | Turning a study of physical touch into a timer for a game. |

**Mine.** As on the roof, the first step away should end the moment. As on the mountain, going the other way must still work. Here the fire can keep her company when Taper runs on.

**Mine, three runs and a limit.** Keep the stick free. Try standing, running on and moving for one step while her arms open. Close from the pose reached. If she has held Taper for less than a second, let her try again. Otherwise wait a breath after she closes and fade. Count about 12 seconds only when she is neither opening nor holding. Try the [lead's limit](../GAME.md) of 25 seconds under the wrap. At the limit close first. Check the last possible opening against the clock.

### What I could not verify about the evening

The NME review did not open. I could verify the choice to set off in Spiritfarer. I could not verify who sets the length of its last hug. None of these sources gives us a right length in seconds for our evening.

## Two more signs on the heath

**Mine.** Use the moment of need from Portal and the first approach from Super Mario Bros. above. Give the player time to try alone as in the yard. An open way means 144 clear pixels ahead, about a second at a run. Show Dodge only when a nearby sleeping member of the pack stirs. Neither sign returns after a press. Test the same two early presses on pad and keys, then carry them through the change of place and a save.
