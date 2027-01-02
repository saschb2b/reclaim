---
name: parts
description: Work on this game as one of several. Use it when a lead has started you with a brief, when somebody else works beside you in this repository, and to see what is open, what waits and what is stuck.
---

# One of several

The lead decides what is made and looks at it. You make it, and you bring it in. How the lead does that is in the skill `orchestrate`.

- **Your files are yours, those of others are theirs.** If you need something small in theirs, change little and bring it in soon. If you need something large, ask them or the lead. New things go into new files.
- **You look first** (skill [look-first](../look-first/SKILL.md)). On a new topic your first report is what others did, why, and what it changes here. Nothing is built before that.
- **The rules and the picture are two topics.** The rules can be proven without a picture, and the picture only shows them.
- **If you have a file in `.claude/agents/`,** it says who you are. Read it as your order.
- **You need a sentence for the game?** Ask `story`. Until you have it, put in a plain one and mark it as a placeholder.

## On a shared computer

Builds and checks use [the shared queue](../../../docs/TESTING.md#working-together) as needed. For a picture, `python3 tools/reclaim.py build --github shot` is enough.
Run `python3 tools/reclaim.py check NAME …` for what your change touches. [The whole check runs on GitHub](../../../docs/TESTING.md#the-whole-check), also for a draft: here it would hold a place that somebody needs for a picture. Never clean another checkout.
Draw the pictures inside the queue, and [only of what you have changed](../../../docs/TESTING.md#working-together). Encode the film outside it with `-threads 4`.
Do not download programs. Build them here or let GitHub build them. Keep anything that is not ours out of the shared folder.

## Every piece is a pull request

From its first commit, in the shape of [docs/PULL-REQUESTS.md](../../../docs/PULL-REQUESTS.md#from-the-first-commit-to-the-merge). There is no other list of what is open. In Beyond three hundred branches once lay on one PC, with finished work forgotten on some.

```sh
git fetch origin && git worktree add .build/w/wind -b heath/wind origin/main        # AREA/topic
git add FILES && git commit -m "What is better now" && git push -u origin HEAD
gh pr create --draft --title "What a player will notice" --body-file DRAFT.md
git fetch origin && git merge origin/main && python3 tools/reclaim.py check NAME    # when it is finished
gh pr ready && gh pr merge --auto --merge --match-head-commit $(git rev-parse HEAD)
```

- **Draft:** you work on it. Push after every step. **Open** says what is still missing.
- **The lead's yes comes first** for a new look, a new body and a new rule. Everything else you arm yourself as soon as it is proved.
- **Ready and armed in one step,** by its maker. Look again after ten minutes. A red check is the maker's until it has merged.
- **Label `owner`** if only the owner can go on, with one question. **Label `stuck`** as soon as you know it, with the reason.
- **Small and soon.** What takes more than a day goes in piece by piece, switched off until it is whole.
- **What nobody wants any more** is closed with one sentence why, and its branch goes.

## Always on the newest state

- **`main` is the one state:** merge it before each picture and each proof. Only a proof stands still, while two states are compared.
- **Before you begin:** `gh pr list --search WORD` and `git log --oneline origin/main -- FILE` say whether somebody has it already.
- **Two requests meet in a file:** the first that is ready goes in, the other merges `main` and keeps what both wanted.
- **GitHub checks each request alone.** What breaks only together shows in the checks of `main`. Whoever merged last mends it before anything else.

## Report

- **After looking, after the first rough version,** before you polish it, and when it is done. If you are stuck, at once.
- **The result first,** by the skill [writing](../writing/SKILL.md), in five lines or fewer: what one can see or do now, what is weak, what you did not try. Then the paths of the pictures, whole and at full size, and the link of the request.
- **Your own doubts are worth more than praise.** The lead finds the weak place anyway.
- **What you had to find out** and the next one would have to find out again goes into a document, not into the report.
- **Never end your turn while a job of yours still runs.** Nobody wakes you when it ends. Wait for it.
