"""What the player's waits and the chip's timestamps mean."""
import contextlib
import csv
import io
from pathlib import Path
import tempfile
import unittest
from unittest import mock

import cost


class CostTests(unittest.TestCase):
    def test_two_fresh_downloads_are_each_started_twice(self):
        copies = []

        def launch(args, check):
            self.assertTrue(check)
            program, _, target, *rest = args
            copies.append(program)
            self.assertEqual(rest, ['0', '1', 'start'])
            self.assertEqual(program.read_bytes(), b'game')
            with target.open('w', newline='') as file:
                writer = csv.writer(file)
                writer.writerows([['kind', 'step', 'x', 'time'], ['loading', '', '', 1], ['start', 0, 3, 1.032]])

        with tempfile.TemporaryDirectory() as folder, mock.patch.object(cost.subprocess, 'run', launch):
            root = Path(folder)
            program = root / 'game'
            program.write_bytes(b'game')
            with contextlib.redirect_stdout(io.StringIO()):
                cost.run(root, 'fresh', program)
            self.assertEqual(copies, [copies[0], copies[0], copies[2], copies[2]])
            self.assertNotEqual(copies[0], copies[2])
            self.assertTrue(program.exists())
            self.assertFalse(any(copy.exists() for copy in copies))
            self.assertEqual(len(list((root / '.build/cost').glob('*.csv'))), 4)

    def test_p99_is_the_first_value_covering_99_percent(self):
        pictures = [{'kind': 'frame', 'ms': str(n), 'step': str(101 - n)} for n in range(1, 101)]
        rows = [{'kind': 'load', 'ms': '8000'}, *reversed(pictures), {'kind': 'shader', 'ms': '200'}]
        middle, slow, worst = cost.distribution(cost.frames(rows))
        self.assertEqual((middle, slow, worst['step']), (50.5, 99, '1'))
        self.assertEqual(cost.distribution(pictures[:2])[1], 2)

    def test_the_first_draw_can_freeze_the_last_loading_picture(self):
        rows = [{'kind': 'loading', 'time': 100.5}, {'kind': 'loading', 'time': 101},
                {'kind': 'start', 'time': 131, 'step': '7', 'x': '10'}]
        self.assertEqual(cost.start('Warm', rows, 100), '| Warm | 0.50 | 1.00 | 31.00 | 30000.0 | 7 of 10 | no |')
        rows[1]['land'] = 'notice'
        self.assertTrue(cost.start('Cold', rows, 100).endswith('| yes |'))
        self.assertIn('| 1.00 | - | 31.00 |', cost.start('Short', rows[1:], 100))

    def test_budget_counts_only_over_one_sixtieth(self):
        pictures = [dict(ms=str(ms), step='6', land='yard', x='3', y='4', mib='170') for ms in (16.666, 16.667, 22)]
        self.assertIn('yard 3,4 step 6 | 2 | 170.0 |', cost.summary('720p', pictures))

    def test_arrivals_are_left_out_only_for_pauses_in_play(self):
        rows = [dict(kind='frame', step=i, ms=t, land='heath', x=9, y=2) for i, t in enumerate([99, 2, 55, 24])]
        rows += [dict(kind='load', step=0), dict(kind='load', step=2)]
        rows += [dict(kind='late', step=2, land='lens'), dict(kind='late', step=3, land='wide shore')]
        self.assertNotIn('lens', cost.pauses('720p', rows))
        self.assertIn('wide shore at 3', cost.pauses('720p', rows))
        self.assertIn('away from arrivals: 1', cost.pauses('720p', rows))
        self.assertIn('24.00 ms', cost.pauses('720p', rows))
        self.assertEqual(cost.distribution(cost.frames(rows))[2]['ms'], 99)

    def test_small_parts_add_up_and_dry_pictures_have_no_rain(self):
        def shader(step, name, ms):
            return {'kind': 'shader', 'step': step, 'land': name, 'ms': ms}
        rows = [{'kind': 'frame', 'step': n} for n in range(2)]
        rows += [shader(0, 'rain', 2), shader(0, 'shade of plants', 1), shader(0, 'shade of walls', 3)]
        self.assertIn('did not give', cost.parts(rows))
        rows.append(shader(1, 'lake', 1))
        table = cost.parts(rows)
        self.assertIn('| Rain | 1 | 2.000 | 1.000 |', table)
        self.assertIn('| Shadows | 1 | 4.000 | 2.000 |', table)
        self.assertIn('| Water | 1 | 1.000 | 0.500 |', table)
        self.assertIn('3.500 ms at the median and 6.000 ms at P99', table)
        rows.append(dict(kind='load', step=0))
        self.assertIn('1.000 ms at P99', cost.parts(rows))

    def test_driver_work_is_part_of_elapsed_time_and_arrivals_stay_out(self):
        rows = [dict(kind='load', step=0)]
        for n in range(3):
            rows.append(dict(kind='stage', step=n, land='Scene', ms=100 if not n else n * 2, driver_ms=n, cpu_ms=1))
        self.assertIn('| Scene | 3.000 | 1.500 | 1.000 |', cost.stages(rows))
        self.assertEqual(cost.part('hero in his cell'), 'Figures')
        self.assertEqual(cost.part('air'), 'Air and fog')
