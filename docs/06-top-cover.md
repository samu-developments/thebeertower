# 6. Top cover

A replacement for the round cap on top of the tower. Made by `beer_tower_cover.FCMacro`
(`freecadcmd beer_tower_cover.FCMacro`, output in `out/`).

**Prints:** `cover_body` (green) + `cover_inlay` (white), **upside down** with the logo on the bed, and
`cover_floor` (green). No supports. Print `cover_fit_test` first.

The goat head with the camera (`goat_head_left`/`right` + `goat_eye_left`/`right`, `goat_horn_left`/`right`,
`goat_nose`, `goat_bezel`) comes out of the same macro. How to print and fit it is in the
[mood camera](15-mood-camera.md#where-it-goes-a-goat-head-on-the-cover) page.

![Cover with the goat head](img/goat-cam-3q.png)

## Shape

- Same diameter as the tower's green shell (`COVER_D` = `TOWER_D` 144.5, the shell's top rim), 30 mm tall (`COVER_H`), with a rounded
  top edge.
- No thread: it slides down over the outside of the clear inner tube (`GLASS_WALL_OD` 139) where it sticks up out of
  the green shell. 12 small crush
  ribs inside hold it (`RIB_*`). If the fit test is too loose, raise `RIB_PROUD` by 0.1 mm. If it's too tight,
  lower it.
- A thumbnail notch in the bottom edge for lifting it off.
- Flush white inlay on top: "GOAT" in front of the goat head, and a thin ring near the edge.
- Inside, above the glass tube, it's a box for the camera's LiPo cell (50 × 34 × 10) and XIAO board. `cover_floor`
  closes it from below: it sits in the socket just above the tube and is held by 4 M3×10 button heads into heat-set
  inserts in bosses under the top plate. Low fences on the floor keep the cell and the board in place.
- The XIAO lies at the back, with its USB-C socket in a slot through the skirt (`XIAO_USB_Z` sets the height). A
  Ø6 hole for the toggle switch sits in the front of the skirt, thinned to 2.5 mm from inside so the nut fits.
- Holes in the top for the 4 M3×8 screws that hold the goat's neck, and a slot for the camera cable.

## Still to measure

`TOWER_D` (144.5), `GLASS_WALL_OD` (139) and `GLASS_WALL_H` (the clear tube sticks up 7 mm above the green rim)
were measured on 2026-10-26. `COVER_H` is a design choice. `XIAO_USB_Z`, the USB-C height above the floor plate, is
not measured yet.
