"""Lets GitHub build the programs and brings them here, so that nobody waits for a place on this computer. Needs `gh` and somebody who is signed in."""
import json
import re
import shutil
import subprocess
import sys
import time

SYSTEMS = {'win32': ('Windows', '.exe'), 'linux': ('Linux', '')}
LOOK, LONGEST = 15, 40 * 60  # seconds. Everybody here shares 5,000 questions in an hour
KEEP = 4  # folders of 120 MB at most
SOURCES = ('game', 'engine', 'CMakeLists.txt', 'tools/sdl2.sh')  # what the programs are made of


def gh(*words, may_fail=False):
    """The answer of GitHub. Ends the program if there is none, or gives None if that is fine."""
    done = subprocess.run(['gh', *map(str, words)], capture_output=True, encoding='utf-8', errors='replace')
    if done.returncode and not may_fail:
        sys.exit(done.stderr.strip() or f'gh {words[0]} did not work.')
    return None if done.returncode else done.stdout.strip()


def there(place, name):
    """The run that has laid these programs down, if they are still there."""
    return gh('api', f'repos/{place}/actions/artifacts?name={name}', '--jq', '[.artifacts[] | select(.expired | not) | .workflow_run.id][0] // empty')


def at_work(place, commit):
    """The run that is building this commit now. The whole check lays the programs down, too, before it starts the tests."""
    return gh('api', f'repos/{place}/actions/workflows/ci.yml/runs?head_sha={commit}', '--jq', '[.workflow_runs[] | select(.status != "completed" and .event != "pull_request") | .id][0] // empty')


def went_wrong(place, run):
    """What the compiler said, and otherwise the end of what the run said."""
    lines = [line.split('\t')[-1].partition(' ')[2] for line in (gh('run', 'view', run, '--repo', place, '--log-failed', may_fail=True) or '').splitlines()]
    errors = [line for line in lines if re.search(r'\berror\b', line, flags=re.I)]
    print('\n'.join((errors or lines[-20:])[:20]))
    print(f'https://github.com/{place}/actions/runs/{run}')
    return 1


def asked(place, commit, branch, system):
    """Starts a build without tests, and gives its run."""
    said = gh('workflow', 'run', 'ci.yml', '--repo', place, '--ref', branch, '-f', f'programs={system}', may_fail=True)
    if said is None:
        sys.exit(f'GitHub did not start. Is `gh` signed in, and does {branch} have the newest `main`?')
    run = re.search(r'/runs/(\d+)', said)
    for _ in range(0 if run else 12):  # an older `gh` does not say which one it is
        time.sleep(5)
        if at_work(place, commit):
            break
    run = run[1] if run else at_work(place, commit)
    return run or sys.exit(f'The run did not come. {branch} may have moved on, so ask again.')


def wait(place, commit, branch, name, system):
    """Gives the run that has the programs, and whether it is the one that failed."""
    begun, run = time.monotonic(), None
    while time.monotonic() - begun < LONGEST:
        done = there(place, name)
        if done:
            return done, False
        if not run:
            run = at_work(place, commit) or asked(place, commit, branch, system)
            print(f'GitHub builds {commit[:8]}: https://github.com/{place}/actions/runs/{run}', flush=True)
        time.sleep(LOOK)
        end = gh('api', f'repos/{place}/actions/runs/{run}', '--jq', '.conclusion // empty')
        if end and end != 'success' and not there(place, name):
            return run, True
        if end:
            run = None  # a run of an older kind lays nothing down. Then a new one is asked for
    sys.exit('It took too long. Look at the run.')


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


def main(root, git, place, names, of):
    """Brings the programs of one commit into .build/github/COMMIT. Gives 1 if it does not compile."""
    if sys.platform not in SYSTEMS:
        sys.exit('GitHub builds them for Windows and Linux.')
    if not shutil.which('gh'):
        sys.exit('This needs the program `gh`, signed in. Without it, build here.')
    system, end = SYSTEMS[sys.platform]
    git('fetch', '--quiet', 'origin', may_fail=True)  # somebody else may be fetching into the same folder
    commit = git('rev-parse', '--verify', f'{of}^{{commit}}')
    folder = root / '.build/github' / commit[:8]
    changed = git('status', '--porcelain', '--untracked-files=no', '--', *SOURCES) if of == 'HEAD' else ''
    if changed:
        sys.exit(f'GitHub builds what you have pushed, and these are only here:\n{changed}\nCommit and push them, or build here.')
    lacks = [name for name in names if not (folder / (name + end)).is_file()]
    if lacks:
        name = f'Programs-{system}-{commit}'
        run = there(place, name)
        if not run:
            heads = re.findall(rf'^{commit}\trefs/heads/(.+)$', git('ls-remote', '--heads', 'origin'), flags=re.M)
            if not heads:
                sys.exit(f'{commit[:8]} is not the newest commit of a branch on GitHub. Push it first.')
            run, failed = wait(place, commit, heads[0], name, system)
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
