"""Build and test in one checkout while others work beside it."""
import contextlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import checks
from places import command, heavy, place, timing

if os.name == 'nt':
    import _winapi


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
    env.setdefault('CMAKE_BUILD_PARALLEL_LEVEL', str(min(6, max(1, (os.cpu_count() or 3) // 3))))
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


def tests(folder, part):
    """CTest knows which tests exist on this system, even before they are built."""
    listed = subprocess.check_output(['ctest', '--test-dir', folder / part, '--show-only=json-v1'])
    known = [test['name'] for test in json.loads(listed)['tests']]
    if not all(re.fullmatch(r'\w+', name) for name in known):
        sys.exit('A test name must contain only letters, numbers and underscores.')
    return known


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
    lacks = [name for name in ('cmake', 'ninja', 'ctest') if not shutil.which(name)]
    if not any(map(shutil.which, ('c++', 'g++', 'clang++'))):
        lacks.append('a C++ compiler')
    if lacks:
        print(f'NOT BUILT: {" and ".join(lacks)} missing here. docs/ENGINE.md says what is needed.')
        return 1

    launchers = [f'-D{key}={os.environ.get(key, "")}' for key in ('CMAKE_C_COMPILER_LAUNCHER', 'CMAKE_CXX_COMPILER_LAUNCHER')]
    subprocess.run(['cmake', '-S', root, '-B', folder, '-G', 'Ninja', *launchers], check=True)
    ninja = ['ninja', '-C', folder, '-j', os.environ['CMAKE_BUILD_PARALLEL_LEVEL'], '-k', '0']
    if action == 'build':
        targets = [name for name in names if name != 'rules']
        if 'rules' in names:
            targets += ['game_rules', *('test_' + name for name in tests(folder, 'game') if name.startswith('rules'))]
        return subprocess.run([*ninja, *targets]).returncode

    game = tests(folder, 'game')
    engine = [] if action == 'game' else tests(folder, 'engine')
    linux = checks.linux_only(root, engine) if sys.platform == 'win32' and action != 'game' else set()
    missing = list(checks.missing(names, game, engine, linux))
    if names:
        for message in missing:
            print(message, flush=True)
        if 'game' not in names:
            game = [test for test in game if test.startswith(tuple(names))]
        if 'engine' not in names:
            engine = [test for test in engine if test.startswith(tuple(names))]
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
    if missing:
        print('Check failed. Some requested tests did not run.')
        return 1
    if not names:
        checks.summary(len(linux))
    return wrong


def run(root, common, home, action, names):
    os.environ.update(environment(root, common, home))
    if action in ('heavy', 'time'):
        return command(home, names, timed=action == 'time')
    if os.environ.get('RECLAIM_PLACE') == 'short':
        sys.exit('Use a short look only for a program that is already built.')
    # A nested build may already hold a heavy place. Take it before the checkout lock in either case.
    local = place(root / '.build/lock', 1, 'Another build uses this checkout.')
    if action == 'clean':
        with local:
            return build(root, action, names)
    if action == 'compare':
        import cost_pair
        if 'RECLAIM_TIMING' in os.environ:
            sys.exit('Run cost --compare directly so other pictures can have a turn.')
        with local:
            return cost_pair.compare(root, home, *names)
    if action == 'check' and (not names or 'all' in names):
        if names and names != ['all']:
            sys.exit('Use check all by itself.')
        scope = 'all' if names else checks.changed(root)
        print({'host': 'Host tests only. GitHub runs the game and engine tests on main.',
               'game': 'Host and game tests. GitHub runs the engine tests before merge.',
               'all': 'All checks. This includes the engine on this computer.'}[scope], flush=True)
        wrong = subprocess.run([sys.executable, '-m', 'unittest', 'discover'], cwd=root).returncode
        if scope == 'host':
            checks.summary(0)
            return wrong
        with heavy(home), local:
            return wrong | build(root, scope, [])
    if action != 'cost':
        with heavy(home), local:
            return build(root, action, names)
    import cost
    test, program = names
    with contextlib.ExitStack() as checkout:
        if program:
            checkout.enter_context(local)
        else:
            with heavy(home):
                checkout.enter_context(local)
                if build(root, 'build', ['reclaim']):
                    return 1
        with timing(home):
            return cost.run(root, test, program)
