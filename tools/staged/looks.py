"""Several pictures in one short turn: looks.py PROGRAM LIST. Each line of LIST: NAME key=value ...  A name that is there already is left out."""
import os, subprocess, sys, time
from pathlib import Path
root = Path.cwd()
program, wanted = Path(sys.argv[1]).resolve(), Path(sys.argv[2])
out = root / '.build/shots/her-house'; out.mkdir(parents=True, exist_ok=True)
env = dict(os.environ, RECLAIM_FILES=str(root / 'game'))
began = time.time()
for line in wanted.read_text().splitlines():
    words = line.split()
    if not words or words[0].startswith('#'): continue
    name, *keys = words
    quality = next((k[2:] for k in keys if k.startswith('q=')), '2')
    to = out / f'{name}.png'
    if to.exists(): print('there already:', name); continue
    env['RECLAIM_KEPT'] = str(root / f'.build/kept-{program.parent.name}-{quality}.bin')
    t = time.time()
    done = subprocess.run([str(program), str(to), *keys], env=env, capture_output=True, text=True)
    last = [l for l in done.stdout.splitlines() if 'she is' in l or 'pictures' in l or 'cannot' in l or 'window' in l]
    print(f'{name}: {time.time() - t:.1f} s, code {done.returncode}, {"; ".join(last)}', flush=True)
print(f'all {time.time() - began:.0f} s')
