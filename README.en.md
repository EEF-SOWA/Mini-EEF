# Mini-EEF

[한국어](README.md) | **English**

Mini-EEF is a polyphonic virtual-analog synthesizer by EON Audio, built with
JUCE. It has four band-limited oscillators, up to eight unison layers per
voice, a multimode filter with its own envelope, a four-slot modulation
matrix, and delay, chorus and reverb on one screen.

![Mini-EEF 1280×840 neo-retro console panel: deep petrol-slate technical console with the EON AUDIO mark, OSC 1–4 tabs and a waveform preview, a draggable hero Filter Cutoff with a live TPT SVF curve, a dual AMP/FLT envelope curve, exposed LFO Sync/Division and Filter Key Tracking, and a 4-slot Mod Matrix with source and destination](docs/mini-eef-ui.png)

Redesigned in December 2026: a deep petrol-slate neo-retro technical console. It shows OSC 1–4 tabs with a waveform preview, a hero Filter Cutoff with a live TPT SVF curve you can drag, a dual AMP/FLT envelope curve, exposed LFO Sync/Division, Filter Key Tracking and all four Mod Matrix source/destination slots — all 87 APVTS controls on the panel — plus a SIGNAL SPINE under the header for the signal path and oscillator state. State images live in `docs/ui/baseline/` (1280×840).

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

All 87 APVTS parameters are bound to panel controls (68 dials: 1 hero, 43 standard, 24 utility · 18 combos · 1 toggle; UI-only: 4 OSC tabs, PATCH, INIT, SAVE, LOAD).

| Section | Controls |
| --- | --- |
| Oscillators (`01 OSCILLATORS`) | OSC 1–4 tabs switch the active oscillator; a shared waveform preview well draws its one-cycle shape. The active oscillator's Wave, level, coarse (±24 st), fine (±100 ct), phase, pan, pulse width and the Poly/Mono Voice combo. The SIGNAL SPINE OSC 1–4 pips are lit while the oscillator level is above zero |
| Voice · unison · mix | Unison (1 to 8 layers), detune, spread, uni phase, drift, voice variance, noise, sub, sync, AM depth |
| Envelopes (`03 ENVELOPES`) | Dual envelope display overlaying the AMP and FLT curves. AMP: attack, decay, sustain, release, env curve. FLT: F Atk, F Dec, F Sus, F Rel, bipolar F Amt |
| Filter · drive · output (`02 FILTER · DRIVE · OUTPUT`) | LPF, HPF, BPF or LPF24 mode, hero Cutoff, Reso, Flt Drv, Key Track, live TPT SVF transfer curve (drag the curve horizontally/vertically to change Cutoff and Resonance together), Drive curve (Sym/Asym/Tube) and Drive, Sat, Output |
| LFO & Mod Matrix (`04 LFO & MOD MATRIX`) | LFO Shape (Sine/Tri/S&H), LFO Sync toggle (Division is disabled while Sync is off), Division (4/1 to 1/4), LFO Rate, LFO Cutoff, LFO Pitch, Velocity, and 4 slots of Mod Source 1–4 (LFO, Amp Env, Velocity, Osc 1, Filter Env) → Mod Destination 1–4 (Pitch, Cutoff, Amp, Osc 2 FM, PWM) with bipolar Amount 1–4 |
| Global FX (`05 GLOBAL FX · DELAY · CHORUS · REVERB`) | FX Wet, delay time/feedback/width, chorus depth/rate/mix, reverb, reverb modulation |
| Header | `EON AUDIO` brand, live value readout, oversampling Quality (1x Eco, 2x Quality, 4x High, 8x Ultra), Patch, Init, Save, Load, output meter with peak hold and clip latch (click the meter to clear the latch) |

The SIGNAL SPINE under the header shows the path `OSC 1–4 → FILTER → AMP → FX → DRIVE → OUT` and the oscillator level > 0 state. A dot on an oscillator tab briefly lights when automation arrives for a hidden oscillator.

Point at a dial to see its value in the header. While you drag, the active header value and the dial's own caption show the drag value. Double-click a dial to reset it. Dragging the filter curve opens and closes host gestures for both Cutoff and Resonance, and the drag ends only on a left-button release.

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
Build/EonMiniEEF_UISnapshotAt 1280 840 panel.png
```

Sizes from 1180×784 to 1600×1000 are supported; `--scale=1.5`, `--preset=<index>` and `--osc=<1..4>` are optional.

## Validation

Checked on 2026-12-27 with a local Release build on macOS 15.8 (Apple M1 Pro,
`arm64`):

| Gate | Result |
| --- | --- |
| CTest: preset state and audio, real-time contract, numeric DSP, waveform harmonics, MIDI, editor layout | 6 of 6 passed |
| `pluginval` 1.0.4, strictness 10, VST3 | Passed |
| `pluginval` 1.0.4, strictness 10, AU | Passed |
| `auval -v aumu MnEf EEFL` | Passed |

Checked for the 2026-12-30 neo-retro console refactor with a local Release build: `cmake --build Build --parallel 4` exit 0, `ctest --test-dir Build --output-on-failure` 6 of 6 passed, `Build/EonMiniEEF_EditorContract` `PASS editor contract` (87/87 APVTS controls exposed, layouts at 1180×784 to 1600×1000, curve-drag and gesture safety), and `tools/ui-golden.sh` against the five new baselines all exit 0 with `differing=0` and `worst_delta=0`. Evidence and HSV accent coverage are in [`docs/ui/REVIEW.md`](docs/ui/REVIEW.md); design decisions are in [`docs/superpowers/specs/2026-12-30-ui-neo-retro-refactor.md`](docs/superpowers/specs/2026-12-30-ui-neo-retro-refactor.md).

These gates do not cover DAW sessions or listening tests. The redesign gates did not re-run host/DAW loading, pluginval, auval or listening checks.

## License

Mini-EEF is free software under the GNU General Public License v3.0. See
[`LICENSE`](LICENSE). JUCE 8 is not included in this repository. CMake
downloads it, and this project uses it under its AGPLv3 option. The UI bundles
IBM Plex Sans under SIL OFL 1.1; the license text is included in the package
and in `Assets/Fonts/OFL.txt`.

## Known limitations

- Release builds are not signed with an Apple Developer ID and are not notarized.
- The PATCH menu shows Init when the editor opens, even if the session restored
  another sound.
- Aftertouch, MIDI Learn and other MIDI CC mappings are not supported.
- Windows and Linux builds are not tested. AAX is not included.
