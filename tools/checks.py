"""Which local checks a change needs. A new or unreadable path gets every check."""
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

