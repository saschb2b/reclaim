"""What people hold, as the game draws it (light.py)."""
POSE = 'lies'
GROUPS = [dict(name=name, parts=[name], how='skin', fine=.06, faces=faces, small=small, sharp=1.1, out=.25) for name, faces, small in (('basket', 900, 260), ('pot', 800, 240), ('cup', 320, 110), ('pod', 260, 80), ('full pod', 120, 40), ('log', 260, 90), ('stick', 240, 80))]


def things():
    return {}
