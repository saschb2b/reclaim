"""The sheet of a place: what it asks of `shot`, and that it counts what it says."""
import importlib.util
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
import reclaim
import sheet

HAS_PICTURES = all(importlib.util.find_spec(name) for name in ('numpy', 'PIL'))


class WordTests(unittest.TestCase):
    def test_the_place_goes_to_shot(self):
        given = reclaim.arguments().parse_args(['sheet', '--quick', 'OUT.png', 'x=10', 'y=20', 'wind=90'])
        self.assertTrue(given.quick)
        wanted = sheet.pictures_of_place(Path('there'), sheet.words_of(given.words), True)
        self.assertEqual([path.name for path, _ in wanted], ['dry-day.png', 'the-water-comes-day.png', 'long-after-day.png'])
        for _, words in wanted:
            self.assertTrue({'x=10', 'y=20', 'wind=90', 'look_x=10'} <= set(words))

    def test_no_word_is_given_twice(self):
        for path, words in sheet.pictures_of_place(Path('there'), {'x': '10', 'y': '20', 'clock': '0.9', 'wide': '1920'}, False):
            keys = [word.split('=')[0] for word in words]
            self.assertEqual(len(keys), len(set(keys)), path)

    def test_a_place_without_a_place_is_refused(self):
        for words in (['x=10'], ['x=10', 'y=20', 'dry']):
            with self.assertRaises(SystemExit):
                sheet.words_of(words)


@unittest.skipUnless(HAS_PICTURES, 'needs Pillow and NumPy')
class CountTests(unittest.TestCase):
    def picture(self, *patches, ground=(200, 200, 200)):
        from PIL import Image
        made = Image.new('RGB', (640, 360), ground)
        for colour, box in patches:
            made.paste(colour, box)
        return made

    def test_an_even_picture_is_light_and_bare(self):
        shares = sheet.count(self.picture())
        self.assertEqual((shares['dark'], shares['light'], shares['bare']), (0, 1, 1))
        self.assertFalse(sheet.is_good('dark', shares['dark']) or sheet.is_good('light', shares['light']))

    def test_half_in_the_shade(self):
        shares = sheet.count(self.picture(((30, 30, 30), (0, 0, 320, 360))))
        self.assertAlmostEqual(shares['dark'], .5, places=2)
        self.assertAlmostEqual(shares['light'], .5, places=2)

    def test_who_has_the_colour_of_the_ground_does_not_stand_out(self):
        stripes = [((150, 150, 150), (0, row, 640, row + 6)) for row in range(0, 360, 12)]
        ground = self.picture(*stripes)
        turned = self.picture(*[(colour, (0, box[1] + 6, 640, box[3] + 6)) for colour, box in stripes]).crop((300, 150, 348, 198))
        hidden, seen = ground.copy(), ground.copy()
        hidden.paste(turned, (300, 150))
        seen.paste((20, 20, 20), (300, 150, 348, 198))
        self.assertEqual([round(share, 1) for share in sheet.stands_out(hidden, ground)], [0])
        self.assertEqual([round(share, 1) for share in sheet.stands_out(seen, ground)], [1])

    def test_one_of_the_pack_behind_a_tree_is_a_fault_only_when_awake(self):
        her, black = (300, 60, 332, 108), (20, 20, 20)
        alone = self.picture((black, her))
        two = self.picture((black, her), (black, (100, 200, 148, 248)), (black, (300, 200, 348, 248)))
        opened = {'dry-alone': alone, 'dry-turned': self.picture(((90, 40, 160), her)), 'dry-asleep': alone, 'dry-awake': two}
        self.assertEqual([is_fine for _, is_fine in sheet.figures(opened, 'dry')], [True, True, False])
        self.assertIn('1 of 3 not found', sheet.figures(opened, 'dry')[2][0])

    def test_a_cut_keeps_only_that_part(self):
        import tempfile
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder, 'one.png')
            self.picture(((0, 0, 0), (0, 180, 640, 360))).save(path)
            self.assertEqual(sheet.from_file(f'{path}@0,0,1,0.5').getextrema(), ((200, 200),) * 3)


if __name__ == '__main__':
    unittest.main()
