"""The queue, the compiler cache and what a small build leaves on the disk."""
import contextlib
import io
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import places
import reclaim
import work

PATIENCE = 120  # seconds until a job counts as stuck. On a full computer Python alone can need half a minute to start


class SharedTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.home = self.root / 'team'
        settings = patch.dict(os.environ, RECLAIM_HOME=str(self.home))
        settings.start()
        self.addCleanup(settings.stop)
        os.environ.pop('RECLAIM_TIMING', None)
        os.environ.pop('RECLAIM_PLACE', None)  # these tests may run inside a heavy job themselves

    def test_low_memory_leaves_one_heavy_place_and_all_the_looks(self):
        with patch('places.free_memory', return_value=0) as free, patch('places.time.sleep', side_effect=AssertionError):
            with places.heavy(self.home):
                with places.heavy(self.home):
                    self.assertEqual(free.call_count, 1)
            with places.heavy(self.home, short=True):
                self.assertEqual(free.call_count, 1)

    def test_low_memory_waits_for_a_second_or_third_job_even_when_slot_one_is_empty(self):
        gib = 2 ** 30
        slots = self.home / 'slots'
        slots.mkdir(parents=True)
        for busy in [(2,), (1, 2)]:
            with self.subTest(busy=busy), contextlib.ExitStack() as held:
                for index in busy:
                    held.enter_context(places.lock(slots / str(index)))
                with patch('places.free_memory', side_effect=[gib * 5, gib * 4, gib * 6]), patch('places.time.sleep') as wait:
                    with contextlib.redirect_stdout(io.StringIO()) as notice, places.heavy(self.home):
                        self.assertEqual(wait.call_count, 2)
                        self.assertEqual(notice.getvalue().count('5.00 GiB free'), 1)
                        self.assertEqual(len(notice.getvalue().splitlines()), 1)
                        self.assertFalse(list(slots.glob('wait-*')))

    def test_order_survives_a_waiter_dying(self):
        slots = self.home / 'slots'
        with contextlib.ExitStack() as children, contextlib.ExitStack() as holders:
            one = holders.enter_context(contextlib.ExitStack())
            one.enter_context(work.place(slots, 3, "full"))
            for _ in range(2):
                holders.enter_context(work.place(slots, 3, 'full'))

            def wait(number, ahead, standalone=False):
                door = [sys.executable, places.__file__] if standalone else [sys.executable, reclaim.__file__, 'heavy']
                body = 'import sys; print("started", flush=True); sys.stdin.readline(); sys.exit(7)'
                job = children.enter_context(subprocess.Popen([*door, sys.executable, '-c', body], stdin=subprocess.PIPE,
                                                              stdout=subprocess.PIPE, text=True))
                children.callback(job.kill)
                self.assertIn(f'Ticket {number}, {ahead} ahead.', job.stdout.readline())
                return job

            first = wait(1, 0, True)
            lost = wait(2, 1)
            last = wait(3, 2)
            lost.kill()
            lost.wait(timeout=PATIENCE)
            # Even a new arrival through the other door must see the earlier tickets.
            newest = wait(4, 2, True)
            one.close()
            line = first.stdout.readline()
            if 'GiB free' in line:
                holders.close()  # A small runner may only have room for one job.
                line = first.stdout.readline()
            self.assertEqual(line.strip(), 'started')
            holders.close()  # The next jobs must get a turn even if free memory falls.
            first.communicate(input='go', timeout=PATIENCE)
            self.assertEqual(first.returncode, 7)
            output, _ = last.communicate(input='go', timeout=PATIENCE)
            self.assertIn('started', output)
            output, _ = newest.communicate(input='go', timeout=PATIENCE)
            self.assertIn('started', output)
            self.assertFalse(list(slots.glob('wait-*')))

    def test_four_looks_can_pass_three_builds_and_a_fifth_waits(self):
        look = [sys.executable, places.__file__, '--short', sys.executable, '-c', 'print("done")']
        with contextlib.ExitStack() as full:
            for _ in range(3):
                full.enter_context(work.place(self.home / 'slots', 3, 'full'))
            with contextlib.ExitStack() as children:
                for _ in range(3):
                    full.enter_context(places.look(self.home))
                with places.look(self.home):
                    job = children.enter_context(subprocess.Popen(look, stdout=subprocess.PIPE, text=True))
                    children.callback(job.kill)
                    self.assertIn('Ticket 1', job.stdout.readline())
                    self.assertIsNone(job.poll())
                done, _ = job.communicate(timeout=PATIENCE)
                self.assertEqual(done.strip(), 'done')

    def test_a_picture_for_the_owner_passes_those_who_wait(self):
        body = 'import sys; print("started", flush=True); sys.stdin.readline()'
        with contextlib.ExitStack() as children, contextlib.ExitStack() as full:
            def ask(door, *first):
                job = children.enter_context(subprocess.Popen([sys.executable, *door, '--short', *first, sys.executable, '-c', body],
                                                              stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True))
                children.callback(job.kill)
                return job

            for _ in range(places.LOOKS - 1):
                full.enter_context(places.look(self.home))
            with places.look(self.home):
                older = ask([places.__file__])
                self.assertIn('Ticket 1, 0 ahead.', older.stdout.readline())
                owners = [ask([reclaim.__file__, 'heavy'], '--first')]
                self.assertIn('Ticket 0, 0 ahead.', owners[0].stdout.readline())
                owners += [ask([places.__file__], '--first')]
                self.assertIn('Ticket -1, 0 ahead.', owners[1].stdout.readline())
                self.assertIn('ahead.', older.stdout.readline())
            self.assertEqual(owners[1].stdout.readline().strip(), 'started')
            self.assertIsNone(older.poll())
            for job in (owners[1], owners[0], older):
                output, _ = job.communicate(input='go', timeout=PATIENCE)
                self.assertEqual(job.returncode, 0)
            self.assertIn('started', output)
            self.assertFalse(list((self.home / 'looks').glob('wait-*')))

    def test_timing_waits_for_the_last_picture_and_blocks_later_ones(self):
        # The old shortcut takes looks/1 alone. Both doors must see the same lock.
        folder = self.home / 'looks'
        with contextlib.ExitStack() as children:
            def start(*args):
                body = 'import sys; print("started", flush=True); sys.stdin.readline()'
                job = children.enter_context(subprocess.Popen([sys.executable, reclaim.__file__, *args, sys.executable, '-c', body],
                                                              stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True))
                children.callback(job.kill)
                return job

            with places.look(self.home):
                with places.look(self.home):
                    timer = start('time')
                    self.assertIn('Ticket 1, 0 ahead.', timer.stdout.readline())
                later = start('heavy', '--short')
                self.assertIn('Ticket 2, 1 ahead.', later.stdout.readline())
                self.assertIsNone(places.lock(folder / '1'))
            self.assertEqual(timer.stdout.readline().strip(), 'started')
            self.assertIsNone(places.lock(folder / '1', shared=True))
            self.assertIsNone(places.lock(folder / '1'))
            timer.communicate(input='stop', timeout=PATIENCE)
            self.assertEqual(timer.returncode, 0)
            output, _ = later.communicate(input='stop', timeout=PATIENCE)
            self.assertIn('started', output)
            self.assertEqual(later.returncode, 0)
            self.assertFalse(list(folder.glob('wait-*')))

    def test_short_look_cannot_wait_on_itself_for_timing(self):
        with patch.dict(os.environ, RECLAIM_PLACE='short'), self.assertRaisesRegex(SystemExit, 'short'):
            work.run(self.root, self.root, self.home, 'time', ['python', '-V'])

    def test_short_deadline_stops_the_child_and_gives_up_the_place(self):
        self.assertEqual(places.SHORT_SECONDS, 120)
        with patch('places.SHORT_SECONDS', 0.3):
            self.assertEqual(places.command(self.home, ['--short', sys.executable, '-c', 'import time; time.sleep(20)']), 124)
        self.assertEqual(places.command(self.home, ['--short', sys.executable, '-c', 'import sys; sys.exit(7)']), 7)

    def test_timing_has_three_minutes_and_releases_the_card(self):
        self.assertEqual(places.TIME_SECONDS, 180)
        with patch('places.TIME_SECONDS', 0.3), contextlib.redirect_stderr(io.StringIO()) as notice:
            self.assertEqual(places.command(self.home, [sys.executable, '-c', 'import time; time.sleep(20)'], timed=True), 124)
        self.assertIn('You have three minutes', notice.getvalue())
        self.assertIn('Stopped the timing', notice.getvalue())
        self.assertIn('one before and after pair', notice.getvalue())
        with places.lock(self.home / 'looks' / '1'):
            self.assertNotIn('RECLAIM_TIMING', os.environ)

    def test_a_short_look_cannot_start_a_build(self):
        with patch.dict(os.environ, RECLAIM_PLACE='short'), patch('work.build'), self.assertRaisesRegex(SystemExit, 'short'):
            work.run(self.root, self.root, self.home, 'build', ['shot'])

    def test_only_the_measurement_holds_the_short_place(self):
        def free(path, shared=False):
            handle = places.lock(self.home / path, shared=shared)
            if handle:
                handle.close()
            return bool(handle)

        def compiling(*args):
            self.assertFalse(free('slots/1'))
            self.assertTrue(free('looks/1'))

        def measuring(*args):
            self.assertTrue(free('slots/1'))
            self.assertFalse(free('looks/1', shared=True))

        with places.look(self.home):
            self.assertFalse(free('looks/1'))
        with patch('work.build', side_effect=compiling) as built, patch('cost.run', side_effect=measuring) as measured:
            work.run(self.root, self.root, self.home, 'cost', ['quick', None])
            with patch('work.heavy', side_effect=AssertionError('a ready program needs no build place')):
                work.run(self.root, self.root, self.home, 'cost', ['quick', self.root / 'game'])
            built.assert_called_once()
            self.assertEqual(measured.call_count, 2)
        self.assertTrue(free('looks/1'))

    def test_priority_reaches_the_child(self):
        if os.name == 'nt':
            read = 'import ctypes; print(ctypes.windll.kernel32.GetPriorityClass(ctypes.c_void_p(-1)))'
            expected = subprocess.BELOW_NORMAL_PRIORITY_CLASS
        else:
            read = 'import os; print(os.nice(0))'
            expected = max(5, os.nice(0))
        for option in ([], ['--short']):
            job = subprocess.check_output([sys.executable, reclaim.__file__, 'heavy', *option, sys.executable, '-c', read], text=True, timeout=PATIENCE)
            self.assertEqual(int(job), expected)

    def test_cost_keeps_normal_priority(self):
        if os.name == 'nt':
            read = 'import ctypes; print(ctypes.windll.kernel32.GetPriorityClass(ctypes.c_void_p(-1)))'
            expected = subprocess.NORMAL_PRIORITY_CLASS
        else:
            read = 'import os; print(os.nice(0))'
            expected = os.nice(0)
        code = f'import places; places.priority("cost", []); {read}'
        got = subprocess.check_output([sys.executable, '-c', code], cwd=Path(places.__file__).parent, text=True)
        self.assertEqual(int(got), expected)

    def test_a_heavy_job_does_not_wait_for_itself(self):
        inner = [sys.executable, reclaim.__file__, 'heavy', 'python', '-c', 'print("done")']
        with places.heavy(self.home), work.place(self.home / 'slots', 3, 'second'), work.place(self.home / 'slots', 3, 'third'):
            done = subprocess.run([sys.executable, reclaim.__file__, 'heavy', *inner], stdout=subprocess.PIPE, text=True, timeout=PATIENCE)
        self.assertEqual(done.stdout.strip(), 'done')

    def test_cache_is_shared_but_sources_and_builds_are_local(self):
        with patch.dict(os.environ):
            for name in list(os.environ):
                if name.startswith(('CCACHE_', 'CMAKE_')):
                    del os.environ[name]
            with patch('work.shutil.which', return_value='ccache'):
                one, two = [work.environment(self.root / name, self.root, self.home) for name in ('one', 'two')]
            self.assertEqual(one['CCACHE_DIR'], two['CCACHE_DIR'])
            self.assertNotEqual(one['CCACHE_BASEDIR'], two['CCACHE_BASEDIR'])
            self.assertEqual(one['CMAKE_CXX_COMPILER_LAUNCHER'], 'ccache')
            self.assertEqual(one['CMAKE_PREFIX_PATH'], str(self.root / '.build/sdl2'))
            self.assertLessEqual(int(one['CMAKE_BUILD_PARALLEL_LEVEL']), 6)
            with patch('work.shutil.which', return_value=None):
                self.assertNotIn('CMAKE_CXX_COMPILER_LAUNCHER', work.environment(self.root, self.root, self.home))

    def test_clean_keeps_other_files(self):
        folder = self.root / '.build/check/engine'
        folder.mkdir(parents=True)
        sources = self.root / 'engine/tests'
        sources.mkdir(parents=True)
        (sources / 'core_one.cpp').touch()
        program = folder / ('test_core_one.exe' if os.name == 'nt' else 'test_core_one')
        program.touch()
        with self.assertRaises(SystemExit):
            work.clean(self.root)
        self.assertTrue(program.exists())
        keep = ['CTestTestfile.cmake', 'test_core_one.obj', 'test_other', 'picture.png']
        for name in keep:
            (folder / name).touch()
        work.clean(self.root)
        self.assertEqual(sorted(p.name for p in folder.iterdir()), sorted(keep))

    def test_a_build_may_live_on_another_disk(self):
        name = 'test_one.exe' if os.name == 'nt' else 'test_one'
        programs = [self.root / disk / 'check/engine' / name for disk in ('fast', 'other')]
        for program in programs:
            program.parent.mkdir(parents=True)
            program.touch()
            (program.parent / 'CTestTestfile.cmake').touch()
        here, there = self.root / 'here', self.root / 'there'
        here.mkdir()
        (there / '.build').mkdir(parents=True)
        work.elsewhere(here / '.build', self.root / 'fast')
        work.elsewhere(here / '.build', self.root / 'other')  # what is there stays
        work.clean(here, ['one'])
        self.assertEqual([program.exists() for program in programs], [False, True])
        # The whole of `.build` may lead away. A link inside it could lead to the programs of somebody else.
        work.elsewhere(there / '.build/check', self.root / 'other/check')
        with self.assertRaises(SystemExit):
            work.clean(there, ['one'])
        self.assertTrue(programs[1].exists())

    def test_build_drive_gets_the_compilers_temporary_files(self):
        disk = self.root / 'build drive'
        with patch.dict(os.environ, RECLAIM_BUILD=str(disk), TEMP='old', TMP='old', TMPDIR='old'):
            with patch.object(reclaim, 'ROOT', self.root), patch('reclaim.git', return_value=str(self.root / '.git')):
                with patch('work.run') as run:
                    run.side_effect = lambda *args: [os.environ[key] for key in ('TMPDIR', 'TMP', 'TEMP')]
                    folders = reclaim.main(['build', 'shot'])
        self.assertEqual(folders, [str(disk / 'tmp')] * 3)
        self.assertTrue((disk / 'tmp').is_dir())

    def test_every_engine_test_goes_once(self):
        names = list(range(166))
        groups = list(work.batches(names))
        self.assertEqual(max(map(len, groups)), 20)
        self.assertEqual(sum(groups, []), names)

    @unittest.skipUnless(all(map(shutil.which, ('cmake', 'ctest', 'ninja', 'g++'))), 'needs the build tools')
    def test_build_only_what_runs_and_remove_the_engine_program(self):
        # A tiny project with the same names. A game build would fail if it tried to build the broken target.
        (self.root / 'CMakeLists.txt').write_text('''cmake_minimum_required(VERSION 3.16)
project(small LANGUAGES CXX)
enable_testing()
add_subdirectory(engine)
add_subdirectory(game)
add_custom_target(broken ALL COMMAND ${CMAKE_COMMAND} -E false)
''')
        for part, name in [('engine', 'view_wind'), ('game', 'rules_wind')]:
            folder = self.root / part
            folder.mkdir()
            (folder / 'ok.cpp').write_text('int main() { return 0; }')
            (folder / 'CMakeLists.txt').write_text(f'add_executable(test_{name} ok.cpp)\nadd_test(NAME {name} COMMAND test_{name})\n')
        with patch.dict(os.environ, {'CXX': 'g++', 'CCACHE_DISABLE': '1'}):
            self.assertEqual(work.run(self.root, self.root, self.home, 'check', ['rules']), 0)
            built = self.root / '.build/check'
            self.assertTrue(list((built / 'game').glob('test_rules_wind*')))
            self.assertFalse(list((built / 'engine').glob('test_view_wind*')))
            self.assertEqual(work.run(self.root, self.root, self.home, 'check', ['engine']), 0)
            self.assertFalse(list((built / 'engine').glob('test_view_wind*')))
            with self.assertRaises(SystemExit):
                work.run(self.root, self.root, self.home, 'check', ['missing'])
