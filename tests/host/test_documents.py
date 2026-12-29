"""The documents, the skills and the agents name files, headings and commands. Here all of them have to be there, and nothing that belongs to one computer or one
person may stand in this public repository."""
import contextlib
import io
import re
import shlex
import subprocess
import unittest
from pathlib import Path

import engine
import reclaim

ROOT = Path(__file__).resolve().parents[2]
OTHERS = ('engine/third_party/', 'engine/docs/', 'engine/tools/', engine.FIGURES)  # come from elsewhere and are kept as they are there
MADE_UP = ('engine/core/log.cpp', 'engine/tests/core_log.cpp', 'engine/tests/system_desktop_entry.cpp')  # speak of homes that nobody has


def files():
    """Everything that git has or would take."""
    listed = subprocess.run(['git', '-C', str(ROOT), 'ls-files', '-z', '--cached', '--others', '--exclude-standard'], capture_output=True, check=True).stdout
    return [name for name in listed.decode('utf-8').split('\0') if name and (ROOT / name).is_file()]


def text(name):
    """A file as text, or None if it is none."""
    data = (ROOT / name).read_bytes()
    try:
        return None if b'\0' in data else data.decode('utf-8')
    except UnicodeDecodeError:
        return None


FILES = files()
PAGES = [name for name in FILES if name.endswith('.md') and (name in engine.OURS or not name.startswith(OTHERS))]


def prose(words):
    return re.sub(r'^(```|~~~).*?^\1', '', words, flags=re.S | re.M)


def slug(heading):
    """The name that GitHub gives to a heading."""
    return re.sub(r'[^\w\- ]', '', re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', heading).lower()).strip().replace(' ', '-')


class DocumentTests(unittest.TestCase):
    def test_every_link_leads_somewhere(self):
        for page in PAGES:
            for address in re.findall(r'\]\(<?([^)\s>]+)', prose(text(page))):
                if re.match(r'[a-z]+:', address):
                    continue
                name, _, heading = address.partition('#')
                target = (ROOT / page).parent / name if name else ROOT / page
                with self.subTest(page=page, link=address):
                    self.assertTrue(target.exists())
                    if heading:
                        slugs = [slug(line) for line in re.findall(r'^#+ (.+)$', prose(target.read_text(encoding='utf-8')), re.M)]
                        self.assertIn(heading, slugs)

    def test_every_file_that_a_page_names_is_there(self):
        for page in PAGES:
            for name in re.findall(r'`((?:\.claude|\.github|changelog\.d|docs|engine|game|tests|tools)/[\w./-]*)`', prose(text(page))):
                if re.search(r'/[A-Z_]+(/|\.\w+$)', name) and not (ROOT / name).exists():
                    continue  # AREA/TOPIC.md stands for a name
                with self.subTest(page=page, file=name):
                    self.assertTrue(any((ROOT / start / name).exists() for start in ('', Path(page).parent)))

    def test_every_command_that_a_page_shows_is_known(self):
        for page in PAGES:
            for line in re.findall(r'python3 tools/reclaim\.py ([^`\n|#&]*)', text(page)):
                words = [word for word in shlex.split(line.replace('…', '')) if word]
                with self.subTest(page=page, command=line), contextlib.redirect_stderr(io.StringIO()):
                    if len(words) > 1 or words[0] == 'check':
                        reclaim.arguments().parse_args(words)
                    else:
                        self.assertIn(words[0], reclaim.__doc__)

    def test_skills_and_agents_say_when_they_are_for(self):
        for name in FILES:
            found = re.fullmatch(r'\.claude/(?:skills/([\w-]+)/SKILL|agents/([\w-]+))\.md', name)
            if found:
                with self.subTest(name):
                    head = re.match(r'---\nname: (.+)\ndescription: (.+)\n(?:[\w-]+: .+\n)*---\n', text(name))
                    self.assertIsNotNone(head, 'begins with ---, name, description and ---')
                    self.assertEqual(head[1], found[1] or found[2])
                    self.assertTrue(60 < len(head[2]) <= 1024)
                    self.assertLess(len(text(name).split()), 1300, 'whoever reads it has other things to read, too')


class PublicTests(unittest.TestCase):
    def test_nothing_of_one_computer_or_one_person(self):
        wrong = {'a path of somebody': r'[A-Za-z]:[\\/]+Users[\\/]+\w|/(?:home|Users)/(?!runner\b)\w', 'an address in a network': r'\b(?:192\.168|10\.\d{1,3}|100\.\d{2,3})\.\d{1,3}\.\d{1,3}\b',
                 'an e-mail address': r'\b[\w.+-]+@(?!example\.|users\.noreply\.)[\w-]+\.(?:com|net|org|de|io|dev)\b', 'a key': r'\b(?:gh[pousr]_\w{20,}|sk-[\w-]{20,}|AKIA\w{16})\b'}
        for name in FILES:
            words = None if name.startswith('engine/third_party/') or name in (*MADE_UP, 'tests/host/test_documents.py') else text(name)
            for what, pattern in wrong.items():
                with self.subTest(file=name, what=what):
                    self.assertIsNone(re.search(pattern, words or ''))

    def test_no_program_no_save_and_nothing_huge(self):
        for name in FILES:
            with self.subTest(name):
                self.assertNotRegex(name.lower(), r'\.(exe|dll|so|dylib|apk|msi|zip|7z|win|sav|save|log|pem|key)$|(^|/)\.env')
                self.assertLess((ROOT / name).stat().st_size, 8_000_000)

    def test_lines_end_as_everywhere(self):
        for name in FILES:
            words = None if name.startswith('engine/third_party/') else text(name)
            with self.subTest(name):
                self.assertNotIn('\r\n', words or '')


if __name__ == '__main__':
    unittest.main()
