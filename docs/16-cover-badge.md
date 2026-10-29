# 16. Cap badge

A green badge with the goat and "CAPRA" in white that clips into the three-lobed recess on top of the tower's
**original** round green cap, instead of the stock white badge. It fills the recess flush with the cap top, so the
cap looks plain green with a white logo. It covers the three round pin holes and the mark in the middle. Made by
`beer_tower_badge.FCMacro` (`freecadcmd beer_tower_badge.FCMacro`, output in `out/`).

**Print first:** `badge_outline_test` (`badge_outline_test.3mf` / `.stl` with the print files, or `out/badge_outline_test.stl`), a thin 0.8 mm frame of the
outline to check the shape before printing the real badge. See [Outline test](#outline-test).

**Prints:** `badge_body` (green) + `badge_inlay` (white), **face down** with the logo on the bed. No supports. The
clips point up.

![Cap badge](img/cover-badge.png)

## Shape

- The lobes are taken from the photo scans in `photo_scans/` (the stock badge, scaled so its pins are 60 mm apart).
  The lobes are scaled so the recess measures 53.0 mm from the inner end of a slot to the opposite lobe tip
  (`SLOT_TO_TIP`), and the badge is 0.3 mm smaller than the recess all round (`FIT_CLEARANCE`). The slots are cut for
  7.5 mm cap tongues (`TONGUE_W`). Either side of each slot mouth is a round shoulder bulge (R 6.5, `SHOULDER_R`)
  that makes the recess 41.5 mm across each lobe (`SHOULDER_W`). All of this was corrected after the outline tests (see
  [What outline test 1 showed](#what-outline-test-1-showed) and [What outline test 2 showed](#what-outline-test-2-showed)).
- The plate is 1 mm thick, the depth of the recess, so the top sits flush with the cap (`BADGE_PROUD` = 0). The goat
  (24 mm) is in one lobe with its horns toward the tip. CAPRA (6.5 mm) runs straight across the middle, above the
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

`badge_outline_test` is a 2 mm wide, 0.8 mm tall frame along the badge outline, with the same slots and the same
`FIT_CLEARANCE`, three thin bars to a small ring in the middle, and a 4 mm square outline (0.8 mm wall) at each of
the six assumed clip-hole centres. No clips, no art: it prints in a few minutes. Drop it into the recess:

- It should drop in with a small even gap all round and lie flat. If it binds, raise `FIT_CLEARANCE`; if it rattles,
  lower it.
- Each square should sit inside a square hole of the cap, with about 0.5 mm of hole showing all round. If they are
  off, measure where the holes really are and set `HOLE_OFFSET` (across the slot) and `HOLE_R` (along it).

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
| `FIT_CLEARANCE` | 0.3 | Gap round the outline. Raise it if the badge doesn't drop in (0.15 had to be pressed in) |
| `SLOT_TO_TIP` | 53.0 | Recess, from the inner end of a slot to the opposite lobe tip. The lobe profile is scaled to it |
| `TONGUE_W`, `TONGUE_END_R` | 7.5, 10.25 | Slot width (the cap tongue) and where the slot ends, from the outline tests and the scans |
| `SHOULDER_W` | 41.5 | Recess, across a lobe between its two shoulders. The shoulder bulges are placed to make it |
| `SHOULDER_R`, `SHOULDER_BLEND` | 6.5, 3.0 | Radius of the round shoulder bulges beside the slot mouths, and the hollow rounding into the lobe edge. Larger `SHOULDER_R` is rounder and runs the straight slot wall less far out |
| `HOLE_OFFSET`, `HOLE_R` | 6.25, 18.8 | Square hole centres: across the slot and out from the middle. `HOLE_OFFSET` = (`TONGUE_W` + `HOLE_W`) / 2 (holes touch the tongue); `HOLE_R` between outline tests 1 and 2 |
| `OUTLINE_TEST_W`, `OUTLINE_TEST_H` | 2.0, 0.8 | Frame width and height of the outline test |
| `BADGE_PROUD` | 0.0 | Raise it to make the badge thicker and stand above the cap |
| `GOAT_H`, `GOAT_Y`, `TEXT_H`, `TEXT_Y`, `BRAND_TEXT` | 24, 20.5, 6.5, -2, CAPRA | The art. The macro warns if it gets too close to the edge or a clip |

## Still to measure

- **`CAP_WALL_T`**: measure the thickness of the cap wall through a square hole with calipers. 2.0 mm is a guess,
  taken from where the stock badge's clips catch (±0.3 mm). It is the number that matters most for the clips.
- **Outline test 3:** it should now drop in without pressure, with an even gap round the shoulders, and the squares
  should sit centred in the holes. The clips have 0.5 mm play each way in the holes. Good checks with calipers: the
  outer edge of a hole to the outer edge of the other hole at the same slot should be about 17.5 mm. The two holes
  either side of a lobe should be about 26.3 mm centre to centre.
- **Lobe tips:** the recess is now 74.0 mm lobe tip to lobe tip (badge 73.5), from the 53 mm measurement. The stock
  badge was measured at 75 mm tip to tip, and it fits the recess, so one of the two is off by about 0.5 mm. If the
  new badge shows a gap at the lobe tips, measure tip to tip on the recess and raise `SLOT_TO_TIP` to match.
- The scans don't show the cap's underside, including the 80 mm ring inside it. The clips reach 5 mm below the
  recess floor, and the stock badge's clips reach 6 mm.
