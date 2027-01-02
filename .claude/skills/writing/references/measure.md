# How we find out whether a scene works

## 1. Count

```sh
python3 .claude/skills/writing/scripts/count_lines.py docs/TEN-MINUTES.md
```

It reads every line that is written as `> **Name:** words`, for each part of the page and for each person.

| | Middle line | Longest line | Lines with up to 4 words |
| --- | --- | --- | --- |
| The Last of Us, the father comes home | 5 words | 35 words | not counted |
| The Last of Us, the scene after it | 6 words | 18 words | not counted |
| Our first version of the opening | 3 words | 7 words | 70 of 100 |

These are two scenes of one game, so they are an example and no rule. Look again at a scene:

- if its longest line has fewer than twelve words, because then nobody says a whole thought;
- if more than half of its lines have four words or fewer;
- if one person only asks;
- if somebody says more than 23 words or 115 letters at once, because that is what fits into four rows on the screen;
- if the same word comes back in three parts or more, and it is not a name. Is it there because people would say it, or because we like the link? Places do not count, since people talk about where they are.

Mark the jokes by hand. More than one in a scene is too many, and so are two in a row.

## 2. Have it told back

Three readers get the scene and nothing else. They are fresh agents, one of them a Codex, and a person whenever there is one. Give them these words:

> Here is a scene from a game. You know nothing else about it, and it is not finished. Read it once. Then answer without looking back.
>
> 1. Tell me what happened, in three sentences.
> 2. Who are these people to each other? Which line tells you?
> 3. What does each of them want in this scene? If you cannot tell, say so.
> 4. What did somebody not say?
> 5. What do you want to know now?
> 6. Was there a place where you stopped or had to read again?
>
> Do not say whether it is good, and do not make suggestions.

Before you ask, write down what they should be able to say. If two of the three miss it, or if their answers differ, the scene is unclear. Do not argue with the reader, and do not explain. If all of them say that nothing is open, the scene gives no reason to go on.

If you have two versions, give each reader only one of them, and do not say that there is another.

## 3. Ask people

### The six statements

They come from [research about stories](https://www.psychologie.uni-wuerzburg.de/fileadmin/06020400/user_upload/Richter/Appel__Gnambs__Richter____Green_-_TS-SF_-_PREPRINT.pdf) that draw people in. Somebody who has played answers each of them from 1 (not at all) to 7 (very much):

1. I could picture myself in the scene of the events described in the narrative.
2. I was mentally involved in the narrative while reading it.
3. I wanted to learn how the narrative ended.
4. The narrative affected me emotionally.
5. While reading the narrative I had a vivid image of Gran.
6. While reading the narrative I had a vivid image of Taper.

Say "playing" in place of "reading". Write down the version, the day and how many people answered. Compare two versions of our own game with each other, and never with the numbers of somebody else.

Then ask them to tell the story back, in their own words. The makers of Portal did it after every test.

## 4. The owner

They see a scene before it is built, as plain text, and again when it can be played. Show the old version beside the new one. Ask one question: do these sound like people? What they say goes onto [the page with the sentences](tells.md).
