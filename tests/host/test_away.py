"""Programs from GitHub, without GitHub: what it asks for, what it does not ask for twice, and that a build without tests is never the passed check."""
import contextlib
import io
import re
import subprocess
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import away
import reclaim

COMMIT = '0123456789abcdef0123456789abcdef01234567'
WORKFLOW = (ROOT / '.github/workflows/ci.yml').read_text(encoding='utf-8')


class GitHub:
    """Answers as GitHub does, and remembers what it was asked."""
    def __init__(self, laid=False, ends=('success',), knows=True, says=''):
        self.laid, self.ends, self.knows, self.says, self.going, self.calls = laid, list(ends), knows, says, False, []
        self.pictures = {'noon.png': b'picture', away.SAID: b'> shot noon.png\n9 seconds\n'}

    def __call__(self, *words, may_fail=False):
        words = [str(word) for word in words]
        self.calls.append(words[:2] if words[0] != 'api' else ['api'])
        if words[:2] == ['workflow', 'run']:
            self.going, self.given = True, words
            return self.says
        if words[:2] == ['run', 'download'] and 'Pictures' in words:
            for name, what in self.pictures.items():
                (Path(words[-1]) / name).write_bytes(what)
            return '' if self.pictures else None
        if words[:2] == ['run', 'download']:
            for name in ('shot', 'reclaim'):
                (Path(words[-1]) / (name + away.SYSTEMS[sys.platform][1])).write_bytes(b'program')
            return ''
        if words[:2] == ['run', 'view']:
            return 'Programs\tBuild\t2027-01-02T03:04:05Z game/look/hat.cpp:7:9: error: expected a hat\nProgram\tBuild\t2027-01-02T03:04:05Z ninja: build stopped'
        if '/artifacts?name=' in words[1]:
            return '77' if self.laid else ''
        if '/workflows/' in words[1]:
            return '77' if self.going else ''
        if '/commits/' in words[1]:
            return COMMIT if self.knows else None
        self.going, end = False, self.ends.pop(0)
        self.laid = end == 'success'
        return end


@unittest.skipUnless(sys.platform in away.SYSTEMS, 'GitHub builds for Windows and Linux')
class AwayTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        for patch in (mock.patch.object(away.time, 'sleep'), mock.patch.object(away.shutil, 'which', return_value='gh')):
            patch.start()
            self.addCleanup(patch.stop)

    def ask(self, hub, names=('shot',), changed='', of='HEAD'):
        answers = {'fetch': '', 'status': changed}

        def git(*words, **_):
            if words[0] == 'rev-parse':
                return COMMIT if words[-1] != 'HEAD' or of == 'HEAD' else 'f' * 40
            if words[0] == 'archive':
                with zipfile.ZipFile(words[2].partition('=')[2], 'w') as pack:
                    pack.writestr('game/words.md', f'the words of {words[3]}')
            return answers.get(words[0])

        said = io.StringIO()
        with mock.patch.object(away, 'gh', hub), contextlib.redirect_stdout(said):
            try:
                result = away.main(self.root, git, 'some/where', list(names), of)
            except SystemExit as stop:
                result = str(stop.code)
        return result, said.getvalue()

    def test_it_builds_once_and_then_it_is_here(self):
        hub = GitHub()
        result, said = self.ask(hub)
        self.assertEqual(result, 0)
        self.assertIn(f'commit={COMMIT}', hub.given)
        self.assertEqual(hub.given[hub.given.index('--ref') + 1], 'main', 'the recipe is always the newest one')
        self.assertIn(f'.build/github/{COMMIT[:8]}/shot', said)
        calls = len(hub.calls)
        self.assertEqual(self.ask(hub, ('shot', 'reclaim'))[0], 0)
        self.assertEqual(len(hub.calls), calls, 'what lies here is not asked for again')

    def test_a_newer_program_says_which_run_it_is(self):
        hub = GitHub(says='https://github.com/some/where/actions/runs/88')
        self.assertIn('/runs/88', self.ask(hub)[1])

    def order(self, hub, *looks, changed=''):
        said = io.StringIO()
        git = lambda *words, **_: {'status': changed, 'rev-parse': COMMIT}.get(words[0], '')
        with mock.patch.object(away, 'gh', hub), contextlib.redirect_stdout(said):
            try:
                result = away.draw(git, 'some/where', self.root / 'mine', looks or ['shot noon.png'], 'HEAD')
            except SystemExit as stop:
                result = str(stop.code)
        return result, said.getvalue()

    def test_github_draws_what_one_orders(self):
        (self.root / 'mine').mkdir()
        (self.root / 'mine/noon.png').write_bytes(b'the one from before')
        hub = GitHub(says='https://github.com/some/where/actions/runs/88')
        result, said = self.order(hub, 'shot noon.png', 'shot night.png clock=0.9')
        self.assertEqual(result, 0)
        self.assertIn('looks=shot noon.png\nshot night.png clock=0.9', hub.given)
        self.assertIn(f'commit={COMMIT}', hub.given)
        self.assertEqual([one.name for one in (self.root / 'mine').iterdir()], ['noon.png'], 'nothing else stays there')
        self.assertEqual((self.root / 'mine/noon.png').read_bytes(), b'picture')
        self.assertIn('9 seconds', said)

    def test_a_picture_that_fails_does_not_keep_the_others(self):
        says = 'https://github.com/some/where/actions/runs/88'
        result, said = self.order(GitHub(says=says, ends=['failure']))
        self.assertEqual(result, 1)
        self.assertIn('noon.png', said)
        hub = GitHub(says=says, ends=['failure'])
        hub.pictures = {}
        result, said = self.order(hub)
        self.assertEqual(result, 1)
        self.assertIn('expected a hat', said)

    def test_it_draws_only_what_you_have_pushed(self):
        hub = GitHub(says='https://github.com/some/where/actions/runs/88')
        self.assertIn('only here', self.order(hub, changed=' M game/look/hat.cpp')[0])
        self.assertNotIn(['workflow', 'run'], hub.calls)
        self.assertIn('newer', self.order(GitHub())[0])

    def test_what_somebody_has_built_is_only_brought(self):
        hub = GitHub(laid=True)
        self.assertEqual(self.ask(hub)[0], 0)
        self.assertNotIn(['workflow', 'run'], hub.calls)

    def test_it_waits_for_a_run_that_is_going(self):
        hub = GitHub()
        hub.going = True
        self.assertEqual(self.ask(hub)[0], 0)
        self.assertNotIn(['workflow', 'run'], hub.calls)

    def test_a_run_that_something_newer_has_stopped_is_asked_for_again(self):
        hub = GitHub(ends=['cancelled'] * 9)
        self.assertIn('three times', self.ask(hub)[0])
        self.assertEqual(hub.calls.count(['workflow', 'run']), away.TRIES)
        hub = GitHub(ends=['cancelled', 'success'])
        self.assertEqual(self.ask(hub)[0], 0)
        self.assertEqual(hub.calls.count(['workflow', 'run']), 2)

    def test_it_says_what_does_not_compile(self):
        result, said = self.ask(GitHub(ends=['failure']))
        self.assertEqual(result, 1)
        self.assertIn('hat.cpp:7:9: error: expected a hat', said)
        self.assertNotIn('ninja', said)

    def test_it_never_builds_something_else_than_you_have(self):
        hub = GitHub()
        self.assertIn('only here', self.ask(hub, changed=' M game/look/hat.cpp')[0])
        self.assertNotIn(['workflow', 'run'], hub.calls)
        hub = GitHub(knows=False)
        self.assertIn('Push it first', self.ask(hub)[0])
        self.assertNotIn(['workflow', 'run'], hub.calls)
        self.assertEqual(self.ask(GitHub(), changed=' M game/look/hat.cpp', of='origin/main')[0], 0, 'an older commit has nothing to do with what is changed here')

    def test_another_commit_brings_its_models_and_words(self):
        folder = self.root / '.build/github' / COMMIT[:8]
        self.assertNotIn('RECLAIM_FILES', self.ask(GitHub())[1])
        for _ in range(2):  # the programs are here already, and the second time the files are, too
            self.assertIn(f'export RECLAIM_FILES={(folder / "game").as_posix()}', self.ask(GitHub(), of='origin/main')[1])
            self.assertEqual((folder / 'game/words.md').read_text(), f'the words of {COMMIT}')
        self.assertFalse((folder / 'game.zip').exists())

    def test_only_the_last_few_stay(self):
        for at in range(7):
            (self.root / '.build/github' / f'{at:08x}').mkdir(parents=True)
        keeps = self.root / '.build/github/my-pictures'
        keeps.mkdir()
        self.ask(GitHub())
        stays = [one.name for one in (self.root / '.build/github').iterdir()]
        self.assertEqual(len(stays), away.KEEP + 1)
        self.assertIn(COMMIT[:8], stays)
        self.assertIn('my-pictures', stays)


class ConnectionTests(unittest.TestCase):
    LOST = 1, 'Get "https://api.github.com/": net/http: TLS handshake timeout'

    def ask(self, *ends, words=('api', 'repos/some/where')):
        """What one gets when `gh` ends like this, try after try, and how many tries it took."""
        ends = [subprocess.CompletedProcess([], code, '77\n', said) for code, said in ends]
        with mock.patch.object(away.subprocess, 'run', side_effect=ends) as run, mock.patch.object(away.time, 'sleep'):
            try:
                result = away.gh(*words)
            except SystemExit as stop:
                result = str(stop.code)
        return result, run.call_count

    def test_a_lost_connection_gets_two_more_tries(self):
        self.assertEqual(self.ask(self.LOST, self.LOST, (0, '')), ('77', 3))
        self.assertEqual(self.ask(self.LOST, self.LOST, self.LOST), (self.LOST[1], 3))

    def test_a_refusal_ends_it_at_once(self):
        refused = 1, 'gh: Not Found (HTTP 404)'
        self.assertEqual(self.ask(refused), (refused[1], 1))

    def test_nothing_is_started_twice(self):
        self.assertEqual(self.ask(self.LOST, words=('workflow', 'run', 'ci.yml')), (self.LOST[1], 1))


class WorkflowTests(unittest.TestCase):
    def test_programs_without_a_test_are_never_the_passed_check(self):
        gate = WORKFLOW[WORKFLOW.index('\n  gate:'):]
        self.assertRegex(gate, r"name: \$\{\{ inputs\.programs && 'Programs only' \|\|")
        self.assertEqual(WORKFLOW.count("'CI gate'"), 1)

    def test_programs_of_another_commit_never_go_into_the_cache_of_main(self):
        save = WORKFLOW[WORKFLOW.index('actions/cache/save@'):]
        self.assertRegex(save, r"if: .*github\.ref == 'refs/heads/main' && !inputs\.programs\n")
        self.assertEqual(WORKFLOW.count('ref: ${{ inputs.commit }}'), 2)

    def test_the_command_offers_what_github_lays_down(self):
        laid = re.search(r'\n      PROGRAMS: (.+)', WORKFLOW)[1].split()
        offered = next(action for action in reclaim.arguments()._subparsers._group_actions[0].choices['build']._actions if action.dest == 'names').choices
        self.assertEqual(set(offered) - {'rules'}, set(laid))
        self.assertEqual(reclaim.PROGRAMS, tuple(laid))
        for words in (['build', '--github', 'rules'], ['build', '--of', 'origin/main', 'shot'], ['draw', 'there', 'noon.png'], ['heavy', '--first', 'shot']):
            with self.assertRaises(SystemExit), contextlib.redirect_stderr(io.StringIO()):
                reclaim.main(words)


if __name__ == '__main__':
    unittest.main()
