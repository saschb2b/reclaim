---
name: parts
description: Work on this game with several agents at once. Use it before starting more than one agent, when you are one part of something larger, to review what a part reports, and to see what is open, what waits and what is stuck.
---

# Several agents at once

The coordinator cuts and reviews, the maker brings it in.

## Cut

- **One topic, one owner, one checkout, one brief.** Topics that need the same files all the time are one topic.
- **Each file has one owner.** Others change little in it and bring that in soon. New things go into new files.
- **The rules and the picture are two topics.** The rules come first: they can be proven without a picture, and the picture only shows them.
- **One part keeps the whole healthy:** the tests, the cost of all topics together, the documents.
- **The order of a player:** the first five minutes come first.
- **A body is a topic of its own:** one figure, from its first outline to its last movement.

**A brief has** what the owner wants, in their words, what is weak, the worst first, with the commands that show it, what was refused, which files are its own, who works beside it, and what finished means. What everybody has to know does not stand in a brief but in the repository, and the brief links to it.


## Every piece is a pull request

From its first commit, in the shape of [docs/PULL-REQUESTS.md](../../../docs/PULL-REQUESTS.md#from-the-first-commit-to-the-merge). There is no other list of what is open. In Beyond three hundred branches once lay on one PC, with finished work forgotten on some.

```sh
git fetch origin && git worktree add .build/w/wind -b heath/wind origin/main        # AREA/topic
git add FILES && git commit -m "What is better now" && git push -u origin HEAD
gh pr create --draft --title "What a player will notice" --body-file DRAFT.md
git fetch origin && git merge origin/main && python3 tools/reclaim.py check         # when it is finished
gh pr ready && gh pr merge --auto --merge --match-head-commit $(git rev-parse HEAD)
```

- **Draft:** you work on it. Push after every step. **Open** says what is still missing.
- **Ready and armed in one step,** by its maker, as soon as it is proved. A red check is the maker's until it has merged.
- **Label `owner`** if only the owner can go on, with one question. **Label `stuck`** as soon as you know it, with the reason.
- **Small and soon.** What takes more than a day goes in piece by piece, switched off until it is whole.
- **What nobody wants any more** is closed with one sentence why, and its branch goes.

## Always on the newest state

- **`main` is the one state:** merge it before each picture and each proof. Only a proof stands still, while two states are compared.
- **Before you begin:** `gh pr list --search WORD` and `git log --oneline origin/main -- FILE` say whether somebody has it already.
- **Two requests meet in a file:** the first that is ready goes in, the other merges `main` and keeps what both wanted.

## Review

- A report is no proof. Open the pictures at full size, and make your own at places that it does not name: another corner of the land, night, 640x480, the lightest quality.
- Read the diff for files that are not its own, and for anything that lets the picture decide something in the game.
- Remarks stand in the request, the worst first, with place and commit.

## The whole

- **GitHub checks each request alone.** What breaks only together shows in the checks of `main`. Whoever merged last mends it before anything else.
- **Now and then the list,** `gh pr list`: finished and not armed, a draft older than a day, a red check.
