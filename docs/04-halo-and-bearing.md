# 4. Halo ring and bearing

The rotating joint between the column and the cup. Made by `beer_tower_base.FCMacro`.

**Prints:** `halo_ring` in translucent white (natural) PETG, as is. 100% infill keeps the infill pattern from showing
when it's lit. Print the `bearing_test_column` + `bearing_test_cup` [test pair](#bearing-test-print) first.
**Buy:** 0.5 m of 5 mm wide WS2812B strip for the halo light (see [Halo light](#halo-light)).
**Buy:** a round aluminium turntable bearing, about Ø100 mm OD, Ø50 mm bore and 8 mm thick.
The `BEARING_*` and `*_HOLE_PCD` values are placeholders until the real bearing is measured.

## Bearing

- The inner ring is screwed to the column top and the outer ring to the cup underside, with 4× M3 each into heat-set
  inserts. A washer on each screw sits between the ring and the part, so each ring only touches its own part.
- The heads of the screws face the other part and turn past it, so the cup floor and the column top each have a
  relief groove for them.
- **Order:** screw the outer ring to the cup first, with the cup upside down on the bench. Then set them on the
  column and drive the inner-ring screws from above through the access hole in the cup floor, turning the cup a
  quarter turn for each screw. The LED ring lies over the hole afterwards, and the tower collar over that.

## Bearing test print

![Bearing test plates](img/bearing_test.png)

Two thin plates, ~21 cm³ each (Ø101 mm), cut straight out of the real column top and cup floor around the bearing, so
you can screw the bearing in and turn it before printing the column and the cup (`make_bearing_test()`).

- `bearing_test_column`: the column top. Inner-ring inserts, the relief groove for the outer-ring screw heads and the
  light hole.
- `bearing_test_cup`: the cup floor. Outer-ring inserts, the relief groove for the inner-ring screw heads, the screw
  access hole and the floor of the uplight pocket (the LED ring can lie on it, though the pocket wall is cut away).
- Each plate is only as thick as its head groove needs (`SCREW_HEAD_H` + 1.2 mm, `BEARING_TEST_FLOOR`), with a boss
  round each insert at the full insert depth, and a rib over the logo wire groove. Print both with the flat bearing
  face on the bed, as exported. No supports. Same filament and settings as the real parts.
- **Check:** inserts go in straight, the bearing's holes line up with them, M3×10 with one washer each don't bottom
  out in the 5.5 mm insert holes, the screw heads turn past the other plate without rubbing, the inner-ring screws can
  be driven through the access hole in the same order as in the [assembly](08-assembly.md), and the cup plate turns
  freely without rocking.
- **Bearing size:** the plates follow `BEARING_OD`, `BEARING_ID`, `BEARING_H`, `INNER_HOLE_PCD`/`_N`,
  `OUTER_HOLE_PCD`/`_N`/`OUTER_HOLE_ANGLE` and `INSERT_M3_*`. The files are made for the current placeholder values
  (Ø100 × Ø50 × 8, 4 holes per ring on Ø62 and Ø88). Measure the bearing you buy, set those values, re-run the macro
  and print the test again: the ~Ø120 mm listing on the buy list has 3 holes per ring, which won't line up with these
  plates.

## Halo ring

- A clear ring around the bearing that hides the gap between column and cup, lit from inside by an LED strip
  (see [Halo light](#halo-light)).
  It is glued into a groove in the column top and stops 0.6 mm below the cup (`HALO_CLEARANCE`).
- **Detents:** 3 magnets in the halo and 3 in the cup underside, opposite poles facing. The cup clicks into place
  with the tap over each of the three glass plates (`DETENTS`, `MAGNET_*`).
- **Glass position:** three pockets in the halo underside hold A3144 hall switches, and a fourth cup magnet passes
  over them, so the ESP32 knows which glass the tap is over. Their leads go through a groove and hole in the column
  top into the column. See [pour stats](14-pour-stats.md).

## Halo light

![Halo light: strip in the slot, LEDs facing out](img/assembly/haloleds.png)

- **Strip:** 26 LEDs of 5 mm wide WS2812B strip (60/m, 2020 LEDs), standing on its edge like a band in a slot
  inside the halo, LEDs facing **out**. A flat strip can't bend sideways into a circle, but on
  its edge it bends the easy way, like wrapping a bottle.
- **Slot:** open at the halo underside, 69.8-72 mm from the axis and 5.5 mm tall (`HALO_LED_*`). It runs outside
  the glass position switch pockets (out to 68.2 mm) and below the detent magnets, which only take the top 3 mm.
  The strip springs outward, so the LEDs rest against the outer wall, with 1.25 mm of plastic between them and the
  outside. The strip goes in from below before the halo is glued down.
- **Light spots:** that thin skin shows each LED as a soft bright spot rather than a perfectly even ring.
  Translucent white spreads them more than clear. Moving the strip further in for more diffusion would mean
  reworking the switch pockets, so it stays here.
- **Why not the 45-LED ring:** the older plan had a flat Ø120 × Ø102 ring lying on the column top inside the halo.
  That only fits beside a Ø100 bearing. The ~Ø120 bearing on the buy list fills that space, while the slot in the
  halo works with either.
- **Wires:** the strip's ends meet at 90°, where a groove in the column top runs in to the Ø5 wire hole
  (`LED_WIRE_*`). Four wires go down: 5 V, GND, data in, and data out, which goes back up through the slip ring to
  the cup LEDs. The halo doesn't turn, so it needs no slip ring circuit of its own.
- **Data:** first in the chain on GPIO4 (LEDs 0-25), ahead of the uplight ring and the logos. See
  [electronics](07-electronics.md#halo-light).
