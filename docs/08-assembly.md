# 8. Buy list and assembly

For the base (layers 1 to 5 and the electronics). The top cover is a single push-fit print, see
[top cover](06-top-cover.md).

## Buy list

Suggested AliExpress listings for each part: [AliExpress parts](aliexpress-parts.md).

- Round aluminium turntable bearing, ~Ø100 mm OD, ~Ø50 mm bore, ~8 mm thick. Measure it and update the `BEARING_*`
  parameters, including the screw-hole PCDs.
- 8× M3 heat-set inserts (Ø4 hole), 8× M3×10 screws and 8× M3 washers (spacers so each ring touches only its own part)
- 9× M5 heat-set inserts (Ø6.4) and 9× M5×12 button head: 3 for column to foot, 6 for the glass plates to foot

That's two screw sizes in total, M3×10 socket head and M5×12 button head.
- 6× 6×3 mm neodymium magnets
- WS2812 12-LED ring, Ø50 mm (uplight through the cup window into the beer)
- ESP32-C3 Super Mini running WLED
- IP5306 USB-C charge/boost module (5 V 2.1 A)
- 2× protected 18650 cells (parallel) + holders
- Mini toggle switch (Ø6 mm mount), 330 Ω resistor, 1000 µF capacitor, wire
- Tap sensor: SS49E linear hall sensor (TO-92S), 12.5 mm 6-wire capsule slip ring, ~10 cm VHB tape. One spare
  6×3 magnet goes on the lever. See [tap sensor](09-tap-sensor.md).
- Ballast: lead shot (~230 cm³ of pockets → ~1.5 kg; steel shot gives only ~1 kg)
- 2 mm cork or rubber sheet cut to the foot + plates outline. It seals the ballast pockets and stops sliding.

## Assembly

1. Heat-set the inserts: 3× M5 in column bosses, 6× M5 in the plate recesses under the foot, 4× M3 in column top,
   4× M3 in cup underside.
2. Magnets: glue 3 into the cup underside and 3 into the halo top, **with opposite poles facing each other**.
   This gives 3 detents with the tap over a lobe gap.
3. Wiring: IP5306 → switch → 5 V rail. Wire ESP32 GPIO → 330 Ω → LED ring DIN.
   Hot-glue the USB-C module behind the slot. Zip-tie the electronics to the post.
4. Bolt the column to the foot with M5 from below, and the three glass plates into their recesses with the button heads.
   Fill the ballast pockets, then glue on the cork sheet so it covers foot and plates.
5. Glue the halo into its groove. Glue the slip ring into the pocket under the cup window and its key onto the rotor
   (see [tap sensor](09-tap-sensor.md#assembly)). With the cup upside down on the bench, screw the bearing outer ring to it
   (heads on the bearing side, a washer between ring and cup on each screw).
   Feed the slip ring's rotor leads down into the post, set cup and bearing on the column (key tabs in the socket
   slots), and drive the inner-ring screws from above through the access hole in the
   cup floor, turning the cup a quarter turn for each (again a washer between ring and column).
   The screw heads run in relief grooves in the cup floor and the column top, so the rings turn freely.
6. In WLED, set 12 LEDs and cap the current at 0.7 A.
7. Fit the tap sensor: magnet on the lever, arm on the tower, then calibrate. See [tap sensor](09-tap-sensor.md).

## Open items

- Measure the bearing and set its parameters.
- Set `TAP_FROM_NOTCH_DEG` using the fit test ring, so that the cup marker shows the tap direction.
- Measure `SPOUT_HEIGHT` (spout tip above the collar bottom, estimated 13 mm). It sets the raise.
- Check `SPOUT_RADIUS` (default 118 mm). It only moves the ghost glass used for the clearance check.
- Measure the tap lever (`LEVER_PIVOT_R`, `LEVER_LEAN`, `LEVER_T`, `TAP_SHANK_Z`) before printing the sensor arm,
  and the slip ring (`SLIP_*`) before printing the cup.
