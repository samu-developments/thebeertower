# 4. Halo ring and bearing

The rotating joint between the column and the cup. Made by `beer_tower_base.FCMacro`.

**Prints:** `halo_ring` in clear or translucent white, as is.
**Buy:** a round aluminium turntable bearing, about Ø100 mm OD, Ø50 mm bore and 8 mm thick.
The `BEARING_*` and `*_HOLE_PCD` values are placeholders until the real bearing is measured.

## Bearing

- The inner ring is screwed to the column top and the outer ring to the cup underside, with 4× M3 each into heat-set
  inserts. A washer on each screw sits between the ring and the part, so each ring only touches its own part.
- The heads of the screws face the other part and turn past it, so the cup floor and the column top each have a
  relief groove for them.
- **Order:** screw the outer ring to the cup first, with the cup upside down on the bench. Then set them on the
  column and drive the inner-ring screws from above through the access hole in the cup floor, turning the cup a
  quarter turn for each screw. The tower collar hides the hole afterwards.

## Halo ring

- A clear ring around the bearing that hides the gap between column and cup. It's unlit; there's no LED strip behind it.
  It is glued into a groove in the column top and stops 0.6 mm below the cup (`HALO_CLEARANCE`).
- **Detents:** 3 magnets in the halo and 3 in the cup underside, opposite poles facing. The cup clicks into place
  with the tap over each of the three glass plates (`DETENTS`, `MAGNET_*`).
- **Glass position:** three pockets in the halo underside hold A3144 hall switches, and a fourth cup magnet passes
  over them, so the ESP32 knows which glass the tap is over. Their leads go through a groove and hole in the column
  top into the column. See [pour stats](14-pour-stats.md).
