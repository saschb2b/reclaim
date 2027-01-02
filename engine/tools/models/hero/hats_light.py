"""The hat alone, as the game draws it while nobody has it on (light.py)."""
import hats

POSE = 'lies'
GROUPS = [{**{k: v for k, v in hats.GROUP.items() if k != 'of'}, 'faces': 1200, 'sharp': 1.0}]


def things():
    return {}
