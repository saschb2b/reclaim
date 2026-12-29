"""Ten seconds of the real game: film.py PROGRAM NAME key=value ...  The pictures come from the picture program, two steps of the rules apart, 30 in a second.
It also writes a sheet of twelve of them, so that one can judge the movement at a glance. `half=1` draws only every fourth step at half the size, for a quick look."""
import os, shutil, subprocess, sys, time
from pathlib import Path
from PIL import Image, ImageDraw
root = Path.cwd()
program, name, *keys = sys.argv[1:]
program = Path(program).resolve()
given = dict(k.split('=', 1) for k in keys)
half = given.pop('half', '0') == '1'
given_mb = given.pop('mb', '11')
given.setdefault('q', '3'), given.setdefault('wide', '1920'), given.setdefault('high', '1080'), given.setdefault('more', '300'), given.setdefault('every', '2')
if half:
    given.update(wide='1280', high='720', every='4', more=str(int(given['more']) // 2))
frames = root / '.build/frames' / name
if frames.exists(): shutil.rmtree(frames)
frames.mkdir(parents=True)
out = root / '.build/shots/her-house'
env = dict(os.environ, RECLAIM_FILES=str(root / 'game'), RECLAIM_KEPT=str(root / f'.build/kept-{program.parent.name}-{given["q"]}.bin'))
t = time.time()
done = subprocess.run([str(program), str(frames / 'f.png'), *(f'{k}={v}' for k, v in given.items())], env=env, capture_output=True, text=True)
print(f'{name}: pictures in {time.time() - t:.0f} s, code {done.returncode}')
print('\n'.join(l for l in done.stdout.splitlines() if 'she is' in l or 'pictures' in l or 'cannot' in l or 'window' in l), done.stderr[-300:])
all_ = sorted(frames.glob('f-*.png'), key=lambda p: int(p.stem.split('-')[1]))
if not all_: sys.exit(1)
rate = 60 / int(given['every'])
t = time.time()
film = out / f'{name}.mp4'
size = float(given_mb)
take = ['ffmpeg', '-y', '-loglevel', 'error', '-framerate', str(rate), '-i', str(frames / 'f-%d.png'), '-c:v', 'libx264', '-preset', 'medium', '-pix_fmt', 'yuv420p']
bits = ['-b:v', f'{size * 8000 / (len(all_) / rate):.0f}k', '-passlogfile', str(frames / 'pass')]
subprocess.run([*take, *bits, '-pass', '1', '-an', '-f', 'null', '-'], check=True)
subprocess.run([*take, *bits, '-pass', '2', '-movflags', '+faststart', str(film)], check=True)
print(f'film in {time.time() - t:.0f} s, {film.stat().st_size / 1e6:.1f} MB, {len(all_) / rate:.1f} seconds')
count, wide = 12, 640
picked = [all_[round(i * (len(all_) - 1) / (count - 1))] for i in range(count)]
high = round(wide * int(given['high']) / int(given['wide']))
sheet = Image.new('RGB', (wide * 3, high * 4))
for i, p in enumerate(picked):
    picture = Image.open(p).convert('RGB').resize((wide, high), Image.LANCZOS)
    ImageDraw.Draw(picture).text((8, 6), f'{(int(p.stem.split("-")[1]) - 1) / rate:.1f} s', fill=(255, 255, 255))
    sheet.paste(picture, (i % 3 * wide, i // 3 * high))
sheet.save(out / f'{name}-sheet.png')
