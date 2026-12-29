#!/usr/bin/env python3
"""Brings the engine of Dungeons of Infinity and Beyond over as it is there, so that every improvement of it can come here, too (docs/ENGINE.md).

engine.py take [COMMIT]    puts Beyond's engine, as it is on its `main` or in COMMIT, onto the branch `beyond` as one commit, and says how to go on. That branch
                           holds nothing else and nobody ever changes it by hand. Your checkout stays as it is
engine.py ours [--stat]    what we have changed in it: the difference between that branch and this checkout

Only what our game is built from comes over (FOLDERS), with those of its small tests that need no other part. What only runs the Zelda game stays there, and
so does the file that builds it: ours is a shorter one."""
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SHARED = Path(subprocess.run(['git', '-C', str(ROOT), 'rev-parse', '--path-format=absolute', '--git-common-dir'], stdout=subprocess.PIPE, text=True).stdout.strip())
STORE = SHARED.parent / '.build/beyond.git'  # what has been fetched, one for all checkouts. Nothing of it reaches our own history but the files below
ADDRESS = 'https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond.git'
BRANCH = 'beyond'
FOLDERS = 'core data script sound draw system world view third_party'.split()
DOCUMENTS = 'ARCHITECTURE BODIES HDR PICTURE SYSTEM VIEW WORLD'.split()
FIGURES = '.claude/skills/characters/references/'  # how somebody like Taper is made
ALSO = ['engine/tools/models/hero/', 'game/models/heroes/taper', FIGURES]  # Taper, and the scripts that make her
OURS = [FIGURES + 'this-game.md']  # each of the two games has a page of its own there
# Tests that read models, recordings or scripts of the other game, or use folders that stay there
ELSEWHERE = re.compile(r'#include "(?:tests/)?(?:library_engine|model_pack|recordings|script_library|carved|view_bodies)\.h"|#include "(?:app|library|net|language|catalogue)/'
                       r'|BEYOND_CHECKOUT')


def git(*words, at=ROOT, given=None, env=None):
    """The answer of git, as bytes. Ends the program if something is wrong."""
    done = subprocess.run(['git', '-C', str(at), *words], input=given, stdout=subprocess.PIPE, env=env)
    if done.returncode:
        sys.exit(f'git {" ".join(words[:3])} … did not work.')
    return done.stdout


def line(*words, **settings):
    return git(*words, **settings).decode().strip()


def fetch(commit):
    """The newest state of Beyond, or that of a commit, without its history."""
    if not STORE.exists():
        git('init', '--quiet', '--bare', str(STORE))
    git('fetch', '--quiet', '--no-tags', '--depth', '1', ADDRESS, commit or 'main', at=STORE)
    return line('rev-parse', 'FETCH_HEAD^{commit}', at=STORE)


def known(ref):
    """The commit of a branch or a remote one, or nothing if there is none."""
    return subprocess.run(['git', '-C', str(ROOT), 'rev-parse', '--verify', '--quiet', f'{ref}^{{commit}}'], stdout=subprocess.PIPE, text=True).stdout.strip()


def last_taken():
    """The newest commit of the branch: on GitHub, or here if it has not been pushed yet."""
    here, there = known(f'refs/heads/{BRANCH}'), known(f'refs/remotes/origin/{BRANCH}')
    if here and there and subprocess.run(['git', '-C', str(ROOT), 'merge-base', '--is-ancestor', here, there]).returncode == 0:
        return there
    return here or there


def is_ours(path, text_of, alone):
    """Whether a file comes over."""
    parts = path.split('/')
    if any(path.startswith(also) for also in ALSO):
        return path not in OURS
    if parts[0] != 'engine' or len(parts) < 3:
        return False
    if parts[1] == 'docs':
        return len(parts) == 3 and Path(path).stem in DOCUMENTS
    if parts[1] != 'tests' or len(parts) > 3:
        return parts[1] in FOLDERS
    name = Path(path).stem
    if path.endswith('.h'):
        return not ELSEWHERE.search(text_of(path))
    if not path.endswith('.cpp') or name.split('_')[0] not in FOLDERS:
        return False
    text = text_of(path)
    return not ELSEWHERE.search(text) and (name in alone or bool(re.search(r'^int main\(\) \{', text, re.M)))


def take(commit):
    commit = fetch(commit)
    listed = [entry.split('\t') for entry in line('ls-tree', '-r', commit, 'engine', 'game/models/heroes', FIGURES, at=STORE).splitlines()]
    blobs = {path: about.split()[2] for about, path in listed}
    def text_of(path):
        return git('cat-file', 'blob', blobs[path], at=STORE).decode('utf-8', 'replace').replace('\r\n', '\n')
    # Tests that can be given words, but do without them. Their list stands in the program that runs them there.
    found = re.search(r'^OTHERS = """(.*?)"""', text_of('engine/tools/small_tests.py'), re.M | re.S)
    alone = set(found[1].split()) if found else set()
    chosen = [(about, path) for about, path in listed if is_ours(path, text_of, alone)]

    # Their contents move into our repository, and a tree and a commit are made of them. No checkout is needed for that.
    packed = git('pack-objects', '--quiet', '--stdout', at=STORE, given=''.join(f'{blobs[path]}\n' for _, path in chosen).encode())
    git('unpack-objects', '-q', given=packed)
    index = {**os.environ, 'GIT_INDEX_FILE': str(STORE / 'reclaim-index')}
    git('read-tree', '--empty', env=index)
    git('update-index', '--index-info', given=''.join(f'{about}\t{path}\n' for about, path in chosen).encode(), env=index)
    tree = line('write-tree', env=index)
    before = last_taken()
    if before and line('rev-parse', f'{before}^{{tree}}') == tree:
        git('update-ref', f'refs/heads/{BRANCH}', before)
        return print(f'`{BRANCH}` has the engine of {commit[:10]} already.')
    date = line('show', '-s', '--format=%cs', commit, at=STORE)
    text = f"Beyond's engine as it was on {date}\n\n{ADDRESS.removesuffix('.git')}/commit/{commit}\n"
    made = line('commit-tree', tree, *(['-p', before] if before else []), given=text.encode())
    git('update-ref', f'refs/heads/{BRANCH}', made)
    changed = len(git('diff', '--name-only', before, made).splitlines()) if before else len(chosen)
    print(f'{len(chosen)} files of {commit[:10]} ({date}) are on `{BRANCH}` now, {changed} of them are new or different.\nNext: git push origin {BRANCH} && git merge {BRANCH}')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    does = parser.add_subparsers(dest='does', required=True)
    does.add_parser('take').add_argument('commit', nargs='?', help='of Beyond, its whole number. Without one the newest of `main`')
    does.add_parser('ours').add_argument('--stat', action='store_true', help='only the files, and how much')
    given = parser.parse_args()
    if given.does == 'take':
        return take(given.commit)
    before = line('merge-base', last_taken() or sys.exit(f'There is no `{BRANCH}` here. `git fetch origin` brings it.'), 'HEAD')
    subprocess.run(['git', '-C', str(ROOT), 'diff', *(['--stat'] if given.stat else []), before, '--', 'engine', FIGURES, ':!engine/CMakeLists.txt', *(f':!{name}' for name in OURS)])


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    main()
