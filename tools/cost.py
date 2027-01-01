"""Measure the controller story. Keep every reading so a slow picture can be found again."""
import csv
import math
import os
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
from collections import defaultdict
from pathlib import Path


def frames(rows):
    return [r for r in rows if r['kind'] == 'frame']


def distribution(pictures):
    ordered = sorted(pictures, key=lambda r: float(r['ms']))
    if not ordered:
        sys.exit('No pictures were measured.')
    ms = [float(r['ms']) for r in ordered]
    return statistics.median(ms), ms[math.ceil(0.99 * len(ms)) - 1], ordered[-1]


def summary(label, pictures):
    middle, slow, worst = distribution(pictures)
    memory = statistics.median(float(r['mib']) for r in pictures)
    missed = sum(float(r['ms']) > 1000/60 for r in pictures)
    place = f"{worst['land']} {worst['x']},{worst['y']} step {worst['step']}"
    return (f"| {label} | {len(pictures)} | {middle:.2f} | {slow:.2f} | {float(worst['ms']):.2f} | "
            f"{place} | {missed} | {memory:.1f} |")


def pauses(label, rows):
    arrivals = {r['step'] for r in rows if r['kind'] == 'load'}
    play = [r for r in frames(rows) if r['step'] not in arrivals]
    if not play:
        return f'{label} has no pictures between loads.'
    worst = max(play, key=lambda r: float(r['ms']))
    late = sum(float(r['ms']) > 1000/60 for r in play)
    first = [f"{r['land']} at {r['step']}" for r in rows if r['kind'] == 'late' and r['step'] not in arrivals]
    note = ' Shaders prepared during play include ' + ', '.join(first) + '.' if first else ''
    return (f"{label} late pictures away from arrivals: {late}. Worst was {float(worst['ms']):.2f} ms "
            f"in {worst['land']} at {worst['x']},{worst['y']} on step {worst['step']}.{note}")


def part(name):
    if name.startswith(('shade', 'shadow')):
        return 'Shadows'
    if name.startswith(('light', 'glow', 'bright light', 'shaft', 'spread light', 'body of light')):
        return 'Light'
    if name.startswith(('lake', 'mirrored', 'shore', 'silt', 'threads of water', 'wide shore', 'fall', 'drain')):
        return 'Water'
    if name.startswith(('meadow', 'blades')):
        return 'Plants'
    if name.startswith(('plant', 'leaves')):
        return 'Trees and bushes'
    if name.startswith(('relief', 'storey', 'back', 'what lies around')):
        return 'Ground and walls'
    if name in ('body', 'card') or 'figure' in name or 'living' in name or name.startswith('hero'):
        return 'Figures'
    if name in ('air', 'fog', 'mist'):
        return 'Air and fog'
    if name == 'rain':
        return 'Rain'
    if name == 'Round':
        return 'Words'
    return 'Other'


def parts(rows):
    times = defaultdict(lambda: defaultdict(float))
    for row in rows:
        if row['kind'] == 'shader':
            times[row['step']][part(row['land'])] += float(row['ms'])
    if not times or times.keys() != {r['step'] for r in frames(rows)}:
        return 'The chip did not give a complete set of timestamps.'
    lines = ['| Part | Pictures using it | Mean ms when used | Mean ms over all |', '| --- | ---: | ---: | ---: |']
    for name in sorted({key for picture in times.values() for key in picture}):
        used = [picture[name] for picture in times.values() if name in picture]
        lines.append(f'| {name} | {len(used)} | {statistics.mean(used):.3f} | {sum(used)/len(times):.3f} |')
    arrivals = {r['step'] for r in rows if r['kind'] == 'load'}
    play = [dict(ms=sum(group.values())) for step, group in times.items() if step not in arrivals]
    if play:
        median, slow, _ = distribution(play)
        lines.extend(['', f'Chip time between arrivals was {median:.3f} ms at the median and {slow:.3f} ms at P99.'])
    return '\n'.join(lines)


def stages(rows):
    """Keep the wait for the first picture of each land out of the cost of walking."""
    arrivals = {r['step'] for r in rows if r['kind'] == 'load'}
    times = defaultdict(list)
    for r in rows:
        if r['kind'] == 'stage' and r['step'] not in arrivals:
            times[r['land']].append(r)
    lines = ['| Stage | Elapsed ms | In driver calls ms | Main thread CPU ms |', '| --- | ---: | ---: | ---: |']
    for name, group in times.items():
        wall, driver, cpu = [statistics.mean(float(r[k]) for r in group) for k in ('ms', 'driver_ms', 'cpu_ms')]
        use = f'{cpu:.3f}' if cpu >= 0 else 'unknown'
        lines.append(f'| {name} | {wall:.3f} | {driver:.3f} | {use} |')
    return '\n'.join(lines)


def start(label, rows, began):
    loading = [float(r['time']) for r in rows if r['kind'] == 'loading']
    first = next(r for r in rows if r['kind'] == 'start')
    yard = float(first['time'])
    gap = max(b-a for a, b in zip(loading, loading[1:] + [yard]))
    notice = any(r.get('land') == 'notice' for r in rows if r['kind'] == 'loading')
    second = f'{loading[1]-began:.2f}' if len(loading) > 1 else '-'
    return (f"| {label} | {loading[0]-began:.2f} | {second} | {yard-began:.2f} | {gap*1000:.1f} | "
            f"{first['step']} of {first['x']} | {'yes' if notice else 'no'} |")


def run(root, test, program):
    out = root / '.build/cost'
    out.mkdir(parents=True, exist_ok=True)
    exe = program or root / '.build/check/game' / ('reclaim.exe' if os.name == 'nt' else 'reclaim')
    began = time.perf_counter()
    chips = set()

    def measure(mode, height, stride=1, folder=out, quality=None, launch=exe, name=''):
        extra = [] if quality is None else [str(quality)]
        suffix = '' if quality is None else f'-q{quality}'
        target = folder / f'{test}-{mode}-{height}{suffix}{name}.csv'
        print(f'Measuring {mode} at {height or "window size"} every {stride} steps.', flush=True)
        started = time.time()
        subprocess.run([launch, '--cost', target, str(height), str(stride), mode, *extra], check=True)
        with target.open(newline='', encoding='utf-8') as file:
            rows = list(csv.DictReader(file))
            chips.update(r['land'] for r in rows if r['kind'] == 'chip')
            return rows, started

    if test in ('start', 'fresh'):
        lines = ['| Launch | Loading s | Second picture s | Yard s | Longest pause ms | Shaders reused | First start line |',
                 '| --- | ---: | ---: | ---: | ---: | ---: | --- |']
        if test == 'fresh':
            for number in (1, 2):
                with tempfile.TemporaryDirectory(dir=out.resolve()) as folder:
                    launch = shutil.copy2(exe, Path(folder) / exe.name)
                    for label in ('First', 'Repeat'):
                        rows, when = measure('start', 0, launch=launch, name=f'-{number}-{label}')
                        lines.append(start(f'{number} {label}', rows, when))
        else:
            with tempfile.TemporaryDirectory(dir=out) as folder:
                for label, mode in [('As shipped', 'start'), ('Empty', 'kept'), ('Repeat', 'kept')]:
                    rows, when = measure(mode, 0, folder=Path(folder))
                    lines.append(start(label, rows, when))
    else:
        lines = ['| Picture | Count | Median ms | P99 ms | Worst ms | Where | Over 1/60 s | Median MiB |',
                 '| --- | ---: | ---: | ---: | ---: | --- | ---: | ---: |']
        if test == 'soak':
            rows, _ = measure(test, 1080)
            pictures = frames(rows)
            first, last = (float(pictures[i]['time']) for i in (0, -1))
            if last - first < 600:
                sys.exit('The ten minutes did not finish.')
            lines.append(summary('First minute', [r for r in pictures if float(r['time']) < first + 60]))
            lines.append(summary('Last minute', [r for r in pictures if float(r['time']) > last - 60]))
        elif test == 'qualities':
            details = []
            for q, name in enumerate(('Smallest', 'Light', 'Full', 'Best')):
                rows, _ = measure('frames', 720, 37, quality=q)
                lines.append(summary(name, frames(rows)))
                detail = parts(measure('parts', 720, 37, quality=q)[0])
                details.extend(['', name, '', stages(rows), '', detail])
            lines.extend(details)
        elif test == 'parts':
            lines = [parts(measure('parts', 1080, 37)[0])]
        else:
            loads, late = [], []
            processor = ''
            for height in (720, 1080, 1440):
                rows, _ = measure('frames', height, 1 if test == 'full' else 37)
                lines.append(summary(f'{height*16//9}x{height}', frames(rows)))
                late.append(pauses(f'{height}p', rows))
                if height == 1080:
                    processor = stages(rows)
                loads.append(f"{height}p " + ', '.join(f"{r['land']} {float(r['ms'])/1000:.2f} s" for r in rows if r['kind'] == 'load'))
            lines.extend(['', *loads, '', *late, '', processor, '', parts(measure('parts', 1080, 37)[0])])
    if os.name == 'nt':
        disk = 'Program on ' + (out if test == 'fresh' else exe).resolve().drive
        if test == 'start':
            disk += ' Test shader file on ' + out.resolve().drive
        lines[:0] = [disk, '']
    if chips:
        lines[:0] = [', '.join(sorted(chips)), '']
    print('\n'.join(lines))
    print(f'{time.perf_counter()-began:.1f} seconds.')
    (out / f'{test}.md').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    return 0
