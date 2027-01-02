"""The two walks must play the same steps without drawing at the same time."""
import contextlib
import io
import unittest
from unittest.mock import MagicMock, Mock, patch

import cost_pair
import reclaim


class PairedTests(unittest.TestCase):
    def test_choose_one_place_and_the_width_before_starting(self):
        with patch('work.run', return_value=0) as run:
            reclaim.main(['cost', '--compare', 'before', 'after', 'yard', '--limit', '0.1'])
            self.assertEqual(run.call_args.args[-1][1:], ('yard', 0.1))
            reclaim.main(['cost', '--compare', 'before', 'after'])
            self.assertEqual(run.call_args.args[-1][1:], ('walk', 0.5))
            for args in (['yard'], ['--compare', 'before', 'after', 'full'],
                         ['--compare', 'before', 'after', '--limit', 'nan']):
                with self.assertRaises(SystemExit):
                    reclaim.main(['cost', *args])

    def test_change_the_lead_after_each_turn(self):
        order, visits = [], []
        now = 0

        @contextlib.contextmanager
        def timing(home):
            visits.append(('in', len(order)))
            yield
            visits.append(('out', len(order)))

        def play(name, text):
            nonlocal now
            order.append((name, text))
            now += 45

        def player(args, **kwargs):
            self.assertEqual(args[-1], 'pair-yard')
            job = MagicMock()
            job.__enter__.return_value = job
            job.stdout = iter(['log line', 'turn 0', 'turn 30', 'turn 60'])
            job.stdin.write.side_effect = lambda text: play(args[0], text)
            job.wait.return_value = 0
            return job

        self.enterContext(patch('cost_pair.places.timing', timing))
        self.enterContext(patch('cost_pair.time.monotonic', lambda: now))
        with patch('cost_pair.subprocess.Popen', player), patch('sys.stdout', io.StringIO()):
            cost_pair.turns(['A', 'B'], [Mock(), Mock()], Mock(), 'yard')
        self.assertEqual(order, [(name, '+') for name in 'ABBAAB'])
        self.assertEqual(visits, [('in', 0), ('out', 3), ('in', 3), ('out', 6)])

    def test_a_failed_walk_stops_the_other(self):
        self.enterContext(patch('cost_pair.places.timing', return_value=contextlib.nullcontext()))
        jobs = [MagicMock(), MagicMock()]
        for job in jobs:
            job.__enter__.return_value = job
            job.stdout = iter(['turn 0'])
            job.wait.return_value = 1
        with patch('cost_pair.subprocess.Popen', side_effect=jobs), patch('sys.stdout', io.StringIO()):
            with self.assertRaisesRegex(SystemExit, 'walk failed'):
                cost_pair.turns(['A', 'B'], [Mock(), Mock()], Mock(), 'yard')
        jobs[1].kill.assert_called_once()
        jobs[1].stdin.write.assert_not_called()

    def test_paired_ranges(self):
        self.assertIn('higher', cost_pair.difference([(100, 100)]*12, 1))
        self.assertIn('lower', cost_pair.difference([(-100, 100)]*12, 1))
        self.assertIn('unclear', cost_pair.difference([(1, 100), (-1, 100)]*10, 1000))
        self.assertIn('too few', cost_pair.difference([(1, 1)], 1))

    def test_no_table_when_we_cannot_tell(self):
        rows = [dict(kind='frame', step=str(i*60), land='yard', x='1', y='2', rain='0', ms='10', mib='10')
                for i in range(20)]
        noisy = [dict(row, ms='8' if i % 2 else '12') for i, row in enumerate(rows)]
        for result in (cost_pair.report(rows, noisy), cost_pair.report(rows[:9], rows[:9])):
            self.assertIn('Cannot tell on this busy computer', result)
            self.assertNotIn('| Before', result)
        self.assertIn('| Before', cost_pair.report(rows, noisy, limit=5))

    def test_arrivals_and_different_walks(self):
        before = [dict(kind='frame', step=str(i), land='yard', x='1', y='2', rain='0', ms=ms, mib='10')
                  for i, ms in enumerate(['200'] + ['15', '16'] * 300)]
        after = [dict(r, ms='17') for r in before]
        table = cost_pair.report([dict(kind='load', step='0'), *before], after)
        self.assertIn('mean ms per picture +1.500', table)
        self.assertIn('late pictures per thousand +1000.000', table)
        after[-1]['x'] = '8'
        with self.assertRaisesRegex(SystemExit, 'same walk'):
            cost_pair.report(before, after)
