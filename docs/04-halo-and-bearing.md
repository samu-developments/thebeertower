# 4. Halo ring and bearing

The rotating joint between the column and the cup. Made by `beer_tower_base.FCMacro`.

**Prints:** `halo_ring` in translucent white (natural) PETG, as is, with 100% infill so no infill pattern shows when
it's lit.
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
  quarter turn for each screw. The tower collar hides the hole afterwards.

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

![Halo light: strip in the slot, LEDs facing in](img/assembly/haloleds.png)

- **Strip:** 26 LEDs of 5 mm wide WS2812B strip (60/m, 2020 LEDs), standing on its edge like a band in a slot
  inside the halo, LEDs facing **in**, toward the bearing. A flat strip can't bend sideways into a circle, but on
  its edge it bends the easy way, like wrapping a bottle.
- **Slot:** open at the halo underside, 69.2-71.4 mm from the axis and 5.5 mm tall (`HALO_LED_*`). It runs 1 mm
  outside the glass position switch pockets (out to 68.2 mm) and below the detent magnets, which only take the top
  3 mm.
  The strip's back lies against the slot's outer wall, with about 1.85 mm of plastic outside it.
- **No bright spots:** the LEDs don't shine straight out. Their light goes into the halo body, scatters through about
  6 mm of translucent plastic and comes out all round, so the ring glows evenly instead of showing 26 dots. It's
  dimmer than direct light, and the magnets and switch pockets may leave faint shadows in a few places. The strip
  goes in from below before the halo is glued down.
- **Why not the 45-LED ring:** the older plan had a flat Ø120 × Ø102 ring lying on the column top inside the halo.
  That only fits beside a Ø100 bearing. The ~Ø120 bearing on the buy list fills that space, while the slot in the
  halo works with either.
- **Wires:** the strip's ends meet at 90°, where a groove in the column top runs in to the Ø5 wire hole
  (`LED_WIRE_*`). Four wires go down: 5 V, GND, data in, and data out, which goes back up through the slip ring to
  the cup LEDs. The halo doesn't turn, so it needs no slip ring circuit of its own.
- **Data:** first in the chain on GPIO4 (LEDs 0-25), ahead of the uplight ring and the logos. See
  [electronics](07-electronics.md#halo-light).
