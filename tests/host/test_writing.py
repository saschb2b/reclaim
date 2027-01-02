"""The counting script of the skill `writing`: what it reads, what it counts and what it asks somebody to look at again."""
import importlib.util
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / '.claude/skills/writing/scripts/count_lines.py'
SPEC = importlib.util.spec_from_file_location('count_lines', SCRIPT)
script = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(script)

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
