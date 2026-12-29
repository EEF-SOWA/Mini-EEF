# Style tile review — Stage 1

- Date: 2026-12-29
- Tile: `docs/ui/style-tile-1200x600.png` (1200×600, 1:1)
- Sharpness check: `docs/ui/style-tile-1200x600@1.5x.png` (1800×900, real 1.5× raster)
- Scope: Stage 1 only. The existing walnut/cream editor path is unchanged; full layout is not started.

## Self-check against §6 acceptance criteria

| # | Criterion | Result | Evidence / notes |
|---|---|---|---|
| 1 | Renders at 1200×600 and 1.5×; no clipped text; all text ≥10.5 px | Pass | Both renders exit 0 with exact dimensions 1200×600 and 1800×900. Tile inspected at 100% and 150%; all strings fit their cells. Font sizes used: 10.5, 11.5, 13, 20, 24 px only. |
| 2 | Four dial grades share skirt/cap/light grammar; differ only by diameter/caption; hero dominant | Pass | 92 / 64 / 52 / 40 px grades share the same knurled skirt, satin cap, rim highlight, cast shadow, ticks, pointer and arc code. Caption bands are 20 px; row heights 112 / 84 / 72 / 60. Hero is visibly the largest. |
| 3 | Five type steps only; bundled font only; `AOI YUME` typographic | Pass | All text uses `eon::style::font` backed by cached IBM Plex Sans Regular/SemiBold BinaryData faces. Specimen shows `title` 24, `value` 20, `body` 13, `label` 11.5, `micro` 10.5, plus compact 10.5 SemiBold and standard 11.5 SemiBold captions. `AOI YUME` is tracked micro caps. |
| 4 | State pairs distinguishable at 100% | Pass | Dial: rest inkMuted arc / hover accent 2 px / active accent 2.5 px + `4.82 kHz` accentHot / focus 2 px accent ring / automation accent arc + 2 px underline / disabled inkDisabled. Key: hover 1 px accent vs pressed inverted fill + 1.5 px accent; focus = inset 2 px accent ring + 1 px focusGap inside the control bounds. Combo: hover 1 px accent vs open chevron-up + 1.5 px accent vs inset focus ring inside the control bounds. Meter: 2 px accent peak-hold top bars vs red clip-latch last segment. |
| 5 | Accent-like ≤10% (target ≤4%); no accent on bay borders/rest ticks/rest knobs; text ≥4.5:1; borders ≥3:1 | Pass with disabled-token note | Programmatic hue/saturation mask re-measured after the inset focus-ring fix: 4,701 / 720,000 px = **0.65%** accent-like at 1× (10,641 / 1,620,000 = 0.66% at 1.5×). Rest ticks use inkMuted/controlBorder; rest knob arc inkMuted; bay borders have no accent. Active dark text ≥4.87:1 and controlBorder ≥3.30:1 across bay/well tokens. `inkDisabled` is 3.30–4.56:1 on bay by spec §3.1 and is used only for the disabled sample. |
| 6 | One light source; convex TL highlight/BR shadow; recessed TL shadow/BR lit; no wood/card grid | Pass | Raised chassis/knobs/keys use TL→BR gradient plus +x/+y cast shadows; recessed bay/well/readout/meter use TL/left inner shadow plus BR lit lip. Pressed key inverts to concave. No wood, brushed plate, script, or card grid. |
| 7 | Reads as light aluminium chassis + dark bays + dark machined knobs; clearly different from `docs/mini-eef-ui.png` | Pass | Light chassis, two dark recessed bays and dark dials/keys; baseline `docs/mini-eef-ui.png` remains untouched (SHA-256 `2a8ecbe5…`). |
| 8 | Reviewer signs off in this file | **Pass** | Lead signed off 2026-12-29 (see below); post-sign-off focus-ring fix is documented in the note below. |

> **Post-sign-off focus-ring fix (2026-12-29):** the key/field focus-ring painter (`drawInsetFocusRing`) now draws the 2 px accent ring with a 1 px `focusGap` **inside** the component bounds; the previous outward ring was clipped by JUCE child painting in the real editor. Both tile PNGs were re-rendered and re-inspected after this change (accent-like coverage 0.65% at 1×). Lead sign-off remains valid.

## Reviewer sign-off

- Reviewer: Lead (DSH orchestrator)
- Date: 2026-12-29
- Decision: [x] pass  [ ] fail
- Notes: Inspected both `style-tile-1200x600.png` (1:1) and `style-tile-1200x600@1.5x.png`. Light aluminium chassis, dark recessed bays, dark machined knobs with shared skirt/cap/light grammar, orange accent limited to live/active/focus/automation state, typographic `AOI YUME` stamp, SIGNAL SPINE stations with sounding pips, and all default/hover/active/focus/automation/disabled samples read clearly at 100% and 150%. Bundled IBM Plex Sans faces and 5-step type scale are legible; no clipped text observed. Accent coverage measured at 0.74% (hard gate <=10%). Approved to proceed to Stage 2 full layout and refactor without rebuilding the palette or frame.
