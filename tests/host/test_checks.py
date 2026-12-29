"""What a local change can break, including both ends of a move."""
import io
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import checks
import work


class CheckTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name).resolve()

    def test_scopes(self):
        small = ['docs/GAME.md', '.claude/skills/parts/SKILL.md', 'changelog.d/foo.md', 'tools/work.py',
                 'README.md', 'tests/host/test_checks.py']
        self.assertEqual(checks.scope(small), 'host')
        self.assertEqual(checks.scope(small + ['game/play/pages.cpp']), 'game')
        self.assertEqual(checks.scope([]), 'all')
        for path in ('CMakeLists.txt', 'game/CMakeLists.txt', 'tools/sdl2.sh', 'engine/tests/a.cpp', 'other/foo',
                     'docs/CMakeLists.txt', '.github/workflows/ci.yml'):
            with self.subTest(path=path):
                self.assertEqual(checks.scope(['game/main.cpp', path]), 'all')

    def test_local_and_committed_changes(self):
        def git(*args):
            subprocess.run(['git', *args], cwd=self.root, check=True, stdout=subprocess.DEVNULL)

        git('init', '-q')
        git('config', 'user.name', 'Test')
        git('config', 'user.email', 'test@example.invalid')
        git('config', 'commit.gpgSign', 'false')
        for name in ('game', 'docs', 'engine'):
            (self.root / name).mkdir()
        (self.root / 'engine/old').write_text('one')
        git('add', '.')
        git('commit', '-qm', 'base')
        (self.root / 'docs/new file.md').touch()
        self.assertEqual(checks.changed(self.root), 'all')  # no origin/main
        git('update-ref', 'refs/remotes/origin/main', 'HEAD')
        self.assertEqual(checks.changed(self.root), 'host')
        git('add', '.')
        git('commit', '-qm', 'words')
        self.assertEqual(checks.changed(self.root), 'host')
        (self.root / 'game/new.cpp').touch()
        self.assertEqual(checks.changed(self.root), 'game')
        git('add', '.')
        self.assertEqual(checks.changed(self.root), 'game')
        (self.root / 'engine/old').write_text('another')
        self.assertEqual(checks.changed(self.root), 'all')
        (self.root / 'engine/old').write_text('one')
        git('mv', 'engine/old', 'docs/old.md')
        self.assertEqual(checks.changed(self.root), 'all')
        git('commit', '-qm', 'move')
        self.assertEqual(checks.changed(self.root), 'all')

    @patch('sys.stdout', new=io.StringIO())
    def test_host_tests_take_no_place_and_failures_survive(self):
        with patch.dict(os.environ), patch('checks.changed', return_value='host'), patch('work.heavy') as queue, \
                patch('work.subprocess.run') as host, patch('work.build') as build:
            host.return_value.returncode = 1
            self.assertEqual(work.run(self.root, self.root, self.root, 'check', []), 1)
            queue.assert_not_called()
            build.assert_not_called()
            build.return_value = 0
            self.assertEqual(work.run(self.root, self.root, self.root, 'check', ['all']), 1)
            build.assert_called_once_with(self.root, 'all', [])

    @patch('sys.stdout', new=io.StringIO())
    def test_game_runs_host_and_game_but_skips_engine_tests(self):
        with patch.dict(os.environ), patch('checks.changed', return_value='game'), patch('work.heavy'), \
                patch('work.subprocess.run') as host, patch('work.shutil.which', return_value='here'), \
                patch('work.tests', return_value=['rules_water']) as tests, patch('work.run_tests', return_value=0) as run:
            host.return_value.returncode = 0
            self.assertEqual(work.run(self.root, self.root, self.root, 'check', []), 0)
            self.assertIn('unittest', host.call_args_list[0].args[0])
            tests.assert_called_once_with(self.root / '.build/check', 'game')
            self.assertEqual(run.call_args.args[-1], ['all'])

    def test_named_check_fails_for_every_missing_name_even_when_other_tests_pass(self):
        with patch.dict(os.environ, CMAKE_BUILD_PARALLEL_LEVEL='1'), patch('work.subprocess.run'), \
                patch('work.shutil.which', return_value='here'), patch('work.run_tests', return_value=0) as run, \
                patch('work.tests', side_effect=[['rules_water'], ['view_shade', 'view_shown']]), \
                patch('work.sys.platform', 'win32'), patch('sys.stdout', new_callable=io.StringIO) as out:
            folder = self.root / 'engine/tests'
            folder.mkdir(parents=True)
            for name in ('view_shade', 'view_shaders'):
                (folder / (name + '.cpp')).touch()

            def passed(*args):
                print('100% tests passed out of 1')
                return 0

            run.side_effect = passed
            self.assertEqual(work.build(self.root, 'check', ['rules', 'view_shaders', 'view_shadow']), 1)
            self.assertEqual(run.call_args.args[-1], ['test_rules_water'])
            self.assertTrue(out.getvalue().splitlines()[-1].startswith('Check failed.'))
            self.assertIn('view_shaders: draws without a window', out.getvalue())
            self.assertIn('view_shadow: there is no such test. Did you mean view_shade?', out.getvalue())

    def test_whole_check_counts_only_tests_omitted_on_windows(self):
        with patch.dict(os.environ, CMAKE_BUILD_PARALLEL_LEVEL='1'), patch('work.subprocess.run'), \
                patch('work.shutil.which', return_value='here'), patch('work.run_tests', return_value=0), \
                patch('work.tests', side_effect=[['rules_water'], ['view_shade', 'view_shown']]), \
                patch('work.sys.platform', 'win32'), patch('sys.stdout', new_callable=io.StringIO) as out:
            folder = self.root / 'engine/tests'
            folder.mkdir(parents=True)
            for name in ('view_shade', 'view_shaders', 'system_input'):
                (folder / (name + '.cpp')).touch()
            self.assertEqual(work.build(self.root, 'all', []), 0)
            self.assertIn('2 Linux-only tests', out.getvalue().splitlines()[-1])
