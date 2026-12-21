# Beer tower – THE GOAT

<p align="center"><img src="docs/img/beer-tower-party.jpg" alt="The finished beer tower glowing at a Christmas party" width="500"></p>

A rotating, LED-lit, battery-powered base for a 3.5 L beer tower ("Trefoil Pedestal"), plus a goat-logo top cover.
A hall sensor behind the tap lever makes the light follow the pour: the further the tap is open, the stronger the effect.
Pulling the lever also plays a sound from a small speaker in the column. The three goat + CAPRA logos on the cup
glow: a few LEDs sit in a light box behind each one, on the same data line as the uplight. The clear halo ring round
the bearing glows too, from a narrow strip inside it. Load cells under the
column weigh the tower, so the halo shows how much beer is left after each pour and warns when it's nearly empty.
Every pour is counted per glass and per night on a stats page served by the tower, which also shows the tower live
with its lights and runs drinking games, and per person: everyone has
their own printed pad with an NFC tag that goes under their glass, read by a reader under each glass plate.
Everything is parametric FreeCAD macros, printed in PETG on a Bambu P2S.

The base lifts the tower 156 mm so the spout clears a 155 mm glass by 10 mm. That is too low to tilt the glass 45°
under the spout, so start the pour upright.
The tower turns on a bearing and clicks into three positions, each with a glass plate under the tap.
It isn't screwed in: unplug the sensor at the cup rim and it lifts straight out for cleaning.

## Layers

From the table up:

| # | Layer | What it is | Prints |
|---|---|---|---|
| 1 | [Foot](docs/01-foot.md) | 240 mm trefoil with ballast pockets | `foot_body` + `foot_inlay` |
| 2 | [Glass plates](docs/02-glass-plates.md) | One per tap position: glass recess, and the stability edge under the tap | `glass_plate` ×3 |
| 2b | [Glass pads](docs/17-glass-pads.md) | Personal pad with an NFC tag, name and goat, under the glass; RFID reader in each plate | `beer_tower_pad.scad` (OpenSCAD, one STL per colour) |
| 3 | [Column](docs/03-column.md) | Twisted, fluted hourglass that carries the bearing | `column_body` (upside down) |
| 4 | [Halo ring and bearing](docs/04-halo-and-bearing.md) | Turntable bearing, glowing ring and magnetic detents | `halo_ring`, `bearing_test_column` + `bearing_test_cup` |
| 5 | [Cup](docs/05-cup.md) | Rotating socket for the tower collar, with the uplight LED ring in its floor and glowing CAPRA logos | `cup_body` + `cup_inlay` + `cup_glow`, `fit_test_ring` |
| 6 | [Top cover](docs/06-top-cover.md) | Push-fit cap on top of the tower with "GOAT", the goat cam's head and its battery box | `cover_body` + `cover_inlay`, `cover_floor`, `cover_fit_test`, `goat_*` (see [mood camera](docs/15-mood-camera.md)) |
| 6b | [Cap badge](docs/16-cover-badge.md) | Green badge with the goat and CAPRA that clips into the recess on the original cap, flush | `badge_body` + `badge_inlay` |
| 7 | [Tap sensor](docs/09-tap-sensor.md) | Clamp on the tap shank that reads how far the tap is open, plus the slip ring key | `tap_sensor_arm`, `slip_ring_key` |

Also: [electronics and lighting](docs/07-electronics.md), the `tap_pour` WLED usermod in `firmware/` (see [tap sensor](docs/09-tap-sensor.md)),
[sound](docs/11-sound.md) (speaker and amp in the column, sounds uploaded over Wi-Fi, or a [Raspberry Pi Wi-Fi speaker](firmware/pi-speaker/README.md)), [music mode](docs/12-music.md)
(microphone so the light follows music), [beer level](docs/13-beer-level.md) (load cells, fuel gauge on the
halo, `/api/level`), [pour stats](docs/14-pour-stats.md) (hall switches in the halo know which glass is under the
tap; pours, litres and nights at `http://<tower>/stats.htm`), [glass pads](docs/17-glass-pads.md) (pours per person:
RFID pads under the glasses, `glass_pads` usermod, `/api/pads`), [drinking games](docs/19-drinking-games.md)
(pick or make games on the stats page: timed sips, random chances, exact pours), [mood camera](docs/15-mood-camera.md) (plan, head and cover modelled: a
fisheye camera in the top cover shows the room 360° on the stats page, with the noise level as a mood score), [spray stencils](docs/20-stencils.md) (CAPRA and GOAT in four non-sans styles, printable plates and SVGs), [engine sound](docs/21-engine-sound.md) (the tap lever revs a live-made car engine: V8, inline-4, straight-6 or flat-6, on the column speaker and the Pi), and [AliExpress parts](docs/aliexpress-parts.md)
(suggested listings for the buy list).

## Putting it together

- [Assembly manual](docs/08-assembly.md): parts and screw list, then step by step with pictures: inserts, magnets,
  wiring, electronics on the post, column, plates and ballast, bearing, cup and tap sensor.
- [Wiring guide](docs/18-wiring-guide.md): every wire, plug (J1-J9) and pin, in twelve stages from easy to hard, with
  a check after each, and the plugs still to buy.
- [ESP32 setup](docs/10-esp32-setup.md): ready-made firmware or building WLED with the usermods, flashing, Wi-Fi, LED settings,
  presets and tap sensor calibration.

## Building

```
freecadcmd beer_tower_base.FCMacro    # layers 1-5 and 7
freecadcmd beer_tower_cover.FCMacro   # layer 6
```

Or run them from FreeCAD's Macro menu. All dimensions are parameters at the top of each macro. STL, STEP and the
FreeCAD model go to `out/`. For a multi-colour part in Bambu Studio, select all of its STLs, choose "Load as single
object with multiple parts", then assign the filaments.

Print the fit test rings first, and the bearing test plates once the bearing is in hand.

## Still to measure

- The slip ring (`SLIP_*`).

The tower and tap were measured on 2026-10-26: collar Ø106 × 50 (a 105 fit test was 1 mm too tight) with four 11 mm wide grooves, 380 mm tall
without the cover, green shell tapering from Ø140 at the bottom to Ø144.5 at the top over a Ø139 clear tube (3.5 mm
wall) that sticks up 7 mm, spout 135 mm and lever pivot 99.5 mm from the axis, shank 76 mm and the spout tip's lowest point 15 mm above the collar bottom, and a 109 mm lever that
stands upright when closed and tips 90° out to open.

3D scans of the tower (2026-10-26) and photo scans of the tower and tap (2026-10-29) place the two 299 × 66° windows
(~80 mm across, 15 mm corners) in the green shell: one centred on the tap, which comes out through it, and one straight
opposite. The ghost tower (green shell, clear tube) shows them, and the ghost tap's Ø21 valve body, the housing round
the lever foot (to 20 mm above the shank), the sloping spout and the lever (`LEVER_PROFILE`, head centre 114 mm up) are
traced from the scans. The glass
stands under the middle of the spout opening, 130.3 mm out; 135 is its outermost tip. The shell taper (Ø140 to
Ø144.5, measured 2026-10-27) matches the scan; the tube tapers the same way. The collar is Ø96 inside
(`COLLAR_WALL` 5) and opens out above it to the clear tube; the beer container's floor is 85.5 mm above the collar bottom, with a Ø59 valve hanging under its middle to 62 mm and a Ø20 outlet pipe through the middle
(`TUBE_FLOOR_Z`, `VALVE_*`, `OUTLET_*`). The spout widens from Ø11 at the tip to Ø19 at the valve body.
The white flower on each side of the lever head is a Ø23 × 4 insert (the head ring is Ø27 with a 2 mm wall) with three
1.75 mm push-in tabs; `lever_badge`
is a white goat head that replaces it, its horn tips and beard clipping into the three slots as 0.4 mm tabs
(`LEVER_BADGE_CLIP_L`).
