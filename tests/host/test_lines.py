"""One page to read and to play."""
import re
import unittest

import lines


class LinesTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.font = lines.widths()
        cls.page = lines.SCRIPT.read_text(encoding='utf-8')

    def test_game_reads_the_page_by_name(self):
        before, jam, later = self.page.partition('### Jam\n')
        body, head, rest = later.partition('### DidYouLook')
        self.assertTrue(jam and head)
        moved = before.replace('### AtTheGate', jam + body + '### AtTheGate') + head + rest
        self.assertEqual(lines.pack(self.page, self.font), lines.pack(moved, self.font))

    def test_actions_and_speakers(self):
        page = self.page.replace('### GotYou', '''### GotYou
A note for the actor.
> **Harm:** "Yes."
> *Silence 1.5 s*
> *Knock*
> **Okka:** No.''')
        packed = lines.pack(page, self.font)
        self.assertNotIn('actor', packed)
        self.assertIn(r'\"Yes.\"', packed)
        self.assertRegex(packed, r'(?s)kGotYou\[\].*kThem.*kSilent.*1\.5.*kKnock.*kOkka')

    def test_at_the_cart(self):
        packed = lines.pack(self.page, self.font)
        self.assertIn("kHalfBarrel[]", packed)
        self.assertIn("kHarmsBottle[]", packed)
        self.assertEqual(packed.count("kTieBottle"), 1)
        self.assertNotIn("Take Gran", packed)  # the sign by the jar

    def test_marks_the_bad_line(self):
        for body, why in [('### Jam', 'second Jam'), ('### Unknown', 'unknown passage'),
                          ('> **Who:** Here.', 'unknown speaker'), ('> *Silence -1 s*', 'unknown action'),
                          ('> **Taper** Yes.', 'expected'), ('> **Gran:** â˜ƒ', 'no letter')]:
            page = self.page.replace('### GotYou', '### GotYou\n' + body)
            number = page[:page.index('### GotYou')].count('\n') + 2
            with self.assertRaisesRegex(ValueError, f':{number}: {why}'):
                lines.pack(page, self.font)

    def test_missing_and_extra(self):
        page = re.sub(r'### Jam.*?### DidYouLook', '### DidYouLook', self.page, flags=re.S)
        with self.assertRaisesRegex(ValueError, 'missing or empty passage Jam'):
            lines.pack(page, self.font)
        with self.assertRaisesRegex(ValueError, 'single call'):
            lines.pack(self.page.replace('### Jam', '### Jam\n> **Gran:** One.'), self.font)

    def test_four_rows_in_the_real_letters(self):
        word = 'W'
        while lines.rows(word + ' ' + word, self.font) == 1:
            word += 'W'
        self.assertEqual(lines.rows(' '.join([word] * 4), self.font), 4)
        lines.step('> **Gran:** ' + ' '.join([word] * 4), False, self.font)
        with self.assertRaisesRegex(ValueError, 'needs 5 rows'):
            lines.step('> **Gran:** ' + ' '.join([word] * 5), False, self.font)
        self.assertLess(lines.rows(' '.join([word.replace('W', 'i')] * 5), self.font), 4)
        with self.assertRaisesRegex(ValueError, 'wider than one row'):
            lines.step('> **Gran:** ' + word * 3, False, self.font)
