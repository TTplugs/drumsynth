# drumsynth-snare · R1 for S2400

Two resonances with different decay times give the snare its body. Filtered noise adds the sound of the wires.

[Build and installation](../README.md) · [Measurements R1](drumsynth-snare-resultados.txt)

## Listening test

1. Set Pitch, Oct and AmpAtk to zero, AmpDec to 0.80 and AmpRel to 0.60. Open Cutoff and zero Drive, Reso, FEnv and Dist. Try Tone at 0, 0.50 and 1 at equal velocity. Low values emphasise the head. Higher values bring up the wires and extend their decay.
2. Alternate MIDI velocities 32 and 127. Hard hits open the wire filter further. Try a soft roll at Tone 0.90 with about 50 ms between hits.
3. Move Pitch to +7 and back. Pitch and Oct tune the head. MIDI notes only trigger it. Allow long enough amplitude times to hear the internal decays. Minimum AmpDec and AmpRel cut the sound short.
4. Start quietly when comparing versions. Saved controls retain their values but the timbre changes.

## Panel

| Page | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Model

At neutral pitch, the resonances sit at 220 and 349.8 Hz with decay constants of 310 and 86 ms. The second fades at high pitches to limit aliasing. Tone sets the filtered wire noise envelope to 55–200 ms. An equal-power crossfade blends the paths before the filter and overall envelope. Retriggering retains the previous tail through the 1.5 ms fade-in. These are synthetic snare design choices.

## Design and verification

Two Linux ARM64 builds were identical. QEMU measured RMS over the first 8192 samples at five Tone positions from 0 to 1. The table shows the difference between the highest and lowest readings.

| Version | Velocity 32 | Velocity 127 |
|---|---|---|
| Previous at 48 kHz | 2.74 dB | 2.74 dB |
| Single resonance at 48 kHz | 0.70 dB | 0.86 dB |
| R1 at 48 kHz | 0.73 dB | 1.15 dB |
| R1 at 44.1 kHz | 0.76 dB | 1.18 dB |

R1 retains the second resonance for its attack. At 48 kHz with Tone zero and velocity 127, the 349.8 Hz component fell 8.82 dB from attack to tail relative to each window’s level. Normalised levels do not measure perceived loudness.

The event at sample 79 produced filtered audio at 80. This held at both rates. Splitting hits across blocks or changing MIDI note produced identical samples. Retriggering preserved the previous tail sample. Eight soft hits varied by 0.34 dB at 48 kHz and 0.38 dB at 44.1 kHz. Zero velocity passed stereo audio through. An instrumented build covered allocation failure and retry.

In the [measurement log](drumsynth-snare-resultados.txt), 0, 1 and 2 identify the original, R1 and the single-resonance version. BAND reports level, peak and energy at 100–600 Hz and 2–12 kHz over the first and last 2048 samples. Previous binary SHA-256 `55fd1a32e5fbf7ef7f4ec7ace23a1621a373680a07b627806c38cd2ee36b0179`.

Sound, panel layout and CPU use still need checking on the S2400.

Base revision [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
