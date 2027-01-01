# drumsynth-clap · R1 for S2400

Tone sets the spacing between noise bursts. The tail has its own envelope.

[Build and installation](../README.md) · [Measurements R1](drumsynth-clap-resultados.txt)

## Listening test

1. Zero Pitch and Oct, minimise AmpAtk, AmpDec and AmpRel, open Cutoff and zero Drive, Reso, FEnv and Dist. Compare isolated hits at equal velocity with Tone at 0, 0.50 and 1. The first burst stays put as the rest spread out.
2. Raise AmpDec to 0.80 and AmpRel to 0.60. Listen for the tail after the group. Lower both for a dry clap.
3. Vary Pitch for colour and return to zero. MIDI notes trigger the clap and velocity controls level. Play repeated hits and check in mono. A hit before the group ends replaces it with a 1.5 ms transition.

## Panel

| Page | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Model

Each trigger reads Tone to determine spacing. Activation sets a repeatable noise seed. At neutral tuning, bands at 1250 and 4700 Hz have attacks of 0.35 and 1.2 ms. Amplitude holds its target until 6 ms after the fourth burst starts. The filtered tail has a 105 ms internal time constant and also responds to AmpDec and AmpRel.

| Tone | First | Second | Third | Fourth |
|---|---|---|---|---|
| 0 | 0 ms | 10 ms | 21 ms | 34 ms |
| 0.50 | 0 ms | 16 ms | 33.6 ms | 54.4 ms |
| 1 | 0 ms | 22 ms | 46.2 ms | 74.8 ms |

## Design and verification

Two Linux ARM64 builds were identical. QEMU used 44.1 and 48 kHz, velocity 108, all three Tone settings above and AmpDec and AmpRel both at minimum or maximum. R1 retained four bursts in all twelve cases. The first 400 samples matched across settings at each rate. At minimum, only the first burst registered in the original. In R1 the fourth measured −1.07 to +0.60 dB relative to the first.

In the [measurement log](drumsynth-clap-resultados.txt), GROUP compares the original (v0), R1 (v1) and R1 output with simulated reflections at 13 and 23 ms (v2). Omitting reflections preserved separation at medium and wide settings. For each expected onset, detection takes the greatest mean power in 2 ms windows starting 0–6 ms later. A hit must exceed both twice the preceding 2 ms power and 1% of the first peak. Reported contrast tops out at 100 dB. This measures signal power, not perception.

Checks covered matching synthesis channels, stereo pass-through, split blocks and retriggering. The event at sample 79 produced filtered audio at 80. An instrumented build passed allocation failure, retry and cleanup. Sound, panel layout and CPU use still need checking on the S2400.

Base revision [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
