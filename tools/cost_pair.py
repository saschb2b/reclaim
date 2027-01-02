"""Two copies of the walk. Only the one whose turn it is draws on the card."""
import contextlib
import csv
import random
import subprocess
import threading
import time
from collections import defaultdict

import places
from cost import frames, summary


def boundary(job):
    for line in job.stdout:
        if line.startswith('turn '):
            return int(line.split()[1])
    if job.wait():
        raise SystemExit('A walk failed. Rebuild both programs with the moving comparison clock.')
    return None


def turns(programs, paths, home, scene):
    # Both programs stop on a pipe before a turn. Release the card only at that boundary.
    with contextlib.ExitStack() as card, contextlib.ExitStack() as running:
        jobs, steps = [], []
        began = None

        def stop():
            for job in jobs:
                job.kill()

        def next_turn():
            nonlocal began
            if began is not None and time.monotonic() - began < 120:
                return
            card.close()
            card.enter_context(places.timing(home))
            began = time.monotonic()
            # Even a broken program must give the card back within three minutes.
            timer = threading.Timer(175, stop)
            timer.start()
            card.callback(timer.join)
            card.callback(timer.cancel)

        for program, path in zip(programs, paths):
            next_turn()
            path.unlink(missing_ok=True)
            job = running.enter_context(subprocess.Popen(
                [program, '--cost', path, '1080', '1', 'pair-' + scene],
                stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True))
            running.callback(job.kill)
            jobs.append(job)
            steps.append(boundary(job))
            if steps[-1] != 0:
                raise SystemExit('Both programs must start at step 0 with the paired clock.')
        first = 0
        while steps != [None, None]:
            if steps[0] != steps[1]:
                raise SystemExit(f'The walks reached different steps {steps}.')
            if steps[0] % 600 == 0:
                print(f'At step {steps[0]}, {"after" if first else "before"} goes first.', flush=True)
            for i in (first, 1 - first):
                next_turn()
                jobs[i].stdin.write('+')
                jobs[i].stdin.flush()
                steps[i] = boundary(jobs[i])
            first = 1 - first


def difference(groups, scale, limit=None):
    """Resample whole pairs of turns. Neighbouring frames share the same load."""
    def mean(sample):
        return scale * sum(total for total, _ in sample) / sum(n for _, n in sample)

    delta = mean(groups)
    if len(groups) < 10:
        if limit is not None:
            return 'Cannot tell on this busy computer. Too few sections for a range.'
        return f'{delta:+.3f}, too few sections for a range'
    rng = random.Random(7)
    samples = sorted(mean(rng.choices(groups, k=len(groups))) for _ in range(2000))
    low, high = samples[49], samples[1949]
    if limit is not None and high - low > limit:
        return (f'Cannot tell on this busy computer. The 95% range runs from {low:+.3f} to {high:+.3f} ms. '
                f'Its width exceeds {limit:g} ms.')
    direction = 'higher' if low > 0 else 'lower' if high < 0 else 'unclear'
    return f'{delta:+.3f} (95% range {low:+.3f} to {high:+.3f}, {direction})'


def report(before, after, limit=0.5):
    def route(rows):
        return [(r['step'], r['land'], r['x'], r['y'], r['rain']) for r in frames(rows)]

    if not frames(before) or route(before) != route(after):
        raise SystemExit('The two programs did not play the same walk.')
    chips = {r['land'] for rows in (before, after) for r in rows if r['kind'] == 'chip'}
    if len(chips) > 1:
        raise SystemExit('The two programs used different graphics cards.')
    arrivals = {r['step'] for rows in (before, after) for r in rows if r['kind'] == 'load'}
    a, b = ([r for r in frames(rows) if r['step'] not in arrivals] for rows in (before, after))
    sections = defaultdict(list)
    for old, new in zip(a, b):
        sections[int(old['step']) // 60].append((float(old['ms']), float(new['ms'])))
    if not sections:
        raise SystemExit('No pictures between arrivals.')
    times, late = [], []
    for group in sections.values():
        times.append((sum(y-x for x, y in group), len(group)))
        late.append((sum((y > 1000/60) - (x > 1000/60) for x, y in group), len(group)))
    change = difference(times, 1, limit)
    if change.startswith('Cannot tell'):
        return change + f' We compared {len(a)} moving pictures in {len(sections)} sections.'
    return '\n'.join([
        f'1920 by 1080, Full, {next(iter(chips), "unknown card")}. First pictures of lands left out.', '',
        '| Walk | Count | Median ms | P99 ms | Worst ms | Where | Over 1/60 s | Median MiB |',
        '| --- | ---: | ---: | ---: | ---: | --- | ---: | ---: |',
        summary('Before', a), summary('After', b), '',
        'After minus before, mean ms per picture ' + change + '.',
        'Change in late pictures per thousand ' + difference(late, 1000) + '.', '',
        f'Paired bootstrap over {len(sections)} sections of up to 60 steps. The range describes this walk on this PC.'
    ])


def compare(root, home, programs, scene, limit):
    out = root / '.build/cost'
    out.mkdir(parents=True, exist_ok=True)
    paths = [out / f'paired-{side}.csv' for side in ('before', 'after')]
    for program in programs:
        if not program.is_file():
            raise SystemExit(f'No such program: {program}')
    (out / 'paired.md').unlink(missing_ok=True)
    print(f'{scene}, moving pictures at Full, 1920 by 1080. We need at least ten sections and a 95% range '
          f'no wider than {limit:g} ms. Otherwise we cannot tell on this busy computer.', flush=True)
    turns(programs, paths, home, scene)
    walks = []
    for path in paths:
        with path.open(newline='', encoding='utf-8') as file:
            walks.append([row for row in csv.DictReader(file) if row['kind'] in ('chip', 'load', 'frame')])
    table = report(*walks, limit=limit)
    print(table)
    (out / 'paired.md').write_text(table + '\n', encoding='utf-8')
    return 0
