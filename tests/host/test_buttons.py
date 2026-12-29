"""The rows in the guide are what the hand uses."""
import unittest

import buttons


class ButtonsTests(unittest.TestCase):
    def test_controls_match_the_game(self):
        self.assertEqual(buttons.GAME.read_text(encoding='utf-8'), buttons.updated(), 'Run python3 tools/buttons.py')
