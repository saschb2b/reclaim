"""Build and test in one checkout while others work beside it."""
import contextlib
import errno
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

if os.name == 'nt':
    import _winapi
    import msvcrt
else:
    import fcntl


@contextlib.contextmanager
def place(folder, count, message):
    """Keep one open file locked. Exiting, even after a crash, gives the place back."""
    folder.mkdir(parents=True, exist_ok=True)
    while True:
        for number in range(1, count + 1):
            with (folder / str(number)).open('a+b') as handle:
                try:
                    if os.name == 'nt':
                        handle.seek(0)
                        msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
                    else:
                        fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
                except OSError as error:
                    if error.errno not in (errno.EACCES, errno.EAGAIN, errno.EDEADLK):
                        raise
                    continue
                yield
                return
        if message:
            print(message, flush=True)
            message = None
        time.sleep(0.25)


def elsewhere(built, folder):
    """Keep a folder that is not there yet in `folder`, for example on a faster disk. A link stands in its place."""
    if os.path.lexists(built):
        return
    folder.mkdir(parents=True, exist_ok=True)
    if os.name == 'nt':
        _winapi.CreateJunction(str(folder), str(built))  # unlike a symbolic link it needs no special rights
    else:
        built.symlink_to(folder, target_is_directory=True)


def clean(root, names=None):
    """Remove only the linked engine tests in this checkout. Keep their objects and all pictures."""
    folder = (root / '.build').resolve() / 'check/engine'  # `.build` may lead to another disk, but nothing inside it may lead away
    if not folder.is_dir():
        return
    if folder.resolve() != folder or not (folder / 'CTestTestfile.cmake').is_file():
        raise SystemExit('This is not a local engine build. Nothing was removed.')
    suffix = '.exe' if os.name == 'nt' else ''
    total = count = 0
    if names is None:
        names = [source.stem for source in (root / 'engine/tests').glob('*.cpp')]
    for name in names:
        program = folder / ('test_' + name + suffix)
        if program.is_file() and not program.is_symlink():
            total += program.stat().st_size
            program.unlink()
            count += 1
    if count:
        print(f'Removed {count} engine test programs ({total / 1024**2:.1f} MiB).', flush=True)


def environment(root, common, home):
    """Keep local settings. The main checkout can supply one SDL2 for all worktrees."""
    env = os.environ.copy()
    paths = [home / 'bin']
    if os.name == 'nt':
        paths.append(Path(Path(env['SYSTEMROOT']).anchor) / 'msys64/mingw64/bin')
        blender = sorted(Path(env['PROGRAMFILES']).glob('Blender Foundation/Blender */blender.exe'))
        if blender:
            env.setdefault('BLENDER', str(blender[-1]))
    env['PATH'] = os.pathsep.join([env['PATH'], *(str(p) for p in paths if p.is_dir())])
    env.setdefault('CMAKE_BUILD_PARALLEL_LEVEL', str(min(8, max(1, (os.cpu_count() or 2) // 2))))
    env.setdefault('CMAKE_GENERATOR', 'Ninja')
    env.setdefault('CMAKE_PREFIX_PATH', str(common / '.build/sdl2'))
    if shutil.which('ccache', path=env['PATH']):
        env.setdefault('CCACHE_DIR', str(home / 'ccache'))
        env.setdefault('CCACHE_MAXSIZE', '3G')
        env.setdefault('CCACHE_COMPILERCHECK', 'content')
        env['CCACHE_BASEDIR'] = str(root)
        env.setdefault('CCACHE_NOHASHDIR', '1')
        for language in ('C', 'CXX'):
            env.setdefault(f'CMAKE_{language}_COMPILER_LAUNCHER', 'ccache')
    return env


def tests(folder, part, names):
    """CTest knows which tests exist on this system, even before they are built."""
    listed = subprocess.check_output(['ctest', '--test-dir', folder / part, '--show-only=json-v1'])
    known = [test['name'] for test in json.loads(listed)['tests']]
    if not all(re.fullmatch(r'\w+', name) for name in known):
        sys.exit('A test name must contain only letters, numbers and underscores.')
    return [name for name in known if not names or part in names or name.startswith(tuple(names))]


def batches(names, size=20):
    for start in range(0, len(names), size):
        yield names[start:start + size]


def run_tests(folder, ninja, group, targets):
    subprocess.run([*ninja, *targets], check=True)
    return subprocess.run(['ctest', '--test-dir', folder, '--output-on-failure', '--no-tests=error',
                           '--timeout', '600', '-j', '6', '-R', '^(' + '|'.join(group) + ')$']).returncode


def build(root, action, names):
    folder = root / '.build/check'
    clean(root)
    if action == 'clean':
        return 0
    wrong = 0
    if action == 'check' and not names:
        print('The tools and the documents', flush=True)
        wrong = subprocess.run([sys.executable, '-m', 'unittest', 'discover'], cwd=root).returncode
    lacks = [name for name in ('cmake', 'ninja', 'ctest') if not shutil.which(name)]
    if not any(map(shutil.which, ('c++', 'g++', 'clang++'))):
        lacks.append('a C++ compiler')
    if lacks:
        print(f'NOT BUILT: {" and ".join(lacks)} missing here. docs/ENGINE.md says what is needed.')
        return 1 if names else wrong

    launchers = [f'-D{key}={os.environ.get(key, "")}' for key in ('CMAKE_C_COMPILER_LAUNCHER', 'CMAKE_CXX_COMPILER_LAUNCHER')]
    subprocess.run(['cmake', '-S', root, '-B', folder, '-G', 'Ninja', *launchers], check=True)
    ninja = ['ninja', '-C', folder, '-j', os.environ['CMAKE_BUILD_PARALLEL_LEVEL'], '-k', '0']
    if action == 'build':
        targets = [name for name in names if name != 'rules']
        if 'rules' in names:
            targets += ['game_rules', *('test_' + name for name in tests(folder, 'game', ['rules']))]
        return subprocess.run([*ninja, *targets]).returncode

    game = tests(folder, 'game', names)
    engine = tests(folder, 'engine', names)
    if not game and not engine:
        sys.exit('No tests match these names.')
    print(f'{len(game)} game tests and {len(engine)} engine tests.', flush=True)
    if game:
        targets = ['test_' + name for name in game] if names else ['all']
        wrong |= run_tests(folder, ninja, game, targets)
    for group in batches(engine):
        try:
            wrong |= run_tests(folder, ninja, group, ['test_' + name for name in group])
        finally:
            clean(root, group)
    return wrong


def run(root, common, home, action, names):
    os.environ.update(environment(root, common, home))
    with contextlib.ExitStack() as stack:
        if action != 'heavy':
            stack.enter_context(place(root / '.build/lock', 1, 'Another build uses this checkout. Waiting for it to finish.'))
        if action == 'clean':
            return build(root, action, names)
        if 'RECLAIM_PLACE' not in os.environ:  # a job that was started by a heavy one has its place already
            stack.enter_context(place(home / 'slots', 2, 'Two heavy jobs are running. Waiting for one to finish.'))
            os.environ['RECLAIM_PLACE'] = 'taken'
        if action == 'cost':
            import cost
            test, program = names
            if not program and build(root, 'build', ['reclaim']):
                return 1
            return cost.run(root, test, program)
        if action == 'heavy':
            if not names:
                sys.exit('Give the command to run after heavy.')
            if names[0] in ('python', 'python3'):
                names[0] = sys.executable
            elif names[0] == 'blender' and os.environ.get('BLENDER'):
                names[0] = os.environ['BLENDER']
            elif os.name == 'nt':
                names[0] = os.path.normpath(names[0])
            return subprocess.run(names).returncode
        return build(root, action, names)
