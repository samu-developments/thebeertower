# 6. Top cover

A replacement for the round cap on top of the tower. Made by `beer_tower_cover.FCMacro`
(`freecadcmd beer_tower_cover.FCMacro`, output in `out/`).

**Prints:** `cover_body` (green) + `cover_inlay` (white), **upside down** with the logo on the bed. No supports.
Print `cover_fit_test` first.

## Shape

- Same diameter as the tower's green shell (`COVER_D` = `TOWER_D` 146.5), 22 mm tall (`COVER_H`), with a rounded
  top edge.
- No thread: it slides down over the outside of the clear inner tube (`GLASS_WALL_OD` 139) where it sticks up out of
  the green shell. 12 small crush
  ribs inside hold it (`RIB_*`). If the fit test is too loose, raise `RIB_PROUD` by 0.1 mm. If it's too tight,
  lower it.
- A thumbnail notch in the bottom edge for lifting it off.
- Flush white inlay on top: the goat head, "GOAT" underneath and a thin ring near the edge.

## Still to measure

`TOWER_D` (146.5), `GLASS_WALL_OD` (139) and `GLASS_WALL_H` (the clear tube sticks up 7 mm above the green rim)
were measured on 2026-10-26. `COVER_H` is a design choice.
