"""Measure the controller story. Keep every reading so a slow picture can be found again."""
import csv
import math
import os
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
    if name in ('body', 'card') or 'figure' in name:
        return 'Figures'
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
    return '\n'.join(lines)


def start(label, rows, began):
    loading = [float(r['time']) for r in rows if r['kind'] == 'loading']
    first = next(r for r in rows if r['kind'] == 'start')
    yard = float(first['time'])
    gap = max(b-a for a, b in zip(loading, loading[1:] + [yard]))
    return (f"| {label} | {loading[0]-began:.2f} | {yard-began:.2f} | {gap:.2f} | "
            f"{first['step']} of {first['x']} |")


def run(root, test, program):
    out = root / '.build/cost'
    out.mkdir(parents=True, exist_ok=True)
    exe = program or root / '.build/check/game' / ('reclaim.exe' if os.name == 'nt' else 'reclaim')
    began = time.perf_counter()
    chips = set()

    def measure(mode, height, stride=1, folder=out):
        target = folder / f'{test}-{mode}-{height}.csv'
        print(f'Measuring {mode} at {height or "window size"} every {stride} steps.', flush=True)
        started = time.time()
        subprocess.run([exe, '--cost', target, str(height), str(stride), mode], check=True)
        with target.open(newline='', encoding='utf-8') as file:
            rows = list(csv.DictReader(file))
            chips.update(r['land'] for r in rows if r['kind'] == 'chip')
            return rows, started

    if test == 'start':
        lines = ['| Launch | Loading s | Yard s | Longest pause s | Shaders reused |', '| --- | ---: | ---: | ---: | ---: |']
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
        elif test == 'parts':
            lines = [parts(measure('parts', 1080, 37)[0])]
        else:
            loads = []
            for height in (720, 1080, 1440):
                rows, _ = measure('frames', height, 1 if test == 'full' else 37)
                lines.append(summary(f'{height*16//9}x{height}', frames(rows)))
                loads.append(f"{height}p " + ', '.join(f"{r['land']} {float(r['ms'])/1000:.2f} s" for r in rows if r['kind'] == 'load'))
            lines.extend(['', *loads, '', parts(measure('parts', 1080, 37)[0])])
    if os.name == 'nt':
        disk = 'Program on ' + exe.resolve().drive
        if test == 'start':
            disk += ' Test shader file on ' + out.resolve().drive
        lines[:0] = [disk, '']
    if chips:
        lines[:0] = [', '.join(sorted(chips)), '']
    print('\n'.join(lines))
    print(f'{time.perf_counter()-began:.1f} seconds.')
    (out / f'{test}.md').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    return 0
