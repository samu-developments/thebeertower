# 5. Cup

The rotating socket the tower collar drops into. Made by `beer_tower_base.FCMacro`.

**Prints:** `cup_body` (green) + `cup_window` (clear) + `cup_inlay` (white), as one multi-colour object, floor on
the bed.

## Socket

- Fits the tower's 105 mm collar with 1.5 mm of clearance, 46 mm deep, so the tower shoulder sits 4 mm above the
  cup rim (`COLLAR_D`, `COLLAR_H` 50).
- **Keys:** 4 ribs running the full height of the socket wall (`NOTCH_COUNT`, `KEY_*`), matching the 4 grooves on
  the collar. The grooves are half-round, 5.5 mm radius (`GROOVE_R`), so the ribs are half-round too, 0.5 mm
  smaller (`KEY_FIT`). Each has a sloped top that guides the tower in. The tower can go in 4 ways, so always seat it with the
  tap over the marker.
- The floor sits 158 mm above the table (`RAISE`), worked out from the glass height, the plate, a 10 mm spout
  clearance and `SPOUT_HEIGHT` (13 mm, measured). Every millimetre that is off changes the clearance by the same
  amount.

## Floor

- `cup_window`: a clear disc in the floor that lets the uplight LED ring shine up into the beer. It fuses into the
  floor when printed, so it stays watertight once the slip ring wire hole in its middle is sealed with hot glue.
- 4× M3 inserts for the bearing outer ring, 3 detent magnets, a screw access hole and a groove for the screw heads.
  See [halo ring and bearing](04-halo-and-bearing.md).
- Tap sensor: a wire channel down the socket wall and across the floor to a hole in the middle of the window, and
  a pocket under the window for the slip ring flange. See [tap sensor](09-tap-sensor.md).

## Decoration (`cup_inlay`)

White, flush with the surface, 0.8 mm deep:
- the goat head and CAPRA, three times around the cup: one opposite the tap and one 60° to each side, never behind it
  (`LOGO_*`);
- a thin accent ring 20 mm above the cup bottom;
- a small triangle that marks the tap direction.

## Fit test ring

`fit_test_ring` is a 10 mm tall slice of the socket with the same keys and a V-notch in place of the tap marker.
Print it first: push the collar in to check the fit (adjust `SOCKET_CLEARANCE` or `KEY_*` if needed), then read the
angle from the V-notch to the tap, counter-clockwise seen from above, and put it in `TAP_FROM_NOTCH_DEG`.
