# EEF-JP8000 editor review — 2026-12-30 neo-retro console

- Date: 2026-12-30
- Direction: deep petrol-slate neo-retro technical console. The 2026-12-29 daylight-console renders are archived at `docs/ui/archive/2026-12-29-daylight-console/` (baseline, diff, style tiles, and a copy of the prior [REVIEW](archive/2026-12-29-daylight-console/REVIEW.md)); that history is not overwritten.
- Active renders: `docs/ui/baseline/baseline-{1180x784,1180x784@1.5x,1280x840,1280x840@1.5x,1600x1000}.png`; `docs/ui/style-tile-1200x600.png`, `docs/ui/style-tile-1200x600@1.5x.png`; `docs/ui/supersaw-1280x840.png`, `docs/ui/osc2-1280x840.png`; README hero `docs/mini-eef-ui.png` (copy of `baseline-1280x840.png`).
- Pre-redesign renders remain in `docs/ui/before/` (untouched).

## Comparison with the archived daylight console (2026-12-29)

| Aspect | Archived 2026-12-29 daylight console | 2026-12-30 neo-retro console |
| --- | --- | --- |
| Material | Light aluminium chassis, dark recessed bays | Deep petrol-slate chassis, recessed bays and wells |
| Accent | Single signal orange `#FF6B3D` | Cyan `#3CC8D4` primary (hover/focus/readout/live wave) + amber `#E89B3C` secondary (drag/automation, FLT path, route arrows, warnings) |
| Oscillators | OSC 1 hero bay + OSC 2–4 bays | OSC 1–4 tabs with one shared wave preview well and per-OSC 6 dials; `VOICE · UNISON · MIX` strip below |
| Filter | Filter bay with cutoff knobs | Hero Filter Cutoff (76 px) + live TPT SVF transfer curve with pointer drag (cutoff x, resonance y) |
| Envelope | AMP / FILTER envelope bay | Dual AMP (cyan) / FLT (amber) envelope curve over the 10 envelope dials |
| Modulation | LFO + matrix amount | Exposed LFO Sync / Division, 4 matrix slots each with source → destination → amount |
| Exposed controls | 80 APVTS controls | 87/87 APVTS controls (key tracking, LFO sync/division, 4× source/destination added) |
| Layout | 4 rows, 1200×800 min | 6 modular sections, 1180×784 min, 1280×840 default, 1600×1000 max, 8 px outer margins |
| Captions/context | Fixed 64 px header, 24 px spine, 112 px rows | Fixed 60 px header, 24 px SIGNAL SPINE, rows 328/244 (extra 55/45), FX 96, bottom margin 8 |

## Rubric scores (scored from the rendered PNGs)

| Item | Score | Reason | Next fix |
|---|---:|---|---|
| Hierarchy | 5 | Hero CUTOFF (76 px, row 94) is the visual anchor; standard (50 px) and utility (40 px) grades recede (1/43/24 distribution across 68 dials); six bounded bays and the live curve give a clear reading order from OSC to FX. | None required. |
| Legibility | 4 | All labels and values render without clipping at 1180×784 and 1.5×; bundled IBM Plex Sans with 10.5 / 11.5 / 13 / 20 / 24 steps and no fit-shrink; compact utility captions are 10.5 SemiBold. Muted micro captions sit near the floor at the 1180 px minimum. | Optional future polish: raise `inkMuted` micro captions to `inkSecondary` if the frame ever reopens. |
| Consistency | 5 | Palette, spacing, radii, five type steps, three dial grades and state colours come from `PanelStyle.h`; every dial shares skirt/cap/scale/rim grammar; all tested sizes align to the same tokens (8 px bottom margin asserted at four sizes). | None required. |
| Material/detail | 5 | Petrol-slate chassis and bays, recessed wells, knurled skirts, rim lights and keys share one top-left light grammar; the filter and envelope displays are pure two-tone painters (cyan/amber) consistent with the palette. | None required. |
| State feedback | 5 | Default/hover/active/focus/automation/disabled states; inset focus ring; 2 px automation underline + arc for 3 ticks; preset pulse overlay; meter peak hold + clip-red latch; `inactiveRoute` muting on LFO rate and mod amounts; hidden-OSC automation dot on tabs; filter curve drag with host gesture pair (right/middle release ignored). | Host/DAW interaction remains separate evidence. |
| Identity | 4 | EON AUDIO typographic mark, SIGNAL SPINE with six signal stations and 4 OSC pips, waveform preview well, live TPT SVF curve and dual envelope display make the neo-retro technical-console idiom recognisable. | None required. |
| **Total** | **28/30 (4.67)** | | |

## Gate results

| Gate | Result |
|---|---|
| `cmake --build Build --parallel 4` | Exit 0; no compiler warnings in UI/tools sources (pre-existing `Source/PluginProcessor.cpp` warnings only) |
| `ctest --test-dir Build --output-on-failure` | Exit 0 — 6/6 passed |
| `Build/EonMiniEEF_EditorContract` | Exit 0 — `PASS editor contract`: 95 controls (74 visible per OSC tab), 1/43/24 dial grades, no clipping/overlap, caption/value fit with 4 px margin, focus/tooltip/ASCII/focus-order checks, clamp 800×600 → 1180×784, FX bay bottom == height − 8 at 1180×784 / 1280×840 / 1435×923 / 1600×1000, curve drag clamp and balanced gestures, right release during active left drag keeps the gesture open and left release closes it, teardown silence, LFO/matrix dynamic state, hidden-tab automation dot, negative/NaN gamma clamp |
| Style tile renders | Exit 0 with zero diagnostics: `style-tile-1200x600.png` (1200×600) and `style-tile-1200x600@1.5x.png` (1800×900) |
| Snapshot renders | Exit 0 with zero diagnostics: `baseline-1180x784.png`, `baseline-1180x784@1.5x.png`, `baseline-1280x840.png`, `baseline-1280x840@1.5x.png`, `baseline-1600x1000.png`, `supersaw-1280x840.png` (`--preset=1`), `osc2-1280x840.png` (`--osc=2`) |

### Golden comparison (`tools/ui-golden.sh`, `--max-delta=3 --max-percent=0`)

Fresh renders re-rendered into `/tmp/eef-v2-golden-check/` and compared against `docs/ui/baseline/`:

| Pair | Exit | Differing pixels | Worst delta |
|---|---:|---|---:|
| `baseline-1180x784.png` | **0** | 0 / 925,120 (0.000%) | 0 |
| `baseline-1180x784@1.5x.png` | **0** | 0 / 2,081,520 (0.000%) | 0 |
| `baseline-1280x840.png` | **0** | 0 / 1,075,200 (0.000%) | 0 |
| `baseline-1280x840@1.5x.png` | **0** | 0 / 2,419,200 (0.000%) | 0 |
| `baseline-1600x1000.png` | **0** | 0 / 1,600,000 (0.000%) | 0 |

### HSV accent coverage

Measured on the final PNGs with an HSV mask: cyan hue 165–205° or amber hue 20–45°, saturation ≥ 0.35, value ≥ 0.35.

| Render | Cyan px | Amber px | Accent px / Total px | Coverage |
|---|---:|---:|---:|---:|
| `docs/ui/style-tile-1200x600.png` | 18,140 | 1,532 | 19,672 / 720,000 | **2.73%** |
| `docs/ui/style-tile-1200x600@1.5x.png` | 37,728 | 3,450 | 41,178 / 1,620,000 | **2.54%** |
| `docs/ui/baseline/baseline-1180x784.png` | 32,720 | 3 | 32,723 / 925,120 | **3.54%** |
| `docs/ui/baseline/baseline-1280x840.png` | 34,759 | 5 | 34,764 / 1,075,200 | **3.23%** |
| `docs/ui/baseline/baseline-1600x1000.png` | 40,134 | 7 | 40,141 / 1,600,000 | **2.51%** |
| `docs/ui/supersaw-1280x840.png` | 35,203 | 90 | 35,293 / 1,075,200 | **3.28%** |

Every render is below the 4% target and 10% hard gate. Cyan carries the live waveform, hover/focus dial arcs, readout value, focus rings and sounding pips; amber is reserved for the FLT envelope trace, active routing arrows, drag/automation dial arcs, hidden-OSC automation dots, warn meter segments and the destructive INIT key border (clip) with warm hover/press text.

## R2 polish applied before archiving/promoting (2026-12-30)

1. `tools/UiStyleTile.cpp` — removed the duplicate `placeText` wave tag; `WaveformPreview::drawWaveform` already draws `SAW`/`SQR`/`ANLG`. Diagnostics keep the tag's inset rect only.
2. `Source/PluginEditor.cpp::resized()` — outer 8 px bottom margin reserved before the FX bay, keeping both the outer margin and the 8 px row gap (`60+24+8+328+8+244+8+96+8 = 784`); asserted at 1180×784, 1280×840, 1435×923 and 1600×1000.
3. `Source/UI/Sections/OscillatorSection.cpp` — hairline moved above `VOICE · UNISON · MIX`, hitting the sub-header before the divider and allocating full `label.lineHeight` (15 px).
4. `Source/UI/Sections/FilterSection.{h,cpp}` — deleted dead `endCurveDrag()`; `visibilityChanged()` uses `cancelCurveDrag (true)`; `mouseUp` accepts only a pure left release (right/middle releases during an active left drag leave the gesture open). `notifyUi = false` is destructor-only.
5. `tools/EditorContract.cpp` — caption-gap assertion fixed to `caption.getBottom () + labelGap <= control->getY ()`; right-button release test sends a right (popup) release during an active left drag (asserts open) then a left release (asserts closed); bottom-margin assertion added; gamma clamp checks added.
6. `Source/UI/Displays/EnvelopeCurvePainter.h` — `gamma` clamped via `juce::jmax (0.0f, finiteOr (gamma, 1.0f))` in `shapedAttack`, `shapedDecay`, `shapedRelease`.

## Known limits / not verified in this stage

- **Host / DAW interaction**: no pluginval/auval, host-window, popup-menu, tooltip or real keyboard Tab traversal capture was run; the gates are build, CTest, EditorContract, snapshot renders, golden and HSV measurements.
- **Live gesture display**: the contract calls `FilterSection`/`EonMiniEEFEditor` mouse handlers with constructed JUCE events; host automation-lane gesture display and native event delivery remain unverified.
- **Live focus peer test**: Executed macOS-only (`#if JUCE_MAC`) in `EditorContract`; skipped on non-macOS targets.
- **JUCE resizable corner**: JUCE 8 `setResizable(true, true)` injects a `ResizableCornerComponent`; the contract permits one `TooltipWindow` plus that JUCE-owned corner only.
- **Preset-pulse suppression window**: a genuine single-parameter automation change inside the 3-tick (~100 ms) preset-pulse suppression window may not flash its per-dial pulse; value and readout still update.
- **Processor peak semantics**: clip latches on processor-reported peak ≥ 0.999; oversampling modes measure block peak before the oversampled output stage (existing processor limitation, unchanged).
- **HSV mask**: coverage counts anti-aliased fringes under the specified cyan/amber hue mask; it is not a WCAG contrast measurement.
- **Fonts/OFL**: bundled IBM Plex Sans assets unchanged; OFL packaging was verified in the prior stage and not re-run here.
- **Listening / Windows / Linux**: no listening checks, nor Windows or Linux builds, were performed in this stage.
