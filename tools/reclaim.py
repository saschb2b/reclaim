#!/usr/bin/env python3
"""The one door to what one does here.

reclaim.py check [NAME …]                 runs everything that can be proven on this computer. With names only those tests of the engine and the game
reclaim.py media AREA/topic PICTURE …     makes small JPEGs of pictures, brings them to the branch pr-media, and prints the lines for the text of a request"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MEDIA = 'pr-media'
ABOUT = f"""# Pictures of our pull requests

This branch has nothing else, and nothing here ever changes or goes: the text of a request links a picture by the commit that brought it. `python3 tools/reclaim.py media`
puts them here.
"""
MOST = 12_000_000  # bytes of one picture or film


def git(*words, given=None, env=None, may_fail=False):
    """The answer of git. Ends the program if something is wrong, or gives None if that is fine."""
    done = subprocess.run(['git', '-C', str(ROOT), *words], input=given, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL if may_fail else None, env=env)
    if done.returncode and not may_fail:
        sys.exit(f'git {" ".join(words[:3])} … did not work.')
    return None if done.returncode else done.stdout.decode('utf-8', 'replace').strip()


def place():
    """OWNER/NAME of the repository on GitHub that `origin` is."""
    found = re.search(r'github\.com[:/]([\w.-]+/[\w.-]+?)(?:\.git)?/?$', git('remote', 'get-url', 'origin'))
    return found[1] if found else sys.exit('`origin` is not on GitHub.')


def small(picture, folder):
    """A picture as it is shown: a PNG becomes a JPEG a tenth of its size, everything else stays as it is."""
    if picture.suffix.lower() != '.png':
        return picture
    if not shutil.which('ffmpeg'):
        print(f'There is no ffmpeg here, so {picture.name} goes as it is.')
        return picture
    made = Path(folder, picture.stem + '.jpg')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', str(picture), '-q:v', '3', str(made)], check=True)
    return made


def media(topic, pictures):
    if not re.fullmatch(r'[\w.-]+/[\w.-]+', topic):
        sys.exit('First the branch of the request, AREA/topic, then the pictures.')
    lost = [str(picture) for picture in pictures if not picture.is_file()]
    if lost:
        sys.exit(f'Not there: {", ".join(lost)}')
    with tempfile.TemporaryDirectory() as folder:
        shown = [small(picture, folder) for picture in pictures]
        large = [picture.name for picture in shown if picture.stat().st_size > MOST]
        if large:
            sys.exit(f'Larger than {MOST // 1_000_000} MB, so nobody would wait for it: {", ".join(large)}')
        blobs = {f'prs/{topic}/{picture.name}': git('hash-object', '-w', '--no-filters', str(picture.resolve())) for picture in shown}
        # No checkout is needed: the files go into an index of their own. If somebody else was faster, it is done again on top of theirs.
        for _ in range(3):
            before = git('fetch', '--quiet', 'origin', f'refs/heads/{MEDIA}', may_fail=True) is not None and git('rev-parse', 'FETCH_HEAD')
            env = {**os.environ, 'GIT_INDEX_FILE': str(Path(folder, 'index'))}
            git('read-tree', before or '--empty', env=env)
            if not before:
                blobs['README.md'] = git('hash-object', '-w', '--stdin', given=ABOUT.encode())
            git('update-index', '--add', '--index-info', given=''.join(f'100644 {blob}\t{path}\n' for path, blob in blobs.items()).encode(), env=env)
            tree = git('write-tree', env=env)
            if before and git('rev-parse', f'{before}^{{tree}}') == tree:
                commit = before
                break
            commit = git('commit-tree', tree, *(['-p', before] if before else []), given=f'Pictures for {topic}\n'.encode())
            if git('push', '--quiet', 'origin', f'{commit}:refs/heads/{MEDIA}', may_fail=True) is not None:
                break
        else:
            sys.exit(f'`{MEDIA}` could not be pushed. `git push origin {commit}:refs/heads/{MEDIA}` says why.')
    for picture in shown:
        print(f'![What one sees](https://raw.githubusercontent.com/{place()}/{commit}/prs/{topic}/{picture.name})')


def build(*targets):
    """Builds these into .build/check. Gives that folder, or None if this computer lacks something for it."""
    folder = ROOT / '.build/check'
    lacks = [name for name in ('cmake', 'ninja', 'ctest') if not shutil.which(name)] + ([] if any(map(shutil.which, ('c++', 'g++', 'clang++'))) else ['a C++ compiler'])
    if lacks:
        return print(f'NOT BUILT: {" and ".join(lacks)} missing here. docs/ENGINE.md says what is needed.')
    jobs = os.environ.get('CMAKE_BUILD_PARALLEL_LEVEL') or str(max((os.cpu_count() or 2) * 2 // 3, 1))  # and somebody can still work beside it
    if not (folder / 'build.ninja').exists():
        subprocess.run(['cmake', '-S', str(ROOT), '-B', str(folder), '-G', 'Ninja'], check=True)
    if subprocess.run(['ninja', '-C', str(folder), '-j', jobs, *targets]).returncode:
        sys.exit('It cannot be built.')
    return folder


def check(names):
    """The answer is 0 if everything is right."""
    wrong = 0
    if not names:
        print('The tools and the documents', flush=True)
        wrong = subprocess.run([sys.executable, '-m', 'unittest', 'discover'], cwd=ROOT).returncode
    print('The engine and the game', flush=True)
    folder = build('all', 'engine_tests')
    if folder:
        only = ['-R', f'^({"|".join(names)})'] if names else []
        wrong |= subprocess.run(['ctest', '--test-dir', str(folder), '--output-on-failure', '--no-tests=error', '--timeout', '600', '-j', '6', *only]).returncode
    return wrong


def arguments():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    does = parser.add_subparsers(dest='does', required=True)
    does.add_parser('check').add_argument('names', nargs='*')
    shows = does.add_parser('media')
    shows.add_argument('topic')
    shows.add_argument('pictures', nargs='+', type=Path)
    return parser


def main(words=None):
    given = arguments().parse_args(words)
    if given.does == 'media':
        return media(given.topic, given.pictures)
    return check(given.names)


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    sys.exit(main())
