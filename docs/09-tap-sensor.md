# 9. Tap sensor

Makes the light react to pouring: when the tap opens, WLED switches to a "pour" effect, and the further the tap is
open, the brighter, faster and stronger that effect gets. When the tap closes, the light goes back to what it was
doing. Made by `beer_tower_base.FCMacro` (printed parts) and the `tap_pour` WLED usermod in
[`firmware/usermods/tap_pour`](../firmware/usermods/tap_pour).

**Prints:** `tap_sensor_arm` (green, upright as exported, no supports) and `slip_ring_key` (any colour, tiny).
**Buy:** an SS49E linear hall sensor, a 12.5 mm 6-wire capsule slip ring and a strip of VHB tape. The magnet is a
spare 6×3 mm detent magnet. See [AliExpress parts](aliexpress-parts.md#tap-sensor).

## How it works

- A 6×3 mm magnet is glued to the back of the tap lever (the side facing the tower), 23 mm above the pivot
  (`SENSOR_Z`).
- `tap_sensor_arm` is taped to the tower body just above the tap. Its arm reaches out to 2 mm behind the magnet
  (`SENSOR_GAP`) and holds an SS49E **linear** hall sensor. Pulling the lever swings the magnet away, and the
  sensor's output voltage falls smoothly with the distance.
- The lever stands upright when closed and tips 90° out to open. The field from a small magnet is nearly gone
  20 mm away, so the reading only changes over roughly the first 25-30° of the swing. That is why the magnet sits as
  low on the lever as the housing allows (23 mm): at 30 mm up it would be out of range after about 20°. Calibrate "full"
  at about a third open, 30° (see
  [ESP32 setup](10-esp32-setup.md)); anything beyond reads as fully open. A reed or on/off hall switch would only say open or
  closed, so it can't tell a trickle from a full pour.
- The ESP32 reads the sensor on an ADC pin. The `tap_pour` usermod turns the reading into 0-100 % open.
- The tower turns on the bearing, but the ESP32 sits in the column, so the three wires cross the joint through a
  small **slip ring** on the axis. The cup can still turn all the way round.

Why not an angle sensor (AS5600) on the lever pivot: it needs its magnet on the pivot axis, and the pivot is inside
the tap, so it can't be fitted without taking the tap apart.

## Printed parts and cuts

| Where | What | Parameters |
|---|---|---|
| `tap_sensor_arm` | A 40 × 30 mm pad curved to the Ø139 clear tube (the tap comes out through a window in the green shell, so the pad sits in that window), with an arm out to 86.5 mm from the tower axis. The pad's bottom edge is notched round the shank seal. The sensor drops into a pocket at the tip, flat (marked) face toward the lever, legs down into a 3.5 mm wire channel under the arm. | `SENSOR_*`, `ARM_*`, `PAD_*`, `HALL_*`, `SEAL_*` |
| Cup | A 3.5 × 2.5 mm channel down the socket wall and across the floor to the Ø6 hole in the middle of the floor, in the uplight pocket. It sits next to the tap (the macro prints the angle, −22° with `TAP_FROM_NOTCH_DEG` 45), clear of the key ribs and the bearing inserts. The tower collar covers it. | `SENSOR_WIRE_*`, `SLIP_WIRE_HOLE_D` |
| Cup floor, underside | A Ø24.4 × 1.5 mm pocket for the slip ring flange. The ring hangs down through the bearing and the hole in the column top. | `SLIP_FLANGE_*` |
| LED post | A slotted socket on the cap. The key on the slip ring's rotor drops into its slots, so the rotor stays still while the housing turns with the cup. | `SLIP_SOCKET_*`, `SLIP_TAB_W` |
| `slip_ring_key` | A sleeve glued on the rotor stub, with two tabs. | `SLIP_ROTOR_*`, `SLIP_KEY_WALL` |

The arm's reach comes from the tap: `LEVER_PIVOT_R` (tower axis to lever pivot, 99.5), `LEVER_LEAN` (0, the closed
lever is upright), `LEVER_T` (16, the thickness of its flat cam foot) and `TAP_SHANK_Z` (76), all measured on
2026-10-26. The foot of the lever is a cam that lifts the gate, pinned 5 mm up, so the lever tips about its foot
rather than a fixed pin; check the 2 mm gap on the real tap before taping the arm down. The tap comes out through
the front window of the green shell (3D scan), so the pad is curved to the clear tube (`TUBE_D` 139) and tapes onto
it inside that window, 3.75 mm deeper than the shell. The ghost tap in the model shows the magnet, so you can check
the gap. The round housing the lever foot sits in reaches 17 mm above the shank (93 from the table, measured
2026-10-29; `TAP_HOUSING_H`) and sticks out behind the lever, so the magnet and arm sit just above it at 23 mm
(`SENSOR_Z`); the macro stops if they would reach down into it. The photo scans put the lever's back there about
7 mm behind the pivot rather than 8, so check the 2 mm gap before taping the arm down.
The chrome seal ring round the shank (Ø29 x 6, `SEAL_D`/`SEAL_T`, on the outside of the tube) reaches 14.5 mm
above the shank. The pad's bottom edge is now well above it at 19, and the pad is still notched round it with 1 mm
clearance (`SEAL_GAP`) in case the sensor is lowered.

The slip ring sizes (`SLIP_*`) are typical for a 12.5 mm capsule ring, but listings differ. Measure yours: flange
diameter and thickness, overall length from the flange top to the rotor tip, and the rotor stub's diameter and
length. The macro stops with an error if the ring is too long for the gap above the post cap.

## Wiring

```
SS49E (flat face toward the magnet, legs down)
  pin 1 (left)   Vcc  ─┐
  pin 2 (middle) GND  ─┼─ 3 wires along the arm, down the tower, through the cup channel
  pin 3 (right)  Out  ─┘          │
                          slip ring housing leads (up through the cup floor)
                                  │
                          slip ring rotor leads (down through the post)
                                  │
ESP32-S3:   3V3 ── Vcc     GND ── GND     GPIO3 ── Out
```

- Power the sensor from the ESP32's **3V3** pin, not 5 V. The SS49E runs from 2.7 V and its output is ratiometric,
  so at 3.3 V it stays inside the ADC range. At 5 V the output could go above 3.3 V and damage the pin.
- GPIO3 is an ADC1 pin (ADC2 can't be used while Wi-Fi is on). On the S3, GPIO1-10 are ADC1, but 4 is the LED data,
  5-7 go to the amp and 9-10 to the I2C port, so the choice is GPIO1, 2, 3 or 8. Set the pin in the usermod
  settings.
- Use three of the slip ring's six circuits. The other three feed the [logo LEDs](07-electronics.md#glowing-logos);
  keep the two grounds apart. Splice the housing leads to the sensor wire in the floor channel, near
  the hole (solder plus heat-shrink or tape), then seal the hole with a drop of hot glue against spills.
- The slip ring leads are thin (30 AWG), which is fine for a few milliamps.

## Assembly

1. Print the cup, the arm and the key. Check that the sensor drops into the arm pocket.
2. Glue the slip ring flange into the pocket under the cup floor, threading the housing leads up through the hole.
3. Glue `slip_ring_key` onto the rotor stub, tabs out.
4. Cut the rotor leads to about 6 cm and put a 6-pin plug on them (three for the sensor, three for the LEDs). Before the column goes on, a lead from the ESP32
   (3V3, GND, GPIO3) with the matching socket is run up the inside of the post and out of the cap hole; once the
   column is on, nothing inside it can be reached. See [assembly](08-assembly.md#3-wiring).
5. Plug the rotor leads into that socket, push the plug down into the post, and set the cup on the column. Turn it
   until the key tabs drop into the socket slots. The key floats a little up and down, so bearing play doesn't load
   the slip ring. See [assembly](08-assembly.md#8-cup-onto-the-column).
6. Seat the tower. Glue the magnet to the back of the lever with epoxy or superglue, 23 mm above the pivot.
7. Solder the sensor to the wire, push it into the arm pocket, and stick the arm to the tower with VHB tape so its tip
   sits 2 mm behind the magnet with the tap closed. Run the wire down the tower body (clear tape holds it) to a small
   3-pin plug just above the cup rim. A short lead with the matching socket goes from the rim down the cup channel
   and is spliced to the slip ring leads.

The tower is not screwed in, so it lifts out of the cup for cleaning once the plug at the rim is pulled apart. The
arm stays on the tower; keep it dry when washing. See [assembly](08-assembly.md#lifting-the-tower-off).

## WLED setup

Stock WLED can't do this well. Its analog input only sets one value straight from the voltage, and the SS49E only
uses part of the range, so the light would never go dark or reach full. The `tap_pour` usermod handles calibration,
the preset switch and the scaling.

Building, flashing, the presets, the usermod settings and the calibration are all in [ESP32 setup](10-esp32-setup.md).
