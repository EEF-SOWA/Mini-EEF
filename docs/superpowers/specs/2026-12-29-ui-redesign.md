# ADR: Daylight console UI redesign

- Date: 2026-12-29
- Status: Approved and finalized (2026-12-29); after renders promoted to `docs/ui/baseline/`, pre-redesign renders kept in `docs/ui/before/`, and `docs/mini-eef-ui.png` replaced. Review round-1 fixes applied without changing the palette/frame.
- Scope: UI/layout/state feedback and UI tests only. DSP, parameter IDs/ranges, value formatting, preset IO, processor metering and plugin identifiers are unchanged.

## Direction

A daylight machined-aluminium studio console: a light bead-blasted unibody carries dark recessed instrument bays beneath one continuous SIGNAL SPINE (`OSC 1–4 → FILTER → AMP → FX → DRIVE → OUT`). OSC 1 is the only hero bay; a single signal-orange accent is reserved for live, active, focus, automation and preset feedback.

The Stage 1 style tile was approved by the Lead in `docs/ui/STYLE-TILE-REVIEW.md`; Stage 2 reuses that palette, material painters and frame without rebuilding them.

## Tokens, dial grades and light grammar

- Single source: `Source/UI/PanelStyle.h` (colours, spacing/radius/motion, typography and dial-grade table) and `PanelStyle.cpp` (cached IBM Plex Sans faces and font accessors).
- Palette: light chassis `chassisLit`→`chassisShade`, dark bays `bayShade`→`bayLit`, wells `wellShade`→`wellLit`, semantic ink/state tokens, single accent family (`accent`, `accentHot`) plus meter `meterNormal`/`warn`/`clip`.
- Typography: five sizes (10.5 / 11.5 / 13 / 20 / 24), weights Regular/SemiBold, fixed tracking and 1.0 horizontal scale. Compact captions 10.5 SemiBold; hero/primary/standard captions 11.5 SemiBold. No `drawFittedText` shrink.
- Dial grades (footprint including printed scale): hero 92 / row 112, primary 64 / row 84, standard 52 / row 72, compact 40 / row 60; caption band 20 px. All grades share a 270° printed scale, knurled skirt, satin dark cap, TL rim light, BR shadow, ink pointer and value arc (`inkMuted` at rest, `accent` on hover/focus/automation, 2.5 px on active).
- Light grammar: one top-left 45° source. Raised chassis/keys/knobs highlight TL and cast shadows +x/+y BR; recessed bays/wells/readout/meter shadow TL and carry a lit BR lip. Pressed keys invert to concave. No wood, brushed plate, script, screws or card grid.
- State model (`EonLookAndFeel::State`): normal, hover, active, focus, automation, disabled. Focus uses an inset 2 px accent ring with 1 px `focusGap` inside button/field bounds (JUCE clips child painting); dial focus rings are inside the slider bounds. Automation adds a 2 px accent caption underline and accent arc for three 30 Hz ticks; single autonomous slider changes pulse, ≥2 slider changes in one tick are treated as a preset pulse on PATCH combo + readout border. Completed gestures (drag, wheel, double-click, keyboard) sync at gesture boundaries, actively dragged dials are excluded from automation classification, and explicit presets sync/suppress per-dial pulses (so a genuine single-parameter change inside the ~100 ms suppression window may not flash its per-dial pulse, though value/readout update). The preset pulse draws a 2 px accent inset combo border (stronger than the 1 px hover border) even while PATCH is focused/hovered. Disabled uses `inkDisabled` at reduced alpha.
- Meter: 12 segments per channel, 8 px rows, 2 px gap/radius; segments 0–8 `meterNormal`, 9–10 `warn`, 11 `clip`, unlit at 0.18 alpha; 2 px `accent` peak-hold top bar applies to segments 0–10 and a held segment 11 stays clip-red (never accent). `PeakMeter` latches clip when the processor-reported peak is ≥0.999; in oversampling modes the processor measures block peak before the oversampled output stage (existing processor limitation). Clicking the meter well clears both latches.

## Layout summary

- Pure geometry in `Source/UI/EditorLayout.h` (`eon::layout::makeEditorLayout`) shared by `resized()`, `paint()`, `timerCallback()`, mouse hit-testing and `EditorContract`.
- Header height 64: brand (16, 8, 196, 48), centred readout 48 px tall (width 216–280), QUALITY/PATCH combos and three 64×36 action keys at the right, meter well at (W-196, 8, 180, 48).
- SIGNAL SPINE at (16, 64, W-32, 24) with six stations and four OSC pips that light while oscillator level > 0.
- Body at (16, 96, W-32, H-112); extra height over 800 grows Row A by 2/3 and Row C by 1/3, Rows B/D stay 112 px.
- Row A: OSC 1 hero bay (~44% of body minus gap) with WAVE combo + hero/primary rows; OSC 2–4 bay with three equal lanes, each with OSC title + wave combo and six compact dials.
- Row B: full-width VOICE · UNISON · MIX strip with VOICE combo + 10 standard dials.
- Row C: unequal bays at 32% / 29% / remainder — AMP · FILTER ENVELOPE (2×5 standard), FILTER · OUTPUT (2 combos + 2×3 standard), MODULATION (SHAPE combo + 4 standard; MATRIX slot + 4 standard).
- Row D: full-width GLOBAL FX · DELAY · CHORUS · REVERB with 9 standard dials.
- All 80 controls fit without clipping/overlap at 1200×800, 1320×860, 1600×1000 and 1435×923. Clamp below limits still returns to 1200×800.

## Font asset provenance

IBM Plex Sans Regular (400) and SemiBold (600), SIL OFL 1.1:

- Upstream release tag `@ibm/plex-sans@1.3.6`, tag commit `2e90fe366fdc27c12682db13e5aa20ded3d90908`.
- `Assets/Fonts/IBMPlexSans-Regular.ttf` SHA-256 `b47ebd72b5ce53b60f909033ff84d6fc12358cc147e2981f8c321ad3f36246b6`.
- `Assets/Fonts/IBMPlexSans-SemiBold.ttf` SHA-256 `c51119b25f4a296da2b66edf3201b9aa1735091ed7efc1fca0313346f3851a4d`.
- `Assets/Fonts/OFL.txt` from google/fonts commit `d50d12f162efc7bde4ce60f64b03949c56c9f317`, SHA-256 `7e6b2818edbd8f6a01ae80641cc8f16a51080d08fb4e532be3a0b6f74adb07da`.
- Embedded via `juce_add_binary_data(EonUiAssets ... NAMESPACE EonUiAssets)`, linked to `EonMiniEEF` and tools; loaded/cached with `Typeface::createSystemTypefaceFor`; popup section headers use the bundled SemiBold face. Full URLs/hashes are in `PROVENANCE.md`.

## Review evidence

- Style tile: `docs/ui/style-tile-1200x600.png` and `@1.5x` were re-rendered after the inset focus-ring fix; accent-like coverage is 0.65% at 1× and 0.66% at 1.5× (`docs/ui/STYLE-TILE-REVIEW.md`), and Lead sign-off remains valid with the post-sign-off note. Rest-state editor renders stayed byte-identical to `docs/ui/baseline/` (golden exit 0, 0 differing pixels).
- Gates: full Release build exit 0; CTest 6/6 exit 0; `scripts/run_dsp_sanity.py` exit 0; strengthened `EonMiniEEF_EditorContract` PASS including layout geometry, caption fit with 4 px margin, focus/tooltip/focus-order/ASCII checks, clamp, keyboard parameter gestures, held clip-zone segment, preset-pulse focus overlay and false-pulse regressions. OFL.txt is present and byte-identical in VST3, AU and Standalone Resources.
- Before/after matrix: `docs/ui/before/before-{1200x800,1200x800@1.5x,1320x860,1320x860@1.5x,1600x1000}.png` and the promoted `docs/ui/baseline/baseline-{...}.png`.
- Golden (`--max-delta=3 --max-percent=0`): pre-promotion before→after pairs all exited 1 as expected for an intentional wholesale redesign (diff PNGs in `docs/ui/diff/`); post-promotion fresh renders against the new baseline exit 0 for all five pairs with 0 differing pixels.
- Rubric: baseline 18/30 (3.0), after 28/30 (4.67); full reasons, golden numbers, accent coverage and known limits in `docs/ui/REVIEW.md`.

## Consequences and follow-ups

- No DSP or state-format changes; existing tests remain meaningful and pass.
- JUCE 8 `setResizable(true, true)` injects a visible `ResizableCornerComponent`; the contract allowlists that JUCE-owned child plus the single `TooltipWindow`.
- `EDITOR_WANTS_KEYBOARD_FOCUS TRUE` sets `JucePlugin_EditorRequiresKeyboardFocus=1`; live host key delivery and host gesture display still need DAW verification.
- Lead approved the after renders; finalization replaced `docs/mini-eef-ui.png`, promoted `after/` to `baseline/`, kept pre-redesign renders in `before/`, and recorded the post-promotion golden pass in `docs/ui/REVIEW.md`.
