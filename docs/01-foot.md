# 1. Foot

The bottom layer, and most of what keeps the tower from tipping over. Made by `beer_tower_base.FCMacro`.

**Prints:** `foot_body` (green) + `foot_inlay` (white goat heads), as one multi-colour object, flat side down.
Enable thick bridges: the ballast pockets bridge about 35 mm.

## Shape

- Trefoil: three round lobes (R50 at 70 mm from the centre), 240 mm across, which just fits the P2S bed.
  The concave corners between the lobes and the hub are rounded (`LOBE_BLEND`).
- 24 mm tall (`FOOT_H`). The top edge is rounded.
- A white goat head is inlaid flush on each lobe, muzzle pointing outward (`INLAY_POS_R`, `FOOT_GOAT_H`).

## Inside

- **Ballast pockets**, open underneath: a crescent in each lobe plus a ring around the centre, about 165 cm³ in all (the load cell trenches take the rest).
  Filled with lead shot that is about 1.1 kg. Steel shot only gives about 0.75 kg. The cork sheet glued underneath
  closes them.
- **Column seat**: a 1.5 mm recess on top, 1 mm wider all round than the column. The column floats 0.5 mm above
  its floor on the load cells and only lands on it if the tower is pushed hard.
- **Load cell trenches**: three trenches over the lobe gaps, open at the top, that hold the 80 mm load cells just
  under the seat floor. Each has a 2 mm pedestal under the cell's fixed (M5) end, with two M5 holes from below
  (counterbored, through solid pillars), and a slot past that end for the cell's lead to come up. The walled
  trenches take about 35 cm³ out of the ballast pockets. See [beer level](13-beer-level.md).
- **Column bolts**: 3× M5×12 button heads from below, in 18 mm deep counterbores, into heat-set inserts in the
  column (`BOLT_*`). They're the same screws as the glass plates. They no longer clamp the column: backed out a
  turn, they are lift stops.
- **Plate recesses**: three slots underneath, one per lobe gap, where the glass plate tongues fit. Each has two M5
  heat-set inserts. See [glass plates](02-glass-plates.md).
- **LED post**: a hollow tube in the middle that carries the slip ring socket up to just under the cup, with
  zip-tie slots for the electronics. A slotted socket on its cap holds the tap sensor's slip ring rotor still. See
  [electronics](07-electronics.md) and [tap sensor](09-tap-sensor.md).

## Stability

Tipping is the main design driver. With only the trefoil, the weak direction is out over a lobe gap, where the tipping
edge is just 85 mm from the centre. That is also where the tap sits. The glass plates move that edge out to about
160 mm, which roughly doubles the force it takes to tip it by pulling the tap lever (about 44 N full, 28 N nearly
empty, estimated).
