"""The two walks must play the same steps without drawing at the same time."""
import io
import unittest
from unittest.mock import MagicMock, Mock, patch

import cost_pair


class PairedTests(unittest.TestCase):
    def test_change_the_lead_after_each_turn(self):
        order = []

        def player(args, **kwargs):
            job = MagicMock()
            job.__enter__.return_value = job
            job.stdout = iter(['log line', 'turn 0', 'turn 180', 'turn 360'])
            job.stdin.write.side_effect = lambda text: order.append((args[0], text))
            job.wait.return_value = 0
            return job

        with patch('cost_pair.subprocess.Popen', player), patch('sys.stdout', io.StringIO()):
            cost_pair.turns(['A', 'B'], [Mock(), Mock()])
        self.assertEqual(order, [(name, '+') for name in 'ABBAAB'])

    def test_a_failed_walk_stops_the_other(self):
        jobs = [MagicMock(), MagicMock()]
        for job in jobs:
            job.__enter__.return_value = job
            job.stdout = iter(['turn 0'])
            job.wait.return_value = 1
        with patch('cost_pair.subprocess.Popen', side_effect=jobs), patch('sys.stdout', io.StringIO()):
            with self.assertRaisesRegex(SystemExit, 'walk failed'):
                cost_pair.turns(['A', 'B'], [Mock(), Mock()])
        jobs[1].kill.assert_called_once()
        jobs[1].stdin.write.assert_not_called()

    def test_paired_ranges(self):
        self.assertIn('higher', cost_pair.difference([(100, 100)]*12, 1))
        self.assertIn('lower', cost_pair.difference([(-100, 100)]*12, 1))
        self.assertIn('unclear', cost_pair.difference([(1, 100), (-1, 100)]*10, 1000))
        self.assertIn('too few', cost_pair.difference([(1, 1)], 1))

    def test_arrivals_and_different_walks(self):
        before = [dict(kind='frame', step=str(i), land='yard', x='1', y='2', rain='0', ms=ms, mib='10')
                  for i, ms in enumerate(['200', '15', '16'])]
        after = [dict(r, ms='17') for r in before]
        table = cost_pair.report([dict(kind='load', step='0'), *before], after)
        self.assertIn('mean ms per picture +1.500', table)
        self.assertIn('late pictures per thousand +1000.000', table)
        after[-1]['x'] = '8'
        with self.assertRaisesRegex(SystemExit, 'same walk'):
            cost_pair.report(before, after)
