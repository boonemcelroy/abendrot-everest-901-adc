# Fuji

![Fuji faceplate](docs/faceplate.png)

A mastering A/D converter plugin by wavRely, for macOS (AU, VST3) and Windows (VST3).
It models the signal path of a two-channel, 24-bit, multi-bit converter.

- **[Read the full manual](MANUAL.md)**
- **[Download the latest build](../../releases/latest)**

The published functions of the Abendrot Everest 901X were the reference. Fuji is an independent
design with its own name and interface. It is not affiliated with or endorsed by Abendrot.

## What is published and what is estimated

| Part | Source | In the plugin |
|---|---|---|
| Sensitivity: +16, +18, +20 dBu | Published (901X page) | Fixed at +18 dBu. The model supports all three, the panel leaves the switch out |
| Sample rates: 44.1 to 192 kHz, six steps | Published | Real resampling to and from each rate |
| 24-bit fixed output | Published | Dithered 24-bit words |
| Internal clock or external 10 MHz | Published | Switch between two jitter profiles |
| Overload lamp | Published, threshold not stated | Lights when a word clips |
| "Multi-bit" conversion | Published as a name only | Estimated level error, no named chip |
| Distortion | Not published | Estimated: about -111.5 dB THD, 1 kHz at -1 dBFS |
| Noise | Not published | Estimated: about -119.4 dBFS, 20 Hz to 20 kHz |
| Jitter and wander | Not published | Estimated: 1.6 / 12 ps internal, 1.2 / 5 ps external |
| Anti-alias filter | Not published | Estimated: linear phase, 0.4535 to 0.5465 of the rate |
| Input stage, coupling, bandwidth, crosstalk, matching | Not published | Estimated |

The estimates are typical of a high-grade converter. They are not measurements of a 901 or
901X, so the plugin cannot be called a 1:1 match. All of them sit in one place, `struct Calibration`
in `Source/ConverterModel.h`, ready to be replaced with bench figures.

Word clock outputs, AES/EBU and the power supply have no equivalent inside a DAW.

## Controls

Every control is described in the [manual](MANUAL.md#4-front-panel).

## Build

Needs CMake 3.22 or later and a C++17 compiler (Xcode or Visual Studio 2022). JUCE downloads itself.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel

Results are in `build/Fuji_artefacts/Release`: VST3 everywhere, plus AU on macOS.

- macOS: copy `VST3/Fuji.vst3` to `~/Library/Audio/Plug-Ins/VST3` and `AU/Fuji.component` to
  `~/Library/Audio/Plug-Ins/Components`.
- Windows: copy `VST3\Fuji.vst3` to `C:\Program Files\Common Files\VST3`.
- Linux: copy `VST3/Fuji.vst3` to `~/.vst3`.

`.github/workflows/build.yml` builds macOS and Windows on GitHub.

## Tests

    python Tests/measure.py build/fuji_bench

This checks gain, overs, latency, resampling residue, response, aliasing, noise and distortion.
Configure with `-DFUJI_HOST_TEST=ON` to also build a test that loads the VST3 as a host does.

## Licences

No licence has been chosen for Fuji's own code yet, so all rights are reserved for now.

JUCE, which is downloaded at build time and included in the builds, is dual-licensed under AGPLv3 or the
commercial JUCE licence. The lettering is an instance of Libre Baskerville, renamed Fuji Serif, under the SIL Open Font License, in `Assets/OFL.txt`.
