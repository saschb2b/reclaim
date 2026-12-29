"""Which files of Beyond come over (tools/engine.py), and that none of its game does."""
import subprocess
import unittest
from pathlib import Path

import engine

ROOT = Path(__file__).resolve().parents[2]


class TakeTests(unittest.TestCase):
    def test_which_files_come_over(self):
        texts = {'engine/tests/view_wind.cpp': '#include "view/wind.h"\nint main() {\n', 'engine/tests/view_owners.cpp': '#include "tests/library_engine.h"\nint main() {\n',
                 'engine/tests/app_first_page.cpp': 'int main() {\n', 'engine/tests/core_png.cpp': 'int main(int count, char** words) {\n', 'engine/tests/draw_long.cpp': 'int main(int count, char** words) {\n',
                 'engine/tests/draw_context.h': '#include <dlfcn.h>\n', 'engine/tests/recordings.h': '#include "library/files.h"\n'}
        for path, comes in (('engine/view/water.cpp', True), ('engine/third_party/stb_vorbis.c', True), ('engine/docs/VIEW.md', True), ('engine/docs/PARTY.md', False),
                            ('engine/CMakeLists.txt', False), ('engine/app/play.cpp', False), ('engine/net/online.cpp', False), ('engine/library/files.cpp', False),
                            ('engine/tools/models/hero/taper.py', True), ('engine/tools/check.py', False), ('game/models/heroes/taper.glb', True), ('game/models/heroes/other.glb', False),
                            ('.claude/skills/characters/references/head.md', True), ('.claude/skills/characters/references/this-game.md', False), ('.claude/skills/characters/SKILL.md', False),
                            ('game/scripts/Nova.gml', False), ('engine/tests/view_wind.cpp', True), ('engine/tests/view_owners.cpp', False), ('engine/tests/app_first_page.cpp', False),
                            ('engine/tests/core_png.cpp', True), ('engine/tests/draw_long.cpp', False), ('engine/tests/draw_context.h', True), ('engine/tests/recordings.h', False)):
            with self.subTest(path):
                self.assertEqual(engine.is_ours(path, texts.get, {'core_png'}), comes)


class RepositoryTests(unittest.TestCase):
    def test_nothing_of_the_other_game_is_here(self):
        listed = subprocess.run(['git', '-C', str(ROOT), 'ls-files', 'game'], capture_output=True, text=True, check=True).stdout.splitlines()
        for name in listed:
            with self.subTest(name):
                self.assertNotRegex(name, r'\.(gml|yy|yyp|po|win)$|/(scripts|objects|rooms|sprites|sounds|music|pictures)/')


if __name__ == '__main__':
    unittest.main()
