# ADR: Neo-retro technical console UI refactor

- Date: 2026-12-30
- Status: Implemented; renders promoted to `docs/ui/baseline/`; the 2026-12-29 daylight console is archived (not overwritten).
- Scope: UI/layout/state feedback and UI tests only. DSP, parameter IDs/ranges, value formatting, preset IO, processor metering and plugin identifiers are unchanged.
- Supersedes: [2026-12-29 daylight console ADR](2026-12-29-ui-redesign.md) for the editor frame and palette (the archived ADR remains as history).

## Direction

A deep petrol-slate neo-retro technical console: a dark composite chassis carrying six recessed instrument bays, cyan (primary) and amber (secondary) state accents, and a single top-left light source. The instrument reads as a rack unit: left-to-right tabs (`OSC 1–4`), a hero Filter Cutoff with a live TPT SVF curve, dual AMP/FLT envelope display, exposed LFO Sync/Division and a 4-slot Mod Matrix with visible source/destination routing.

## Tokens, dial grades and light grammar

- Single source: `Source/UI/PanelStyle.h` (colours, spacing/radius/motion, typography, dial grades, fixed sizes) and `PanelStyle.cpp` (cached IBM Plex Sans faces).
- Petrol-slate palette: chassis `#142733`→`#0F1E28`, bays `#19303E`→`#132530`, wells `#091319`→`#0E1C24`, knob skirt/cap `#395768`→`#1B2E3A` and `#274150`→`#162833`, rim/edge lights `#7CA4B8` / `#6B94A8` / `#060D12`, surfaceLift `#203B4B`, hairline `#2B4959`, controlBorder `#4D7082`. Ink `#E8F0F3`, secondary `#AFC7D2`, muted `#7F9EAB`, disabled `#4E6A78`. Accents: cyan `#3CC8D4` / hot `#85ECF4`, amber `#E89B3C` / hot `#F6C582`, meter `#4BB6C4`, warn `#E89B3C`, clip `#E5534B`.
- Three dial grades (`DialGrade::hero`, `standard`, `utility`): hero 76 px diameter / 94 row height (1×, Filter Cutoff), standard 50 px / 68 row, utility 40 px / 58 row. 1/43/24 grade distribution across 68 physical dials (hero 1, standard 43, utility 24). All grades share the 270° printed scale, knurled skirt, satin cap, rim light, ink pointer and state arc; captions are `label` (11.5 SemiBold) for hero/standard and `compactCaption` (10.5 SemiBold) for utility.
- Light grammar: one top-left 45° source. Chassis/keys/knobs highlight TL and shadow BR; bays/wells are recessed; focus rings are 2 px inset accent with a 1 px `focusGap` inside control bounds; state model covers normal, hover, active (drag), focus, automation, disabled, plus `inactiveRoute` for muted modulation rows and a hidden-automation tab dot.
- Meter: 12 segments per channel, peak-hold top bar, clip-red latch; processor peak semantics unchanged.

## Layout and modular architecture

Six dedicated sections replace the monolithic editor layout (`Source/UI/Sections/` + `Source/UI/ControlBinder.h` + `Source/UI/Displays/`); `EditorLayout.h` was deleted:

| File | Role |
| --- | --- |
| `HeaderBar` | Brand `EON AUDIO`, live readout, QUALITY (oversampling), PATCH, INIT / SAVE / LOAD, output meter |
| `OscillatorSection` | OSC 1–4 tabs, waveform preview well, per-OSC WAVE combo + 6 dials (Level, Coarse, Fine, Phase, Pan, Pulse Width), VOICE combo, `VOICE · UNISON · MIX` utility strip with 10 dials |
| `FilterSection` | Filter mode combo, hero CUTOFF, RESO, FLT DRV, KEY TRK, drive curve combo, DRIVE, SAT, OUTPUT; live TPT SVF transfer curve with pointer drag |
| `EnvelopeSection` | Amp and Filter envelope dials (5 + 5) and the dual AMP/FLT preview |
| `ModulationSection` | LFO shape, SYNC toggle, Division combo, 4 LFO dials, Velocity, and the 4-slot matrix (source combo → destination combo → amount dial) |
| `FxSection` | GLOBAL FX strip: FX WET, DLY TIME/FDBK/WIDE, CHO DEPTH/RATE/MIX, REVERB, RVB MOD |
| `Source/UI/Displays/` | Pure, state-free painters: `FilterCurvePainter`, `EnvelopeCurvePainter`, `WaveformPreview` — no child components, no DSP state |
| `Source/UI/ControlBinder.h` | One binding path (`bindDial`, `bindCombo`, `bindToggle`, `prepareButton`) wiring APVTS attachments, focus order, tooltips, drag properties and keyboard guards |

- Fixed 1180×784 minimum, 1280×840 default, 1600×1000 maximum; `resized()` clamps smaller host requests back to the minimum. Header 60 px + SIGNAL SPINE 24 px; body rows 328 (Row 1: OSC + FILTER) and 244 (Row 2: ENVE + LFO/MOD) with extra height split 55/45; Global FX 96 px; 8 px outer bottom margin reserved before FX and 8 px row gap between Row 2 and FX (`60+24+8+328+8+244+8+96+8 = 784`).
- Fixed 8 px outer margins, 8 px bay gaps and 16 px side gutters come from `PanelStyle` tokens.
- 95 unique controls across tabs (74 visible per OSC tab): 8 UI-only controls (OSC 1–4 tab buttons, INIT / SAVE / LOAD keys, PATCH combo) plus 87 APVTS-bound controls. No display well is a child control; all three are pure painters.

## Curve drag and gesture safety

- `FilterSection` owns the drag: `mouseDown` / `mouseDrag` / `mouseUp` on the curve well; `applyCurveDrag` clamps to 20 Hz–20 kHz cutoff and 0–1 resonance, begins a host gesture pair for CUTOFF and RESO on drag start and ends both on release; no nested gesture while a dial is already dragging.
- `mouseUp` ignores a release that is not a pure left release. Per JUCE `MouseEvent` docs the `mods` of a mouse-up event reflect the buttons held just before release, so a right/middle release during an active left drag carries the left flag too and is rejected explicitly (`! isLeftButtonDown || isRightButtonDown || isMiddleButtonDown`). A plain left release closes the gesture.
- `cancelCurveDrag (notifyUi)` ends both host gestures, clears `eon.dragging` and repaints. `visibilityChanged()` calls `cancelCurveDrag (true)` so hiding mid-drag notifies the UI (end gesture callbacks sync `previousDialValues`), preventing a stale dial snapshot from triggering a false `pulsePreset()`. `notifyUi = false` is reserved for destructor teardown (`~FilterSection()` / `~EonMiniEEFEditor()`).
- Dragged dials are excluded from automation classification; preset/INIT pulses are synced and suppressed per-dial; 30 Hz timer drives automation ticks and hidden OSC tab dots.

## 87/87 APVTS exposure

All 87 parameters created in `EonMiniEEFProcessor::createParameterLayout()` have a panel control; the set of `ParamIDs` bound by the editor equals the set registered by the processor (no missing or extra IDs):

| Group | Controls | Count |
| --- | --- | ---: |
| Oscillators | 4 × (WAVE combo + Level, Coarse, Fine, Phase, Pan, Pulse Width dials), switching via OSC 1–4 tabs | 28 |
| Voice · Unison · Mix | VOICE combo + UNISON, DETUNE, SPREAD, UNI PHASE, DRIFT, VOICE VAR, NOISE, SUB, SYNC, AM DEPTH dials | 11 |
| Envelopes | AMP: ATTACK, DECAY, SUSTAIN, RELEASE, ENV CRV; FLT: F ATK, F DEC, F SUS, F REL, F AMT | 10 |
| Filter · Drive · Output | FILTER combo, CUTOFF (hero), RESO, FLT DRV, KEY TRK, CURVE combo, DRIVE, SAT, OUTPUT | 9 |
| LFO & Mod Matrix | SHAPE combo, SYNC toggle, DIV combo, LFO RATE, LFO CUTOFF, LFO PITCH, VELOCITY, 4 × (MOD SRC, MOD DST, AMT) | 16 |
| Global FX | FX WET, DLY TIME, DLY FDBK, DLY WIDE, CHO DEPTH, CHO RATE, CHO MIX, REVERB, RVB MOD | 9 |
| Header | QUALITY (oversampling) combo | 1 |
| Header UI-only | PATCH preset combo, INIT, SAVE, LOAD | 4 |
| **Total** | | **87 APVTS + 8 UI-only = 95** |

68 dials (hero 1, standard 43, utility 24) + 18 combos + 1 toggle = 87 APVTS-bound controls; 4 OSC tabs + PATCH + INIT + SAVE + LOAD = 8 UI-only controls. Revealed controls not present in the previous console: Filter `KEY TRK` dial, LFO `SYNC` toggle and `DIV` combo, 4 × `MOD SRC` and `MOD DST` combos, and filter-curve pointer drag.

## Archive path

- `docs/ui/archive/2026-12-29-daylight-console/` holds the prior `baseline/`, `diff/`, `style-tile-1200x600.png`, `style-tile-1200x600@1.5x.png` and a copy of the prior `docs/ui/REVIEW.md` (history is never overwritten).
- `docs/ui/before/` (pre-redesign renders) is untouched in place.
- Active neo-retro console renders: `docs/ui/baseline/`, `docs/ui/style-tile-1200x600.png`, `docs/ui/style-tile-1200x600@1.5x.png`, `docs/ui/supersaw-1280x840.png`, `docs/ui/osc2-1280x840.png`, and `docs/mini-eef-ui.png` (copy of `baseline-1280x840.png`).

## Review R1 + R2 resolution

- R1 (daylight-console Stage 2 review): baseline promoted, `docs/mini-eef-ui.png` replaced, `before/` retained, post-promotion golden exit 0.
- R2 polish, 2026-12-30, all applied and verified before archiving/promoting:
  1. `tools/UiStyleTile.cpp`: redundant `placeText` of the wave tag removed (`drawWaveform` already paints `SAW`/`SQR`/`ANLG`); diagnostics keep the inset tag box.
  2. `Source/PluginEditor.cpp::resized()`: `area.removeFromBottom (bottomMargin)` moved before the FX bay so both the 8 px outer bottom margin and the 8 px row-2-to-FX gap exist; `EditorContract` asserts `fxSection.getBottom () == height - space2` at 1180×784, 1280×840, 1435×923 and 1600×1000.
  3. `OscillatorSection::resized()`: sub-header removed before the hairline (hairline above `VOICE · UNISON · MIX`) using full `label.lineHeight` (15 px); `ModulationSection` unchanged.
  4. `FilterSection.h/.cpp`: dead `endCurveDrag()` deleted; `visibilityChanged()` → `cancelCurveDrag (true)`; `mouseUp` only closes a pure left release; right/middle releases during an active left drag leave the gesture open.
  5. `tools/EditorContract.cpp`: caption-gap assertion corrected to `caption.getBottom () + labelGap <= control->getY ()`; right-button release test now sends a real right (popup) release while the left drag is active and asserts the gesture stays open, then a left release closes it; bottom-margin assertion added; gamma clamp checks added.
  6. `Source/UI/Displays/EnvelopeCurvePainter.h`: `shapedAttack`, `shapedDecay`, `shapedRelease` clamp `gamma` with `juce::jmax (0.0f, finiteOr (gamma, 1.0f))`.

## Review evidence

- Build: `cmake --build Build --parallel 4` exit 0; no compiler warnings in UI/tools files (only pre-existing `Source/PluginProcessor.cpp` warnings that are not in this refactor and the make jobserver notice).
- `ctest --test-dir Build --output-on-failure`: exit 0, 6/6 passed.
- `Build/EonMiniEEF_EditorContract`: exit 0, `PASS editor contract` (95 controls, 1/43/24 dial grades, no clipping/overlap, caption/value fit with 4 px margin, focus/tooltip/ASCII/focus-order checks, clamp 800×600 → 1180×784, curve drag clamp and gesture balance, right-release-keeps-drag, teardown silence, mod matrix/LFO dynamic state, hidden-tab automation dot, gamma clamp).
- Renders: both style tiles and all `EonMiniEEF_UISnapshotAt` renders exited 0 with zero diagnostics.
- Golden (`tools/ui-golden.sh`, `--max-delta=3 --max-percent=0`): five fresh renders vs `docs/ui/baseline/` all exit 0, `differing=0`, `worst_delta=0`.
- HSV accent coverage and rubric in `docs/ui/REVIEW.md`.

## Known limits / not verified

- Host/DAW interaction, live host gesture display, pluginval/auval and listening checks were not run in this stage; build, CTest, EditorContract, snapshot renders, golden and HSV measurements are the evidence.
- `EonMiniEEF_EditorContract` runs in a headless JUCE initialiser; the live focus peer test is macOS-only. The right-release regression constructs JUCE `MouseEvent`s directly, not through a native event queue.
- HSV coverage uses the specified cyan 165–205° / amber 20–45° mask at saturation ≥ 0.35, value ≥ 0.35 (anti-aliased fringes included), not WCAG contrast testing.
- The archived daylight-console renders remain as history and are not compared further.
