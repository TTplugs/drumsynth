# drumsynth-hihat · R1 for S2400

Two independently excited resonant noise bands shape the body and brightness of the hi-hat.

[Build and installation](../README.md) · [Measurements R1](drumsynth-hihat-resultados.txt)

## Listening test

1. Set Pitch, Oct and AmpAtk to zero, AmpDec to 0.80 and AmpRel to 0.60. Open Cutoff and zero Drive, Reso, FEnv and Dist. Try Tone at 0, 0.50 and 1 at equal velocity. Listen for a short metallic attack turning into a longer hiss.
2. Try AmpDec 0.25 and AmpRel 0.15 for a closed hat. Restore the first settings to compare tails. All MIDI notes trigger the same instrument. Velocity sets level.
3. Alternate soft and hard hits, play rolls and sweep Pitch from −12 to +12. Listen for clicks, whistles or dropouts on the card. Match volume by ear when comparing versions.

## Panel

| Page | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Model

Two independent noise bands replace the original pulse wave and noise. The narrow band adds metallic attack with a 74 ms decay constant. The wide band adds air with a 215 ms decay. The overall envelope also applies. At neutral pitch, Tone sweeps their centres from 3.3 to 5.7 kHz and 8.3 to 11.7 kHz while crossfading levels. Pitch and Oct shift both bands. Gradual compression at the extremes keeps both centres below 44% of the sample rate. The previous tail continues for 1.5 ms on retrigger.

## Design and verification

Two Linux ARM64 builds were identical. QEMU compared the original (0), R1 (1) and noise plus four PolyBLEP pulse oscillators (2) at seven tunings from −36 to +36 in steps of 12 and five Tone settings. At zero Pitch and Oct and velocity 96, the table gives the largest single FFT bin energy share across the five settings. Analysis used the first 2048 samples with a Hann window, excluding DC.

| Sample rate | Original | R1 | With pulses |
|---|---|---|---|
| 44.1 kHz | 38.08 % | 5.91 % | 4.68 % |
| 48 kHz | 31.03 % | 6.81 % | 10.16 % |

R1 is more consistent across rates and saves four oscillators. Tonal peaks give a clue but cannot rule out whistles. In the [measurement log](drumsynth-hihat-resultados.txt), BAND gives 8192-sample RMS, relative attack spectral peak, centroids and energy share from 7 kHz upwards over the first and last 2048 samples.

Eight consecutive soft hits varied by 0.27 dB at 44.1 kHz and 0.28 dB at 48 kHz. The event at sample 79 produced filtered audio at 80. Checks covered stereo pass-through, split blocks and retrigger tails. An instrumented copy covered allocation failure, cleanup and retry. Sound, panel layout and CPU use still need checking on the S2400.

Base revision [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
