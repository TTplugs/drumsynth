# drumsynth-tom · R1 for S2400

Resonances at 1.59 and 2.14 times the fundamental decay independently.

[Build and installation](../README.md) · [Measurements R1](drumsynth-tom-resultados.txt)

## Listening test

1. Zero Pitch, Oct and AmpAtk. Set Tone to 0.80 and AmpDec and AmpRel to 1. Open Cutoff and zero Drive, Reso, FEnv and Dist. Alternate MIDI velocities 32 and 127. Listen for a clearer downward pitch sweep on harder hits.
2. Raise Pitch to +12. The tail should rise from 110 to 220 Hz. Pitch and Oct set tuning. MIDI notes only trigger the sound.
3. Reset Pitch. Compare Tone at 0.15 and 0.85. Higher values make the rim and head resonances louder and longer. Short amplitude times mask the difference.
4. Play a roll with increasing velocity and listen for cuts. Match levels by ear against the previous version.

## Panel

| Page | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Model

The body follows the main envelope. Tone sets additional decay constants of 42–234 ms and 18–102 ms for the 1.59× and 2.14× modes. Pitch starts up to 18% higher, scaled by normalised velocity squared, and settles with a 19 ms time constant to simulate head relaxation. Retriggering fades the previous hit over 1.5 ms.

## Design and verification

Two Linux ARM64 builds were identical. QEMU compared the original (v0), R1 (v1) and integer harmonics with independent decays (v2). Each MODE row in the [measurement log](drumsynth-tom-resultados.txt) compares 4096-sample Hann windows starting at samples 0 and 12288. Phase advance over 1024 samples estimates average frequency rather than instantaneous onset pitch. Levels at each model’s nominal frequencies are relative to the body.

Attack to tail at 48 kHz, Tone 0.80, Pitch zero and velocity 127

| Version | Frequency (Hz) | Second resonance (dB) | Third resonance (dB) |
|---|---|---|---|
| Original | 110.00 → 110.00 | −8.97 → −8.96 | −13.31 → −13.31 |
| Decaying harmonics | 110.00 → 110.00 | −10.67 → −21.78 | −15.79 → −21.09 |
| R1 | 111.73 → 110.00 | −10.46 → −21.64 | −17.89 → −41.98 |

At 44.1 and 48 kHz both velocities settled within 0.01 Hz of 110 or 220 Hz in R1. Eight hits grew louder with velocity. Stereo pass-through, split-block sample equality and retrigger continuity passed. The event at sample 79 produced filtered audio at 80. An instrumented build passed allocation failure, retry and cleanup. Sound, panel layout and CPU use still need checking on the S2400.

Base revision [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
