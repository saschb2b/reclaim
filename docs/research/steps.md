# Hearing her steps

Written on 29 December 2026 by `sound`. The question: **how does one hear on what Taper walks, and how fast, and how far the pack hears it?**

What has a link is a finding, and I have opened that page or measured that recording. **Mine** is what I think myself. Nobody of us can hear, so nothing here has been heard.

| Who | What they did | Why | What went wrong, or where it ends | What we take | What does not fit us |
| --- | --- | --- | --- | --- | --- |
| **The thing itself:** [one person on dry sand](https://freesound.org/s/249933/), slowly, fast and running | I measured each step. A slow walk is 5 dB below a fast one, a run 7 dB above it. A run is there after 50 ms and lasts 160, a walk after 85 and lasts 220, a slow one lasts 270 to 350 | | One person and one beach | **Speed is not only how often.** A run is one hard blow, a slow step rolls down | |
| [Thief](https://www.gamedeveloper.com/design/postmortem-i-thief-the-dark-project-i-) | Guards hear only what sounds in the world. Steps ring on marble and are soft on moss | One should hear what the guards hear | | The rules say how far a step carries, and by that alone it is loud | Loud and quiet ground. With us a step carries equally far on each |
| [An article on steps in games](https://gamedeveloper.com/audio/the-sound-beneath-our-feet) | Tells how steps help to place somebody, and how in The Void one hears none | A loud floor makes each step a risk | In The Void the silence is meant to be wrong | Steps are never missing | Steps that frighten |

## What we do

**What the pack can hear is heard by whoever plays, and no step is as loud as a blow.** The rules put each noise into `heard`, with how far it carries. Twice as far is 3.6 dB more. It was 6, as in the air, and then a run on straw was 13 dB louder than a blow that lands. A player runs for minutes, and that tires. So a run is always at least 3 dB below a blow, and a walk at least 8. `sound_balance` measures it on every ground. A slow step carries as far as any other in our rules, so it is as loud, only longer and a little darker.

| Ground | What makes the noise | Beside recordings, 250 to 8000 Hz |
| --- | --- | --- |
| Earth | A dull knock of heel and ball, some grit | 3 dB away |
| Grass | Blades that are pushed down and brush the foot again | 3 dB from dry grass |
| Sand | No knock. Thousands of grains slide, once when the foot sinks in and once when it pushes off | 2 dB from dry sand |
| Stone | The sole itself, short and hard. A little grit | 4 dB from three recordings, because ours has more grit on it |
| Shallow water | A slap, a wash, and bubbles that sing at 3.26 m/s through their radius | 3 dB from the mean of three, which differ far more among themselves |

**Mine:** the pack hears a step on sand as far as one on stone. In truth sand is the quieter way. `rules` could make that a choice for the player one day.

## Not found

- What is in [the papers of a group in Denmark](https://vbn.aau.dk/en/publications/footstep-sounds-synthesis-design-implementation-and-evaluation-of) that calculates steps from how a foot presses. Their pages did not open.
- How loud a walk and a run are on each ground, measured by somebody else. Papers about finding people by their steps speak of the ground shaking and not of what one hears.
- A maker who tells whether the player hears a step as loud as the guards do. Thief comes nearest.
