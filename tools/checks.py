"""Which local checks a change needs. A new or unreadable path gets every check."""
from difflib import get_close_matches
from os.path import commonprefix
from pathlib import PurePosixPath
import subprocess


def scope(paths):
    result = 'host'
    for name in paths:
        path = PurePosixPath(name)
        if path.name == 'CMakeLists.txt' or name == 'tools/sdl2.sh':
            return 'all'
        if name.startswith('game/'):
            result = 'game'
        elif not (name.startswith(('docs/', '.claude/skills/', '.claude/agents/', 'changelog.d/', 'tools/', 'tests/host/'))
                  or '/' not in name and name.endswith('.md')):
            return 'all'
    return result if paths else 'all'


def changed(root):
    def git(*args):
        return subprocess.check_output(['git', *args], cwd=root, stderr=subprocess.DEVNULL).decode('utf-8', 'surrogateescape')

    try:
        # Keep both ends of a rename. Moving an engine file into the documents still changes the engine.
        committed = git('diff', '--name-only', '--no-renames', '-z', 'origin/main...HEAD', '--')
        local = git('status', '--porcelain=v1', '-z', '--no-renames', '--untracked-files=all', '--ignore-submodules=none')
    except (OSError, subprocess.CalledProcessError):
        return 'all'
    paths = {name for name in committed.split('\0') if name}
    paths.update(entry[3:] for entry in local.split('\0') if entry)
    return scope(paths)


def linux_only(root, engine):
    """Each engine test has its own source. CMake leaves some out on Windows."""
    return {path.stem for path in (root / 'engine/tests').glob('*_*.cpp')} - set(engine)


def missing(names, game, engine, linux):
    """A name or prefix must match on this computer, even in a list of good names."""
    known = game + engine
    for name in names:
        if (name == 'game' and game) or (name == 'engine' and engine):
            continue
        if name not in linux and any(test.startswith(name) for test in known):
            continue
        if any(test.startswith(name) for test in linux):
            reason = 'draws without a window'
            if name in ('draw_language', 'system_input', 'system_waits'):
                reason = 'needs Linux input or language settings'
            yield f'{name}: {reason}. GitHub runs it on Linux.'
        else:
            close = get_close_matches(name, known + sorted(linux))
            closest = max(close, key=lambda test: len(commonprefix([name, test])), default=None)
            hint = f' Did you mean {closest}?' if closest else ''
            yield f'{name}: there is no such test.{hint}'


def summary(count):
    noun = 'test' if count == 1 else 'tests'
    print(f'{count} Linux-only {noun} left out of this check.' + (' GitHub runs these on Linux.' if count else ''))
