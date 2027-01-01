# drumsynth-sub808 · R1 for S2400

Glide follows the last key pressed and tracks notes separately on each MIDI channel.

[Build and installation](../README.md) · [Measurements R1](drumsynth-sub808-resultados.txt)

## Listening test

1. Zero Pitch, Oct and AmpAtk. Set AmpDec and AmpRel to 1 and Tone and Glide to 0.25. Open Cutoff and zero Drive, Reso, FEnv and Dist.
2. Hold MIDI note 45 (110 Hz) and play 57 (220 Hz). Listen for a slide without another attack. Release 57 while holding 45 to hear the return. Reverse the sequence.
3. Leave a gap or repeat the same key for a fresh attack. Set Glide to zero for distinct hits even when notes overlap.
4. If the sequencer only sends Note On, two pitches during an active tail can trigger legato. Set Glide to zero or program Note Off before each hit. Check older patterns.

## Panel

| Page | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |
| 5 | Glide |  |  |  |

## Model

R1 tracks all 128 notes on each of 16 MIDI channels with last-key priority. With Glide on, a different overlapping note retains phase, the decaying envelope and initial velocity. Releasing the last held key lets the tail end naturally. Note Off and zero-velocity Note On both work. Repeating the same key on the same channel retriggers.

Pitch travels evenly in semitones. Duration is fixed at the start of each slide at 3 + 1800 × Glide² ms. Setting Glide to zero jumps to the target. Saved patches may feel different because the original used that time constant for exponential movement in Hz.

## Verification

Two ARM64 builds were identical with GLIBC 2.17 and 2.27. QEMU measured time to the musical midpoint of an octave between 110 and 220 Hz with overlapping notes and Glide at 0.25.

| Sample rate | Original up | Original down | R1 up | R1 down |
|---|---|---|---|---|
| 44.1 kHz | 61.79 ms | 101.84 ms | 57.78 ms | 57.76 ms |
| 48 kHz | 61.77 ms | 101.81 ms | 57.77 ms | 57.75 ms |

R1 reached the target in 115.5 ms rounded to whole samples. The [measurement log](drumsynth-sub808-resultados.txt) labels the original v0 and R1 v1. Checks read oscillator and envelope state using each version’s layout. Legato phase continuity error stayed below 0.00001 radians and the envelope amplitude ratio across adjacent samples was 0.99995. Checks covered triggering at sample 79, identical split-block audio, return to the previous key, MIDI extremes, repeated notes and zero Glide. An instrumented copy covered allocation failure, retry and cleanup.

Sound, panel layout, sequencer behaviour and CPU use still need checking on the S2400.

Base revision [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
