# 2. Glass plates

Three identical plates, one in each lobe gap, so a glass can be filled at any of the three tap positions.
Made by `beer_tower_base.FCMacro`. Only one STL is exported: **print it three times**.

**Prints:** `glass_plate` (green), flat side down.

## What it does

- **Holds the glass.** A 2 mm deep recess, 62.5 mm across (`GLASS_FOOT_D` 61 + clearance), sits right under the
  middle of the spout opening, 130.3 mm from the centre. The spout's outermost tip is 135 mm out (`SPOUT_RADIUS`,
  measured), and the scan shows the spout sloping 31° from vertical with an 11 mm nozzle cut square, so the
  opening's middle is 4.7 mm further in. Its wall flares out by 1 mm so the glass drops in.
- **Keeps the tower standing.** The plate sticks out to 179 mm from the centre, 44 mm past the spout tip
  (`GLASS_PLATE_R_OUT` follows `SPOUT_RADIUS`). When someone pulls the tap lever,
  the tower has to tip over the plate's outer edge instead of the foot edge 85 mm out.
- **Looks like part of the foot.** Its sides sweep into the neighbouring lobes in concave curves
  (`GLASS_PLATE_BLEND`), so foot and plates read as one outline.

- **Takes a personal pad.** Under the glass recess the pocket goes 1.6 mm deeper (`GLASS_PAD_T`) for a
  [glass pad](17-glass-pads.md) with an NFC tag, so the glass stands at the same height. A Ø17 finger notch on the
  outer side lets you lift the pad out. Underneath, a 38 × 26 × 3 mm pocket holds the RFID reader 1.4 mm under the
  pad, and a groove takes its lead to a Ø6 hole through the tongue at r 59. `GLASS_PAD = False` leaves all of this out.

## Mounting

8 mm thick (`GLASS_PLATE_T`) so it doesn't flex when the base leans on it. A 36 mm wide tongue slides into a recess
under the foot and is bolted up with 2× M5×12 button heads into heat-set inserts. The plate sits on the table at the
same level as the foot, and the cork sheet covers both.
With `DRIVE_ENABLED`, a shallow recess and an M3 insert under the tip take the skid riser for the
[RC drive](18-rc-drive.md). The plate still sits flat without it.

## Height

The glass stands 6 mm above the table (plate top minus the recess). That is included in the raise, so the spout
is still 10 mm above the rim of a 155 mm glass. Set `GLASS_PLATE_GAPS = [0]` for a single plate.
