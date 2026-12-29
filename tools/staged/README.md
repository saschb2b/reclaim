# Staged, never to be merged

Three ideas for her yard, shown in the real game so that the owner can choose by eye. The request with the pictures is [#101](https://github.com/saschb2b/reclaim/pull/101). `stage=bees,hat,prints,jar,rest` switches them on in the picture program, and without it nothing is different.

```sh
python tools/staged/bare.py                         # makes a Taper without a hat out of the finished one, never to be committed
python tools/reclaim.py build shot
export RECLAIM_STAGED=tools/staged/settings.txt     # every number of the staging, one name in a line, no build needed
python tools/reclaim.py heavy --short python tools/staged/looks.py .build/check/game/shot.exe tools/staged/pictures.txt
python tools/reclaim.py heavy --short python tools/staged/film.py .build/check/game/shot.exe bees land=home x=318 y=285 look_x=285 look_y=245 her_x=262 her_y=262 tale=2 stage=bees clean=1 steps=60
python tools/reclaim.py heavy --short python tools/staged/film.py .build/check/game/shot.exe hat land=home x=273 y=268 her_x=262 her_y=262 tale=3 stage=hat clean=1 lull=3.7 steps=150 pace=0.6 do=295:3,449:stand,640:180,730:stand
```

**What is faked**

- The prints are drawn much stronger than the game draws them, and they show only in the highest quality. Taper's own are off in that picture.
- The bees are far larger than bees, about as large as a leaf, or one would not see them. They have no sound.
- The hat follows a path that is written down. No rule knows of it, and the wind of the rules does not move it.
- She wears her hat only through staging code, and Taper without one is the finished body with the hat cut off.
