---
name: writing
description: Write, revise or judge anything that somebody will read. That is what people in the game say, a scene, the story of a land, names, hints and buttons, and also the pages of this repository, requests, and messages to the owner and the team. Use it before a scene or a chapter is planned, to show a story in pictures (a storyboard), before a line goes into the code, when a text sounds clever or made by a machine, when neat links between things pile up, and to find out whether people have understood a scene.
---

# Writing

On 1 January 2027 the owner said about our texts: "It still feels very inhumane in the way you write. You try to make jokes and small connections, but it's not how a good story writer would write or how good stories in games are made." This skill says how we write instead. The reasons stand in [what others do, and what was wrong with ours](../../../docs/research/writing.md).

We write two kinds of text. Decide first which one yours is.

## Plain text

These are pages, requests, messages, hints, buttons and options. Somebody wants to know, decide or do something.

- **The most important thing comes first:** the result, the question, or what the button does.
- **Write it as you would say it** to a colleague beside you, in whole sentences and common words, with one thought in each. Split a sentence that has more than 25 words.
- **Say what is missing** and what you do not know in the same plain way.
- **Leave out** jokes, comparisons, sentences that only sound good, and a last line that repeats what was just said.

When you are finished, read the last sentence of each paragraph. If nothing is lost without it, take it out.

## What people in the game say and do

### The tone

It is the same in every land. People here work outdoors and have known each other for years. They talk warmly and plainly. They ask what they want to know, and they get an answer. They say so when they are tired, worried, cross or glad. When somebody has died, they say that they are sorry and ask what they can do. Now and then they laugh about each other, as friends do.

### How a scene is made

1. **Find out what is true.** Look for three real accounts of such a situation: what people said, what they did, what they were sorry about later. If the owner wants to tell something of their own, it comes first. It stays out of this public repository until they agree.
2. **Say what the player does in it, and what is different afterwards,** in one sentence each. If nothing is different, we do not need the scene.
3. **Answer four questions for each person.** What do they want from the other one now? What happens if they do not get it? Why today? What do they not say, and why?
4. **Write it long,** in a file that you throw away afterwards. Everybody says straight out what they want, know and feel, in whole sentences. Nobody is funny yet.
5. **Take out** what the player can see or knows already. Leave the other sentences whole. At least one thing that matters is still said straight out.
6. **Draw it** as [a storyboard](references/storyboard.md) of four to eight rough pictures. Then take out each line that a picture says already.
7. **Read it aloud,** first all of it, then the lines of each person alone.
8. **Count, have it told back, and let `story` compare it with [the people](../../../docs/PEOPLE.md).** [How](#does-it-work) stands below.
9. **Give it to the owner,** the pictures and the words together. They decide.

Steps 2 to 5 have [a page to fill in, with an example](references/scene.md). A scene that the whole game rests on is written twice, by a Claude and by a Codex. Neither sees the other's version, because each program has habits of its own. The lead chooses.

### The lines

- **A question gets an answer.** Whoever does not want to answer says so or changes the subject. That happens once in a scene, and for a reason.
- **People say what they want.** "Let me sit a bit. I've been up since five."
- **Lines are as long as they have to be.** Some have three words and some have twenty. None is shortened to sound dry. The most is 23 words or 115 letters, which fill four rows on the screen. While the player creeps, runs or fights, one row is the most.
- **One joke in a scene is enough.** Somebody makes it for a reason, to cheer the other one up or to change the subject. The other one does not have to be funny, too.
- **Ordinary things are said:** hello, thank you, have you eaten, mind the step.
- **Most things are only things.** In each chapter, which is all scenes in one place, one of them may come back and mean more than before, and nobody points at it. Places and people do not count.
- **Nobody is a trick of speech.** People differ in what they want, what they know and what they worry about.
- **Nobody explains what it means,** and the last line does not round it off.
- **What happens between the lines is plain text.** Say what one sees and what the player does, so that somebody who does not know the game can follow.

### The whole story

- One can tell it in one sentence, and whoever hears it has a question.
- In each chapter something gets worse for somebody, and it cannot be undone.
- Somebody wants the opposite of what Taper wants, and has a good reason.
- Taper makes a mistake that costs something.
- Other people have matters of their own that have nothing to do with hers.
- Something stays open. The end is something that happens.

## Does it work?

1. **Count:** `python3 .claude/skills/writing/scripts/count_lines.py PAGE` shows for each part of a script how long the lines are, how often somebody asks, and which words keep coming back. The numbers show where to look again. A scene with good numbers can still be bad.
2. **Have it told back.** Three readers who know nothing else say what happened, who the people are and what each of them wants. If two of them miss something, the scene is at fault.
3. **Ask people.** Whoever has played it answers [six statements](references/measure.md#the-six-statements) from 1 to 7.

The words for the readers and the numbers to compare with are on [this page](references/measure.md). Do not ask a program whether a scene is good or moving. In two studies their answers had nothing to do with what experts said.

## When it sounds wrong

Look for the cause in this order: what each person wants, what is true about the situation, then the words. In our case new words alone have never helped. [Our own sentences, with better ones beside them](references/tells.md), show what to look for.

## Who keeps it

- `story` writes the scenes and keeps [the page about the people](../../../docs/PEOPLE.md). Everybody else who needs a line asks them.
- A line stands in one script under `docs/` and in one file of the code, with the name of its speaker. Whoever changes one changes both.
- When the owner says that something sounds wrong, or right, it goes onto [the page with the sentences](references/tells.md) in the same change.
