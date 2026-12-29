# EEF-JP8000 editor redesign review — Stage 2

- Date: 2026-12-29
- Style tile sign-off: **approved by Lead** in `docs/ui/STYLE-TILE-REVIEW.md` (both 1200×600 and 1800×900 inspected; no palette/frame rebuild in Stage 2).
- Before renders (pre-redesign): `docs/ui/before/before-{1200x800,1200x800@1.5x,1320x860,1320x860@1.5x,1600x1000}.png`.
- After renders (approved and promoted to baseline): `docs/ui/baseline/baseline-{1200x800,1200x800@1.5x,1320x860,1320x860@1.5x,1600x1000}.png`.
- Diff renders: `docs/ui/diff/{1200x800,1200x800@1.5x,1320x860,1320x860@1.5x,1600x1000}-diff.png`.
- Finalized 2026-12-29: the pre-redesign `baseline/` folder moved to `before/`, the approved `after/` folder was promoted to `baseline/`, and `docs/mini-eef-ui.png` now holds the new 1320×860 render.

## Rubric scores (scored from the actual PNGs)

### Before — `docs/ui/before/before-1320x860.png`

| Item | Score | Reason | Next fix |
|---|---:|---|---|
| Hierarchy | 3 | OSC 1 is identifiable by its larger bay and knobs, but seven etched sections carry similar border/heading weight and the header readout, buttons and meter compete. | One hero bay, unequal bays/strips, one continuous spine. |
| Legibility | 3 | Captions are small at 100% and secondary text is faded; values appear only in the header or while dragging. | 11.5/10.5 SemiBold captions with no shrink, bundled font, persistent readout. |
| Consistency | 3 | Walnut, cream knobs, dark plate and flat etched boxes mix material stories; spacing and states vary outside a token scale. | Single token file and one material/light grammar. |
| Material/detail | 3 | Knobs are detailed, but walnut cheeks, cream plastic, anodised plate and flat bordered cards do not share one lighting rule. | Light aluminium chassis + dark recessed bays + dark machined knobs. |
| State feedback | 3 | Hover/drag accents, sounding lamps and peak hold exist; focus, disabled, automation, preset feedback and clip latch do not. | Explicit state model, automation/preset pulses and clip latch. |
| Identity | 3 | Good vintage-analogue imitation; the script signature is weak and not structural. | SIGNAL SPINE, typographic AOI YUME stamp and hero-bay hierarchy. |
| **Total** | **18/30 (3.0)** | | |

### After — `docs/ui/baseline/baseline-1320x860.png` (cross-checked at 1200×800, 1600×1000 and both 1.5× renders)

| Item | Score | Reason | Next fix |
|---|---:|---|---|
| Hierarchy | 5 | OSC 1 hero bay with 92 px hero and 64 px primary knobs dominates immediately; standard 52 px and compact 40 px grades recede cleanly; Row C's unequal bays and the full-width strip/FX bays remove card competition. | None required. |
| Legibility | 4 | All labels and values are readable at 1200×800 and at 1.5×; captions use 11.5/10.5 px SemiBold with no fit-shrink and bundled IBM Plex Sans; readout is persistent. Compact 10.5 px captions and inkMuted micro captions sit close to the legibility floor at the 1200 px minimum. | Optional future polish: raise inkMuted micro labels to inkSecondary if a non-frozen frame revision ever occurs; no gate failure. |
| Consistency | 5 | Spacing, radii, five type steps, dial grades, state colours and shadows all come from `PanelStyle`/`EonLookAndFeel`; all knob grades share skirt/cap/ticks/light; header and bays stay aligned at all tested sizes. | None required. |
| Material/detail | 5 | Light aluminium chassis, dark recessed bays/wells, dark machined knobs and keys share one TL→BR light grammar; no wood, brushed plate, script, screws or card grid. | None required. |
| State feedback | 5 | Default/hover/active/focus/disabled styles; 2 px accent automation underline + accent arc for 3 ticks; single-change vs multi-change preset handling; patch/readout 1 px accent pulse; 12-segment meter with 2 px accent peak-hold bar and red clip latch; bypass is N/A (host-owned). | None required; host/DAW interaction remains separate evidence. |
| Identity | 4 | SIGNAL SPINE with six signal stations and live OSC 1–4 pips, typographic AOI YUME stamp and the OSC 1 hero bay form a distinctive structural signature; the daylight hardware-console idiom is still familiar. | None required; keep the approved palette/frame frozen. |
| **Total** | **28/30 (4.67)** | | |

## Gate results

| Gate | Result |
|---|---|
| `cmake --build Build --parallel 4` | Exit 0 |
| `ctest --test-dir Build --output-on-failure` | Exit 0 — 6/6 tests passed |
| `python3 scripts/run_dsp_sanity.py` | Exit 0 — PASS (44.1/48/96/192 kHz; finite, bounded, DC checks) |
| `Build/EonMiniEEF_EditorContract` | Exit 0 — PASS editor contract at 1200×800, 1320×860, 1600×1000, 1435×923; 80 controls; 3/3/43/18 grade distribution; caption/value fit with 4 px margin; focusable controls with ASCII tooltips and explicit focus orders; clamp 800×600 → 1200×800; dynamic readout diffs; clip latch/clear/advance; single-slider automation pulse vs multi-slider preset pulse; focus-ring clipping regression for key, field and dial; focused preset-pulse border; held clip-zone segment; gesture-completed/keyboard-gesture/INIT/drag-plus-automation pulse regressions |
| Style tile re-render check | Exit 0 — tile PNGs were re-rendered after the inset focus-ring fix; 1× SHA-256 `e3221be8…`, 1.5× `b4505163…` (Stage 1 hashes were `8e42bfb8…` / `0614e6a5…`). Accent-like coverage **0.65%** at 1× / **0.66%** at 1.5× per `STYLE-TILE-REVIEW.md`; Lead sign-off remains valid. |

### Golden comparison (`tools/ui-golden.sh`, `--max-delta=3 --max-percent=0`)

Pre-promotion comparison of the old baseline (`before/`) against the approved after renders: exit 1 is expected for an intentional wholesale redesign; no pass was faked. After promotion, re-rendering the final code and comparing it with the new `baseline/` returned exit 0 for all five pairs (0 differing pixels), recorded below the table.

| Pair | Exit | Differing pixels | Worst delta |
|---|---:|---|---:|
| `1200x800` | **1** | 959,963 / 960,000 (99.996%) | 233 |
| `1200x800@1.5x` | **1** | 2,159,799 / 2,160,000 (99.991%) | 234 |
| `1320x860` | **1** | 1,135,163 / 1,135,200 (99.997%) | 232 |
| `1320x860@1.5x` | **1** | 2,553,997 / 2,554,200 (99.992%) | 233 |
| `1600x1000` | **1** | 1,599,965 / 1,600,000 (99.998%) | 229 |

Post-promotion regression check (`tools/ui-golden.sh docs/ui/baseline/... <fresh render> ...`): `1200x800`, `1200x800@1.5x`, `1320x860`, `1320x860@1.5x`, `1600x1000` all **exit 0**, `differing=0`, `worst_delta=0`.

### Accent discipline at rest

Measured with the same hue/saturation mask as the style tile (hue 4–32°, saturation ≥ 0.35, value ≥ 0.45):

| Render | Accent-like pixels | Coverage |
|---|---:|---:|
| `baseline-1200x800.png` | 236 / 960,000 | **0.02%** |
| `baseline-1320x860.png` | 236 / 1,135,200 | **0.02%** |
| `baseline-1600x1000.png` | 232 / 1,600,000 | **0.01%** |

At rest, accent appears only on live oscillator pips and the readout value (`accentHot`); bay borders, rest dial arcs, rest ticks and structure carry no accent. All tested renders are well below the 4% target and 10% hard gate.

## Lead sign-off

- Reviewer: Lead (DSH orchestrator)
- Date: 2026-12-29
- Decision: **pass** — approved for finalization and commit.
- Notes: Inspected the rendered 1200×800, 1320×860 and 1600×1000 panels plus the 1320×860@1.5× render. OSC 1 hero hierarchy, light chassis/dark bay/knob material system, 80-control fit with no clipping or overlap, readable bundled-font captions, single orange state accent, SIGNAL SPINE identity and meter/readout placement all meet the approved style tile and rubric. `before/` kept, `after/` promoted to `baseline/`, and `docs/mini-eef-ui.png` replaced.

## Known limits / not verified in this stage

- **JUCE resizable corner child**: retaining `setResizable(true, true)` makes JUCE 8 add a visible `ResizableCornerComponent` child. `EditorContract` therefore allows exactly one `TooltipWindow` plus that JUCE-owned corner, and rejects any other non-control child. This is the only deviation from the literal “only TooltipWindow” wording, required to preserve the specified `setResizable(true, true)` behaviour.
- **Focus-ring clipping**: JUCE clips each Button/ComboBox child to its own bounds, so `drawKey()` and `drawField()` draw the 2 px accent focus ring with a 1 px `focusGap` inside the control; normal/hover/pressed/disabled borders remain outside it. Dial focus stays inside the slider bounds. `EditorContract::checkFocusRingClipping` paints focused key/field/dial into exact-size images and asserts accent pixels appear in the top focus band, so it fails if the ring is drawn only outside.
- **Preset pulse while focused/hovered**: `drawField` draws a 2 px accent inset preset border (stronger than the 1 px hover border) independently of state, so the PATCH pulse stays visible and distinct from hover when the combo is focused or hovered while the inset focus ring remains. Contract covers the focused and hover-vs-hover+pulse painter paths.
- **Preset-pulse suppression window**: a genuine single-parameter automation change that occurs inside the 3-tick (~100 ms) preset-pulse suppression window may not flash its per-dial automation pulse; its value and readout still update. This is the deliberate trade-off for preventing false per-dial pulses after INIT/preset resets.
- **Processor peak semantics / clip latch**: the UI latches at the processor-reported peak ≥ 0.999. In oversampling modes the processor measures each block's peak before the oversampled output stage and each block overwrites peak; that existing measurement limitation is unchanged by this UI refactor. Peak hold on segment 11 stays clip-red without setting `clipLatched`; the 2 px accent hold bar applies to segments 0–10 only.
- **Keyboard gestures / host key delivery**: `EDITOR_WANTS_KEYBOARD_FOCUS TRUE` sets `JucePlugin_EditorRequiresKeyboardFocus=1`; unmodified arrow keys on focused dials are bracketed with `beginChangeGesture`/`endChangeGesture` via JUCE's `ScopedDragNotification`. The contract calls the production `KeyListener`/parameter-listener path directly and does not exercise host key delivery or Tab traversal; live DAW key delivery and host gesture display remain unverified.
- **OFL packaging**: macOS post-build copies `Assets/Fonts/OFL.txt` into VST3, AU and Standalone `Contents/Resources/OFL.txt`; verified byte-identical locally. The Windows release workflow copies it into the ZIP as `FONT-LICENSES/IBMPlexSans-OFL.txt`; the workflow itself was not executed on Windows here.
- **Host interaction**: host load, pluginval/auval, REAPER/roadtest, popup menus, tooltip appearance and real keyboard Tab traversal were not exercised in a DAW window; gates here are build, CTest, DSP sanity, contract, snapshots and golden comparisons.
- **Automation/preset timing**: pulses are timer-driven at 30 Hz for 3 timer ticks (~100 ms; spec describes ~110 ms as 3 ticks at 30 Hz). Completed gestures sync their sampled value at drag start/end, active drags are excluded from automatic-change classification, and explicit preset/INIT pulses sync and suppress per-dial automation. Contract verifies these; host-window visual focus/automation/preset states were not captured in the five rest-state after renders (the tile covers focus, and contract covers pulse properties plus clipped focus painting).
- **Bypass**: N/A by spec; no bypass control or parameter was added.
- **Finalization**: completed after Lead approval (`docs/mini-eef-ui.png` replaced; `after/` promoted to `baseline/`; `before/` retained; post-promotion golden exit 0 at all five pairs).
