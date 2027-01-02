#!/usr/bin/env python3
"""Counts what people say in a script, for the skill `writing`.

    python3 .claude/skills/writing/scripts/count_lines.py docs/TEN-MINUTES.md

A line is written as '> **Name:** words'. A part begins with a heading. The numbers show where to look again, and a scene with good numbers can still be bad.
"""
import re
import statistics
import sys
import textwrap
from pathlib import Path

SHORT, LONG, OFTEN = 4, 12, 3  # words of a short line, words of a whole thought, parts in which a word may not come back
WORDS, LETTERS = 23, 115  # the most that one person may say at once
ROW, ROWS = 32, 4  # letters in a row on the screen, and rows. Long words leave gaps, so a line can need a fifth row with fewer letters.
COMMON = set('''about after again against all always and another any anybody anything are ask back because been before behind being bring but call came can come cannot could did
didn does doesn don done down each even evening ever every everybody everything first for from gave get getting give goes going gone good got had has have haven having hear heard her here
hers herself him himself his how into isn its just keep know last later let like little long look made make many may maybe more morning most much must myself need never next night nobody
not nothing now off old once one only open other our out over own people please put really right said same saw say says see she should since sit some somebody something still such sure
take tell than thank that the their them then there these they thing things think this those though thought through time today together told tomorrow tonight too took two under until
very wait want wanted was way well went were what when where which while who why will with without won word would year yes yesterday yet you your yourself'''.split())


def parts(text):
    """The lines of each part as pairs of a name and what they say. What stands before the first heading is a part without a name."""
    found, now = {}, ''
    for line in text.splitlines():
        if heading := re.match(r'#{2,3} (.+)', line):
            now = heading[1].strip()
        elif said := re.match(r'> \*\*(.+?):\*\* (.+)', line):
            found.setdefault(now, []).append((said[1], said[2].strip()))
    return found


def words(said):
    return re.findall(r"[^\W_]+(?:['’][^\W_]+)*", said)


def measure(lines):
    """How many lines and words, the middle and the longest line, how many of 100 are short, and how many ask."""
    long = [len(words(said)) for _, said in lines]
    return len(lines), sum(long), statistics.median(long), max(long), round(100 * sum(n <= SHORT for n in long) / len(long)), sum(said.endswith('?') for _, said in lines)


def bare(word):
    return re.sub(r"['’].*", '', word.lower())


def stem(word):
    word = bare(word)
    return word[:-1] if len(word) > 3 and word.endswith('s') and not word.endswith('ss') else word


def returning(found):
    """Words that people say in several parts, with the parts, the most frequent first. Names do not count: they stand before a line, or have a capital in the middle of a sentence."""
    every = [line for lines in found.values() for line in lines]
    names = {stem(name) for name, _ in every} | {stem(name) for _, said in every for name in re.findall(r'(?<!^)(?<![.!?]\s)\b[A-Z][^\W\d_]+', said)}
    where = {}
    for part, lines in found.items():
        for word in {stem(word) for _, said in lines for word in words(said) if bare(word) not in COMMON}:
            if len(word) > 2 and word not in COMMON and word not in names:
                where.setdefault(word, []).append(part)
    return sorted(((word, at) for word, at in where.items() if len(at) >= OFTEN), key=lambda one: (-len(one[1]), one[0]))


def remarks(lines):
    """What to look at again in one part. Two or three lines say nothing about a scene."""
    for name, said in lines:
        many, rows = len(words(said)), len(textwrap.wrap(said, ROW))
        if many > WORDS or len(said) > LETTERS or rows > ROWS:
            yield f'{name} says {many} words with {len(said)} letters at once, which need {rows} rows: "{" ".join(said.split()[:5])} ..."'
    count, _, _, longest, short, _ = measure(lines)
    if count < 4:
        return
    if longest < LONG:
        yield f'the longest line has {longest} words, so nobody says a whole thought'
    if short > 50:
        yield f'{short} of 100 lines have {SHORT} words or fewer'
    for name in dict.fromkeys(name for name, _ in lines):
        own = [said for who, said in lines if who == name]
        if len(own) > 2 and all(said.endswith('?') for said in own):
            yield f'{name} only asks'


def report(text):
    found = parts(text)
    if not found:
        return 'Nobody says anything here. A line is written as: > **Name:** words'
    every = [line for lines in found.values() for line in lines]
    rows = ['| | Lines | Words | Middle | Longest | Up to 4 words | Questions |', '| --- | --- | --- | --- | --- | --- | --- |']
    groups = [(part or 'Before the first heading', lines) for part, lines in found.items()] + [('**All**', every)]
    for name in dict.fromkeys(name for name, _ in every):
        groups.append((f'*{name}*', [line for line in every if line[0] == name]))
    for name, lines in groups:
        count, total, middle, longest, short, asks = measure(lines)
        rows.append(f'| {name} | {count} | {total} | {middle:g} | {longest} | {short} of 100 | {asks} |')
    again = [f'- {part or "Before the first heading"}: {remark}' for part, lines in found.items() for remark in remarks(lines)]
    again += [f'- "{word}" comes back in {len(at)} parts: {", ".join(part or "the beginning" for part in at)}' for word, at in returning(found)]
    return '\n'.join(rows + ['', 'Look again at:' if again else 'Nothing to look at again.', *again])


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    sys.stdout.reconfigure(encoding='utf-8')
    for name in sys.argv[1:]:
        print(f'{name}\n\n{report(Path(name).read_text(encoding="utf-8"))}\n')
