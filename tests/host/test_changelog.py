"""The entries of the next release (changelog.d/), and what a release makes of them."""
import re
import tempfile
import unittest
from pathlib import Path

import changelog

ROOT = Path(__file__).resolve().parents[2]
LOG = '# Changelog\n\nIntro.\n\n## Unreleased\n\n## 0.0.9 (2026-12-22)\n\n- Old. Kept.\n'


class ChangelogTests(unittest.TestCase):
    def folder(self, **files):
        place = tempfile.TemporaryDirectory()
        self.addCleanup(place.cleanup)
        root = Path(place.name)
        for name, text in ({'CHANGELOG.md': LOG, 'changelog.d/README.md': '# How\n'} | {key.replace('__', '/') + '.md': text for key, text in files.items()}).items():
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            (root / name).write_text(text, encoding='utf-8', newline='\n')
        return root

    def test_a_release_moves_all_entries_in_the_order_of_the_areas(self):
        root = self.folder(**{'changelog.d__fixes__crash': '- **No crash.** Repaired.\n', 'changelog.d__heath__b': '- **A pack.** With\n  a guard.\n',
                              'changelog.d__heath__a': '- **Lee.** Behind stones.\n- **Gusts.** They tell first.\n'})
        self.assertEqual(list(changelog.problems(root)), [])
        self.assertEqual(changelog.release('0.1.0-beta.1', root, '2026-12-29'), 3)
        self.assertEqual((root / 'CHANGELOG.md').read_bytes().decode('utf-8'), (
            '# Changelog\n\nIntro.\n\n## Unreleased\n\n## 0.1.0-beta.1 (2026-12-29)\n\n### The heath\n\n- **Lee.** Behind stones.\n'
            '- **Gusts.** They tell first.\n- **A pack.** With\n  a guard.\n\n### Fixes\n\n- **No crash.** Repaired.\n\n'
            '## 0.0.9 (2026-12-22)\n\n- Old. Kept.\n'))
        self.assertEqual([path.name for path in (root / 'changelog.d').rglob('*')], ['README.md'])
        self.assertEqual(changelog.unreleased(root), '')
        self.assertRaises(SystemExit, changelog.release, '0.1.0-beta.2', root)  # nothing new

    def test_no_version_twice_and_no_wrong_entry(self):
        root = self.folder(**{'changelog.d__looks__rain': '- **Rain.** Wet.\n'})
        self.assertRaises(SystemExit, changelog.release, '0.0.9', root)
        wrong = {'changelog.d__looks__plain': 'Rain.\n', 'changelog.d__looks__margin': '- **Rain.** Wet\nand cold.\n', 'changelog.d__looks__gap': '- **A.** B.\n\n- **C.** D.\n',
                 'changelog.d__looks__thin': '- **A.** B.\n- C. D.\n', 'changelog.d__combat__x': '- **A.** B.\n', 'changelog.d__loose': '- **A.** B.\n'}
        for name, text in wrong.items():
            with self.subTest(name):
                root = self.folder(**{name: text})
                self.assertTrue(list(changelog.problems(root)))
                self.assertRaises(SystemExit, changelog.release, '1.0.0', root)
                self.assertEqual((root / 'CHANGELOG.md').read_text(encoding='utf-8'), LOG)

    def test_what_a_version_has_told_is_no_news(self):
        news = {'changelog.d__looks__rain': '- **Rain.** Wet\n  and cold.\n- **Snow.** White.\n'}
        root = self.folder(**news)
        changelog.release('0.1.0', root)
        merged = self.folder(CHANGELOG=(root / 'CHANGELOG.md').read_text(encoding='utf-8'), **news, **{'changelog.d__looks__sun': '- **Snow.** Gone.\n'})  # git did not know that the release has taken them
        found = list(changelog.problems(merged))
        self.assertEqual(['- **Rain.** Wet', '- **Snow.** White.'], [one.partition('CHANGELOG.md: ')[2] for one in found])

    def test_the_section_of_a_version(self):
        text = LOG.replace('## 0.0.9', '## 0.1.0-beta.10 (2027-01-02)\n\nTen.\n\n## 0.1.0-beta.1 (2026-12-25)\n\nOne.\n\n## 0.0.9')
        self.assertEqual([changelog.section(text, version) for version in ('0.1.0-beta.1', '0.1.0-beta.10', '0.0.9', '0.1.0', '0.0')],
                         ['One.', 'Ten.', '- Old. Kept.', None, None])


class RepositoryTests(unittest.TestCase):
    def test_the_entries_of_the_next_release(self):
        self.assertEqual(list(changelog.problems()), [])
        self.assertIn(f'\n{changelog.UNRELEASED}\n', (ROOT / 'CHANGELOG.md').read_text(encoding='utf-8'))
        table = (ROOT / 'changelog.d/README.md').read_text(encoding='utf-8')
        self.assertEqual(re.findall(r'^ *\| `(\w+)` \| ([^|]+?) \|', table, re.M), list(changelog.AREAS.items()))


if __name__ == '__main__':
    unittest.main()
