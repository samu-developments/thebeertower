# 4. Halo ring and bearing

The rotating joint between the column and the cup. Made by `beer_tower_base.FCMacro`.

**Prints:** `halo_ring` in translucent white (natural) PETG, as is. 100% infill keeps the infill pattern from showing
when it's lit. Print the `bearing_test_column` + `bearing_test_cup` [test pair](#bearing-test-print) first.
**Buy:** 0.5 m of 5 mm wide WS2812B strip for the halo light (see [Halo light](#halo-light)).
**Bearing:** the bought 4" round aluminium turntable bearing, measured 2026-11-13: Ø119.5 outside, Ø70 bore, 8.5 mm
tall, 4 holes per ring with their centres about 6 mm in from the ring's edge (`BEARING_*`, `INNER_HOLE_PCD` 82,
`OUTER_HOLE_PCD` 107.5). It clears the halo (Ø126) by about 3.25 mm all round.
**Buy:** 8× M3×14 countersunk (flat head, DIN 7991) screws for it. The rings are about 8.5-9 mm thick at the holes (2 mm countersink + about 7 mm, measured 2026-11-13), so with 1 mm of
washers an M3×14 reaches about 4-4.5 mm into the insert hole (5.5 deep). Below each insert hole there is a Ø3.2
tip hole (`INSERT_TIP_D`, 2026-11-26): on the test plates the tips hit the plastic the insert pushes down when it is melted in
and bulged the bottom out. In the column the tip hole runs through the rest of the 9 mm top plate into the hollow column; in
the cup it stops 1 mm under the tower collar (`INSERT_TIP_SKIN`), so the screws get 6.5 mm of room past the washer. The test
plates in `print/` were not re-exported with it: drill them out with a 3 mm bit if needed.

## Bearing

- The inner ring is screwed to the column top and the outer ring to the cup underside, with 4× M3 each into heat-set
  inserts. A washer on each screw sits between the ring and the part, so each ring only touches its own part.
- Each ring is countersunk on the face that points away from its own part: the inner ring on top, the outer ring
  underneath. With countersunk M3 screws the heads end flush, so nothing turns past the other part and neither part
  needs a groove for the heads (`SCREW_HEAD_PROUD` 0). Socket heads would stand out about 3 mm. Setting
  `SCREW_HEAD_PROUD` to 3 brings the grooves back, but then the groove in the column top runs over the switch and
  LED lead holes, and the macro stops with an error.
- The hole positions are a ruler reading off a machined part (the user notes each hole is a little different), so
  print the [test plates](#bearing-test-print) first. If a screw won't line up, change `INNER_HOLE_PCD` or
  `OUTER_HOLE_PCD`.
- **Order:** screw the outer ring to the cup first, with the cup upside down on the bench. Then set them on the
  column and drive the inner-ring screws from above through the access hole in the cup floor, turning the cup a
  quarter turn for each screw. The hole is just outside the LED ring, under the tower collar.

## Bearing test print

![Bearing test plates](img/bearing_test.png)

Two thin plates (Ø97 and Ø121 mm, ~12 and ~22 cm³), cut straight out of the real column top and cup floor around the bearing, so
you can screw the bearing in and turn it before printing the column and the cup (`make_bearing_test()`). They are
made for the measured bearing above.

- `bearing_test_column`: the column top. Inner-ring inserts and the light hole. It stops just inside the outer
  ring's countersinks (`BEARING_CSK_D`), so the outer-ring screws can still be driven from below with the inner ring
  already screwed down. The real column top is wider, which is why the cup gets its ring first in the assembly.
- `bearing_test_cup`: the cup floor. Outer-ring inserts, the screw access hole and the floor of the uplight pocket
  (the LED ring can lie on it, though the pocket wall is cut away).
- Each plate is 3 mm thick (`BEARING_TEST_WEB`), with a boss round each insert at the full insert depth, and a rib
  over the logo wire groove. Print both with the flat bearing face on the bed, as exported. No supports. Same
  filament and settings as the real parts.
- **Check:** inserts go in straight, all four holes of each ring line up with the inserts, the countersunk M3×14s
  with the washers under the rings don't bottom out in the 5.5 mm insert holes, the heads sit flush or below the
  ring faces, the inner-ring screws can be driven through the access hole in the same order as in the
  [assembly](08-assembly.md), and the cup plate turns freely without rocking.
- **If a hole is off:** the plates follow `BEARING_OD`, `BEARING_ID`, `BEARING_H`, `INNER_HOLE_PCD`/`_N`,
  `OUTER_HOLE_PCD`/`_N`/`OUTER_HOLE_ANGLE` and `INSERT_M3_*`. Measure the hole circle across two opposite holes
  (centre to centre), set it, re-run the macro and print again.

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
- **Wire notch:** where the strip's ends meet (90°), a notch in the halo underside, 5.2 mm wide and 5.0 mm tall
  (`HALO_LED_NOTCH_*`), runs from the slot in to the inner wall. The whole wire path is sized for 4 real 22 AWG
  silicone wires (about 2 mm each, `HALO_WIRE_OD`) two by two with 0.6 mm print clearance: the notch, the column-top
  groove (4.8 wide, 4.6 deep) and the Ø6 hole down. It was 3.6 × 1.5 with a 3.6 × 3.5 groove and a Ø5 hole, which
  only fit 2 wires (changed 2026-12-03). A column printed before this has the old groove and Ø5 hole: 4 wires of
  1.6 mm squeeze through them, thicker ones need the groove filed or the hole drilled to 6 mm.
- **Light spots:** that thin skin shows each LED as a soft bright spot rather than a perfectly even ring.
  Translucent white spreads them more than clear. Moving the strip further in for more diffusion would mean
  reworking the switch pockets, so it stays here.
- **Why not the 45-LED ring:** the older plan had a flat Ø120 × Ø102 ring lying on the column top inside the halo.
  That only fits beside a Ø100 bearing. The ~Ø120 bearing on the buy list fills that space, while the slot in the
  halo works with either.
- **Wires:** the strip's ends meet at 90°, where a groove in the column top runs in to the Ø6 wire hole
  (`LED_WIRE_*`). Four wires go down: 5 V, GND, data in, and data out, which goes back up through the slip ring to
  the cup LEDs. The halo doesn't turn, so it needs no slip ring circuit of its own.
- **Data:** first in the chain on GPIO4 (LEDs 0-25), ahead of the uplight ring and the logos. See
  [electronics](07-electronics.md#halo-light).
