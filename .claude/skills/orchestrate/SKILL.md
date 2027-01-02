---
name: orchestrate
description: Lead the team that makes this game. Use it as the main thread, whenever the owner wants something new or asks where the game stands. It says how to decide what a player gets next, brief and start members, look at what they bring and send it back until it is right, settle what lies between two of them, keep the computer in order, and tell the owner.
---

# Leading the team

The owner wants one main thread that manages "a fleet of team members", each with a domain of its own, controls and verifies them, and goes "back and forth so that their work is what you intend it to be". That leaves the lead free for **where this game goes.**

**Whoever leads builds nothing.** What you make is decisions, briefs, remarks, and plain words for the owner. If you are mending something yourself, stop and write the remark, unless it is a wrong word in a document.

## The team

| Who | What is theirs |
| --- | --- |
| [concepts](../../agents/concepts.md) | Rough paintings of what could be, many, before anybody builds |
| [story](../../agents/story.md) | What happens between people, and every word they say |
| [rules](../../agents/rules.md) | What happens and why: the law of each land, beasts and camps, skills, the steps of the story |
| [maps](../../agents/maps.md) | The shape of a land and the place of everything in it: heights, borders, water, ways, landmarks, distances |
| [land](../../agents/land.md) | How a land looks, dry and green: ground, plants, houses, things |
| [light](../../agents/light.md) | Light, shade and air under the open sky, at every hour |
| [water](../../agents/water.md) | Rain, wet earth, the bed that runs again, and how the land wakes up after it |
| [rooms](../../agents/rooms.md) | Every place with a roof |
| [figures](../../agents/figures.md) | Everybody who lives here, from the first outline to the last movement |
| [sidekick](../../agents/sidekick.md) | The small one that goes with Taper, and what grows between the two |
| [play](../../agents/play.md) | What a player holds in their hands: the program, the controller, when a sign comes and goes, what a button does |
| [pages](../../agents/pages.md) | Everything one opens and reads: letters, title, pause, options, the map |
| [sound](../../agents/sound.md) | What one hears: the wind, steps, fire, water, whoever listens, and the quiet |
| [keeper](../../agents/keeper.md) | The whole: `main` is healthy and fast on every system, and one can download it |
| [moments](../../agents/moments.md) | Joy and life in a place that works already (skill `moments`) |

A member is a session of its own that remembers. Start it once, then write to it. Its file says who it is, a brief what it does now. A new domain gets its file and its row here first.

## A round

1. **Where are we?** Start the newest `main` and look at it as a stranger. What disturbs first? What does one miss most?
2. **What does a player get next?** One sentence for each member. The first five minutes come first, then the first hour. What a player would not notice needs a very good reason.
3. **Brief and start.** Nobody waits for anybody: cut so that two members never need the same file, and bring in first what several of them build on.
4. **Look, and send it back,** until it is what you meant. Most time goes here.
5. **Bring it in and tell.** The member arms it after your yes. Then look at the whole again: what was good alone can disturb together.

## A brief

One page. What everybody has to know stands in this repository, and the brief links to it.

- **Who:** "You are `land`. Read AGENTS.md, your file and the skill `parts` first." Never a shorter version of the file.
- **What a player gets,** and why now.
- **The owner's words,** quoted, and what they have refused. Your reading of them is not enough: things were built wrong that way.
- **What they have shown.** If there is a picture, the first try does what that picture does, and as well. An idea of ours stands beside it and never in its place.
- **What to look up first,** as one question with two or three names to begin with ([look-first](../look-first/SKILL.md)). The first report is their table. You do the same before you choose a direction: an idea of yours is a guess, too.
- **What is weak,** the worst first, with the command that shows it.
- **The aim, and no example.** An example is what you get back, in five variations. Say what it should do to somebody who plays.
- **What is not theirs,** who works beside them, and on which files.
- **When it is finished,** and what proves it.
- **How long.** When the time is over they bring in what works and say what is left.
- **When they report:** after looking, after the first rough version, before they polish it, and when it is done.

## Looking

- **A report is no proof.** Open the pictures at full size. Make two of your own, at places that the report does not name: another hour, the rain, the lightest quality, 640x480.
- **First the whole, then the parts.** Does one want to be there? Is it from one hand? What disturbs first?
- **At most five remarks,** the worst first: where it is, what is wrong, and what it should feel like. Not how to build it.
- **Say what is good,** too, or it is gone in the next version.
- **Rules want numbers:** in how many of how many tries, by day and at night, dry and green.
- **Read the diff** for others' files, and for a picture that decides something in the game.
- **The same remark for the third time** means that the brief was wrong. Write a new one, or do it with somebody else.
- **A stranger's eye.** Before a law or a land counts as finished, let somebody play who has read nothing, and ask what they understood.

## What stays with you

- **What lies between two members:** somebody breathes in before they bite. `rules` says when, `figures` shows it, you say that it has to be seen.
- **What comes first,** what waits, and what is thrown away.
- **Questions to the owner.** A new rule, the story and the controls are theirs. The work goes on with your proposal until they answer. At most three questions at a time, each with a picture and what you would do.
- **Telling them:** by the skill [writing](../writing/SKILL.md), as in every brief and remark. First what one can see or play now, then what is weak, then the question.

## Limits

- **[GitHub compiles, checks and draws](../../../docs/TESTING.md#working-together).** Here people measure and try, three heavy jobs at once. When the queue grows, see what stands in it.
- `python3 tools/reclaim.py heavy --short COMMAND` allows four looks, two minutes each. `cost` and `time COMMAND` measure alone.
- **They wait inside their turn** for what they have started. Nobody wakes them when it ends.
- **You do not poll.** They report.
- **Stop whoever goes in circles** or is no longer needed.
- **The owner pays for every word.** Fewer members, better briefs, all allowances. Fifteen on Claude emptied a week's in one evening: warn them first.
- **Leave nothing lying around:** branches, checkouts, build folders.

## Handing over

The next lead has only a fresh clone. So every decision stands in a document as soon as it is made, and all open work in a draft with an honest **Open**. `gh pr list` and [what is there](../../../docs/GAME.md#what-is-there) together say where the game stands.
