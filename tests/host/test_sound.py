"""No run that nobody plays may be heard. Somebody works at the PC on which the team starts the game."""

import re
import unittest
from pathlib import Path

GAME = Path(__file__).resolve().parents[2] / 'game'


class QuietRuns(unittest.TestCase):
    def test_only_the_speaker_knows_the_device(self):
        knows = {str(path.relative_to(GAME).as_posix()) for path in GAME.rglob('*') if path.suffix in ('.cpp', '.h')
                 and re.search(r'sound_device\.h|SoundDevice|SDL_OpenAudio|SDL_INIT_AUDIO|PlaySound|waveOut', path.read_text(encoding='utf-8'))}
        self.assertEqual(knows, {'sound/speaker.h'})

    def test_only_the_game_has_a_speaker_and_it_asks_the_command_line(self):
        users = {str(path.relative_to(GAME).as_posix()) for path in GAME.rglob('*.cpp') if 'speaker.h' in path.read_text(encoding='utf-8')}
        self.assertEqual(users, {'main.cpp', 'tests/sound_wind.cpp'})
        main = (GAME / 'main.cpp').read_text(encoding='utf-8')
        self.assertIn('speaker_(arguments)', main)
        for made in re.findall(r'Play\(window, .*?\)', main):
            self.assertTrue(made.endswith(', argc)'), made)
        self.assertEqual(re.findall(r'.*speaker_\.open.*', main), ['    if (!trial) speaker_.open(sounds_.mixer);'])


if __name__ == '__main__':
    unittest.main()
