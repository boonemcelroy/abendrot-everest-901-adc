# Fuji

A plugin that models the signal path of a two-channel, multi-bit mastering A/D converter.
The published functions of the Abendrot Everest 901X were the reference. Fuji is an
independent design with its own name and interface, and is not affiliated with Abendrot.

## What is published and what is estimated

| Part | Source | In the plugin |
|---|---|---|
| Sensitivity: +16, +18, +20 dBu | Published (901X page) | Exact switch, 2 dB steps |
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

- **Sensitivity**: the analogue level that reaches 0 dBFS. +16 is hottest.
- **Clock**: internal, or the external 10 MHz profile.
- **Converter rate / Follow session**: runs the converter at the session rate, or at any of the six.
  At a rate other than the session's, audio is converted there and brought back.
- **Line-up**: the analogue level that 0 dBFS in the session stands for. At +18 dBu line-up and
  +18 sensitivity, gain is unity.
- **Depth**: 1x is the calibrated model, which is close to transparent by design. Up to 100x
  exaggerates distortion, clock error, level error and crosstalk. The hardware has no such control.
- **Mountain lamps**: level at the converter, -48 to 0 dBFS, left channel on the left slope and
  right on the right. The summit lamp lights when a word clips. Click the peak reading to clear it.
- **Noise floor**: turns modelled noise off. Dither stays on.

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

JUCE is used under its own licence (AGPLv3 or commercial): check it before distributing builds.
Barlow Condensed is under the SIL Open Font License, in `Assets/OFL.txt`.
