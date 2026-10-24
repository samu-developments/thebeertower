# 9. Tap sensor

Makes the light react to pouring: when the tap opens, WLED switches to a "pour" effect, and the further the tap is
open, the brighter, faster and stronger that effect gets. When the tap closes, the light goes back to what it was
doing. Made by `beer_tower_base.FCMacro` (printed parts) and the `tap_pour` WLED usermod in
[`firmware/usermods/tap_pour`](../firmware/usermods/tap_pour).

**Prints:** `tap_sensor_arm` (green, upright as exported, no supports) and `slip_ring_key` (any colour, tiny).
**Buy:** an SS49E linear hall sensor, a 12.5 mm 6-wire capsule slip ring and a strip of VHB tape. The magnet is a
spare 6×3 mm detent magnet. See [AliExpress parts](aliexpress-parts.md#tap-sensor).

## How it works

- A 6×3 mm magnet is glued to the back of the tap lever (the side facing the tower), 30 mm above the shank
  (`SENSOR_Z`).
- `tap_sensor_arm` is taped to the tower body just above the tap. Its arm reaches out to 2 mm behind the magnet
  (`SENSOR_GAP`) and holds an SS49E **linear** hall sensor. Pulling the lever swings the magnet away, and the
  sensor's output voltage falls smoothly with the distance. A reed or on/off hall switch would only say open or
  closed, so it can't tell a trickle from a full pour.
- The ESP32 reads the sensor on an ADC pin. The `tap_pour` usermod turns the reading into 0-100 % open.
- The tower turns on the bearing, but the ESP32 sits in the column, so the three wires cross the joint through a
  small **slip ring** on the axis. The cup can still turn all the way round.

Why not an angle sensor (AS5600) on the lever pivot: it needs its magnet on the pivot axis, and the pivot is inside
the tap, so it can't be fitted without taking the tap apart.

## Printed parts and cuts

| Where | What | Parameters |
|---|---|---|
| `tap_sensor_arm` | A 40 × 30 mm pad curved to the Ø140 tower body, with an arm out to 105 mm from the tower axis. The sensor drops into a pocket at the tip, flat (marked) face toward the lever, legs down into a 3.5 mm wire channel under the arm. | `SENSOR_*`, `ARM_*`, `PAD_*`, `HALL_*` |
| Cup | A 3.5 × 2.5 mm channel down the socket wall and across the floor to a Ø5 hole in the middle of the window. It sits next to the tap (the macro prints the angle, −22° with `TAP_FROM_NOTCH_DEG` 0), clear of the key ribs and the bearing inserts. The tower collar covers it. | `SENSOR_WIRE_*`, `SLIP_WIRE_HOLE_D` |
| Cup window, underside | A Ø24.4 × 1.5 mm pocket for the slip ring flange. The ring hangs down through the bearing and the column's light hole. | `SLIP_FLANGE_*` |
| LED post | A slotted socket on the cap, in the hole of the LED ring. The key on the slip ring's rotor drops into its slots, so the rotor stays still while the housing turns with the cup. A notch at its foot lets the LED ring wires in. | `SLIP_SOCKET_*`, `SLIP_TAB_W` |
| `slip_ring_key` | A sleeve glued on the rotor stub, with two tabs. | `SLIP_ROTOR_*`, `SLIP_KEY_WALL` |

The arm's reach comes from the tap: `LEVER_PIVOT_R` (tower axis to lever pivot), `LEVER_LEAN` (how far the closed
lever leans out per mm up), `LEVER_T` (lever thickness) and `TAP_SHANK_Z`. These are guesses from photos, so measure
them on the real tap before printing the arm. The ghost tap in the model shows the magnet, so you can check the gap.

The slip ring sizes (`SLIP_*`) are typical for a 12.5 mm capsule ring, but listings differ. Measure yours: flange
diameter and thickness, overall length from the flange top to the rotor tip, and the rotor stub's diameter and
length. The macro stops with an error if the ring is too long for the gap above the LED ring.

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
ESP32-C3:   3V3 ── Vcc     GND ── GND     GPIO3 ── Out
```

- Power the sensor from the ESP32's **3V3** pin, not 5 V. The SS49E runs from 2.7 V and its output is ratiometric,
  so at 3.3 V it stays inside the ADC range. At 5 V the output could go above 3.3 V and damage the pin.
- GPIO3 is an ADC1 pin (ADC2 can't be used while Wi-Fi is on). Any of GPIO0-4 works; set the pin in the usermod
  settings. Don't use the LED data pin.
- Use three of the slip ring's six circuits. Splice the housing leads to the sensor wire in the floor channel, near
  the hole (solder plus heat-shrink or tape), then seal the hole with a drop of hot glue against spills.
- The slip ring leads are thin (30 AWG), which is fine for a few milliamps.

## Assembly

1. Print the cup, the arm and the key. Check that the sensor drops into the arm pocket.
2. Glue the slip ring flange into the pocket under the cup window, threading the housing leads up through the hole.
3. Glue `slip_ring_key` onto the rotor stub, tabs out.
4. Do the bearing as in [assembly](08-assembly.md) step 5, but before setting the cup on the column, feed the rotor
   leads down through the post socket and the cap into the post. Turn the cup until the key tabs drop into the socket
   slots. The key floats a little up and down, so bearing play doesn't load the slip ring.
5. Solder the rotor leads to the ESP32 (3V3, GND, GPIO3).
6. Seat the tower. Glue the magnet to the back of the lever with epoxy or superglue, 30 mm above the shank.
7. Solder the sensor to the wire, push it into the arm pocket, and stick the arm to the tower with VHB tape so its tip
   sits 2 mm behind the magnet with the tap closed. Run the wire down the tower body (clear tape holds it) into the
   cup channel, and splice it to the slip ring leads.

The tower comes out of the cup with the wire attached, so leave a little slack at the rim, or put a small 3-pin
plug in the wire there.

## WLED setup

Stock WLED can't do this well. Its analog input only sets one value straight from the voltage, and the SS49E only
uses part of the range, so the light would never go dark or reach full. The `tap_pour` usermod handles calibration,
the preset switch and the scaling.

### Build the firmware

The usermod uses the `custom_usermods` build system in current WLED (`main`, 0.16).

1. Clone [WLED](https://github.com/wled/WLED) and copy `firmware/usermods/tap_pour` into its `usermods/` folder.
2. Add a `platformio_override.ini` next to `platformio.ini`:

   ```ini
   [platformio]
   default_envs = beer_tower_c3

   [env:beer_tower_c3]
   extends = env:esp32c3dev
   custom_usermods = tap_pour
   ```

3. Build and flash with PlatformIO (`pio run -e beer_tower_c3 -t upload`), or build it and upload the `.bin`
   through WLED's own update page.

### Presets

1. **Preset 1, "Idle":** what the tower shows normally, for example a slow amber Breathe. Make it the boot preset
   (Config → LED Preferences → Apply preset at boot).
2. **Preset 2, "Pour":** an effect whose speed and intensity matter, for example Fire 2012 or Rain with an amber or
   gold palette.

### Usermod settings (Config → Usermods → TapPour)

| Setting | Default | What it does |
|---|---|---|
| `pin` | 3 | ADC pin the sensor output is on. |
| `restRaw` | −1 | Closed reading. −1 learns it in the first second after boot, so keep the tap closed when you switch on. |
| `fullRaw` | 1000 | Reading with the tap fully open. Set this once, see calibration below. |
| `openPercent` | 10 | How far open counts as pouring. Raise it if the light flickers to "pour" by itself. |
| `closeDelay` | 1500 | Milliseconds closed before going back. Stops it flipping between pulls. |
| `pourPreset` | 2 | Preset applied when the tap opens. |
| `idlePreset` | 0 | Preset applied when it closes. 0 goes back to whatever ran before the pour. |
| `briMin` / `briMax` | 60 / 255 | Brightness when barely open and when fully open. |
| `fxMin` / `fxMax` | 60 / 255 | Effect speed and intensity, barely open and fully open. |
| `curve` | 1.0 | Above 1 keeps it calm until the tap is well open. Below 1 makes it jump up sooner. |

**Calibration:** open the WLED Info page. It shows "Tap raw (closed / full)" and "Tap open". Hold the tap fully open,
read the raw number, enter it as `fullRaw` and save. "Tap open" should now go from 0 % closed to 100 % fully open. If
it stays at 0 % whichever way you pull, the magnet is too far away; move the arm closer.

The brightness cap you set in WLED (0.7 A) still applies at full pour.
