"""Lets GitHub build the programs or draw pictures with them, so that nobody waits for a place on this computer. Needs `gh` and somebody who is signed in."""
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

SYSTEMS = {'win32': ('Windows', '.exe'), 'linux': ('Linux', '')}
LOOK, LONGEST = 15, 40 * 60  # seconds. Everybody here shares 5,000 questions in an hour
TRIES = 3
KEEP = 4  # folders of 120 MB at most
SOURCES = ('game', 'engine', 'CMakeLists.txt', 'tools/sdl2.sh')  # what the programs are made of
SAID = 'said.txt'  # comes with the pictures
LOST = re.compile(r'time-?out|timed out|connect|\bEOF\b|no such host|HTTP 50\d', re.I)  # what `gh` says without a connection
PAUSES = 5, 30, 0  # seconds after each try that lost it


def gh(*words, may_fail=False):
    """The answer of GitHub. Ends the program if there is none, or gives None if that is fine.
    Whoever waits for half an hour loses the connection now and then. So it asks again, except where it would start something twice."""
    for pause in PAUSES[-1:] if words[0] == 'workflow' else PAUSES:
        done = subprocess.run(['gh', *map(str, words)], capture_output=True, encoding='utf-8', errors='replace')
        if not done.returncode or not LOST.search(done.stderr):
            break
        time.sleep(pause)
    if done.returncode and not may_fail:
        sys.exit(done.stderr.strip() or f'gh {words[0]} did not work.')
    return None if done.returncode else done.stdout.strip()


def there(place, name):
    """The run that has laid these programs down, if they are still there."""
    return gh('api', f'repos/{place}/actions/artifacts?name={name}', '--jq', '[.artifacts[] | select(.expired | not) | .workflow_run.id][0] // empty')


def at_work(place, commit, system):
    """The run that builds this commit now. The whole check lays the programs down, too, before it starts the tests."""
    mine = f'if (.display_title | startswith("Programs for")) then (.display_title | contains("{system} of {commit}")) else .head_sha == "{commit}" and (.display_title | startswith("Pictures of") | not) end'
    return gh('api', f'repos/{place}/actions/workflows/ci.yml/runs?per_page=40', '--jq',
              f'[.workflow_runs[] | select(.status != "completed" and .event != "pull_request") | select({mine}) | .id][0] // empty')


def went_wrong(place, run):
    """What the compiler said, and otherwise the end of what the run said."""
    lines = [line.split('\t')[-1].partition(' ')[2] for line in (gh('run', 'view', run, '--repo', place, '--log-failed', may_fail=True) or '').splitlines()]
    errors = [line for line in lines if re.search(r'\berror\b', line, flags=re.I)]
    print('\n'.join((errors or lines[-20:])[:20]))
    print(f'https://github.com/{place}/actions/runs/{run}')
    return 1


def asked(place, commit, system, looks=()):
    """Starts a build without tests, and gives its run. It follows the recipe of `main`, so your branch need not have the newest one."""
    lines = ['-f', 'looks=' + '\n'.join(looks)] if looks else []
    said = gh('workflow', 'run', 'ci.yml', '--repo', place, '--ref', 'main', '-f', f'programs={system}', '-f', f'commit={commit}', *lines)
    run = re.search(r'/runs/(\d+)', said)
    if looks and not run:
        sys.exit('Your `gh` does not say which run it has started. It needs a newer one.')
    for _ in range(0 if run else 12):  # an older `gh` does not say which one it is
        time.sleep(5)
        if at_work(place, commit, system):
            break
    return run[1] if run else at_work(place, commit, system) or sys.exit('The run did not come. Ask again.')


def wait(place, commit, name, system):
    """Gives the run that has the programs, and whether it is the one that failed."""
    until = time.monotonic() + LONGEST
    for _ in range(TRIES):
        run = there(place, name)
        if run:
            return run, False
        run = at_work(place, commit, system) or asked(place, commit, system)
        print(f'GitHub builds {commit[:8]}: https://github.com/{place}/actions/runs/{run}', flush=True)
        end = None
        while not end:
            if time.monotonic() > until:
                sys.exit('It took too long. Look at the run.')
            time.sleep(LOOK)
            done = there(place, name)
            if done:
                return done, False
            end = gh('api', f'repos/{place}/actions/runs/{run}', '--jq', '.conclusion // empty')
        if end not in ('success', 'cancelled'):  # something newer can stop a run, and one of an older kind lays nothing down
            return run, True
    sys.exit('Nothing came of it three times. Look at the run.')


def tidy(folder, newest):
    """Keeps the programs of the last few commits."""
    old = [one for one in folder.iterdir() if one.is_dir() and re.fullmatch(r'[0-9a-f]{8}', one.name) and one != newest]
    for one in sorted(old, key=lambda one: one.stat().st_mtime, reverse=True)[KEEP - 1:]:
        shutil.rmtree(one, ignore_errors=True)


def files_of(git, commit, folder):
    """The folder `game` of another commit. Its programs do not know the models and words that lie in yours."""
    if not (folder / 'game').is_dir():
        pack = folder / 'game.zip'
        git('archive', '--format=zip', f'--output={pack}', commit, 'game')
        shutil.unpack_archive(pack, folder)
        pack.unlink()
    print(f'export RECLAIM_FILES={(folder / "game").as_posix()}')


def meant(git, of):
    """The commit in full. Ends the program if something of it is only here."""
    if not shutil.which('gh'):
        sys.exit('This needs the program `gh`, signed in. Without it, build here.')
    git('fetch', '--quiet', 'origin', may_fail=True)  # somebody else may be fetching into the same folder
    changed = git('status', '--porcelain', '--untracked-files=no', '--', *SOURCES) if of == 'HEAD' else ''
    if changed:
        sys.exit(f'GitHub builds what you have pushed, and these are only here:\n{changed}\nCommit and push them, or build here.')
    return git('rev-parse', '--verify', f'{of}^{{commit}}')


def known(place, commit):
    if not gh('api', f'repos/{place}/commits/{commit}', '--jq', '.sha', may_fail=True):
        sys.exit(f'GitHub does not know {commit[:8]}. Push it first.')


def draw(git, place, to, looks, of):
    """GitHub draws these pictures with the programs of one commit, and they come into the folder `to`. Gives 1 if something went wrong."""
    commit = meant(git, of)
    known(place, commit)
    run = asked(place, commit, 'Linux', looks)
    print(f'GitHub draws them with {commit[:8]}: https://github.com/{place}/actions/runs/{run}', flush=True)
    until, end = time.monotonic() + LONGEST, None
    while not end:
        if time.monotonic() > until:
            sys.exit('It took too long. Look at the run.')
        time.sleep(LOOK)
        end = gh('api', f'repos/{place}/actions/runs/{run}', '--jq', '.conclusion // empty')
    to.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=to) as fresh:
        # If one of them did not work, the others come all the same.
        there_are = gh('run', 'download', run, '--repo', place, '--name', 'Pictures', '--dir', fresh, may_fail=True) is not None
        for one in sorted(Path(fresh).iterdir()):
            print(one.replace(to / one.name).as_posix() if one.name != SAID else one.read_text(encoding='utf-8').strip())
    return 0 if there_are and end == 'success' else went_wrong(place, run)


def main(root, git, place, names, of):
    """Brings the programs of one commit into .build/github/COMMIT. Gives 1 if it does not compile."""
    if sys.platform not in SYSTEMS:
        sys.exit('GitHub builds them for Windows and Linux.')
    system, end = SYSTEMS[sys.platform]
    commit = meant(git, of)
    folder = root / '.build/github' / commit[:8]
    lacks = [name for name in names if not (folder / (name + end)).is_file()]
    if lacks:
        name = f'Programs-{system}-{commit}'
        run = there(place, name)
        if not run:
            known(place, commit)
            run, failed = wait(place, commit, name, system)
            if failed:
                return went_wrong(place, run)
        shutil.rmtree(folder, ignore_errors=True)
        folder.mkdir(parents=True)
        gh('run', 'download', run, '--repo', place, '--name', name, '--dir', folder)
        for one in folder.iterdir():
            one.chmod(0o755)
        tidy(folder.parent, folder)
    for name in names:
        print((folder / (name + end)).relative_to(root).as_posix())
    if commit != git('rev-parse', 'HEAD'):
        files_of(git, commit, folder)
    return 0
