# drumsynth · LV2 for S2400

Six independent instruments. The S2400 build selects one voice per library with `DRUMSYNTH_SINGLE_INDEX`. Building without that selector retains the previous combined engine.

## S2400 CPU1

**[Download drumsynth for ARM64](https://github.com/TTplugs/drumsynth/releases/download/s2400-cpu1/drumsynth-S2400-CPU1-ARM64.zip)**

Kick, Snare, HiHat, Tom, Clap and Sub808 now read tuning and routing controls once per block and reuse filter coefficients while the cutoff stays fixed.

The ARM64 builds matched the previous release bit for bit in the audio tests at 44.1 and 48 kHz under QEMU. Actual CPU savings depend on the project and have not been measured on the S2400 DSP card.

## Changes in R1

| Plugin and listening guide | Main change |
| --- | --- |
| [drumsynth-kick](docs/drumsynth-kick.md) | Tone sets the initial pitch sweep up to 36 semitones. Its decay is independent of the volume envelope. |
| [drumsynth-snare](docs/drumsynth-snare.md) | Two resonances with different decay times form the drum body. Noise supplies the sound of the snare wires. |
| [drumsynth-hihat](docs/drumsynth-hihat.md) | Two independently excited resonant noise bands shape the brightness and body of the hi-hat. |
| [drumsynth-tom](docs/drumsynth-tom.md) | The two overtones at 1.59 and 2.14 times the fundamental decay independently. |
| [drumsynth-clap](docs/drumsynth-clap.md) | Tone sets the spacing between noise bursts. The tail has its own envelope. |
| [drumsynth-sub808](docs/drumsynth-sub808.md) | An 808-style bass voice with glide and last-note priority. It tracks held notes separately on each MIDI channel. |

> At short envelope settings, Clap now plays the entire burst group and can sound louder than before.

## Build and install

On Linux, install GNU Make and the `aarch64-linux-gnu-g++` and `aarch64-linux-gnu-gcc` cross-compilers. Run this command from the repository root.

```sh
make -j1 arm64-s2400
```

Find the `.lv2` folders in `s2400-lv2/`. Copy each complete plugin folder to the card’s plugin directory, including the `.so` library, `manifest.ttl` and the other `.ttl` file. Move previous versions outside the scan path to avoid duplicate URIs. Rescan the plugins and start at low volume.

## Verification

The R1 ARM64 builds were tested under QEMU at 44.1 and 48 kHz. See the listening guides for settings and measurements. The panel, sound and CPU load still need checking on a physical S2400.

## License

GPL-2.0-only.

[Previous README](https://github.com/TTplugs/drumsynth/blob/8e54e114b7bd8e07b05164d91c87f53394904d63/README.md)
