# 16. Cap badge

A green badge with the goat and "CAPRA" in white that clips into the three-lobed recess on top of the tower's
**original** round green cap, instead of the stock white badge. It fills the recess flush with the cap top, so the
cap looks plain green with a white logo. It covers the three round pin holes and the mark in the middle. Made by
`beer_tower_badge.FCMacro` (`freecadcmd beer_tower_badge.FCMacro`, output in `out/`).

**Prints:** `badge_body` (green) + `badge_inlay` (white), **face down** with the logo on the bed. No supports. The
clips point up.

![Cap badge](img/cover-badge.png)

## Shape

- The outline is taken from the photo scans in `photo_scans/` (the stock badge, scaled so its pins are 60 mm apart).
  It is 75 mm lobe tip to lobe tip, as measured, and 0.15 mm smaller than the recess all round (`FIT_CLEARANCE`). The
  slots are cut for the 7.5 mm cap tongues (`TONGUE_W`). On the scanned cap the outline matches the recess edge to
  about 0.3 mm.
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
| `FIT_CLEARANCE` | 0.15 | Gap round the outline. Raise it if the badge doesn't drop in |
| `TONGUE_W`, `HOLE_OFFSET`, `HOLE_R` | 7.5, 6.25, 18.1 | Slot width and the position of the square holes |
| `BADGE_PROUD` | 0.0 | Raise it to make the badge thicker and stand above the cap |
| `GOAT_H`, `GOAT_Y`, `TEXT_H`, `TEXT_Y`, `BRAND_TEXT` | 24, 20.5, 6.5, -2, CAPRA | The art. The macro warns if it gets too close to the edge or a clip |

## Still to measure

- **`CAP_WALL_T`**: measure the thickness of the cap wall through a square hole with calipers. 2.0 mm is a guess,
  taken from where the stock badge's clips catch (±0.3 mm). It is the number that matters most for the clips.
- **Square hole positions**: the 25 mm between holes and the 7.5 mm slots put the hole centres 6.25 mm either side
  of each slot's centre line and 18.1 mm out from the middle. The scan can't show the holes. The clips have
  0.5 mm play each way.
- The scans don't show the cap's underside, including the 80 mm ring inside it. The clips reach 5 mm below the
  recess floor, and the stock badge's clips reach 6 mm.
