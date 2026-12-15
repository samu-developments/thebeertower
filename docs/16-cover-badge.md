# 16. Cap badge

A green badge with the goat and "CAPRA" in white that clips into the three-lobed recess on top of the tower's
**original** round green cap, instead of the stock white badge. It fills the recess flush with the cap top, so the
cap looks plain green with a white logo. It covers the three round pin holes and the mark in the middle. Made by
`beer_tower_badge.FCMacro` (`freecadcmd beer_tower_badge.FCMacro`, output in `out/`).

**Print first:** `badge_outline_test` (`badge_outline_test.3mf` / `.stl` with the print files, or `out/badge_outline_test.stl`), a 2.5 mm tall frame of the
outline to check the shape before printing the real badge. See [Outline test](#outline-test).

**Prints:** `badge_body` (green) + `badge_inlay` (white), **face down** with the logo on the bed. No supports. The
clips point up.

![Cap badge](img/cover-badge.png)

## Shape

- The outline is the edge of the recess floor, traced from a top-down photo of the cap after outline test 3 (see
  [What outline test 3 showed](#what-outline-test-3-showed)). The macro holds one folded half-sector of it as a point
  list (`RECESS_HALF`, from the inner end of a slot to the tip of the next lobe), mirrors it about the lobe axis and
  repeats it for the three lobes, so it is exactly 3-fold and mirror symmetric. A smooth B-spline runs through the
  points. The trace is then scaled up uniformly about the middle (`RECESS_SCALE`, 1.0264) so the slot end to the
  opposite tip is 53.265 mm (`SLOT_TO_TIP`: the 53.0 mm measured with calipers, +0.5 % after outline test 5), see
  [What outline test 5 showed](#what-outline-test-5-showed) and [test 4](#what-outline-test-4-showed). The badge is 0.2 mm smaller than the recess all round
  (`FIT_CLEARANCE`).
- Recess (scaled trace): 75.3 mm lobe tip to lobe tip, 53.3 mm from the inner end of a slot to the opposite lobe tip,
  41.0 mm across a lobe from shoulder to shoulder, 7.9 mm slots. The badge: 74.9, 52.9, 40.6 and 8.3 mm.
- The plate is 1 mm thick, the depth of the recess, so the top sits flush with the cap (`BADGE_PROUD` = 0). The goat
  (24 mm, centred 18 mm from the middle) is in one lobe with its horns toward the tip. CAPRA (6.5 mm) runs straight across the middle, above the
  slot between the other two lobes. Both are 0.6 mm deep flush white inlays, kept off the clip roots. The eyes and
  the letter holes are green islands.
- 6 snap clips, one in each 5 mm square hole beside the slots. Each one is a 4 × 4 mm post, split into two 1 mm legs
  by a 2 mm slit. A barb on each leg hooks 0.3 mm under the cap wall. The catch faces are at 45°: they pull the badge
  down onto the recess floor and print without support. They also let you pry the badge out: put a thin blade in a
  slot and lever up.
- The scan shows that the mark in the middle of the cap is below the recess floor, so there is no pocket under the
  badge for it (`CENTRE_RELIEF_D` = 0). If the badge rocks on it, set it to about 12.

## Outline test

![Outline test](img/cover-badge-outline-test.png)

`badge_outline_test` is a 2.5 mm wide frame along the badge outline, with the same slots and the same
`FIT_CLEARANCE`, three 2 mm bars to a small ring in the middle, and a 4 mm square outline (0.8 mm wall) at each of
the six assumed clip-hole centres. All of it is 2.5 mm tall, so it stands 1.5 mm above the cap top but doesn't bend
(the 0.8 mm tall test 3 bent too easily to judge the fit). No clips, no art: it prints in a few minutes. Drop it
into the recess:

- It should drop in with a small even gap all round and lie flat. If it binds, raise `FIT_CLEARANCE`; if it rattles,
  lower it.
- Each square should sit inside a square hole of the cap, with about 0.5 mm of hole showing all round. If they are
  off, measure where the holes really are and set `HOLE_OFFSET` (across the slot) and `HOLE_R` (along it).

### What outline test 5 showed

Test 5 (scaled to 53.0 mm slot end to tip, scale 1.021) was very close, but still had some play. So the scale goes up
0.5 %: `SLOT_TO_TIP` = 53.0 x 1.005 = 53.265, `RECESS_SCALE` 1.0264.

- **New badge:** 74.9 tip to tip, 52.9 slot end to tip, 40.6 shoulder to shoulder, 8.34 mm slots (test 5: 74.5,
  52.6, 40.4, 8.30). Each lobe tip moves out about 0.2 mm, each shoulder 0.1 mm.
- **Unchanged:** `FIT_CLEARANCE` 0.2, `HOLE_R` 18.8, `HOLE_OFFSET` 6.25, the art. The inner face of each clip is now
  0.07 mm inside the slot edge (was 0.09), still above the 0.05 mm the macro checks for.

### What outline test 4 showed

![The scaled badge outline (magenta) and the test 4 outline (white, dashed) on the photo of the recess](img/cover-badge-outline-fix4.jpg)

Test 4 (the traced outline as is, `FIT_CLEARANCE` 0.2) fitted with no binding, and the slot width and the tongues
were fine, but it left a visible gap of about 0.5-1 mm all round. From the inner end of a slot to the opposite lobe
tip it was about 1.5 mm short. The photo trace comes out small:

| | Trace | Calipers |
|---|---|---|
| Slot end to opposite tip | 51.89 | 53.0 |
| Across a lobe, shoulder to shoulder | 39.94 | 41.5 |
| Tip to tip | 73.33 | ~75 (stock badge) |

- **Scaled, not offset:** the traced recess is scaled uniformly about the middle by `RECESS_SCALE`, worked out so the
  slot end to the opposite tip is `SLOT_TO_TIP` = 53.0 mm: 53.0 / 51.89 = 1.021. Offsetting the outline outward
  instead would have narrowed the slots, which already fit the tongues.
- **New recess:** 74.9 tip to tip, 53.0 slot end to tip, 40.8 shoulder to shoulder, 7.9 mm slots (was 7.7). **New
  badge** (0.2 inside): 74.5, 52.6, 40.4 and 8.3 mm (test 4: 73.0, 51.5, 39.5, 8.1). So each lobe tip moves out
  0.9 mm, slot end to tip grows 1.1 mm, each shoulder moves out 0.4 mm, and each slot gets 0.16 mm wider.
- **Unchanged:** `FIT_CLEARANCE` 0.2, `HOLE_R` 18.8 and `HOLE_OFFSET` 6.25 (absolute positions, not scaled), the
  goat and the text. The inner face of each clip is now 0.09 mm inside the slot edge (was 0.18).
- Across a lobe the scaled recess is still 0.7 mm under the 41.5 mm measured. If test 5 still shows a gap at the
  lobe flanks but the slot-end-to-tip length is right, the trace is a little narrow there rather than small overall.

### What outline test 3 showed

![The new badge outline on the photo of the recess](img/cover-badge-outline-fix3.jpg)

Test 3 (the outline built from lobes, shoulders and slots after test 2, `FIT_CLEARANCE` 0.3) still didn't fit everywhere, and the 0.8 mm frame bent
too easily. So the outline is no longer built from lobes, shoulders and slots with measured sizes:

- **Traced from a photo:** a top-down photo of the empty recess, scaled by the three pin holes (60 mm apart). The
  edge traced is the edge of the recess **floor** (where its texture ends, just inside the wall line), so it errs on
  the small side. It was averaged over the three lobes and both halves of each, so it is exactly symmetric, and is
  accurate to about ±0.3 mm. The full trace is `photo_scans/recess_traced_2026-10-30.csv`; the macro holds a folded
  half-sector of it (resampled every 0.8 mm, smoothed by at most 0.09 mm).
- **Against test 3:** about the same at the lobe tips and along the slot walls, about 0.4 mm further in along the
  lobe flanks, and 0.7-1.1 mm further in round the hub between the shoulders and the lobes. The slot ends are 9.5 mm
  from the middle (was 10.25), so the slots are a little longer.
- **Fit:** since the trace is the floor edge, `FIT_CLEARANCE` is now 0.2 (was 0.3).
- **Goat:** moved 2.5 mm toward the middle (`GOAT_Y` 18, was 20.5): the traced lobe is narrower where the horn tips
  were.
- **Outline test:** now 2.5 mm tall, with a 2.5 mm frame and 2 mm bars. The squares stay at `HOLE_R` 18.8 /
  `HOLE_OFFSET` 6.25 and are inside the new outline.
- `SLOT_TO_TIP`, `TONGUE_W`, `TONGUE_END_R`, `SHOULDER_W`, `SHOULDER_R`, `SHOULDER_BLEND`, `RECESS_GROW` and the old
  lobe profile are gone. `HOLE_OFFSET` is now a plain number (6.25) instead of being derived from `TONGUE_W`.

### What outline test 2 showed

![Outline test 2 and the new outline on the cap scan](img/cover-badge-outline-fix2.png)

The second test (`MOUTH_R` 5, 7.8 mm slots, holes at 19.4 / 6.25, `FIT_CLEARANCE` 0.15) only went in when pressed.
It showed:

- **Slot height** (where the slot ends round the tongue): good. `TONGUE_END_R` stays 10.25. **Slot width:** no
  complaint. `TONGUE_W` stays 7.5, so the slot is now 8.1 mm with the larger clearance.
- **Shoulders** (the round corners either side of each slot mouth): they rounded off too quickly. The real ones are
  rounder. An R 5 rounding of a sharp corner is now a round R 6.5 bulge (`SHOULDER_R`) that touches the slot wall,
  blended into the lobe edge with R 3 (`SHOULDER_BLEND`).
- **Measured on the recess:** 53 mm from the slot top to the flower tip, and 41.5 mm from shoulder to shoulder.
  - 53 is read as the inner end of a slot to the tip of the opposite lobe, straight across the middle. The model
    had 53.75 (10.25 + 43.5). With the slot end kept at 10.25, the lobe profile is now scaled by 0.983 to make it 53.0
    (`SLOT_TO_TIP`).
  - 41.5 is read as the width of one lobe, between the outer points of its two shoulders (the inside jaws of a
    caliper across the lobe). That is the only candidate near 41.5: the model had 42.8 there and the cap scan has
    42.1-42.2. The gap across a slot mouth between the two shoulders beside it is about 12.5 mm, and lobe to lobe
    across a slot is more than 60. Both measurements are about 1.5 % under the cap scan, which fits: the scan's scale
    comes from the pin hole spacing and is a little large. The shoulder bulges are placed to make it 41.5
    (`SHOULDER_W`).
- **Fit:** it was a press fit, so `FIT_CLEARANCE` is now 0.3 (was 0.15). With the measurements above, the badge is
  52.4 mm slot end to tip and 40.9 mm across a lobe.
- **Square holes:** the squares were now as far too far out as test 1 had them too far in. `HOLE_R` is now 18.8, the
  middle of 18.19 and 19.4. `HOLE_OFFSET` stays 6.25.

### What outline test 1 showed

![Old and new outline on the cap scan](img/cover-badge-outline-fix.png)

The first test (tongues 8.0, `MOUTH_R` 6, holes at 18.19 / 6.5) went into the cap and showed (the shoulders and
holes were changed again after test 2, above):

- **Lobe tips:** a good fit. Unchanged.
- **Slot mouth corners** (the round shoulders either side of each slot where it opens out): about 1 mm of recess floor
  showed outside the frame at all six. Cause: these corners were copied from the stock badge, which is loose there.
  On the stock badge the slot wall turns at 22.4 mm from the middle with an R 6.3 rounding. Fitting the cap scan
  (all three slots, both sides, averaged) gives a slot wall that runs straight to about 23.5-24 mm and an R 5-5.5
  rounding. That is 0.6-0.75 mm further out than the old outline from the scan alone, and about 1 mm from the test.
  `MOUTH_R` is now 5.0. With the 7.5 mm tongue, the wall now runs straight to 24.0 mm (was 22.4) and the corners
  reach 0.6-1.0 mm further out. So the "slot too short" was this too: the slot end (10.25 mm from the middle) agrees
  in both scans and is unchanged.
- **Slot width:** the 8.3 mm slot (8.0 + clearance) looked loose round the tongue. The cap scan gives about 8 mm at
  half depth, but the scan blurs the edges over about 1.3 mm. The stock badge's slot is only about 7 mm at its back
  face, and that badge does fit. `TONGUE_W` is now 7.5, which makes a 7.8 mm slot.
- **Square holes:** the real holes sit further out along the slot than the printed squares. From the photo they are
  about 1.2 mm further out and no further from the tongue. `HOLE_R` is now 19.4 (was 18.19). `HOLE_OFFSET` stays
  derived as (`TONGUE_W` + `HOLE_W`) / 2 = 6.25, so the holes touch the tongue. With the holes there, the centres of
  the two holes either side of a lobe are 27.4 mm apart. So the 25 mm measured earlier was not that centre distance,
  and it is no longer used. The cap scan doesn't show the holes. The stock badge's clips sit at about 18.2 mm, but
  they hook on one edge of the hole, so they don't show where its centre is.

## Printing

PETG is best: the legs bend about 0.3 mm going in, and PLA may crack. Use 0.2 mm layers and 3 white layers for the
inlay. In Bambu Studio or PrusaSlicer, open `cover_badge.3mf` (one object with two parts, already face down), or
import `cover_badge_body.stl` + `cover_badge_inlay.stl` (face down) or `out/badge_body.stl` + `out/badge_inlay.stl` (as fitted) together as one object, and give each part its filament. Use a smooth
or textured PEI plate for the face. Push it in until it clicks.

## Parameters to tweak

| Parameter | Default | What it does |
|---|---|---|
| `CAP_WALL_T` | 2.0 | Cap wall at the square holes. The barbs catch walls from 1.85 to 2.15 mm |
| `CLIP_CATCH` | 0.3 | How far each barb hooks. Lower it if pushing in is too hard, raise it if the badge is loose |
| `CLIP_SLIT` | 2.0 | A wider slit gives thinner legs that bend more easily |
| `FIT_CLEARANCE` | 0.2 | Gap round the outline, inside the traced floor edge. Raise it if the badge doesn't drop in |
| `SLOT_TO_TIP`, `RECESS_SCALE` | 53.265, None | The traced recess is scaled about the middle so its slot end to opposite tip is `SLOT_TO_TIP` (53.0 calipered, +0.5 % after outline test 5; scale 1.0264). Set `RECESS_SCALE` to a number to override |
| `RECESS_HALF` | traced | The recess outline: one folded half-sector as (x, y) points in mm, from the inner end of the slot at 30° to the lobe tip at 90°. Mirrored and repeated for the three lobes |
| `HOLE_OFFSET`, `HOLE_R` | 6.25, 18.8 | Square hole centres: across the slot and out from the middle. `HOLE_R` between outline tests 1 and 2 |
| `OUTLINE_TEST_W`, `OUTLINE_TEST_H`, `OUTLINE_TEST_BAR_W` | 2.5, 2.5, 2.0 | Frame width, height (of all of it) and bar width of the outline test |
| `BADGE_PROUD` | 0.0 | Raise it to make the badge thicker and stand above the cap |
| `GOAT_H`, `GOAT_Y`, `TEXT_H`, `TEXT_Y`, `BRAND_TEXT` | 24, 18, 6.5, -2, CAPRA | The art. The macro warns if it gets too close to the edge or a clip |

## Still to measure

- **`CAP_WALL_T`**: measure the thickness of the cap wall through a square hole with calipers. 2.0 mm is a guess,
  taken from where the stock badge's clips catch (±0.3 mm). It is the number that matters most for the clips.
- **Outline test 6** (the traced outline scaled by 1.0264, 0.5 % up on test 5): it should drop in without pressure with an even 0.2 mm gap all round, and
  the squares should sit centred in the holes. The clips have 0.5 mm play each way in the holes. Good checks with
  calipers: the outer edge of a hole to the outer edge of the other hole at the same slot should be about 17.5 mm.
  The two holes either side of a lobe should be about 26.3 mm centre to centre. If one region is off, scale or edit
  the points of `RECESS_HALF` there.
- **Across a lobe:** after scaling, the recess is 41.0 mm shoulder to shoulder, where 41.5 mm was measured. If
  test 6 shows a gap at the lobe flanks only, widen the points of `RECESS_HALF` there (or raise `SLOT_TO_TIP` a
  little if the gap is still all round).
- The scans don't show the cap's underside, including the 80 mm ring inside it. The clips reach 5 mm below the
  recess floor, and the stock badge's clips reach 6 mm.

## Rearing goat statue (2026-12-13)

Instead of printing a whole new top cover, the original cap gets a small statue, clipped into the same holes:

![Goat statue](img/goat_statue.png)

- **`statue_disc`**: a thin round disc, Ø90 x 2 mm (`STATUE_DISC_*`), that sits on the cap top and covers the whole
  flower recess (its lobe tips are 75 mm apart). Nothing is printed in the recess: the badge's six clips hang from the
  disc on 1 mm stems through the recess into the square holes. Two Ø2.3 holes take the goat's hoof pins.
- **`statue_goat`**: a 3D goat rearing on its hind legs, 40 mm tall (`STATUE_GOAT_H`), carved from outlines in
  `goat_3d_raw()`: the body is its side outline (`GOAT_BODY_SIDE`) trimmed by a front outline (`GOAT_BODY_FRONT`, width
  by height), and each leg, horn and the thin tail (middle only) is its own side outline, a few mm thick. Legs and horn roots
  reach the middle plane so they start on the bed in the print halves. The horns sweep out sideways
  (`GOAT_HORN_SPREAD`), the ears stick out flat to the sides like on the head logos (`GOAT_EAR_*`), and the eyes are
  small dimples (`STATUE_EYE`). The print script then
  remeshes it finely and smooths it (Taubin), so the edges come out naturally rounded. A Ø2 x 1.5 pin under each hind
  hoof (left sharp).
- **`statue_pedestal`**: a small round pedestal, Ø18 to Ø15 x 6 mm (`STATUE_PED_*`), in its own colour (black in the
  render). The goat's hoof pins go into its top; a Ø6 spigot underneath goes into a hole in the disc.
- **`statue_text`**: "GOAT" like on the printed top cover, a flush white 0.6 mm inlay in the disc in front of the goat
  (`STATUE_TEXT*`).

Print file: `goat_statue.3mf`, made by `tools/print-files/split_goat_statue.py` after the macro. The disc prints top
face down (clips up); the goat is cut down its middle into two halves that lie on their flat cut faces; only the sideways horn tips need a few small tree supports (on build plate only). Glue the halves together (CA glue), the hoof pins into the pedestal and the pedestal into the disc. Suggested colours: gold disc with white
text (sub-parts disc_GOLD / text_WHITE), black pedestal, white goat.

### Downloaded goat figure on the pedestal (2026-12-14)

The statue can also use a downloaded goat figure instead of the carved goat. With `STATUE_FIGURE = True` the
pedestal moves to `STATUE_FIGURE_PED_XY` (the figure's hind hooves are at its back end; keep it, a disc with that
hole is already printed), is Ø27 to Ø24 (`STATUE_FIGURE_PED_D`) and is made without pin holes. The figure is scaled
1.5x (`STATUE_FIGURE_SCALE`, 81 mm tall, horns 90 mm above the cap). Then run:

    python3 tools/print-files/goat_statue_figure.py FIGURE.stl OUT [figure_scale 1.5]

It keeps the figure's largest shell, turns it to leap sideways along +x, stands its two lowest hooves on the
pedestal top and adds a Ø3 pin under each hoof (2 mm up into the hoof, 4 mm down). The pedestal gets matching
Ø3.3 holes, 4.3 deep, for glue. It writes `goat_statue_assembled.stl` (preview as it sits on the cap) and
`goat_statue_figure.3mf` with three objects: `statue_disc` (disc_GOLD + text_WHITE, top face down),
`statue_pedestal_BLACK` (top face down) and `goat_WHITE` (upright on its pins, tree supports on build plate only).

The downloaded mesh is not in this repo: it is under its author's licence, which does not allow sharing it or
remixes of it. Keep the file and the output for personal use.
