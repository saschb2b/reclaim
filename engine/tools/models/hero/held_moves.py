"""They do nothing by themselves. The game puts each of them where the hands are (Figures::hold in game/look/figures.cpp)."""
MOVES = dict(held=dict(pose=lambda t: {}, seconds=1.0, loop=True))
