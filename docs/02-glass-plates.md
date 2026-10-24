# 2. Glass plates

Three identical plates, one in each lobe gap, so a glass can be filled at any of the three tap positions.
Made by `beer_tower_base.FCMacro`. Only one STL is exported: **print it three times**.

**Prints:** `glass_plate` (green), flat side down.

## What it does

- **Holds the glass.** A 2 mm deep recess, 62.5 mm across (`GLASS_FOOT_D` 61 + clearance), sits right under the
  spout. Its wall flares out by 1 mm so the glass drops in.
- **Keeps the tower standing.** The plate sticks out to 162 mm from the centre. When someone pulls the tap lever,
  the tower has to tip over the plate's outer edge instead of the foot edge 85 mm out.
- **Looks like part of the foot.** Its sides sweep into the neighbouring lobes in concave curves
  (`GLASS_PLATE_BLEND`), so foot and plates read as one outline.

## Mounting

8 mm thick (`GLASS_PLATE_T`) so it doesn't flex when the base leans on it. A 36 mm wide tongue slides into a recess
under the foot and is bolted up with 2× M5×12 button heads into heat-set inserts. The plate sits on the table at the
same level as the foot, and the cork sheet covers both.

## Height

The glass stands 6 mm above the table (plate top minus the recess). That is included in the raise, so the spout
is still 25 mm above the rim of a 155 mm glass. Set `GLASS_PLATE_GAPS = [0]` for a single plate.
