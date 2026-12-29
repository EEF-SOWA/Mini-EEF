# Mini-EEF

[한국어](README.md) | **English**

Mini-EEF is a polyphonic virtual-analog synthesizer by EON Audio, built with
JUCE. It has four band-limited oscillators, up to eight unison layers per
voice, a multimode filter with its own envelope, a four-slot modulation
matrix, and delay, chorus and reverb on one screen.

![Mini-EEF redesigned panel](docs/mini-eef-ui.png)

Redesigned in December 2026: a light aluminium chassis with dark recessed bays, an OSC 1 hero section, and a SIGNAL SPINE under the header for the signal path and oscillator state at a glance.

## Download

**[Download the latest release](https://github.com/EEF-SOWA/Mini-EEF/releases/latest)**

| Platform | File | Formats |
| --- | --- | --- |
| macOS (Apple silicon, macOS 15 or later) | `Mini-EEF-macOS.zip` | VST3, AU, Standalone |
| Windows x64 | `Mini-EEF-Windows-x64.zip` | VST3, Standalone |

See `INSTALL.txt` in the ZIP for install steps. The macOS build is ad-hoc signed and not notarized, so macOS may block it the first time. The Windows build comes from GitHub Actions and has not been tested in a DAW.

The plug-in currently appears in hosts as `EEF-JP8000`.

## Formats and requirements

- macOS (primary platform) and Windows x64 (untested)
- VST3, AU, and Standalone
- CMake 3.22 or later and a C++20 compiler (Xcode command line tools)
- JUCE 8.0.14, downloaded by CMake unless you pass a local copy
- Python 3, optional, for the numeric DSP test

A default build targets the architecture and macOS version of the build
machine. Set `CMAKE_OSX_ARCHITECTURES` and `CMAKE_OSX_DEPLOYMENT_TARGET` for
other targets.

## Controls

| Section | Controls |
| --- | --- |
| Oscillator 1 | Wave, level, coarse (±24 st), fine (±100 ct), phase, pan, pulse width |
| OSC 2, 3, 4 | The same controls in compact rows. The SIGNAL SPINE OSC 1–4 pips are lit while the oscillator level is above zero |
| Voice, unison, mix | Poly or mono, 1 to 8 unison layers, detune, spread, phase, drift, voice variance, noise, sub, sync, AM depth |
| Amp envelope, filter envelope | Attack, decay, sustain, release for each, amp curve, bipolar filter amount |
| Filter, output | LPF, HPF, BPF or LPF24, cutoff, resonance, filter drive, drive curve and amount, amp saturation, output |
| Modulation | LFO shape, rate, cutoff and pitch depth, velocity, four matrix amounts |
| Global FX | Wet, delay time, feedback and width, chorus depth, rate and mix, reverb mix and modulation |
| Header | Live value readout, oversampling quality (1x, 2x, 4x, 8x), factory patch, INIT, SAVE, LOAD, output meter with peak hold and clip latch (click the meter to clear the latch) |

The SIGNAL SPINE under the header shows the path `OSC 1–4 → FILTER → AMP → FX → DRIVE → OUT` and the oscillator level > 0 state.

Point at a dial to see its value in the header. While you drag, the dial's own
caption also shows the value. Double-click a dial to reset it.

## Architecture

| Part | Implementation |
| --- | --- |
| Voices | 16 voices with sample-offset note on and off, pitch bend (±2 st) and CC64 sustain |
| Oscillators | Saw, Square, Triangle, Sine and Analog. Saw and square edges are band-limited with a BLEP step-residual table |
| Filter | Per-voice TPT state-variable filter with optional input drive |
| Modulation matrix | Sources: LFO, amp envelope, velocity, oscillator 1, filter envelope. Destinations: pitch, cutoff, amp, oscillator 2 FM, PWM |
| Signal path | Oscillators > filter > amp > chorus, delay, reverb > drive > amp saturation > soft limiter |
| Oversampling | Applied to the drive, saturation and limiter stages |
| Audio thread | No allocation, locks, file access or UI calls in `processBlock` by design |

[`DESIGN.md`](DESIGN.md) has the full design notes, in Korean.

## Presets

The PATCH menu holds 34 factory presets, Init included. The same presets are in
`Presets/` as `.eonpreset` files. SAVE and LOAD use that format. Init returns
every parameter to its default.

After you change a factory preset, export the files again:

```sh
cmake --build Build --target EonMiniEEF_FactoryPresetExport
Build/EonMiniEEF_FactoryPresetExport
```

## Build and test

```sh
cmake -B Build -DCMAKE_BUILD_TYPE=Release
cmake --build Build --parallel 4
ctest --test-dir Build --output-on-failure
```

To build offline, add `-DJUCE_SOURCE_DIR=/path/to/JUCE` to the first command.
The plug-ins are written to `Build/EonMiniEEF_artefacts/Release/`. The build
does not install them. Copy the bundles you need:

```sh
cp -R Build/EonMiniEEF_artefacts/Release/VST3/EEF-JP8000.vst3 ~/Library/Audio/Plug-Ins/VST3/
cp -R Build/EonMiniEEF_artefacts/Release/AU/EEF-JP8000.component ~/Library/Audio/Plug-Ins/Components/
```

Validate the formats. `auval` needs the AU installed first:

```sh
pluginval --strictness-level 10 --validate Build/EonMiniEEF_artefacts/Release/VST3/EEF-JP8000.vst3
auval -v aumu MnEf EEFL
```

Render the panel at any supported size:

```sh
Build/EonMiniEEF_UISnapshotAt 1320 860 panel.png
```

## Validation

Checked on 2026-12-27 with a local Release build on macOS 15.8 (Apple M1 Pro,
`arm64`):

| Gate | Result |
| --- | --- |
| CTest: preset state and audio, real-time contract, numeric DSP, waveform harmonics, MIDI, editor layout | 6 of 6 passed |
| `pluginval` 1.0.4, strictness 10, VST3 | Passed |
| `pluginval` 1.0.4, strictness 10, AU | Passed |
| `auval -v aumu MnEf EEFL` | Passed |

These gates do not cover DAW sessions or listening tests.

## License

Mini-EEF is free software under the GNU General Public License v3.0. See
[`LICENSE`](LICENSE). JUCE 8 is not included in this repository. CMake
downloads it, and this project uses it under its AGPLv3 option. The UI bundles
IBM Plex Sans under SIL OFL 1.1; the license text is included in the package
and in `Assets/Fonts/OFL.txt`.

## Known limitations

- Release builds are not signed with an Apple Developer ID and are not notarized.
- Matrix source and destination, LFO sync and division, and filter key
  tracking have no panel control. Set them through host automation or presets.
- The PATCH menu shows Init when the editor opens, even if the session restored
  another sound.
- Aftertouch, MIDI Learn and other MIDI CC mappings are not supported.
- Windows and Linux builds are not tested. AAX is not included.
