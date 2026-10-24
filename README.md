# Beer tower base – "Trefoil Pedestal"

Rotating, LED-lit, battery-powered base that raises a 3.5 L beer tower 175 mm.
The glass stands on a plate bolted into the lobe gap under the tap. The spout ends up 188 mm above the table,
25 mm over the rim of a 155 mm glass, and 14 mm over it when the glass is tilted 45° for the first pour.
The raise is worked out from `GLASS_H`, `GLASS_PLATE_T`, `SPOUT_CLEARANCE` and `SPOUT_HEIGHT`, so measure the
spout height on the real tower and re-run.

Generate: `freecadcmd beer_tower_base.FCMacro`, or run it from FreeCAD's Macro menu. All dimensions are
parameters at the top of the macro. Output goes to `out/`.

## Parts (P2S, PETG)

| File(s) | Colour | Orientation | Notes |
|---|---|---|---|
| `fit_test_ring` | any | as is | **Print first.** Checks collar fit and measures `TAP_FROM_NOTCH_DEG` |
| `foot_body` + `foot_inlay` (goat heads) | green + white | as is | Ballast pockets bridge ~35 mm; enable thick bridges |
| `glass_plate` | green | as is | The glass stands on it. Its tongue bolts into the recess under the foot |
| `column_body` | green | **upside down** (top plate on bed) | No supports needed |
| `halo_ring` | clear / translucent white | as is | |
| `cup_body` + `cup_window` + `cup_inlay` (goat + CAPRA, accent ring, tap marker) | green, clear, white | as is (floor on bed) | Clear window fuses into floor, so it's watertight |

To import a multi-colour part in Bambu Studio: select all of its STLs, choose "Load as single object with multiple
parts" → assign filaments.

## Buy list

- Round aluminium turntable bearing, ~Ø100 mm OD, ~Ø50 mm bore, ~8 mm thick. Measure it and update the `BEARING_*`
  parameters, including the screw-hole PCDs.
- 8× M3 heat-set inserts (Ø4 hole), 8× M3×10 screws and 8× M3 washers (spacers so each ring touches only its own part)
- 3× M5 heat-set inserts (Ø6.4), 3× M5×25 socket head (column to foot)
- 2× M5 heat-set inserts (Ø6.4), 2× M5×12 button head (glass plate to foot)
- 6× 6×3 mm neodymium magnets
- WS2812B strip 60/m, ~0.4 m (≈22 LEDs around the bearing, under the halo)
- WS2812 12-LED ring, Ø50 mm (uplight through the cup window into the beer)
- ESP32-C3 Super Mini running WLED
- IP5306 USB-C charge/boost module (5 V 2.1 A)
- 2× protected 18650 cells (parallel) + holders
- Mini toggle switch (Ø6 mm mount), 330 Ω resistor, 1000 µF capacitor, wire
- Ballast: lead shot (~230 cm³ of pockets → ~1.5 kg; steel shot gives only ~1 kg)
- 2 mm cork or rubber sheet cut to the foot + plate outline. It seals the ballast pockets and stops sliding.

## Assembly

1. Heat-set the inserts: 3× M5 in column bosses, 2× M5 in the plate recess under the foot, 4× M3 in column top,
   4× M3 in cup underside.
2. Magnets: glue 3 into the cup underside and 3 into the halo top, **with opposite poles facing each other**.
   This gives 3 detents with the tap over a lobe gap.
3. Wiring: IP5306 → switch → 5 V rail. Wire ESP32 GPIO → 330 Ω → LED ring DIN → ring DOUT → strip DIN.
   Run the strip through the wire hole and stick it flat on the column top, between the bearing and the halo.
   Hot-glue the USB-C module behind the slot. Zip-tie the electronics to the post.
4. Bolt the column to the foot with M5 from below, and the glass plate into its recess with the button heads.
   Fill the ballast pockets, then glue on the cork sheet so it covers foot and plate.
5. Glue the halo into its groove. With the cup upside down on the bench, screw the bearing outer ring to it
   (heads on the bearing side, a washer between ring and cup on each screw).
   Set cup and bearing on the column and drive the inner-ring screws from above through the access hole in the
   cup floor, turning the cup a quarter turn for each (again a washer between ring and column).
   The screw heads run in relief grooves in the cup floor and the column top, so the rings turn freely.
6. In WLED, cap the current at 1.2 A (34 LEDs).

## Open items

- Measure the bearing and set its parameters.
- Set `TAP_FROM_NOTCH_DEG` using the fit test ring, so that the cup marker shows the tap direction.
- Measure `SPOUT_HEIGHT` (spout tip above the collar bottom, estimated 13 mm). It sets the raise.
- Check `SPOUT_RADIUS` (default 118 mm). It only moves the ghost glass used for the clearance check.
- The plate is only under the gap the tap parks over (`GLASS_PLATE_GAPS = [0]`). Set it to `[0, 1, 2]` for a plate
  in every gap if the tap will be used in all three detents.
