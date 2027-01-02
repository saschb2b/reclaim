"""The scripts of the skill `writing`. One counts what people say, and one reads the page of a storyboard."""
import importlib.util
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = ROOT / '.claude/skills/writing/scripts'
SCRIPT = SCRIPTS / 'count_lines.py'
BOARD = SCRIPTS / 'board.py'
HAS_PICTURES = importlib.util.find_spec('PIL')


def load(file):
    spec = importlib.util.spec_from_file_location(file.stem, file)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


script, board = load(SCRIPT), load(BOARD)

TELEGRAM = '''# A page

## The yard

> **Gran:** I'm asleep.
> **Taper:** Got you!
> **Gran:** Doesn't count.
> **Taper:** Again!
'''
TALK = '''## The yard

She stands up slowly.

> **Gran:** I've been up since five, and I would like to sit here a little longer.
> **Taper:** Can I sit with you?
> **Gran:** Of course you can, there is enough room for both of us.
> **Taper:** Thank you.
'''


class CountTests(unittest.TestCase):
    def test_it_reads_lines_with_their_speaker_and_their_part(self):
        found = script.parts(TELEGRAM + '\nNobody says this.\n\n### Later\n\n> **Okka:** Sit down.\n> A quote of somebody else\n')
        self.assertEqual(list(found), ['The yard', 'Later'])
        self.assertEqual(found['The yard'][0], ('Gran', "I'm asleep."))
        self.assertEqual(found['Later'], [('Okka', 'Sit down.')])

    def test_it_counts_words_as_a_reader_does(self):
        self.assertEqual(len(script.words("I've been up since five, girl.")), 6)
        self.assertEqual(script.measure(script.parts(TALK)['The yard']), (4, 34, 8.5, 15, 25, 1))

    def test_it_finds_a_scene_in_which_nobody_says_a_whole_thought(self):
        remarks = list(script.remarks(script.parts(TELEGRAM)['The yard']))
        self.assertEqual(len(remarks), 2)
        self.assertEqual(list(script.remarks(script.parts(TALK)['The yard'])), [])
        self.assertEqual(list(script.remarks([('Jelle', 'No.')])), [], 'one line is no scene')

    def test_it_finds_somebody_who_only_asks(self):
        long = 'I have walked for three days and I would like to sit down now.'
        remarks = list(script.remarks([('Taper', long), ('Fenna', 'Who is that?'), ('Fenna', 'Where do you come from?'), ('Fenna', 'Are you staying with us tonight?')]))
        self.assertEqual(remarks, ['Fenna only asks'])

    def test_it_finds_words_that_come_back_in_several_parts(self):
        pages = '\n'.join(f'## {part}\n\n> **Gran:** The {word} is on the table.\n' for part, word in (('1', 'jam'), ('2', 'jam'), ('3', "jam's lid"), ('4', 'goat'), ('5', 'goat')))
        found = dict(script.returning(script.parts(pages)))
        self.assertEqual(found, {'jam': ['1', '2', '3'], 'table': ['1', '2', '3', '4', '5']})
        self.assertEqual(script.returning(script.parts(pages.replace('jam', 'Gran'))), [('table', ['1', '2', '3', '4', '5'])], 'the name of somebody who speaks is no link')

    def test_common_words_and_people_do_not_count_as_coming_back(self):
        pages = '\n'.join(f'## {part}\n\n> **Taper:** I always thought that Rike was there. Hens like her.\n' for part in '123')
        self.assertEqual([word for word, _ in script.returning(script.parts(pages))], ['hen'])

    def test_it_finds_somebody_who_says_more_than_fits_on_the_screen(self):
        fits = 'I have walked for three days, and I would like to sit down now. May I put this here for a while?'
        remarks = list(script.remarks([('Taper', fits), ('Okka', fits + ' It is heavy, and I do not want to drop it.')]))
        self.assertEqual(remarks, ['Okka says 33 words with 139 letters at once, which need 5 rows: "I have walked for three ..."'])

    def test_it_allows_23_words_or_115_letters_at_once(self):
        for said, many in (('so ' * 22 + 'so.', 0), ('so ' * 23 + 'so.', 1), ('abcdefg ' * 14 + 'ab.', 0), ('abcdefg ' * 14 + 'abc.', 1)):
            self.assertEqual(len(list(script.remarks([('Okka', said)]))), many, said)

    def test_it_runs_on_a_page_of_ours_and_on_one_without_lines(self):
        ran = subprocess.run([sys.executable, str(SCRIPT), str(ROOT / 'docs/TEN-MINUTES.md'), str(ROOT / 'README.md')], capture_output=True, text=True, encoding='utf-8', check=True)
        self.assertIn('| **All** |', ran.stdout)
        self.assertIn('Nobody says anything here', ran.stdout)


if __name__ == '__main__':
    unittest.main()


CELL = '| <img src="bench/{0:02}.png" width="420" alt="{1}"><br>**{0}.** {2} |'
GOOD = ('Gran sits on a bench', 'Gran is asleep.<br>**The player:** creeps.<br>**If not:** she waits.'), ('Taper touches her', 'Taper has won.')


def picture(wide, high):
    """The smallest PNG of this size that one can open"""
    def part(name, data):
        return struct.pack('>I', len(data)) + name + data + struct.pack('>I', zlib.crc32(name + data))
    return b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', wide, high, 8, 0, 0, 0, 0)) + part(b'IDAT', zlib.compress((b'\0' + b'\x80' * wide) * high)) + part(b'IEND', b'')


class BoardTests(unittest.TestCase):
    def page(self, cells=GOOD, state='**State:** proposal. It belongs to a script.', shape=(960, 540)):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        page = Path(folder.name) / 'bench.md'
        (page.parent / 'bench').mkdir()
        for number in range(1, len(cells) + 1):
            (page.parent / f'bench/{number:02}.png').write_bytes(picture(*shape))
        rows = '\n'.join(CELL.format(number, sees, below) for number, (sees, below) in enumerate(cells, 1))
        page.write_text(f'# The bench\n\n{state}\n\n## Summer\n\n| |\n| --- |\n{rows}\n', encoding='utf-8')
        return page

    def remarks(self, page):
        _, state, cells = board.read(page.read_text(encoding='utf-8'))
        return list(board.remarks(page, state, cells))

    def test_it_reads_what_stands_on_a_page(self):
        page = self.page()
        title, state, cells = board.read(page.read_text(encoding='utf-8'))
        self.assertEqual((title, state), ('The bench', 'proposal'))
        self.assertEqual(cells[1], ('Summer', 'bench/02.png', 'Taper touches her', 2, 'Taper has won.'))
        self.assertEqual(self.remarks(page), [])

    def test_two_pictures_can_stand_in_one_row(self):
        cells = board.read(CELL.format(1, 'a', 'One.') + CELL.format(2, 'b', 'Two.')[1:])[2]
        self.assertEqual([(number, below) for _, _, _, number, below in cells], [(1, 'One.'), (2, 'Two.')])

    def test_it_says_what_is_missing(self):
        for what, given, said in (
                ('no state', {'state': ''}, 'The page needs a line "**State:** ...", with one of: proposal, decided, in the game'),
                ('no words for somebody who cannot see it', {'cells': (('', 'Gran is asleep.'),)}, '1: say in alt="..." what one sees, for somebody who cannot see it'),
                ('too many words', {'cells': (('Gran', 'so ' * 31),)}, '1: 31 words stand below it, and 30 are the most'),
                ('two things at once', {'cells': (('Gran', 'She stands up and then goes in.'),)}, '1: "and then" belongs into a picture of its own'),
                ('another shape', {'cells': (('Gran', 'She sleeps.'),), 'shape': (400, 300)}, '1: bench/01.png is 400 x 300, and not 16 to 9')):
            with self.subTest(what):
                self.assertEqual(self.remarks(self.page(**given)), [said])

    def test_it_says_when_a_picture_is_not_there_or_stands_in_the_wrong_place(self):
        page = self.page()
        (page.parent / 'bench/02.png').unlink()
        self.assertEqual(self.remarks(page), ['2: bench/02.png is not there'])
        page.write_text(page.read_text(encoding='utf-8').replace('**1.**', '**3.**').replace('02.png', '01.png'), encoding='utf-8')
        self.assertEqual(self.remarks(page), ['Picture 3 stands where 1 belongs'])
        self.assertEqual(list(board.remarks(page, 'decided', [])), ['There is no picture on this page'])

    def test_every_board_of_ours_is_complete(self):
        for page in sorted((ROOT / 'docs/boards').glob('*.md')):
            with self.subTest(page.name):
                self.assertEqual(self.remarks(page), [])

    def test_a_row_is_as_long_as_leaves_the_fewest_gaps(self):
        for chapters, wide in (((2,), 2), ((4,), 2), ((6,), 3), ((8,), 2), ((9,), 3), ((2, 6, 2), 2)):
            with self.subTest(chapters):
                cells = [(chapter, '', '', 1, '') for chapter, many in enumerate(chapters) for _ in range(many)]
                self.assertEqual(board.columns_for(cells), wide)

    @unittest.skipUnless(HAS_PICTURES, 'needs Pillow')
    def test_it_makes_a_sheet(self):
        page = self.page(shape=(160, 90))
        out = page.parent / 'sheet.png'
        ran = subprocess.run([sys.executable, str(BOARD), str(page), str(out)], capture_output=True, text=True, encoding='utf-8', check=True)
        self.assertIn('bench.md: 2 pictures, all there', ran.stdout)
        self.assertEqual(board.size(out)[0], 1508)
