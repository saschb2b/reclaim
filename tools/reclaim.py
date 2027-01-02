#!/usr/bin/env python3
"""The one door to what one does here.

reclaim.py check [NAME …]                 checks the changes, all with check all, or the named tests. Try rules, engine or view_wind
reclaim.py build TARGET …                 builds only shot, reclaim, trace, rules or hear
reclaim.py build --github TARGET …        GitHub builds what you have pushed, and it comes here in three minutes. Nobody waits for a place. --of origin/main brings the one from before your change
reclaim.py draw FOLDER 'shot noon.png clock=0.5 x=300 y=760' … GitHub draws these pictures of what you have pushed, and they come into FOLDER. Nobody waits for the graphics card. --of origin/main draws them as they were before
reclaim.py heavy COMMAND …                waits for one of three places before running a command
reclaim.py heavy --short COMMAND …        one of four looks of at most two minutes. --short --first passes everybody who waits, for a picture that the owner waits for
reclaim.py time COMMAND ?                 time one pair on the graphics card for up to three minutes
reclaim.py cost --compare BEFORE AFTER [yard|heath|dry|awake|lake] [--limit MS]
reclaim.py cost [quick|full|start|fresh|soak|parts|qualities] measures the wait, pictures and memory
reclaim.py sheet OUT.png x=… y=… [WORD …]   one sheet of a place, with what can be counted. --quick only by day, --pictures FILE … for pictures that are there
reclaim.py find SOURCE WORDS …            looks for pictures on the web and lays them on one numbered sheet. Without words it names the sources
reclaim.py find SOURCE WORDS … --take 3 7 brings these two of them in full size
reclaim.py clean                          removes the engine test programs from this checkout
reclaim.py media AREA/topic PICTURE …     makes small JPEGs of pictures, brings them to the branch pr-media, and prints the lines for the text of a request"""
import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MEDIA = 'pr-media'
PROGRAMS = ('shot', 'small_walk', 'reclaim', 'trace', 'hear', 'edge')  # what takes pictures, films or measurements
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


def arguments():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    does = parser.add_subparsers(dest='does', required=True)
    does.add_parser('check').add_argument('names', nargs='*')
    build = does.add_parser('build')
    build.add_argument('--github', action='store_true', help='bring the programs of a pushed commit from GitHub')
    build.add_argument('--of', default='HEAD', help='which commit, with --github')
    build.add_argument('names', nargs='+', choices=[*PROGRAMS, 'rules'])
    draw = does.add_parser('draw')
    draw.add_argument('--of', default='HEAD', help='which commit')
    draw.add_argument('folder', type=Path)
    draw.add_argument('looks', nargs='+', metavar='LOOK', help='a program of ours with its words, as one argument')
    heavy = does.add_parser('heavy')
    heavy.add_argument('--short', action='store_true')
    heavy.add_argument('--first', action='store_true', help='pass everybody who waits. Only with --short')
    heavy.add_argument('names', nargs=argparse.REMAINDER)
    does.add_parser('time').add_argument('names', nargs=argparse.REMAINDER)
    does.add_parser('clean').set_defaults(names=[])
    sheet = does.add_parser('sheet')
    sheet.add_argument('--quick', action='store_true')
    sheet.add_argument('--pictures', action='store_true')
    sheet.add_argument('--program', type=Path, help='take the pictures with a shot that was built elsewhere')
    sheet.add_argument('out', type=Path)
    sheet.add_argument('words', nargs='+')
    cost = does.add_parser('cost')
    cost.add_argument('test', choices=['quick', 'full', 'start', 'fresh', 'soak', 'parts', 'qualities', 'yard', 'heath', 'dry', 'awake', 'lake'], nargs='?')
    cost.add_argument('--limit', type=float, help='widest useful range for the mean difference in ms (default 0.5)')
    programs = cost.add_mutually_exclusive_group()
    programs.add_argument('--compare', type=Path, nargs=2, metavar=('BEFORE', 'AFTER'))
    programs.add_argument('--program', type=Path, help='measure a downloaded game instead of building here')
    find = does.add_parser('find')
    find.add_argument('source', nargs='?')
    find.add_argument('words', nargs='*')
    find.add_argument('--take', type=int, nargs='+', default=[], help='the numbers on the sheet that you want to see in full size')
    find.add_argument('--again', action='store_true', help='ask again although somebody has asked for the same already')
    find.add_argument('--film', type=int, help='which trailer, if there are several')
    find.add_argument('--from', type=float, dest='start', help='the first second of a trailer')
    find.add_argument('--to', type=float, dest='end', help='its last second')
    shows = does.add_parser('media')
    shows.add_argument('topic')
    shows.add_argument('pictures', nargs='+', type=Path)
    return parser


def main(words=None):
    import work
    parser = arguments()
    given = parser.parse_args(words)
    if given.does == 'build' and given.github and 'rules' in given.names:
        parser.error('The rules are tests. `gh workflow run ci.yml --ref BRANCH` runs them on GitHub.')
    if given.does == 'build' and given.of != 'HEAD' and not given.github:
        parser.error('--of goes with --github.')
    if given.does == 'draw' and not all(look.split(' ')[0] in PROGRAMS for look in given.looks):
        parser.error(f'Each picture is one argument, and it starts with a program: {", ".join(PROGRAMS)}.')
    if given.does == 'heavy' and given.first and not given.short:
        parser.error('--first goes with --short.')
    if given.does == 'heavy' and given.short:
        given.names[:0] = ['--short', *['--first'] * given.first]
    if words is None and given.does in ('build', 'check', 'cost', 'heavy', 'time') and not getattr(given, 'github', False):
        import places
        places.priority(given.does, getattr(given, 'names', []))
    common = Path(git('rev-parse', '--path-format=absolute', '--git-common-dir')).parent
    setting = os.environ.get('RECLAIM_HOME') or git('config', '--local', '--get', 'reclaim.home', may_fail=True)
    home = Path(setting).expanduser() if setting else common / '.build/team'
    disk = os.environ.get('RECLAIM_BUILD') or git('config', '--local', '--get', 'reclaim.build', may_fail=True)
    disk = Path(disk).expanduser() if disk else None
    if not home.is_absolute() or disk and not disk.is_absolute():
        sys.exit('Give the whole path of the shared folder so every checkout finds it.')
    try:
        if disk:
            work.elsewhere(ROOT / '.build', disk / f'{ROOT.name}-{hashlib.sha1(str(ROOT).encode()).hexdigest()[:8]}')
            if given.does not in ('clean', 'media'):
                scratch = disk / 'tmp'
                scratch.mkdir(exist_ok=True, parents=True)
                os.environ.update(TMPDIR=str(scratch), TMP=str(scratch), TEMP=str(scratch))
        if given.does == 'media':
            os.environ.update(work.environment(ROOT, common, home))
            return media(given.topic, given.pictures)
        if given.does == 'find':
            import pictures
            os.environ.update(work.environment(ROOT, common, home))
            return pictures.main(given.source, given.words, home, given.take, given.again, given.film, given.start, given.end)
        if given.does == 'sheet':
            import sheet
            os.environ.update(work.environment(ROOT, common, home))
            return sheet.main(given.out, given.words, home, given.pictures, given.quick, given.program)
        if given.does == 'draw':
            import away
            return away.draw(git, place(), given.folder.resolve(), given.looks, given.of)
        if given.does == 'build' and given.github:
            import away
            return away.main(ROOT, git, place(), given.names, given.of)
        if given.does == 'cost':
            if given.compare:
                scene = given.test or 'walk'
                if scene not in ('walk', 'yard', 'heath', 'dry', 'awake', 'lake'):
                    sys.exit('Compare the walk or choose yard, heath, dry, awake or lake.')
                limit = 0.5 if given.limit is None else given.limit
                if not 0 < limit < float('inf'):
                    sys.exit('Give a positive finite limit in milliseconds.')
                return work.run(ROOT, common, home, 'compare', ([p.resolve() for p in given.compare], scene, limit))
            if given.limit is not None or given.test in ('yard', 'heath', 'dry', 'awake', 'lake'):
                sys.exit('A place or a limit needs --compare BEFORE AFTER.')
            return work.run(ROOT, common, home, 'cost', [given.test or 'quick', given.program and given.program.resolve()])
        return work.run(ROOT, common, home, given.does, given.names)
    except subprocess.CalledProcessError as error:
        sys.exit(f'{error.cmd[0]} failed. See the messages above.')
    except OSError as error:
        sys.exit(str(error))


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    sys.exit(main())
