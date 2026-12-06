# SKYWALKER

Analog-style multi-effect plugin (VST3 / AU / Standalone) for **macOS Apple Silicon**.
Moog-pedal-inspired look: wooden cheeks, black panel, tube-orange glow.

## Signal chain (9 stages, each with a bypass LED)
| Stage | What it does |
|---|---|
| **Drive** | Moog OD, Fuzz, Diode, Sine Folder, Bit/Rate Crusher |
| **Ladder Filter** | 24 dB / 12 dB Moog-style ladder (nonlinear, self-oscillates), Highpass, Bandpass, envelope follower + LFO |
| **Modulator** | Ring, AM, Tremolo, Autopan, S&H Gate, with "Warp" (carrier FM) |
| **Phaser** | 4 / 6 / 8 / 12 stages, feedback, stereo |
| **Chorus / Flanger** | Chorus, Flanger, Vibrato, 3-voice Ensemble |
| **Harmonizer** | Two independent pitch voices (-24..+24 st) |
| **Resampler** | Chunk grabber: Stutter, Reverse, Half, Double, Tape Stop, Random (Shaperbox/Looperator-style) |
| **BBD / Tape Delay** | Wobble, tone-filtered feedback, ping-pong, self-oscillation up to 110 % |
| **Reverb** | Size, damping, **freeze** |

**Chain Order** switches between four routings (Classic, Resample First, Filter First, Time First) for extra weirdness.

## Presets: 190+
* 10 Classic Moog, 7 Nico Baran-style, 7 Dezwright-style, 7 Kanye-style (hand-made)
* 8 **Multi** presets with every stage on
* 6 Weird & Unhinged
* 37 **Single-effect** presets (5 per stage)
* 64 **Chaos Multi** (all stages on, generated) + 40 **Chaos Single**
* **DICE** button: instant random patch. All presets are also exposed to the DAW's program list.

## Build on GitHub (no local toolchain needed)
1. Create a repo, push this folder.
2. Open **Actions → Build Skywalker → Run workflow** (it also runs on every push).
3. Download the `Skywalker-macOS-arm64` artifact. Tag `v1.0.0` to get an automatic GitHub Release.

## Install
Unzip, double-click `install.command` (copies to `~/Library/Audio/Plug-Ins`, removes quarantine).
If macOS still blocks it: `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Skywalker.vst3`

## Local build
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## License note
Built on JUCE 8 (AGPLv3 / commercial). If you distribute binaries, publish the source (a public GitHub repo does that) or get a JUCE commercial license.
