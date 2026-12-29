"""Refresh the controls in GAME.md from the same rows the game reads."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / 'docs/GAME.md'
HEADER = ROOT / 'game/play/buttons.h'
START = '| What | Controller | Keyboard |'


def table():
    # Physical places, in the engine's controller order.
    places = ['Bottom (A)', 'Right (B)', 'Left (X)', 'Top (Y)', 'Left shoulder (LB)', 'Right shoulder (RB)',
              'Left trigger (LT)', 'Right trigger (RT)', 'Select', 'Start', 'Left stick', 'Right stick',
              'Cross up', 'Cross down', 'Cross left', 'Cross right']
    words = {'Use': 'Use or choose', 'Throw': 'Throw a stone', 'Light': 'Throw an ember', 'Run': 'Run while held',
             'Back': 'Back outside a piece choice', 'Pause': 'Pause or resume', 'Map': 'Open or close the map',
             'Further': 'Map: further away', 'Nearer': 'Map: nearer'}
    rows = [START, '| --- | --- | --- |']
    header = HEADER.read_text(encoding='utf-8')
    entries = re.findall(r'\{Key::k(\w+), (\d+), [^,]+, "([^"]+)", "([^"]+)"', header)
    if not entries:
        raise ValueError('No controls found')
    names = {action: name for action, _, name, _ in entries}
    for action, place, key, verb in entries:
        if action == 'Pause':
            key += ' or ' + names['Back']
        if action in ('Up', 'Down', 'Left', 'Right'):
            key += ' or ' + verb + ' arrow'
        rows.append(f'| {words.get(verb, verb)} | {places[int(place)]} | {key} |')
    return '\n'.join(rows)


def updated():
    game = GAME.read_text(encoding='utf-8')
    first = game.index(START, game.index('## Playing'))
    return game[:first] + table() + game[game.index('\n\n', first):]


if __name__ == '__main__':
    GAME.write_bytes(updated().encode('utf-8'))
