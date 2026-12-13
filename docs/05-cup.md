# 5. Cup

The rotating socket the tower collar drops into. Made by `beer_tower_base.FCMacro`.

**Prints:** `cup_body` (green) + `cup_inlay` (white) + `cup_glow` (clear), as one multi-colour object, floor on the
bed.

## Socket

- Fits the tower's 106 mm collar with 3.5 mm of clearance (Ø109.5 bore; 1.5 and 2.5 were too tight on the printed fit
  tests, and the collar measures just over 106), 49 mm deep, so the tower shoulder sits 1 mm above the cup rim (4 mm until 2026-12-13) (`COLLAR_D`, `COLLAR_H` 50,
  `SOCKET_CLEARANCE`).
- **Keys:** 4 ribs running the full height of the socket wall (`NOTCH_COUNT`, `KEY_*`), matching the 4 grooves on
  the collar. The grooves are a third of a circle, 11 mm across and about 3.2 mm deep (`GROOVE_W`,
  `GROOVE_ARC`), so the ribs are the same round arc, 0.9 mm smaller in radius (`KEY_FIT`). Each has a sloped top that
  guides the tower in. On the fit test rings 1.0 fitted with a little play and 0.4 (with flat tips) was too tight. The
  tower can go in 4 ways, so always seat it with the tap over the marker.
- The floor sits 156 mm above the table (`RAISE`), worked out from the glass height, the plate, a 10 mm spout
  clearance and `SPOUT_HEIGHT` (15 mm, the lowest point of the spout tip, measured). Every millimetre that is off changes the clearance by the same
  amount.

## Outside

- **Taper:** the wall narrows from Ø146.5 at the bottom, flush with the halo and column top (`COLUMN_R_END`), to
  Ø140.9 at the rim, flush with the green shell just above the collar (`CUP_R_TOP`, `cup_r()`), about 3° off vertical.
  The fit test ring at Ø146.5 stood out 2.8 mm all round at the shoulder. The tower scan reads the shell a little
  smaller there (Ø138.7), but its scale comes from the collar, so the measured value is used. The logos, their light
  boxes, the accent band and the tap marker all follow the taper.

## Floor

- **Uplight pocket:** the 24-LED ring (Ø72 × Ø54) lies in a Ø73 × 3.5 mm pocket in the middle of the floor, LEDs
  up, just under the tower collar, so it shines straight up into the beer and turns with the cup (`UPLIGHT_*`). Its
  LEDs sit on about Ø63, well inside the collar's Ø96 opening. The slip ring leads come up a Ø6 hole in the middle,
  across the ring's open centre to its input pads. The logo feed groove in the underside breaks through the pocket
  floor only under the ring's board (from r 29), and the ring's output wires drop down there to the logos.
- The pocket's size is limited by the bearing's outer-ring inserts (Ø107.5 circle, 5.5 deep), not by the collar.
  The screw access hole for the inner ring (Ø82 circle) lies just outside the ring, so the ring can go in for good
  before the cup goes on. The macro stops with an error if the pocket meets the inserts or the slip ring flange.
- 4× M3 inserts for the bearing outer ring, 3 detent magnets and a screw access hole. The bearing screws are
  countersunk and end flush, so there's no groove for screw heads.
  See [halo ring and bearing](04-halo-and-bearing.md).
- A fourth magnet pocket, 12° from one detent magnet (the logo light boxes fill the rest), for the marker that tells the halo switches which
  glass the tap is over (`POS_MARKER_DEG`). See [pour stats](14-pour-stats.md).
- Tap sensor: a wire channel down the socket wall and across the floor to the hole in the middle, and a pocket
  under the floor for the slip ring flange. See [tap sensor](09-tap-sensor.md).

## Decoration (`cup_inlay`)

White, flush with the surface:
- the goat head and CAPRA, three times around the cup: one opposite the tap and one 60° to each side, never behind it
  (`LOGO_*`). They light up, see below;
- a thin accent ring 20 mm above the cup bottom, 0.8 mm deep;
- a small triangle that marks the tap direction.

## Glowing logos

![Glowing logos](img/assembly/glow.png)

The uplight ring can't light the logos: it shines straight up into the beer, and behind the logos there was
20 mm of solid green wall with the tower collar behind that. So each logo now has its own light:

- **The logos go right through the green skin** (`LOGO_DEPTH` 2 mm). The outer 0.6 mm is white (`cup_inlay`,
  `LOGO_FACE`), so they look as before when the light is off and the white spreads the light when it's on. The 1.4 mm
  behind it is clear (`cup_glow`) and carries the light through.
- **A light box behind each logo**, hollow inside the cup wall: from the cup underside up to just above the logo,
  between the logo skin and a back wall 61.5 mm from the axis (`GLOW_BOX_RI`). That leaves 6.75 mm of wall round the
  socket. The roof is one 45° slope from the back wall up to the outer skin (no flat bridge: that printed over air,
  2026-12-12), and the back wall's foot over the underside wire groove is cut back at 45° too, so the cup prints
  without supports. The boxes are open at the bottom, which is how the LEDs go in.
- **5 LEDs per logo**, cut from a 60 LED/m WS2812B strip (10 mm wide) and stuck on the back wall facing the logo,
  about 8 mm behind it. The macro prints how many fit.
- **Wiring:** a groove (3.5 wide, 3 deep) round the cup underside (r 58-62) links the three boxes, and a 3.5 mm wide groove
  (`GLOW_FEED_*`) runs in to the uplight pocket. It is 5 mm deep, so the wires stay clear of the
  inner-ring screw heads turning in their groove. The strips are chained after the uplight ring, fed from its
  output pads. See [electronics](07-electronics.md#glowing-logos).
- After the strips are in, close each box's bottom with a strip of aluminium tape. It keeps the light in and stops it
  shining down onto the column.

The boxes stay clear of the detent magnets, and the macro stops with an error if a parameter change makes them meet.
They also clear a Ø120 mm bearing, but check the outer-ring screw circle against the groove (r 58) once the bearing
is measured; the macro checks that too.

## Fit test ring

`fit_test_ring` is a 1.6 mm tall slice of the socket (`TEST_H`) with the same key ribs and a V-notch in place of the
tap marker. It has no floor, so it tests the whole collar, not just its bottom. Print it first, chamfered face down (no
supports). Slide it over the collar from the bottom, chamfered side first (`TEST_CHAMFER` is the lead-in on the bore
and rib edges), with the four ribs in the collar grooves, and push it all the way up to the shoulder. It should slide
smoothly the whole way without binding or rocking; if not, adjust `SOCKET_CLEARANCE` or `KEY_*`. The V-notch is a
slot through the full height of the outer wall at the cup marker, so it shows either way up. The angle from a groove
to the tap, counter-clockwise seen from above, goes in `TAP_FROM_NOTCH_DEG`. It was measured on 2026-10-29: the tap
points midway between two grooves, so it is 45 and the notch sits midway between two ribs; with the ring on, the tap
should line up with the notch.

Its outside is the cup rim's outside (`TEST_OUTER_R` = `CUP_R_TOP`, Ø140.9), so pushed up to the shoulder it also
shows whether the cup sits flush with the green shell. The real cup rim stops 1 mm under the shoulder, so the ring sits
a bit higher than the cup will. The first version at Ø146.5 stood out 2.8 mm all round (2026-11-03), which is where
the cup taper comes from (see [Outside](#outside)).
