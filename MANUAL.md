# Fuji manual

Version 1.1.1, by wavRely

![Fuji faceplate](docs/faceplate.png)

1. [What Fuji does](#1-what-fuji-does)
2. [Install](#2-install)
3. [Quick start](#3-quick-start)
4. [Front panel](#4-front-panel)
5. [Lower strip](#5-lower-strip)
6. [Signal path](#6-signal-path)
7. [Measured performance](#7-measured-performance)
8. [Latency and CPU](#8-latency-and-cpu)
9. [Automation and saved sessions](#9-automation-and-saved-sessions)
10. [Troubleshooting](#10-troubleshooting)
11. [What is modelled on published data, and what is estimated](#11-what-is-modelled-on-published-data-and-what-is-estimated)

## 1. What Fuji does

Fuji passes your audio through a model of a two-channel, 24-bit, multi-bit mastering A/D converter:
an analogue input stage, a sampling clock, an anti-alias filter, the conversion itself and the
24-bit output word. At its normal setting it is close to transparent, as a good converter is.
The Depth control exaggerates the converter's character when you want to hear more of it.

Fuji works on mono and stereo tracks, in 32-bit and 64-bit float hosts.

## 2. Install

Download the zip for your system from the latest release on the Releases page.

| System | Formats | Processor |
|---|---|---|
| macOS 11 or later | AU, VST3, standalone app | Apple silicon and Intel |
| Windows, 64-bit | VST3, standalone app | x64 |
| Linux | VST3, standalone app | Build from source, see the [README](README.md) |

**macOS**

1. Unzip `Fuji-macOS.zip`.
2. In Finder, choose Go > Go to Folder and enter `~/Library/Audio/Plug-Ins`.
3. Copy `Fuji.component` into `Components` (Logic and other AU hosts) and `Fuji.vst3` into `VST3`.
4. The build is not notarized by Apple. If macOS blocks it, clear the download flag on these two files in Terminal:

       xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Fuji.component ~/Library/Audio/Plug-Ins/VST3/Fuji.vst3

5. Restart your DAW and rescan plugins. Fuji is listed under **wavRely**.

**Windows**

1. Unzip `Fuji-Windows.zip`.
2. Copy the `Fuji.vst3` folder to `C:\Program Files\Common Files\VST3`.
3. Rescan plugins in your DAW. Fuji is listed under **wavRely**.

To remove Fuji, delete the same files.

## 3. Quick start

1. Insert Fuji where a converter would sit: last on the mix bus, or first on a track you want to "print".
2. Leave **Line-up** at +18.0 dBu and **Depth** at 1.0x. Gain is unity.
3. Play the loudest part. If the **Over** lamp lights, lower the level going into Fuji.
4. Turn **Depth** up until you hear the character, then back it off to taste.
5. Use **Bypass** to compare. It crossfades and is time-aligned, so there is no click or timing jump.

## 4. Front panel

**Clock.** Selects the timing reference. *Internal* uses the built-in clock profile. *10 MHz ext* uses the
profile of a converter locked to an external 10 MHz reference, with less jitter and slow wander. No external
signal is needed. At 1x Depth the difference is far below audibility.

**Over lamp.** Lights for about a second and a half when a sample reaches the converter's limit and clips.

**Sample rate, kHz.** The rate the modelled converter runs at: 44.1, 48, 88.2, 96, 176.4 or 192. If it differs
from your session, Fuji converts at the chosen rate and brings the result back to the session rate, so
44.1 in a 96 kHz session limits the bandwidth to about 20 kHz. Turning the knob by hand switches
**Follow session** off. A rate change mutes the output for a moment while the model relocks.

## 5. Lower strip

| Control | Range | Default | What it does |
|---|---|---|---|
| L and R lamps | -48 to 0 dBFS, 3 dB per lamp | | Level at the converter |
| Peak reading | | | Highest level since you last cleared it, plus a count of clipped samples. Click to clear |
| Line-up | +12.0 to +24.0 dBu | +18.0 | The analogue level that 0 dBFS in your session stands for |
| Depth | 1.0x to 100x | 1.0x | Exaggerates distortion, clock error, level error and crosstalk |
| Follow session | on / off | on | Runs the converter at the session rate |
| Noise | on / off | on | Modelled input-stage and converter noise. Output dither stays on either way |
| Bypass | on / off | off | Passes the input through, delayed to match |

**Using Line-up as drive.** The converter reaches full scale at +18 dBu. Line-up at +20 pushes the signal
2 dB hotter into it, and at +16 leaves 2 dB more headroom. Output level changes by the same amount.

**Using Depth.** Distortion rises 20 dB for each tenfold increase. Noise does not change with Depth.

| Depth | THD, 1 kHz at -1 dBFS |
|---|---|
| 1x | about -111.5 dB |
| 10x | about -91.5 dB |
| 100x | about -71.5 dB |

Knobs: drag up or down, or type a value in the box. The clock lever also responds to the up and down arrow keys when focused.
Drag the bottom-right corner to resize the window.

## 6. Signal path

    Session audio
      -> oversampling to at least 352.8 kHz
      -> receiver stage: second and third harmonic, slew-related distortion, supply limit
      -> bandwidth limit and input coupling
      -> fixed +18 dBu sensitivity
      -> crosstalk, noise
      -> converter driver
      -> clock jitter and wander
      -> anti-alias filter, sampled at the converter rate
      -> multi-bit level error, dither, 24-bit rounding, clipping
      -> back to the session rate, if different

When the converter rate equals the session rate, Fuji's output is the 24-bit word itself, with no
further processing.

## 7. Measured performance

Measured on the plugin by `Tests/measure.py`, at 1x Depth in a 48 kHz session unless noted.
These are Fuji's own figures, not those of any hardware.

| Measurement | Result |
|---|---|
| Gain at default settings | 0.006 dB |
| Response | -0.005 dB at 20 Hz, -0.024 dB at 20 kHz |
| THD, 1 kHz at -1 dBFS | -111.5 dB |
| Noise, 20 Hz to 20 kHz | -119.4 dBFS |
| Crosstalk | -122 dB at 1 kHz, -102 dB at 10 kHz |
| Alias of a 30 kHz tone (96 kHz session, converter at 48 kHz) | -133.8 dBFS |
| Residue when converting between any two rates | below -134 dBFS |

## 8. Latency and CPU

Fuji reports its latency, and hosts with delay compensation line it up automatically. Latency depends
only on the session rate, so changing the converter rate never shifts your audio.

| Session rate | Latency, samples | Milliseconds |
|---|---|---|
| 44.1 kHz | 122 | 2.8 |
| 48 kHz | 132 | 2.8 |
| 88.2 kHz | 208 | 2.4 |
| 96 kHz | 222 | 2.3 |
| 176.4 kHz | 373 | 2.1 |
| 192 kHz | 402 | 2.1 |

In testing, one stereo instance used roughly 5 to 10 percent of one processor core. Yours will vary.

## 9. Automation and saved sessions

Every control can be automated. The host sees these names: Clock, Follow session rate, Converter rate,
Line-up, Depth, Noise floor and Bypass. To automate Converter rate, turn Follow session rate off first.
All settings are saved with the session.

Version 1.0.0 had a sensitivity lever. Sessions saved with it at +16 or +20 dBu now play at +18, a 2 dB change.

## 10. Troubleshooting

| Problem | Try this |
|---|---|
| Fuji doesn't appear | Check the folder, restart the DAW, then run a full plugin rescan |
| macOS says it can't be opened | Use the Terminal command in [Install](#2-install) |
| The old developer name is shown | Run a full rescan. Some hosts remember old listings |
| I can't hear any difference | That is normal at 1x. Raise Depth |
| The Over lamp keeps lighting | Lower the input level or Line-up |
| Output is louder or quieter than the input | Set Line-up to +18.0 dBu |
| The sound drops out for a moment | This happens when the converter rate changes. Avoid automating it during playback |

## 11. What is modelled on published data, and what is estimated

The reference was the published feature list of the Abendrot Everest 901X: six sample rates, 24-bit output,
an internal or external 10 MHz clock, input sensitivity and overload detection. No distortion, noise, jitter,
filter or circuit data has been published for it, so every one of those values in Fuji is an estimate typical
of a high-grade converter. Fuji is not a measured copy of the hardware. The full table is in the [README](README.md).

Fuji is an independent product. It is not made, endorsed or approved by Abendrot, whose names belong to their owner.
