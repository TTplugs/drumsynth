# drumsynth-kick · R1 for S2400

Tone sets the initial pitch sweep up to 36 semitones. Its decay runs independently of the volume envelope.

[Build and installation](../README.md) · [Measurements R1](drumsynth-kick-resultados.txt)

## Listening test

1. Set Pitch, Oct and AmpAtk to zero, Tone to 0.50, AmpDec to 0.70 and AmpRel to 0.95. Open Cutoff and zero Drive, FEnv and Dist. Alternate soft and hard hits. The tail should stay at 55 Hz.
2. Compare AmpDec at 0.25 and 0.95. With AmpRel also at minimum the sound may end before you hear the final pitch.
3. Compare Tone at 0, 0.50 and 1. Zero holds the pitch steady. Higher values widen the sweep and brighten the click and second harmonic. Pitch +7 with Oct at zero gives a tail near 82.41 Hz. Pitch zero with Oct +1 gives 110 Hz.
4. Different MIDI notes at equal velocity should sound identical. Play two quick hits to check the attack. The new pitch curve may change saved sounds.

## Panel

| Page | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Model

The oscillator integrates an exponential frequency envelope independently of volume. Tone sets the sweep to 0–36 semitones and the time constant to 16–28 ms by design. The 4 ms noise click remains. The second harmonic fades near Nyquist. Each monophonic hit resets phases, envelopes, filter and click seed.

## Design and verification

Two Linux ARM64 builds were identical. At 48 kHz under QEMU with Tone 0.50 and AmpRel 0.95, attack measurements used the first full period between rising zero crossings after 4.5 ms. Tail frequency was averaged from 240 ms onwards.

| Velocity | AmpDec | Previous attack (Hz) | R1 attack (Hz) | Previous tail (Hz) | R1 tail (Hz) |
|---|---|---|---|---|---|
| 40 | 0.25 | 54.21 | 115.23 | 54.50 | 55.00 |
| 127 | 0.25 | 39.37 | 115.23 | 54.50 | 55.00 |
| 40 | 0.95 | 53.34 | 115.23 | 54.41 | 55.00 |
| 127 | 0.95 | 49.85 | 115.23 | 50.99 | 55.00 |

At 44.1 and 48 kHz, equal-velocity notes 36 and 72 matched over 216 samples. The event at sample 79 produced filtered audio at 80. A 512-sample block matched blocks of 295 and 217 samples. Zero velocity passed stereo input through. An instrumented build covered allocation failure and retry.

Previous binary SHA-256 `fd9f63428907551dcfa73d7ce50ed76c2f4abafcea795604b32bc918abd6027c`. The original synthesis architecture remains. Sound, panel layout and CPU use still need checking on the S2400.

Base revision [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
